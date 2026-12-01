#ifndef FILTERTREEWIDGET_H
#define FILTERTREEWIDGET_H

#include <QWidget>
#include <QTreeWidget>

class FilterTreeWidget : public QWidget
{
    Q_OBJECT
public:
    explicit FilterTreeWidget(QWidget *parent = nullptr);

signals:
    void categorySelected(const QString &categoryKey, const QString &filterValue);

private:
    void populateDefaultCategories();
    QTreeWidget *m_tree = nullptr;
};

#endif // FILTERTREEWIDGET_H
