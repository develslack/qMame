#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QLabel>
#include "FilterTreeWidget.h"
#include "GameTableWidget.h"
#include "MediaPreviewWidget.h"
#include "RomScanner.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void setupMenusAndToolbar();
    void setupCentralPanels();
    void setupStatusBar();
    void setupConnections();
    void reloadLibrary();
    void launchSelectedGame();

    FilterTreeWidget   *m_filterTree   = nullptr;
    GameTableWidget    *m_gameTable    = nullptr;
    MediaPreviewWidget *m_mediaPreview = nullptr;

    RomScanner *m_scanner = nullptr;

    QLineEdit *m_searchEdit       = nullptr;
    QLabel    *m_statusGameLabel  = nullptr;
    QLabel    *m_statusStateLabel = nullptr;
    QLabel    *m_statusCountLabel = nullptr;

    GameEntry m_selectedGame;
    QString m_activeCategoryKey = QStringLiteral("all");
    QString m_activeFilterValue;
};

#endif // MAINWINDOW_H
