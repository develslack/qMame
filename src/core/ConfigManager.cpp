#include "ConfigManager.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

ConfigManager& ConfigManager::instance()
{
    static ConfigManager inst;
    return inst;
}

ConfigManager::ConfigManager()
    : m_settings(QStringLiteral("QMameProject"), QStringLiteral("QMame"))
{
}

QString ConfigManager::resolveDefaultDataDir() const
{
    // 1. Nivel superior al ejecutable:
    //    - En desarrollo: build/qmame -> ../data (QMame/data)
    //    - En instalación: qMame/bin/qmame -> ../data (qMame/data)
    QDir appDir(QCoreApplication::applicationDirPath());
    if (appDir.cdUp()) {
        const QString siblingData = appDir.filePath(QStringLiteral("data"));
        if (QFileInfo::exists(siblingData)) {
            return QDir::cleanPath(siblingData);
        }
        const QString shareData = appDir.filePath(QStringLiteral("share/qmame/data"));
        if (QFileInfo::exists(shareData)) {
            return QDir::cleanPath(shareData);
        }
    }

    // 2. Directorio de datos del usuario (~/.local/share/QMameProject/QMame/data)
    const QString userData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!userData.isEmpty()) {
        const QString userSubdir = QDir(userData).filePath(QStringLiteral("data"));
        if (QFileInfo::exists(userSubdir)) {
            return QDir::cleanPath(userSubdir);
        }
    }

    return QString();
}

QString ConfigManager::dataDirectory() const
{
    const QString saved = m_settings.value(QStringLiteral("paths/data_dir")).toString();
    if (!saved.isEmpty() && QFileInfo::exists(saved)) {
        return saved;
    }
    return resolveDefaultDataDir();
}

void ConfigManager::setDataDirectory(const QString &path)
{
    m_settings.setValue(QStringLiteral("paths/data_dir"), path);
}

QString ConfigManager::romsDirectory() const
{
    const QString base = dataDirectory();
    return base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("roms"));
}

QString ConfigManager::snapsDirectory() const
{
    const QString base = dataDirectory();
    return base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("images"));
}

QString ConfigManager::iconsDirectory() const
{
    const QString base = dataDirectory();
    return base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("icons"));
}

QString ConfigManager::samplesDirectory() const
{
    const QString base = dataDirectory();
    return base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("samples"));
}

QString ConfigManager::gamelistFile() const
{
    const QString base = dataDirectory();
    return base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("gamelist.txt"));
}

QString ConfigManager::historyFile() const
{
    const QString base = dataDirectory();
    return base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("history.dat"));
}
