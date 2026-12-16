#include "messagebridge.h"
#include <QDateTime>
#include <chrono>
#include <vector>

MessageBridge::MessageBridge(QObject *parent)
: QObject(parent)
{
Message::tms.onModelChange([this](std::vector<int>) {
emit messagesChanged();
});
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

QVariantMap MessageBridge::messageToVariant(Message &msg) const
{
QVariantMap map;
map[QStringLiteral("id")] = QString::fromStdString(msg.key().toString()).toInt();

Conversation conv = msg.conversation.get();
map[QStringLiteral("conversationId")] = conv.isNull() ? 0 : QString::fromStdString(conv.key().toString()).toInt();

User auth = msg.author.get();
map[QStringLiteral("authorId")] = auth.isNull() ? 0 : QString::fromStdString(auth.key().toString()).toInt();

Message parent = msg.replyTo.get();
map[QStringLiteral("replyToId")] = parent.isNull() ? 0 : QString::fromStdString(parent.key().toString()).toInt();

QString delStr = QString::fromStdString(msg.deleted.toString()).trimmed().toLower();
bool isDeleted = (delStr == QStringLiteral("true") || delStr == QStringLiteral("1"));
map[QStringLiteral("deleted")] = isDeleted;
map[QStringLiteral("text")] = isDeleted ? QString() : QString::fromStdString(msg.text.toString());

QString sentStr = QString::fromStdString(msg.sentAt.toString());
qint64 sentMs = QDateTime::fromString(sentStr, Qt::ISODateWithMs).isValid()
? QDateTime::fromString(sentStr, Qt::ISODateWithMs).toMSecsSinceEpoch()
: sentStr.toLongLong();
map[QStringLiteral("time")] = sentMs;

QString editedStr = QString::fromStdString(msg.editedAt.toString()).trimmed();
bool hasEdited = !editedStr.isEmpty() && editedStr != QStringLiteral("0") && editedStr != QStringLiteral("null");
map[QStringLiteral("edited")] = hasEdited;
map[QStringLiteral("editedAt")] = editedStr;

return map;
}

QVariantList MessageBridge::messages() const
{
QVariantList list;
auto allMsgs = Message::tms.all();
for (auto &msg : allMsgs) {
list.append(messageToVariant(msg));
}
return list;
}

QVariantList MessageBridge::messagesOf(int conversationId) const
{
QVariantList list;
auto allMsgs = Message::tms.all();
for (auto &msg : allMsgs) {
Conversation conv = msg.conversation.get();
if (!conv.isNull() && QString::fromStdString(conv.key().toString()).toInt() == conversationId) {
list.append(messageToVariant(msg));
}
}
return list;
}

QVariantMap MessageBridge::lastMessage(int conversationId) const
{
QVariantList list = messagesOf(conversationId);
for (int i = list.size() - 1; i >= 0; --i) {
QVariantMap item = list.at(i).toMap();
if (!item.value(QStringLiteral("deleted")).toBool()) {
return item;
}
}
return QVariantMap();
}

void MessageBridge::send(int conversationId, const QString &text, int replyToId)
{
QString trimmed = text.trimmed();
if (trimmed.isEmpty())
return;

Conversation conv = Conversation::tms.getById(conversationId);
User author = User::tms.getById(m_me);
if (conv.isNull() || author.isNull())
return;

Message msg;
msg.conversation = conv;
msg.author = author;
msg.text = trimmed.toStdString();
msg.sentAt = std::chrono::system_clock::now();
msg.deleted = false;

if (replyToId > 0) {
Message parent = Message::tms.getById(replyToId);
if (!parent.isNull()) {
msg.replyTo = parent;
}
}

msg.save();
emit messagesChanged();
}

bool MessageBridge::edit(int id, const QString &text)
{
QString trimmed = text.trimmed();
if (trimmed.isEmpty())
return false;

Message msg = Message::tms.getById(id);
QString delStr = QString::fromStdString(msg.deleted.toString()).trimmed().toLower();
bool isDeleted = (delStr == QStringLiteral("true") || delStr == QStringLiteral("1"));
if (msg.isNull() || isDeleted)
return false;

User auth = msg.author.get();
if (auth.isNull() || QString::fromStdString(auth.key().toString()).toInt() != m_me)
return false;

msg.text = trimmed.toStdString();
msg.editedAt = std::chrono::system_clock::now();
msg.save();
emit messagesChanged();
return true;
}

bool MessageBridge::remove(int id)
{
Message msg = Message::tms.getById(id);
QString delStr = QString::fromStdString(msg.deleted.toString()).trimmed().toLower();
bool isDeleted = (delStr == QStringLiteral("true") || delStr == QStringLiteral("1"));
if (msg.isNull() || isDeleted)
return false;

User auth = msg.author.get();
if (auth.isNull() || QString::fromStdString(auth.key().toString()).toInt() != m_me)
return false;

msg.text = "";
msg.deleted = true;
msg.save();
emit messagesChanged();
return true;
}
