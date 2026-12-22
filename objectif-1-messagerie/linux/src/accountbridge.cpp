#include "accountbridge.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonValue>
#include <QSettings>
#include <QUuid>
#include <chrono>
#include <vector>

static const char *SESSION_KEY = "session/userId";

static QSettings &settings()
{
    static QSettings s(QStringLiteral("TAMBOai"), QStringLiteral("NGoma"));
    return s;
}

static int keyOf(const std::string &key)
{
    return QString::fromStdString(key).toInt();
}

static qint64 toMs(const std::string &value)
{
    QString s = QString::fromStdString(value).trimmed();
    if (s.isEmpty() || s == QStringLiteral("0") || s == QStringLiteral("null"))
        return 0;
    // TModeler écrit l'heure LOCALE suivie d'un « Z » (format %Y-%m-%dT%H:%M:%SZ) : ce « Z » est trompeur.
    // On le retire pour que Qt lise la chaîne en heure locale, sinon l'heure affichée a une heure de décalage.
    if (s.endsWith(QLatin1Char('Z')))
        s.chop(1);
    QDateTime dt = QDateTime::fromString(s, Qt::ISODateWithMs);
    if (dt.isValid())
        return dt.toMSecsSinceEpoch();
    return s.toLongLong();
}

AccountBridge::AccountBridge(QObject *parent)
    : QObject(parent)
{
    // Un changement de profil (lot B) doit rafraîchir la propriété user.
    User::tms.onModelChange([this](std::vector<int>) {
        emit userChanged();
    });
}

bool AccountBridge::isDeleted(User &user)
{
    const QString s = QString::fromStdString(user.deleted.toString()).trimmed().toLower();
    return s == QStringLiteral("true") || s == QStringLiteral("1");
}

QVariantMap AccountBridge::toVariant(User &user)
{
    QVariantMap map;
    map[QStringLiteral("id")] = keyOf(user.key().toString());
    map[QStringLiteral("name")] = QString::fromStdString(user.name.toString());
    map[QStringLiteral("bio")] = QString::fromStdString(user.bio.toString());
    map[QStringLiteral("identifier")] = QString::fromStdString(user.identifier.toString());
    map[QStringLiteral("joinedAt")] = toMs(user.joinedAt.toString());
    return map;
}

QString AccountBridge::makeHash(const QString &password)
{
    const QString salt = QUuid::createUuid().toString(QUuid::Id128);
    const QByteArray digest = QCryptographicHash::hash((salt + password).toUtf8(), QCryptographicHash::Sha256).toHex();
    return salt + QLatin1Char('$') + QString::fromLatin1(digest);
}

bool AccountBridge::checkPassword(const QString &password, const QString &stored)
{
    const int sep = stored.indexOf(QLatin1Char('$'));
    if (sep <= 0)
        return false;
    const QString salt = stored.left(sep);
    const QByteArray digest = QCryptographicHash::hash((salt + password).toUtf8(), QCryptographicHash::Sha256).toHex();
    return QString::fromLatin1(digest) == stored.mid(sep + 1);
}

std::optional<User> AccountBridge::findByIdentifier(const QString &identifier) const
{
    const QString wanted = identifier.trimmed().toLower();
    auto all = User::tms.all();
    for (auto &u : all) {
        if (isDeleted(u))
            continue;
        if (QString::fromStdString(u.identifier.toString()).trimmed().toLower() == wanted)
            return u;
    }
    return std::nullopt;
}

void AccountBridge::setCurrent(int userId)
{
    m_me = userId;
    if (userId > 0)
        settings().setValue(QLatin1String(SESSION_KEY), userId);
    else
        settings().remove(QLatin1String(SESSION_KEY));
    settings().sync();
    emit userChanged();
}

int AccountBridge::me() const
{
    return m_me;
}

QVariant AccountBridge::user() const
{
    if (m_me <= 0)
        return QVariant::fromValue(QJsonValue(QJsonValue::Null));
    User u = User::tms.get(m_me);
    if (u.isNull() || isDeleted(u))
        return QVariant::fromValue(QJsonValue(QJsonValue::Null));
    return toVariant(u);
}

QVariant AccountBridge::restoreSession()
{
    const int saved = settings().value(QLatin1String(SESSION_KEY), 0).toInt();
    if (saved > 0) {
        User u = User::tms.get(saved);
        if (!u.isNull() && !isDeleted(u)) {
            setCurrent(saved);
            return toVariant(u);
        }
    }
    setCurrent(0);
    return QVariant::fromValue(QJsonValue(QJsonValue::Null));
}

QVariant AccountBridge::login(const QString &identifier, const QString &password)
{
    std::optional<User> found = findByIdentifier(identifier);
    if (!found || password.isEmpty()
        || !checkPassword(password, QString::fromStdString(found->passwordHash.toString())))
        return QVariant::fromValue(QJsonValue(QJsonValue::Null));
    User u = *found;
    setCurrent(keyOf(u.key().toString()));
    return toVariant(u);
}

QVariant AccountBridge::registerUser(const QString &name, const QString &identifier, const QString &password)
{
    const QString id = identifier.trimmed();
    if (id.isEmpty() || password.isEmpty())
        return QVariant::fromValue(QJsonValue(QJsonValue::Null));
    if (findByIdentifier(id))
        return QVariant::fromValue(QJsonValue(QJsonValue::Null));

    User u;
    u.identifier = id.toStdString();
    u.name = (name.trimmed().isEmpty() ? id : name.trimmed()).toStdString();
    u.bio = std::string();
    u.joinedAt = std::chrono::system_clock::now();
    u.deleted = false;
    u.passwordHash = makeHash(password).toStdString();
    u.save();

    setCurrent(keyOf(u.key().toString()));
    return toVariant(u);
}

void AccountBridge::logout()
{
    setCurrent(0);
}

bool AccountBridge::deleteAccount()
{
    if (m_me <= 0)
        return false;
    User u = User::tms.get(m_me);
    if (u.isNull())
        return false;
    u.deleted = true;
    u.passwordHash = std::string();
    u.save();
    setCurrent(0);
    return true;
}
