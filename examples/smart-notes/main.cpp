#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QDBusInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QUrl>

class NotesController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString result READ result NOTIFY resultChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
public:
    explicit NotesController(QObject *parent = nullptr) : QObject(parent) {}
    bool busy() const { return m_busy; }
    QString result() const { return m_result; }
    QString error() const { return m_error; }
    Q_INVOKABLE void summarize(const QString &text)
    {
        if (m_busy) return;
        m_result.clear();
        m_error.clear();
        emit resultChanged();
        emit errorChanged();
        QDBusInterface api(QStringLiteral("ru.auroraaihub.aurora_ai_hub"),
                           QStringLiteral("/org/auroraaihub/Chat"),
                           QStringLiteral("ru.auroraaihub.aurora_ai_hub"));
        if (!api.isValid()) {
            m_error = tr("Aurora AI Hub не запущен или API недоступен.");
            emit errorChanged();
            return;
        }
        setBusy(true);
        QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(
            api.asyncCall(QStringLiteral("summarize"), text), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
            QDBusPendingReply<QString> reply = *call;
            if (reply.isError()) m_error = reply.error().message();
            else m_result = reply.value();
            call->deleteLater();
            setBusy(false);
            emit resultChanged();
            emit errorChanged();
        });
    }
signals:
    void busyChanged();
    void resultChanged();
    void errorChanged();
private:
    void setBusy(bool busy) { if (m_busy == busy) return; m_busy = busy; emit busyChanged(); }
    bool m_busy = false;
    QString m_result, m_error;
};

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("ru.auroraaihub"));
    app.setApplicationName(QStringLiteral("smart_notes"));
    NotesController controller;
    QQuickView view;
    view.rootContext()->setContextProperty(QStringLiteral("notesController"), &controller);
    view.setSource(QUrl(QStringLiteral("qrc:/SmartNotes.qml")));
    view.show();
    return app.exec();
}

#include "main.moc"
