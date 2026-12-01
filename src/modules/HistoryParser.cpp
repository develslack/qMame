#include "HistoryParser.h"
#include "QtCompat.h"
#include <QFile>
#include <QTextStream>

QHash<QString, QString> HistoryParser::parse(const QString &filePath)
{
    QHash<QString, QString> historyMap;
    if (filePath.isEmpty()) return historyMap;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return historyMap;
    }

    QTextStream in(&file);
    QtCompat::setUtf8Encoding(in);

    QStringList currentRoms;
    QStringList bioLines;
    bool inBio = false;

    while (!in.atEnd()) {
        const QString line = in.readLine();

        if (line.startsWith(QStringLiteral("$info="))) {
            const QString romListStr = line.mid(6).trimmed();
            currentRoms = QtCompat::splitSkippingEmpty(romListStr, QLatin1Char(','));
            for (QString &r : currentRoms) {
                r = r.trimmed().toLower();
            }
            bioLines.clear();
            inBio = false;
        } else if (line.startsWith(QStringLiteral("$bio"))) {
            inBio = true;
        } else if (line.startsWith(QStringLiteral("$end"))) {
            if (inBio && !currentRoms.isEmpty() && !bioLines.isEmpty()) {
                const QString fullText = bioLines.join(QLatin1Char('\n')).trimmed();
                for (const QString &rom : currentRoms) {
                    if (!rom.isEmpty()) {
                        historyMap.insert(rom, fullText);
                    }
                }
            }
            currentRoms.clear();
            bioLines.clear();
            inBio = false;
        } else if (inBio) {
            if (!line.startsWith(QStringLiteral("#"))) {
                bioLines.append(line);
            }
        }
    }

    return historyMap;
}
