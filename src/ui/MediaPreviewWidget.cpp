#include "MediaPreviewWidget.h"
#include <QVBoxLayout>
#include <QSplitter>
#include <QFileInfo>
#include <QDir>

MediaPreviewWidget::MediaPreviewWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *splitter = new QSplitter(Qt::Vertical, this);

    m_imageLabel = new QLabel(splitter);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumHeight(200);
    m_imageLabel->setStyleSheet(QStringLiteral("background-color: #111317; border: 1px solid #2c313c;"));
    m_imageLabel->setText(QStringLiteral("Sin captura disponible\n(Configura tu carpeta snap/)"));

    m_historyBrowser = new QTextBrowser(splitter);
    m_historyBrowser->setOpenExternalLinks(false);

    splitter->addWidget(m_imageLabel);
    splitter->addWidget(m_historyBrowser);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    layout->addWidget(splitter);
}

void MediaPreviewWidget::setSnapsDirectory(const QString &dirPath)
{
    m_snapsDir = dirPath;
}

void MediaPreviewWidget::displayGame(const GameEntry &game)
{
    m_currentPixmap = QPixmap();

    if (!m_snapsDir.isEmpty()) {
        const QStringList exts = { QStringLiteral(".png"), QStringLiteral(".jpg"), QStringLiteral(".bmp") };
        for (const QString &ext : exts) {
            const QString candidate = QDir(m_snapsDir).filePath(game.romName + ext);
            if (QFileInfo::exists(candidate)) {
                m_currentPixmap.load(candidate);
                break;
            }
        }
    }

    if (m_currentPixmap.isNull()) {
        m_imageLabel->setPixmap(QPixmap());
        m_imageLabel->setText(QStringLiteral("[%1]\n%2\n\n(Snapshot: %1.png)")
                              .arg(game.romName, game.title));
    } else {
        updateScaledPixmap();
    }

    if (!game.historyText.isEmpty()) {
        m_historyBrowser->setHtml(game.historyText);
    } else {
        m_historyBrowser->setPlainText(
            QStringLiteral("%1 (%2 - %3)\nROM: %4")
                .arg(game.title, game.manufacturer, game.year, game.romName));
    }
}

void MediaPreviewWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (!m_currentPixmap.isNull()) {
        updateScaledPixmap();
    }
}

void MediaPreviewWidget::updateScaledPixmap()
{
    const QSize targetSize = m_imageLabel->size() - QSize(12, 12);
    if (targetSize.width() > 10 && targetSize.height() > 10) {
        m_imageLabel->setPixmap(
            m_currentPixmap.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}
