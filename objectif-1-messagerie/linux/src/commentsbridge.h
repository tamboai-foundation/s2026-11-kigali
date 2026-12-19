#ifndef COMMENTSBRIDGE_H
#define COMMENTSBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include "models.h"

// F1-16 lot G2 : commentaires et réponses sur les publications, avec "j'aime" sur un commentaire.
// Un commentaire : { id, postId, authorId, text, time, parentId, edited, deleted, likes: [ids utilisateurs] }.
// Une réponse a parentId = id du commentaire parent (0 pour un commentaire racine).
class CommentsBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    // Incrémenté à chaque changement : à lire dans un binding QML pour le rafraîchir.
    Q_PROPERTY(int revision READ revision NOTIFY commentsChanged)

public:
    explicit CommentsBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);
    int revision() const;

    // Mêmes noms que MockBridge.
    Q_INVOKABLE QVariantList commentsOf(int postId) const;
    Q_INVOKABLE int commentCount(int postId) const;
    // Renvoie l'id du commentaire créé, 0 en cas d'échec (texte vide, publication ou parent introuvable).
    Q_INVOKABLE int addComment(int postId, const QString &text, int parentId = 0);
    // Seul l'auteur peut modifier ou supprimer son commentaire.
    Q_INVOKABLE bool editComment(int id, const QString &text);
    Q_INVOKABLE bool removeComment(int id);
    // Bascule mon "j'aime" ; renvoie true si le commentaire est maintenant aimé.
    Q_INVOKABLE bool toggleCommentLike(int id);

signals:
    void meChanged();
    void commentsChanged();

private:
    int m_me = 1;
    int m_revision = 0;

    void touch();
};

#endif // COMMENTSBRIDGE_H
