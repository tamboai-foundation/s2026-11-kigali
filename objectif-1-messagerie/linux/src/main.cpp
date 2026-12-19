#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "viewmodels.hpp"
#include "mediabridge.h"
#include "conversationsbridge.h"
#include "likesbridge.h"
#include "usersbridge.h"
#include "reactionsbridge.h"
#include "accountbridge.h"
#include "commentsbridge.h"
#include "messagebridge.h"
#include "postsbridge.h"

int main(int argc, char *argv[])
{
    initTModeler();

    QGuiApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/ngoma.png"));
    QQuickStyle::setStyle("Basic");

    // ViewModel d'exemple, utilisable en QML : import models 1.0
    qmlRegisterType<NoteViewModel>("models", 1, 0, "NoteViewModel");
    qmlRegisterType<MediaBridge>("models", 1, 0, "MediaBridge");
    qmlRegisterType<ConversationsBridge>("models", 1, 0, "ConversationsBridge");
    qmlRegisterType<LikesBridge>("models", 1, 0, "LikesBridge");
    qmlRegisterType<UsersBridge>("models", 1, 0, "UsersBridge");
    qmlRegisterType<ReactionsBridge>("models", 1, 0, "ReactionsBridge");
    qmlRegisterType<AccountBridge>("models", 1, 0, "AccountBridge");
    qmlRegisterType<CommentsBridge>("models", 1, 0, "CommentsBridge");
    qmlRegisterType<MessageBridge>("models", 1, 0, "MessageBridge");
    qmlRegisterType<PostsBridge>("models", 1, 0, "PostsBridge");

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("ai.tambo.foundation.ngoma", "Main");

    return app.exec();
}
