#include "likesbridge.h"

#include <QString>
#include <chrono>
#include <vector>

namespace {

int keyOf(const std::string &key)
{
    return QString::fromStdString(key).toInt();
}

bool isDeleted(Post &post)
{
    const QString value = QString::fromStdString(post.deleted.toString()).trimmed().toLower();
    return value == QStringLiteral("true") || value == QStringLiteral("1");
}

} // namespace

LikesBridge::LikesBridge(QObject *parent)
    : QObject(parent)
{
    Like::tms.onModelChange([this](std::vector<int>) {
        ++m_revision;
        emit likesChanged();
    });
}

int LikesBridge::me() const
{
    return m_me;
}

void LikesBridge::setMe(int userId)
{
    if (m_me != userId) {
        m_me = userId;
        emit meChanged();
        ++m_revision;
        emit likesChanged();
    }
}

int LikesBridge::revision() const
{
    return m_revision;
}

bool LikesBridge::toggleLike(int postId)
{
    if (postId <= 0 || m_me <= 0)
        return false;

    Post post = Post::tms.getById(postId);
    User user = User::tms.getById(m_me);
    if (post.isNull() || isDeleted(post) || user.isNull())
        return false;

    bool alreadyLiked = false;
    auto allLikes = Like::tms.all();
    for (auto &entry : allLikes) {
        Post likedPost = entry.post.get();
        User liker = entry.user.get();
        if (!likedPost.isNull() && !liker.isNull()
            && keyOf(likedPost.key().toString()) == postId
            && keyOf(liker.key().toString()) == m_me) {
            entry.del();
            alreadyLiked = true;
        }
    }

    if (alreadyLiked)
        return false;

    Like entry;
    entry.post = post;
    entry.user = user;
    entry.createdAt = std::chrono::system_clock::now();
    entry.save();
    return true;
}

QVariantList LikesBridge::likesOf(int postId) const
{
    QVariantList userIds;
    if (postId <= 0)
        return userIds;

    auto allLikes = Like::tms.all();
    for (auto &entry : allLikes) {
        Post post = entry.post.get();
        User user = entry.user.get();
        if (post.isNull() || user.isNull() || keyOf(post.key().toString()) != postId)
            continue;

        const int userId = keyOf(user.key().toString());
        if (!userIds.contains(userId))
            userIds.append(userId);
    }
    return userIds;
}
