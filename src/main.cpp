#include <QtQuick>
#include <auroraapp.h>
#include "../core/models/ModelManager.h"
#include "../core/models/HuggingFaceCatalog.h"
#include "../core/runtime/RuntimeManager.h"
#include "../core/chat/ChatStore.h"
#include "../core/chat/ChatSession.h"
#include "../core/integrations/intents/SummarizeIntentService.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    application->setOrganizationName(QStringLiteral("ru.auroraaihub"));
    application->setApplicationName(QStringLiteral("aurora_ai_hub"));

    ModelManager modelManager;
    HuggingFaceCatalog catalog(&modelManager);
    LlamaRuntimeManager runtime(QStringLiteral(AURORA_LLAMA_PATH));
    ChatStore chatStore(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + QStringLiteral("/chats.sqlite"));
    ChatSession chatSession(&modelManager, &runtime, &chatStore);
    SummarizeIntentService summarizeService(&runtime, &chatSession);
    if (!summarizeService.start())
        qWarning() << "Could not register summarize intents:" << summarizeService.errorText();
    QObject::connect(application.data(), &QGuiApplication::applicationStateChanged, &chatSession,
                     [&chatSession](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive) chatSession.flushDrafts();
    });
    const bool showInterface = !application->arguments().contains(QStringLiteral("/no-gui"));
    QScopedPointer<QQuickView> view;
    if (showInterface) {
        view.reset(Aurora::Application::createView());
        view->rootContext()->setContextProperty(QStringLiteral("modelManager"), &modelManager);
        view->rootContext()->setContextProperty(QStringLiteral("huggingFaceCatalog"), &catalog);
        view->rootContext()->setContextProperty(QStringLiteral("chatSession"), &chatSession);
        view->setSource(Aurora::Application::pathTo(QStringLiteral("qml/aurora-ai-hub.qml")));
        view->show();
    }

    return application->exec();
}
