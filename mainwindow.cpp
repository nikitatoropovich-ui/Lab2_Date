#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QTextStream>
#include <QMessageBox>
#include <QDebug>
#include <QInputDialog>
#include <QLineEdit>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->openFileButton, &QPushButton::clicked, this, &MainWindow::onOpenFile);
    connect(ui->saveFileButton, &QPushButton::clicked, this, &MainWindow::onSaveFile);
    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::onAddDate);
    connect(ui->deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteDate);
    connect(ui->calcButton, &QPushButton::clicked, this, &MainWindow::onCalculate);
    connect(ui->birthdayButton, &QPushButton::clicked, this, &MainWindow::onBirthdayCalc);

    ui->tableWidget->setColumnCount(3);
    QStringList headers;
    headers << "Дата" << "Следующий день" << "Разница со следующей";
    ui->tableWidget->setHorizontalHeaderLabels(headers);

    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    ui->tableWidget->setColumnWidth(0, 180);  // Дата
    ui->tableWidget->setColumnWidth(1, 320);  // Следующий день
    ui->tableWidget->setColumnWidth(2, 420);  // Разница со следующей
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onOpenFile()
{   // Вызывает системное окно выбора файла и возвращает полный путь к выбранному файлу
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Открыть файл с датами", // заголовок окна
                                                    "",                      // начальная директория (пусто = последняя использованная)
                                                    "Текстовые файлы (*.txt);;Все файлы (*)");

    if (fileName.isEmpty()) { // Если пользователь нажал "Отмена", fileName будет пустым
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл"); // Параметры: родитель, заголовок, текст.
        return;
    }

    QTextStream in(&file);          // Создаём текстовый поток, связанный с открытым файлом
    QString content = in.readAll(); // Читает весь файл целиком и возвращает как QString
    file.close();                   // Закрываем файл (освобождаем ресурсы)

    QStringList dateStrings = content.split(' ', Qt::SkipEmptyParts); // Возвращает QStringList — список строк
    dates.clear(); // Удаляет все элементы из вектора dates, т.к. новые уже прочитаны и готовы к загрузке

    for (const QString& str : dateStrings) {
        QStringList parts = str.split('.');
        if (parts.size() != 3) { // 3 части: день, месяц, год
            qDebug() << "Пропущена некорректная дата:" << str;
            continue;
        }

        // Преобразуем строки в целые числа
        bool ok1, ok2, ok3;
        int day = parts[0].toInt(&ok1);
        int month = parts[1].toInt(&ok2);
        int year = parts[2].toInt(&ok3);

        if (!ok1 || !ok2 || !ok3) {
            qDebug() << "Пропущена дата с нечисловыми значениями:" << str;
            continue;
        }

        try {
            Date date(day, month, year);
            dates.append(date); // Добавляем дату в вектор date
        } catch (const std::invalid_argument& e) {
            qDebug() << "Пропущена неверная дата:" << str << "-" << e.what(); // e.what() — текст ошибки
        }
    }

    updateTable(); // обновляем отображение
    QMessageBox::information(this, "Успех",
                             QString("Загружено %1 дат из файла").arg(dates.size())); // Подставляем значение dates.size() вместо %1
}

void MainWindow::updateTable()
{
    // Этот код про: [Диалог выбора файла] → [Открытие файла] → [Чтение данных] → [Парсинг] → [Создание объектов] → [Отображение]

    ui->tableWidget->setRowCount(dates.size()); // Устанавливаем количество строк в таблице равным количеству дат

    for (int i = 0; i < dates.size(); ++i) {
        const Date& current = dates[i];

        QString dateStr = QString("%1.%2.%3")
                              .arg(current.day(), 2, 10, QChar('0')) // 2 — минимальная ширина поля, 10 — основание системы счисления (10 = десятичная)
                              .arg(current.month(), 2, 10, QChar('0')) // QChar('0') — символ для заполнения слева (например, будет "05" вместо "5").
                              .arg(current.year());

        ui->tableWidget->setItem(i, 0, new QTableWidgetItem(dateStr)); /* Устанавливает ячейку в строке i, колонке 0.
                                                                        Создаём новый объект QTableWidgetItem с текстом dateStr.
                                                                        Таблица забирает владение этим объектом (сама его удалит)*/
        // То же самое для колонки 1 (следующий день)
        Date next = current.nextDay();
        QString nextStr = QString("%1.%2.%3")
                              .arg(next.day(), 2, 10, QChar('0'))
                              .arg(next.month(), 2, 10, QChar('0'))
                              .arg(next.year());
        ui->tableWidget->setItem(i, 1, new QTableWidgetItem(nextStr));

        if (i < dates.size() - 1) { // Проверяем, что это не последняя дата (иначе не с чем сравнивать)
            int diff = current.duration(dates[i + 1]); // Вычисляем разницу в днях между текущей и следующей датой
            ui->tableWidget->setItem(i, 2, new QTableWidgetItem(QString::number(diff))); // QString::number(diff) - преобразуем число в строку
        } else { // для последней даты ставим прочерк
            ui->tableWidget->setItem(i, 2, new QTableWidgetItem("—"));
        }
    }
}

void MainWindow::onSaveFile()
{
    /* Этот код про: [Проверка наличия данных] → [Выбор файла для сохранения] → [Открытие файла для записи] →
       → [Форматирование дат в строки] → [Запись в файл] → [Закрытие файла] → [Сообщение об успехе] */

    if (dates.isEmpty()) {   // Если вектор пуст — сохранять нечего
        QMessageBox::warning(this,
                             "Ошибка",
                             "Нет данных для сохранения");
        return;
    }

    // Выбор файла для сохранения
    // QFileDialog::getSaveFileName — стандартный диалог сохранения
    // Параметры: родитель, заголовок, начальная папка, фильтр
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Сохранить файл с датами",
                                                    "",
                                                    "Текстовые файлы (*.txt);;Все файлы (*)");

    // Если пользователь нажал "Отмена" — fileName будет пустым
    if (fileName.isEmpty()) {
        return;  // просто выходим, ничего не делаем
    }

    // Открываем файл для записи
    QFile file(fileName);

    // QIODevice::WriteOnly — открываем только для записи
    // QIODevice::Text — текстовый режим (конвертирует концы строк)
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             "Ошибка",
                             "Не удалось открыть файл для записи");
        return;
    }

    // Подготавливаем данные к записи
    QStringList dateStrings;  // будем собирать строки в список

    for (const Date& date : dates) {
        // Форматируем каждую дату в строку "DD.MM.YYYY"
        // arg(..., 2, 10, QChar('0')) — дополняем до 2 цифр нулями слева
        QString str = QString("%1.%2.%3")
                          .arg(date.day(), 2, 10, QChar('0'))
                          .arg(date.month(), 2, 10, QChar('0'))
                          .arg(date.year());

        dateStrings << str;  // добавляем в список
    }

    // Запись в файл
    QTextStream out(&file);  // создаём поток для записи

    // join(" ") — объединяет все строки в одну, разделяя пробелами
    out << dateStrings.join(" ");

    // Можно добавить перевод строки в конце (не обязательно)
    out << "\n";

    // Всё сделали, закрываем
    file.close();

    // Сообщаем пользователю об успехе
    QMessageBox::information(this,
                             "Успех",
                             QString("Сохранено %1 дат в файл").arg(dates.size()));
}

void MainWindow::onAddDate()
{

    /* Этот код про: [Диалог ввода даты] → [Парсинг строки] → [Создание объекта Date] → [Добавление в вектор] →
     → [Обновление таблицы] → [Сообщение об успехе] */


    // Создаём диалог для ввода даты
    bool ok;
    QString text = QInputDialog::getText(this, // родительское окно
                                         "Добавление даты",                     // заголовок
                                         "Введите дату в формате ДД.ММ.ГГГГ:",  // текст-подсказка
                                         QLineEdit::Normal,                     // режим (обычный, не парольный)
                                         "",                                    // текст по умолчанию
                                         &ok);                                  // сюда запишется true/false

    // Если пользователь нажал "Отмена" — ok = false
    if (!ok) return;

    // Парсинг введённой строки
    QStringList parts = text.split('.'); // Разбиваем по точкам

    // Проверяем, что получилось ровно 3 части
    if (parts.size() != 3) {
        QMessageBox::warning(this,
                             "Ошибка",
                             "Неверный формат. Используйте ДД.ММ.ГГГГ");
        return;
    }

    // Преобразуем строки в числа
    bool ok1, ok2, ok3;
    int day = parts[0].toInt(&ok1);
    int month = parts[1].toInt(&ok2);
    int year = parts[2].toInt(&ok3);

    // Проверяем, что все части — числа
    if (!ok1 || !ok2 || !ok3) {
        QMessageBox::warning(this,
                             "Ошибка",
                             "Дата должна содержать только цифры и точки");
        return;
    }

    // Создаём объект DATE с проверкой
    try {
        Date newDate(day, month, year);
        dates.append(newDate);
        updateTable();
        QMessageBox::information(this, "Успех", "Дата успешно добавлена");
    } catch (const std::invalid_argument& e) {
        QMessageBox::warning(this,
                             "Ошибка",
                             QString("Неверная дата: %1").arg(e.what()));
        return;
    }
}

void MainWindow::onDeleteDate()
{

    /* Этот код про: [Проверка наличия данных] → [Получение выбранной строки] → [Подтверждение удаления] →
     → [Удаление из вектора] → [Обновление таблицы] → [Сообщение об успехе] */


    if (dates.isEmpty()) { // Если нечего удалять
        QMessageBox::warning(this,
                             "Ошибка",
                             "Нет данных для удаления");
        return;
    }

    // QTableWidget::currentRow() — возвращает индекс выбранной строки
    int currentRow = ui->tableWidget->currentRow(); // Получаем выбранную строку

    if (currentRow < 0) {   // Если ничего не выбрано, currentRow() возвращает -1
        QMessageBox::warning(this,
                             "Ошибка",
                             "Выберите дату для удаления");
        return;
    }

    // Запрашиваем подтверждение удаления
    // QMessageBox::question — диалог с вопросом (Да/Нет)
    int reply = QMessageBox::question(this,
                                      "Подтверждение удаления",
                                      QString("Удалить дату %1?")
                                          .arg(ui->tableWidget->item(currentRow, 0)->text()),
                                      QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;  // пользователь передумал
    }

    // ---------------------------------
    // QVector::removeAt(index) — удаляет элемент по указанному индексу
    dates.removeAt(currentRow); // Удаляем из вектора

    // Обновляем таблицу
    updateTable();

    // Сообщаем об успехе
    QMessageBox::information(this,
                             "Успех",
                             "Дата удалена");
}

void MainWindow::onCalculate()
{
    // Проверяем наличие данных
    if (dates.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Нет данных для вычисления");
        return;
    }

    updateTable(); // Пересчёт уже раелизован в этом методе

    // Сообщение об успехе
    QMessageBox::information(this, "Успех",
                             QString("Данные обновлены для %1 дат")
                                 .arg(dates.size()));
}

void MainWindow::onBirthdayCalc()
{
    /* Этот код про: [Получение даты из QDateEdit] → [Проверка наличия данных] → [Цикл по всем датам] →
     → [Вычисление дней до ДР] → [Форматирование результата] → [Вывод в QMessageBox] */


    // БЛОК 1: Получаем даты рождения из QDateEdit
    // QDateEdit::date() — возвращает выбранную дату как объект QDate
    QDate qdate = ui->birthdayEdit->date();

    // QDate::year() / month() / day() — извлекаем компоненты
    int birthDay = qdate.day();
    int birthMonth = qdate.month();
    int birthYear = qdate.year();

    // Создаём объект Date из выбранной даты рождения
    // QDateEdit гарантирует корректность даты, поэтому try-catch не нужен
    Date birthday(birthDay, birthMonth, birthYear);

    // БЛОК 2: Проверяем наличие данных
    if (dates.isEmpty()) {
        QMessageBox::warning(this,
                             "Ошибка",
                             "Нет дат для расчёта дней до дня рождения");
        return;
    }

    /*  БЛОК 3: Формируем результаты
        Будем собирать текст для вывода в QMessageBox
        Если дат много, лучше использовать отдельное окно,
        но для простоты покажем в сообщении */

    QString resultText = "Дней до дня рождения:\n\n";

    for (int i = 0; i < dates.size(); ++i) {
        const Date& current = dates[i];

        // Вычисляем количество дней до дня рождения
        int days = current.daysTillYourBirthday(birthday);

        // Форматируем текущую дату в строку "DD.MM.YYYY"
        QString dateStr = QString("%1.%2.%3")
                              .arg(current.day(), 2, 10, QChar('0'))
                              .arg(current.month(), 2, 10, QChar('0'))
                              .arg(current.year());

        // Добавляем строку результата
        resultText += QString("  %1 → %2 дней\n")
                          .arg(dateStr)
                          .arg(days);
    }

    // БЛОК 4: Выводим результат
    QMessageBox::information(this,
                             "Результат",
                             resultText);
}
