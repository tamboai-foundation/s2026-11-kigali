#ifndef MEDIABRIDGE_H
#define MEDIABRIDGE_H

#include <QObject>
#include <QString>
#include "models.h"

class MediaBridge : public QObject
{
    Q_OBJECT

public:
    explicit MediaBridge(QObject *parent = nullptr);

    Q_INVOKABLE int importMedia(const QString &source);
    Q_INVOKABLE QString mediaPath(int mediaId) const;
    Q_INVOKABLE QString mediaType(int mediaId) const;
    Q_INVOKABLE bool removeMedia(int mediaId);

signals:
    void mediasChanged();

private:
    QString mediaDir() const;
    static QString typeOf(const QString &fileName);
};

#endif // MEDIABRIDGE_H