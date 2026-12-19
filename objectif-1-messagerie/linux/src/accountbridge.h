#ifndef ACCOUNTBRIDGE_H
#define ACCOUNTBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <optional>
#include "models.h"

// F1-16 lot A : comptes (inscription, connexion, session, déconnexion, suppression).
// Le mot de passe n'est jamais stocké en clair : User.passwordHash = "sel$SHA-256(sel+mot de passe)".
// Différence avec MockBridge : register() est un mot réservé en C++, la fonction s'appelle registerUser().
class AccountBridge : public QObject
{
    Q_OBJECT
    // Utilisateur connecté { id, name, bio, identifier, joinedAt } ou null si personne n'est connecté.
    Q_PROPERTY(QVariant user READ user NOTIFY userChanged)
    // Id de l'utilisateur connecté (0 si personne) : à donner aux autres ponts (propriété me).
    Q_PROPERTY(int me READ me NOTIFY userChanged)

public:
    explicit AccountBridge(QObject *parent = nullptr);

    QVariant user() const;
    int me() const;

    // Renvoient l'utilisateur connecté, ou null en cas d'échec (identifiant ou mot de passe incorrect,
    // identifiant déjà pris, champs vides).
    Q_INVOKABLE QVariant restoreSession();
    Q_INVOKABLE QVariant login(const QString &identifier, const QString &password);
    Q_INVOKABLE QVariant registerUser(const QString &name, const QString &identifier, const QString &password);
    Q_INVOKABLE void logout();
    // Supprime mon compte (suppression logique : deleted = true, mot de passe effacé) puis déconnecte.
    Q_INVOKABLE bool deleteAccount();

signals:
    void userChanged();

private:
    int m_me = 0;

    void setCurrent(int userId);
    static QVariantMap toVariant(User &user);
    static bool isDeleted(User &user);
    static QString makeHash(const QString &password);
    static bool checkPassword(const QString &password, const QString &stored);
    // Pas de valeur = identifiant introuvable (User() n'est pas "nul" dans TModeler : ne pas l'utiliser comme absence).
    std::optional<User> findByIdentifier(const QString &identifier) const;
};

#endif // ACCOUNTBRIDGE_H
