#include "stdafx.h"
#include "IT.h"
#include "Error.h"


namespace IT
{
    IdTable Create(int size)
    {
        if (size > TI_MAXSIZE) size = TI_MAXSIZE;
        IdTable table;
        table.maxsize = size;
        table.size = 0;
        table.table = new Entry[size];
        return table;
    }

    void Add(IdTable& idtable, Entry entry)
    {
        if (idtable.size < idtable.maxsize)
        {
            idtable.table[idtable.size++] = entry;
        }
        else
        {
            throw Error::geterror(125); // Ошибка переполнения таблицы идентификаторов
        }
    }

    Entry GetEntry(IdTable& idtable, int n)
    {
        if (n >= 0 && n < idtable.size) return idtable.table[n];
        return {};
    }

   

    void Delete(IdTable& idtable)
    {
        delete[] idtable.table;
        idtable.table = nullptr;
    }
}