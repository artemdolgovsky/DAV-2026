#pragma once

extern "C"
{
    int  __stdcall dav_len(const char* s);
    void __stdcall dav_copy(char* dst, const char* src);
    int  __stdcall dav_cmp(const char* a, const char* b);

    void __stdcall dav_putint(int n);
    void __stdcall dav_putstr(const char* s);

    int  __stdcall dav_readint();
    void __stdcall dav_readstr(char* dst);

    void __stdcall dav_divzero();
}