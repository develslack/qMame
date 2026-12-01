#include "EmulatorDialog.h"
#include "ConfigManager.h"
#include <QPainter>
#include <QKeyEvent>
#include <QDir>

EmulatorDialog::EmulatorDialog(const GameEntry &game, QWidget *parent)
    : QDialog(parent)
    , m_game(game)
    , m_framebuffer(288, 224, QImage::Format_RGB32)
    , m_frameTimer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("QMame - %1 [%2]").arg(m_game.title, m_game.romName));
    resize(672, 512);
    setFocusPolicy(Qt::StrongFocus);

    m_framebuffer.fill(Qt::black);
    loadRomSet();

    connect(m_frameTimer, &QTimer::timeout, this, &EmulatorDialog::onFrameTick);
    m_frameTimer->start(16); // ~60 FPS
}

void EmulatorDialog::loadRomSet()
{
    const QString romsDir = ConfigManager::instance().romsDirectory();
    const QString zipPath = QDir(romsDir).filePath(m_game.romName + QStringLiteral(".zip"));

    QString err;
    m_romChips = ZipReader::extractAll(zipPath, &err);

    if (!err.isEmpty() || m_romChips.isEmpty()) {
        m_statusBanner = err.isEmpty()
            ? QStringLiteral("No se encontraron chips ROM dentro de %1.zip").arg(m_game.romName)
            : err;
    } else {
        m_statusBanner = QStringLiteral("ROM cargada en memoria: %1 chips extraídos de %2.zip (Driver pendiente)")
                             .arg(m_romChips.size())
                             .arg(m_game.romName);
    }
}

void EmulatorDialog::onFrameTick()
{
    ++m_frameCounter;
    update();
}

void EmulatorDialog::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::black);

    // Escalar framebuffer manteniendo relación de aspecto
    const QRect target = rect().adjusted(16, 16, -16, -60);
    p.drawImage(target, m_framebuffer);

    // HUD informativo del estado de emulación
    p.setPen(QColor(0, 230, 118));
    p.drawText(20, height() - 34, m_statusBanner);

    p.setPen(QColor(180, 190, 205));
    QStringList chipNames = m_romChips.keys();
    chipNames.sort();
    p.drawText(20, height() - 14, QStringLiteral("Chips: %1").arg(chipNames.join(QStringLiteral(", "))));
}

void EmulatorDialog::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    QDialog::keyPressEvent(event);
}

void EmulatorDialog::keyReleaseEvent(QKeyEvent *event)
{
    QDialog::keyReleaseEvent(event);
}
