#include "stdafx.h"
#include "Lexer.h"
#include "FST.h"
#include "Error.h"

namespace Lexer
{
#define LOWER_TO(to) \
    FST::RELATION('a', (to)), FST::RELATION('b', (to)), \
    FST::RELATION('c', (to)), FST::RELATION('d', (to)), \
    FST::RELATION('e', (to)), FST::RELATION('f', (to)), \
    FST::RELATION('g', (to)), FST::RELATION('h', (to)), \
    FST::RELATION('i', (to)), FST::RELATION('j', (to)), \
    FST::RELATION('k', (to)), FST::RELATION('l', (to)), \
    FST::RELATION('m', (to)), FST::RELATION('n', (to)), \
    FST::RELATION('o', (to)), FST::RELATION('p', (to)), \
    FST::RELATION('q', (to)), FST::RELATION('r', (to)), \
    FST::RELATION('s', (to)), FST::RELATION('t', (to)), \
    FST::RELATION('u', (to)), FST::RELATION('v', (to)), \
    FST::RELATION('w', (to)), FST::RELATION('x', (to)), \
    FST::RELATION('y', (to)), FST::RELATION('z', (to))
#define DIGIT_TO(to) \
    FST::RELATION('0', (to)), FST::RELATION('1', (to)), \
    FST::RELATION('2', (to)), FST::RELATION('3', (to)), \
    FST::RELATION('4', (to)), FST::RELATION('5', (to)), \
    FST::RELATION('6', (to)), FST::RELATION('7', (to)), \
    FST::RELATION('8', (to)), FST::RELATION('9', (to))

#define LOWER_NODE(to) FST::NODE(26, LOWER_TO(to))
#define DIGIT_NODE(to) FST::NODE(10, DIGIT_TO(to))
#define EXACT_NODE(i) FST::NODE(1, FST::RELATION(pattern[i], (i) + 1))

    static bool isLatinLetter(char c)
    {
        return (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z');
    }

    static bool isDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    static bool verifyIdentifierFST(const char* s, int len)
    {
        if (len < 1 || len >= ID_MAXSIZE)
            return false;

        char word[ID_MAXSIZE] = {};

        for (int i = 0; i < len; ++i)
        {
            char c = s[i];

            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c - 'A' + 'a');

            word[i] = c;
        }

        FST::FST fst(word, 2,
            FST::NODE(26, LOWER_TO(1)),
            FST::NODE(36, LOWER_TO(1), DIGIT_TO(1))
        );

        return FST::execute(fst);
    }

    static bool verifyDigitsFST(char* digits, int base)
    {
        if (base == 2)
        {
            FST::FST fst(digits, 2,
                FST::NODE(2,
                    FST::RELATION('0', 1),
                    FST::RELATION('1', 1)),
                FST::NODE(2,
                    FST::RELATION('0', 1),
                    FST::RELATION('1', 1))
            );

            return FST::execute(fst);
        }

        FST::FST fst(digits, 2,
            DIGIT_NODE(1),
            DIGIT_NODE(1)
        );

        return FST::execute(fst);
    }

    // Проверка точного совпадения с ключевым словом
    static bool verifyExactFST(const char* s, const char* pattern)
    {
        int len = (int)strlen(pattern);

        switch (len)
        {
        case 4:
        {
            FST::FST f((char*)s, 5,
                EXACT_NODE(0), EXACT_NODE(1),
                EXACT_NODE(2), EXACT_NODE(3), FST::NODE());
            return FST::execute(f);
        }
        case 5:
        {
            FST::FST f((char*)s, 6,
                EXACT_NODE(0), EXACT_NODE(1),
                EXACT_NODE(2), EXACT_NODE(3),
                EXACT_NODE(4), FST::NODE());
            return FST::execute(f);
        }
        case 6:
        {
            FST::FST f((char*)s, 7,
                EXACT_NODE(0), EXACT_NODE(1),
                EXACT_NODE(2), EXACT_NODE(3),
                EXACT_NODE(4), EXACT_NODE(5), FST::NODE());
            return FST::execute(f);
        }
        case 7:
        {
            FST::FST f((char*)s, 8,
                EXACT_NODE(0), EXACT_NODE(1),
                EXACT_NODE(2), EXACT_NODE(3),
                EXACT_NODE(4), EXACT_NODE(5),
                EXACT_NODE(6), FST::NODE());
            return FST::execute(f);
        }
        case 8:
        {
            FST::FST f((char*)s, 9,
                EXACT_NODE(0), EXACT_NODE(1),
                EXACT_NODE(2), EXACT_NODE(3),
                EXACT_NODE(4), EXACT_NODE(5),
                EXACT_NODE(6), EXACT_NODE(7), FST::NODE());
            return FST::execute(f);
        }
        }

        return false;
    }

    static const char KW_INTEGER = 'I';
    static const char KW_STRING = 'S';
    static const char KW_VOID = 'V';

    static char getKeywordCode(const char* word)
    {
        struct Keyword
        {
            const char* name;
            char code;
            int len;
        };

        static const Keyword keywords[] =
        {
            {"integer", KW_INTEGER, 7},
            {"string",  KW_STRING,  6},
            {"void",    KW_VOID,    4},
            {"main",    LEX_MAIN,   4},
            {"input",   LEX_INPUT,  5},
            {"output",  LEX_OUTPUT, 6},
            {"switch",  LEX_SWITCH, 6},
            {"function",LEX_FUNCTION,8},
            {"return",  LEX_RETURN, 6},
            {"case",    LEX_CASE,   4}
        };

        int len = (int)strlen(word);

        for (int i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++)
        {
            if (len == keywords[i].len &&
                verifyExactFST(word, keywords[i].name))
            {
                return keywords[i].code;
            }
        }

        return 0;
    }

    // Проверка строки, заключённой в одинарные кавычки

    static bool verifyStringFST(const char* s)
    {
        FST::FST fst((char*)s, 3,
            FST::NODE(1, FST::RELATION('"', 1)),
            FST::NODE(2,
                FST::RELATION('\1', 1),
                FST::RELATION('"', 2)),
            FST::NODE()
        );

        return FST::execute(fst);
    }


    // Проверка одного символа: оператор или разделитель
    static bool verifySingleFST(const char* s, char c)
    {
        FST::FST f((char*)s, 2,
            FST::NODE(1, FST::RELATION(c, 1)),
            FST::NODE());

        return FST::execute(f);
    }

#undef LOWER_TO
#undef DIGIT_TO
#undef LOWER_NODE
#undef DIGIT_NODE
#undef EXACT_NODE

    static int findNamedEntry(const IT::IdTable& it, const char* name, int owner)
    {
        for (int i = 0; i < it.size; ++i)
        {
            const IT::Entry& e = it.table[i];

            if (e.idtype != IT::L &&
                e.owner == owner &&
                strcmp(e.id, name) == 0)
            {
                return i;
            }
        }

        return TI_NULLIDX;
    }

    void lexicalAnalysis(const In::IN& in, LT::LexTable& lt, IT::IdTable& it)
    {
        int pos = 0;
        IT::IDDATATYPE currentType = IT::INT;
        int owner = IT::MAIN_OWNER;
        int braceDepth = 0;
        bool nextIsFunctionName = false;
        bool waitingForParamList = false;
        bool inParamList = false;

        while (in.text[pos] != '\0')
        {
            char c = in.text[pos];

            if (c == ' ' || c == '\t' || c == '\n')
            {
                ++pos;
                continue;
            }

            const int line = in.srcLine ? in.srcLine[pos] : 1;
            const int col = in.srcCol ? in.srcCol[pos] : 1;

            LT::Entry le = {};
            le.sn = line;
            le.col = col;
            le.idxTI = LT_TI_NULLIDX;

            // 1. Строковый литерал: "Enter text:"
            if (c == '"')
            {
                int startCol = col;
                int quotePos = pos;
                ++pos;

                int contentPos = pos;

                while (in.text[pos] != '"' &&
                    in.text[pos] != '\0' &&
                    in.text[pos] != '\n')
                {
                    ++pos;
                }

                if (in.text[pos] != '"')
                    throw Error::geterrorin(124, line, startCol);

                int len = pos - contentPos;

                if (len > TI_STR_MAXSIZE)
                    throw Error::geterrorin(127, line, startCol);

                // Автомату передаём строку вместе с обеими кавычками.
                char token[TI_STR_MAXSIZE + 3] = {};
                memcpy(token, in.text + quotePos, len + 2);

                if (!verifyStringFST(token))
                    throw Error::geterrorin(124, line, startCol);

                IT::Entry ie = {};
                ie.idxfirstLE = lt.size;
                ie.iddatatype = IT::STR;
                ie.idtype = IT::L;
                strcpy_s(ie.id, "LSTR");

                // В ТИ сохраняем только содержимое между кавычками.
                ie.value.vstr.len = static_cast<unsigned short>(len);
                memcpy(ie.value.vstr.str, in.text + contentPos, len);
                ie.value.vstr.str[len] = '\0';

                le.lexema[0] = LEX_LITERAL;
                le.idxTI = it.size;
                IT::Add(it, ie);
                LT::Add(lt, le);

                ++pos;
                continue;
            }
            

            // 2. Целочисленный литерал: 5, 0b101, 0b10
            // 2. Целочисленный литерал: 5, 0b101, 0b10
            if (isDigit(c))
            {
                int startCol = col;
                int base = 10;
                bool hasBasePrefix = false;

                if (c == '0' && isLatinLetter(in.text[pos + 1]))
                {
                    char p = in.text[pos + 1];

                    if (p == 'b')
                    {
                        base = 2;
                        hasBasePrefix = true;
                        pos += 2;
                    }
                    else if (p == 'B' || p == 'x' || p == 'X' || p == 'o' || p == 'O')
                    {
                        throw Error::geterrorin(129, line, startCol);
                    }
                }

                int digitStart = pos;

                // Захватываем целиком и ошибочные записи вроде 0b102 или 12abc.
                while (isDigit(in.text[pos]) || isLatinLetter(in.text[pos]))
                {
                    ++pos;
                }

                if (digitStart == pos)
                    throw Error::geterrorin(129, line, startCol);

                // Проверяем корректность символов числа раньше проверки переполнения.
                for (int i = digitStart; i < pos; ++i)
                {
                    char ch = in.text[i];

                    if (hasBasePrefix)
                    {
                        if (!isDigit(ch) || ch - '0' >= base)
                            throw Error::geterrorin(129, line, startCol);
                    }
                    else
                    {
                        if (isLatinLetter(ch))
                            throw Error::geterrorin(130, line, startCol);
                    }
                }

                // Ведущие нули не меняют значение. Оставляем хотя бы одну цифру.
                while (digitStart + 1 < pos && in.text[digitStart] == '0')
                    ++digitStart;

                int len = pos - digitStart;
                int maxDigits = (base == 2) ? 31 : 10;

                if (len > maxDigits)
                    throw Error::geterrorin(126, line, startCol);

                char digits[32] = {};
                memcpy(digits, in.text + digitStart, len);

                if (!verifyDigitsFST(digits, base))
                    throw Error::geterrorin(hasBasePrefix ? 129 : 120, line, startCol);

                int value = 0;

                for (int i = 0; i < len; ++i)
                {
                    int digit = digits[i] - '0';

                    if (value > (2147483647 - digit) / base)
                        throw Error::geterrorin(126, line, startCol);

                    value = value * base + digit;
                }

                IT::Entry ie = {};
                ie.idxfirstLE = lt.size;
                ie.iddatatype = IT::INT;
                ie.idtype = IT::L;
                ie.value.vint = value;
                strcpy_s(ie.id, "LINT");

                le.lexema[0] = LEX_LITERAL;
                le.idxTI = it.size;
                IT::Add(it, ie);
                LT::Add(lt, le);
                continue;
            }

            // 3. Ключевое слово или идентификатор
            if (isLatinLetter(c))
            {
                int startPos = pos;
                int startCol = col;

                while (isLatinLetter(in.text[pos]) || isDigit(in.text[pos]))
                {
                    ++pos;
                }

                int len = pos - startPos;

                if (len >= ID_MAXSIZE)
                    throw Error::geterrorin(121, line, startCol);

                char buf[ID_MAXSIZE] = {};
                memcpy(buf, in.text + startPos, len);

                char kw = getKeywordCode(buf);

                if (kw != 0)
                {
                    if (lt.size > 0)
                    {
                        const LT::Entry& prev = lt.table[lt.size - 1];
                        char prevLex = prev.lexema[0];

                        bool afterType = (prevLex == LEX_INTEGER && kw != LEX_FUNCTION);
                        bool afterFunc = (prevLex == LEX_FUNCTION);
                        bool afterInput = (prevLex == LEX_INPUT);

                        if (prev.sn == line && (afterType || afterFunc || afterInput))
                            throw Error::geterrorin(122, line, startCol);
                    }

                    // Присваивание ключевому слову: например, switch = 5;
                    int look = pos;
                    while (in.text[look] == ' ' || in.text[look] == '\t')
                        ++look;

                    if (in.text[look] == '=' && in.text[look + 1] != '=')
                        throw Error::geterrorin(122, line, startCol);
                    if (kw == KW_INTEGER)
                    {
                        currentType = IT::INT;
                        le.lexema[0] = LEX_INTEGER;
                        le.op = 'I';
                    }
                    else if (kw == KW_STRING)
                    {
                        currentType = IT::STR;
                        le.lexema[0] = LEX_STRING;
                        le.op = 'S';
                    }
                    else if (kw == KW_VOID)
                    {
                        currentType = IT::VOID_TYPE;
                        le.lexema[0] = LEX_VOID; // 't'
                        le.op = 'V';
                    }
                    else if (kw == LEX_FUNCTION)
                    {
                        le.lexema[0] = LEX_FUNCTION;
                        nextIsFunctionName = true;
                    }
                    else if (kw == LEX_MAIN)
                    {
                        le.lexema[0] = LEX_MAIN;
                        owner = IT::MAIN_OWNER;
                    }
                    else
                    {
                        le.lexema[0] = kw;
                    }

                    LT::Add(lt, le);
                    continue;
                }

                // Здесь имя проходит через наш конечный автомат.
                if (!verifyIdentifierFST(buf, len))
                    throw Error::geterrorin(120, line, startCol);

                bool declaringFunction = nextIsFunctionName;
                bool isStringLen = strcmp(buf, "stringlen") == 0;
                bool isStringCopy = strcmp(buf, "stringcopy") == 0;

                // После имени вызова идёт '('. Между ними возможны пробелы.
                int look = pos;
                while (in.text[look] == ' ' || in.text[look] == '\t' ||
                    in.text[look] == '\n')
                {
                    ++look;
                }

                bool isCall = in.text[look] == LEX_LEFTHESIS;
                bool isFunction = declaringFunction || isCall;
                int entryOwner = isFunction ? IT::GLOBAL_OWNER : owner;

                int idx = findNamedEntry(it, buf, entryOwner);

                if (idx == TI_NULLIDX)
                {
                    IT::Entry ie = {};
                    ie.idxfirstLE = lt.size;
                    ie.owner = entryOwner;
                    strcpy_s(ie.id, buf);

                    if (isFunction)
                    {
                        ie.idtype = IT::F;
                        ie.iddatatype = currentType;

                        if (isStringLen)
                            ie.iddatatype = IT::INT;
                        else if (isStringCopy)
                            ie.iddatatype = IT::VOID_TYPE;
                    }
                    else
                    {
                        ie.idtype = inParamList ? IT::P : IT::V;
                        ie.iddatatype = currentType;
                    }

                    idx = it.size;
                    IT::Add(it, ie);
                }

                if (declaringFunction)
                {
                    it.table[idx].idtype = IT::F;
                    it.table[idx].iddatatype = currentType;
                    owner = idx;
                    nextIsFunctionName = false;
                    waitingForParamList = true;
                }

                le.lexema[0] = LEX_ID;
                le.idxTI = idx;
                LT::Add(lt, le);
                continue;
            }

            // 4. Составные операции: ==, !=, <=, >=
            if (strchr("=!<>", c) && in.text[pos + 1] == '=')
            {
                le.lexema[0] = LEX_OPERATOR;

                switch (c)
                {
                case '=': le.op = OP_EQ; break;
                case '!': le.op = OP_NE; break;
                case '<': le.op = OP_LE; break;
                case '>': le.op = OP_GE; break;
                }

                LT::Add(lt, le);
                pos += 2;
                continue;
            }

            // 5. Одиночные операции и разделители
            if (strchr(";,{}():=+-*/<>", c))
            {
                char symbol[2] = { c, '\0' };

                if (!verifySingleFST(symbol, c))
                    throw Error::geterrorin(123, line, col);

                if (strchr("+-*/<>", c))
                {
                    if (c == LEX_MINUS)
                    {
                        le.lexema[0] = LEX_MINUS;
                        le.op = LEX_MINUS;
                    }
                    else if (strchr("+*/<>", c))
                    {
                        le.lexema[0] = LEX_OPERATOR;
                        le.op = c;
                    }
                    else
                    {
                        le.lexema[0] = c;
                    }
                }
                else
                {
                    le.lexema[0] = c;
                }

                if (c == LEX_LEFTHESIS && waitingForParamList)
                {
                    inParamList = true;
                    waitingForParamList = false;
                }
                else if (c == LEX_RIGHTHESIS && inParamList)
                {
                    inParamList = false;
                }
                else if (c == LEX_LEFTBRACE)
                {
                    ++braceDepth;
                }
                else if (c == LEX_BRACELET)
                {
                    --braceDepth;

                    if (braceDepth == 0)
                        owner = IT::MAIN_OWNER;
                }

                LT::Add(lt, le);
                ++pos;
                continue;
            }

            throw Error::geterrorin(123, line, col);
        }
    }
}