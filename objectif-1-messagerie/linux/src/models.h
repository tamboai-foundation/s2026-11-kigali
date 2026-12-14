#ifndef MODELS_H
#define MODELS_H

#include <QObject>

#include <model/TModel.hpp>

class Note : public TModel<Note> {
    TM_SCHEMA(Note, "ngoma.models", TF(title), TF(content))

    TextField title;
    TextField content;
};

class User : public TModel<User> {
    TM_SCHEMA(User, "ngoma.models",
              TF(name), TF(phone), TF(email), TF(passwordHash),
              TF(description), TF(createdAt))

    TextField name;
    TextField phone;
    TextField email;
    TextField passwordHash;
    TextField description;
    TimeField createdAt;
};

class Media : public TModel<Media> {
    TM_SCHEMA(Media, "ngoma.models", TF(file), TF(type), TF(label))

    TextField file;
    TextField type;
    TextField label;
};

class Conversation : public TModel<Conversation> {
    TM_SCHEMA(Conversation, "ngoma.models",
              TF(name), TF(isGroup), TF(createdAt))

    TextField name;
    BoolField isGroup;
    TimeField createdAt;
};

class Participant : public TModel<Participant> {
    TM_SCHEMA(Participant, "ngoma.models",
              TF(user), TF(conversation),
              TF(isPinned), TF(isArchived), TF(isMuted),
              TF(lastReadAt), TF(joinedAt))

    ModelField<User> user;
    ModelField<Conversation> conversation;
    BoolField isPinned;
    BoolField isArchived;
    BoolField isMuted;
    TimeField lastReadAt;
    TimeField joinedAt;
};

class Message : public TModel<Message> {
    TM_SCHEMA(Message, "ngoma.models",
              TF(conversation), TF(sender), TF(content),
              TF(medias), TF(sentAt))

    ModelField<Conversation> conversation;
    ModelField<User> sender;
    TextField content;
    ListField<Media> medias;
    TimeField sentAt;
};

class Post : public TModel<Post> {
    TM_SCHEMA(Post, "ngoma.models",
              TF(author), TF(caption), TF(medias), TF(createdAt))

    ModelField<User> author;
    TextField caption;
    ListField<Media> medias;
    TimeField createdAt;
};

class Comment : public TModel<Comment> {
    TM_SCHEMA(Comment, "ngoma.models",
              TF(author), TF(post), TF(content), TF(createdAt))

    ModelField<User> author;
    ModelField<Post> post;
    TextField content;
    TimeField createdAt;
};

class Reply : public TModel<Reply> {
    TM_SCHEMA(Reply, "ngoma.models",
              TF(author), TF(comment), TF(content), TF(createdAt))

    ModelField<User> author;
    ModelField<Comment> comment;
    TextField content;
    TimeField createdAt;
};

class Like : public TModel<Like> {
    TM_SCHEMA(Like, "ngoma.models",
              TF(user), TF(post), TF(comment), TF(createdAt))

    ModelField<User> user;
    ModelField<Post> post;
    ModelField<Comment> comment;
    TimeField createdAt;
};

class Session : public TModel<Session> {
    TM_SCHEMA(Session, "ngoma.models",
              TF(currentUser), TF(activeConversation))

    ModelField<User> currentUser;
    ModelField<Conversation> activeConversation;
};

constexpr int NGOMA_DB_VERSION = 2;

void initTModeler();

#endif