#include "postsbridge.h"
#include <QDateTime>
#include <QFileInfo>
#include <QMap>
#include <QStringList>
#include <algorithm>
#include <chrono>
#include <vector>

static int keyOf(const std::string &key)
{
    return QString::fromStdString(key).toInt();
}

static bool toBool(const std::string &value)
{
    const QString s = QString::fromStdString(value).trimmed().toLower();
    return s == QStringLiteral("true") || s == QStringLiteral("1");
}

static qint64 toMs(const std::string &value)
{
    QString s = QString::fromStdString(value).trimmed();
    if (s.isEmpty() || s == QStringLiteral("0") || s == QStringLiteral("null"))
        return 0;
    // TModeler écrit l'heure LOCALE suivie d'un « Z » (format %Y-%m-%dT%H:%M:%SZ) : ce « Z » est trompeur.
    // On le retire pour que Qt lise la chaîne en heure locale, sinon l'heure affichée a une heure de décalage.
    if (s.endsWith(QLatin1Char('Z')))
        s.chop(1);
    QDateTime dt = QDateTime::fromString(s, Qt::ISODateWithMs);
    if (dt.isValid())
        return dt.toMSecsSinceEpoch();
    return s.toLongLong();
}

static QString typeOf(const QString &fileName)
{
    static const QStringList images = { "jpg", "jpeg", "png", "gif", "webp", "bmp" };
    const QString ext = QFileInfo(fileName).suffix().toLower();
    return images.contains(ext) ? QStringLiteral("image") : QStringLiteral("video");
}

PostsBridge::PostsBridge(QObject *parent)
    : QObject(parent)
{
    Post::tms.onModelChange([this](std::vector<int>) { touch(); });
    Like::tms.onModelChange([this](std::vector<int>) { touch(); });
}

void PostsBridge::touch()
{
    ++m_revision;
    emit postsChanged();
}

int PostsBridge::me() const
{
    return m_me;
}

void PostsBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
    }
}

int PostsBridge::revision() const
{
    return m_revision;
}

QVariantList PostsBridge::feed() const
{
    // Les "j'aime" sont regroupés une seule fois : id de la publication -> ids des utilisateurs.
    QMap<int, QVariantList> likes;
    auto allLikes = Like::tms.all();
    for (auto &l : allLikes) {
        Post p = l.post.get();
        User u = l.user.get();
        if (p.isNull() || u.isNull())
            continue;
        likes[keyOf(p.key().toString())].append(keyOf(u.key().toString()));
    }

    struct Row { qint64 time; QVariantMap map; };
    std::vector<Row> rows;
    auto all = Post::tms.all();
    for (auto &p : all) {
        if (toBool(p.deleted.toString()))
            continue;

        const int id = keyOf(p.key().toString());
        const qint64 time = toMs(p.createdAt.toString());

        QVariantMap map;
        map[QStringLiteral("id")] = id;
        User author = p.author.get();
        map[QStringLiteral("authorId")] = author.isNull() ? 0 : keyOf(author.key().toString());
        map[QStringLiteral("caption")] = QString::fromStdString(p.text.toString());
        // media est renseigné à la création (0 = pas de média). Pour 0, get() renvoie un objet vide
        // dont isNull() est faux : le bon test "absent de la base" est key().empty().
        Media media = p.media.get();
        const bool hasMedia = !media.isNull() && !media.key().empty();
        map[QStringLiteral("mediaPath")] = hasMedia ? QString::fromStdString(media.file.toString()) : QString();
        map[QStringLiteral("time")] = time;
        // "jamais modifiée" = editedAt égal à createdAt (renseigné à la publication).
        map[QStringLiteral("edited")] = toMs(p.editedAt.toString()) != time;
        map[QStringLiteral("likes")] = likes.value(id);
        rows.push_back({time, map});
    }

    // Plus récente d'abord ; à date égale, l'id le plus grand (publiée en dernier) passe devant.
    std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
        if (a.time != b.time)
            return a.time > b.time;
        return a.map.value(QStringLiteral("id")).toInt() > b.map.value(QStringLiteral("id")).toInt();
    });
    QVariantList list;
    for (auto &r : rows)
        list.append(r.map);
    return list;
}

QVariantList PostsBridge::userPosts(int userId) const
{
    QVariantList list;
    const QVariantList all = feed();
    for (const QVariant &v : all) {
        if (v.toMap().value(QStringLiteral("authorId")).toInt() == userId)
            list.append(v);
    }
    return list;
}

int PostsBridge::publish(const QString &caption, const QString &mediaPath)
{
    const QString text = caption.trimmed();
    const QString path = mediaPath.trimmed();
    if (text.isEmpty() && path.isEmpty())
        return 0;

    User author = User::tms.get(m_me);
    if (author.isNull())
        return 0;

    Post post;
    post.author = author;
    post.text = text.toStdString();
    // TModeler v1.0.0 lève std::bad_any_cast si on relit un champ jamais renseigné :
    // on renseigne donc TOUS les champs à la création.
    if (path.isEmpty()) {
        post.media.IntFieldBase<ModelField<Media>>::set(0); // publication sans média
    } else {
        Media media;
        media.file = path.toStdString();
        media.type = typeOf(path).toStdString();
        media.label = QFileInfo(path).fileName().toStdString();
        media.save();
        post.media = media;
    }
    const auto now = std::chrono::system_clock::now();
    post.createdAt = now;
    post.editedAt = now; // "jamais modifiée" = editedAt égal à createdAt
    post.deleted = false;
    post.save();
    touch();
    return keyOf(post.key().toString());
}

bool PostsBridge::editPost(int id, const QString &caption)
{
    const QString text = caption.trimmed();

    // On vérifie l'existence AVANT de lire un champ : sur un id inconnu, un champ jamais renseigné plante.
    Post post = Post::tms.get(id);
    if (post.isNull() || toBool(post.deleted.toString()))
        return false;
    User author = post.author.get();
    if (author.isNull() || keyOf(author.key().toString()) != m_me)
        return false;
    // Une légende vide n'est permise que si la publication a un média.
    Media media = post.media.get();
    if (text.isEmpty() && (media.isNull() || media.key().empty()))
        return false;

    post.text = text.toStdString();
    // Les dates sont stockées à la seconde près : on garantit editedAt > createdAt
    // pour que "modifiée" (editedAt différent de createdAt) soit bien détecté.
    qint64 editedMs = QDateTime::currentMSecsSinceEpoch() / 1000 * 1000;
    const qint64 createdMs = toMs(post.createdAt.toString());
    if (editedMs <= createdMs)
        editedMs = createdMs + 1000;
    post.editedAt = std::chrono::system_clock::time_point(std::chrono::milliseconds(editedMs));
    post.save();
    touch();
    return true;
}

bool PostsBridge::removePost(int id)
{
    Post post = Post::tms.get(id);
    if (post.isNull() || toBool(post.deleted.toString()))
        return false;
    User author = post.author.get();
    if (author.isNull() || keyOf(author.key().toString()) != m_me)
        return false;

    post.deleted = true;
    post.save();

    // Les "j'aime" d'une publication supprimée n'ont plus de sens : on les supprime.
    auto allLikes = Like::tms.all();
    for (auto &l : allLikes) {
        Post lp = l.post.get();
        if (!lp.isNull() && keyOf(lp.key().toString()) == id)
            l.del();
    }
    touch();
    return true;
}
