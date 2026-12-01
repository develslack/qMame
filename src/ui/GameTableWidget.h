#ifndef GAMETABLEWIDGET_H
#define GAMETABLEWIDGET_H

#include <QWidget>
#include <QTableView>
#include "GameListModel.h"

class GameTableWidget : public QWidget
{
    Q_OBJECT
public:
    explicit GameTableWidget(QWidget *parent = nullptr);

    void setGames(const QVector<GameEntry> &games);
    void applyFilter(const QString &categoryKey, const QString &filterValue, const QString &searchText);
    int visibleCount() const;

signals:
    void gameSelected(const GameEntry &game);
    void gameActivated(const GameEntry &game);
    void visibleCountChanged(int count);

private:
    void loadDemoGames();

    QTableView           *m_view       = nullptr;
    GameListModel        *m_model      = nullptr;
    GameFilterProxyModel *m_proxyModel = nullptr;

    QString m_currentKey = QStringLiteral("all");
    QString m_currentVal;
    QString m_currentSearch;
};

#endif // GAMETABLEWIDGET_H
