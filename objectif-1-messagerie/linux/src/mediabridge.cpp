#include "mediabridge.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>

MediaBridge::MediaBridge(QObject *parent)
    : QObject(parent)
{
}

QString MediaBridge::mediaDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/media";
    QDir().mkpath(dir);
    return dir;
}

QString MediaBridge::typeOf(const QString &fileName)
{
    static const QStringList images = { "jpg", "jpeg", "png", "gif", "webp", "bmp" };
    const QString ext = QFileInfo(fileName).suffix().toLower();
    return images.contains(ext) ? QStringLiteral("image") : QStringLiteral("video");
}

int MediaBridge::importMedia(const QString &source)
{
    if (source.trimmed().isEmpty())
        return 0;

    QUrl url(source);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : source;

    QFileInfo info(localPath);
    if (!info.exists() || !info.isFile())
        return 0;

    const QString copyName = QString::number(QDateTime::currentMSecsSinceEpoch()) + "_" + info.fileName();
    const QString destination = mediaDir() + "/" + copyName;
    if (!QFile::copy(localPath, destination))
        return 0;

    Media media;
    media.file = destination.toStdString();
    media.type = typeOf(info.fileName()).toStdString();
    media.label = info.fileName().toStdString();
    media.save();

    emit mediasChanged();
    return QString::fromStdString(media.key().toString()).toInt();
}

QString MediaBridge::mediaPath(int mediaId) const
{
    if (mediaId <= 0)
        return QString();
    Media media = Media::tms.get(mediaId);
    if (media.isNull())
        return QString();
    const QString file = QString::fromStdString(media.file.toString());
    if (file.isEmpty() || !QFileInfo::exists(file))
        return QString();
    return QUrl::fromLocalFile(file).toString();
}

QString MediaBridge::mediaType(int mediaId) const
{
    if (mediaId <= 0)
        return QString();
    Media media = Media::tms.get(mediaId);
    if (media.isNull())
        return QString();
    return QString::fromStdString(media.type.toString());
}

bool MediaBridge::removeMedia(int mediaId)
{
    if (mediaId <= 0)
        return false;
    Media media = Media::tms.get(mediaId);
    if (media.isNull())
        return false;
    const QString file = QString::fromStdString(media.file.toString());
    if (!file.isEmpty())
        QFile::remove(file);
    media.del();
    emit mediasChanged();
    return true;
}