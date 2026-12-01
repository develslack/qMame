#ifndef EMULATORDIALOG_H
#define EMULATORDIALOG_H

#include <QDialog>
#include <QTimer>
#include <QImage>
#include <QHash>
#include "GameListModel.h"
#include "ZipReader.h"

class EmulatorDialog : public QDialog
{
    Q_OBJECT
public:
    explicit EmulatorDialog(const GameEntry &game, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private slots:
    void onFrameTick();

private:
    void loadRomSet();

    GameEntry m_game;
    QHash<QString, RomChipData> m_romChips;
    QString m_statusBanner;
    QImage m_framebuffer;
    QTimer *m_frameTimer = nullptr;
    int m_frameCounter = 0;
};

#endif // EMULATORDIALOG_H
