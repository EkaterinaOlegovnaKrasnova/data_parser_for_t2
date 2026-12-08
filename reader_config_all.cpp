#include "reader_config_all.h"
#include "qmessagebox.h"
#include "QSqlDatabase"
#include <QDir>
#include <algorithm>
#include <QDesktopServices>
#include <QUrl>
#include <QFile>
#include <QTextStream>
#include "xlsxdocument.h"
#include <QDesktopServices>
#include <QUrl>

reader_config_all::reader_config_all(const QString& path, QWidget* parent)
    : path(path), fileInfo(path), parent(parent)
{
    if (isDemo) {
        qDebug() << "ДЕМО-РЕЖИМ: конструктор reader_config_all пропускает проверку пути";
        return; // Сразу выходим
    }
    if (path.isEmpty()) {
        qDebug() << "Введите путь к файлу";
        QMessageBox::warning(parent, "Ошибка создания объекта для чтения", "Введите путь");
        return;
    }
    if (!fileInfo.isFile()) {
        qDebug() << "Это не файл:" << path;
        QMessageBox::warning(parent, "Ошибка создания объекта для чтения", "Указанный путь — не файл");
        return;
    }
    if (!fileInfo.exists()) {
        qDebug() << "Файл не найден" << path;
        QMessageBox::warning(parent, "Ошибка создания объекта для чтения", "Файл не найден");
        return;
    }
    qDebug() << "Путь к файлу:" << path;
}

reader_config_all::~reader_config_all(){}

void reader_config_all::close_db()
{
    if (QSqlDatabase::contains("mdb_connection")) {
        {   QSqlDatabase db = QSqlDatabase::database("mdb_connection", false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase("mdb_connection");
        qDebug() << "Соединение закрыто";
    }
}

bool reader_config_all::isopen() const{
    if (!QSqlDatabase::isDriverAvailable("QODBC")) {
        qDebug() << "Драйвер QODBC не найден";
        return false;
    }
    const QString connection_name = "config_all_connection";
    if (!QSqlDatabase::contains(connection_name)){
        QSqlDatabase::addDatabase("QODBC",connection_name);
    }
    QSqlDatabase db = QSqlDatabase::database(connection_name);
    if (db.isOpen()){qDebug()<<"Соединение уже открыто";
    return true;}
    const QString cleanPath = QDir::toNativeSeparators(path);
    const QString connectionStr = QString("DRIVER={Microsoft Access Driver (*.mdb, *.accdb)};"
                                          "DBQ=%1;"
                                          "READONLY=true;").arg(cleanPath);
    qDebug()<<"Строка подключения: "<<connectionStr;
    db.setDatabaseName(connectionStr);
    if (!db.open()){
        qDebug()<<"Не удалось открыть: "<<db.lastError().text();
        return false;
    }
    qDebug()<<"БД открыта и готова к работе";
    return true;
}


void reader_config_all::parse_3g_table(QSqlDatabase& db)
{
    const QString tableName = "config_3g";
    const QString sector_name_column = "Sectorname";
    const QString BSname_column      = "NodeB";
    const QString region_column      = "region";
    const QString RNC_ID_to_column   = "rncid";
    const QString MCC_to_column      = "mcc";
    const QString MNC_to_column      = "mnc";
    const QString LAC_to_column      = "lac";
    const QString RAC_to_column      = "rac";
    const QString CI_to_column       = "cid";
    const QString UarfcnDI_column    = "UarfcnDl";
    const QString SCC_to_column      = "primaryScramblingCode";
    const QString queryStr = QString(
                                 "SELECT DISTINCT [%1], [%2], [%3], [%4], [%5], [%6], [%7], [%8], [%9], [%10], [%11] "
                                 "FROM [%12] "
                                 "WHERE [%1] IS NOT NULL AND [%3] IS NOT NULL "
                                 "AND [%4] IS NOT NULL AND [%5] IS NOT NULL AND [%6] IS NOT NULL "
                                 "AND [%7] IS NOT NULL AND [%8] IS NOT NULL AND [%9] IS NOT NULL "
                                 "AND [%10] IS NOT NULL AND [%11] IS NOT NULL"
                                 ).arg(sector_name_column, BSname_column,
                                      region_column, RNC_ID_to_column,
                                      MCC_to_column, MNC_to_column, LAC_to_column,
                                      RAC_to_column, CI_to_column, UarfcnDI_column,
                                      SCC_to_column,
                                      tableName);
    QSqlQuery query(db);
    if (!query.exec(queryStr)) {
        qDebug() << "Ошибка запроса 3g:" << query.lastError().text();
        qDebug() << "SQL:" << queryStr;
        return;
    }
    int rowCount = 0;
    while (query.next()) {
        const QString sector_name = query.value(0).toString().trimmed();
        const QString BSname      = query.value(1).toString().trimmed();
        const QString region      = query.value(2).toString().trimmed();
        const QString RNC_ID      = query.value(3).toString().trimmed();
        const QString MCC_to      = query.value(4).toString().trimmed();
        const QString MNC_to      = query.value(5).toString().trimmed();
        const QString LAC_to      = query.value(6).toString().trimmed();
        const QString RAC_to      = query.value(7).toString().trimmed();
        const QString CI_to       = query.value(8).toString().trimmed();
        const QString UarfcnDI    = query.value(9).toString().trimmed();
        const QString SCC_to_     = query.value(10).toString().trimmed();
        all_3g_config.insert(sector_name,
                             Data3g{sector_name, BSname, region,
                                  RNC_ID.toUInt(), MCC_to.toUInt(), MNC_to.toUInt(),
                                  LAC_to.toUInt(), RAC_to.toUInt(), CI_to.toUInt(),
                                  UarfcnDI.toUInt(), SCC_to_.toUInt()});
        ++rowCount;
    }
    if (rowCount > 0) {
        qDebug() << "Добавлено записей в all_3g_config:" << rowCount;
    } else {
        qDebug() << "Данные 3g_config не найдены!";
    }
}


void reader_config_all::parse_2g_table(QSqlDatabase& db){
    const QString tablename = "Config";
    const QString sector_name_column="SectorName";
    const QString BSname_column="SectorName";
    const QString  region_column="reg";
    const QString  bsc_column="bsc";
    const QString MCC_column = "MCC";
    const QString  MNC_column ="MNC";
    const QString  LAC_column="lac";
    const QString  racode_column="racode";
    const QString  ci_column = "ci";
    const QString  NCC_column="NCC";
    const QString  BCC_column="BCC";
    const QString  bcch_column="bcch";
    const QString queryStr=QString("SELECT DISTINCT [%1], [%2], [%3], [%4], [%5],"
                                     "[%6], [%7], [%8], [%9], [%10], [%11], [%12]"
                                     "FROM [%13] WHERE [%1] IS NOT NULL AND [%2] IS NOT NULL AND "
                                     "[%3] IS NOT NULL AND [%4] IS NOT NULL AND [%5] IS NOT NULL AND [%6]"
                                     " IS NOT NULL AND [%7] IS NOT NULL AND [%8] IS NOT NULL AND [%9]"
                                     " IS NOT NULL AND [%10] IS NOT NULL AND [%11] IS NOT NULL AND [%12] IS NOT NULL").arg(
                                    sector_name_column,BSname_column,region_column,bsc_column,
                                    MCC_column,MNC_column,LAC_column,racode_column,ci_column,
                                    NCC_column,BCC_column,bcch_column,tablename);
    QSqlQuery query(db);
    if(!query.exec(queryStr)){
        qDebug()<<"Ошибка запроса 2g"<<query.lastError().text();
        qDebug()<<"SQL: "<<queryStr;
        return;
    }
    int rowCount=0;
    while (query.next()){
        const QString sector_name = query.value(0).toString().trimmed();
        const QString BSname = query.value(1).toString().trimmed();
        const QString  region = query.value(2).toString().trimmed();
        const QString  bsc= query.value(3).toString().trimmed();
        const QString MCC= query.value(4).toString().trimmed();
        const QString  MNC= query.value(5).toString().trimmed();
        const QString  LAC= query.value(6).toString().trimmed();
        const QString  racode= query.value(7).toString().trimmed();
        const QString  ci= query.value(8).toString().trimmed();
        const QString  NCC= query.value(9).toString().trimmed();
        const QString  BCC= query.value(10).toString().trimmed();
        const QString  bcch= query.value(11).toString().trimmed();
        all_2g_config.insert(sector_name,Data2g{sector_name,BSname,region,bsc.toUInt(),MCC.toUInt(),MNC.toUInt(),
                                                 LAC.toUInt(),racode.toUInt(),
                                                 ci.toUInt(),NCC.toUInt(),BCC.toUInt(),bcch.toUInt()});
        rowCount++;
    }
    if (rowCount > 0) {
        qDebug() << "Добавлено записей в all_2g_config:" << rowCount;
    } else {
        qDebug() << "Данные 2g_config не найдены!";
    }
}


void reader_config_all::parse_4g_table(QSqlDatabase& db){
    const QString tablename = "config4g";
    const QString sector_name_column= "Sectorname";
    const QString BSname_column="Sectorname";
    const QString reg_column="reg";
    const QString eNBId_column="eNBId";
    const QString MCC_column="mcc";
    const QString MNC_column="mnc";
    const QString LAC_column="tac";
    const QString cid_column ="cid";
    const QString earfcndl_column="earfcndl";
    const QString Bandwidth_column="Bandwidth";
    const QString PCI_column="PCI";
    const QString queryStr=QString("SELECT DISTINCT [%1], [%2], [%3], [%4], [%5],"
                             "[%6], [%7], [%8], [%9], [%10],[%11]"
                             "FROM [%12] WHERE [%1] IS NOT NULL AND [%2] IS NOT NULL AND "
                             "[%3] IS NOT NULL AND [%4] IS NOT NULL AND [%5] IS NOT NULL AND [%6]"
                             " IS NOT NULL AND [%7] IS NOT NULL AND [%8] IS NOT NULL AND [%9]"
                                     " IS NOT NULL AND [%10] IS NOT NULL AND [%11] IS NOT NULL").arg(
                                     sector_name_column,BSname_column,reg_column,eNBId_column,MCC_column,
                                     MNC_column,LAC_column,cid_column,earfcndl_column,Bandwidth_column,
                                     PCI_column,tablename);
    QSqlQuery query(db);
    if(!query.exec(queryStr)){
        qDebug()<<"Ошибка запроса 4g"<<query.lastError().text();
        qDebug()<<"SQL: "<<queryStr;
        return;
    }
    int rowCount=0;
    while (query.next()){
        const QString sector_name= query.value(0).toString().trimmed();
        const QString BSname=query.value(1).toString().trimmed();//затриммить
        const QString reg=query.value(2).toString().trimmed();
        const QString eNBId=query.value(3).toString().trimmed();
        const QString MCC=query.value(4).toString().trimmed();
        const QString MNC=query.value(5).toString().trimmed();
        const QString LAC=query.value(6).toString().trimmed();
        const QString cid =query.value(7).toString().trimmed();
        const QString earfcndl=query.value(8).toString().trimmed();
        const QString Bandwidth=query.value(9).toString().trimmed();
        const QString PCI=query.value(10).toString().trimmed();
        all_4g_config.insert(sector_name,Data4g{sector_name,BSname,reg,eNBId.toUInt(),
                                                 MCC.toUInt(),MNC.toUInt(),LAC.toUInt(),
                                                 cid.toUInt(),earfcndl.toUInt(),Bandwidth.toUInt(),
                                                 PCI.toUInt()});
        rowCount++;
    }
    if (rowCount > 0) {
        qDebug() << "Добавлено записей в all_4g_config:" << rowCount;
    } else {
        qDebug() << "Данные 4g_config не найдены!";
    }
}

void reader_config_all::parse_config(){
    all_2g_config.clear();
    all_3g_config.clear();
    all_4g_config.clear();
    if (isDemo) {
        qDebug() << "ДЕМО-РЕЖИМ: заполнение тестовыми данными для конфигурации";
        // --- 2G (SITE_GAMMA) ---
        all_2g_config.insert("GAMMA_1", Data2g("GAMMA_1", "SITE_GAMMA", "СПб", 3, 250, 1, 200,
                                               30, 1003, 0, 0, 70));
        all_2g_config.insert("GAMMA_2", Data2g("GAMMA_2", "SITE_GAMMA", "СПб", 3, 250, 1, 200,
                                               31, 1004, 0, 0, 71));
        // --- 3G (SITE_BETA) ---
        all_3g_config.insert("BETA_1", Data3g("BETA_1", "SITE_BETA", "Москва", 1, 250, 1, 100,
                                              10, 1001, 100, 50));
        all_3g_config.insert("BETA_2", Data3g("BETA_2", "SITE_BETA", "Москва", 1, 250, 1, 100,
                                              10, 1002, 100, 51));
        all_3g_config.insert("BETA_3", Data3g("BETA_3", "SITE_BETA", "Москва", 1, 250, 1, 100,
                                              10, 1003, 100, 52));
        // --- 4G (SITE_ALPHA) ---
        all_4g_config.insert("ALPHA_1", Data4g("ALPHA_1", "SITE_ALPHA", "Москва", 1, 250, 1, 100,
                                               1001, 1800, 20, 100));
        all_4g_config.insert("ALPHA_2", Data4g("ALPHA_2", "SITE_ALPHA", "Москва", 1, 250, 1, 100,
                                               1002, 1800, 20, 101));
        all_4g_config.insert("ALPHA_3", Data4g("ALPHA_3", "SITE_ALPHA", "Москва", 1, 250, 1, 100,
                                               1003, 1800, 20, 102));
        return;
    }
    const QString connName = "config_all_connection";
    QSqlDatabase db=QSqlDatabase::database(connName);
    if (!db.isOpen()){
        qDebug()<<"Соединение не открыто!";
        return;
    }
    parse_2g_table(db);
    parse_3g_table(db);
    parse_4g_table(db);
    qDebug()
             << "2g: " << all_2g_config.size()
             << "3g: " << all_3g_config.size()
             << "4g: " << all_4g_config.size();
    // const QString message = QString("Парсинг завершён!\n2g_config: %3 записей\n3g_config: %1 записей,\n4g_config: %2 записей")
    //                             .arg(all_3g_config.size())
    //                             .arg(all_4g_config.size())
    //                             .arg(all_2g_config.size());
    // QMessageBox::information(parent, "Информация", message);
}


size_t reader_config_all::havedata() const{
    size_t  size = all_2g_config.size()+all_3g_config.size()+all_4g_config.size();
    return size;
}

void reader_config_all::sort_tech_vectors(const vector<Sector>& all_target_sectors){
    if(all_target_sectors.empty()){
        qDebug()<<"Данных для сортировки по технологиям нет";
        QMessageBox::warning(parent, "Предупреждение",
                             "Данных для сортировки по технологиям нет");
        return;}
    if (!target_2g_sector.empty()) target_2g_sector.clear();
    if (!target_3g_sector.empty()) target_3g_sector.clear();
    if (!target_4g_sector.empty()) target_4g_sector.clear();
    for(const auto& s:all_target_sectors){
        if(s.techname.contains("LTE",Qt::CaseInsensitive)||(s.techname.contains("4G",Qt::CaseInsensitive))){
            target_4g_sector.push_back(s.sectorname);
        }
        else if ((s.techname.contains("3G",Qt::CaseInsensitive))||(s.techname.contains("HSPA",Qt::CaseInsensitive))||(s.techname.contains("UMTS",Qt::CaseInsensitive))){
            target_3g_sector.push_back({s.sectorname,s.bs_name});
        }
        else if ((s.techname.contains("2G",Qt::CaseInsensitive))||(s.techname.contains("GSM",Qt::CaseInsensitive))||
                   (s.techname.contains("DCS",Qt::CaseInsensitive)))target_2g_sector.push_back(s.sectorname);
    }
    qDebug()<<"target_2g_sector: "<<target_2g_sector.size();
    qDebug()<<"target_3g_sector: "<<target_3g_sector.size();
    qDebug()<<"target_4g_sector: "<<target_4g_sector.size();
}


void reader_config_all::fill_2g_target(){
    if(!target_2g_config.empty())
    target_2g_config.clear();
    for (const auto& s : target_2g_sector) {
        auto it = all_2g_config.constFind(s);
        if (it != all_2g_config.constEnd()) {
            target_2g_config.insert(s, it.value());
        }
    }
    qDebug() << "fill_2g_target: добавлено" << target_2g_config.size()
             << "из" << target_2g_sector.size();
}


void reader_config_all::fill_3g_target()
{
    if(!target_3g_config.empty())
        target_3g_config.clear();
    for (const auto& pair : target_3g_sector) {
        auto it = all_3g_config.constFind(pair.first);
        if (it != all_3g_config.constEnd()) {
            target_3g_config.insert(pair, it.value());
        }
    }
    qDebug() << "fill_3g_target: добавлено" << target_3g_config.size()
             << "из" << target_3g_sector.size();
}


void reader_config_all::fill_4g_target()
{
    if(!target_4g_config.empty())
        target_4g_config.clear();
    for (const auto& s : target_4g_sector) {
        auto it = all_4g_config.constFind(s);
        if (it != all_4g_config.constEnd()) {
            target_4g_config.insert(s, it.value());
        }
    }
    qDebug() << "fill_4g_target: добавлено" << target_4g_config.size()
             << "из" << target_4g_sector.size();
}


void reader_config_all::dump_3g_to_file(const QString& filename) const
{
    QXlsx::Document xlsx;
    QXlsx::Worksheet* sheet = xlsx.currentWorksheet();
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setPatternBackgroundColor(QColor(196, 209, 218));
    headerFormat.setFontColor(QColor(101, 29, 14));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);
    sheet->write(1,  1, "key",         headerFormat);
    sheet->write(1,  2, "sector_name", headerFormat);
    sheet->write(1,  3, "BSname",      headerFormat);
    sheet->write(1,  4, "region",      headerFormat);
    sheet->write(1,  5, "rncid",       headerFormat);
    sheet->write(1,  6, "MCC",         headerFormat);
    sheet->write(1,  7, "MNC",         headerFormat);
    sheet->write(1,  8, "LAC",         headerFormat);
    sheet->write(1,  9, "RAC",         headerFormat);
    sheet->write(1, 10, "cid",         headerFormat);
    sheet->write(1, 11, "UarfcnDI",    headerFormat);
    sheet->write(1, 12, "SCC",         headerFormat);
    xlsx.setColumnWidth(1,  1,  16);   // key
    xlsx.setColumnWidth(2,  2,  18);   // sector_name
    xlsx.setColumnWidth(3,  3,  14);   // BSname
    xlsx.setColumnWidth(4,  4,  10);   // region
    xlsx.setColumnWidth(5,  5,  10);   // rncid
    xlsx.setColumnWidth(6,  6,   8);   // MCC
    xlsx.setColumnWidth(7,  7,   8);   // MNC
    xlsx.setColumnWidth(8,  8,  10);   // LAC
    xlsx.setColumnWidth(9,  9,   8);   // RAC
    xlsx.setColumnWidth(10, 10,  12);  // cid
    xlsx.setColumnWidth(11, 11,  12);  // UarfcnDI
    xlsx.setColumnWidth(12, 12,  10);  // SCC
    int row = 2;
    for (auto it = all_3g_config.constBegin();
         it != all_3g_config.constEnd(); ++it, ++row)
    {
        const QString& key = it.key();
        const Data3g&  d   = it.value();
        sheet->write(row,  1, key);
        sheet->write(row,  2, d.sector_name);
        sheet->write(row,  3, d.BSname);
        sheet->write(row,  4, d.region);
        sheet->write(row,  5, static_cast<int>(d.rncid));
        sheet->write(row,  6, static_cast<int>(d.MCC));
        sheet->write(row,  7, static_cast<int>(d.MNC));
        sheet->write(row,  8, static_cast<int>(d.LAC));
        sheet->write(row,  9, static_cast<int>(d.RAC));
        sheet->write(row, 10, static_cast<int>(d.cid));
        sheet->write(row, 11, static_cast<int>(d.UarfcnDI));
        sheet->write(row, 12, static_cast<int>(d.SCC));
    }
    if (!xlsx.saveAs(filename)) {
        qDebug() << "Не удалось сохранить файл:" << filename;
        return;
    }
    qDebug() << "Дамп 3G сохранён:" << filename
             << "записей:" << all_3g_config.size();
    QDesktopServices::openUrl(QUrl::fromLocalFile(filename));
}
