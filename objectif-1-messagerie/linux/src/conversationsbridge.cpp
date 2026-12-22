#include "conversationsbridge.h"
#include <QDateTime>
#include <chrono>
#include <vector>

static int keyOf(const std::string &key)
{
    return QString::fromStdString(key).toInt();
}

static bool toBool(const std::string &value)
{
    QString s = QString::fromStdString(value).trimmed().toLower();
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

ConversationsBridge::ConversationsBridge(QObject *parent)
    : QObject(parent)
{
    Participant::tms.onModelChange([this](std::vector<int>) {
        emit conversationsChanged();
    });
    Conversation::tms.onModelChange([this](std::vector<int>) {
        emit conversationsChanged();
    });
    Message::tms.onModelChange([this](std::vector<int>) {
        emit conversationsChanged();
    });
}

int ConversationsBridge::me() const
{
    return m_me;
}

void ConversationsBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
        emit conversationsChanged();
    }
}

QVariantList ConversationsBridge::conversations() const
{
    QVariantList list;
    auto allParticipants = Participant::tms.all();
    for (auto &p : allParticipants) {
        User user = p.user.get();
        if (user.isNull() || keyOf(user.key().toString()) != m_me)
            continue;

        Conversation conv = p.conversation.get();
        if (conv.isNull())
            continue;

        int convId = keyOf(conv.key().toString());

        QVariantMap map;
        map[QStringLiteral("id")] = convId;
        map[QStringLiteral("title")] = QString::fromStdString(conv.title.toString());
        map[QStringLiteral("pinned")] = toBool(p.isPinned.toString());
        map[QStringLiteral("muted")] = toBool(p.isMuted.toString());
        map[QStringLiteral("archived")] = toBool(p.isArchived.toString());
        map[QStringLiteral("unread")] = unreadCount(convId, toMs(p.lastReadAt.toString()));
        list.append(map);
    }
    return list;
}

Participant ConversationsBridge::myParticipant(int conversationId) const
{
    auto allParticipants = Participant::tms.all();
    for (auto &p : allParticipants) {
        User user = p.user.get();
        Conversation conv = p.conversation.get();
        if (!user.isNull() && !conv.isNull()
            && keyOf(user.key().toString()) == m_me
            && keyOf(conv.key().toString()) == conversationId) {
            return p;
        }
    }
    return Participant();
}

int ConversationsBridge::unreadCount(int conversationId, qint64 lastReadMs) const
{
    int count = 0;
    auto allMsgs = Message::tms.all();
    for (auto &msg : allMsgs) {
        Conversation conv = msg.conversation.get();
        if (conv.isNull() || keyOf(conv.key().toString()) != conversationId)
            continue;
        if (toBool(msg.deleted.toString()))
            continue;
        User author = msg.author.get();
        if (!author.isNull() && keyOf(author.key().toString()) == m_me)
            continue;
        if (toMs(msg.sentAt.toString()) > lastReadMs)
            count++;
    }
    return count;
}

void ConversationsBridge::markRead(int id)
{
    Participant p = myParticipant(id);
    if (p.isNull() || p.key().empty())
        return;
    p.lastReadAt = std::chrono::system_clock::now();
    p.save();
    emit conversationsChanged();
}

void ConversationsBridge::setPinned(int id, bool value)
{
    Participant p = myParticipant(id);
       if (p.isNull() || p.key().empty())
        return;
    p.isPinned = value;
    p.save();
    emit conversationsChanged();
}

void ConversationsBridge::setMuted(int id, bool value)
{
    Participant p = myParticipant(id);
       if (p.isNull() || p.key().empty())
        return;
    p.isMuted = value;
    p.save();
    emit conversationsChanged();
}

void ConversationsBridge::setArchived(int id, bool value)
{
    Participant p = myParticipant(id);
       if (p.isNull() || p.key().empty())
        return;
    p.isArchived = value;
    p.save();
    emit conversationsChanged();
}

int ConversationsBridge::createConversation(const QString &title)
{
    QString trimmed = title.trimmed();
    if (trimmed.isEmpty())
        return 0;

    User user = User::tms.get(m_me);
    if (user.isNull())
        return 0;

    Conversation conv;
    conv.title = trimmed.toStdString();
    conv.isGroup = false;
    conv.createdAt = std::chrono::system_clock::now();
    conv.save();

    Participant p;
    p.conversation = conv;
    p.user = user;
    p.isPinned = false;
    p.isMuted = false;
    p.isArchived = false;
    p.lastReadAt = std::chrono::system_clock::now();
    p.save();

    emit conversationsChanged();
    return keyOf(conv.key().toString());
}
