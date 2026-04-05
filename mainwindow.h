#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "date.h"
#include <QVector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    QVector<Date> dates; ///< Динамический массив дат

    /// \brief Обновляет содержимое таблицы на основе данных из вектора dates.
    ///
    /// Метод вызывается после любых изменений данных (загрузка файла, добавление, удаление).
    /// Он устанавливает количество строк, равное количеству дат, и заполняет три колонки:
    /// - Колонка 0: текущая дата в формате ДД.ММ.ГГГГ
    /// - Колонка 1: следующий день для этой даты
    /// - Колонка 2: разница в днях между текущей и следующей датой (для последней строки — "—")
    ///
    /// \note Для форматирования чисел используется дополнение нулями слева (2 позиции).
    /// \note Таблица сама управляет памятью создаваемых объектов QTableWidgetItem.
    ///
    /// \see Date::nextDay()
    /// \see Date::duration()
    void updateTable();

private slots:
    /// \brief Открывает файл с датами через диалог и загружает их в таблицу.
    void onOpenFile();
    /// \brief Сохраняет текущие даты в файл через диалог.
    void onSaveFile();
    /// \brief Добавляет новую дату через диалог ввода.
    void onAddDate();
    /// \brief Удаляет выбранную в таблице дату.
    void onDeleteDate();
    /// \brief Пересчитывает и обновляет разницу между датами в таблице.
    void onCalculate();
    /// \brief Вычисляет количество дней от каждой даты до дня рождения пользователя.
    void onBirthdayCalc();
};
#endif
