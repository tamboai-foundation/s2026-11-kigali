#include "commentsbridge.h"
#include <QDateTime>
#include <QMap>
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

CommentsBridge::CommentsBridge(QObject *parent)
    : QObject(parent)
{
    Comment::tms.onModelChange([this](std::vector<int>) { touch(); });
    CommentLike::tms.onModelChange([this](std::vector<int>) { touch(); });
}

void CommentsBridge::touch()
{
    ++m_revision;
    emit commentsChanged();
}

int CommentsBridge::me() const
{
    return m_me;
}

void CommentsBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
    }
}

int CommentsBridge::revision() const
{
    return m_revision;
}

QVariantList CommentsBridge::commentsOf(int postId) const
{
    // Les "j'aime" sont regroupés une seule fois : id du commentaire -> ids des utilisateurs.
    QMap<int, QVariantList> likes;
    auto allLikes = CommentLike::tms.all();
    for (auto &l : allLikes) {
        Comment c = l.comment.get();
        User u = l.user.get();
        if (c.isNull() || u.isNull())
            continue;
        likes[keyOf(c.key().toString())].append(keyOf(u.key().toString()));
    }

    struct Row { qint64 time; QVariantMap map; };
    std::vector<Row> rows;
    auto all = Comment::tms.all();
    for (auto &c : all) {
        Post p = c.post.get();
        if (p.isNull() || keyOf(p.key().toString()) != postId)
            continue;

        const int id = keyOf(c.key().toString());
        const bool deleted = toBool(c.deleted.toString());
        const qint64 time = toMs(c.createdAt.toString());

        QVariantMap map;
        map[QStringLiteral("id")] = id;
        map[QStringLiteral("postId")] = postId;
        User author = c.author.get();
        map[QStringLiteral("authorId")] = author.isNull() ? 0 : keyOf(author.key().toString());
        map[QStringLiteral("text")] = deleted ? QString() : QString::fromStdString(c.text.toString());
        map[QStringLiteral("time")] = time;
        Comment parent = c.parent.get();
        map[QStringLiteral("parentId")] = parent.isNull() ? 0 : keyOf(parent.key().toString());
        map[QStringLiteral("edited")] = toMs(c.editedAt.toString()) != time;
        map[QStringLiteral("deleted")] = deleted;
        map[QStringLiteral("likes")] = likes.value(id);
        rows.push_back({time, map});
    }

    std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) { return a.time < b.time; });
    QVariantList list;
    for (auto &r : rows)
        list.append(r.map);
    return list;
}

int CommentsBridge::commentCount(int postId) const
{
    int count = 0;
    auto all = Comment::tms.all();
    for (auto &c : all) {
        Post p = c.post.get();
        if (p.isNull() || keyOf(p.key().toString()) != postId)
            continue;
        if (!toBool(c.deleted.toString()))
            ++count;
    }
    return count;
}

int CommentsBridge::addComment(int postId, const QString &text, int parentId)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return 0;

    Post post = Post::tms.get(postId);
    User author = User::tms.get(m_me);
    if (post.isNull() || author.isNull())
        return 0;

    Comment parent;
    if (parentId > 0) {
        parent = Comment::tms.get(parentId);
        Post parentPost = parent.isNull() ? Post() : parent.post.get();
        // On ne répond pas à un commentaire supprimé.
        if (parent.isNull() || toBool(parent.deleted.toString()) || parentPost.isNull()
            || keyOf(parentPost.key().toString()) != postId)
            return 0;
    }

    Comment c;
    c.post = post;
    c.author = author;
    // TModeler v1.0.0 lève std::bad_any_cast si on relit un champ jamais renseigné :
    // on renseigne donc TOUS les champs à la création.
    if (parentId > 0)
        c.parent = parent;
    else
        c.parent.IntFieldBase<ModelField<Comment>>::set(0); // commentaire racine
    c.text = trimmed.toStdString();
    const auto now = std::chrono::system_clock::now();
    c.createdAt = now;
    c.editedAt = now; // "jamais modifié" = editedAt égal à createdAt
    c.deleted = false;
    c.save();
    touch();
    return keyOf(c.key().toString());
}

bool CommentsBridge::editComment(int id, const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return false;

    Comment c = Comment::tms.get(id);
    if (c.isNull() || toBool(c.deleted.toString()))
        return false;
    User author = c.author.get();
    if (author.isNull() || keyOf(author.key().toString()) != m_me)
        return false;

    c.text = trimmed.toStdString();
    // Les dates sont stockées à la seconde près : on garantit editedAt > createdAt
    // pour que "modifié" (editedAt différent de createdAt) soit bien détecté.
    qint64 editedMs = QDateTime::currentMSecsSinceEpoch() / 1000 * 1000;
    const qint64 createdMs = toMs(c.createdAt.toString());
    if (editedMs <= createdMs)
        editedMs = createdMs + 1000;
    c.editedAt = std::chrono::system_clock::time_point(std::chrono::milliseconds(editedMs));
    c.save();
    touch();
    return true;
}

bool CommentsBridge::removeComment(int id)
{
    Comment c = Comment::tms.get(id);
    if (c.isNull() || toBool(c.deleted.toString()))
        return false;
    User author = c.author.get();
    if (author.isNull() || keyOf(author.key().toString()) != m_me)
        return false;

    c.text = std::string();
    c.deleted = true;
    c.save();

    // Les "j'aime" d'un commentaire supprimé n'ont plus de sens : on les supprime.
    auto allLikes = CommentLike::tms.all();
    for (auto &l : allLikes) {
        Comment lc = l.comment.get();
        if (!lc.isNull() && keyOf(lc.key().toString()) == id)
            l.del();
    }
    touch();
    return true;
}

bool CommentsBridge::toggleCommentLike(int id)
{
    Comment c = Comment::tms.get(id);
    User user = User::tms.get(m_me);
    // On n'aime pas un commentaire supprimé.
    if (c.isNull() || user.isNull() || toBool(c.deleted.toString()))
        return false;

    auto all = CommentLike::tms.all();
    for (auto &l : all) {
        Comment lc = l.comment.get();
        User lu = l.user.get();
        if (lc.isNull() || lu.isNull())
            continue;
        if (keyOf(lc.key().toString()) == id && keyOf(lu.key().toString()) == m_me) {
            l.del();
            touch();
            return false;
        }
    }

    CommentLike like;
    like.comment = c;
    like.user = user;
    like.createdAt = std::chrono::system_clock::now();
    like.save();
    touch();
    return true;
}
