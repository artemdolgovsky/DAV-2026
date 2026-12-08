#include "stdafx.h"
#include "In.h"
#include "Error.h"

namespace In
{
    static void appendChar(
        IN& in, char* text, int* srcLine, int* srcCol,
        char c, int line, int col)
    {
        if (in.size >= IN_MAX_LEN_TEXT - 1)
            throw Error::geterrorin(115, line, col);

        text[in.size] = c;
        srcLine[in.size] = line;
        srcCol[in.size] = col;
        ++in.size;
    }

    IN getin(wchar_t infile[])
    {
        IN in{};
        in.lines = 1;
        int col = 1;

        std::unique_ptr<char[]> text(new char[IN_MAX_LEN_TEXT]);
        std::unique_ptr<int[]> srcLine(new int[IN_MAX_LEN_TEXT]);
        std::unique_ptr<int[]> srcCol(new int[IN_MAX_LEN_TEXT]);
        int code_table[] = IN_CODE_TABLE;

        std::ifstream file(infile);
        if (!file.is_open())
            throw Error::geterror(110);

        char c;
        bool inString = false;
        bool lineStart = true;
        bool pendingSpace = false;
        int pendingSpaceCol = 1;

        while (file.get(c))
        {
            unsigned char uc = static_cast<unsigned char>(c);
            int code = code_table[uc];

            if (c == '"')
                inString = !inString;

            if (inString && uc >= 32 && uc <= 126)
                code = IN::T;

            if (uc >= 128)
            {
                bool russianLetter = (uc >= 192 || uc == 168 || uc == 184);
                code = (inString && russianLetter) ? IN::T : IN::F;
            }

            if (c == '\t' && !inString)
            {
                c = ' ';
                code = IN::T;
            }

            if (c == '\n' && inString)
                throw Error::geterrorin(124, in.lines, col);

            if (code == IN::T)
            {
                if (c == ' ' && !inString)
                {
                    if (!lineStart && !pendingSpace)
                    {
                        pendingSpace = true;
                        pendingSpaceCol = col;
                    }
                    else
                    {
                        ++in.ignor;
                    }
                }
                else
                {
                    if (pendingSpace)
                    {
                        appendChar(in, text.get(), srcLine.get(), srcCol.get(), ' ', in.lines, pendingSpaceCol);
                        pendingSpace = false;
                    }
                    appendChar(in, text.get(), srcLine.get(), srcCol.get(), c, in.lines, col);
                    lineStart = false;
                }
            }
            else if (code == '|')
            {
                if (pendingSpace)
                {
                    ++in.ignor;
                    pendingSpace = false;
                }

                if (lineStart)
                {
                    ++in.ignor;
                }
                else
                {
                    appendChar(in, text.get(), srcLine.get(), srcCol.get(), '\n', in.lines, col);
                    lineStart = true;
                }
                ++in.lines;
            }
            else if (code == IN::I)
            {
                ++in.ignor;
            }
            else if (code == IN::F)
            {
                if (uc < 32 || uc == 127)
                    throw Error::geterrorin(131, in.lines, col);

                throw Error::geterrorin(111, in.lines, col);
            }

            if (c == '\n')
                col = 1;
            else if (c != '\r')
                ++col;
        }

        if (pendingSpace)
            ++in.ignor;

        text[in.size] = '\0';
        srcLine[in.size] = in.lines;
        srcCol[in.size] = col;

        in.text = text.release();
        in.srcLine = srcLine.release();
        in.srcCol = srcCol.release();
        file.close();

        return in;
    }
}