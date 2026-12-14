#include "ModelMemory.h"

#include <QFile>
#include <QObject>
#include <QtGlobal>
#include <limits>

namespace {
const qint64 MiB = 1024 * 1024;
QString formatBytes(qint64 bytes)
{
    return QObject::tr("%1 ГиБ").arg(double(bytes) / (1024 * MiB), 0, 'f', 2);
}
bool valid(const ModelMemory::Snapshot &memory)
{
    return memory.total > 0 && memory.available >= 0 && memory.available <= memory.total;
}
}

ModelMemory::Snapshot ModelMemory::parseMeminfo(const QByteArray &data)
{
    Snapshot memory;
    qint64 free = -1;
    for (const QByteArray &line : data.split('\n')) {
        const QList<QByteArray> parts = line.simplified().split(' ');
        if (parts.size() != 3 || parts.at(2) != "kB") continue;
        bool ok = false;
        const qint64 kib = parts.at(1).toLongLong(&ok);
        if (!ok || kib < 0 || kib > std::numeric_limits<qint64>::max() / 1024) continue;
        if (parts.at(0) == "MemTotal:") memory.total = kib * 1024;
        if (parts.at(0) == "MemAvailable:") memory.available = kib * 1024;
        if (parts.at(0) == "MemFree:") free = kib * 1024;
    }
    // на старом ядре используем только свободную ram, не прибавляя swap или весь кеш.
    if (memory.available < 0) memory.available = free;
    return valid(memory) ? memory : Snapshot();
}

ModelMemory::Snapshot ModelMemory::systemMemory()
{
    QFile file(QStringLiteral("/proc/meminfo"));
    if (!file.open(QIODevice::ReadOnly)) return Snapshot();
    return parseMeminfo(file.read(64 * 1024));
}

QString ModelMemory::deviceSummary(const Snapshot &memory)
{
    return valid(memory)
            ? QObject::tr("RAM устройства: %1 · доступно сейчас: %2").arg(formatBytes(memory.total), formatBytes(memory.available))
            : QObject::tr("Не удалось определить RAM устройства.");
}

QVariantMap ModelMemory::assess(qint64 fileBytes, const Snapshot &memory, int contextTokens)
{
    QVariantMap result;
    result.insert(QStringLiteral("status"), QStringLiteral("unknown"));
    result.insert(QStringLiteral("title"), QObject::tr("Недостаточно данных о памяти"));
    result.insert(QStringLiteral("requiresConfirmation"), true);
    result.insert(QStringLiteral("canStart"), false);
    result.insert(QStringLiteral("estimateText"), QObject::tr("Не определено"));
    result.insert(QStringLiteral("deviceSummary"), deviceSummary(memory));
    result.insert(QStringLiteral("contextTokens"), contextTokens);
    result.insert(QStringLiteral("description"), QObject::tr("Оценка памяти недоступна. Скачивание требует подтверждения; запуск будет заблокирован без проверки RAM."));
    if (fileBytes <= 0 || contextTokens <= 0 || contextTokens > 131072) return result;
    // эвристика: веса + рабочие буферы + запас на kv-кеш, масштабируемый по контексту.
    // размер файла уже учитывает выбранное квантование; число параметров по имени не угадываем.
    const long double work = qMax(qint64(256 * MiB), fileBytes / 5);
    const long double kv = static_cast<long double>(qMax(qint64(128 * MiB), fileBytes / 4)) * contextTokens / ContextTokens;
    const long double estimate = fileBytes + work + kv;
    if (estimate >= std::numeric_limits<qint64>::max()) return result;
    const qint64 required = qint64(estimate);
    result.insert(QStringLiteral("estimatedBytes"), QString::number(required));
    result.insert(QStringLiteral("estimateText"), QObject::tr("≈ %1").arg(formatBytes(required)));
    if (!valid(memory)) return result;

    const qint64 reserve = qMax(qint64(512 * MiB), memory.total / 6);
    const qint64 budget = qMin(memory.total - memory.total / 4, qMax(qint64(0), memory.available - reserve));
    const bool canStart = required <= budget;
    const bool fits = canStart && required <= budget - budget / 10 * 3;
    const QString title = !canStart ? QObject::tr("Слишком большая для доступной RAM")
                        : fits ? QObject::tr("Вероятно подходит") : QObject::tr("Мало запаса памяти");
    result.insert(QStringLiteral("status"), !canStart ? QStringLiteral("too_large")
                  : fits ? QStringLiteral("fits") : QStringLiteral("caution"));
    result.insert(QStringLiteral("title"), title);
    result.insert(QStringLiteral("requiresConfirmation"), !fits);
    result.insert(QStringLiteral("canStart"), canStart);
    result.insert(QStringLiteral("totalBytes"), QString::number(memory.total));
    result.insert(QStringLiteral("availableBytes"), QString::number(memory.available));
    result.insert(QStringLiteral("reserveBytes"), QString::number(reserve));
    result.insert(QStringLiteral("budgetBytes"), QString::number(budget));
    result.insert(QStringLiteral("description"), QObject::tr("%1. Оценка RAM: %2 при контексте %3. Бюджет модели сейчас: %4, резерв для ОС: %5. Это приблизительная оценка, а не гарантия запуска.")
                  .arg(title, formatBytes(required)).arg(contextTokens).arg(formatBytes(budget), formatBytes(reserve)));
    return result;
}
