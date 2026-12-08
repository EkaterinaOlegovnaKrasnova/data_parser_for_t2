#include "reader_mdb.h"
#include "qmessagebox.h"
#include <QDir>
#include <algorithm>

// ============================================================
// КОНСТРУКТОР
// ============================================================
reader_mdb::reader_mdb(const QString& path, QWidget *parent)
    : path(path)
    , fileInfo(path)
    , parent(parent)
{
    if (isDemo) {
        qDebug() << "демо-режим: конструктор reader_mdb пропускает проверку пути";
        return;
    }
    if (path.isEmpty()) {
        qDebug() << "Введите путь";
        QMessageBox::warning(parent, "Ошибка создания объекта для чтения", "Введите путь");
        return;
    }
    if (!fileInfo.isFile()) {
        qDebug() << "Это не файл:" << path;
        QMessageBox::warning(parent, "Ошибка создания объекта для чтения", "Указанный путь — не файл");
        return;
    }
    if (!fileInfo.exists()) {
        qDebug() << "Файл не найден:" << path;
        QMessageBox::warning(parent, "Ошибка создания объекта для чтения", "Файл не найден");
        return;
    }
    qDebug() << "Путь к файлу:" << path;
}


// ============================================================
// ДЕСТРУКТОР
// ============================================================
void reader_mdb::close_db()
{
    if (QSqlDatabase::contains("mdb_connection")) {
        {
            QSqlDatabase db = QSqlDatabase::database("mdb_connection", false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase("mdb_connection");
        qDebug() << "Соединение закрыто";
    }
}

// ============================================================
// ГЕТТЕР: ВОЗВРАЩЕНИЕ ПУТИ
// ============================================================
QString reader_mdb::getpath() const
{
    return path;
}


// ============================================================
// ОТКРЫТИЕ СОЕДИНЕНИЯ С БАЗОЙ
// ============================================================
bool reader_mdb::isopen() const
{
    // валидация пути вынесена в mainwindow
    qDebug() << "Доступные драйверы Qt:" << QSqlDatabase::drivers();
    // ----- проверка драйвера -----
    if (!QSqlDatabase::isDriverAvailable("QODBC")) {
        qDebug() << "Драйвер QODBC не найден!";
        return false;
    }
    const QString connName = "mdb_connection";
    if (!QSqlDatabase::contains(connName)) {
        QSqlDatabase::addDatabase("QODBC", connName);
    }

    QSqlDatabase db = QSqlDatabase::database(connName);
    if (db.isOpen()) {
        qDebug() << "Соединение уже открыто";
        return true;
    }
    const QString cleanPath = QDir::toNativeSeparators(path);
    const QString connStr = QString(
                                "DRIVER={Microsoft Access Driver (*.mdb, *.accdb)};"
                                "DBQ=%1;"
                                "READONLY=true;"
                                ).arg(cleanPath);

    qDebug() << "Строка подключения:" << connStr;
    db.setDatabaseName(connStr);
    if (!db.open()) {
        qDebug() << "Не удалось открыть:" << db.lastError().text();
        return false;
    }
    qDebug() << "База данных открыта и готова к работе!";
    return true;
}

void reader_mdb::parse()
{
    data.clear();
    if (isDemo) {
        qDebug() << "демо-режим: заполнение тестовыми данными для физической базы";
        data["SITE_ALPHA"] = {
            Azimuth(0, { Sector("ALPHA_1", "LTE", "SITE_ALPHA") }),
            Azimuth(120, { Sector("ALPHA_2", "LTE", "SITE_ALPHA") }),
            Azimuth(240, { Sector("ALPHA_3", "LTE", "SITE_ALPHA") })
        };
        data["SITE_BETA"] = {
            Azimuth(10, { Sector("BETA_1", "3G", "SITE_BETA") }),
            Azimuth(130, { Sector("BETA_2", "3G", "SITE_BETA") }),
            Azimuth(250, { Sector("BETA_3", "3G", "SITE_BETA") })
        };
        data["SITE_GAMMA"] = {
            Azimuth(90, { Sector("GAMMA_1", "2G", "SITE_GAMMA") }),
            Azimuth(270, { Sector("GAMMA_2", "2G", "SITE_GAMMA") })
        };
        return; // Выход, чтобы не трогать базу, которая является секретными данными компании
    }
    const QString connName = "mdb_connection";
    if (!QSqlDatabase::contains(connName)) {
        qDebug() << "Соединение не создано! Вызовите isopen() сначала.";
        return;
    }
    QSqlDatabase db = QSqlDatabase::database(connName);
    if (!db.isOpen()) {
        qDebug() << "Соединение не открыто!";
        return;
    }
    const QStringList tables = db.tables(QSql::Tables);
    if (tables.isEmpty()) {
        qDebug() << "В базе нет таблиц!";
        return;
    }
    qDebug() << "Найдено таблиц:" << tables.size();
    const QString BSNameColumn       = "bs_name";
    const QString azimuthColumn    = "ant_azimuth";
    const QString sectorColumn     = "sector_name";
    const QString technologyColumn = "CellLayer_name";
    const QString Region = "region";
    bool dataFound = false;
    for (const QString& tableName : tables) {
        if (tableName.startsWith("MSys") || tableName.startsWith("~"))
            continue;
        qDebug() << "Парсинг таблицы:" << tableName;
        const QString queryStr = QString(
                                     "SELECT DISTINCT [%1], [%2], [%3], [%4], [%6] FROM [%5] "
                                     "WHERE [%1] IS NOT NULL AND [%2] IS NOT NULL "
                                     "AND [%3] IS NOT NULL AND [%4] IS NOT NULL AND [%6] IS NOT NULL"
                                     ).arg(BSNameColumn, azimuthColumn, sectorColumn, technologyColumn,
                                          tableName,Region );
        QSqlQuery query(db);
        if (!query.exec(queryStr)) {
            qDebug() << "Ошибка запроса:" << query.lastError().text();
            qDebug() << "SQL:" << queryStr;
            continue;
        }
        int rowCount = 0;
        while (query.next()) {
            const QString site       = query.value(0).toString().trimmed();
            const QString azimuthStr = query.value(1).toString().trimmed();
            const QString sector     = query.value(2).toString().trimmed();
            const QString technology = query.value(3).toString().trimmed();
            const QString bs_name = query.value(0).toString().trimmed();
            if (site.isEmpty())
                continue;
            bool ok = false;
            const unsigned int azimuth = azimuthStr.toUInt(&ok);
            if (!ok) {
                qDebug() << "Не число:" << azimuthStr;
                continue;
            }
            std::vector<Azimuth>& azimuths = data[site];
            auto it = std::find_if(azimuths.begin(), azimuths.end(),
                                   [azimuth](const Azimuth& a) {
                                       return a.azimuth == azimuth;
                                   });
            if (it == azimuths.end()) {
                azimuths.emplace_back(
                    azimuth,
                    std::vector<Sector>{ Sector{sector, technology,bs_name} }
                    );
            } else {
                it->sectors.emplace_back(sector, technology,bs_name);
            }
            ++rowCount;
        }
        if (rowCount > 0) {
            dataFound = true;
            qDebug() << "Добавлено записей:" << rowCount;
        }
    }
    if (!dataFound) {
        qDebug() << "Данные не найдены!";
        return;
    }
    std::size_t totalAzimuths = 0;
    std::size_t totalSectors  = 0;
    for (auto it = data.cbegin(); it != data.cend(); ++it) {
        totalAzimuths += it.value().size();
        for (const Azimuth& a : it.value())
            totalSectors += a.sectors.size();
    }
    qDebug() << "Сайтов:" << data.size()
             << "Азимутов:" << totalAzimuths
             << "Секторов:" << totalSectors;
    // const QString message = QString("Парсинг завершён!\nСайтов: %1\nАзимутов: %2\nСекторов: %3")
    //                             .arg(data.size())
    //                             .arg(totalAzimuths)
    //                             .arg(totalSectors);
    // QMessageBox::information(parent, "Информация", message);
}


// ============================================================
// сколько строк данных загружено
// ============================================================
size_t reader_mdb::havedata() const
{
    if (data.isEmpty()){
        QMessageBox::information(
            parent,
            "Количество загруженных строк",
            "Данных нет");
        return 0;
    }
    size_t  size = data.size();
    return size;
}

// ============================================================
// ПОИСК ЭЛЕМЕНТОВ ПО САЙТУ
// ============================================================
bool reader_mdb::search_site(const QString& word)const
{    if(word.isEmpty()){
        QMessageBox::warning(parent,"Предупреждение","Название сайта не введено");
        return false;
    }
    if (!data.contains(word))return false;
    else return true;
}

vector<Azimuth> reader_mdb::get_azimuth_vector(const QString& word) const{
    vector<Azimuth> emptyres;
    if(!search_site(word)){
        QMessageBox::warning(parent,"Предупреждение","Такой сайт не найден");
        return emptyres;}
    return data[word];
}


const std::vector<Sector>& reader_mdb::get_sector_vector(const QString& sitename,
                                                          unsigned int azimuth)
{
    static const std::vector<Sector> empty;
    auto siteIt = data.constFind(sitename);
    if (siteIt == data.constEnd())
        return empty;

    const std::vector<Azimuth>& azimuths = siteIt.value();
    auto azIt = std::find_if(azimuths.cbegin(), azimuths.cend(),
                              [azimuth](const Azimuth& a) {
                                  return a.azimuth == azimuth;
                              });
    if (azIt == azimuths.cend())
        return empty;
    return azIt->sectors;
}

QVector<Azimuth> reader_mdb::uniqueByAzimuth(const QString& site)const
{
    QVector<Azimuth> result;
    QSet<unsigned int> usedAzimuths;
    for (const Azimuth& item : this->get_azimuth_vector(site)) {
        if (!usedAzimuths.contains(item.azimuth)) {
            usedAzimuths.insert(item.azimuth);
            result.append(item);
        }
    }
    return result;
}
