#pragma once

#include <QObject>
#include <QVariantList>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QFile>
#include <QCryptographicHash>
#include <QTemporaryDir>
#include <QLockFile>
#include <memory>
#include "../runtime/ModelMemory.h"

class ModelManager;
class QNetworkReply;

class HuggingFaceCatalog : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList repositories READ repositories NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList files READ files NOTIFY catalogChanged)
    Q_PROPERTY(QString repository READ repository NOTIFY catalogChanged)
    Q_PROPERTY(QString license READ license NOTIFY catalogChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY catalogChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY catalogChanged)
    Q_PROPERTY(bool downloading READ downloading NOTIFY downloadChanged)
    Q_PROPERTY(bool installing READ installing NOTIFY downloadChanged)
    Q_PROPERTY(double progress READ progress NOTIFY downloadChanged)
    Q_PROPERTY(QString downloadName READ downloadName NOTIFY downloadChanged)
    Q_PROPERTY(QString downloadError READ downloadError NOTIFY downloadChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY downloadChanged)
    Q_PROPERTY(QString deviceMemory READ deviceMemory NOTIFY catalogChanged)
public:
    explicit HuggingFaceCatalog(ModelManager *manager, QObject *parent = nullptr);
    HuggingFaceCatalog(ModelManager *manager, const QString &downloadRoot,
                      const QUrl &endpoint, QObject *parent = nullptr);
    ~HuggingFaceCatalog() override;

    QVariantList repositories() const { return m_repositories; }
    QVariantList files() const { return m_files; }
    QString repository() const { return m_repository; }
    QString license() const { return m_license; }
    bool loading() const { return m_loading; }
    QString errorText() const { return m_error; }
    bool downloading() const { return bool(m_temp); }
    bool installing() const { return m_installing; }
    double progress() const;
    QString downloadName() const { return m_downloadName; }
    QString downloadError() const { return m_downloadError; }
    QString statusText() const { return m_status; }
    QString deviceMemory() const { return ModelMemory::deviceSummary(m_memory); }
    Q_INVOKABLE void search(const QString &query = QString());
    Q_INVOKABLE void loadFiles(const QString &repository);
    Q_INVOKABLE bool downloadFile(const QString &path, bool confirmMemoryRisk = false);
    Q_INVOKABLE QVariantMap assessFile(const QString &path) const;
    Q_INVOKABLE void refreshMemory();
    Q_INVOKABLE void cancelDownload();
signals:
    void catalogChanged();
    void downloadChanged();
    void installed(const QString &id);
protected:
    virtual ModelMemory::Snapshot memorySnapshot() const;
private:
    void requestMetadata(const QUrl &url, bool details, int redirects = 0);
    void stopMetadata();
    void startDownload(const QUrl &url);
    void readDownload();
    void finishDownload(const QString &error = QString());
    void refreshInstalledFiles();
    bool safeTransport(const QUrl &url) const;
    ModelManager *m_manager;
    QString m_root;
    QUrl m_endpoint;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_metadataReply, m_downloadReply;
    QTimer m_metadataTimer, m_downloadTimer;
    QByteArray m_json;
    QVariantList m_repositories, m_files;
    QString m_repository, m_revision, m_license, m_error;
    bool m_loading = false, m_installing = false;
    std::unique_ptr<QLockFile> m_lock;
    std::unique_ptr<QTemporaryDir> m_temp;
    QFile m_file;
    QCryptographicHash m_hash{QCryptographicHash::Sha256};
    QString m_downloadName, m_downloadError, m_status, m_expectedHash;
    qint64 m_expectedSize = 0, m_received = 0;
    int m_redirects = 0;
    ModelMemory::Snapshot m_memory;
};
