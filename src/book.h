#pragma once

#include <QStringList>
#include <QVector>

struct Section {
    QString name;
    int start;
};

struct Book {
    QString title, author, path, key, error;
    QStringList words;
    QVector<Section> sections;
    // Physical PDF page numbers may have gaps, e.g. illustrated front matter.
    QVector<int> pages;
    QVector<int> pageNumbers;
    int pageCount = 0;
    bool pdf = false;
    bool sample = false;

    static Book load(const QString &path);
    static Book example();
    int pageAt(int position) const;
    int sectionAt(int position) const;
    int endOfPage(int index) const;
};
