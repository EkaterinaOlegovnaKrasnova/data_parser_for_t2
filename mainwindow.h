#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QImageReader>
#include <QDebug>
#include <QMainWindow>
#include <memory>
#include "reader_mdb.h"
#include "reader_config_all.h"
#include <QPainter>
#include "fishbuble_label.h"
#include <QLineEdit>
#include <QDir>
QT_BEGIN_NAMESPACE


namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);// Конструктор
    static const bool DEMO_MODE = true;//флаг демонстрационного режима
    ~MainWindow();// Деструктор
    bool path_validation(const QString &path);// Проверяет корректность/существование указанного пути
    FishBubbleLabel* m_bubble = nullptr;// Указатель на виджет-пузырь (nullptr, пока не создан)
    bool eventFilter(QObject* obj, QEvent* event); //фильтр событий для перехвата событий у объектов
    //диалог выбора файла и записывает результат в указанное поле ввода
    void openFileDialogFor(QLineEdit* lineEdit);
    static QString lastDir;//последний использованный каталог (общий для всех экземпляров)
public slots:
    void on_lineEdit_1_textChanged(const QString &arg1);//реакция на изменение текста в lineEdit_1
    void on_pushButton_1_clicked();//реакция на нажатие pushButton_1
    void on_lineEdit_1_returnPressed();//реакция на нажатие Enter в lineEdit_1
    void paintEvent(QPaintEvent *);//Переопределяем обработчик события отрисовки
    void on_lineEdit_2_textChanged(const QString &arg1);//реакция на изменение текста в lineEdit_2
private slots:
    void on_lineEdit_2_returnPressed();//реакция на нажатие Enter в lineEdit_2
private:
    Ui::MainWindow *ui;// Указатель на ui
    std::shared_ptr<reader_mdb> m_reader;//указатель на объект reader_mdb
    std::shared_ptr<reader_config_all> m_config_reader; //указатель на объект reader_config_all
};

#endif // MAINWINDOW_H
