#ifndef GAMELISTPARSER_H
#define GAMELISTPARSER_H

#include <QString>
#include <QHash>

struct GamelistMetadata {
    QString title;
    QString year;
    QString manufacturer;
    bool isClone = false;
    bool working = true;
};

class GamelistParser
{
public:
    static QHash<QString, GamelistMetadata> parse(const QString &filePath);
};

#endif // GAMELISTPARSER_H
