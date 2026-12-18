
#ifndef MODELS_H

#define MODELS_H


#include <QObject>


#include <model/TModel.hpp>

// TModeler C++ (Eclipse) : mêmes packages qu'en Kotlin (ai.tambo.tmodeler.*)
using namespace ai::tambo::tmodeler;


// Modèle d'exemple TModeler.

class Note : public TModel<Note> {

TM_SCHEMA(Note, "ngoma.models", TF(title), TF(content))


TextField title;

TextField content;

};


class User : public TModel<User> {

TM_SCHEMA(User, "ngoma.models", TF(identifier), TF(name), TF(bio), TF(joinedAt), TF(deleted), TF(passwordHash))


TextField identifier;

TextField name;

TextField bio;

TimeField joinedAt;

BoolField deleted;

// Mot de passe : "sel$empreinte" (SHA-256 salé), jamais le mot de passe en clair.
TextField passwordHash;

};


class Conversation : public TModel<Conversation> {

TM_SCHEMA(Conversation, "ngoma.models", TF(title), TF(isGroup), TF(createdAt))


TextField title;

BoolField isGroup;

TimeField createdAt;

};


class Participant : public TModel<Participant> {
    TM_SCHEMA(Participant, "ngoma.models", TF(conversation), TF(user), TF(isPinned), TF(isMuted), TF(isArchived), TF(lastReadAt))

    ModelField<Conversation> conversation;
    ModelField<User> user;
    BoolField isPinned;
    BoolField isMuted;
    BoolField isArchived;
    TimeField lastReadAt;
};


class Message : public TModel<Message> {

TM_SCHEMA(Message, "ngoma.models", TF(conversation), TF(author), TF(replyTo), TF(text), TF(sentAt), TF(editedAt), TF(deleted))


ModelField<Conversation> conversation;

ModelField<User> author;

ModelField<Message> replyTo;

TextField text;

TimeField sentAt;

TimeField editedAt;

BoolField deleted;

};


class Reaction : public TModel<Reaction> {

TM_SCHEMA(Reaction, "ngoma.models", TF(message), TF(user), TF(emoji))


ModelField<Message> message;

ModelField<User> user;

TextField emoji;

};


class Media : public TModel<Media> {
    TM_SCHEMA(Media, "ngoma.models", TF(file), TF(type), TF(label))

    TextField file;
    TextField type;
    TextField label;
};


class Post : public TModel<Post> {
    TM_SCHEMA(Post, "ngoma.models", TF(author), TF(text), TF(media), TF(createdAt), TF(editedAt), TF(deleted))

    ModelField<User> author;
    TextField text;
    ModelField<Media> media;
    TimeField createdAt;
    TimeField editedAt;
    BoolField deleted;
};


class Comment : public TModel<Comment> {

TM_SCHEMA(Comment, "ngoma.models", TF(post), TF(author), TF(parent), TF(text), TF(createdAt), TF(editedAt), TF(deleted))


ModelField<Post> post;

ModelField<User> author;

ModelField<Comment> parent;

TextField text;

TimeField createdAt;

TimeField editedAt;

BoolField deleted;

};


// "J'aime" sur un commentaire (une ligne = un utilisateur qui aime un commentaire).
class CommentLike : public TModel<CommentLike> {

TM_SCHEMA(CommentLike, "ngoma.models", TF(comment), TF(user), TF(createdAt))


ModelField<Comment> comment;

ModelField<User> user;

TimeField createdAt;

};


class Like : public TModel<Like> {

TM_SCHEMA(Like, "ngoma.models", TF(post), TF(user), TF(createdAt))


ModelField<Post> post;

ModelField<User> user;

TimeField createdAt;

};


// Incrémenter pour repartir d'une base vide.

constexpr int NGOMA_DB_VERSION = 6;


void initTModeler();


#endif // MODELS_H

