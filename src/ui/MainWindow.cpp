#include "MainWindow.h"
#include "ConfigManager.h"
#include "SettingsDialog.h"
#include "EmulatorDialog.h"
#include <QSplitter>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QMessageBox>
#include <QStyle>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_scanner(new RomScanner(this))
{
    setWindowTitle(QStringLiteral("QMame - Arcade Frontend & Emulator (64-bit)"));
    resize(1220, 720);

    setupMenusAndToolbar();
    setupCentralPanels();
    setupStatusBar();
    setupConnections();

    QTimer::singleShot(50, this, &MainWindow::reloadLibrary);
}

void MainWindow::setupMenusAndToolbar()
{
    // Menú File
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&File"));
    QAction *actPlay = fileMenu->addAction(style()->standardIcon(QStyle::SP_MediaPlay), QStringLiteral("&Play Selected Game"));
    actPlay->setShortcut(Qt::Key_Return);

    QAction *actRefresh = fileMenu->addAction(style()->standardIcon(QStyle::SP_BrowserReload), QStringLiteral("&Refresh Library"));
    actRefresh->setShortcut(Qt::Key_F5);

    fileMenu->addSeparator();
    QAction *actExit = fileMenu->addAction(QStringLiteral("E&xit"), this, &QWidget::close);
    actExit->setShortcut(QKeySequence::Quit);

    // Menú Options
    QMenu *optMenu = menuBar()->addMenu(QStringLiteral("&Options"));
    QAction *actPaths = optMenu->addAction(style()->standardIcon(QStyle::SP_DirOpenIcon), QStringLiteral("&Data Directory..."));

    // Menú Help
    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
    QAction *actAbout = helpMenu->addAction(QStringLiteral("&About QMame"));

    // Toolbar principal
    QToolBar *toolbar = addToolBar(QStringLiteral("MainToolbar"));
    toolbar->setMovable(false);
    toolbar->addAction(actPlay);
    toolbar->addAction(actRefresh);
    toolbar->addAction(actPaths);
    toolbar->addSeparator();

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("Buscar juego o ROM (ej. dkong, mslug)..."));
    m_searchEdit->setMaximumWidth(320);
    m_searchEdit->setClearButtonEnabled(true);
    toolbar->addWidget(m_searchEdit);

    // Acciones de menú/toolbar
    connect(actPlay, &QAction::triggered, this, &MainWindow::launchSelectedGame);
    connect(actRefresh, &QAction::triggered, this, &MainWindow::reloadLibrary);

    connect(actPaths, &QAction::triggered, this, [this]() {
        SettingsDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            reloadLibrary();
        }
    });

    connect(actAbout, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, QStringLiteral("Acerca de QMame"),
            QStringLiteral("<b>QMame 0.1.0</b><br>Frontend y emulador arcade nativo en Qt/C++ (64-bit)."));
    });
}

void MainWindow::setupCentralPanels()
{
    auto *mainSplitter = new QSplitter(Qt::Horizontal, this);

    m_filterTree   = new FilterTreeWidget(mainSplitter);
    m_gameTable    = new GameTableWidget(mainSplitter);
    m_mediaPreview = new MediaPreviewWidget(mainSplitter);

    mainSplitter->addWidget(m_filterTree);
    mainSplitter->addWidget(m_gameTable);
    mainSplitter->addWidget(m_mediaPreview);

    mainSplitter->setSizes({210, 660, 350});
    setCentralWidget(mainSplitter);
}

void MainWindow::setupStatusBar()
{
    m_statusGameLabel  = new QLabel(QStringLiteral("Listo"), this);
    m_statusStateLabel = new QLabel(QStringLiteral("Working"), this);
    m_statusCountLabel = new QLabel(QStringLiteral("0 games"), this);

    statusBar()->addWidget(m_statusGameLabel, 1);
    statusBar()->addPermanentWidget(m_statusStateLabel);
    statusBar()->addPermanentWidget(m_statusCountLabel);
}

void MainWindow::setupConnections()
{
    // Filtro izquierdo -> Tabla central
    connect(m_filterTree, &FilterTreeWidget::categorySelected, this,
            [this](const QString &key, const QString &val) {
        m_activeCategoryKey = key;
        m_activeFilterValue = val;
        m_gameTable->applyFilter(m_activeCategoryKey, m_activeFilterValue, m_searchEdit->text());
    });

    // Búsqueda -> Tabla central
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_gameTable->applyFilter(m_activeCategoryKey, m_activeFilterValue, text);
    });

    // Selección en tabla -> Panel derecho + Barra de estado
    connect(m_gameTable, &GameTableWidget::gameSelected, this, [this](const GameEntry &game) {
        m_selectedGame = game;
        m_mediaPreview->displayGame(game);
        m_statusGameLabel->setText(QStringLiteral("%1 [%2]").arg(game.title, game.romName));
        m_statusStateLabel->setText(game.working ? QStringLiteral("Working") : QStringLiteral("Preliminary"));
    });

    // Doble clic -> Lanzar núcleo emulador interno
    connect(m_gameTable, &GameTableWidget::gameActivated, this, [this](const GameEntry &game) {
        m_selectedGame = game;
        launchSelectedGame();
    });

    // Contador de juegos visibles
    connect(m_gameTable, &GameTableWidget::visibleCountChanged, this, [this](int count) {
        m_statusCountLabel->setText(QStringLiteral("%1 games").arg(count));
    });
}

void MainWindow::reloadLibrary()
{
    const auto &cfg = ConfigManager::instance();
    const QString dataDir = cfg.dataDirectory();

    if (dataDir.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("No se encontró la carpeta 'data/'. Configúrala en Options -> Data Directory."), 5000);
        return;
    }

    m_mediaPreview->setSnapsDirectory(cfg.snapsDirectory());
    statusBar()->showMessage(QStringLiteral("Cargando catálogo desde %1...").arg(dataDir));

    const QVector<GameEntry> scanned = m_scanner->scanLibrary();
    if (!scanned.isEmpty()) {
        m_gameTable->setGames(scanned);
        statusBar()->showMessage(QStringLiteral("Catálogo listo: %1 juegos cargados").arg(scanned.size()), 4000);
    } else {
        statusBar()->showMessage(QStringLiteral("No se encontraron ROMs en %1").arg(cfg.romsDirectory()), 4000);
    }
}

void MainWindow::launchSelectedGame()
{
    if (m_selectedGame.romName.isEmpty()) {
        return;
    }

    EmulatorDialog dlg(m_selectedGame, this);
    dlg.exec();
}
