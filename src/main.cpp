#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>

#include "backend.h"
#include "focusword.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("pace");
    app.setApplicationDisplayName("Pace");
    app.setApplicationVersion("0.1.1");
    app.setDesktopFileName("pace");
    app.setWindowIcon(QIcon(":/pace.svg"));
    QQuickStyle::setStyle("Material");
    qmlRegisterType<FocusWord>("Pace", 1, 0, "FocusWord");

    Translator translator;
    app.installTranslator(&translator);
    QCommandLineParser parser;
    parser.setApplicationDescription(QObject::tr("Read one word at a time."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("book", QObject::tr("An EPUB, TXT, Markdown, or PDF file."), "[book]");
    parser.process(app);
    Theme theme;
    PortalFilePicker picker;
    const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    Backend backend(picker, directory + "/progress.ini");
    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    backend.start(parser.positionalArguments().value(0));
    return app.exec();
}
