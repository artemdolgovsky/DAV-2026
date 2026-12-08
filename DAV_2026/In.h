#pragma once
#define IN_MAX_LEN_TEXT 1024*1024      // максимальный размер исходного кода = 1MB
#define IN_CODE_ENDL '\n'              // символ конца строки

// таблица проверки входной информации, индекс = код (Windows-1251) символа
// значения IN::F - заперщенный символ, IN::T - разрешенный символ, IN::I - игнорировать (не вводить),
//         если   0 <= значение < 256 - то вводится данное значение
#define IN_CODE_TABLE { \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::I,       '|', In::IN::F, In::IN::F, In::IN::I, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::F, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::F, \
    In::IN::F, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::F, In::IN::T, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, In::IN::F, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, \
    In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T, In::IN::T  \
}
namespace In
{
    struct IN            // исходные данные
    {
        enum { T = 1024, F = 2048, I = 4096 };    // Т - допустимый символ, F - недопустимый, І - игнорировать, иначе заменить
        int size;                     // размер исходного кода
        int lines;                    // количество строк
        int ignor;                    // количество проигнорированных символов
        char* text;                   // исходный код (Windows - 1251)
        int* srcLine;                 // номер строки каждого символа в in.txt
        int* srcCol;                  // позиция каждого символа в in.txt
        int code[256];                // таблица проверки: Т, F, I новое значение
    };
    IN getin(wchar_t infile[]);       // ввести и проверить входной поток
};