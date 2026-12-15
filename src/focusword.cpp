#include "focusword.h"

#include <QPainter>
#include <QTextBoundaryFinder>
#include <QTextLayout>

FocusWord::FocusWord(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    connect(this, &FocusWord::changed, this, [this] { update(); });
}

QPair<int, int> FocusWord::pivot(const QString &word)
{
    // Count grapheme clusters, ignoring quotes and punctuation when picking a letter.
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, word);
    QList<QPair<int, int>> letters;
    int start = 0;
    int firstLength = 0;
    for (int end = finder.toNextBoundary(); end != -1; end = finder.toNextBoundary()) {
        if (start == 0)
            firstLength = end;
        if (word.at(start).isLetterOrNumber() || word.at(start).isHighSurrogate())
            letters.append({start, end - start});
        start = end;
    }
    const int count = letters.size();
    if (count < 1)
        return {0, firstLength};
    const int index = count == 1 ? 0 : count <= 5 ? 1 : count <= 9 ? 2 : count <= 13 ? 3 : 4;
    return letters.at(index);
}

void FocusWord::paint(QPainter *painter)
{
    if (m_word.isEmpty() || width() < 4 || height() < 4)
        return;
    const auto [start, length] = pivot(m_word);
    QTextLayout layout(m_word, m_font);
    QTextCharFormat format;
    format.setForeground(m_accent);
    layout.setFormats({{start, length, format}});
    layout.beginLayout();
    auto line = layout.createLine();
    line.setNumColumns(m_word.size());
    layout.endLayout();
    // Measuring and drawing a single shaped line preserves kerning and RTL runs.
    const qreal focus = (line.cursorToX(start) + line.cursorToX(start + length)) / 2;
    const qreal half = qMax(focus, line.naturalTextWidth() - focus);
    const qreal scale = qMin(1., qMin((width() / 2 - 2) / qMax(1., half), height() / line.height()));
    painter->setRenderHint(QPainter::TextAntialiasing);
    painter->setPen(QColor("#f5f3ed"));
    painter->translate(width() / 2, height() / 2);
    painter->scale(scale, scale);
    layout.draw(painter, {-focus, -line.height() / 2});
}
