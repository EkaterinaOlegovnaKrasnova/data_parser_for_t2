#ifndef READER_CONFIG_ALL_H
#define READER_CONFIG_ALL_H
#include "reader_mdb.h"
#include <QFileInfo>
#include <QWidget>
#include <QString>

struct Data2g{ // параметры сектора 2G
    QString sector_name;// Имя сектора
    QString BSname;// Имя базовой станции
    QString  region;// Регион
    unsigned bsc;// Идентификатор BSC (Base Station Controller)
    unsigned MCC;// Код страны (Mobile Country Code)
    unsigned MNC;// Код сети (Mobile Network Code)
    unsigned LAC;// Код локальной зоны (Location Area Code)
    unsigned racode;// Код маршрутной зоны (Routing Area Code)
    unsigned ci;// Идентификатор соты (Cell Identity)
    unsigned NCC;// Код национальной сети (Network Colour Code)
    unsigned BCC;// Код базовой станции (Base Station Colour Code)
    unsigned bcch;// Частотный канал BCCH
    Data2g( QString sector_name,
           QString BSname,
           QString  region,
           unsigned bsc,
           unsigned MCC,
           unsigned MNC,
           unsigned LAC,
           unsigned racode,
           unsigned ci,
           unsigned NCC,
           unsigned BCC,
           unsigned bcch)
        :sector_name(sector_name),
        BSname(BSname),
        region(region),
        bsc(bsc),
        MCC(MCC),
        MNC(MNC),
        LAC(LAC),
        racode(racode),
        ci(ci),
        NCC(NCC),
        BCC(BCC),
        bcch(bcch)
    {}
};

struct Data3g{//параметры сектора 3G
    QString sector_name;// Имя сектора
    QString BSname;// Имя базовой станции
    QString  region;// Регион
    unsigned rncid;// Идентификатор RNC (Radio Network Controller)
    unsigned MCC;// Код страны (MCC)
    unsigned MNC;// Код сети (MNC)
    unsigned LAC;// Код локальной зоны (LAC)
    unsigned RAC;// Код маршрутной зоны (RAC)
    unsigned cid;// Идентификатор соты
    unsigned UarfcnDI;// Частотный канал UARFCN (Downlink)
    unsigned SCC;// Код скремблирования (Scrambling Code)
    Data3g(QString sector_name,
           QString BSname,
           QString  region,
           unsigned rncid,
           unsigned MCC,
           unsigned MNC,
           unsigned LAC,
           unsigned RAC,
           unsigned cid,
           unsigned UarfcnDI,
           unsigned SCC)
        :sector_name(sector_name),
        BSname(BSname),
        region(region),
        rncid(rncid),
        MCC(MCC),
        MNC(MNC),
        LAC(LAC),
        RAC(RAC),
        cid(cid),
        UarfcnDI(UarfcnDI),
        SCC(SCC)
    {}
};

struct Data4g {//параметры сектора 4G
    QString sector_name;// Имя сектора
    QString BSname;// Имя базовой станции
    QString reg;// Регион (поле называется reg)
    unsigned eNBId;// Идентификатор eNodeB
    unsigned MCC;// Код страны (MCC)
    unsigned MNC;// Код сети (MNC)
    unsigned LAC;// Код локальной зоны (LAC/TAC)
    unsigned cid;// Идентификатор соты
    unsigned earfcndl;// Частотный канал EARFCN (Downlink)
    unsigned Bandwidth; // Ширина полосы
    unsigned PCI;// Physical Cell Identity
    Data4g(const QString& sector_name,
           const QString& BSname,
           const QString& reg,
           unsigned eNBId,
           unsigned MCC,
           unsigned MNC,
           unsigned LAC,
           unsigned cid,
           unsigned earfcndl,
           unsigned Bandwidth,
           unsigned PCI)
        : sector_name(sector_name)
        , BSname(BSname)
        , reg(reg)
        , eNBId(eNBId)
        , MCC(MCC)
        , MNC(MNC)
        , LAC(LAC)
        , cid(cid)
        , earfcndl(earfcndl)
        , Bandwidth(Bandwidth)
        , PCI(PCI)
    {}
};

class reader_config_all //  класс reader_config_all чтение конфигурации (2G/3G/4G)
{
private:
    QString path;// Путь к файлу конфигурации (базы данных)
    QFileInfo fileInfo;// Информация о файле конфигурации
    QWidget* parent;// Указатель на родительский виджет
    QMap<QString, Data2g> all_2g_config;// Все конфигурации 2G: «ключ → Data2g»
    QMap<QString, Data3g> all_3g_config;// Все конфигурации 3G: «ключ → Data3g»
    QMap<QString, Data4g> all_4g_config;// Все конфигурации 4G: «ключ → Data4g»
    vector <QString> target_2g_sector;// Целевые секторы 2G (список имён)
    vector <pair<QString,QString>> target_3g_sector; // Целевые секторы 3G (пары «ключ → значение»)
    vector <QString> target_4g_sector;// Целевые секторы 4G (список имён)
    void parse_2g_table(QSqlDatabase& db);// Парсит таблицу 2G из базы данных
    void parse_3g_table(QSqlDatabase& db);// Парсит таблицу 3G из базы данных
    void parse_4g_table(QSqlDatabase& db);// Парсит таблицу 4G из базы данных
public:
    explicit reader_config_all( const QString& path, QWidget* parent = nullptr); // Конструктор: путь к конфигу и родительский виджет
    ~reader_config_all();// Деструктор — освобождает ресурсы (закрывает БД и т.п.)
    void parse_config();// Выполняет парсинг всей конфигурации (2G+3G+4G)
    void make_final_table();// Формирует итоговую таблицу (сводит данные)
    bool isopen() const;// Возвращает true, если база данных успешно открыта
    size_t havedata() const;// Возвращает количество загруженных записей
    void close_db();// Закрывает соединение с базой данных
    void sort_tech_vectors(const vector<Sector>& all_target_sectors); // Сортирует/распределяет целевые секторы по технологиям
    void fill_2g_target();// Заполняет целевые данные 2G
    void fill_3g_target();// Заполняет целевые данные 3G
    void fill_4g_target();// Заполняет целевые данные 4G
    QMap<QString, Data2g> target_2g_config;// Публичное поле: целевые конфигурации 2G
    QMap<pair<QString,QString>, Data3g> target_3g_config; // Публичное поле: целевые конфигурации 3G (ключ — пара строк)
    QMap<QString, Data4g> target_4g_config;// Публичное поле: целевые конфигурации 4G
    void dump_3g_to_file(const QString& filename) const; // Выгружает данные 3G в файл
    bool isDemo = true;// Флаг демонстрационного режима (true — демо, по умолчанию)
};

#endif // READER_CONFIG_ALL_H
