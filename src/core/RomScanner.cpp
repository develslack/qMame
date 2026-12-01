#include "RomScanner.h"
#include "ConfigManager.h"
#include "GamelistParser.h"
#include "HistoryParser.h"
#include <QDir>
#include <QFileInfo>
#include <algorithm>

RomScanner::RomScanner(QObject *parent)
    : QObject(parent)
{
}

QVector<GameEntry> RomScanner::scanLibrary() const
{
    QVector<GameEntry> results;
    const auto &cfg = ConfigManager::instance();

    const QString romsDir = cfg.romsDirectory();
    if (romsDir.isEmpty()) return results;

    QDir dir(romsDir);
    if (!dir.exists()) return results;

    const auto metaMap    = GamelistParser::parse(cfg.gamelistFile());
    const auto historyMap = HistoryParser::parse(cfg.historyFile());
    const QString samplesDir = cfg.samplesDirectory();
    const QString iconsDir   = cfg.iconsDirectory();

    const QStringList filters = { QStringLiteral("*.zip"), QStringLiteral("*.7z") };
    const QFileInfoList files = dir.entryInfoList(filters, QDir::Files | QDir::Readable, QDir::Name);

    results.reserve(files.size());

    static const QStringList biosSets = {
        QStringLiteral("neogeo"), QStringLiteral("pgm"), QStringLiteral("skns"),
        QStringLiteral("cpzn1"), QStringLiteral("cpzn2"), QStringLiteral("taitofx1"),
        QStringLiteral("sys573"), QStringLiteral("konamigx"), QStringLiteral("decocass")
    };

    for (const QFileInfo &fi : files) {
        const QString shortName = fi.completeBaseName().toLower();
        if (biosSets.contains(shortName)) continue;

        GameEntry entry;
        entry.romName      = shortName;
        entry.title        = shortName;
        entry.manufacturer = QStringLiteral("Unknown");
        entry.year         = QStringLiteral("----");
        entry.displayType  = QStringLiteral("Raster");
        entry.available    = true;
        entry.working      = true;

        // Enriquecer desde gamelist.txt
        const auto metaIt = metaMap.constFind(shortName);
        if (metaIt != metaMap.constEnd()) {
            entry.title = metaIt->title;
            if (!metaIt->manufacturer.isEmpty()) entry.manufacturer = metaIt->manufacturer;
            if (!metaIt->year.isEmpty())         entry.year         = metaIt->year;
            entry.isClone = metaIt->isClone;
            entry.working = metaIt->working;
        }

        // Enriquecer desde history.dat
        const auto histIt = historyMap.constFind(shortName);
        if (histIt != historyMap.constEnd()) {
            entry.historyText = histIt.value();
        }

        // Verificar si existe paquete de samples para este juego
        if (!samplesDir.isEmpty()) {
            const QString sampleZip = QDir(samplesDir).filePath(shortName + QStringLiteral(".zip"));
            const QString sampleSub = QDir(samplesDir).filePath(shortName);
            entry.hasSamples = QFileInfo::exists(sampleZip) || QFileInfo::exists(sampleSub);
        }

        // Verificar si existe mini-icono .ico o .png en data/icons/
        if (!iconsDir.isEmpty()) {
            const QString icoPath = QDir(iconsDir).filePath(shortName + QStringLiteral(".ico"));
            const QString pngPath = QDir(iconsDir).filePath(shortName + QStringLiteral(".png"));
            if (QFileInfo::exists(icoPath)) {
                entry.iconPath = icoPath;
            } else if (QFileInfo::exists(pngPath)) {
                entry.iconPath = pngPath;
            }
        }

        results.append(entry);
    }

    std::sort(results.begin(), results.end(), [](const GameEntry &a, const GameEntry &b) {
        return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
    });

    return results;
}
