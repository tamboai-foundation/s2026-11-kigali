#ifndef CONVERSATIONSBRIDGE_H
#define CONVERSATIONSBRIDGE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include "models.h"

class ConversationsBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    Q_PROPERTY(QVariantList conversations READ conversations NOTIFY conversationsChanged)

public:
    explicit ConversationsBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);

    QVariantList conversations() const;
    // Vraie copie JS (la propriété est relue à chaque élément côté QML).
    Q_INVOKABLE QVariantList allConversations() const { return conversations(); }

    Q_INVOKABLE void markRead(int id);
    Q_INVOKABLE void setPinned(int id, bool value);
    Q_INVOKABLE void setMuted(int id, bool value);
    Q_INVOKABLE void setArchived(int id, bool value);
    Q_INVOKABLE int createConversation(const QString &title);

signals:
    void meChanged();
    void conversationsChanged();

private:
    int m_me = 1;

    Participant myParticipant(int conversationId) const;
    int unreadCount(int conversationId, qint64 lastReadMs) const;
};

#endif // CONVERSATIONSBRIDGE_H
