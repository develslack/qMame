#ifndef ROMSCANNER_H
#define ROMSCANNER_H

#include <QObject>
#include <QVector>
#include "GameListModel.h"

class RomScanner : public QObject
{
    Q_OBJECT
public:
    explicit RomScanner(QObject *parent = nullptr);

    QVector<GameEntry> scanLibrary() const;
};

#endif // ROMSCANNER_H
