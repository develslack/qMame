#ifndef ZIPREADER_H
#define ZIPREADER_H

#include <QString>
#include <QByteArray>
#include <QHash>
#include <cstdint>

struct RomChipData {
    QString fileName;
    QByteArray bytes;
    uint32_t crc32 = 0;
};

class ZipReader
{
public:
    static QHash<QString, RomChipData> extractAll(const QString &zipFilePath, QString *errorOut = nullptr);
};

#endif // ZIPREADER_H
