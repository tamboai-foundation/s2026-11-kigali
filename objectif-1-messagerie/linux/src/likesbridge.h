#ifndef LIKESBRIDGE_H
#define LIKESBRIDGE_H

#include <QObject>
#include <QVariantList>
#include "models.h"

class LikesBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int me READ me WRITE setMe NOTIFY meChanged)
    Q_PROPERTY(int revision READ revision NOTIFY likesChanged)

public:
    explicit LikesBridge(QObject *parent = nullptr);

    int me() const;
    void setMe(int userId);
    int revision() const;

    // Bascule mon Like. Renvoie true si le Like est ajouté.
    Q_INVOKABLE bool toggleLike(int postId);
    Q_INVOKABLE QVariantList likesOf(int postId) const;

signals:
    void meChanged();
    void likesChanged();

private:
    int m_me = 0;
    int m_revision = 0;
};

#endif // LIKESBRIDGE_H
