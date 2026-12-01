#pragma once

#include <QObject>
#include <QVariantList>
#include <QFile>
#include <QTemporaryFile>
#include <QCryptographicHash>
#include <QLockFile>
#include <QTimer>
#include <QUrl>
#include <memory>

class ModelManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList models READ models NOTIFY modelsChanged)
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(double progress READ progress NOTIFY importChanged)
    Q_PROPERTY(QString importName READ importName NOTIFY importChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY messageChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY messageChanged)
    Q_PROPERTY(bool recoveryNeeded READ recoveryNeeded NOTIFY messageChanged)
public:
    explicit ModelManager(QObject *parent = nullptr);
    explicit ModelManager(const QString &storageRoot, QObject *parent = nullptr);
    ~ModelManager() override;

    QVariantList models() const;
    bool importing() const { return m_importing; }
    double progress() const { return m_total ? double(m_copied) / m_total : 0; }
    QString importName() const { return m_importName; }
    QString errorText() const { return m_error; }
    QString statusText() const { return m_status; }
    Q_INVOKABLE bool importFile(const QUrl &url);
    Q_INVOKABLE void cancelImport();
    Q_INVOKABLE bool removeModel(const QString &id);
    Q_INVOKABLE bool togglePin(const QString &id);
    Q_INVOKABLE bool recoverIndex();
    bool recoveryNeeded() const;
    bool verifyModel(const QString &id);

signals:
    void modelsChanged();
    void importChanged();
    void messageChanged();
    void importFinished(bool success, const QString &id);
    void verificationFinished(const QString &id, bool success);

protected:
    virtual qint64 availableBytes() const;

private:
    void initialize();
    void copyChunk();
    void commitImport();
    void recoverNext();
    void recoverChunk();
    void finish(bool success, const QString &message, const QString &id = QString());
    bool fail(const QString &message);
    bool save(const QVariantList &records);
    QString modelPath(const QString &id) const;
    QString m_root;
    QVariantList m_records;
    QString m_error, m_status, m_storageError, m_importName;
    bool m_importing = false;
    qint64 m_total = 0, m_copied = 0;
    QVariantMap m_pending;
    QByteArray m_header;
    QFile m_source;
    QFile m_existing;
    QString m_verificationId;
    bool m_verifyingDuplicate = false;
    bool m_recovering = false, m_hasUnindexed = false;
    QStringList m_recoveryQueue;
    QString m_recoveryError;
    QVariantList m_recovered;
    int m_recoverySkipped = 0;
    QCryptographicHash m_existingHash{QCryptographicHash::Sha256};
    std::unique_ptr<QTemporaryFile> m_temp;
    std::unique_ptr<QLockFile> m_lock;
    QCryptographicHash m_hash;
    QTimer m_timer;
};
