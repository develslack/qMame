QT += core gui widgets

CONFIG += c++17 warn_on
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x050D00

TARGET = qmame
TEMPLATE = app

DESTDIR = $$PWD/build
OBJECTS_DIR = $$PWD/build/.obj
MOC_DIR     = $$PWD/build/.moc
RCC_DIR     = $$PWD/build/.rcc
UI_DIR      = $$PWD/build/.ui

LIBS += -lz

INCLUDEPATH += \
    $$PWD/src \
    $$PWD/src/core \
    $$PWD/src/modules \
    $$PWD/src/emulator \
    $$PWD/src/ui

SOURCES += \
    $$PWD/src/main.cpp \
    $$PWD/src/core/ConfigManager.cpp \
    $$PWD/src/core/RomScanner.cpp \
    $$PWD/src/modules/GameListModel.cpp \
    $$PWD/src/modules/GamelistParser.cpp \
    $$PWD/src/modules/HistoryParser.cpp \
    $$PWD/src/emulator/ZipReader.cpp \
    $$PWD/src/ui/MainWindow.cpp \
    $$PWD/src/ui/FilterTreeWidget.cpp \
    $$PWD/src/ui/GameTableWidget.cpp \
    $$PWD/src/ui/MediaPreviewWidget.cpp \
    $$PWD/src/ui/SettingsDialog.cpp \
    $$PWD/src/ui/EmulatorDialog.cpp

HEADERS += \
    $$PWD/src/core/QtCompat.h \
    $$PWD/src/core/ConfigManager.h \
    $$PWD/src/core/RomScanner.h \
    $$PWD/src/modules/GameListModel.h \
    $$PWD/src/modules/GamelistParser.h \
    $$PWD/src/modules/HistoryParser.h \
    $$PWD/src/emulator/ZipReader.h \
    $$PWD/src/ui/MainWindow.h \
    $$PWD/src/ui/FilterTreeWidget.h \
    $$PWD/src/ui/GameTableWidget.h \
    $$PWD/src/ui/MediaPreviewWidget.h \
    $$PWD/src/ui/SettingsDialog.h \
    $$PWD/src/ui/EmulatorDialog.h

RESOURCES += \
    $$PWD/resources/resources.qrc

unix:!macx {
    QMAKE_LFLAGS += -Wl,-rpath,'$$ORIGIN/../libs'
}
