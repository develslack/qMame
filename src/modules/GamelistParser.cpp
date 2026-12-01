#include "GamelistParser.h"
#include "QtCompat.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

QHash<QString, GamelistMetadata> GamelistParser::parse(const QString &filePath)
{
    QHash<QString, GamelistMetadata> map;
    if (filePath.isEmpty()) return map;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return map;
    }

    QTextStream in(&file);
    QtCompat::setUtf8Encoding(in);

    // Formato típico MAME 0.36 gamelist.txt:
    // | dkong    | Donkey Kong (US)                 | Nintendo     | 1981 | ...
    // o también: romname   "Full Title"
    static const QRegularExpression reQuoted(QStringLiteral("^\\s*([a-zA-Z0-9_]+)\\s+\"([^\"]+)\""));

    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.trimmed().isEmpty()) continue;

        if (line.contains(QLatin1Char('|'))) {
            const QStringList cols = line.split(QLatin1Char('|'));
            if (cols.size() >= 3) {
                const QString romName = cols.at(1).trimmed().toLower();
                const QString title   = cols.at(2).trimmed();

                if (romName.isEmpty() || title.isEmpty() || romName == QStringLiteral("name")) {
                    continue;
                }

                GamelistMetadata meta;
                meta.title = title;
                if (cols.size() >= 4) meta.manufacturer = cols.at(3).trimmed();
                if (cols.size() >= 5) meta.year         = cols.at(4).trimmed();
                if (cols.size() >= 6) {
                    const QString status = cols.at(5).trimmed().toLower();
                    meta.working = !status.contains(QStringLiteral("no")) && !status.contains(QStringLiteral("prelim"));
                }
                if (cols.size() >= 7) {
                    const QString cloneCol = cols.at(6).trimmed();
                    meta.isClone = !cloneCol.isEmpty() && cloneCol != QStringLiteral("-");
                }

                map.insert(romName, meta);
            }
        } else {
            const QRegularExpressionMatch m = reQuoted.match(line);
            if (m.hasMatch()) {
                GamelistMetadata meta;
                meta.title = m.captured(2).trimmed();
                map.insert(m.captured(1).trimmed().toLower(), meta);
            }
        }
    }

    return map;
}
