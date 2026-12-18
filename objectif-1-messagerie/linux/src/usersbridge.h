#ifndef USERSBRIDGE_H
#define USERSBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include "models.h"

// F1-16 lot B : personnes et profil (annuaire, fiche d'une personne, modification de mon profil)
// et petits utilitaires partagés par les écrans (authorName, timeAgo).
class UsersBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    // Incrémenté à chaque changement : à lire dans un binding QML pour le rafraîchir.
    Q_PROPERTY(int revision READ revision NOTIFY usersChanged)

public:
    explicit UsersBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);
    int revision() const;

    // Mêmes noms que MockBridge.
    Q_INVOKABLE QVariantList users(const QString &query = QString()) const;
    Q_INVOKABLE QVariantMap userById(int id) const;
    Q_INVOKABLE QString authorName(int id) const;
    Q_INVOKABLE bool updateProfile(const QString &name, const QString &bio);
    Q_INVOKABLE QString timeAgo(double timeMs) const;

signals:
    void meChanged();
    void usersChanged();

private:
    int m_me = 1;
    int m_revision = 0;

    static QVariantMap toVariant(User &user);
    static bool isDeleted(User &user);
};

#endif // USERSBRIDGE_H
