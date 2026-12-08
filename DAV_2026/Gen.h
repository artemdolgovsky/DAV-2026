#pragma once
#include "LT.h"
#include "IT.h"

namespace Gen
{
    void write(const wchar_t* path,
        const LT::LexTable& lt,
        const IT::IdTable& it);
}