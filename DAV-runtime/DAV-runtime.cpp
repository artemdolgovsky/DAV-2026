#include "DAV-runtime.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cerrno>
#include <iostream>
#include <string>

static std::string readLine()
{
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;

    if (hIn != INVALID_HANDLE_VALUE && GetConsoleMode(hIn, &mode))
    {
        std::wstring wide;
        wchar_t buf[256];

        while (true)
        {
            DWORD read = 0;
            if (!ReadConsoleW(hIn, buf, 256, &read, nullptr) || read == 0)
            {
                if (wide.empty())
                {
                    std::fprintf(stderr, "Runtime error: unexpected end of input\n");
                    std::exit(2);
                }
                break;
            }

            wide.append(buf, read);
            if (wide.back() == L'\n')
                break;
        }

        while (!wide.empty() && (wide.back() == L'\n' || wide.back() == L'\r'))
            wide.pop_back();

        if (wide.empty())
            return {};

        int len = WideCharToMultiByte(1251, 0, wide.data(),
            static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
        if (len <= 0)
        {
            std::fprintf(stderr, "Runtime error: input conversion error\n");
            std::exit(2);
        }

        std::string text(len, '\0');
        WideCharToMultiByte(1251, 0, wide.data(),
            static_cast<int>(wide.size()), &text[0], len, nullptr, nullptr);
        return text;
    }

    std::string text;
    if (!std::getline(std::cin, text))
    {
        std::fprintf(stderr, "Runtime error: unexpected end of input\n");
        std::exit(2);
    }

    if (!text.empty() && text.back() == '\r')
        text.pop_back();

    return text;
}

extern "C"
{
    // Встроенная функция DAV: stringlen(str).
    int __stdcall dav_len(const char* s)
    {
        if (!s)
            return 0;

        int len = 0;
        while (s[len] != '\0')
            ++len;

        return len;
    }

    // Встроенная функция DAV: stringcopy(dst, src).
    void __stdcall dav_copy(char* dst, const char* src)
    {
        if (!dst || !src || dst == src)
            return;

        int i = 0;
        while (i < 255 && src[i] != '\0')
        {
            dst[i] = src[i];
            ++i;
        }
        dst[i] = '\0';
    }

    // Используется кодом операций == и != для строк.
    int __stdcall dav_cmp(const char* a, const char* b)
    {
        if (a == b)
            return 0;
        if (!a)
            return -1;
        if (!b)
            return 1;

        int i = 0;
        while (a[i] != '\0' && b[i] != '\0')
        {
            unsigned char ca = static_cast<unsigned char>(a[i]);
            unsigned char cb = static_cast<unsigned char>(b[i]);
            if (ca != cb)
                return ca - cb;
            ++i;
        }

        return static_cast<unsigned char>(a[i]) - static_cast<unsigned char>(b[i]);
    }

    void __stdcall dav_putint(int n)
    {
        std::printf("%d\n", n);
    }

    void __stdcall dav_putstr(const char* s)
    {
        std::puts(s);
    }

    extern "C" void __stdcall dav_readstr(char* dst)
    {
        HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;

        if (GetConsoleMode(hIn, &mode))
        {
            wchar_t wbuf[1024];
            DWORD readChars = 0;

            if (!ReadConsoleW(hIn, wbuf, 1023, &readChars, nullptr))
            {
                dst[0] = '\0';
                return;
            }

            bool hasNewline = (readChars > 0 &&
                (wbuf[readChars - 1] == L'\n' || wbuf[readChars - 1] == L'\r'));

            while (readChars > 0 &&
                (wbuf[readChars - 1] == L'\r' || wbuf[readChars - 1] == L'\n'))
            {
                --readChars;
            }

            if (readChars == 0)
            {
                dst[0] = '\0';
                return;
            }

            char tmp[1024];
            BOOL usedDefault = FALSE;

            int written = WideCharToMultiByte(
                1251,
                WC_NO_BEST_FIT_CHARS,
                wbuf,
                static_cast<int>(readChars),
                tmp,
                sizeof(tmp) - 1,
                nullptr,
                &usedDefault
            );

            if (written <= 0 || usedDefault)
            {
                dav_putstr("Ошибка ввода: символ вне кодировки Windows-1251");
                ExitProcess(1);
            }

            if (written > 255 || (!hasNewline && readChars >= 1023))
            {
                dav_putstr("Ошибка ввода: длина строки превышает 255 символов");
                ExitProcess(1);
            }

            memcpy(dst, tmp, written);
            dst[written] = '\0';
            return;
        }

        // Резервная ветка для перенаправленного ввода (< input.txt)
        char fbuf[260];
        if (!std::fgets(fbuf, sizeof(fbuf), stdin))
        {
            dst[0] = '\0';
            return;
        }

        size_t len = std::strlen(fbuf);
        bool hasNewline = (len > 0 && (fbuf[len - 1] == '\n' || fbuf[len - 1] == '\r'));
        while (len > 0 && (fbuf[len - 1] == '\r' || fbuf[len - 1] == '\n'))
            fbuf[--len] = '\0';

        if (len > 255 || (!hasNewline && !std::feof(stdin)))
        {
            dav_putstr("Ошибка ввода: длина строки превышает 255 символов");
            ExitProcess(1);
        }

        memcpy(dst, fbuf, len + 1);
    }

    int __stdcall dav_readint()
    {
        std::string text = readLine();
        char* end;

        errno = 0;
        long value = std::strtol(text.c_str(), &end, 10);

        if (end == text.c_str() || errno == ERANGE ||
            value < INT_MIN || value > INT_MAX)
        {
            std::fprintf(stderr, "Runtime error: invalid integer input\n");
            std::exit(2);
        }

        while (*end == ' ' || *end == '\t')
            ++end;

        if (end != text.c_str() + text.size())
        {
            std::fprintf(stderr, "Runtime error: invalid integer input\n");
            std::exit(2);
        }

        return static_cast<int>(value);
    }

    void __stdcall dav_divzero()
    {
        std::fprintf(stderr, "Runtime error: division by zero\n");
        std::exit(3);
    }
}

extern "C" int __stdcall dav_main();

int main()
{
    setlocale(LC_ALL, "RU");
    return dav_main();
}