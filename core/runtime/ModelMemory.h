#pragma once

#include <QByteArray>
#include <QVariantMap>

namespace ModelMemory {
const int ContextTokens = 4096;
const int ReferenceContextTokens = 2048;
struct Snapshot {
    qint64 total = -1;
    qint64 available = -1;
};
Snapshot parseMeminfo(const QByteArray &data);
Snapshot applyCgroupLimits(const Snapshot &host, qint64 limitBytes, qint64 usageBytes);
Snapshot systemMemory();
QString deviceSummary(const Snapshot &memory);
QVariantMap assess(qint64 fileBytes, const Snapshot &memory, int contextTokens = ContextTokens);
}
