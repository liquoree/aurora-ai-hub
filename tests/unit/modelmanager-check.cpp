#include "../../core/models/ModelManager.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QDebug>
#include <stdexcept>
#include <functional>
#include <QProcess>
#include <cstdlib>
#include <QDataStream>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

namespace {
void require(bool result, const char *expression, int line)
{
    if (!result) throw std::runtime_error(QString("line %1: %2").arg(line).arg(expression).toStdString());
}
void waitForImport(ModelManager &manager)
{
    QElapsedTimer timer;
    timer.start();
    while (manager.importing() && timer.elapsed() < 10000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(!manager.importing(), "import timeout", __LINE__);
}
#define QVERIFY(expression) require(bool(expression), #expression, __LINE__)
#define QCOMPARE(actual, expected) require((actual) == (expected), #actual " == " #expected, __LINE__)
#define QTRY_VERIFY(expression) do { waitForImport(manager); QVERIFY(expression); } while (false)

QByteArray fixture()
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("GGUF", 4);
    stream << quint32(3) << quint64(1) << quint64(0);
    bytes.append(QByteArray(1024 * 1024, 'x'));
    return bytes;
}
bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}
QStringList artifacts(const QString &root)
{
    return QDir(root).entryList(QStringList() << "*.gguf" << "*.part", QDir::Files);
}
class NoSpaceManager : public ModelManager
{
public:
    explicit NoSpaceManager(const QString &path) : ModelManager(path) {}
protected:
    qint64 availableBytes() const override { return 0; }
};
}

class ModelManagerTest : public QObject
{
public:
    void importPersistDuplicatePinRemove()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString root = directory.path() + "/models";
        const QString source = directory.path() + "/model.gguf";
        const QByteArray bytes = fixture();
        QVERIFY(writeFile(source, bytes));
        QString id;
        {
            ModelManager manager(root);
            int complete = 0;
            bool success = false;
            connect(&manager, &ModelManager::importFinished, &manager, [&](bool ok, const QString &) { ++complete; success = ok; });
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            QCOMPARE(complete, 1);
            QVERIFY(success);
            QCOMPARE(manager.models().size(), 1);
            const QVariantMap row = manager.models().first().toMap();
            id = row.value("id").toString();
            QCOMPARE(id, QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()));
            QCOMPARE(row.value("sizeBytes").toString().toLongLong(), qint64(bytes.size()));
            QVERIFY(row.value("available").toBool());
            QVERIFY(QFile::remove(source));
            QVERIFY(QFileInfo::exists(row.value("filePath").toString()));
            const QString alternate = directory.path() + "/renamed.gguf";
            QVERIFY(writeFile(alternate, bytes));
            QVERIFY(manager.importFile(QUrl::fromLocalFile(alternate)));
            QTRY_VERIFY(!manager.importing());
            QVERIFY(manager.errorText().contains("SHA-256"));
            QCOMPARE(manager.models().size(), 1);
            QCOMPARE(artifacts(root).size(), 1);
            QVERIFY(manager.togglePin(id));
        }
        {
            ModelManager manager(root);
            QCOMPARE(manager.models().size(), 1);
            QCOMPARE(manager.models().first().toMap().value("id").toString(), id);
            QVERIFY(manager.models().first().toMap().value("pinned").toBool());
            QVERIFY(manager.removeModel(id));
            QVERIFY(manager.models().isEmpty());
            QVERIFY(artifacts(root).isEmpty());
        }
        ModelManager empty(root);
        QVERIFY(empty.models().isEmpty());
    }

    void invalidHeader()
    {
        QList<QByteArray> cases;
        cases << QByteArray() << QByteArray("this is not a gguf file........................") << fixture().left(20);
        QByteArray unsupported = fixture(); unsupported[4] = 1;
        cases << unsupported;
        QByteArray absurd = fixture(); for (int i = 8; i < 16; ++i) absurd[i] = char(255);
        cases << absurd;
        QByteArray emptyTensors = fixture(); emptyTensors[8] = 0;
        cases << emptyTensors;
        QByteArray bigEndian = fixture(); bigEndian[4] = 0; bigEndian[7] = 3;
        cases << bigEndian;
        for (const QByteArray &bytes : cases) {
        QTemporaryDir directory;
        const QString source = directory.path() + "/invalid.gguf";
        QVERIFY(writeFile(source, bytes));
        const QString root = directory.path() + "/models";
        ModelManager manager(root);
        QVERIFY(!manager.importFile(QUrl::fromLocalFile(source)));
        QVERIFY(!manager.errorText().isEmpty());
        QVERIFY(manager.models().isEmpty());
        QVERIFY(artifacts(root).isEmpty());
        }
    }

    void cancelAndRetry()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models";
        const QString source = directory.path() + "/model.gguf";
        QVERIFY(writeFile(source, fixture()));
        ModelManager manager(root);
        const QMetaObject::Connection cancel = connect(&manager, &ModelManager::importChanged, &manager, [&]() {
            if (manager.importing() && manager.progress() > 0) manager.cancelImport();
        });
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QVERIFY(manager.models().isEmpty());
        QVERIFY(artifacts(root).isEmpty());
        QVERIFY(QFileInfo::exists(source));
        disconnect(cancel);
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        manager.cancelImport();
        QVERIFY(artifacts(root).isEmpty());
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(manager.models().size(), 1);
    }

    void noSpaceAndMissingFile()
    {
        QTemporaryDir directory;
        const QString source = directory.path() + "/model.gguf";
        QVERIFY(writeFile(source, fixture()));
        const QString root = directory.path() + "/models";
        NoSpaceManager manager(root);
        QVERIFY(!manager.importFile(QUrl::fromLocalFile(source)));
        QVERIFY(!manager.errorText().isEmpty());
        QVERIFY(artifacts(root).isEmpty());
        QVERIFY(!manager.importFile(QUrl::fromLocalFile(directory.path() + "/missing.gguf")));
        QVERIFY(!manager.importFile(QUrl("https://example.invalid/model.gguf")));
    }

    void failedManifestRollsBack()
    {
        QTemporaryDir directory;
        const QString source = directory.path() + "/model.gguf";
        QVERIFY(writeFile(source, fixture()));
        const QString root = directory.path() + "/models";
        ModelManager manager(root);
        QVERIFY(QDir().mkdir(root + "/index.json"));
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QVERIFY(manager.models().isEmpty());
        QVERIFY(!manager.errorText().isEmpty());
        QVERIFY(artifacts(root).isEmpty());
        QVERIFY(QDir().rmdir(root + "/index.json"));
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(manager.models().size(), 1);
    }

    void interruptedAndCorruptStorage()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models";
        QVERIFY(QDir().mkpath(root));
        const QString orphan = root + "/" + QString(64, 'a') + ".gguf";
        QVERIFY(writeFile(orphan, fixture()));
        QVERIFY(writeFile(root + "/import-stale.part", "partial"));
        {
            ModelManager manager(root);
            QCOMPARE(artifacts(root).size(), 1);
            QVERIFY(QFileInfo::exists(orphan));
            QVERIFY(!QFileInfo::exists(root + "/import-stale.part"));
            ModelManager second(root);
            QVERIFY(!second.errorText().isEmpty());
        }
        QVERIFY(writeFile(orphan, fixture()));
        QVERIFY(writeFile(root + "/index.json", "broken json"));
        ModelManager corrupted(root);
        QVERIFY(!corrupted.errorText().isEmpty());
        QVERIFY(QFileInfo::exists(orphan));
        QVERIFY(!corrupted.importFile(QUrl::fromLocalFile(orphan)));
    }

    void changedSourceAndMissingStoredFile()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models";
        const QString source = directory.path() + "/model.gguf";
        QVERIFY(writeFile(source, fixture()));
        {
            ModelManager manager(root);
            const QMetaObject::Connection truncate = connect(&manager, &ModelManager::importChanged, &manager, [&]() {
                if (manager.importing() && manager.progress() > 0) { QFile f(source); QVERIFY(f.open(QIODevice::WriteOnly)); }
            });
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            QVERIFY(manager.models().isEmpty());
            QVERIFY(artifacts(root).isEmpty());
            disconnect(truncate);
            QVERIFY(writeFile(source, fixture()));
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            QVERIFY(QFile::remove(manager.models().first().toMap().value("filePath").toString()));
        }
        ModelManager manager(root);
        QCOMPARE(manager.models().size(), 1);
        QVERIFY(!manager.models().first().toMap().value("available").toBool());
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(manager.models().size(), 1);
        QVERIFY(manager.models().first().toMap().value("available").toBool());
    }

    void processCrashRecovery()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models";
        const QString source = directory.path() + "/.gguf";
        QVERIFY(writeFile(source, fixture()));
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(), QStringList() << "--interrupt-import" << root << source);
        QVERIFY(child.waitForFinished(10000));
        QCOMPARE(child.exitStatus(), QProcess::NormalExit);
        QCOMPARE(child.exitCode(), 0);
        // на linux qt может использовать безымянный файл: после аварии видимого .part тогда нет.
        const QStringList leftovers = artifacts(root);
        QVERIFY(leftovers.size() <= 1);
        for (const QString &file : leftovers)
            QVERIFY(file.startsWith("import-") && file.endsWith(".part"));
        QVERIFY(!QFileInfo::exists(root + "/index.json"));
        ModelManager manager(root);
        QVERIFY(manager.errorText().isEmpty());
        QVERIFY(manager.models().isEmpty());
        QVERIFY(artifacts(root).isEmpty());
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QVERIFY(!manager.models().first().toMap().value("name").toString().isEmpty());
    }

    void missingIndexPreservesFiles()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models";
        const QString source = directory.path() + "/model.gguf";
        QVERIFY(writeFile(source, fixture()));
        QString stored;
        {
            ModelManager manager(root);
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            stored = manager.models().first().toMap().value("filePath").toString();
        }
        QVERIFY(QFile::remove(root + "/index.json"));
        {
            ModelManager manager(root);
            QVERIFY(QFileInfo::exists(stored));
            QVERIFY(!manager.errorText().isEmpty());
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            QCOMPARE(manager.models().size(), 1);
        }
        ModelManager restored(root);
        QCOMPARE(restored.models().size(), 1);
        QVERIFY(QFileInfo::exists(stored));
    }

    void sameSizeCorruptionRepair()
    {
        QTemporaryDir directory;
        const QString source = directory.path() + "/model.gguf";
        const QByteArray bytes = fixture();
        QVERIFY(writeFile(source, bytes));
        ModelManager manager(directory.path() + "/models");
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        const QVariantMap row = manager.models().first().toMap();
        const QString stored = row.value("filePath").toString(), id = row.value("id").toString();
        {
            QFile corrupt(stored);
            QVERIFY(corrupt.open(QIODevice::ReadWrite));
            QVERIFY(corrupt.seek(100));
            QCOMPARE(corrupt.write("z", 1), qint64(1));
        }
        bool valid = true;
        connect(&manager, &ModelManager::verificationFinished, &manager,
                [&](const QString &, bool success) { valid = success; });
        QVERIFY(manager.verifyModel(id));
        QTRY_VERIFY(!manager.importing());
        QVERIFY(!valid);
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QFile repaired(stored);
        QVERIFY(repaired.open(QIODevice::ReadOnly));
        QCOMPARE(repaired.readAll(), bytes);
        QVERIFY(manager.verifyModel(id));
        QTRY_VERIFY(!manager.importing());
        QVERIFY(valid);
    }

    void recoverWithoutOriginal()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models", source = directory.path() + "/original.gguf";
        QVERIFY(writeFile(source, fixture()));
        QString id;
        {
            ModelManager manager(root);
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            id = manager.models().first().toMap().value("id").toString();
        }
        QVERIFY(QFile::remove(source));
        QVERIFY(writeFile(root + "/index.json", "broken index"));
        ModelManager manager(root);
        QVERIFY(manager.recoveryNeeded());
        QVERIFY(manager.recoverIndex());
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(manager.models().size(), 1);
        QCOMPARE(manager.models().first().toMap().value("id").toString(), id);
        QVERIFY(!manager.recoveryNeeded());
        QCOMPARE(QDir(root).entryList(QStringList() << "index.json.backup-*").size(), 1);
    }

    void actualStoriesModel()
    {
        const QString source = QString::fromLocal8Bit(qgetenv("GGUF_TEST_MODEL"));
        QVERIFY(!source.isEmpty());
        QTemporaryDir directory;
        ModelManager manager(directory.path() + "/models");
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(manager.models().size(), 1);
        QCOMPARE(manager.models().first().toMap().value("id").toString(),
                 QString("047bf46455a544931cff6fef14d7910154c56afbc23ab1c5e56a72e69912c04b"));
    }

    void lockedStorageRejectsWritesAndReopens()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models", source = directory.path() + "/model.gguf";
        QVERIFY(writeFile(source, fixture()));
        QString id;
        {
            ModelManager manager(root);
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            id = manager.models().first().toMap().value("id").toString();
            QFile index(root + "/index.json");
            QVERIFY(index.open(QIODevice::ReadOnly));
            const QByteArray before = index.readAll();
            index.close();
            ModelManager second(root);
            QVERIFY(!second.errorText().isEmpty());
            QVERIFY(!second.importFile(QUrl::fromLocalFile(source)));
            QVERIFY(!second.removeModel(id));
            QVERIFY(!second.togglePin(id));
            QVERIFY(!second.verifyModel(id));
            QVERIFY(!second.recoverIndex());
            QVERIFY(index.open(QIODevice::ReadOnly));
            QCOMPARE(index.readAll(), before);
            QCOMPARE(manager.models().size(), 1);
            QCOMPARE(artifacts(root).size(), 1);
        }
        ModelManager reopened(root);
        QVERIFY(reopened.errorText().isEmpty());
        QVERIFY(reopened.togglePin(id));
        QVERIFY(reopened.models().first().toMap().value("pinned").toBool());
    }

    void verificationCancellationPreservesModel()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models", source = directory.path() + "/model.gguf";
        const QByteArray bytes = fixture();
        QVERIFY(writeFile(source, bytes));
        ModelManager manager(root);
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        const QString id = manager.models().first().toMap().value("id").toString();
        int finished = 0;
        bool valid = true;
        QString verifiedId;
        connect(&manager, &ModelManager::verificationFinished, &manager,
                [&](const QString &value, bool success) { ++finished; valid = success; verifiedId = value; });
        QVERIFY(!manager.verifyModel("../outside"));
        QVERIFY(manager.verifyModel(id));
        QVERIFY(!manager.verifyModel(id));
        QVERIFY(!manager.importFile(QUrl::fromLocalFile(source)));
        QVERIFY(!manager.togglePin(id));
        QVERIFY(!manager.removeModel(id));
        manager.cancelImport();
        QCOMPARE(finished, 1);
        QCOMPARE(verifiedId, id);
        QVERIFY(!valid && !manager.importing());
        QFile stored(root + "/" + id + ".gguf");
        QVERIFY(stored.open(QIODevice::ReadOnly));
        QCOMPARE(stored.readAll(), bytes);
        QCOMPARE(manager.models().size(), 1);
        QVERIFY(manager.verifyModel(id));
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(finished, 2);
        QVERIFY(valid);
    }

    void recoveryPreservesMetadataAndInvalidFiles()
    {
        QTemporaryDir directory;
        const QString root = directory.path() + "/models", source = directory.path() + "/named-model.gguf";
        const QByteArray bytes = fixture();
        QVERIFY(writeFile(source, bytes));
        QString id;
        {
            ModelManager manager(root);
            QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
            QTRY_VERIFY(!manager.importing());
            id = manager.models().first().toMap().value("id").toString();
            QVERIFY(manager.togglePin(id));
        }
        const QString corrupt = root + "/" + QString(64, '0') + ".gguf";
        QVERIFY(writeFile(corrupt, bytes)); // корректный заголовок, но имя не совпадает с хешем.
        QFile index(root + "/index.json");
        QVERIFY(index.open(QIODevice::ReadOnly));
        const QByteArray previousIndex = index.readAll();
        index.close();
        {
            ModelManager manager(root);
            QVERIFY(manager.recoveryNeeded());
            QVERIFY(manager.recoverIndex());
            QTRY_VERIFY(!manager.importing());
            QCOMPARE(manager.models().size(), 1);
            const QVariantMap row = manager.models().first().toMap();
            QCOMPARE(row.value("id").toString(), id);
            QCOMPARE(row.value("name").toString(), QString("named-model"));
            QVERIFY(row.value("pinned").toBool());
            QVERIFY(manager.recoveryNeeded());
            QFile preserved(corrupt);
            QVERIFY(preserved.open(QIODevice::ReadOnly));
            QCOMPARE(preserved.readAll(), bytes);
            const QStringList backups = QDir(root).entryList(QStringList() << "index.json.backup-*");
            QCOMPARE(backups.size(), 1);
            QFile backup(root + "/" + backups.first());
            QVERIFY(backup.open(QIODevice::ReadOnly));
            QCOMPARE(backup.readAll(), previousIndex);
        }
        ModelManager reopened(root);
        QCOMPARE(reopened.models().size(), 1);
        QVERIFY(reopened.models().first().toMap().value("pinned").toBool());
        QVERIFY(QFileInfo::exists(corrupt));
    }

    void ggufV2UnicodePath()
    {
        QTemporaryDir directory;
        const QString source = directory.path() + QString::fromUtf8("/модель с пробелами.gguf");
        QByteArray bytes = fixture();
        bytes[4] = 2;
        QVERIFY(writeFile(source, bytes));
        ModelManager manager(directory.path() + "/models");
        QVERIFY(manager.importFile(QUrl::fromLocalFile(source)));
        QTRY_VERIFY(!manager.importing());
        QCOMPARE(manager.models().size(), 1);
        const QVariantMap row = manager.models().first().toMap();
        QCOMPARE(row.value("ggufVersion").toInt(), 2);
        QCOMPARE(row.value("name").toString(), QString::fromUtf8("модель с пробелами"));
        QCOMPARE(row.value("id").toString(), QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()));
        QVERIFY(row.value("available").toBool());
    }
};

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    if (application.arguments().value(1) == "--interrupt-import") {
        ModelManager manager(application.arguments().value(2));
        QObject::connect(&manager, &ModelManager::importChanged, &manager, [&]() {
            if (manager.importing() && manager.progress() > 0 && manager.progress() < 1) std::_Exit(0);
        });
        if (!manager.importFile(QUrl::fromLocalFile(application.arguments().value(3)))) return 1;
        return application.exec();
    }
    ModelManagerTest tests;
    const QList<QPair<QString, std::function<void()> > > cases = {
        {"import/persist/duplicate/pin/remove", [&]() { tests.importPersistDuplicatePinRemove(); }},
        {"invalid headers (7 variants)", [&]() { tests.invalidHeader(); }},
        {"cancel and retry", [&]() { tests.cancelAndRetry(); }},
        {"no space and inaccessible input", [&]() { tests.noSpaceAndMissingFile(); }},
        {"manifest failure rollback", [&]() { tests.failedManifestRollsBack(); }},
        {"interruption recovery, lock, corrupt index", [&]() { tests.interruptedAndCorruptStorage(); }},
        {"changed source, missing file, repair", [&]() { tests.changedSourceAndMissingStoredFile(); }},
        {"process crash recovery and dot filename", [&]() { tests.processCrashRecovery(); }},
        {"actual stories260K SHA-256", [&]() { tests.actualStoriesModel(); }},
        {"missing index preserves files and allows reimport", [&]() { tests.missingIndexPreservesFiles(); }},
        {"same-size corruption verification and repair", [&]() { tests.sameSizeCorruptionRepair(); }},
        {"recover corrupt index without original file", [&]() { tests.recoverWithoutOriginal(); }},
        {"locked storage rejects writes and reopens", [&]() { tests.lockedStorageRejectsWritesAndReopens(); }},
        {"verification cancellation preserves model and permits retry", [&]() { tests.verificationCancellationPreservesModel(); }},
        {"recovery preserves metadata, backup and invalid files", [&]() { tests.recoveryPreservesMetadataAndInvalidFiles(); }},
        {"GGUF v2 and Unicode path with spaces", [&]() { tests.ggufV2UnicodePath(); }}
    };
    int failures = 0;
    for (const auto &test : cases) {
        try { test.second(); qInfo().noquote() << "PASS" << test.first; }
        catch (const std::exception &error) { ++failures; qCritical().noquote() << "FAIL" << test.first << error.what(); }
    }
    qInfo() << "Qt" << qVersion() << "checks:" << cases.size() << "failed:" << failures;
    return failures ? 1 : 0;
}
