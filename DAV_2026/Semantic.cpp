#include "stdafx.h"
#include "Semantic.h"
#include "Error.h"

namespace Semantic
{
    using Type = IT::IDDATATYPE;

    // Переменная или параметр, объявленные в активной области.
    struct Binding
    {
        int id;
        int depth;
        Type type;
    };

    // Один операнд в стеке типов ПОЛИЗ.
    struct Value
    {
        Type type;
        bool writable;  // true для переменной или параметра
        bool zeroLiteral;
    };

    struct Label
    {
        int value;
        int depth;
    };

    struct Work
    {
        const LT::LexTable& lt;
        const IT::IdTable& it;

        // По индексу функции в IT храним позицию начала заголовка + 1.
        // Ноль означает, что определения функции нет.
        int header[TI_MAXSIZE];
        bool everDeclared[TI_MAXSIZE];

        Binding vars[LT_MAXSIZE];
        Value stack[LT_MAXSIZE];
        Label labels[LT_MAXSIZE];

        int used;
        int depth;
        int labelCount;
        Type result;
    };

    static char token(const Work& w, int p)
    {
        if (p < 0 || p >= w.lt.size)
            return '\0';

        return w.lt.table[p].lexema[0];
    }

    [[noreturn]] static void fail(const Work& w, int code, int p)
    {
        if (p >= 0 && p < w.lt.size)
        {
            const LT::Entry& entry = w.lt.table[p];
            throw Error::geterrorin(code, entry.sn, entry.col);
        }

        throw Error::geterror(code);
    }

    static int idAt(const Work& w, int p)
    {
        int id = w.lt.table[p].idxTI;

        if (id < 0 || id >= w.it.size)
            fail(w, 1, p);

        return id;
    }

    static bool isStdLib(const char* name)
    {
        return std::strcmp(name, "stringlen") == 0 ||
            std::strcmp(name, "stringcopy") == 0;
    }

    static Type typeAt(const Work& w, int p)
    {
        char mark = w.lt.table[p].op;

        if (mark == 'I') return IT::INT;
        if (mark == 'S') return IT::STR;
        if (mark == 'V') return IT::VOID_TYPE;

        fail(w, 1, p);
    }

    static void declare(Work& w, int p, Type type)
    {
        int id = idAt(w, p);
        const char* name = w.it.table[id].id;

        if (isStdLib(w.it.table[id].id))
            fail(w, 316, p);

        for (int f = 0; f < w.it.size; ++f)
        {
            if (w.header[f] != 0 && std::strcmp(w.it.table[f].id, name) == 0)
                fail(w, 303, p);
        }

        for (int i = w.used - 1;
            i >= 0 && w.vars[i].depth == w.depth;
            --i)
        {
            if (w.vars[i].id == id)
                fail(w, 303, p);
        }

        w.everDeclared[id] = true;
        w.vars[w.used++] = { id, w.depth, type };
    }

    static Type variable(const Work& w, int p)
    {
        int id = idAt(w, p);

        for (int i = w.used - 1; i >= 0; --i)
        {
            if (w.vars[i].id == id)
                return w.vars[i].type;
        }

        if (w.everDeclared[id])
            fail(w, 318, p);

        fail(w, 325, p);
    }

    // Первый проход: находим main и определения всех функций.
    static void headers(Work& w)
    {
        for (int p = 0; p < w.lt.size; ++p)
        {
            if (token(w, p) != 't' || token(w, p + 1) != LEX_FUNCTION)
                continue;

            int id = idAt(w, p + 2);
            const char* name = w.it.table[id].id;

            if (isStdLib(name))
                fail(w, 316, p + 2);

            if (w.header[id] != 0)
                fail(w, 303, p + 2);

            w.header[id] = p + 1;
        }
    }

    // Проверяет вызов и возвращает тип результата функции.
    static Type call(Work& w, int p, const Value* args, int count)
    {
        int id = idAt(w, p);
        const char* name = w.it.table[id].id;

        bool len = std::strcmp(name, "stringlen") == 0;
        bool copy = std::strcmp(name, "stringcopy") == 0;

        if (len || copy)
        {
            int expected = len ? 1 : 2;

            if (count != expected)
                fail(w, 307, p);

            for (int i = 0; i < count; ++i)
            {
                if (args[i].type != IT::STR)
                    fail(w, 308, p);
            }

            // Первый аргумент stringcopy принимает результат копирования.
            if (copy && !args[0].writable)
                fail(w, 324, p);

            return len ? IT::INT : IT::VOID_TYPE;
        }

        if (w.header[id] == 0)
            fail(w, 317, p);

        int h = w.header[id] - 1;

        // Заголовок: t f i ( t i , t i ... )
        int q = h + 4;
        int expected = 0;

        while (token(w, q) == 't')
        {
            ++expected;
            q += 2;

            if (token(w, q) != LEX_COMMA)
                break;

            ++q;
        }

        if (count != expected)
            fail(w, 307, p);

        for (int i = 0; i < count; ++i)
        {
            int parameterType = h + 4 + 3 * i;

            if (args[i].type != typeAt(w, parameterType))
                fail(w, 308, p);
        }

        return typeAt(w, h);
    }

    // Читает одно выражение в ПОЛИЗ.
    // Для обычной инструкции end == ';', для switch end == ')'.
    // После выхода p указывает за завершающий разделитель.
    static Type eval(Work& w, int& p, char end, bool standaloneCall = false)
    {
        int top = 0;

        while (p < w.lt.size && token(w, p) != end)
        {
            int i = p++;

            switch (token(w, i))
            {
            case LEX_FILLER:
                break;

            case LEX_ID:
                w.stack[top++] = { variable(w, i), true, false };
                break;

            case LEX_LITERAL:
            {
                const IT::Entry& lit = w.it.table[idAt(w, i)];
                bool isZero = (lit.iddatatype == IT::INT && lit.value.vint == 0);
                w.stack[top++] = { lit.iddatatype, false, isZero };
                break;
            }

            case LEX_AT:
            {
                char marker = token(w, p);
                int count;

                if (marker >= '0' && marker <= '9')
                    count = marker - '0';
                else if (marker == 'n')
                    count = w.lt.table[p].idxTI;
                else
                    fail(w, 1, i);

                ++p;

                if (count < 0 || count > top)
                    fail(w, 1, i);

                top -= count;
                Type result = call(w, i, w.stack + top, count);

                if (result == IT::VOID_TYPE && !standaloneCall)
                    fail(w, 311, i);

                w.stack[top++] = { result, false, false };
                break;
            }

            case LEX_OPERATOR:
            {
                char op = w.lt.table[i].op;

                if (op == OP_NEG)
                {
                    if (top < 1)
                        fail(w, 1, i);

                    Type operand = w.stack[top - 1].type;
                    if (operand == IT::STR)
                        fail(w, 319, i);
                    if (operand != IT::INT)
                        fail(w, 305, i);

                    w.stack[top - 1] = { IT::INT, false, false };
                    break;
                }

                if (top < 2)
                    fail(w, 1, i);

                Value rightVal = w.stack[--top];
                Type right = rightVal.type;
                Type left = w.stack[top - 1].type;

                bool isArith = (op == '+' || op == '-' || op == '*' || op == '/');
                bool isEquality = (op == OP_EQ || op == OP_NE);

                if (isArith)
                {
                    if (left == IT::STR && right == IT::STR)
                        fail(w, 319, i);

                    if (left != right || left != IT::INT)
                        fail(w, 305, i);

                    if (op == '/' && rightVal.zeroLiteral)
                        fail(w, 313, i);
                }
                else if (isEquality)
                {
                    if (left == IT::VOID_TYPE || right == IT::VOID_TYPE || left != right)
                        fail(w, 320, i);
                }
                else
                {
                    if (left == IT::STR && right == IT::STR)
                        fail(w, 321, i);

                    if (left != right || left != IT::INT)
                        fail(w, 320, i);
                }

                // В DAV-2026 результат арифметики и сравнений — integer.
                w.stack[top - 1] = { IT::INT, false, false };
                break;
            }

            default:
                fail(w, 1, i);
            }
        }

        if (top != 1 || token(w, p) != end)
            fail(w, 1, p);

        ++p;
        return w.stack[0].type;
    }

    void check(const LT::LexTable& lt, const IT::IdTable& it)
    {
        std::unique_ptr<Work> wp(new Work{ lt, it, {}, {}, {}, {}, {}, 0, 0, 0, IT::INT });
        Work& w = *wp;
        headers(w);

        bool checkingMain = false;
        bool guaranteedReturn = false;
        int outerSwitchDepth = -1;
        bool mainEndsWithReturn = false;

        int p = 0;

        while (p < lt.size)
        {
            int i = p;
            char t = token(w, p);

            // Начало main или пользовательской функции.
            if (t == LEX_MAIN || (t == 't' && token(w, p + 1) == LEX_FUNCTION))
            {
                w.depth = 1;
                w.result = IT::INT;

                checkingMain = (t == LEX_MAIN);
                guaranteedReturn = false;
                outerSwitchDepth = -1;
                mainEndsWithReturn = false;

                if (t == LEX_MAIN)
                {
                    ++p;
                }
                else
                {
                    w.result = typeAt(w, p);
                    p += 4; // t f i (

                    while (token(w, p) == 't')
                    {
                        Type paramType = typeAt(w, p);
                        if (paramType == IT::VOID_TYPE)
                            fail(w, 323, p);

                        declare(w, p + 1, paramType);
                        p += 2;

                        if (token(w, p) != LEX_COMMA)
                            break;

                        ++p;
                    }

                    ++p; // )
                }

                if (token(w, p) != LEX_LEFTBRACE)
                    fail(w, 1, p);

                ++p;
            }
            else if (t == LEX_LEFTBRACE)
            {
                ++w.depth;
                ++p;
            }
            else if (t == LEX_BRACELET)
            {
                if (w.depth == 1)
                {
                    if (checkingMain && !mainEndsWithReturn)
                        fail(w, 315, p);

                    if (!checkingMain && w.result != IT::VOID_TYPE && !guaranteedReturn)
                        fail(w, 314, p);
                }

                if (w.depth == outerSwitchDepth)
                    outerSwitchDepth = -1;

                while (w.used > 0 &&
                    w.vars[w.used - 1].depth == w.depth)
                {
                    --w.used;
                }

                while (w.labelCount > 0 &&
                    w.labels[w.labelCount - 1].depth == w.depth)
                {
                    --w.labelCount;
                }

                --w.depth;
                ++p;
            }
            else if (t == 't')
            {
                Type type = typeAt(w, p);
                if (type == IT::VOID_TYPE)
                    fail(w, 323, p);

                declare(w, p + 1, type);
                p += 2;

                if (token(w, p) == '=')
                {
                    ++p;

                    if (eval(w, p, LEX_SEMICOLON) != type)
                        fail(w, 304, i);
                }
            }
            else if (t == LEX_ID && token(w, p + 1) == '=')
            {
                Type target = variable(w, p);
                p += 2;

                if (eval(w, p, LEX_SEMICOLON) != target)
                    fail(w, 304, i);
            }
            else if (t == LEX_INPUT)
            {
                variable(w, p + 1);
                p += 2;
            }
            else if (t == LEX_OUTPUT || t == LEX_RETURN)
            {
                ++p;

                if (t == LEX_RETURN)
                {
                    if (token(w, p) == LEX_SEMICOLON)
                    {
                        if (w.result != IT::VOID_TYPE)
                            fail(w, 309, i);

                        ++p;
                        continue;
                    }

                    if (w.result == IT::VOID_TYPE)
                        fail(w, 322, i);
                }

                Type type = eval(w, p, LEX_SEMICOLON);

                if (t == LEX_OUTPUT)
                {
                    if (type == IT::VOID_TYPE)
                        fail(w, 311, i);
                }
                else
                {
                    if (type != w.result)
                        fail(w, 309, i);

                    if (outerSwitchDepth == -1)
                        guaranteedReturn = true;

                    if (checkingMain && w.depth == 1)
                    {
                        int next = p;

                        while (token(w, next) == LEX_FILLER)
                            ++next;

                        mainEndsWithReturn = (token(w, next) == LEX_BRACELET);
                    }
                }
            }
            else if (t == LEX_SWITCH)
            {
                p += 2; // пропускаем switch и (

                if (eval(w, p, LEX_RIGHTHESIS) != IT::INT)
                    fail(w, 306, i);

                if (outerSwitchDepth == -1)
                    outerSwitchDepth = w.depth + 1;
}
            else if (t == LEX_CASE)
            {
                bool negative = (token(w, p + 1) == LEX_MINUS);
                int litPos = negative ? p + 2 : p + 1;
                const IT::Entry& label = it.table[idAt(w, litPos)];

                if (label.iddatatype != IT::INT)
                    fail(w, 312, litPos);

                int value = negative ? -label.value.vint : label.value.vint;

                for (int j = w.labelCount - 1;
                    j >= 0 && w.labels[j].depth == w.depth;
                    --j)
                {
                    if (w.labels[j].value == value)
                        fail(w, 310, litPos);
                }

                w.labels[w.labelCount++] = { value, w.depth };
                p = litPos + 2; // пропускаем литерал и ':'
                }
            else if (t == LEX_SEMICOLON || t == LEX_FILLER)
            {
                ++p;
            }
            else
            {
                // Отдельный вызов, например stringcopy(copy, source);
                eval(w, p, LEX_SEMICOLON, true);
            }
        }
    }
}