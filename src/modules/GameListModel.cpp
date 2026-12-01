#include "GameListModel.h"
#include <QApplication>
#include <QStyle>

GameListModel::GameListModel(QObject *parent)
    : QAbstractTableModel(parent)
    , m_okIcon(QApplication::style()->standardIcon(QStyle::SP_MediaPlay))
    , m_badIcon(QApplication::style()->standardIcon(QStyle::SP_MessageBoxCritical))
{
}

void GameListModel::setGames(const QVector<GameEntry> &games)
{
    beginResetModel();
    m_games = games;
    m_iconCache.clear();
    endResetModel();
}

const GameEntry& GameListModel::gameAt(int row) const
{
    return m_games.at(row);
}

int GameListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_games.size();
}

int GameListModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColCount;
}

QVariant GameListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_games.size()) {
        return QVariant();
    }

    const GameEntry &g = m_games.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case ColTitle:     return g.title;
            case ColSamples:   return g.hasSamples ? QStringLiteral("Yes") : QString();
            case ColDirectory: return g.romName;
            case ColType:      return g.displayType;
            case ColTrackball: return g.hasTrackball ? QStringLiteral("Yes") : QStringLiteral("No");
            case ColYear:      return g.year;
            default:           return QVariant();
        }
    }

    if (role == Qt::DecorationRole && index.column() == ColTitle) {
        if (!g.iconPath.isEmpty()) {
            const auto it = m_iconCache.constFind(g.iconPath);
            if (it != m_iconCache.constEnd()) {
                return it.value();
            }
            QIcon customIcon(g.iconPath);
            if (!customIcon.isNull()) {
                m_iconCache.insert(g.iconPath, customIcon);
                return customIcon;
            }
        }
        return g.working ? m_okIcon : m_badIcon;
    }

    return QVariant();
}

QVariant GameListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
        case ColTitle:     return QStringLiteral("Game");
        case ColSamples:   return QStringLiteral("Samples");
        case ColDirectory: return QStringLiteral("Directory");
        case ColType:      return QStringLiteral("Type");
        case ColTrackball: return QStringLiteral("Trackball");
        case ColYear:      return QStringLiteral("Year");
        default:           return QVariant();
    }
}

// ============================================================================
// GameFilterProxyModel
// ============================================================================

GameFilterProxyModel::GameFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setSortCaseSensitivity(Qt::CaseInsensitive);
}

void GameFilterProxyModel::setFilterCriteria(const QString &categoryKey, const QString &filterValue, const QString &searchText)
{
    m_categoryKey = categoryKey;
    m_filterValue = filterValue;
    m_searchText  = searchText.trimmed();
    invalidateFilter();
}

bool GameFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    Q_UNUSED(sourceParent);
    const auto *model = qobject_cast<const GameListModel*>(sourceModel());
    if (!model) return true;

    const GameEntry &g = model->gameAt(sourceRow);

    if (!m_searchText.isEmpty()) {
        const bool matchTitle = g.title.contains(m_searchText, Qt::CaseInsensitive);
        const bool matchRom   = g.romName.contains(m_searchText, Qt::CaseInsensitive);
        if (!matchTitle && !matchRom) return false;
    }

    if (m_categoryKey == QStringLiteral("available") && !g.available) return false;
    if (m_categoryKey == QStringLiteral("clone") && g.isClone != (m_filterValue == QStringLiteral("1"))) return false;
    if (m_categoryKey == QStringLiteral("status") && g.working != (m_filterValue == QStringLiteral("good"))) return false;
    if (m_categoryKey == QStringLiteral("display") && g.displayType.compare(m_filterValue, Qt::CaseInsensitive) != 0) return false;
    if (m_categoryKey == QStringLiteral("control") && m_filterValue == QStringLiteral("trackball") && !g.hasTrackball) return false;
    if (m_categoryKey == QStringLiteral("manufacturer") && !g.manufacturer.contains(m_filterValue, Qt::CaseInsensitive)) return false;
    if (m_categoryKey == QStringLiteral("year") && g.year != m_filterValue) return false;

    return true;
}
