#ifndef HISTORYPARSER_H
#define HISTORYPARSER_H

#include <QString>
#include <QHash>

class HistoryParser
{
public:
    static QHash<QString, QString> parse(const QString &filePath);
};

#endif // HISTORYPARSER_H
