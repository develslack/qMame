#include "SettingsDialog.h"
#include "ConfigManager.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QDialogButtonBox>
#include <QLabel>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Configuración de Datos - QMame"));
    setMinimumWidth(540);

    auto &cfg = ConfigManager::instance();

    auto *rowWidget = new QWidget(this);
    auto *hLayout = new QHBoxLayout(rowWidget);
    hLayout->setContentsMargins(0, 0, 0, 0);

    m_dataDirEdit = new QLineEdit(cfg.dataDirectory(), rowWidget);
    auto *btnBrowse = new QPushButton(QStringLiteral("Examinar..."), rowWidget);

    hLayout->addWidget(m_dataDirEdit, 1);
    hLayout->addWidget(btnBrowse);

    connect(btnBrowse, &QPushButton::clicked, this, [this]() {
        const QString selected = QFileDialog::getExistingDirectory(
            this, QStringLiteral("Seleccionar directorio de datos (data/)"), m_dataDirEdit->text());
        if (!selected.isEmpty()) {
            m_dataDirEdit->setText(selected);
        }
    });

    auto *infoLabel = new QLabel(
        QStringLiteral("El directorio debe contener las subcarpetas <b>roms/</b>, <b>images/</b>, <b>icons/</b>, "
                       "<b>samples/</b> y los archivos <b>gamelist.txt</b> e <b>history.dat</b>."),
        this);
    infoLabel->setWordWrap(true);

    auto *formLayout = new QFormLayout();
    formLayout->addRow(QStringLiteral("Directorio de Datos (data/):"), rowWidget);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::onSave);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(infoLabel);
    mainLayout->addSpacing(8);
    mainLayout->addWidget(buttons);
}

void SettingsDialog::onSave()
{
    ConfigManager::instance().setDataDirectory(m_dataDirEdit->text().trimmed());
    accept();
}
