#include "mainwindow.h"
//#include "Spinner.h"
#include "parcer_window.h"
#include "reader_mdb.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QFileInfo>
#include <memory>
#include <QFileDialog>
#include <QMouseEvent>
#include <QDir>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Парсер данных");
    setFixedSize(800, 600);
    QString bubbleText;
    if (MainWindow::DEMO_MODE) {
        bubbleText = "\nПривет! Я рыбка-петушок 🐠\n\n"
                     "Это демо-версия парсера.\n"
                     "Здесь не нужны файлы баз данных.\n\n"
                     "Просто жми «ПОИСК»,\n"
                     "и я покажу, как всё работает!";
    } else {
        bubbleText = "\nЙоу!\n  "
                     "На связи рыбка-петушок :)\n\n"
                     "ПКМ + Shift по выбранному\nфайлу и копируй его как путь\n"
                     "или ПКМ по строке и выбирай файл.\n"
                     "Я загружу базы данных";
    }
    m_bubble = new FishBubbleLabel(bubbleText, this);
    m_bubble->setFixedSize(250, 200);
    ui->verticalLayout->insertWidget(0, m_bubble, 0, Qt::AlignCenter);
    ui->lineEdit_1->clear();
    ui->lineEdit_2->clear();
    ui->lineEdit_1->setPlaceholderText("Путь должен быть без кавычек");
    ui->lineEdit_2->setPlaceholderText("Путь должен быть без кавычек");
    ui->lineEdit_1->installEventFilter(this);
    ui->lineEdit_2->installEventFilter(this);
}


void MainWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    QPixmap bg(":/fon.png");
    if (bg.isNull()) return;
    QSize s = bg.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
    QPixmap scaled = bg.scaled(s, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    p.drawPixmap((width()  - scaled.width())  / 2,
                 (height() - scaled.height()) / 2, scaled);
}


MainWindow::~MainWindow()
{
    delete ui;
}


bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::RightButton) {
            if (obj == ui->lineEdit_1) {
                openFileDialogFor(ui->lineEdit_1);
                return true;
            }
            if (obj == ui->lineEdit_2) {
                openFileDialogFor(ui->lineEdit_2);
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(obj, event);
}


QString MainWindow::lastDir = QDir::homePath();


void MainWindow::openFileDialogFor(QLineEdit* lineEdit)
{
    const QString startDir = lineEdit->text().isEmpty()
    ? lastDir
    : QFileInfo(lineEdit->text()).absolutePath();

    const QString path = QFileDialog::getOpenFileName(
        this,
        "Выберите файл базы данных",
        startDir,
        "Базы данных Access (*.mdb *.accdb);;Все файлы (*.*)"
        );

    if (!path.isEmpty()) {
        lineEdit->setText(QDir::toNativeSeparators(path));
        lastDir =  QFileInfo(path).absolutePath();;
    }
}
bool MainWindow::path_validation(const QString &path){
    if (m_reader && m_reader->isDemo) return true;
    qDebug() << "path_validation:";
    qDebug() << "  path: " << path;
    qDebug() << "  len:" << path.length();
    qDebug() << "  hex:" << path.toUtf8().toHex();
    if (path.isEmpty()){
        qDebug() << "ПУСТО";
        QMessageBox::warning(this,"Ошибка","Введите путь к файлу");
        return false;
    }
    QFileInfo info(path);
    qDebug() << "  absoluteFilePath:" << info.absoluteFilePath();
    qDebug() << "  exists:" << info.exists();
    qDebug() << "  isFile:" << info.isFile();
    qDebug() << "  suffix:" << info.suffix();
    qDebug() << "  size:" << info.size();
    if (!info.exists()) {
        qDebug() << "НЕ СУЩЕСТВУЕТ";
        QMessageBox::warning(this, "Ошибка",
                             "Файл не существует:\n" + path);
        return false;
    }
    if (!info.isFile()) {
        qDebug() << "НЕ ФАЙЛ";
        QMessageBox::warning(this, "Ошибка",
                             "Это не файл:\n" + path);
        return false;
    }
    QString ext = info.suffix().toLower();
    if (ext != "mdb" && ext != "accdb") {
        qDebug() << "  -> НЕВЕРНОЕ РАСШИРЕНИЕ:" << ext;
        QMessageBox::warning(this, "Ошибка",
                             "Неверное расширение!\nОжидается .mdb или .accdb, получено: " + ext);
        return false;
    }
    if (info.size() == 0) {
        qDebug() << "РАЗМЕР 0";
        QMessageBox::warning(this, "Ошибка",
                             "Файл пустой (0 байт):\n" + path);
        return false;
    }
    qDebug() << "OK";
    return true;
}


void MainWindow::on_lineEdit_1_textChanged(const QString &path)
{
    QString path_to_base = path;
        qDebug() << "Пользователь ввел:" << path_to_base;
}

void MainWindow::on_pushButton_1_clicked()
{
    m_reader.reset();
    m_config_reader.reset();
    ui->pushButton_1->setEnabled(false);
    ui->lineEdit_1->setEnabled(false);
    ui->lineEdit_2->setEnabled(false);
    const QString path  = ui->lineEdit_1->text().trimmed();
    const QString path2 = ui->lineEdit_2->text().trimmed();
    m_reader        = std::make_shared<reader_mdb>(path);
    m_config_reader = std::make_shared<reader_config_all>(path2);

    // деио-режим (включен по умолчанию в reader_mdb.h)
    if (m_reader->isDemo) {
        m_bubble->setBubbleText("\n\nГружу демо-данные...\n\nПодожди секунду.");
        QApplication::processEvents();
        m_reader->parse();
        m_config_reader->parse_config();
        m_bubble->setBubbleText("\n\n\nГотово!");
        QApplication::processEvents();
        ui->pushButton_1->setEnabled(true);
        ui->lineEdit_1->setEnabled(true);
        ui->lineEdit_2->setEnabled(true);
        parcer_window* parcer_w = new parcer_window;
        parcer_w->setReader(m_reader);
        parcer_w->setConfigReader(m_config_reader);
        parcer_w->setMainWindow(this);
        parcer_w->setAttribute(Qt::WA_DeleteOnClose);
        parcer_w->show();
        this->hide();
        return; // Выход, чтобы не выполнять реальную логику
    }
    // РЕАЛЬНЫЙ РЕЖИМ (работа с настоящими базами Access)
    // Валидация путей
    if (!path_validation(path)) {
        qDebug() << "Ошибка в ПЕРВОМ файле:" << path;
        m_bubble->hide();
        ui->pushButton_1->setEnabled(true);
        ui->lineEdit_1->setEnabled(true);
        ui->lineEdit_2->setEnabled(true);
        return;
    }
    if (!path_validation(path2)) {
        qDebug() << "Ошибка во ВТОРОМ файле:" << path2;
        m_bubble->hide();
        ui->pushButton_1->setEnabled(true);
        ui->lineEdit_1->setEnabled(true);
        ui->lineEdit_2->setEnabled(true);
        return;
    }
    if (!m_reader->isopen()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть первую базу данных");
        m_bubble->hide();
        ui->pushButton_1->setEnabled(true);
        ui->lineEdit_1->setEnabled(true);
        ui->lineEdit_2->setEnabled(true);
        return;
    }
    m_bubble->setBubbleText("\n\nГружу первую базу...\n\n"
                            "Это может занять\nнесколько секунд.");
    QApplication::processEvents();
    m_reader->parse();
    m_reader->close_db();
    if (!m_config_reader->isopen()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть вторую базу данных");
        m_bubble->hide();
        ui->pushButton_1->setEnabled(true);
        ui->lineEdit_1->setEnabled(true);
        ui->lineEdit_2->setEnabled(true);
        return;
    }
    m_bubble->setBubbleText("\n\nПервая база загружена!\n\n"
                            "Гружу вторую\n\nподожди ещё чуть-чуть...");
    QApplication::processEvents();
    m_config_reader->parse_config();
    m_config_reader->close_db();
    m_bubble->setBubbleText("\n\n\nГотово!");
    QApplication::processEvents();
    ui->pushButton_1->setEnabled(true);
    ui->lineEdit_1->setEnabled(true);
    ui->lineEdit_2->setEnabled(true);
    if (m_reader->havedata() == 0) {
        QMessageBox::warning(this, "Ошибка", "Данные из 1го файла не найдены!");
        return;
    }
    if (m_config_reader->havedata() == 0) {
        QMessageBox::warning(this, "Ошибка", "Данные из 2го файла не найдены!");
        return;
    }
    const qulonglong count1 = static_cast<qulonglong>(m_reader->havedata());
    const qulonglong count2 = static_cast<qulonglong>(m_config_reader->havedata());
    qDebug() << "Данные загружены. Записей из 1го файла:" << count1
             << "из 2го файла:" << count2;
    const QString msg = QString("Всего записей из 1го файла: %1\n"
                                "Всего записей из 2го файла: %2")
                            .arg(count1)
                            .arg(count2);
    QMessageBox::information(this, "Данные загружены", msg, QMessageBox::Ok);
    m_bubble->hide();
    parcer_window* parcer_w = new parcer_window;
    parcer_w->setReader(m_reader);
    parcer_w->setConfigReader(m_config_reader);
    parcer_w->setMainWindow(this);
    parcer_w->setAttribute(Qt::WA_DeleteOnClose);
    parcer_w->show();
    this->hide();
}

void MainWindow::on_lineEdit_1_returnPressed()
{
    qDebug() << "Нажат Enter в lineEdit_1";
    on_pushButton_1_clicked();
}


void MainWindow::on_lineEdit_2_textChanged(const QString &arg1)
{
    QString path_to_base = arg1;
    qDebug() << "Пользователь ввел:" << path_to_base;
}


void MainWindow::on_lineEdit_2_returnPressed()
{
    qDebug() << "Нажат Enter в lineEdit_2";
    on_pushButton_1_clicked();
}

