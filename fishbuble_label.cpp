#include "fishbuble_label.h"

FishBubbleLabel::FishBubbleLabel(const QString& text, QWidget* parent)
    : QLabel(text, parent)
    , m_defaultText(text)
{
    setWordWrap(true);
    setAlignment(Qt::AlignTop|Qt::AlignHCenter);
    setContentsMargins(25, 20, 25, m_tailHeight + 10);
    setStyleSheet(
        "QLabel {"
        "   color: rgb(101, 29, 14);"
        "   font-family: 'Times New Roman';"
        "  font-style:italic;"
        "   font-size: 16px;"
        "   font-weight: normal;"
        "   background: transparent;"
        "}"
        );
    setMinimumSize(250, 150);
}


void FishBubbleLabel::reset()
{
    setText(m_defaultText);
    update();
}


void FishBubbleLabel::setDefaultText(const QString& t)
{
    m_defaultText = t;
}


void FishBubbleLabel::setBubbleText(const QString& text)
{
    setText(text);
    update();
}

void FishBubbleLabel::paintEvent(QPaintEvent* event)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF bodyRect(2, 2,
                    width() - 4,
                    height() - m_tailHeight - 4);
    QPainterPath path;
    path.addRoundedRect(bodyRect, m_radius, m_radius);
    QPainterPath tail;
    if (m_tailSide == 0) {
        // Слева
        QPointF tl(bodyRect.left() + 30, bodyRect.bottom());
        QPointF tr(bodyRect.left() + 30 + m_tailWidth, bodyRect.bottom());
        QPointF bot(bodyRect.left() + 20, bodyRect.bottom() + m_tailHeight);
        tail.moveTo(tl);
        tail.lineTo(tr);
        tail.lineTo(bot);
    } else {
        QPointF tl(bodyRect.right() - 30 - m_tailWidth, bodyRect.bottom());
        QPointF tr(bodyRect.right() - 30, bodyRect.bottom());
        QPointF bot(bodyRect.right() - 20, bodyRect.bottom() + m_tailHeight);
        tail.moveTo(tl);
        tail.lineTo(tr);
        tail.lineTo(bot);
    }
    tail.closeSubpath();
    path = path.united(tail);
    p.setBrush(QColor(196, 209, 218));
    p.setPen(QPen(QColor(101, 29, 14), 1));
    p.drawPath(path);
    QLabel::paintEvent(event);
}
