#ifndef MEDIAPREVIEWWIDGET_H
#define MEDIAPREVIEWWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QTextBrowser>
#include <QPixmap>
#include "GameTableWidget.h"

class MediaPreviewWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MediaPreviewWidget(QWidget *parent = nullptr);

    void setSnapsDirectory(const QString &dirPath);
    void displayGame(const GameEntry &game);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void updateScaledPixmap();

    QLabel *m_imageLabel = nullptr;
    QTextBrowser *m_historyBrowser = nullptr;
    QPixmap m_currentPixmap;
    QString m_snapsDir;
};

#endif // MEDIAPREVIEWWIDGET_H
