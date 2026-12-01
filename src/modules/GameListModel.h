#ifndef GAMELISTMODEL_H
#define GAMELISTMODEL_H

#include <QAbstractTableModel>
#include <QSortFilterProxyModel>
#include <QVector>
#include <QIcon>
#include <QHash>

struct GameEntry {
    QString title;
    QString romName;
    QString manufacturer;
    QString year;
    QString displayType;
    QString iconPath;
    bool hasSamples = false;
    bool hasTrackball = false;
    bool available = true;
    bool isClone = false;
    bool working = true;
    QString historyText;
};

class GameListModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column {
        ColTitle = 0,
        ColSamples,
        ColDirectory,
        ColType,
        ColTrackball,
        ColYear,
        ColCount
    };

    explicit GameListModel(QObject *parent = nullptr);

    void setGames(const QVector<GameEntry> &games);
    const GameEntry& gameAt(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QVector<GameEntry> m_games;
    QIcon m_okIcon;
    QIcon m_badIcon;
    mutable QHash<QString, QIcon> m_iconCache;
};

class GameFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit GameFilterProxyModel(QObject *parent = nullptr);

    void setFilterCriteria(const QString &categoryKey, const QString &filterValue, const QString &searchText);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_categoryKey = QStringLiteral("all");
    QString m_filterValue;
    QString m_searchText;
};

#endif // GAMELISTMODEL_H
