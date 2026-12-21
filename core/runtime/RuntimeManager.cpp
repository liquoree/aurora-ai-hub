#include "RuntimeManager.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QThread>
#include <QTcpServer>
#include <QUuid>
#ifdef Q_OS_LINUX
#include <sys/prctl.h>
#include <signal.h>
#include <unistd.h>
#endif

RuntimeProcess::RuntimeProcess()
{
#ifdef Q_OS_LINUX
    m_parentPid = ::getpid();
#endif
}

#ifdef Q_OS_LINUX
void RuntimeProcess::setupChildProcess()
{
    // обработчик между fork и exec использует только системные вызовы.
    if (::prctl(PR_SET_PDEATHSIG, SIGKILL) != 0 || ::getppid() != m_parentPid) ::_exit(125);
}
#endif

LlamaRuntimeManager::LlamaRuntimeManager(const QString &binary, QObject *parent)
    : QObject(parent), m_binary(binary)
{
    m_poll.setInterval(300);
    m_deadline.setSingleShot(true);
    m_killTimer.setSingleShot(true);
    connect(&m_poll, &QTimer::timeout, this, &LlamaRuntimeManager::probe);
    connect(&m_deadline, &QTimer::timeout, this, [this]() {
        fail(tr("Модель не успела загрузиться за 120 секунд. Проверьте размер модели и свободную память."));
    });
    connect(&m_killTimer, &QTimer::timeout, &m_process, &QProcess::kill);
    connect(&m_process, &QProcess::readyReadStandardError, this, [this]() {
        m_log = (m_log + m_process.readAllStandardError()).right(8192);
    });
    connect(&m_process, &QProcess::readyReadStandardOutput, this, [this]() {
        m_process.readAllStandardOutput();
    });
    connect(&m_process, &QProcess::started, this, [this]() { m_poll.start(); probe(); });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) fail(tr("Не удалось запустить движок: %1").arg(m_process.errorString()));
    });
    connect(&m_process, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus) {
        m_poll.stop();
        m_deadline.stop();
        m_killTimer.stop();
        if (m_probe) {
            if (!m_probe->isFinished()) m_probe->abort();
            if (m_probe) { m_probe->deleteLater(); m_probe.clear(); }
        }
        if (m_state == QStringLiteral("stopping")) setState(QStringLiteral("stopped"));
        else if (m_state != QStringLiteral("error")) {
            fail(tr("Движок завершился (код %1). Возможно, модель несовместима или недостаточно памяти.").arg(code));
        }
    });
}

LlamaRuntimeManager::~LlamaRuntimeManager()
{
    if (m_probe) { m_probe->disconnect(this); if (!m_probe->isFinished()) m_probe->abort(); }
    if (m_process.state() != QProcess::NotRunning) {
        m_process.terminate();
        if (!m_process.waitForFinished(1500)) { m_process.kill(); m_process.waitForFinished(1500); }
    }
}

void LlamaRuntimeManager::setState(const QString &state)
{
    m_state = state;
    emit changed();
}

bool LlamaRuntimeManager::start(const QString &id, const QString &path)
{
    if (m_process.state() != QProcess::NotRunning) return false;
    m_modelId = id;
    m_error.clear();
    m_hasTemplate = false;
    m_healthy = false;
    m_contextSize = ModelMemory::ContextTokens;
    m_log.clear();
    if (!QFileInfo(m_binary).isExecutable()) {
        fail(tr("Бинарник llama-server отсутствует или недоступен. Установите полный RPM приложения."));
        return false;
    }
    if (!QFileInfo(path).isFile()) { fail(tr("Файл модели отсутствует.")); return false; }
    const QVariantMap memory = ModelMemory::assess(QFileInfo(path).size(), memorySnapshot(), m_contextSize);
    if (!memory.value(QStringLiteral("canStart")).toBool()) {
        fail(tr("Запуск заблокирован для защиты памяти устройства. ")
             + memory.value(QStringLiteral("description")).toString());
        return false;
    }
    QTcpServer reservation;
    if (!reservation.listen(QHostAddress::LocalHost, 0)) {
        fail(tr("Не удалось выделить локальный порт.")); return false;
    }
    const quint16 port = reservation.serverPort();
    reservation.close();
    m_endpoint = QUrl(QStringLiteral("http://127.0.0.1:%1").arg(port));
    m_key = QUuid::createUuid().toString().remove('{').remove('}').remove('-').toLatin1();
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LLAMA_API_KEY"), QString::fromLatin1(m_key));
    m_process.setProcessEnvironment(environment);
    m_process.setProgram(m_binary);
    const int inferenceThreads = qBound(1, QThread::idealThreadCount(), 4);
    m_process.setArguments({QStringLiteral("-m"), path, QStringLiteral("-c"), QString::number(contextSize()),
                           QStringLiteral("-t"), QString::number(inferenceThreads),
                           QStringLiteral("-ngl"), QStringLiteral("0"),
                           QStringLiteral("--reasoning"), QStringLiteral("off"),
                           QStringLiteral("-b"), QStringLiteral("128"), QStringLiteral("-ub"), QStringLiteral("128"),
                           QStringLiteral("--parallel"), QStringLiteral("1"), QStringLiteral("--host"),
                           QStringLiteral("127.0.0.1"), QStringLiteral("--port"), QString::number(port)});
    setState(QStringLiteral("starting"));
    m_deadline.start(120000);
    m_process.start();
    return true;
}

ModelMemory::Snapshot LlamaRuntimeManager::memorySnapshot() const
{
    return ModelMemory::systemMemory();
}

void LlamaRuntimeManager::probe()
{
    if (m_state != QStringLiteral("starting") || m_probe) return;
    // после health проверяем props с ключом процесса, чтобы не принять чужой сервер на занятом порту.
    const bool checkingHealth = !m_healthy;
    QNetworkRequest request(m_endpoint.resolved(QUrl(checkingHealth ? QStringLiteral("/health")
                                                                 : QStringLiteral("/props"))));
    request.setRawHeader("Authorization", "Bearer " + m_key);
    m_probe = m_network.get(request);
    QNetworkReply *reply = m_probe;
    QTimer::singleShot(2000, reply, [reply]() { if (!reply->isFinished()) reply->abort(); });
    connect(reply, &QNetworkReply::finished, this, [this, reply, checkingHealth]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject props = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply == m_probe) m_probe.clear();
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200;
        const bool ready = ok && !checkingHealth && props.contains(QStringLiteral("default_generation_settings"));
        if (ok && checkingHealth && props.value(QStringLiteral("status")).toString() == QStringLiteral("ok"))
            m_healthy = true;
        reply->deleteLater();
        if (m_state == QStringLiteral("starting") && ready && m_process.state() == QProcess::Running) {
            m_contextSize = props.value(QStringLiteral("default_generation_settings"))
                    .toObject().value(QStringLiteral("n_ctx")).toInt();
            if (m_contextSize < 32) {
                fail(tr("Движок не сообщил поддерживаемый размер контекста модели.")); return;
            }
            m_hasTemplate = !props.value(QStringLiteral("chat_template")).toString().isEmpty();
            m_poll.stop();
            m_deadline.stop();
            setState(QStringLiteral("running"));
        }
    });
}

void LlamaRuntimeManager::stop()
{
    m_poll.stop();
    m_deadline.stop();
    if (m_probe) { m_probe->abort(); }
    if (m_process.state() == QProcess::NotRunning) { m_error.clear(); setState(QStringLiteral("stopped")); return; }
    setState(QStringLiteral("stopping"));
    m_process.terminate();
    m_killTimer.start(3000);
}

void LlamaRuntimeManager::fail(const QString &message)
{
    m_poll.stop();
    m_deadline.stop();
    m_error = message;
    setState(QStringLiteral("error"));
    if (m_process.state() != QProcess::NotRunning) { m_process.terminate(); m_killTimer.start(3000); }
}
