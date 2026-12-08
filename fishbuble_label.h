#ifndef FISHBUBBLELABEL_H
#define FISHBUBBLELABEL_H

#include <QLabel>
#include <QPainter>
#include <QPainterPath>

class FishBubbleLabel : public QLabel
{
    Q_OBJECT

public:
    // Конструктор: принимает текст и родительский виджет (по умолчанию nullptr)
    explicit FishBubbleLabel(const QString& text, QWidget* parent = nullptr);
    void setDefaultText(const QString& t);  // Устанавливает текст по умолчанию (для сброса)
    void reset();                           // Сбрасывает виджет к состоянию с текстом по умолчанию
    void setBubbleText(const QString& text); // Устанавливает текст, отображаемый в «пузыре»

protected:
// Переопределяем обработчик события отрисовки
    void paintEvent(QPaintEvent* event) override;
private:
    int m_tailHeight = 30;// Высота «хвостика» пузыря в пикселях (инициализация по умолчанию)
    int m_tailWidth  = 40;// Ширина «хвостика» пузыря в пикселях (инициализация по умолчанию)
    int m_radius     = 20;// Радиус скругления углов пузыря в пикселях (инициализация по умолчанию)
    int m_tailSide   = 0;// Сторона, с которой рисуется хвостик (0 — по умолчанию, например, слева)
    QString m_defaultText;// Хранит текст по умолчанию для возможности сброса (reset)
};

#endif // FISHBUBBLELABEL_H
