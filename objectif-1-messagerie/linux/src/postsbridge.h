#ifndef POSTSBRIDGE_H
#define POSTSBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include "models.h"

// F1-16 lot F1 : publications (photo ou vidéo) avec légende.
// Une publication : { id, authorId, caption, mediaPath, time, edited, likes: [ids utilisateurs] }.
// Les "j'aime" sont ajoutés et retirés par LikesBridge ; ici on ne fait que les lister.
class PostsBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    // Incrémenté à chaque changement : à lire dans un binding QML pour le rafraîchir.
    Q_PROPERTY(int revision READ revision NOTIFY postsChanged)

public:
    explicit PostsBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);
    int revision() const;

    // Mêmes noms que MockBridge.
    // Toutes les publications non supprimées, la plus récente d'abord.
    Q_INVOKABLE QVariantList feed() const;
    Q_INVOKABLE QVariantList userPosts(int userId) const;
    // Renvoie l'id de la publication créée, 0 en cas d'échec (légende et média vides, utilisateur inconnu).
    // mediaPath : chemin ou adresse file:// du fichier choisi (facultatif).
    Q_INVOKABLE int publish(const QString &caption, const QString &mediaPath = QString());
    // Seul l'auteur peut modifier ou supprimer sa publication.
    Q_INVOKABLE bool editPost(int id, const QString &caption);
    Q_INVOKABLE bool removePost(int id);

signals:
    void meChanged();
    void postsChanged();

private:
    int m_me = 1;
    int m_revision = 0;

    void touch();
};

#endif // POSTSBRIDGE_H
