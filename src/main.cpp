#include <QApplication>
#include <QFile>
#include "MainWindow.h"
#include "QtCompat.h"

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("QMame");
    app.setOrganizationName("QMameProject");
    app.setApplicationVersion("0.1.0");

    QFile styleFile(QStringLiteral(":/styles/arcade_modern.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream ts(&styleFile);
        QtCompat::setUtf8Encoding(ts);
        app.setStyleSheet(ts.readAll());
    }

    MainWindow window;
    window.show();

    return app.exec();
}
