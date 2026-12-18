#include "usersbridge.h"
#include <QDateTime>
#include <vector>

static int keyOf(const std::string &key)
{
    return QString::fromStdString(key).toInt();
}

UsersBridge::UsersBridge(QObject *parent)
    : QObject(parent)
{
    User::tms.onModelChange([this](std::vector<int>) {
        ++m_revision;
        emit usersChanged();
    });
}

int UsersBridge::me() const
{
    return m_me;
}

void UsersBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
    }
}

int UsersBridge::revision() const
{
    return m_revision;
}

bool UsersBridge::isDeleted(User &user)
{
    const QString s = QString::fromStdString(user.deleted.toString()).trimmed().toLower();
    return s == QStringLiteral("true") || s == QStringLiteral("1");
}

QVariantMap UsersBridge::toVariant(User &user)
{
    QVariantMap map;
    map[QStringLiteral("id")] = keyOf(user.key().toString());
    map[QStringLiteral("name")] = QString::fromStdString(user.name.toString());
    map[QStringLiteral("bio")] = QString::fromStdString(user.bio.toString());
    map[QStringLiteral("identifier")] = QString::fromStdString(user.identifier.toString());
    return map;
}

QVariantList UsersBridge::users(const QString &query) const
{
    const QString q = query.trimmed().toLower();
    QVariantList list;
    auto all = User::tms.all();
    for (auto &u : all) {
        if (isDeleted(u))
            continue;
        QVariantMap map = toVariant(u);
        if (!q.isEmpty()
            && !map.value(QStringLiteral("name")).toString().toLower().contains(q)
            && !map.value(QStringLiteral("bio")).toString().toLower().contains(q))
            continue;
        list.append(map);
    }
    return list;
}

QVariantMap UsersBridge::userById(int id) const
{
    User u = User::tms.get(id);
    if (u.isNull() || isDeleted(u))
        return QVariantMap();
    return toVariant(u);
}

QString UsersBridge::authorName(int id) const
{
    User u = User::tms.get(id);
    if (u.isNull() || isDeleted(u))
        return QStringLiteral("Utilisateur");
    const QString name = QString::fromStdString(u.name.toString());
    return name.isEmpty() ? QStringLiteral("Utilisateur") : name;
}

bool UsersBridge::updateProfile(const QString &name, const QString &bio)
{
    User u = User::tms.get(m_me);
    if (u.isNull() || isDeleted(u))
        return false;

    const QString newName = name.trimmed();
    if (!newName.isEmpty())
        u.name = newName.toStdString();
    u.bio = bio.trimmed().toStdString();
    u.save();
    ++m_revision;
    emit usersChanged();
    return true;
}

QString UsersBridge::timeAgo(double timeMs) const
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 s = qMax<qint64>(1, qRound64((now - static_cast<qint64>(timeMs)) / 1000.0));
    if (s < 60)
        return QStringLiteral("à l'instant");
    if (s < 3600)
        return QStringLiteral("il y a %1 min").arg(qRound64(s / 60.0));
    if (s < 86400)
        return QStringLiteral("il y a %1 h").arg(qRound64(s / 3600.0));
    return QStringLiteral("il y a %1 j").arg(qRound64(s / 86400.0));
}
