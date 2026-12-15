#pragma once

#include <QQuickPaintedItem>

class FocusWord : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QString word MEMBER m_word NOTIFY changed)
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY changed)
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY changed)

public:
    explicit FocusWord(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    static QPair<int, int> pivot(const QString &word);

signals:
    void changed();

private:
    QString m_word;
    QColor m_accent;
    QFont m_font;
};
