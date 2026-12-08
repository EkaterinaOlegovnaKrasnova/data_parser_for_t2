#ifndef PARCER_WINDOW_H
#define PARCER_WINDOW_H

#include <QWidget>
#include <memory>
#include "qboxlayout.h"
#include "qlineedit.h"
#include "qradiobutton.h"
#include "reader_mdb.h"
#include <QButtonGroup>
#include <set>
#include "reader_config_all.h"
#include "fishbuble_label.h"
namespace Ui {
class parcer_window;
}

class parcer_window : public QWidget
{
    Q_OBJECT

public:
    explicit parcer_window(QWidget *parent = nullptr);// Конструктор
    ~parcer_window();// Деструктор
    void setReader(std::shared_ptr<reader_mdb> reader);// наастройка ридера базы данных
    void setConfigReader(std::shared_ptr<reader_config_all> config_reader); // настройка ридера бд2
    // Создаёт динамические виджеты (поля ввода + радиокнопки) для сайтов/азимутов
    void createSiteAzimuthWidgets();
    void clearAllWidgets();// Удаляет/очищает все динамически созданные виджеты
    // Возвращает выбранные азимуты в виде «сайт → список азимутов»
    QMap<QString, QStringList> getSelectedAzimuth() const;
    // Ищет секторы по сайту и списку азимутов
    void find_sectors(const QString site, const QStringList& list);
    //  void exportToExcel(const QString& filename);//Экспорт в Excel по имени файла
    void exportToExcel_target(const QString& filename);// Экспорт целевых данных в Excel по имени файла
    vector<Sector>get_all_target_sectors()const;// Возвращает все целевые секторы (vector<Sector>)
    // Устанавливает указатель на главное окно (inline-сеттер)
    void setMainWindow(QWidget* mainWindow) { m_mainWindow = mainWindow; }
    // void export_file(const QString& filename);// Экспорт в файл
public slots:
    void on_lineEdit_enter_sites_textChanged(const QString &arg1);//реакция на изменение текста в поле ввода сайтов
    void on_lineEdit_enter_sites_returnPressed();// реакция на нажатие Enter в поле ввода сайтов
    void on_pushButton_clicked();//реакция на нажатие pushButton
    void on_pushButton_2_clicked();//реакция на нажатие pushButton_2
    void onRadioButtonClicked(); //обработка кликов по радио-кнопкам
    void paintEvent(QPaintEvent *event) override;// отрисовка
protected:
    void closeEvent(QCloseEvent* event) override; //обработчик события закрытия окна
private slots:
    void on_pushButton_3_clicked();//реакция на нажатие pushButton_3
private:
    Ui::parcer_window *ui;
    std::shared_ptr<reader_mdb> m_reader;// указатель на reader_mdb
    std::shared_ptr<reader_config_all> m_config_reader; // указатель на reader_config_all
    set<QString> sites;// Множество уникальных сайтов
    // Динамически созданные пары «поле ввода — радиокнопка»
    std::vector<std::pair<QLineEdit*, QRadioButton*>> dynamicPairs;
    QVBoxLayout* azimuthLayout;// Вертикальный компоновщик для динамических виджетов азимутов
    QButtonGroup* buttonGroup;// Группа радиокнопок (для взаимоисключающего выбора)
    QMap<QString, QStringList> m_selectedAzimuths; // Выбранные азимуты: «сайт → список азимутов»
    QMap <QString,vector<Azimuth>> target_data;// Целевые данные: «сайт → вектор азимутов Azimuth»
    QWidget* m_mainWindow = nullptr;// Указатель на главное окно (nullptr, пока не установлен)
    FishBubbleLabel* m_bubble2 = nullptr;// Указатель на второй пузырь (nullptr, пока не создан)
};

#endif // PARCER_WINDOW_H
