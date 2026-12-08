#include "stdafx.h"
#include "Gen.h"
#include "Error.h"

namespace Gen
{
    using Type = IT::IDDATATYPE;

    struct Slot
    {
        int id;
        int offset;
        Type type;
    };

    struct State
    {
        const LT::LexTable& lt;
        const IT::IdTable& it;
        std::ostream& out;

        Slot slots[LT_MAXSIZE];
        Type types[LT_MAXSIZE];
        Type funcTypes[TI_MAXSIZE];

        int p;       // текущая позиция в LT
        int used;    // количество доступных переменных и параметров
        int bytes;   // количество занятых байтов ниже EBP
        int label;   // номер метки для switch
        Type result; // возвращаемый тип текущей функции

        std::string returnLabel;
    };

    static char tok(const State& g, int delta = 0)
    {
        int i = g.p + delta;

        if (i >= g.lt.size)
            return '\0';

        return g.lt.table[i].lexema[0];
    }

    static void take(State& g, char expected)
    {
        if (tok(g) != expected)
            throw Error::geterror(1);

        ++g.p;
    }

    static Slot find(const State& g, int id)
    {
        for (int i = g.used - 1; i >= 0; --i)
        {
            if (g.slots[i].id == id)
                return g.slots[i];
        }

        throw Error::geterror(1);
    }

    // Примеры результата: [ebp-4], [ebp+8].
    static std::string addr(int offset)
    {
        return "[ebp" + std::string(offset < 0 ? "" : "+")
            + std::to_string(offset) + "]";
    }

    static const char* condition(char op)
    {
        switch (op)
        {
        case OP_EQ: return "sete";
        case OP_NE: return "setne";
        case '<':   return "setl";
        case '>':   return "setg";
        case OP_LE: return "setle";
        case OP_GE: return "setge";
        default:    throw Error::geterror(1);
        }
    }

    // Генерация одного выражения из ПОЛИЗ.
    // Результат сгенерированного выражения остаётся в EAX.
    static Type expr(State& g, char end)
    {
        int top = 0;
        auto& o = g.out;

        while (tok(g) && tok(g) != end)
        {
            LT::Entry e = g.lt.table[g.p++];
            int id = e.idxTI;

            switch (e.lexema[0])
            {
            case LEX_FILLER:
                break;

            case LEX_LITERAL:
            {
                const IT::Entry& literal = g.it.table[id];
                g.types[top++] = literal.iddatatype;

                if (literal.iddatatype == IT::INT)
                    o << " push " << literal.value.vint << "\n";
                else
                    o << " push OFFSET str_" << id << "\n";

                break;
            }

            case LEX_ID:
            {
                Slot s = find(g, id);
                g.types[top++] = s.type;

                if (s.type == IT::INT)
                {
                    o << " push DWORD PTR " << addr(s.offset) << "\n";
                }
                else
                {
                    o << " lea eax," << addr(s.offset) << "\n"
                        << " push eax\n";
                }

                break;
            }

            case LEX_AT:
            {
                char marker = tok(g);
                int count = marker == 'n'
                    ? g.lt.table[g.p].idxTI
                    : marker - '0';

                ++g.p;

                if (count < 0 || count > top)
                    throw Error::geterror(1);

                top -= count;

                const char* name = g.it.table[id].id;
                Type result = IT::INT;

                if (strcmp(name, "stringlen") == 0)
                {
                    // Один адрес строки уже находится на вершине стека.
                    o << " call _dav_len@4\n";
                }
                else if (strcmp(name, "stringcopy") == 0)
                {
                    // ПОЛИЗ: dst, src. На вершине лежит src.
                    // Для __stdcall передаём справа налево: src, dst.
                    o << " pop edx\n"
                        " pop eax\n"
                        " push edx\n"
                        " push eax\n"
                        " call _dav_copy@8\n"
                        " xor eax,eax\n";

                    result = IT::VOID_TYPE;
                }
                else
                {
                    o << " call fn_" << id << "\n";

                    if (count > 0)
                        o << " add esp," << 4 * count << "\n";

                    result = g.funcTypes[id];
                }

                o << " push eax\n";
                g.types[top++] = result;
                break;
            }

            case LEX_OPERATOR:
            {
                if (e.op == OP_NEG)
                {
                    if (top < 1)
                        throw Error::geterror(1);

                    g.types[top - 1] = IT::INT;
                    o << " pop eax\n"
                        " neg eax\n"
                        " push eax\n";
                    break;
                }
                if (top < 2)
                    throw Error::geterror(1);

                Type left = g.types[top - 2];
                --top;
                g.types[top - 1] = IT::INT;

                // ECX — правый операнд, EAX — левый.
                o << " pop ecx\n"
                    " pop eax\n";

                switch (e.op)
                {
                case '+':
                    o << " add eax,ecx\n";
                    break;

                case '-':
                    o << " sub eax,ecx\n";
                    break;

                case '*':
                    o << " imul eax,ecx\n";
                    break;

                case '/':
                {
                    int ok = ++g.label;
                    o << " test ecx,ecx\n"
                        << " jnz L_" << ok << "\n"
                        << " call _dav_divzero@0\n"
                        << "L_" << ok << ":\n"
                        << " cdq\n"
                        << " idiv ecx\n";

                    break;
                }

                default:
                    if (left == IT::STR)
                    {
                        o << " push ecx\n"
                            " push eax\n"
                            " call _dav_cmp@8\n"
                            " test eax,eax\n";
                    }
                    else
                    {
                        o << " cmp eax,ecx\n";
                    }

                    o << ' ' << condition(e.op) << " al\n"
                        << " movzx eax,al\n";

                    break;
                }

                o << " push eax\n";
                break;
            }

            default:
                throw Error::geterror(1);
            }
        }

        if (top != 1)
            throw Error::geterror(1);

        take(g, end);
        o << " pop eax\n";

        return g.types[0];
    }

    // Присваивание значения из EAX переменной.
    static void store(State& g, Slot s)
    {
        if (s.type == IT::INT)
        {
            g.out << " mov DWORD PTR " << addr(s.offset) << ",eax\n";
        }
        else
        {
            // EAX содержит адрес строки-источника.
            g.out << " push eax\n"
                << " lea eax," << addr(s.offset) << "\n"
                << " push eax\n"
                " call _dav_copy@8\n";
        }
    }

    static void block(State& g);

    static void selection(State& g)
    {
        take(g, LEX_SWITCH);
        take(g, LEX_LEFTHESIS);
        expr(g, LEX_RIGHTHESIS);

        while (tok(g) == LEX_FILLER)
            ++g.p;

        take(g, LEX_LEFTBRACE);

        int done = ++g.label;

        // Сохраняем вычисленное значение switch на время проверки case.
        g.out << " push eax\n";
        g.bytes += 4;

        while (tok(g) == LEX_CASE)
        {
            take(g, LEX_CASE);

            bool negative = false;
            if (tok(g) == LEX_MINUS)
            {
                negative = true;
                ++g.p;
            }

            int id = g.lt.table[g.p].idxTI;
            take(g, LEX_LITERAL);
            take(g, LEX_COLON);

            int value = g.it.table[id].value.vint;
            if (negative)
                value = -value;

            int next = ++g.label;

            g.out << " cmp DWORD PTR [esp],"
                << value << "\n"
                << " jne L_" << next << "\n";

            block(g);

            g.out << " jmp L_" << done << "\n"
                << "L_" << next << ":\n";
        }

        take(g, LEX_BRACELET);

        g.out << "L_" << done << ":\n"
            << " add esp,4\n";

        g.bytes -= 4;
    }

    static void block(State& g)
    {
        take(g, LEX_LEFTBRACE);

        int oldUsed = g.used;
        int oldBytes = g.bytes;

        while (tok(g) && tok(g) != LEX_BRACELET)
        {
            char t = tok(g);

            if (t == LEX_FILLER || t == LEX_SEMICOLON)
            {
                ++g.p;
                continue;
            }

            if (t == LEX_LEFTBRACE)
            {
                block(g);
                continue;
            }

            if (t == LEX_SWITCH)
            {
                selection(g);
                continue;
            }

            if (t == 't')
            {
                Type type = g.lt.table[g.p++].op == 'I'
                    ? IT::INT
                    : IT::STR;

                int id = g.lt.table[g.p].idxTI;
                take(g, LEX_ID);

                int size = type == IT::INT ? 4 : 256;
                g.bytes += size;

                Slot s{ id, -g.bytes, type };
                g.slots[g.used++] = s;

                g.out << " sub esp," << size << "\n";
                g.out << (type == IT::INT ? " mov DWORD PTR " : " mov BYTE PTR ")
                    << addr(s.offset) << ",0\n";

                if (tok(g) == '=')
                {
                    ++g.p;
                    expr(g, LEX_SEMICOLON);
                    store(g, s);
                }
            }
            else if (t == LEX_ID && tok(g, 1) == '=')
            {
                Slot s = find(g, g.lt.table[g.p].idxTI);
                g.p += 2;

                expr(g, LEX_SEMICOLON);
                store(g, s);
            }
            else if (t == LEX_INPUT)
            {
                ++g.p;
                Slot s = find(g, g.lt.table[g.p].idxTI);

                take(g, LEX_ID);
                take(g, LEX_SEMICOLON);

                if (s.type == IT::INT)
                {
                    g.out << " call _dav_readint@0\n"
                        << " mov DWORD PTR " << addr(s.offset)
                        << ",eax\n";
                }
                else
                {
                    g.out << " lea eax," << addr(s.offset) << "\n"
                        << " push eax\n"
                        " call _dav_readstr@4\n";
                }
            }
            else if (t == LEX_OUTPUT)
            {
                ++g.p;
                Type type = expr(g, LEX_SEMICOLON);

                g.out << " push eax\n call "
                    << (type == IT::INT ? "_dav_putint@4" : "_dav_putstr@4")
                    << "\n";
            }
            else if (t == LEX_RETURN)
            {
                ++g.p;

                if (tok(g) == LEX_SEMICOLON)
                {
                    ++g.p;
                }
                else
                {
                    expr(g, LEX_SEMICOLON);

                    if (g.result == IT::STR)
                    {
                        g.out << " mov ecx,eax\n"
                            << " mov eax,dav_ret_idx\n"
                            << " inc eax\n"
                            << " and eax,7\n"
                            << " mov dav_ret_idx,eax\n"
                            << " shl eax,8\n"
                            << " add eax,OFFSET dav_ret_pool\n"
                            << " push eax\n"
                            << " push ecx\n"
                            << " push eax\n"
                            << " call _dav_copy@8\n"
                            << " pop eax\n";
                    }
                }

                g.out << "    jmp " << g.returnLabel << '\n';
            }
            else
            {
                // Например: stringcopy(copy, source);
                expr(g, LEX_SEMICOLON);
            }
        }

        take(g, LEX_BRACELET);

        if (g.bytes > oldBytes)
            g.out << " add esp," << g.bytes - oldBytes << "\n";

        g.used = oldUsed;
        g.bytes = oldBytes;
    }

    static void routine(State& g)
    {
        g.used = 0;
        g.bytes = 0;

        if (tok(g) == LEX_MAIN)
        {
            ++g.p;
            g.result = IT::INT;
            g.out << "_dav_main@0:\n";
        }
        else
        {
            char retOp = g.lt.table[g.p].op;
            if (retOp != 'I' && retOp != 'S' && retOp != 'V')
                throw Error::geterror(114);

            g.result = (retOp == 'S')
                ? IT::STR
                : (retOp == 'V' ? IT::VOID_TYPE : IT::INT);

            take(g, 't');
            take(g, LEX_FUNCTION);

            g.out << "fn_" << g.lt.table[g.p].idxTI << ":\n";

            take(g, LEX_ID);
            take(g, LEX_LEFTHESIS);

            while (tok(g) == 't')
            {
                char paramOp = g.lt.table[g.p].op;
                if (paramOp != 'I' && paramOp != 'S')
                    throw Error::geterror(114);

                Type paramType = (paramOp == 'I') ? IT::INT : IT::STR;

                ++g.p;
                g.slots[g.used++] = { g.lt.table[g.p].idxTI, 0, paramType };

                take(g, LEX_ID);

                if (tok(g) != LEX_COMMA)
                    break;

                ++g.p;
            }

            take(g, LEX_RIGHTHESIS);

            // Для пользовательских функций DAV аргументы кладутся
            // в порядке ПОЛИЗ. Последний аргумент находится в [ebp+8].
            for (int i = 0; i < g.used; ++i)
                g.slots[i].offset = 8 + 4 * (g.used - 1 - i);
        }

        g.out << "    push ebp\n"
            "    mov ebp, esp\n";

        // Копируем строковые параметры в локальные 256-байтовые буферы на стеке.
        for (int i = 0; i < g.used; ++i)
        {
            if (g.slots[i].type == IT::STR)
            {
                int incomingOffset = g.slots[i].offset;
                g.bytes += 256;
                g.slots[i].offset = -g.bytes;

                g.out << " sub esp,256\n"
                    << " push DWORD PTR " << addr(incomingOffset) << "\n"
                    << " lea eax," << addr(g.slots[i].offset) << "\n"
                    << " push eax\n"
                    << " call _dav_copy@8\n";
            }
        }

        g.returnLabel = "dav_exit_" + std::to_string(g.p);
        block(g);

        g.out << g.returnLabel << ":\n";
        g.out << "    mov esp, ebp\n"
            "    pop ebp\n"
            "    ret\n";
    }

    void write(const wchar_t* path,
        const LT::LexTable& lt,
        const IT::IdTable& it)
    {
        std::ostringstream o;
        o.imbue(std::locale::classic());

        o << ".586\n"
            ".model flat\n"
            "option casemap:none\n"
            "EXTERN _dav_len@4:PROC, _dav_copy@8:PROC, _dav_cmp@8:PROC\n"
            "EXTERN _dav_putint@4:PROC, _dav_putstr@4:PROC\n"
            "EXTERN _dav_readint@0:PROC, _dav_readstr@4:PROC\n"
            "EXTERN _dav_divzero@0:PROC\n"
            "PUBLIC _dav_main@0\n"
            ".data\n"
            "dav_ret_idx DWORD 0\n"
            ".data?\n"
            "dav_ret_pool BYTE 2048 DUP(?)\n"
            ".const\n";

        for (int i = 0; i < it.size; ++i)
        {
            const IT::Entry& e = it.table[i];

            if (e.idtype != IT::L || e.iddatatype != IT::STR)
                continue;

            o << "str_" << i << " BYTE ";

            for (int j = 0; j < e.value.vstr.len; ++j)
            {
                unsigned char c =
                    static_cast<unsigned char>(e.value.vstr.str[j]);

                o << static_cast<unsigned>(c) << ',';
            }

            o << "0\n";
        }

        o << ".code\n";


        std::unique_ptr<State> g(
            new State{ lt, it, o, {}, {}, {}, 0, 0, 0, 0, IT::INT, {} });

        for (int p = 0; p + 2 < lt.size; ++p)
        {
            if (lt.table[p].lexema[0] == 't' &&
                lt.table[p + 1].lexema[0] == LEX_FUNCTION)
            {
                int fid = lt.table[p + 2].idxTI;
                char op = lt.table[p].op;
                g->funcTypes[fid] = (op == 'S')
                    ? IT::STR
                    : (op == 'V' ? IT::VOID_TYPE : IT::INT);
            }
        }

        while (g->p < lt.size)
            routine(*g);

        o << "END\n";

        std::ofstream file{ std::filesystem::path(path) };

        if (!file)
            throw Error::geterror(113);

        file << o.str();
        file.close();

        if (!file)
            throw Error::geterror(113);
    }
}