#include "messagebridge.h"
#include <QDateTime>

MessageBridge::MessageBridge(QObject *parent)
: QObject(parent)
{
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

int MessageBridge::indexOfMessage(int id) const
{
for (int i = 0; i < m_messages.size(); ++i) {
QVariantMap item = m_messages.at(i).toMap();
if (item.value(QStringLiteral("id")).toInt() == id) {
return i;
}
}
return -1;
}

QVariantList MessageBridge::messages() const
{
return m_messages;
}

QVariantList MessageBridge::messagesOf(int conversationId) const
{
QVariantList result;
for (const QVariant &v : m_messages) {
QVariantMap item = v.toMap();
if (item.value(QStringLiteral("conversationId")).toInt() == conversationId) {
result.append(item);
}
}
return result;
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
return QVariantMap{};
}

void MessageBridge::send(int conversationId, const QString &text, int replyToId)
{
QString trimmed = text.trimmed();
if (trimmed.isEmpty()) {
return;
}

const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
QVariantMap msg;
msg.insert(QStringLiteral("id"), m_nextId++);
msg.insert(QStringLiteral("conversationId"), conversationId);
msg.insert(QStringLiteral("authorId"), m_me);
msg.insert(QStringLiteral("replyToId"), replyToId);
msg.insert(QStringLiteral("deleted"), false);
msg.insert(QStringLiteral("text"), trimmed);
msg.insert(QStringLiteral("time"), nowMs);
msg.insert(QStringLiteral("edited"), false);
msg.insert(QStringLiteral("editedAt"), QString());

m_messages.append(msg);
emit messagesChanged();
}

bool MessageBridge::edit(int id, const QString &text)
{
QString trimmed = text.trimmed();
if (trimmed.isEmpty()) {
return false;
}

int idx = indexOfMessage(id);
if (idx < 0) {
return false;
}

QVariantMap msg = m_messages.at(idx).toMap();
if (msg.value(QStringLiteral("deleted")).toBool()) {
return false;
}

msg.insert(QStringLiteral("text"), trimmed);
msg.insert(QStringLiteral("edited"), true);
msg.insert(QStringLiteral("editedAt"),
QDateTime::fromMSecsSinceEpoch(QDateTime::currentMSecsSinceEpoch()).toString(Qt::ISODateWithMs));
m_messages[idx] = msg;
emit messagesChanged();
return true;
}

bool MessageBridge::remove(int id)
{
int idx = indexOfMessage(id);
if (idx < 0) {
return false;
}

QVariantMap msg = m_messages.at(idx).toMap();
if (msg.value(QStringLiteral("deleted")).toBool()) {
return false;
}

msg.insert(QStringLiteral("text"), QString());
msg.insert(QStringLiteral("deleted"), true);
m_messages[idx] = msg;
emit messagesChanged();
return true;
}
