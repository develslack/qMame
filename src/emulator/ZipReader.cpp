#include "ZipReader.h"
#include <QFile>
#include <zlib.h>
#include <cstring>

namespace {
uint16_t readLE16(const uchar *p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t readLE32(const uchar *p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
}

QHash<QString, RomChipData> ZipReader::extractAll(const QString &zipFilePath, QString *errorOut)
{
    QHash<QString, RomChipData> result;
    QFile file(zipFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorOut) *errorOut = QStringLiteral("No se pudo abrir el archivo: %1").arg(zipFilePath);
        return result;
    }

    const QByteArray raw = file.readAll();
    const auto *data = reinterpret_cast<const uchar*>(raw.constData());
    const qsizetype size = raw.size();

    // Buscar End of Central Directory (EOCD: 0x06054b50)
    qsizetype eocdPos = -1;
    for (qsizetype i = size - 22; i >= 0 && i >= size - 65557; --i) {
        if (readLE32(data + i) == 0x06054b50) {
            eocdPos = i;
            break;
        }
    }

    if (eocdPos < 0) {
        if (errorOut) *errorOut = QStringLiteral("Archivo ZIP inválido o corrupto.");
        return result;
    }

    const uint16_t totalEntries = readLE16(data + eocdPos + 10);
    uint32_t cdOffset = readLE32(data + eocdPos + 16);

    for (uint16_t idx = 0; idx < totalEntries; ++idx) {
        if (cdOffset + 46 > size || readLE32(data + cdOffset) != 0x02014b50) break;

        const uint16_t method     = readLE16(data + cdOffset + 10);
        const uint32_t crc        = readLE32(data + cdOffset + 16);
        const uint32_t compSize   = readLE32(data + cdOffset + 20);
        const uint32_t uncompSize = readLE32(data + cdOffset + 24);
        const uint16_t nameLen    = readLE16(data + cdOffset + 28);
        const uint16_t extraLen   = readLE16(data + cdOffset + 30);
        const uint16_t commentLen = readLE16(data + cdOffset + 32);
        const uint32_t localOff   = readLE32(data + cdOffset + 42);

        const QString entryName = QString::fromUtf8(
            reinterpret_cast<const char*>(data + cdOffset + 46), nameLen).toLower();

        cdOffset += 46 + nameLen + extraLen + commentLen;

        if (entryName.endsWith(QLatin1Char('/')) || localOff + 30 > size) continue;
        if (readLE32(data + localOff) != 0x04034b50) continue;

        const uint16_t lNameLen  = readLE16(data + localOff + 26);
        const uint16_t lExtraLen = readLE16(data + localOff + 28);
        const qsizetype payloadOff = localOff + 30 + lNameLen + lExtraLen;

        if (payloadOff + compSize > size) continue;

        QByteArray outBytes;
        if (method == 0) {
            // Stored sin compresión
            outBytes = QByteArray(reinterpret_cast<const char*>(data + payloadOff), int(uncompSize));
        } else if (method == 8) {
            // Deflate vía zlib
            outBytes.resize(int(uncompSize));
            z_stream strm{};
            strm.next_in   = const_cast<Bytef*>(data + payloadOff);
            strm.avail_in  = uInt(compSize);
            strm.next_out  = reinterpret_cast<Bytef*>(outBytes.data());
            strm.avail_out = uInt(uncompSize);

            if (inflateInit2(&strm, -MAX_WBITS) == Z_OK) {
                const int ret = inflate(&strm, Z_FINISH);
                inflateEnd(&strm);
                if (ret != Z_STREAM_END) outBytes.clear();
            } else {
                outBytes.clear();
            }
        }

        if (!outBytes.isEmpty()) {
            RomChipData chip;
            chip.fileName = entryName;
            chip.bytes    = outBytes;
            chip.crc32    = crc;
            result.insert(entryName, chip);
        }
    }

    return result;
}
