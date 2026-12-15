#pragma once

#include "book.h"
#include "filepicker.h"

#include <QColor>
#include <QFutureWatcher>
#include <QSettings>
#include <QTimer>
#include <QUrl>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString title READ title NOTIFY bookChanged)
    Q_PROPERTY(QString author READ author NOTIFY bookChanged)
    Q_PROPERTY(bool sample READ sample NOTIFY bookChanged)
    Q_PROPERTY(bool pdf READ pdf NOTIFY bookChanged)
    Q_PROPERTY(int total READ total NOTIFY bookChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY bookChanged)
    Q_PROPERTY(int readablePages READ readablePages NOTIFY bookChanged)
    Q_PROPERTY(QStringList chapters READ chapters NOTIFY bookChanged)
    Q_PROPERTY(QVariantList recent READ recent NOTIFY bookChanged)
    Q_PROPERTY(int position READ position NOTIFY moved)
    Q_PROPERTY(int chapter READ chapter NOTIFY moved)
    Q_PROPERTY(int page READ page NOTIFY moved)
    Q_PROPERTY(QString word READ word NOTIFY moved)
    Q_PROPERTY(int wordsRead READ wordsRead NOTIFY moved)
    Q_PROPERTY(bool finished READ finished NOTIFY moved)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(int speed READ speed WRITE setSpeed NOTIFY settingsChanged)
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY settingsChanged)
    Q_PROPERTY(int typeface READ typeface WRITE setTypeface NOTIFY settingsChanged)
    Q_PROPERTY(bool punctuation READ punctuation WRITE setPunctuation NOTIFY settingsChanged)
    Q_PROPERTY(bool showContext READ showContext WRITE setShowContext NOTIFY settingsChanged)

public:
    Backend(FilePicker &picker, const QString &settingsPath, QObject *parent = nullptr);
    ~Backend() override;
    void start(const QString &path = {});
    QString title() const { return m_book.title; }
    QString author() const { return m_book.author; }
    bool sample() const { return m_book.sample; }
    bool pdf() const { return m_book.pdf; }
    int total() const { return m_book.words.size(); }
    int pageCount() const { return m_book.pageCount; }
    int readablePages() const { return m_book.pages.size(); }
    QStringList chapters() const;
    QVariantList recent() const;
    int position() const { return m_position; }
    int chapter() const { return m_book.sectionAt(m_position); }
    int page() const { return m_book.pageAt(m_position); }
    QString word() const { return m_book.words.value(m_position); }
    int wordsRead() const { return m_read; }
    bool finished() const { return m_finished; }
    bool playing() const { return m_timer.isActive(); }
    bool loading() const { return m_loading; }
    int speed() const { return m_speed; }
    int fontSize() const { return m_fontSize; }
    int typeface() const { return m_typeface; }
    bool punctuation() const { return m_punctuation; }
    bool showContext() const { return m_showContext; }
    void setSpeed(int value);
    void setFontSize(int value);
    void setTypeface(int value);
    void setPunctuation(bool value);
    void setShowContext(bool value);

    Q_INVOKABLE void choose();
    Q_INVOKABLE void openFile(const QString &path);
    Q_INVOKABLE void drop(const QUrl &url);
    Q_INVOKABLE void example();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void seek(int index);
    Q_INVOKABLE void goChapter(int index);
    Q_INVOKABLE void goPage(int index);
    Q_INVOKABLE int pageStart(int index) const { return m_book.pages.value(index); }
    Q_INVOKABLE int pageNumber(int index) const { return m_book.pageNumbers.value(index); }
    Q_INVOKABLE int pageLength(int index) const;
    Q_INVOKABLE QString pageText(int index, const QColor &accent) const;
    Q_INVOKABLE QString context(bool before) const;
    Q_INVOKABLE int remainingSeconds() const;
    Q_INVOKABLE void save();

signals:
    void bookChanged();
    void moved();
    void playingChanged();
    void loadingChanged();
    void settingsChanged();
    void error(const QString &message);

private:
    void load(const QString &path);
    void activate(Book book);
    void advance();
    void resetTimer();
    void settingsUpdated();
    void remember();
    FilePicker &m_picker;
    QSettings m_settings;
    Book m_book;
    QFutureWatcher<Book> m_import;
    QTimer m_timer, m_checkpoint;
    QVector<int> m_extraTime;
    int m_position = 0, m_read = 0;
    int m_speed = 300, m_fontSize = 84, m_typeface = 0;
    bool m_finished = false, m_loading = false, m_punctuation = true, m_showContext = true;
    bool m_storageWarning = false;
};
