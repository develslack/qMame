#ifndef MAMERUNNER_H
#define MAMERUNNER_H

#include <QObject>
#include <QProcess>

class MameRunner : public QObject
{
    Q_OBJECT
public:
    explicit MameRunner(QObject *parent = nullptr);

    void launchGame(const QString &romName);
    bool isRunning() const;

signals:
    void gameStarted(const QString &romName);
    void gameFinished(const QString &romName, int exitCode);
    void launchError(const QString &errorMessage);

private:
    QProcess *m_process = nullptr;
    QString m_currentRom;
};

#endif // MAMERUNNER_H
