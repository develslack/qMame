#include "FilterTreeWidget.h"
#include <QVBoxLayout>
#include <QHeaderView>
#include <QStyle>

FilterTreeWidget::FilterTreeWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_tree = new QTreeWidget(this);
    m_tree->setHeaderHidden(true);
    m_tree->setRootIsDecorated(true);
    m_tree->setAnimated(true);

    populateDefaultCategories();
    layout->addWidget(m_tree);

    connect(m_tree, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem *current, QTreeWidgetItem *) {
        if (!current) return;
        const QString key = current->data(0, Qt::UserRole).toString();
        const QString val = current->data(0, Qt::UserRole + 1).toString();
        emit categorySelected(key, val);
    });
}

void FilterTreeWidget::populateDefaultCategories()
{
    const QIcon folderIcon = style()->standardIcon(QStyle::SP_DirIcon);
    const QIcon okIcon     = style()->standardIcon(QStyle::SP_DialogApplyButton);
    const QIcon warnIcon   = style()->standardIcon(QStyle::SP_MessageBoxWarning);

    auto addItem = [&](QTreeWidgetItem *parent, const QString &label,
                       const QString &key, const QString &val, const QIcon &icon) -> QTreeWidgetItem* {
        auto *item = parent ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(m_tree);
        item->setText(0, label);
        item->setIcon(0, icon);
        item->setData(0, Qt::UserRole, key);
        item->setData(0, Qt::UserRole + 1, val);
        return item;
    };

    auto *allItem = addItem(nullptr, QStringLiteral("All Games"), QStringLiteral("all"), QString(), folderIcon);
    addItem(nullptr, QStringLiteral("Available"),    QStringLiteral("available"), QStringLiteral("1"), okIcon);
    addItem(nullptr, QStringLiteral("Originals"),    QStringLiteral("clone"),     QStringLiteral("0"), folderIcon);
    addItem(nullptr, QStringLiteral("Clones"),       QStringLiteral("clone"),     QStringLiteral("1"), folderIcon);
    addItem(nullptr, QStringLiteral("Working"),      QStringLiteral("status"),    QStringLiteral("good"), okIcon);
    addItem(nullptr, QStringLiteral("Non-Working"),  QStringLiteral("status"),    QStringLiteral("preliminary"), warnIcon);
    addItem(nullptr, QStringLiteral("Neo-Geo"),      QStringLiteral("driver"),    QStringLiteral("neogeo"), folderIcon);
    addItem(nullptr, QStringLiteral("Raster"),       QStringLiteral("display"),   QStringLiteral("raster"), folderIcon);
    addItem(nullptr, QStringLiteral("Vector"),       QStringLiteral("display"),   QStringLiteral("vector"), folderIcon);
    addItem(nullptr, QStringLiteral("Trackball"),    QStringLiteral("control"),   QStringLiteral("trackball"), folderIcon);

    auto *mfgRoot = addItem(nullptr, QStringLiteral("Manufacturer"), QStringLiteral("group"), QString(), folderIcon);
    addItem(mfgRoot, QStringLiteral("Capcom"),   QStringLiteral("manufacturer"), QStringLiteral("Capcom"), folderIcon);
    addItem(mfgRoot, QStringLiteral("Konami"),   QStringLiteral("manufacturer"), QStringLiteral("Konami"), folderIcon);
    addItem(mfgRoot, QStringLiteral("Namco"),    QStringLiteral("manufacturer"), QStringLiteral("Namco"), folderIcon);
    addItem(mfgRoot, QStringLiteral("Nintendo"), QStringLiteral("manufacturer"), QStringLiteral("Nintendo"), folderIcon);
    addItem(mfgRoot, QStringLiteral("SNK"),      QStringLiteral("manufacturer"), QStringLiteral("SNK"), folderIcon);
    addItem(mfgRoot, QStringLiteral("Sega"),     QStringLiteral("manufacturer"), QStringLiteral("Sega"), folderIcon);

    auto *yearRoot = addItem(nullptr, QStringLiteral("Year"), QStringLiteral("group"), QString(), folderIcon);
    for (int y = 1980; y <= 1995; y += 5) {
        const QString ys = QString::number(y);
        addItem(yearRoot, ys, QStringLiteral("year"), ys, folderIcon);
    }

    m_tree->setCurrentItem(allItem);
}
