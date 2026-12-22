#include "messagebridge.h"
#include <QDateTime>
#include <QJsonValue>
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

MessageBridge::MessageBridge(QObject *parent)
    : QObject(parent)
{
    Message::tms.onModelChange([this](std::vector<int>) { touch(); });
}

void MessageBridge::touch()
{
    ++m_revision;
    emit messagesChanged();
}

int MessageBridge::me() const
{
    return m_me;
}

void MessageBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
    }
}

int MessageBridge::revision() const
{
    return m_revision;
}

QVariantMap MessageBridge::messageToVariant(Message &msg) const
{
    QVariantMap map;
    const int id = keyOf(msg.key().toString());
    map[QStringLiteral("id")] = id;

    const std::string sentStr = msg.sentAt.toString();
    auto it = m_relations.find(id);
    if (it == m_relations.end() || it->sentAt != sentStr) {
        Relations rel;
        rel.sentAt = sentStr;
        Conversation conv = msg.conversation.get();
        rel.conversationId = conv.isNull() ? 0 : keyOf(conv.key().toString());
        User auth = msg.author.get();
        rel.authorId = auth.isNull() ? 0 : keyOf(auth.key().toString());
        // replyTo est renseigné à la création (0 = pas de réponse) : sa lecture ne plante donc pas.
        Message parent = msg.replyTo.get();
        rel.replyToId = parent.isNull() ? 0 : keyOf(parent.key().toString());
        it = m_relations.insert(id, rel);
    }
    map[QStringLiteral("conversationId")] = it->conversationId;
    map[QStringLiteral("authorId")] = it->authorId;
    map[QStringLiteral("replyToId")] = it->replyToId;

    const bool deleted = toBool(msg.deleted.toString());
    map[QStringLiteral("deleted")] = deleted;
    map[QStringLiteral("text")] = deleted ? QString() : QString::fromStdString(msg.text.toString());

    const qint64 sentMs = toMs(sentStr);
    const qint64 editedMs = toMs(msg.editedAt.toString());
    map[QStringLiteral("time")] = sentMs;
    // "jamais modifié" = editedAt égal à sentAt (renseigné à l'envoi).
    map[QStringLiteral("edited")] = editedMs != sentMs;
    map[QStringLiteral("editedAt")] = editedMs;
    return map;
}

QVariantList MessageBridge::messages() const
{
    struct Row { qint64 time; QVariantMap map; };
    std::vector<Row> rows;
    auto all = Message::tms.all();
    for (auto &msg : all) {
        QVariantMap map = messageToVariant(msg);
        rows.push_back({map.value(QStringLiteral("time")).toLongLong(), map});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) { return a.time < b.time; });
    QVariantList list;
    for (auto &r : rows)
        list.append(r.map);
    return list;
}

QVariantList MessageBridge::messagesOf(int conversationId) const
{
    QVariantList list;
    const QVariantList all = messages();
    for (const QVariant &v : all) {
        if (v.toMap().value(QStringLiteral("conversationId")).toInt() == conversationId)
            list.append(v);
    }
    return list;
}

QVariant MessageBridge::lastMessage(int conversationId) const
{
    const QVariantList list = messagesOf(conversationId);
    for (int i = list.size() - 1; i >= 0; --i) {
        if (!list.at(i).toMap().value(QStringLiteral("deleted")).toBool())
            return list.at(i);
    }
    return QVariant::fromValue(QJsonValue(QJsonValue::Null));
}

void MessageBridge::send(int conversationId, const QString &text, int replyToId)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return;

    Conversation conv = Conversation::tms.get(conversationId);
    User author = User::tms.get(m_me);
    if (conv.isNull() || author.isNull())
        return;
// L'expediteur doit participer a la conversation.
    // On verifie chaque champ avant de le lire (isNull) comme ailleurs dans le pont.
    bool isParticipant = false;
    auto participants = Participant::tms.all();
    for (auto &p : participants) {
        Conversation pc = p.conversation.get();
        User pu = p.user.get();
        if (pc.isNull() || pu.isNull())
            continue;
        if (keyOf(pc.key().toString()) == conversationId
            && keyOf(pu.key().toString()) == m_me) {
            isParticipant = true;
            break;
        }
    }
    if (!isParticipant)
        return;
    // La réponse doit viser un message de la même conversation ; sinon c'est un message simple.
    Message parent;
    bool hasParent = false;
    if (replyToId > 0) {
        parent = Message::tms.get(replyToId);
        if (!parent.isNull()) {
            Conversation parentConv = parent.conversation.get();
            hasParent = !parentConv.isNull() && keyOf(parentConv.key().toString()) == conversationId;
        }
    }

    Message msg;
    msg.conversation = conv;
    msg.author = author;
    // TModeler v1.0.0 lève std::bad_any_cast si on relit un champ jamais renseigné :
    // on renseigne donc TOUS les champs à la création.
    if (hasParent)
        msg.replyTo = parent;
    else
        msg.replyTo.IntFieldBase<ModelField<Message>>::set(0); // pas de réponse
    msg.text = trimmed.toStdString();
    const auto now = std::chrono::system_clock::now();
    msg.sentAt = now;
    msg.editedAt = now; // "jamais modifié" = editedAt égal à sentAt
    msg.deleted = false;
    msg.save();
    touch();
}

bool MessageBridge::edit(int id, const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return false;

    // On vérifie l'existence AVANT de lire un champ : sur un id inconnu, un champ jamais renseigné plante.
    Message msg = Message::tms.get(id);
    if (msg.isNull() || toBool(msg.deleted.toString()))
        return false;
    User auth = msg.author.get();
    if (auth.isNull() || keyOf(auth.key().toString()) != m_me)
        return false;

    msg.text = trimmed.toStdString();
    // Les dates sont stockées à la seconde près : on garantit editedAt > sentAt
    // pour que "modifié" (editedAt différent de sentAt) soit bien détecté.
    qint64 editedMs = QDateTime::currentMSecsSinceEpoch() / 1000 * 1000;
    const qint64 sentMs = toMs(msg.sentAt.toString());
    if (editedMs <= sentMs)
        editedMs = sentMs + 1000;
    msg.editedAt = std::chrono::system_clock::time_point(std::chrono::milliseconds(editedMs));
    msg.save();
    touch();
    return true;
}

bool MessageBridge::remove(int id)
{
    Message msg = Message::tms.get(id);
    if (msg.isNull() || toBool(msg.deleted.toString()))
        return false;
    User auth = msg.author.get();
    if (auth.isNull() || keyOf(auth.key().toString()) != m_me)
        return false;

    msg.text = std::string();
    msg.deleted = true;
    msg.save();
    touch();
    return true;
}
