#ifndef MESSAGEBRIDGE_H
#define MESSAGEBRIDGE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include "models.h"

class MessageBridge : public QObject
{
Q_OBJECT
Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)

public:
explicit MessageBridge(QObject *parent = nullptr);

int me() const;
void setMe(int userId);

QVariantList messages() const;

Q_INVOKABLE QVariantList messagesOf(int conversationId) const;
Q_INVOKABLE QVariantMap lastMessage(int conversationId) const;
Q_INVOKABLE void send(int conversationId, const QString &text, int replyToId = 0);
Q_INVOKABLE bool edit(int id, const QString &text);
Q_INVOKABLE bool remove(int id);

signals:
void meChanged();
void messagesChanged();

private:
int m_me = 1;
QVariantMap messageToVariant(Message &msg) const;
};

#endif // MESSAGEBRIDGE_H
