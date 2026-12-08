#include "stdafx.h"
#include "Error.h"

namespace Error
{
    // серии ошибок:   0 -  99 - системные ошибки
    //               100 - 109 - ошибки парметров
    //               110 - 119 - ошибки открытия и чтения файлов
    ERROR errors[ERROR_MAX_ENTRY] =  //таблица ошибок
    {
        ERROR_ENTRY(0, "Недопустимый код ошибки"),    // код ошибки вне диапазона 0 - ERROR_MAX_ENTRY
        ERROR_ENTRY(1, "Системный сбой"),
        ERROR_ENTRY_NODEF(2), ERROR_ENTRY_NODEF(3), ERROR_ENTRY_NODEF(4), ERROR_ENTRY_NODEF(5),
        ERROR_ENTRY_NODEF(6), ERROR_ENTRY_NODEF(7), ERROR_ENTRY_NODEF(8), ERROR_ENTRY_NODEF(9),
        ERROR_ENTRY_NODEF10(10), ERROR_ENTRY_NODEF10(20), ERROR_ENTRY_NODEF10(30), ERROR_ENTRY_NODEF10(40), ERROR_ENTRY_NODEF10(50),
        ERROR_ENTRY_NODEF10(60), ERROR_ENTRY_NODEF10(70), ERROR_ENTRY_NODEF10(80), ERROR_ENTRY_NODEF10(90),
        ERROR_ENTRY(100, "Параметр -in должен быть задан"),
        ERROR_ENTRY_NODEF(101), ERROR_ENTRY_NODEF(102), ERROR_ENTRY_NODEF(103),
        ERROR_ENTRY(104, "Превышена длина входного параметра"),
        ERROR_ENTRY_NODEF(105), ERROR_ENTRY_NODEF(106), ERROR_ENTRY_NODEF(107), ERROR_ENTRY_NODEF(108), ERROR_ENTRY_NODEF(109),
        ERROR_ENTRY(110, "Ошибка при открытии файла с исходным кодом (-in)"),
        ERROR_ENTRY(111, "Недопустимый символ в исходном файле (-in)"),
        ERROR_ENTRY(112, "Ошибка при создании файла протокола (-log)"),
        ERROR_ENTRY(113, "Ошибка при создании выходного файла (-out)"),
        ERROR_ENTRY(114, "Генератор x86 поддерживает пользовательские функции с параметрами и результатом integer"),
        ERROR_ENTRY(115, "Превышен допустимый размер текста программы"),
        ERROR_ENTRY_NODEF(116), ERROR_ENTRY_NODEF(117), ERROR_ENTRY_NODEF(118), ERROR_ENTRY_NODEF(119),
        ERROR_ENTRY(120, "Неизвестная лексема"),
        ERROR_ENTRY(121, "Слишком длинный идентификатор"),
        ERROR_ENTRY(122, "Идентификатор совпадает с ключевым словом"),
        ERROR_ENTRY(123, "Недопустимый оператор (символ '!' допускается только в составе '!=')"),
        ERROR_ENTRY(124, "Незакрытая строка"),
        ERROR_ENTRY(125, "Превышено количество идентификаторов"),
        ERROR_ENTRY(126, "Переполнение целочисленного литерала"),
        ERROR_ENTRY(127, "Слишком длинная строка (максимум 255 символов)"),
        ERROR_ENTRY(128, "Превышен допустимый размер таблицы лексем"),
        ERROR_ENTRY(129, "Некорректное основание системы счисления или неверная запись числа"),
        ERROR_ENTRY(130, "Идентификатор не может начинаться с цифры"),
        ERROR_ENTRY(131, "Управляющий символ вне допустимого набора"),
        ERROR_ENTRY_NODEF10(140), ERROR_ENTRY_NODEF10(150), ERROR_ENTRY_NODEF10(160), ERROR_ENTRY_NODEF10(170),
        ERROR_ENTRY_NODEF10(180), ERROR_ENTRY_NODEF10(190), ERROR_ENTRY_NODEF100(201), 
        ERROR_ENTRY_NODEF(300), ERROR_ENTRY_NODEF(301), ERROR_ENTRY_NODEF(302),
        ERROR_ENTRY(303, "Повторное объявление идентификатора в текущей области видимости"),
        ERROR_ENTRY(304, "Несоответствие типов при присваивании"),
        ERROR_ENTRY(305, "Несовместимость типов в арифметическом выражении"),
        ERROR_ENTRY(306, "Выражение в switch должно иметь тип integer"),
        ERROR_ENTRY(307, "Неверное количество аргументов при вызове функции"),
        ERROR_ENTRY(308, "Несовпадение типов фактических и формальных параметров функции"),
        ERROR_ENTRY(309, "Неверный тип возвращаемого значения функции"),
        ERROR_ENTRY(310, "Повторяющееся значение case в пределах одного switch"),
        ERROR_ENTRY(311, "Функция типа void использована в выражении"),
        ERROR_ENTRY(312, "Метка case должна быть целочисленным литералом"),
        ERROR_ENTRY(313, "Деление на ноль"),
        ERROR_ENTRY(314, "Отсутствие возврата значения у пользовательской функции"),
        ERROR_ENTRY(315, "Последней инструкцией main должен быть return"),
        ERROR_ENTRY(316, "Конфликт имени с функцией стандартной библиотеки"),
        ERROR_ENTRY(317, "Вызов несуществующей функции"),
        ERROR_ENTRY(318, "Использование переменной вне её области видимости"),
        ERROR_ENTRY(319, "Использование строк в арифметических операциях"),
        ERROR_ENTRY(320, "Несовместимость типов в логическом выражении"),
        ERROR_ENTRY(321, "Операция отношения недопустима для типа string"),
        ERROR_ENTRY(322, "Функция типа void не должна возвращать значение"),
        ERROR_ENTRY(323, "Переменная или параметр не может иметь тип void"),
        ERROR_ENTRY(324, "Первый аргумент функции stringcopy должен быть строковой переменной"),
        ERROR_ENTRY(325, "Использование необъявленной переменной"),
        ERROR_ENTRY_NODEF100(401), ERROR_ENTRY_NODEF100(501),
        ERROR_ENTRY(600, "Неверная структура программы (инструкция вне функции и main)"),///
        ERROR_ENTRY(601, "Недопустимое начало инструкции в блоке"),///
        ERROR_ENTRY(602, "Ошибка в выражении"),///
        ERROR_ENTRY(603, "Ошибка в списке параметров функции"),///
        ERROR_ENTRY(604, "Ошибка в списке аргументов вызываемой функции"),///
        ERROR_ENTRY(605, "Ошибка в ветви case оператора switch"),///
        ERROR_ENTRY(606, "Пропущена точка с запятой ';'"),///
        ERROR_ENTRY(607, "Пропущена открывающая фигурная скобка '{'"),
        ERROR_ENTRY(608, "Пропущена закрывающая фигурная скобка '}'"),
        ERROR_ENTRY(609, "Пропущена открывающая круглая скобка '('"),
        ERROR_ENTRY(610, "Пропущена закрывающая круглая скобка ')'"),
        ERROR_ENTRY(611, "Пропущено двоеточие ':' в ветви case"),
        ERROR_ENTRY(612, "Пропущен идентификатор"),
        ERROR_ENTRY(613, "Пропущен литерал в метке case"),
        ERROR_ENTRY(614, "Пропущено ключевое слово function при объявлении функции"),
        ERROR_ENTRY(615, "Лишние конструкции после окончания программы"),
        ERROR_ENTRY(616, "Неверный тип данных"),
        ERROR_ENTRY(617, "Пропущен знак '=' в присваивании"),
        ERROR_ENTRY(618, "Пустой программный блок"),
        ERROR_ENTRY(619, "Отсутствует ветвь case в операторе switch"),
        ERROR_ENTRY(620, "Пропущено выражение"),
        ERROR_ENTRY(621, "Отсутствует операнд или два оператора подряд в выражении"),
        ERROR_ENTRY(622, "Пропущена запятая ',' между параметрами или аргументами"),
        ERROR_ENTRY(623, "Лишняя запятая (отсутствует параметр или аргумент после ',')"),
        ERROR_ENTRY(624, "Глобальные переменные запрещены (объявление вне функции и main)"),
        ERROR_ENTRY(625, "Лишняя закрывающая круглая скобка ')'"),
        ERROR_ENTRY(626, "Отсутствует точка входа main"),
        ERROR_ENTRY(627, "Обнаружено несколько точек входа main"),
        ERROR_ENTRY_NODEF(628), ERROR_ENTRY_NODEF(629), ERROR_ENTRY_NODEF10(630), ERROR_ENTRY_NODEF10(640),
        ERROR_ENTRY_NODEF10(650), ERROR_ENTRY_NODEF10(660), ERROR_ENTRY_NODEF10(670), ERROR_ENTRY_NODEF10(680),
        ERROR_ENTRY_NODEF10(690), ERROR_ENTRY_NODEF100(701), ERROR_ENTRY_NODEF100(801), ERROR_ENTRY_NODEF100(901)
    };

    ERROR geterror(int id)
    {
        ERROR err;
        if (id <= 0 || id >= ERROR_MAX_ENTRY)
        {
            id = 0;
        }
        bool found = false;
        for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i)
        {
            if (errors[i].id == id)
            {
                err.id = id;
                strcpy_s(err.message, errors[i].message);
                err.inext.line = -1;
                err.inext.col = -1;
                found = true;
                break;
            }
        }
        if (!found)
        {
            err.id = 0;
            strcpy_s(err.message, errors[0].message);
            err.inext.line = -1;
            err.inext.col = -1;
        }
        return err;
    }
    ERROR geterrorin(int id, int line = -1, int col = -1)
    {
        ERROR err = geterror(id);
        err.inext.line = line;
        err.inext.col = col;
        return err;
    }
}