#include "reactionsbridge.h"
#include <vector>

static int keyOf(const std::string &key)
{
    return QString::fromStdString(key).toInt();
}

ReactionsBridge::ReactionsBridge(QObject *parent)
    : QObject(parent)
{
    Reaction::tms.onModelChange([this](std::vector<int>) {
        ++m_revision;
        emit reactionsChanged();
    });
}

int ReactionsBridge::me() const
{
    return m_me;
}

void ReactionsBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
    }
}

int ReactionsBridge::revision() const
{
    return m_revision;
}

bool ReactionsBridge::react(int messageId, const QString &emoji)
{
    const QString e = emoji.trimmed();
    if (e.isEmpty())
        return false;

    Message msg = Message::tms.get(messageId);
    User user = User::tms.get(m_me);
    if (msg.isNull() || user.isNull())
        return false;

    // Déjà réagi avec cet emoji ? Alors on retire la réaction.
    auto all = Reaction::tms.all();
    for (auto &r : all) {
        Message rm = r.message.get();
        User ru = r.user.get();
        if (rm.isNull() || ru.isNull())
            continue;
        if (keyOf(rm.key().toString()) == messageId
            && keyOf(ru.key().toString()) == m_me
            && QString::fromStdString(r.emoji.toString()) == e) {
            r.del();
            ++m_revision;
            emit reactionsChanged();
            return false;
        }
    }

    Reaction r;
    r.message = msg;
    r.user = user;
    r.emoji = e.toStdString();
    r.save();
    ++m_revision;
    emit reactionsChanged();
    return true;
}

QVariantMap ReactionsBridge::reactionsOf(int messageId) const
{
    QVariantMap counts;
    auto all = Reaction::tms.all();
    for (auto &r : all) {
        Message rm = r.message.get();
        if (rm.isNull() || keyOf(rm.key().toString()) != messageId)
            continue;
        const QString e = QString::fromStdString(r.emoji.toString());
        counts[e] = counts.value(e, 0).toInt() + 1;
    }
    return counts;
}

QVariantMap ReactionsBridge::reactionsForAll() const
{
    QVariantMap result;
    auto all = Reaction::tms.all();
    for (auto &r : all) {
        Message rm = r.message.get();
        if (rm.isNull())
            continue;
        const QString mid = rm.key().toString().empty() ? QString() : QString::fromStdString(rm.key().toString());
        if (mid.isEmpty())
            continue;
        const QString e = QString::fromStdString(r.emoji.toString());
        QVariantMap counts = result.value(mid).toMap();
        counts[e] = counts.value(e, 0).toInt() + 1;
        result[mid] = counts;
    }
    return result;
}
