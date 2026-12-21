#ifndef REACTIONSBRIDGE_H
#define REACTIONSBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include "models.h"

// F1-16 lot E : réactions (emoji) sur les messages.
// Une réaction = (message, utilisateur, emoji). Réagir deux fois avec le même emoji
// retire la réaction (bascule), comme sur les messageries usuelles.
class ReactionsBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    // Incrémenté à chaque changement : à lire dans un binding QML pour le rafraîchir.
    Q_PROPERTY(int revision READ revision NOTIFY reactionsChanged)

public:
    explicit ReactionsBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);
    int revision() const;

    // Même nom que MockBridge.react(id, emoji) : bascule ma réaction. Renvoie true si elle est ajoutée.
    Q_INVOKABLE bool react(int messageId, const QString &emoji);
    // { "👍": 2, "❤️": 1 } : nombre de réactions par emoji pour ce message.
    Q_INVOKABLE QVariantMap reactionsOf(int messageId) const;
    // Toutes les réactions en un seul chargement de la table : { "<messageId>": { emoji: nombre } }.
    Q_INVOKABLE QVariantMap reactionsForAll() const;

signals:
    void meChanged();
    void reactionsChanged();

private:
    int m_me = 1;
    int m_revision = 0;
};

#endif // REACTIONSBRIDGE_H
