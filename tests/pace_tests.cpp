#include "backend.h"
#include "focusword.h"
#include "theme.h"
#include "translator.h"

#include <QDBusMetaType>
#include <QPainter>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>
#include <zip.h>

class TestPicker : public FilePicker {
public:
    QString selected;
    void choose() override { emit picked(selected); }
};

#include "fixtures.h"

class PaceTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QQuickStyle::setStyle("Material");
        qmlRegisterType<FocusWord>("Pace", 1, 0, "FocusWord");
    }

    void focus()
    {
        QCOMPARE(FocusWord::pivot("I"), qMakePair(0, 1));
        QCOMPARE(FocusWord::pivot("“can’t”"), qMakePair(2, 1));
        QCOMPARE(FocusWord::pivot("Somewhere"), qMakePair(2, 1));
        QCOMPARE(FocusWord::pivot("ae\u0301ro"), qMakePair(1, 2));
        QCOMPARE(FocusWord::pivot("‘abcdefghijklmn.’"), qMakePair(5, 1));
    }

    void renderedFocus()
    {
        FocusWord item;
        item.setSize({600, 150});
        QFont font("Liberation Serif");
        font.setPixelSize(84);
        item.setProperty("font", font);
        item.setProperty("accent", QColor(Qt::red));
        for (const QString &word : QStringList{"W", "is", "“Somewhere”", "comprehension", "extraordinarily"}) {
            QImage frame(600, 150, QImage::Format_ARGB32_Premultiplied);
            frame.fill(Qt::black);
            QPainter painter(&frame);
            item.setProperty("word", word);
            item.paint(&painter);
            painter.end();
            int left = frame.width(), right = -1;
            for (int x = 0; x < frame.width(); ++x) {
                for (int y = 0; y < frame.height(); ++y) {
                    const auto pixel = frame.pixel(x, y);
                    if (qRed(pixel) > 160 && qGreen(pixel) < 60) {
                        left = qMin(left, x);
                        right = qMax(right, x);
                    }
                }
            }
            QVERIFY2(right >= left && qAbs((left + right) / 2 - 300) <= 4, qPrintable(word));
        }
    }

    void portalFilterType()
    {
        PortalFilePicker picker;
        using Filters = QList<std::pair<QString, QList<std::pair<uint, QString>>>>;
        const auto signature = QDBusMetaType::typeToSignature(QMetaType::fromType<Filters>());
        QCOMPARE(QByteArray(signature), "a(sa(us))");
    }

    void epub()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("sample.epub");
        makeEpub(path);
        auto book = Book::load(path);
        QVERIFY2(book.error.isEmpty(), qPrintable(book.error));
        QCOMPARE(book.title, "Salt & Sea");
        QCOMPARE(book.author, "M. Guest");
        QCOMPARE(book.words.join(" "), "North Sunlight on ice. South Rock & sea.");
        QCOMPARE(book.sections.size(), 2);
        QCOMPARE(book.sections.first().name, "North");
        QCOMPARE(book.pageCount, 2);
        QCOMPARE(book.pageAt(3), 0);
        QCOMPARE(book.sectionAt(4), 1);
        QCOMPARE(book.pageAt(4), 1);
    }

    void markdown()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("note.MD");
        write(path, "---\nauthor: Test\n---\n# Notes\n\nRead **this** [page](https://example.org) &amp; *more*.");
        const auto book = Book::load(path);
        QVERIFY2(book.error.isEmpty(), qPrintable(book.error));
        QCOMPARE(book.title, "Notes");
        QCOMPARE(book.words.join(" "), "Notes Read this page & more.");
    }

    void text()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("book.txt");
        write(path, QByteArray("êléphant\xc2\xa0été\n") + QByteArray("one ").repeated(500));
        const auto book = Book::load(path);
        QCOMPARE(book.words.size(), 502);
        QCOMPARE(book.words.at(1), "été");
        QCOMPARE(book.pageCount, 3);
        QCOMPARE(book.endOfPage(1), 500);
        QCOMPARE(book.endOfPage(2), 502);
        write(path, "   \n");
        QVERIFY(!Book::load(path).error.isEmpty());
        write(path, QByteArray("\xff\0\x01", 3));
        QVERIFY(!Book::load(path).error.isEmpty());
    }

    void longBook()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("long.txt");
        const QString state = dir.filePath("progress");
        write(path, QByteArray("One two three four five.\n").repeated(30000));
        TestPicker picker;
        {
            Backend backend(picker, state);
            backend.openFile(path);
            QTRY_VERIFY(!backend.loading());
            QCOMPARE(backend.total(), 150000);
            QCOMPARE(backend.pageCount(), 600);
            backend.seek(99003);
            QCOMPARE(backend.page(), 396);
            QCOMPARE(backend.word(), "four");
            QCOMPARE(backend.wordsRead(), 0);
        }
        const QString moved = dir.filePath("renamed.txt");
        QVERIFY(QFile::rename(path, moved));
        Backend restored(picker, state);
        restored.start(moved);
        QTRY_VERIFY(!restored.loading());
        QCOMPARE(restored.position(), 99003);
        QCOMPARE(restored.recent().size(), 1);
    }

    void pdf()
    {
        const auto path = qEnvironmentVariable("PACE_TEST_PDF", "/usr/share/doc/graphviz/dotguide.pdf");
        if (!QFileInfo::exists(path))
            QSKIP("Set PACE_TEST_PDF to a multi-page text PDF.");
        const auto book = Book::load(path);
        QVERIFY2(book.error.isEmpty(), qPrintable(book.error));
        QVERIFY(book.pdf);
        QVERIFY(book.pageCount > 1);
        QVERIFY(book.pages.size() > 1);
        QVERIFY(book.pageNumbers[1] > book.pageNumbers[0]);
        QCOMPARE(book.pageAt(book.pages[1]), 1);
    }

    void invalid()
    {
        QTemporaryDir dir;
        for (const auto name : {"broken.epub", "broken.pdf", "other.mp3"}) {
            const auto path = dir.filePath(name);
            write(path, "Hello");
            QVERIFY(!Book::load(path).error.isEmpty());
        }
        TestPicker picker;
        Backend backend(picker, dir.filePath("state"));
        const QString title = backend.title();
        backend.seek(20);
        backend.toggle();
        QSignalSpy failure(&backend, &Backend::error);
        backend.openFile(dir.filePath("missing"));
        QTRY_COMPARE(failure.size(), 1);
        QVERIFY(!backend.playing());
        QCOMPARE(backend.title(), title);
        QCOMPARE(backend.position(), 20);
    }

    void playback()
    {
        QTemporaryDir dir;
        TestPicker picker;
        picker.selected = dir.filePath("a.txt");
        write(picker.selected, "First middle last.");
        const auto state = dir.filePath("state");
        {
            Backend backend(picker, state);
            backend.choose();
            QTRY_VERIFY(!backend.loading());
            QCOMPARE(backend.word(), "First");
            backend.setSpeed(10);
            QCOMPARE(backend.speed(), 50);
            QCOMPARE(backend.remainingSeconds(), 5);
            backend.setPunctuation(false);
            QCOMPARE(backend.remainingSeconds(), 4);
            backend.setSpeed(1300);
            QCOMPARE(backend.speed(), 1200);
            backend.seek(5000);
            QCOMPARE(backend.word(), "last.");
            backend.save();
            QCOMPARE(QSettings(state, QSettings::IniFormat).value("progressPercent").toInt(), 66);
            QCOMPARE(backend.wordsRead(), 0);
            backend.toggle();
            QTRY_VERIFY(backend.finished());
            QCOMPARE(backend.wordsRead(), 1);
            QVERIFY(!backend.playing());
            QCOMPARE(backend.remainingSeconds(), 0);
            backend.toggle();
            QCOMPARE(backend.position(), 0);
            backend.pause();
            QTest::qWait(100);
            QCOMPARE(backend.position(), 0);
            backend.toggle();
            QTRY_VERIFY(backend.finished());
            QCOMPARE(backend.wordsRead(), 4);
        }
        Backend restored(picker, state);
        restored.start();
        QTRY_VERIFY(!restored.loading());
        QCOMPARE(restored.wordsRead(), 4);
        QCOMPARE(QSettings(state, QSettings::IniFormat).value("progressPercent").toInt(), 100);
        QCOMPARE(restored.recent().size(), 1);
        QCOMPARE(restored.speed(), 1200);
        QVERIFY(restored.finished());
        QVERIFY(!restored.playing());
    }

    void independentPositions()
    {
        QTemporaryDir dir;
        TestPicker picker;
        const auto one = dir.filePath("one.txt"), two = dir.filePath("two.epub");
        write(one, "A story about rabbits");
        makeEpub(two);
        Backend backend(picker, dir.filePath("state"));
        backend.drop(QUrl::fromLocalFile(one));
        QTRY_VERIFY(!backend.loading());
        backend.seek(3);
        backend.openFile(two);
        QTRY_VERIFY(!backend.loading());
        QCOMPARE(backend.word(), "North");
        backend.goChapter(1);
        QCOMPARE(backend.page(), 1);
        QCOMPARE(backend.word(), "South");
        backend.openFile(one);
        QTRY_VERIFY(!backend.loading());
        QCOMPARE(backend.word(), "rabbits");
        backend.openFile(two);
        QTRY_VERIFY(!backend.loading());
        QCOMPARE(backend.word(), "South");
        QCOMPARE(backend.recent().size(), 2);
        backend.goPage(0);
        QCOMPARE(backend.position(), 0);
    }

    void themeChanges()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), "#FFD60A");
        write(dir.filePath("theme/colors.toml"), "accent = \"#112233\"\n");
        QTRY_COMPARE(theme.accent(), "#112233");
        QCOMPARE(theme.accentForeground(), "white");
    }

    void window()
    {
        QTemporaryDir dir;
        Translator translator(dir.filePath("language"));
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        TestPicker picker;
        picker.selected = dir.filePath("from-dialog.txt");
        write(picker.selected, "Hello from dialog.");
        Backend backend(picker, dir.filePath("state"));
        QQmlApplicationEngine engine;
        connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto grab = [window](QString name) {
            QTest::qWait(100);
            if (qEnvironmentVariableIsSet("PACE_SCREENSHOTS"))
                QVERIFY(window->grabWindow().save(name + ".png"));
        };
        std::function<QQuickItem *(QQuickItem *, QString)> find = [&find](QQuickItem *parent, QString name) -> QQuickItem * {
            if (parent->objectName() == name)
                return parent;
            for (auto *child : parent->childItems())
                if (auto *item = find(child, name))
                    return item;
            return nullptr;
        };
        auto click = [window, &find](const char *name) {
            auto item = find(window->contentItem(), name);
            QVERIFY2(item, name);
            QTest::mouseClick(window, Qt::LeftButton, {}, item->mapToScene(item->boundingRect().center()).toPoint());
        };
        grab("start");
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(backend.position(), 1);
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(backend.position(), 11);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(backend.speed(), 325);
        click("slower");
        QCOMPARE(backend.speed(), 300);
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(backend.playing());
        QTRY_VERIFY(backend.wordsRead() > 0);
        click("play");
        QVERIFY(!backend.playing());
        click("scrub");
        QVERIFY(qAbs(backend.position() - backend.total() / 2) <= 1);
        grab("middle");
        click("page");
        grab("page");
        click("pageNext");
        grab("next");
        auto text = find(window->contentItem(), "passage");
        QVERIFY(text);
        QTest::mouseClick(window, Qt::LeftButton, {}, text->mapToScene(QPointF(8, 14)).toPoint());
        QCOMPARE(backend.position(), backend.pageStart(2));
        click("contents");
        grab("chapters");
        click("entry0");
        QCOMPARE(backend.position(), 0);
        click("settings");
        grab("settings");
        click("family1");
        QCOMPARE(backend.typeface(), 1);
        click("punctuation");
        QVERIFY(!backend.punctuation());
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::keyClick(window, Qt::Key_L);
        grab("library");
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::keyClick(window, Qt::Key_Question);
        grab("help");
        QTest::keyClick(window, Qt::Key_Escape);
        window->resize(620, 470);
        write(dir.filePath("language"), "da");
        QTRY_COMPARE(translator.language(), "da");
        grab("small");
        click("open");
        QTRY_VERIFY(!backend.loading());
        QCOMPARE(backend.word(), "Hello");
        grab("text");
        click("library");
        grab("recent");
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(warnings.size(), 0);
    }
};

QTEST_MAIN(PaceTests)
#include "pace_tests.moc"
