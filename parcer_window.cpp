#include "parcer_window.h"
#include "ui_parcer_window.h"
#include "reader_config_all.h"
#include <iostream>
#include <fstream>
#include <QDesktopServices>
#include <QUrl>
#include <QMessageBox>
#include <QPainter>
#include <algorithm>
#include "xlsxdocument.h"
#include <QCloseEvent>
#include <mainwindow.h>
parcer_window::parcer_window(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::parcer_window)
{
    ui->setupUi(this);
    setFixedSize(800, 600);
    ui->lineEdit_enter_sites->setPlaceholderText("Введите сайты через запятую");
    if (MainWindow::DEMO_MODE) {
        ui->lineEdit_enter_sites->setText("SITE_ALPHA, SITE_BETA, SITE_GAMMA");
    }
    ui->pushButton->setText("Найти");
    QString bubble2Text;
    bubble2Text = "\n\nЯ снова здесь\n"
                      "Введи сайты через запятую";
    m_bubble2 = new FishBubbleLabel(bubble2Text, this);
    m_bubble2->setFixedSize(250, 150);
    ui->verticalLayout->insertWidget(5, m_bubble2, 0, Qt::AlignCenter);
    // m_bubble->hide();
    buttonGroup = new QButtonGroup(this);
    buttonGroup->setExclusive(false);
    azimuthLayout = new QVBoxLayout();
    ui->verticalLayout_2->addLayout(azimuthLayout );
    ui->verticalLayout_2->addStretch(1);
    qDebug() << "parcer_window создан";
}

parcer_window::~parcer_window()
{
    delete ui;
}


void parcer_window::closeEvent(QCloseEvent* event)
{   if (m_mainWindow) {
        m_mainWindow->show();
        MainWindow* mw = qobject_cast<MainWindow*>(m_mainWindow);
        if (mw && mw->m_bubble) {
            mw->m_bubble->show();
            mw->m_bubble->reset();
        }
        QApplication::processEvents();
    }
    event->accept();
}
void parcer_window::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    QPixmap bg(":/fish2.png");
    painter.drawPixmap(rect(), bg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
}

vector<Sector> parcer_window::get_all_target_sectors()const
{
    if (target_data.empty()){
        qDebug()<<"Данные не выбраны";
        return {};
    }
    vector<Sector> all_target_sectors;
    for (auto it = target_data.begin();it!=target_data.end();it++){
        for (const auto& a:it.value()){
            for(const auto& s:a.sectors)all_target_sectors.push_back(s);
        }
    }
    return all_target_sectors;
}

void parcer_window::setReader(std::shared_ptr<reader_mdb> reader)
{
    m_reader = reader;
    if (m_reader) {
        size_t count_str = m_reader->havedata();
        qDebug() << " Получен указатель. Всего записей:" << count_str;
        setWindowTitle(QString("Парсер данных (%1 записей)").arg(count_str));
    } else {
        qDebug() << "Указатель пустой!";
    }
}
void parcer_window::setConfigReader(std::shared_ptr<reader_config_all> config_reader){
    m_config_reader=config_reader;
    if (m_config_reader) {
        size_t count_str =m_config_reader->havedata();
        qDebug() << " Получен указатель. Всего записей:" << count_str;
    } else {
        qDebug() << "Указатель пустой!";
    }
}

void parcer_window::clearAllWidgets()
{
    if (!azimuthLayout) return;
    dynamicPairs.clear();
    QLayoutItem* item;
    while ((item = azimuthLayout->takeAt(0)) != nullptr) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        } else if (QLayout* sub = item->layout()) {
            QLayoutItem* subItem;
            while ((subItem = sub->takeAt(0)) != nullptr) {
                if (QWidget* sw = subItem->widget())
                    sw->deleteLater();
                delete subItem;
            }
        }
        delete item;
    }
    if (buttonGroup) {
        const QList<QAbstractButton*> buttons = buttonGroup->buttons();
        for (QAbstractButton* btn : buttons) {
            if (btn)
                buttonGroup->removeButton(btn);
        }
    }
}


void parcer_window::createSiteAzimuthWidgets()
{
    clearAllWidgets();
    m_bubble2->setBubbleText("\n\nВыделяй азимуты и \nпрокручивай вниз");
    if (!ui->verticalLayout_2) {
        qDebug() << "Ошибка: dynamicLayout не инициализирован!";
        return;
    }
    if (sites.empty()) {
         QLabel* label = new QLabel("Нет данных для отображения", this);
         label->setStyleSheet("color: gray; padding: 5px;");
        azimuthLayout->addWidget(label);
        update();
        return;
    }
    if (!m_reader) {
        QLabel* label = new QLabel("База данных не загружена", this);
        label->setStyleSheet("color: red; padding: 5px;");
        azimuthLayout->addWidget(label);
        update();
        return;
    }
    int totalPairs = 0;
    QFrame* line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    azimuthLayout->addWidget(line);
    QLabel* header = new QLabel("Выберите нужный азимут", this);
    header->setStyleSheet("font-weight: bold; color: rgb(101, 29, 14); padding: 5px;");
    azimuthLayout->addWidget(header);
    for (const QString& site : sites) {
        if (!m_reader->search_site(site)) {
            QLabel* label = new QLabel(QString("❌ %1 - сайт не найден в БД").arg(site), this);
            label->setStyleSheet("color: red; padding: 3px;");
            azimuthLayout->addWidget(label);
            continue;
        }
        QVector<Azimuth> azimuths = m_reader->uniqueByAzimuth(site);//вектор уникальных азимутов
                                                                    //по каждому  сайту
        if (azimuths.empty()) {
            QLabel* label = new QLabel(QString("ℹ️ %1 - азимуты не найдены").arg(site), this);
            label->setStyleSheet("color: orange; padding: 3px;");
            azimuthLayout->addWidget(label);
            continue;
        }
        QLabel* siteLabel = new QLabel(QString("📌 %1:").arg(site), this);
        siteLabel->setStyleSheet("font-weight: bold; color: rgb(101, 29, 14); "
                                 "padding: 5px; background-color: #f5f5f5;");
        azimuthLayout->addWidget(siteLabel);
        // Создание пары для каждого азимута
        for (Azimuth azimuth : azimuths) {
            QHBoxLayout* pairLayout = new QHBoxLayout();
            pairLayout->setSpacing(10);
            QRadioButton* radio = new QRadioButton(this);
            radio->setStyleSheet("QRadioButton { margin-right: 5px; }");
            QLineEdit* edit = new QLineEdit(this);
            QString text = QString("%1 : %2").arg(site).arg(azimuth.azimuth);
            edit->setText(text);
            edit->setReadOnly(true);
            edit->setStyleSheet("QLineEdit { background-color: white; color:rgb(101, 29, 14);"
                                "border: 1px solid #ccc; padding: 5px; }");
            edit->setMinimumWidth(200);
            pairLayout->addWidget(radio);
            pairLayout->addWidget(edit);
            azimuthLayout->addLayout(pairLayout);
            buttonGroup->addButton(radio);
            dynamicPairs.push_back({edit, radio});
            connect(radio, &QRadioButton::clicked, this, &parcer_window::onRadioButtonClicked);
            totalPairs++;
        }
    }
    // Итоговая информация
    QLabel* totalLabel = new QLabel(QString("Всего найдено: %1 пар").arg(totalPairs), this);
    totalLabel->setStyleSheet("color: rgb(101, 29, 14); padding: 5px; "
                              "font-style: italic; border-top: 1px solid #ddd;");
    azimuthLayout->addWidget(totalLabel);
    QPushButton* showSelectedBtn = new QPushButton("Показать выбранные азимуты и информацию по ним", this);
    showSelectedBtn->setStyleSheet("QPushButton { background-color:rgba(101, 29, 14,0.8); "
                                   "color: white; padding: 5px;}");
    connect(showSelectedBtn, &QPushButton::clicked, [this]() {
        QMap<QString, QStringList> selected = getSelectedAzimuth();
        if (selected.isEmpty()) {
            QMessageBox::warning(this, "Не выбрано", "Пожалуйста, выберите азимуты");
            return;
        }
        QString list = "Выбраны:\n";
        for (auto it = selected.constBegin(); it != selected.constEnd(); ++it) {
            list += QString("• %1: %2\n").arg(it.key()).arg(it.value().join(", "));
        }
        QMessageBox::information(this, "Выбранные азимуты", list);
        target_data.clear();
        for (auto it = selected.constBegin(); it != selected.constEnd(); ++it) {
            find_sectors(it.key(), it.value());
        }
        const QString filename = "target_data_table.txt";
        {
            ofstream file(filename.toStdString());
            if (!file.is_open()) {
                QMessageBox::warning(this, "Создание файла", "Невозможно создать файл");
                return;
            }
            for (auto it = target_data.constBegin(); it != target_data.constEnd(); ++it) {
                file << "site: " << it.key().toStdString() << endl;
                for (const Azimuth& a : it.value()) {
                    file<<a.azimuth<<":"<<endl;
                    for (const Sector& s:a.sectors){
                    file << " sector_name: " << s.sectorname.toStdString()
                         << " CellLayer_name: " << s.techname.toStdString()
                             << endl;}
                }
            }
            file.close();
        }
        QDesktopServices::openUrl(QUrl::fromLocalFile(filename));
        for (auto it = target_data.constBegin(); it != target_data.constEnd(); ++it) {
            qDebug() << "Ключ:" << it.key();
            for (const Azimuth& a : it.value()) {
                qDebug() << " azimuth =" << a.azimuth;
                for (const Sector& s:a.sectors){
                    qDebug() << ", sector =" << s.sectorname
                         << ", технология =" << s.techname;
                }
            }
        }
        m_config_reader->sort_tech_vectors(get_all_target_sectors());
        m_config_reader->fill_2g_target();
        m_config_reader->fill_3g_target();
        m_config_reader->fill_4g_target();
        m_bubble2->setBubbleText("\n\nЖми кнопку ниже\n"
                                 "и сохраняй excel");
    });
    azimuthLayout->addWidget(showSelectedBtn);
    update();
}


void parcer_window::onRadioButtonClicked()
{
    QRadioButton* radio = qobject_cast<QRadioButton*>(sender());
    if (!radio) return;
    for (const auto& pair : dynamicPairs) {
        if (pair.second == radio) {
            qDebug() << "Клик по азимуту:" << pair.first->text()
                << "состояние:" << radio->isChecked();
        break;
        }
    }
}


// получить выбранный азимут
QMap<QString, QStringList> parcer_window::getSelectedAzimuth() const
{
    QMap<QString, QStringList> result;

    for (const auto& pair : dynamicPairs) {
        if (!pair.second || !pair.second->isChecked())
            continue;
        QString full = pair.first->text();
        QString site = full.section(':', 0, 0).trimmed();
        QString azimuth   = full.section(':', 1).trimmed();
        if (site.isEmpty() || azimuth.isEmpty())
            continue;
        result[site].append(azimuth);
    }
    return result;
}

void parcer_window::on_lineEdit_enter_sites_textChanged(const QString &arg1)
{
    if (!sites.empty()) sites.clear();
    std::string str = arg1.toStdString();
    std::string word;
    for (char& c : str) {
        if (c == ' ' || c == ',' || c == ';' || c == '\t'||c== '\n') {
            if (!word.empty()) {
                sites.insert(QString::fromStdString(word).toUpper());
                word.clear();
            }
        } else {
            word += c;
        }
    }
    if (!word.empty()) {
        sites.insert(QString::fromStdString(word).toUpper());
    }
}



void parcer_window::on_pushButton_clicked()
{
    if (sites.empty()) {
        QMessageBox::warning(this, "Данные не найдены", "Введите список сайтов");
        return;
    }
    // QString message = "Найдены сайты:\n";
    // for (const QString& site : sites) {
    //     message += "• " + site + "\n";
    // }
    //QMessageBox::information(this, "Список сайтов", message);
    createSiteAzimuthWidgets();
}


void parcer_window::on_lineEdit_enter_sites_returnPressed()
{
    qDebug()<<"pressed Enter";
    on_pushButton_clicked();
}

void parcer_window::on_pushButton_2_clicked()
{
    if (sites.empty()) {
        QMessageBox::warning(this, "Данные не найдены", "Введите список сайтов");
        return;
    }
    if (!m_reader || m_reader->havedata() == 0) {
        QMessageBox::warning(this, "Данные не найдены", "Информация из базы данных не выгружена");
        return;
    }
    exportToExcel_target("target_data_table.xlsx");
    //m_config_reader->dump_3g_to_file("все_данные_3G.xlsx");
   // exportToExcel("target_data_table.xlsx");
}

void parcer_window::find_sectors(const QString site, const QStringList& list)
{
    vector<Azimuth> data_vector = m_reader->get_azimuth_vector(site);
    vector <unsigned> azimuth_nums;
    for (const QString& s : list)azimuth_nums.push_back(s.toUInt());
    vector<Azimuth> selected_azimuths;
    for(unsigned& num:azimuth_nums){
        auto it = std::find_if(data_vector.begin(), data_vector.end(),
                               [num](const Azimuth& a) {
                                   return a.azimuth == num;
                               });
        if (it != data_vector.end())
            selected_azimuths.push_back(*it);
        //     //qDebug()<<it->azimuth<<" "<<it->sector<<" "<<it->techname;
        // } else {
        //    // qDebug() << "Азимут" << num << "не найден для сайта" << site;
        // }
    }
    target_data[site] = selected_azimuths;
}

void parcer_window::exportToExcel_target(const QString& filename)
{
    if (target_data.isEmpty()) {
        QMessageBox::warning(this, "Нет данных",
                             "Сначала выберите азимуты и нажмите 'Показать выбранные'.");
        return;
    }
    if (QFile::exists(filename)){
        const auto answer =QMessageBox::question(this,"Файл уже существует",
        QString("Файл уже существует:\n%1\n\nПерезаписать?").arg(filename),
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No);
        if (answer!=QMessageBox::Yes)return;
        if (!QFile::remove(filename)){
            QMessageBox::warning(this,"Ошибка",
                                "Не удалось удалить старый файл\n"
                                "Возможно,он открыт в Excel - закройте его и попробуйте снова.");
            return;
        }
    }
    QXlsx::Document xlsx;
    xlsx.addSheet("2G_target");
    xlsx.selectSheet("2G_target");
    QXlsx::Worksheet* sheet = xlsx.currentWorksheet();
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(11);
    headerFormat.setPatternBackgroundColor(QColor(196, 209, 218));
    headerFormat.setFontColor(QColor(101, 29, 14));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);
    QXlsx::Format cellFormat;
    cellFormat.setBorderStyle(QXlsx::Format::BorderThin);
    cellFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    QXlsx::Format azFormat;
    azFormat.setBorderStyle(QXlsx::Format::BorderThin);
    azFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    azFormat.setNumberFormat("0");
    azFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    sheet->write(1, 1, "Ведомый оператор",headerFormat);
    sheet->write(1, 2, "Region_to",headerFormat);
    sheet->write(1, 3, "BSname_to",headerFormat);
    sheet->write(1, 4, "orig_SectorName_to", headerFormat);
    sheet->write(1, 5, "tele2_SectorName_to",headerFormat);
    sheet->write(1, 6, "контроллер_to",     headerFormat);
    sheet->write(1, 7, "RNC_ID_to",     headerFormat);
    sheet->write(1, 8, "Имя_ноды_to", headerFormat);
    sheet->write(1, 9, "MCC_to",       headerFormat);
    sheet->write(1, 10, "MNC_to",     headerFormat);
    sheet->write(1, 11, "LAC_to",     headerFormat);
    sheet->write(1, 12, "RAC_to", headerFormat);
    sheet->write(1, 13, "CI_to",       headerFormat);
    sheet->write(1, 14, "NCC_to",     headerFormat);
    sheet->write(1, 15, "BCC_to",     headerFormat);
    sheet->write(1, 16, "частота_to", headerFormat);
    sheet->write(1, 17, "полоса_to",     headerFormat);
    sheet->write(1, 18, "SCC_to",     headerFormat);
    sheet->write(1, 19, "PCI_to", headerFormat);
    //int totalDataRows =static_cast<int>(m_config_reader->target_2g_config.size());
    int row  =2;
    for (auto it = m_config_reader->target_2g_config.cbegin();
         it!=m_config_reader->target_2g_config.cend();it++){
        sheet->write(row,1,"T2");
        sheet->write(row, 2, it.value().region);
        sheet->write(row, 3, it->BSname.section('_', 0, 0));
        sheet->write(row, 4,"");
        sheet->write(row, 5, it.value().sector_name);
        sheet->write(row, 6, it.value().bsc);
        sheet->write(row, 7, "");
        sheet->write(row, 8, "");
        sheet->write(row, 9,it.value().MCC);
        sheet->write(row, 10, it.value().MNC);
        sheet->write(row, 11, it.value().LAC);
        sheet->write(row, 12, it.value().racode);
        sheet->write(row, 13, it.value().ci);
        sheet->write(row, 14, it.value().NCC);
        sheet->write(row, 15, it.value().BCC);
        sheet->write(row, 16, it.value().bcch);
        sheet->write(row, 17, "");
        sheet->write(row, 18, "");
        sheet->write(row, 19, "");
        ++row;
    }
    xlsx.setColumnWidth(1, 19, 20);
    xlsx.addSheet("3G_target");
    xlsx.selectSheet("3G_target");
    QXlsx::Worksheet* sheet_3g = xlsx.currentWorksheet();
    //Заголовки
    sheet_3g->write(1, 1, "Ведомый оператор",headerFormat);
    sheet_3g->write(1, 2, "Region_to",headerFormat);
    sheet_3g->write(1, 3, "BSname_to",headerFormat);
    sheet_3g->write(1, 4, "orig_SectorName_to", headerFormat);
    sheet_3g->write(1, 5, "tele2_SectorName_to",headerFormat);
    sheet_3g->write(1, 6, "контроллер_to",     headerFormat);
    sheet_3g->write(1, 7, "RNC_ID_to",     headerFormat);
    sheet_3g->write(1, 8, "Имя_ноды_to", headerFormat);
    sheet_3g->write(1, 9, "MCC_to",       headerFormat);
    sheet_3g->write(1, 10, "MNC_to",     headerFormat);
    sheet_3g->write(1, 11, "LAC_to",     headerFormat);
    sheet_3g->write(1, 12, "RAC_to", headerFormat);
    sheet_3g->write(1, 13, "CI_to",       headerFormat);
    sheet_3g->write(1, 14, "NCC_to",     headerFormat);
    sheet_3g->write(1, 15, "BCC_to",     headerFormat);
    sheet_3g->write(1, 16, "частота_to", headerFormat);
    sheet_3g->write(1, 17, "полоса_to",     headerFormat);
    sheet_3g->write(1, 18, "SCC_to",     headerFormat);
    sheet_3g->write(1, 19, "PCI_to", headerFormat);
    int row2  =2;
    for (auto it = m_config_reader->target_3g_config.cbegin();
         it!=m_config_reader->target_3g_config.cend();it++){
        sheet_3g->write(row2,1,"T2");
        sheet_3g->write(row2, 2, it.value().region);
        sheet_3g->write(row2, 3, it.key().second);//BSname.section('-', 0, 0));
        sheet_3g->write(row2, 4,"");
        sheet_3g->write(row2, 5, it.value().sector_name);
        sheet_3g->write(row2, 6,"");
        sheet_3g->write(row2, 7, it.value().rncid);
        sheet_3g->write(row2, 8, "");
        sheet_3g->write(row2, 9,it.value().MCC);
        sheet_3g->write(row2, 10, it.value().MNC);
        sheet_3g->write(row2, 11, it.value().LAC);
        sheet_3g->write(row2, 12, it.value().RAC);
        sheet_3g->write(row2, 13, it.value().cid);
        sheet_3g->write(row2, 14, "");
        sheet_3g->write(row2, 15, "");
        sheet_3g->write(row2, 16, it.value().UarfcnDI);
        sheet_3g->write(row2, 17, "");
        sheet_3g->write(row2, 18, it.value().SCC);
        sheet_3g->write(row2, 19, "");
        ++row2;
    }
    xlsx.setColumnWidth(1, 19, 20);
    xlsx.addSheet("4G_target");
    xlsx.selectSheet("4G_target");
    QXlsx::Worksheet* sheet_4g = xlsx.currentWorksheet();
    sheet_4g->write(1, 1, "Ведомый оператор",headerFormat);
    sheet_4g->write(1, 2, "Region_to",headerFormat);
    sheet_4g->write(1, 3, "BSname_to",headerFormat);
    sheet_4g->write(1, 4, "orig_SectorName_to", headerFormat);
    sheet_4g->write(1, 5, "tele2_SectorName_to",headerFormat);
    sheet_4g->write(1, 6, "контроллер_to",     headerFormat);
    sheet_4g->write(1, 7, "RNC_ID_to",     headerFormat);
    sheet_4g->write(1, 8, "Имя_ноды_to", headerFormat);
    sheet_4g->write(1, 9, "MCC_to",       headerFormat);
    sheet_4g->write(1, 10, "MNC_to",     headerFormat);
    sheet_4g->write(1, 11, "LAC_to",     headerFormat);
    sheet_4g->write(1, 12, "RAC_to", headerFormat);
    sheet_4g->write(1, 13, "CI_to",       headerFormat);
    sheet_4g->write(1, 14, "NCC_to",     headerFormat);
    sheet_4g->write(1, 15, "BCC_to",     headerFormat);
    sheet_4g->write(1, 16, "частота_to", headerFormat);
    sheet_4g->write(1, 17, "полоса_to",     headerFormat);
    sheet_4g->write(1, 18, "SCC_to",     headerFormat);
    sheet_4g->write(1, 19, "PCI_to", headerFormat);
    int row3  =2;
    for (auto it = m_config_reader->target_4g_config.cbegin();
         it!=m_config_reader->target_4g_config.cend();it++){
        sheet_4g->write(row3,1,"T2");
        sheet_4g->write(row3, 2, it.value().reg);
        sheet_4g->write(row3, 3, it->BSname.section('_', 0, 0));
        sheet_4g->write(row3, 4,"");
        sheet_4g->write(row3, 5, it.value().sector_name);
        sheet_4g->write(row3, 6,"");
        sheet_4g->write(row3, 7, "");
        sheet_4g->write(row3, 8, it.value().eNBId);
        sheet_4g->write(row3, 9,it.value().MCC);
        sheet_4g->write(row3, 10, it.value().MNC);
        sheet_4g->write(row3, 11, it.value().LAC);
        sheet_4g->write(row3, 12, "");
        sheet_4g->write(row3, 13, it.value().cid);
        sheet_4g->write(row3, 14, "");
        sheet_4g->write(row3, 15, "");
        sheet_4g->write(row3, 16, it.value().earfcndl);
        sheet_4g->write(row3, 17, it.value().Bandwidth);
        sheet_4g->write(row3, 18,"");
        sheet_4g->write(row3, 19, it.value().PCI);
        ++row3;
    }
    xlsx.setColumnWidth(1, 19, 20);
    if (!xlsx.saveAs(filename)) {
        QMessageBox::warning(this, "Ошибка",
                             "Не удалось сохранить файл:\n" + filename);
        return;
    }
    qDebug() << "Excel сохранён:" << filename;
    QMessageBox::information(this, "Готово",
                             QString("Файл сохранён:\n%1").arg(filename));
    QDesktopServices::openUrl(QUrl::fromLocalFile(filename));
}


// void parcer_window::exportToExcel(const QString& filename)
// {
//    //  if (target_data.isEmpty()) {
//    //      QMessageBox::warning(this, "Нет данных",
//    //                           "Сначала выберите азимуты и нажмите 'Показать выбранные'.");
//    //      return;
//    //  }
//
//    //  if (QFile::exists(filename)) {
//    //      const auto answer = QMessageBox::question(
//    //          this,
//    //          "Файл уже существует",
//    //          QString("Файл уже существует:\n%1\n\nПерезаписать?").arg(filename),
//    //          QMessageBox::Yes | QMessageBox::No,
//    //          QMessageBox::No   // по умолчанию — No, чтобы случайно не затереть
//    //          );

//    //      if (answer != QMessageBox::Yes)
//    //          return;

//    //
//    //      if (!QFile::remove(filename)) {
//    //          QMessageBox::warning(this, "Ошибка",
//    //                               "Не удалось удалить старый файл.\n"
//    //                               "Возможно, он открыт в Excel — закройте его и попробуйте снова.");
//    //          return;
//    //      }
//    //  }

//    //  QXlsx::Document xlsx;
//    //  QXlsx::Worksheet* sheet = xlsx.currentWorksheet();

//    //
//    //  QXlsx::Format headerFormat;
//    //  headerFormat.setFontBold(true);
//    //  headerFormat.setFontSize(11);
//    //  headerFormat.setPatternBackgroundColor(QColor(196, 209, 218));
//    //  headerFormat.setFontColor(QColor(101, 29, 14));
//    //  headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
//    //  headerFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
//    //  headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

//    //  QXlsx::Format cellFormat;
//    //  cellFormat.setBorderStyle(QXlsx::Format::BorderThin);
//    //  cellFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);

//    //  QXlsx::Format azFormat;
//    //  azFormat.setBorderStyle(QXlsx::Format::BorderThin);
//    //  azFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
//    //  azFormat.setNumberFormat("0");
//    //  azFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);


//    //  sheet->write(1, 1, "Сайт",       headerFormat);
//    //  sheet->write(1, 2, "Азимут",     headerFormat);
//    //  sheet->write(1, 3, "Сектор",     headerFormat);
//    //  sheet->write(1, 4, "Технология", headerFormat);



//    //  int totalDataRows = 0;
//    //  for (auto it = target_data.constBegin(); it != target_data.constEnd(); ++it)
//    //      for (const Azimuth& a : it.value())
//    //          totalDataRows += a.sectors.size();


//    //  int row = 2;
//    //  for (auto it = target_data.constBegin(); it != target_data.constEnd(); ++it) {
//    //      const QString& site = it.key();
//    //      const std::vector<Azimuth>& azimuths = it.value();

//    //      for (const Azimuth& a : azimuths) {
//    //          const int az = static_cast<int>(a.azimuth);
//    //          for (const Sector& s : a.sectors) {
//    //              sheet->write(row, 1, site);
//    //              sheet->write(row, 2, az);
//    //              sheet->write(row, 3, s.sectorname.isEmpty() ? QStringLiteral("—") : s.sectorname);
//    //              sheet->write(row, 4, s.techname.isEmpty()  ? QStringLiteral("—") : s.techname);
//    //              ++row;
//    //          }
//    //      }
//    //  }



//    // // sheet->setRangeFormat(dataRange, cellFormat);   // бордер + выравнивание


//    //  //qDebug() << "Запись данных:" << timer.elapsed() << "мс";
//    //  // timer.restart();

//    //  if (!xlsx.saveAs(filename)) {
//    //      QMessageBox::warning(this, "Ошибка",
//    //                           "Не удалось сохранить файл:\n" + filename);
//    //      return;
//    //  }

//    // // qDebug() << "saveAs:" << timer.elapsed() << "мс";
//    //  qDebug() << "Excel сохранён:" << filename;

//    //  QMessageBox::information(this, "Готово",
//    //                           QString("Файл сохранён:\n%1").arg(filename));

//    //  QDesktopServices::openUrl(QUrl::fromLocalFile(filename));
// }
// void parcer_window::export_file(const QString& filename){
//     // ofstream file(filename.toStdString());
//     // if (!file.is_open()) {
//     //     QMessageBox::warning(this, "Создание файла", "Невозможно создать файл");
//     //     return;
//     // }

//     // for (auto it = m_config_reader->target_3g_config.cbegin();
//     //      it!=m_config_reader->target_3g_config.cend();it++){
//     //     file<<it.key().toStdString()<<endl;
//     //     file<<it->region.toStdString()<<" "<< it->BSname.section('_', 0, 0).toStdString()<<
//     //         " "<<it->sector_name.toStdString()<<endl;

//     // }
// }

void parcer_window::on_pushButton_3_clicked()
{
      this->close();
}

