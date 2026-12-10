#include <QtQuick>
#include <auroraapp.h>
#include <QDebug>
#include "SummarizeController.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    application->setOrganizationName(QStringLiteral("ru.auroraaihub"));
    application->setApplicationName(QStringLiteral("sut"));

    const bool mockMode = application->arguments().contains(QStringLiteral("--mock"));
    SummarizeController controller(mockMode);
    QScopedPointer<QQuickView> view(Aurora::Application::createView());
    view->rootContext()->setContextProperty(QStringLiteral("summarizer"), &controller);
    view->setSource(Aurora::Application::pathTo(QStringLiteral("qml/sut.qml")));
    if (view->status() == QQuickView::Error) {
        for (const QQmlError &error : view->errors()) qWarning() << error;
    }
    view->show();
    return application->exec();
}