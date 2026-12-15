TEMPLATE = app
QT += core gui qml quick quickcontrols2 dbus concurrent
CONFIG += c++17 release link_pkgconfig
PKGCONFIG += libzip libxml-2.0 md4c-html
INCLUDEPATH += $$PWD
HEADERS += $$PWD/backend.h $$PWD/book.h $$PWD/filepicker.h $$PWD/focusword.h $$PWD/theme.h $$PWD/translator.h
SOURCES += $$PWD/backend.cpp $$PWD/book.cpp $$PWD/filepicker.cpp $$PWD/focusword.cpp $$PWD/theme.cpp $$PWD/translator.cpp
RESOURCES += $$PWD/resources.qrc
