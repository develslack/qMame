#include "GameTableWidget.h"
#include <QVBoxLayout>
#include <QHeaderView>

GameTableWidget::GameTableWidget(QWidget *parent)
    : QWidget(parent)
    , m_view(new QTableView(this))
    , m_model(new GameListModel(this))
    , m_proxyModel(new GameFilterProxyModel(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_proxyModel->setSourceModel(m_model);
    m_view->setModel(m_proxyModel);

    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(true);
    m_view->setWordWrap(false);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(24);

    // Anchos fijos/estirados para evitar medir miles de filas en cada refresco
    m_view->horizontalHeader()->setSectionResizeMode(GameListModel::ColTitle, QHeaderView::Stretch);
    m_view->setColumnWidth(GameListModel::ColSamples, 75);
    m_view->setColumnWidth(GameListModel::ColDirectory, 110);
    m_view->setColumnWidth(GameListModel::ColType, 80);
    m_view->setColumnWidth(GameListModel::ColTrackball, 80);
    m_view->setColumnWidth(GameListModel::ColYear, 65);

    layout->addWidget(m_view);

    connect(m_view->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [this](const QModelIndex &current, const QModelIndex &) {
        if (!current.isValid()) return;
        const QModelIndex srcIdx = m_proxyModel->mapToSource(current);
        if (srcIdx.isValid()) {
            emit gameSelected(m_model->gameAt(srcIdx.row()));
        }
    });

    connect(m_view, &QTableView::doubleClicked, this,
            [this](const QModelIndex &index) {
        if (!index.isValid()) return;
        const QModelIndex srcIdx = m_proxyModel->mapToSource(index);
        if (srcIdx.isValid()) {
            emit gameActivated(m_model->gameAt(srcIdx.row()));
        }
    });

    loadDemoGames();
}

void GameTableWidget::setGames(const QVector<GameEntry> &games)
{
    m_model->setGames(games);
    applyFilter(m_currentKey, m_currentVal, m_currentSearch);
}

void GameTableWidget::applyFilter(const QString &categoryKey, const QString &filterValue, const QString &searchText)
{
    m_currentKey    = categoryKey;
    m_currentVal    = filterValue;
    m_currentSearch = searchText;

    m_proxyModel->setFilterCriteria(m_currentKey, m_currentVal, m_currentSearch);

    const int count = m_proxyModel->rowCount();
    emit visibleCountChanged(count);

    if (count > 0) {
        m_view->selectRow(0);
    }
}

int GameTableWidget::visibleCount() const
{
    return m_proxyModel->rowCount();
}

void GameTableWidget::loadDemoGames()
{
    GameEntry sample;
    sample.title        = QStringLiteral("Donkey Kong (Japan set 1)");
    sample.romName      = QStringLiteral("dkongjp");
    sample.manufacturer = QStringLiteral("Nintendo");
    sample.year         = QStringLiteral("1981");
    sample.displayType  = QStringLiteral("Raster");
    sample.hasSamples   = true;
    sample.hasTrackball = false;
    sample.available    = true;
    sample.isClone      = true;
    sample.working      = true;
    sample.historyText  = QStringLiteral("Designed and programmed by Shigeru Miyamoto and crew.");

    setGames({ sample });
}
