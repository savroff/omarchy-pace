#include "book.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QHash>
#include <QProcess>
#include <QRegularExpression>
#include <QStringConverter>
#include <QUrl>
#include <QXmlStreamReader>
#include <libxml/HTMLparser.h>
#include <md4c-html.h>
#include <zip.h>
#include <algorithm>
#include <memory>

namespace {
constexpr int pageSize = 250;
constexpr int textLimit = 64 * 1024 * 1024;
constexpr int wordLimit = 2000000;

QString tr(const char *source) { return QCoreApplication::translate("Book", source); }

void append(Book &book, QString text, const QString &heading = {}, int physicalPage = 0)
{
    if (!book.error.isEmpty())
        return;
    text.remove(QChar(0xad));
    static const QRegularExpression token(R"([^\s\x{200B}]+)", QRegularExpression::UseUnicodePropertiesOption);
    static const QRegularExpression content(R"([\p{L}\p{N}\p{S}&])");
    const int start = book.words.size();
    auto it = token.globalMatch(text);
    while (it.hasNext()) {
        auto word = it.next().captured();
        if (!word.contains(content)) {
            if (book.words.size() > start && book.words.last().size() + word.size() < 512)
                book.words.last().append(word);
            continue;
        }
        if (book.words.size() >= wordLimit || word.size() > 4096) {
            book.error = tr("This document is too large or contains an unusually long word.");
            return;
        }
        book.words.append(word);
    }
    if (start == book.words.size())
        return;
    if (!physicalPage || book.sections.isEmpty())
        book.sections.append({heading.simplified(), start});
    if (physicalPage) {
        book.pages.append(start);
        book.pageNumbers.append(physicalPage);
    } else {
        for (int i = start; i < book.words.size(); i += pageSize) {
            book.pages.append(i);
            book.pageNumbers.append(++book.pageCount);
        }
    }
}

using Document = std::unique_ptr<xmlDoc, decltype(&xmlFreeDoc)>;

QString attribute(xmlNode *node, const char *name)
{
    xmlChar *value = xmlGetProp(node, BAD_CAST name);
    const auto result = QString::fromUtf8(reinterpret_cast<const char *>(value));
    xmlFree(value);
    return result;
}

// Keep inline markup inside words, but preserve whitespace between blocks.
// Only the text nodes enter the reader. No styles, images or scripts are loaded.
void extract(xmlNode *node, QString &text, QString &heading, QString &title)
{
    for (; node; node = node->next) {
        if (node->type == XML_TEXT_NODE || node->type == XML_CDATA_SECTION_NODE) {
            text += QString::fromUtf8(reinterpret_cast<const char *>(node->content));
            continue;
        }
        if (node->type != XML_ELEMENT_NODE)
            continue;
        const QByteArrayView tag(reinterpret_cast<const char *>(node->name));
        if (tag == "title") {
            if (title.isEmpty()) {
                auto value = xmlNodeGetContent(node);
                title = QString::fromUtf8(reinterpret_cast<const char *>(value)).simplified();
                xmlFree(value);
            }
            continue;
        }
        if (tag == "script" || tag == "style" || tag == "nav" || tag == "svg" ||
            tag == "noscript" || tag == "template" || tag == "rt" ||
            xmlHasProp(node, BAD_CAST "hidden") || attribute(node, "aria-hidden") == "true")
            continue;
        const bool header = tag == "h1" || tag == "h2" || tag == "h3" ||
                            tag == "h4" || tag == "h5" || tag == "h6";
        const bool block = header || tag == "br" || tag == "p" || tag == "div" ||
            tag == "li" || tag == "hr" || tag == "td" || tag == "th" || tag == "pre" ||
            tag == "blockquote" || tag == "section" || tag == "article" || tag == "figcaption";
        if (block)
            text += '\n';
        const auto start = text.size();
        extract(node->children, text, heading, title);
        if (header && heading.isEmpty())
            heading = text.mid(start).simplified();
        if (block)
            text += '\n';
    }
}

void markup(Book &book, const QByteArray &data, bool markdown)
{
    Document doc(htmlReadMemory(data.constData(), data.size(), nullptr, "UTF-8",
                 HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING | HTML_PARSE_NONET), xmlFreeDoc);
    if (!doc) {
        book.error = tr("Could not read the book’s text.");
        return;
    }
    QString text, heading, title;
    extract(xmlDocGetRootElement(doc.get()), text, heading, title);
    if (markdown && !heading.isEmpty())
        book.title = heading;
    append(book, text, heading.isEmpty() ? title : heading);
}

void epub(Book &book)
{
    std::unique_ptr<zip_t, decltype(&zip_discard)> archive(
        zip_open(QFile::encodeName(book.path).constData(), ZIP_RDONLY, nullptr), zip_discard);
    const QString invalid = tr("This EPUB is damaged, protected, or missing a chapter.");
    if (!archive) {
        book.error = invalid;
        return;
    }
    quint64 remaining = textLimit;
    auto read = [&](const QString &name) -> QByteArray {
        zip_stat_t stat;
        const auto path = name.toUtf8();
        if (zip_stat(archive.get(), path.constData(), 0, &stat) != 0 || stat.size > remaining) {
            book.error = tr("An EPUB entry is missing or too large.");
            return {};
        }
        remaining -= stat.size;
        QByteArray data(stat.size, Qt::Uninitialized);
        std::unique_ptr<zip_file_t, decltype(&zip_fclose)> file(
            zip_fopen(archive.get(), path.constData(), 0), zip_fclose);
        if (!file || zip_fread(file.get(), data.data(), stat.size) != qint64(stat.size)) {
            book.error = invalid;
            return {};
        }
        return data;
    };

    QString package;
    QXmlStreamReader container(read("META-INF/container.xml"));
    while (!container.atEnd()) {
        container.readNext();
        if (container.isStartElement() && container.name() == u"rootfile") {
            package = container.attributes().value("full-path").toString();
            break;
        }
    }
    if (package.isEmpty()) {
        book.error = invalid;
        return;
    }

    QXmlStreamReader opf(read(package));
    const auto prefix = package.left(package.lastIndexOf('/') + 1);
    QHash<QString, QString> files;
    QStringList spine;
    while (!opf.atEnd()) {
        opf.readNext();
        if (!opf.isStartElement())
            continue;
        const auto attrs = opf.attributes();
        const auto name = opf.name();
        if (name == u"title") {
            const QString title = opf.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
            if (!title.isEmpty())
                book.title = title;
        } else if (name == u"creator" && book.author.isEmpty()) {
            book.author = opf.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
        } else if (name == u"item") {
            const auto href = attrs.value("href").toString();
            const auto type = attrs.value("media-type");
            const bool skip = type.startsWith(u"image/") ||
                              attrs.value("properties").toString().split(' ').contains("nav");
            const auto relative = QUrl::fromEncoded(href.toUtf8()).path(QUrl::FullyDecoded);
            files.insert(attrs.value("id").toString(), skip ? "" : QDir::cleanPath(prefix + relative));
        } else if (name == u"itemref" && attrs.value("linear") != u"no") {
            spine.append(attrs.value("idref").toString());
        }
    }
    if (opf.hasError() || spine.isEmpty()) {
        book.error = invalid;
        return;
    }
    for (const auto &id : spine) {
        if (!files.contains(id)) {
            book.error = invalid;
            return;
        }
        if (files[id].isEmpty())
            continue;
        const auto data = read(files[id]);
        if (!book.error.isEmpty())
            return;
        if (!data.trimmed().isEmpty())
            markup(book, data, false);
        if (!book.error.isEmpty())
            return;
    }
}

void readPdf(Book &book)
{
    book.pdf = true;
    QProcess process;
    process.start("pdftotext", {"-enc", "UTF-8", "-eol", "unix", book.path, "-"});
    if (!process.waitForStarted()) {
        book.error = tr("Install Poppler (pdftotext) to open PDFs.");
        return;
    }
    QElapsedTimer elapsed;
    elapsed.start();
    while (process.state() != QProcess::NotRunning) {
        process.waitForFinished(100);
        if (process.bytesAvailable() > textLimit || elapsed.elapsed() > 60000) {
            process.kill();
            process.waitForFinished();
            book.error = tr("This PDF is too large or took too long to open.");
            return;
        }
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        book.error = tr("Could not open this PDF. Check that it is readable and unlocked.");
        return;
    }
    auto pages = QString::fromUtf8(process.readAllStandardOutput()).split('\f');
    if (!pages.isEmpty() && pages.last().isEmpty())
        pages.removeLast();
    book.pageCount = pages.size();
    static const QRegularExpression hyphen(R"((?<=\p{L})-\h*\n\h*(?=\p{Ll}))");
    for (int i = 0; i < pages.size(); ++i)
        append(book, pages[i].replace(hyphen, ""), {}, i + 1);
    if (book.words.isEmpty())
        book.error = tr("No selectable text found. Scanned PDFs need OCR first.");
}

void plain(Book &book, QFile &file, bool markdown)
{
    if (file.size() > textLimit) {
        book.error = tr("This text file is larger than 64 MiB.");
        return;
    }
    const auto data = file.readAll();
    const auto encoding = QStringConverter::encodingForData(data).value_or(QStringConverter::Utf8);
    QStringDecoder decoder(encoding, QStringConverter::Flag::Stateless);
    QString text = decoder(data);
    if (decoder.hasError() || text.contains(QChar::Null)) {
        book.error = tr("Could not decode this text. Save it as UTF-8 and try again.");
        return;
    }
    if (!markdown) {
        append(book, text);
        return;
    }
    static const QRegularExpression frontMatter(R"(\A---\r?\n.*?\r?\n---(?:\r?\n|\z))",
                                                 QRegularExpression::DotMatchesEverythingOption);
    text.remove(frontMatter);
    const auto utf8 = text.toUtf8();
    QByteArray html;
    const auto collect = [](const char *bytes, MD_SIZE size, void *target) {
        static_cast<QByteArray *>(target)->append(bytes, size);
    };
    if (md_html(utf8.constData(), utf8.size(), collect, &html, MD_DIALECT_GITHUB, 0) != 0) {
        book.error = tr("Could not read the Markdown file.");
        return;
    }
    if (!html.isEmpty())
        markup(book, html, true);
}
}

Book Book::load(const QString &path)
{
    Book book;
    QFileInfo info(path);
    book.title = info.completeBaseName();
    book.path = info.absoluteFilePath();
    QFile file(path);
    if (!info.isFile() || !file.open(QIODevice::ReadOnly)) {
        book.error = tr("Cannot open %1. Check the file and its permissions.").arg(info.fileName());
        return book;
    }
    const QString extension = info.suffix().toLower();
    if (extension == "epub")
        epub(book);
    else if (extension == "pdf")
        readPdf(book);
    else if (extension == "txt" || extension == "md" || extension == "markdown")
        plain(book, file, extension != "txt");
    else
        book.error = tr("Open an EPUB, TXT, Markdown, or PDF file.");
    if (book.error.isEmpty() && book.words.isEmpty())
        book.error = tr("No readable words found. Check that the book contains unprotected text.");
    if (book.error.isEmpty()) {
        // The same text can resume after a move or rename. Revised books start fresh.
        QCryptographicHash hash(QCryptographicHash::Sha256);
        for (const auto &word : book.words) {
            hash.addData(word.toUtf8());
            hash.addData(QByteArrayView(" ", 1));
        }
        book.key = QString::fromLatin1(hash.result().toHex());
    }
    return book;
}

Book Book::example()
{
    Book book;
    book.sample = true;
    book.key = "sample-1";
    book.title = tr("The Light Between Islands");
    book.author = tr("Sample book");
    QFile file(":/sample.txt");
    if (file.open(QIODevice::ReadOnly)) {
        const auto chapters = QString::fromUtf8(file.readAll()).split("## ", Qt::SkipEmptyParts);
        for (const auto &chapter : chapters)
            append(book, chapter.section('\n', 1), chapter.section('\n', 0, 0));
    }
    return book;
}

int Book::pageAt(int position) const
{
    return std::upper_bound(pages.begin(), pages.end(), position) - pages.begin() - 1;
}

int Book::sectionAt(int position) const
{
    return std::upper_bound(sections.begin(), sections.end(), position,
        [](int word, const Section &section) { return word < section.start; }) - sections.begin() - 1;
}

int Book::endOfPage(int index) const
{
    return pages.value(index + 1, words.size());
}
