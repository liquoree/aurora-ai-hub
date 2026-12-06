#include <QtQuick>
#include <auroraapp.h>
#include "../core/models/ModelManager.h"
#include "../core/runtime/RuntimeManager.h"
#include "../core/chat/ChatStore.h"
#include "../core/chat/ChatSession.h"
#include "../core/integrations/dbus/ChatApi.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    application->setOrganizationName(QStringLiteral("ru.auroraaihub"));
    application->setApplicationName(QStringLiteral("aurora_ai_hub"));

    ModelManager modelManager;
    RuntimeManager runtime(QStringLiteral(AURORA_LLAMA_PATH));
    ChatStore chatStore(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + QStringLiteral("/chats.sqlite"));
    ChatSession chatSession(&modelManager, &runtime, &chatStore);
    ChatApi chatApi(&chatSession, &chatStore);
    if (!chatApi.registerOnBus()) {
        qWarning() << "Failed to register Aurora AI Hub D-Bus API:"
                   << QDBusConnection::sessionBus().lastError().message();
    }
    QObject::connect(application.data(), &QGuiApplication::applicationStateChanged, &chatSession,
                     [&chatSession](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive) chatSession.flushDrafts();
    });
    QScopedPointer<QQuickView> view(Aurora::Application::createView());
    view->rootContext()->setContextProperty(QStringLiteral("modelManager"), &modelManager);
    view->rootContext()->setContextProperty(QStringLiteral("chatSession"), &chatSession);
    view->setSource(Aurora::Application::pathTo(QStringLiteral("qml/aurora-ai-hub.qml")));
    view->show();

    return application->exec();
}
