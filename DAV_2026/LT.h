#pragma once
#define LEXEMA_FIXSIZE 1
#define LT_MAXSIZE 4096
#define LT_TI_NULLIDX 0xffffffff
#define LEX_MAIN 'm'
#define LEX_INTEGER 't'
#define LEX_STRING 't'
#define LEX_VOID 't'
#define LEX_ID 'i'
#define LEX_LITERAL 'l'
#define LEX_FUNCTION 'f'
#define LEX_RETURN 'r'
#define LEX_SEMICOLON ';'
#define LEX_COMMA ','
#define LEX_LEFTBRACE '{'
#define LEX_BRACELET '}'
#define LEX_LEFTHESIS '('
#define LEX_RIGHTHESIS ')'
#define LEX_OPERATOR 'v'
#define LEX_MINUS '-'
#define LEX_AT '@'      // маркер вызова функции в ПОЛИЗ
#define LEX_FILLER '#'  // заполнитель свободных ячеек (запрещённый символ из In.h)

#define LEX_INPUT  'u'
#define LEX_OUTPUT 'p'
#define LEX_SWITCH 's'
#define LEX_CASE   'c'
#define LEX_COLON  ':'

constexpr char OP_EQ = 'E';  // ==
constexpr char OP_NE = 'N';  // !=
constexpr char OP_LE = 'L';  // <=
constexpr char OP_GE = 'G';  // >=
constexpr char OP_NEG = 'U'; // -

namespace LT
{
    struct Entry
    {
        char lexema[LEXEMA_FIXSIZE];
        int sn = 0;
        int idxTI = static_cast<int>(LT_TI_NULLIDX);
        char op = '\0'; // реальный знак операции ('+', '-', '*', '/') или '\0'
        int col = -1;
    };

    struct LexTable
    {
        int maxsize;
        int size;
        Entry* table;
    };

    LexTable Create(int size);
    void Add(LexTable& lextable, Entry entry);
    Entry GetEntry(LexTable& lextable, int n);
    void Delete(LexTable& lextable);
};