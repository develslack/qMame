#include "MameRunner.h"
#include "ConfigManager.h"
#include <QFileInfo>

MameRunner::MameRunner(QObject *parent)
    : QObject(parent)
    , m_process(new QProcess(this))
{
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus) {
        if (exitCode != 0) {
            const QString errOutput = QString::fromUtf8(m_process->readAllStandardError()).trimmed();
            emit launchError(errOutput.isEmpty()
                ? QStringLiteral("MAME finalizó con código %1 al ejecutar '%2'.").arg(exitCode).arg(m_currentRom)
                : errOutput);
        }
        emit gameFinished(m_currentRom, exitCode);
    });

    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            emit launchError(QStringLiteral("No se pudo iniciar el binario de MAME ('%1'). Verifica la ruta en Options.")
                             .arg(ConfigManager::instance().mameExecutable()));
        }
    });
}

bool MameRunner::isRunning() const
{
    return m_process->state() != QProcess::NotRunning;
}

void MameRunner::launchGame(const QString &romName)
{
    if (isRunning()) {
        emit launchError(QStringLiteral("Ya hay un juego en ejecución (%1).").arg(m_currentRom));
        return;
    }

    const auto &cfg = ConfigManager::instance();
    const QString mameBin = cfg.mameExecutable();
    const QString romsDir = cfg.romsDirectory();

    if (romsDir.isEmpty()) {
        emit launchError(QStringLiteral("No se ha configurado o encontrado la carpeta 'roms/'."));
        return;
    }

    m_currentRom = romName;

    QStringList args;
    args << QStringLiteral("-rompath") << romsDir;

    const QString samplesDir = cfg.samplesDirectory();
    if (!samplesDir.isEmpty()) {
        args << QStringLiteral("-samplepath") << samplesDir;
    }

    args << romName;

    m_process->start(mameBin, args);
    emit gameStarted(romName);
}
