#ifndef MESSAGEBRIDGE_H
#define MESSAGEBRIDGE_H

#include <QObject>
#include <QHash>
#include <string>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include "models.h"

// F1-16 lot D : messages d'une conversation (envoi, réponse, modification, suppression).
// Un message : { id, conversationId, authorId, text, time, replyToId, edited, editedAt, deleted }.
// Lot écrit par Brayan (PR #11 et #13), repris et corrigé par le Team Lead.
class MessageBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    // Incrémenté à chaque changement : à lire dans un binding QML pour le rafraîchir.
    Q_PROPERTY(int revision READ revision NOTIFY messagesChanged)

public:
    explicit MessageBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);
    int revision() const;

    QVariantList messages() const;
    // Même contenu que la propriété messages, mais renvoyé comme une vraie copie JS (la propriété est relue à chaque élément côté QML).
    Q_INVOKABLE QVariantList allMessages() const { return messages(); }

    // Mêmes noms que MockBridge.
    Q_INVOKABLE QVariantList messagesOf(int conversationId) const;
    // Dernier message non supprimé de la conversation, ou null s'il n'y en a pas.
    Q_INVOKABLE QVariant lastMessage(int conversationId) const;
    Q_INVOKABLE void send(int conversationId, const QString &text, int replyToId = 0);
    // Seul l'auteur peut modifier ou supprimer son message.
    Q_INVOKABLE bool edit(int id, const QString &text);
    Q_INVOKABLE bool remove(int id);

signals:
    void meChanged();
    void messagesChanged();

private:
    int m_me = 1;
    int m_revision = 0;

    // Les relations d'un message (conversation, auteur, replyTo) ne changent jamais après sa création, mais leur lecture
    // via TModeler est coûteuse. On les garde en mémoire, validées par sentAt (au cas où un identifiant serait réutilisé).
    struct Relations { int conversationId = 0; int authorId = 0; int replyToId = 0; std::string sentAt; };
    mutable QHash<int, Relations> m_relations;

    QVariantMap messageToVariant(Message &msg) const;
    void touch();
};

#endif // MESSAGEBRIDGE_H
