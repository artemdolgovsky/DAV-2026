#include "stdafx.h"
#include "PolishNotation.h"
#include "Error.h"

struct StackItem
{
    LT::Entry entry{};
    int priority = 0;
    bool isFunc = false;
    int argCount = 0;
};

static int getOperatorPriority(char op)
{
    switch (op)
    {
    case OP_EQ:
    case OP_NE:
        return 1;

    case '<':
    case '>':
    case OP_LE:
    case OP_GE:
        return 2;

    case '+':
    case '-':
        return 3;

    case '*':
    case '/':
        return 4;

    case OP_NEG:
        return 5;

    default:
        return -1;
    }
}

static void printIdSafe(const char id[ID_MAXSIZE])
{
    for (int k = 0; k < ID_MAXSIZE && id[k] != '\0'; k++)
    {
        std::cout << id[k];
    }
}

static void printPolishExpression(const LT::Entry* out, int outSize, const IT::IdTable& idtable)
{
    std::cout << "  Лексемы:   ";
    for (int i = 0; i < outSize; i++)
    {
        std::cout << out[i].lexema[0];
        if (out[i].lexema[0] != LEX_AT)
        {
            std::cout << ' ';
        }
    }
    std::cout << std::endl;

    std::cout << "  Выражение: ";
    for (int i = 0; i < outSize; i++)
    {
        char lex = out[i].lexema[0];
        if (lex == LEX_ID)
        {
            if (out[i].idxTI >= 0 && out[i].idxTI < idtable.size)
                printIdSafe(idtable.table[out[i].idxTI].id);
            else
                std::cout << 'i';
            std::cout << ' ';
        }
        else if (lex == LEX_LITERAL)
        {
            if (out[i].idxTI >= 0 && out[i].idxTI < idtable.size)
            {
                const IT::Entry& ie = idtable.table[out[i].idxTI];
                if (ie.iddatatype == IT::INT)
                    std::cout << ie.value.vint;
                else
                    std::cout << '"' << ie.value.vstr.str << '"';
            }
            else
            {
                std::cout << 'l';
            }
            std::cout << ' ';
        }
        else if (lex == LEX_OPERATOR)
        {
            switch (out[i].op)
            {
            case OP_EQ: std::cout << "=="; break;
            case OP_NE: std::cout << "!="; break;
            case OP_LE: std::cout << "<="; break;
            case OP_GE: std::cout << ">="; break;
            case OP_NEG:std::cout << "u-"; break;
            default:    std::cout << out[i].op; break;
            }
            std::cout << ' ';
        }
        else if (lex == LEX_AT)
        {
            std::cout << '@';
            if (out[i].idxTI >= 0 && out[i].idxTI < idtable.size)
            {
                printIdSafe(idtable.table[out[i].idxTI].id);
            }
            if (i + 1 < outSize)
            {
                const LT::Entry& count = out[i + 1];
                char marker = count.lexema[0];

                if (marker >= '0' && marker <= '9')
                {
                    std::cout << '(' << marker << ')';
                    ++i;
                }
                else if (marker == 'n')
                {
                    std::cout << '(' << count.idxTI << ')';
                    ++i;
                }
            }
            std::cout << ' ';
        }
        else
        {
            std::cout << lex << ' ';
        }
    }
    std::cout << std::endl;
}

bool PolishNotation(int lextable_pos, LT::LexTable& lextable, IT::IdTable& idtable, int endPos)
{
    if (lextable_pos < 0 || lextable_pos >= lextable.size)
    {
        return false;
    }

    // Находим конец выражения (символ ';')
    if (endPos < 0)
    {
        endPos = lextable_pos;

        while (endPos < lextable.size &&
            lextable.table[endPos].lexema[0] != LEX_SEMICOLON)
        {
            ++endPos;
        }
    }

    // Нет ';' или пустое выражение
    // Нет ';' или пустое выражение
    if (endPos >= lextable.size || endPos <= lextable_pos)
    {
        return false;
    }

    int totalLen = endPos - lextable_pos + 1;
    std::vector<LT::Entry> out;
    std::vector<StackItem> opStack;
    out.reserve(totalLen + 2);
    opStack.reserve(totalLen + 2);

    bool ok = true;
    bool expectOperand = true;

    for (int i = lextable_pos; i < endPos && ok; i++)
    {
        LT::Entry cur = lextable.table[i];
        char lex = cur.lexema[0];

        if (lex == LEX_ID && (i + 1 < endPos) && lextable.table[i + 1].lexema[0] == LEX_LEFTHESIS)
        {
            int initArgs = 1;
            if (i + 2 < endPos && lextable.table[i + 2].lexema[0] == LEX_RIGHTHESIS)
            {
                initArgs = 0;
            }

            opStack.push_back({ cur, 0, true, initArgs });
            i++;
            expectOperand = true;
        }
        else if (lex == LEX_ID || lex == LEX_LITERAL)
        {
            out.push_back(cur);
            expectOperand = false;
        }
        else if (lex == LEX_LEFTHESIS)
        {
            opStack.push_back({ cur, 0, false, 0 });
            expectOperand = true;
        }
        else if (lex == LEX_COMMA)
        {
            while (!opStack.empty() && opStack.back().priority > 0)
            {
                out.push_back(opStack.back().entry);
                opStack.pop_back();
            }
            if (opStack.empty() || !opStack.back().isFunc)
            {
                ok = false;
                break;
            }
            opStack.back().argCount++;
            expectOperand = true;
        }
        else if (lex == LEX_RIGHTHESIS)
        {
            while (!opStack.empty() && opStack.back().priority > 0)
            {
                out.push_back(opStack.back().entry);
                opStack.pop_back();
            }
            if (opStack.empty())
            {
                ok = false;
                break;
            }

            StackItem openItem = opStack.back();
            opStack.pop_back();
            if (openItem.isFunc)
            {
                LT::Entry atEntry{};
                atEntry.lexema[0] = LEX_AT;
                atEntry.sn = openItem.entry.sn;
                atEntry.col = openItem.entry.col;
                atEntry.idxTI = openItem.entry.idxTI;
                out.push_back(atEntry);

                LT::Entry cntEntry{};
                cntEntry.sn = openItem.entry.sn;
                cntEntry.col = openItem.entry.col;
                cntEntry.idxTI = openItem.argCount;
                cntEntry.lexema[0] = openItem.argCount <= 9
                    ? static_cast<char>('0' + openItem.argCount)
                    : 'n';
                out.push_back(cntEntry);
            }
            expectOperand = false;
        }
        else if (lex == LEX_OPERATOR || lex == LEX_MINUS)
        {
            bool unary = (lex == LEX_MINUS && expectOperand);

            if (lex == LEX_MINUS)
            {
                cur.lexema[0] = LEX_OPERATOR;
                cur.op = unary ? OP_NEG : LEX_MINUS;
            }

            int curPrio = getOperatorPriority(cur.op);
            if (curPrio < 0)
            {
                ok = false;
                break;
            }

            while (!opStack.empty() && (unary
                ? opStack.back().priority > curPrio
                : opStack.back().priority >= curPrio))
            {
                out.push_back(opStack.back().entry);
                opStack.pop_back();
            }
            opStack.push_back({ cur, curPrio, false, 0 });
            expectOperand = true;
        }
        else
        {
            ok = false;
            break;
        }
    }

    while (ok && !opStack.empty())
    {
        if (opStack.back().priority == 0)
        {
            ok = false;
            break;
        }
        out.push_back(opStack.back().entry);
        opStack.pop_back();
    }

    int outSize = static_cast<int>(out.size());
    if (!ok || outSize == 0 || outSize + 1 > totalLen)
    {
        return false;
    }

    out.push_back(lextable.table[endPos]);
    outSize = static_cast<int>(out.size());

    for (int i = 0; i < outSize; i++)
    {
        lextable.table[lextable_pos + i] = out[i];
    }

    int endLine = lextable.table[endPos].sn;
    for (int i = lextable_pos + outSize; i <= endPos; i++)
    {
        lextable.table[i].lexema[0] = LEX_FILLER;
        lextable.table[i].sn = endLine;
        lextable.table[i].idxTI = static_cast<int>(LT_TI_NULLIDX);
        lextable.table[i].op = '\0';
    }

    printPolishExpression(out.data(), outSize, idtable);
    return true;
}

void ConvertAllExpressions(LT::LexTable& lt, IT::IdTable& it)
{
    for (int i = 0; i < lt.size; ++i)
    {
        char t = lt.table[i].lexema[0];
        int first = i + 1;
        bool sw = t == LEX_SWITCH;

        if (sw)
        {
            first = i + 2; // после switch (
        }
        else if (t == LEX_ID && i > 0 && i + 1 < lt.size &&
            lt.table[i + 1].lexema[0] == LEX_LEFTHESIS)
        {
            char prev = lt.table[i - 1].lexema[0];

            if (prev != LEX_LEFTBRACE && prev != LEX_BRACELET && prev != LEX_SEMICOLON && prev != LEX_FILLER)
                continue;

            first = i; // самостоятельный вызов
        }
        else if (t != '=' && t != LEX_RETURN && t != LEX_OUTPUT)
        {
            continue;
        }

        if (t == LEX_RETURN && first < lt.size &&
            lt.table[first].lexema[0] == LEX_SEMICOLON)
        {
            i = first;
            continue;
        }

        int end = first;
        int depth = 0;

        while (end < lt.size)
        {
            char c = lt.table[end].lexema[0];

            if ((!sw && c == LEX_SEMICOLON) || (sw && c == LEX_RIGHTHESIS && depth == 0))
                break;

            if (c == LEX_LEFTHESIS) ++depth;
            if (c == LEX_RIGHTHESIS) --depth;

            ++end;
        }

        if (end == lt.size || !PolishNotation(first, lt, it, end))
            throw Error::geterrorin(602, lt.table[i].sn, lt.table[i].col);

        i = end;
    }
}