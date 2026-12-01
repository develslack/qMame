#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>
#include <QSettings>

class ConfigManager
{
public:
    static ConfigManager& instance();

    QString dataDirectory() const;
    void setDataDirectory(const QString &path);

    QString romsDirectory() const;
    QString snapsDirectory() const;
    QString iconsDirectory() const;
    QString samplesDirectory() const;
    QString gamelistFile() const;
    QString historyFile() const;

private:
    ConfigManager();
    QString resolveDefaultDataDir() const;

    mutable QSettings m_settings;
};

#endif // CONFIGMANAGER_H
