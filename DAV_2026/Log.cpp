#include "stdafx.h"
#include "Log.h"
#include "LT.h"
#include "IT.h"

namespace Log
{
    LOG getlog(wchar_t logfile[])
    {
        setlocale(LC_ALL, "");
        LOG log;
        wcscpy_s(log.logfile, PARM_MAX_SIZE, logfile);
        log.stream = new std::ofstream(logfile, std::ios::out | std::ios::trunc);
        log.stream->imbue(std::locale(""));
        if (!log.stream->is_open())
        {
            delete log.stream;
            log.stream = nullptr;
            throw Error::geterror(112);
        }
        log.isOpen = true;
        log.stream->flush();
        return log;
    }

    void WriteLine(LOG log, char* c, ...)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        va_list args;
        va_start(args, c);
        char* s = c;
        while (s && *s)
        {
            *log.stream << s;
            s = va_arg(args, char*);
        }
        va_end(args);
        *log.stream << std::endl;
        log.stream->flush();
    }

    void WriteLine(LOG log, wchar_t* c, ...)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        va_list args;
        va_start(args, c);
        wchar_t* s = c;
        std::string result;
        while (s && *s)
        {
            size_t size_needed = 0;
            errno_t err = wcstombs_s(&size_needed, nullptr, 0, s, _TRUNCATE);
            if (err == 0 && size_needed > 0)
            {
                std::vector<char> buffer(size_needed);
                err = wcstombs_s(&size_needed, buffer.data(), size_needed, s, _TRUNCATE);
                if (err == 0)
                {
                    result.append(buffer.data());
                }
                else
                {
                    result.append("[ошибка преобразования]");
                }
            }
            else
            {
                result.append("[ошибка преобразования]");
            }
            s = va_arg(args, wchar_t*);
        }
        va_end(args);
        *log.stream << result << std::endl;
        log.stream->flush();
    }

    void WriteLog(LOG log)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        time_t now = time(nullptr);
        struct tm timeinfo;
        localtime_s(&timeinfo, &now);
        char datebuf[80];
        strftime(datebuf, sizeof(datebuf), "%d.%m.%Y %H:%M:%S", &timeinfo);

        *log.stream << "---- Протокол работы транслятора ----" << std::endl;
        *log.stream << "Дата и время создания: " << datebuf << std::endl;
        *log.stream << std::endl;
        log.stream->flush();
    }

    void WriteParm(LOG log, Parm::PARM parm)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        char in_buf[1024];
        char out_buf[1024];
        char log_buf[1024];
        size_t conv = 0;

        if (wcstombs_s(&conv, in_buf, sizeof(in_buf), parm.in, _TRUNCATE) != 0)
            strcpy_s(in_buf, "[ошибка преобразования]");

        if (wcstombs_s(&conv, out_buf, sizeof(out_buf), parm.out, _TRUNCATE) != 0)
            strcpy_s(out_buf, "[ошибка преобразования]");

        if (wcstombs_s(&conv, log_buf, sizeof(log_buf), parm.log, _TRUNCATE) != 0)
            strcpy_s(log_buf, "[ошибка преобразования]");

        *log.stream << "---- Входные параметры ----" << std::endl;
        *log.stream << "-in:  " << in_buf << std::endl;
        *log.stream << "-out: " << out_buf << std::endl;
        *log.stream << "-log: " << log_buf << std::endl;
        *log.stream << std::endl;
        log.stream->flush();
    }

    void WriteIn(LOG log, In::IN in)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        *log.stream << "---- Содержимое входного файла ----" << std::endl;
        if (in.text != nullptr && strlen(in.text) > 0)
        {
            // Читаем массив посимвольно: если видим '|', выводим перенос строки
            for (int i = 0; in.text[i] != '\0'; i++)
            {
                if (in.text[i] == '\n')
                    *log.stream << std::endl;
                else
                    *log.stream << in.text[i];
            }
            *log.stream << std::endl;
        }
        else
        {
            *log.stream << "[Файл пуст или ошибка чтения]" << std::endl;
        }

        char buf[128];
        *log.stream << "---- Результаты ввода исходного кода ----" << std::endl;

        sprintf_s(buf, "%-28s%d", "Количество строк:", in.lines);
        *log.stream << buf << std::endl;

        sprintf_s(buf, "%-28s%d", "Количество символов:", in.size + in.ignor);
        *log.stream << buf << std::endl;

        sprintf_s(buf, "%-28s%d", "Количество пропущенных:", in.ignor);
        *log.stream << buf << std::endl;

        *log.stream << std::endl;
        log.stream->flush();
    }

    void WriteLexTable(LOG log, LT::LexTable& lextable)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        *log.stream << "---- Лексический анализ ----" << std::endl;
        *log.stream << "    Таблица лексем     " << std::endl;

        if (lextable.size == 0)
        {
            log.stream->flush();
            return;
        }

        int currentLine = -1;
        for (int i = 0; i < lextable.size; ++i)
        {
            if (lextable.table[i].sn != currentLine)
            {
                if (currentLine != -1) *log.stream << std::endl;
                currentLine = lextable.table[i].sn;

                char num[8];
                sprintf_s(num, "%02d ", currentLine);
                *log.stream << num;
            }
            *log.stream << lextable.table[i].lexema[0];
        }
        *log.stream << std::endl << std::endl;
        log.stream->flush();
    }

    void WriteIdTable(LOG log, IT::IdTable& idtable)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        *log.stream << "    Таблица идентификаторов    " << std::endl;

        char header[256];
        sprintf_s(header, " %-3s %-16s| %-11s| %-4s| %s", "№", "Имя", "Тип данных", "Вид", "Значение");
        *log.stream << header << std::endl;

        int outIdx = 0;
        for (int i = 0; i < idtable.size; ++i)
        {
            IT::Entry& e = idtable.table[i];

            const char* dataStr;
            switch (e.iddatatype)
            {
            case IT::INT: dataStr = "integer"; break;
            case IT::STR: dataStr = "string";  break;
            case IT::VOID_TYPE: dataStr = "void"; break;
            default:      dataStr = "?";       break;
            }

            const char* kindStr;
            switch (e.idtype)
            {
            case IT::V: kindStr = "V"; break;
            case IT::F: kindStr = "F"; break;
            case IT::P: kindStr = "P"; break;
            case IT::L: kindStr = "L"; break;
            default:    kindStr = "?"; break;
            }

            char valbuf[TI_STR_MAXSIZE + 1];
            const char* valueStr;

            // Если это функция или параметр - значение не выводится
            if (e.idtype == IT::F || e.idtype == IT::P)
            {
                valueStr = "-";
            }
            else if (e.iddatatype == IT::INT)
            {
                sprintf_s(valbuf, "%d", e.value.vint);
                valueStr = valbuf;
            }
            else
            {
                if (e.value.vstr.len > 0)
                {
                    valueStr = e.value.vstr.str;
                }
                else
                {
                    valueStr = "-";
                }
            }

            *log.stream << ' ' << std::left
                << std::setw(3) << outIdx << ' '
                << std::setw(16) << e.id << "| "
                << std::setw(11) << dataStr << "| "
                << std::setw(4) << kindStr << "| "
                << valueStr << '\n';
            outIdx++;
        }

        *log.stream << std::endl;
        log.stream->flush();
    }

    void WriteError(LOG log, Error::ERROR err)
    {
        if (!log.isOpen || !log.stream || !log.stream->is_open()) return;

        *log.stream << "Ошибка " << err.id << ": " << err.message << std::endl;
        if (err.inext.line != -1)
        {
            *log.stream << "  строка " << err.inext.line
                << ", позиция " << err.inext.col << std::endl;
        }
        log.stream->flush();
    }

    void Close(LOG log)
    {
        if (log.isOpen && log.stream)
        {
            if (log.stream->is_open())
            {
                log.stream->flush();
                log.stream->close();
            }
            delete log.stream;
            log.stream = nullptr;
            log.isOpen = false;
        }
    }
}