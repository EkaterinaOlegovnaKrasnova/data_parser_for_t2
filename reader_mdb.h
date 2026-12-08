#ifndef READER_MDB_H
#define READER_MDB_H
#include <QString>
#include <QFileInfo>
#include <QPair>
#include <vector>

//#include <QMultiMap>
#include <QMap>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QString>
using namespace std;

struct Sector{ // структура описывает один сектор
    QString sectorname;// Имя сектора (например, «Sector-1»)
    QString techname; // Технология (например, «LTE», «3G»)
    QString bs_name; // Имя базовой станции (BS — Base Station)
    Sector(const QString& sectorname,const QString& techname,const QString& bs_name) // Конструктор
        :sectorname(sectorname),techname(techname),bs_name(bs_name){}
};

struct Azimuth{ // Azimuth описывает один азимут и его секторы
    unsigned int azimuth;// Значение азимута (целое беззнаковое, например, 0–359)
    vector <Sector> sectors;// Вектор секторов, относящихся к этому азимуту
    // Конструктор структуры Azimuth
    Azimuth(unsigned int azimuth,const vector<Sector>& sectors):azimuth(azimuth),sectors(sectors){}
};


class reader_mdb // класс чтения бд
{
    QString path;// Путь к файлу базы данных
    QFileInfo fileInfo;// Информация о файле базы данных (путь, размер, существование)
    QMap<QString, std::vector<Azimuth>> data; // Основные данные: «сайт → вектор азимутов» (результат парсинга)
    QWidget* parent;// Указатель на родительский виджет (для возможных диалогов/сообщений)
public:
    explicit reader_mdb(const QString& path, QWidget* parent = nullptr);//конструктор
    ~reader_mdb(){}// Деструктор
    void parse();//парсинг базы данных и заполняет поле data
    bool isDemo = true; // Флаг демонстрационного режима (true — демо, по умолчанию)
    bool isopen()const;//открылась ли база данных. Возвращает true, если база данных успешно открыта
    size_t havedata()const;//сколько строк загружено. Возвращает количество загруженных строк
    // поиск элементов по сайту, ищет сайт по имени-true, если найден
    bool search_site( const QString& word)const;
    //геттеры
    QString getpath()const;//возвращение пути файла,возвращает путь к файлу базы данных
    QStringList sites() const;// Возвращает список всех сайтов (уникальных)
    void close_db();// Закрывает соединение с базой данных
    // Возвращает вектор азимутов для указанного сайта
    vector<Azimuth> get_azimuth_vector(const QString& word)const;
    // Возвращает ссылку на вектор секторов по сайту и азимуту
    const vector<Sector>& get_sector_vector(const QString& sitename,unsigned int azimuth);
    // Возвращает уникальные азимуты для сайта (без дубликатов)
    QVector<Azimuth> uniqueByAzimuth(const QString& site)const;
};

#endif // READER_MDB_H
