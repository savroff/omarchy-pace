#pragma once

static void write(const QString &path, const QByteArray &data)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    QCOMPARE(f.write(data), data.size());
}

static void makeEpub(const QString &path)
{
    zip_t *archive = zip_open(QFile::encodeName(path), ZIP_CREATE, nullptr);
    QVERIFY(archive);
    auto add = [archive](const char *name, const char *text) {
        auto *source = zip_source_buffer(archive, text, strlen(text), 0);
        QVERIFY(source);
        QVERIFY(zip_file_add(archive, name, source, 0) >= 0);
    };
    add("mimetype", "application/epub+zip");
    add("META-INF/container.xml", R"(<container><rootfiles>
        <rootfile full-path="Book/package.opf"/></rootfiles></container>)");
    add("Book/package.opf", R"(<package xmlns:dc="http://purl.org/dc/elements/1.1/">
        <metadata><dc:title>Salt &amp; Sea</dc:title><dc:creator>M. Guest</dc:creator></metadata>
        <manifest><item id="a" href="A.xhtml"/><item id="toc" properties="nav" href="toc.xhtml"/>
        <item id="b" href="../Chapters/B%202.xhtml#anchor"/></manifest>
        <spine><itemref idref="toc"/><itemref idref="b"/><itemref idref="a"/>
        <itemref idref="notes" linear="no"/></spine></package>)");
    add("Book/A.xhtml", "<html><body><h1>South</h1><p>Rock &amp; sea.</p></body></html>");
    add("Chapters/B 2.xhtml", R"(<html xmlns="http://www.w3.org/1999/xhtml"><head><title>Page title</title>
        <style>body{color:red}</style></head><body><h2>North</h2><p>Sun<em>light</em></p><p>on ice.</p>
        <script>ignore()</script><span hidden="hidden">invisible</span></body></html>)");
    QCOMPARE(zip_close(archive), 0);
}

