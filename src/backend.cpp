#include "backend.h"

#include <QtConcurrentRun>

namespace {
// Delays are in tenths of a beat, including when a quote follows the mark.
int extraBeats(const QString &word)
{
    for (auto it = word.crbegin(); it != word.crend(); ++it) {
        if (QStringView(u".!?…。！？").contains(*it))
            return 10;
        if (QStringView(u",;:—，；：").contains(*it))
            return 5;
        if (!QStringView(u"\"'”’»)]}").contains(*it))
            break;
    }
    return 0;
}
}

Backend::Backend(FilePicker &picker, const QString &settingsPath, QObject *parent)
    : QObject(parent), m_picker(picker), m_settings(settingsPath, QSettings::IniFormat)
{
    m_speed = qBound(50, m_settings.value("speed", 300).toInt(), 1200);
    m_fontSize = qBound(40, m_settings.value("size", 84).toInt(), 128);
    m_typeface = qBound(0, m_settings.value("typeface", 0).toInt(), 2);
    m_punctuation = m_settings.value("punctuation", true).toBool();
    m_showContext = m_settings.value("context", true).toBool();
    m_timer.setTimerType(Qt::PreciseTimer);
    m_checkpoint.setInterval(3000);
    m_checkpoint.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Backend::advance);
    connect(&m_checkpoint, &QTimer::timeout, this, &Backend::save);
    connect(&m_picker, &FilePicker::picked, this, &Backend::openFile);
    connect(&m_picker, &FilePicker::failed, this, &Backend::error);
    connect(&m_import, &QFutureWatcher<Book>::finished, this, [this] {
        m_loading = false;
        emit loadingChanged();
        auto book = m_import.future().takeResult();
        if (!book.error.isEmpty()) {
            emit error(book.error);
            return;
        }
        activate(std::move(book));
        save();
    });
    activate(Book::example());
}

Backend::~Backend()
{
    save();
}

void Backend::start(const QString &path)
{
    const auto last = path.isEmpty() ? m_settings.value("last").toString() : path;
    if (!last.isEmpty())
        load(last);
}

void Backend::choose()
{
    if (loading())
        return;
    pause();
    m_picker.choose();
}

void Backend::openFile(const QString &path)
{
    if (loading())
        return;
    pause();
    save();
    load(path);
}

void Backend::load(const QString &path)
{
    m_loading = true;
    emit loadingChanged();
    m_import.setFuture(QtConcurrent::run(&Book::load, path));
}

void Backend::drop(const QUrl &url)
{
    if (url.isLocalFile())
        openFile(url.toLocalFile());
    else
        emit error(tr("Choose a local file."));
}

void Backend::example()
{
    if (loading())
        return;
    pause();
    save();
    activate(Book::example());
    save();
}

void Backend::activate(Book book)
{
    m_book = std::move(book);
    const QString prefix = "book/" + m_book.key + "/";
    m_position = qBound(0, m_settings.value(prefix + "position").toInt(), total() - 1);
    m_read = qMax(0, m_settings.value(prefix + "read").toInt());
    m_finished = m_position == total() - 1 && m_settings.value(prefix + "finished").toBool();
    // A suffix sum keeps the remaining time exact even with punctuation pauses.
    m_extraTime.resize(total() + 1);
    m_extraTime[total()] = 0;
    for (int i = total() - 1; i >= 0; --i)
        m_extraTime[i] = m_extraTime[i + 1] + extraBeats(m_book.words.at(i));
    if (!sample())
        remember();
    emit bookChanged();
    emit moved();
}

QVariantList Backend::recent() const
{
    return m_settings.value("recent").toList();
}

void Backend::remember()
{
    auto entries = recent();
    entries.removeIf([this](const QVariant &entry) {
        const auto item = entry.toMap();
        return item.value("path") == m_book.path || item.value("key") == m_book.key;
    });
    entries.prepend(QVariantMap{{"path", m_book.path}, {"title", title()}, {"key", m_book.key}});
    m_settings.setValue("recent", entries.mid(0, 10));
}

void Backend::save()
{
    m_checkpoint.stop();
    const QString prefix = "book/" + m_book.key + "/";
    m_settings.setValue(prefix + "position", m_position);
    m_settings.setValue(prefix + "read", m_read);
    m_settings.setValue(prefix + "finished", m_finished);
    if (!m_loading) {
        m_settings.setValue("last", m_book.path);
        m_settings.setValue("progressPercent", m_finished ? 100 : 100 * m_position / total());
    }
    m_settings.sync();
    if (m_settings.status() != QSettings::NoError && !m_storageWarning) {
        m_storageWarning = true;
        emit error(tr("Cannot save progress. Check permissions for %1.").arg(m_settings.fileName()));
    }
}

QStringList Backend::chapters() const
{
    QStringList list;
    for (const auto &section : m_book.sections)
        list.append(section.name.isEmpty() ? tr("Section %1").arg(list.size() + 1) : section.name);
    return list;
}

void Backend::resetTimer()
{
    const int beats = 10 + (m_punctuation ? extraBeats(word()) : 0);
    m_timer.start(qRound(6000.0 * beats / m_speed));
}

int Backend::remainingSeconds() const
{
    if (finished())
        return 0;
    const int tenths = 10 * (total() - m_position) + (m_punctuation ? m_extraTime[m_position] : 0);
    return (tenths * 6 + m_speed - 1) / m_speed;
}

void Backend::toggle()
{
    if (playing()) {
        pause();
        return;
    }
    if (loading())
        return;
    if (finished())
        seek(0);
    resetTimer();
    emit playingChanged();
}

void Backend::pause()
{
    if (!playing())
        return;
    m_timer.stop();
    emit playingChanged();
    save();
}

void Backend::advance()
{
    ++m_read;
    if (m_position + 1 == total()) {
        m_finished = true;
        pause();
    } else {
        ++m_position;
        resetTimer();
        if (!m_checkpoint.isActive())
            m_checkpoint.start();
    }
    emit moved();
}

void Backend::seek(int index)
{
    if (loading())
        return;
    pause();
    m_position = qBound(0, index, total() - 1);
    m_finished = false;
    emit moved();
    if (!m_checkpoint.isActive())
        m_checkpoint.start();
}

void Backend::goChapter(int index)
{
    if (index >= 0 && index < m_book.sections.size())
        seek(m_book.sections[index].start);
}

void Backend::goPage(int index)
{
    if (index >= 0 && index < readablePages())
        seek(pageStart(index));
}

int Backend::pageLength(int index) const
{
    return m_book.endOfPage(index) - pageStart(index);
}

QString Backend::pageText(int index, const QColor &accent) const
{
    if (index < 0 || index >= readablePages())
        return {};
    QString html;
    const auto end = m_book.endOfPage(index);
    for (int i = pageStart(index); i < end; ++i) {
        const QString style = i == m_position
            ? "font-weight:bold; text-decoration:underline; color:" + accent.name()
            : "text-decoration:none; color:#dedee2";
        html += "<a href=\"" + QString::number(i) + "\" style=\"" + style + "\">"
                + m_book.words.at(i).toHtmlEscaped() + "</a> ";
    }
    return html;
}

QString Backend::context(bool before) const
{
    const int start = before ? qMax(0, m_position - 10) : m_position + 1;
    return m_book.words.mid(start, before ? m_position - start : 10).join(' ');
}

void Backend::settingsUpdated()
{
    m_settings.setValue("speed", m_speed);
    m_settings.setValue("size", m_fontSize);
    m_settings.setValue("typeface", m_typeface);
    m_settings.setValue("punctuation", m_punctuation);
    m_settings.setValue("context", m_showContext);
    if (playing())
        resetTimer();
    emit settingsChanged();
}

void Backend::setSpeed(int value)
{
    m_speed = qBound(50, value, 1200);
    settingsUpdated();
}

void Backend::setFontSize(int value)
{
    m_fontSize = qBound(40, value, 128);
    settingsUpdated();
}

void Backend::setTypeface(int value)
{
    m_typeface = qBound(0, value, 2);
    settingsUpdated();
}

void Backend::setPunctuation(bool value)
{
    m_punctuation = value;
    settingsUpdated();
}

void Backend::setShowContext(bool value)
{
    m_showContext = value;
    settingsUpdated();
}
