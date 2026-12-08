#include "stdafx.h"
#include "Gen.h"
#include "Error.h"
#include "Parm.h"
#include "Log.h"
#include "In.h"
#include "Out.h"
#include "LT.h"
#include "IT.h"
#include "Lexer.h"
#include "MFST.h"
#include "PolishNotation.h"
#include "Semantic.h"

using namespace std;

int wmain(int argc, wchar_t* argv[])
{
    setlocale(LC_ALL, "ru");
    Log::LOG log = Log::INITLOG;
    Parm::PARM parm{};
    In::IN in{};
    LT::LexTable lextable{};
    IT::IdTable idtable{};

    try
    {
        parm = Parm::getparm(argc, argv);
        log = Log::getlog(parm.log);
        Log::WriteLog(log);
        Log::WriteParm(log, parm);

        in = In::getin(parm.in);
        Out::writeOut(parm.out, in);
        Log::WriteIn(log, in);

        lextable = LT::Create(LT_MAXSIZE);
        idtable = IT::Create(TI_MAXSIZE);

        // 1. ЛЕКСИЧЕСКИЙ АНАЛИЗ
        Lexer::lexicalAnalysis(in, lextable, idtable);

        if (lextable.size == 0)
            throw Error::geterror(626);

        Log::WriteLexTable(log, lextable);
        Log::WriteIdTable(log, idtable);

        // 2. СИНТАКСИЧЕСКИЙ АНАЛИЗ
        if (parm.mfst)
            MFST_TRACE_START

            MFST::Mfst mfst(lextable, GRB::getGreibach(), parm.mfst);
        bool syntaxOk = mfst.start();

        if (!syntaxOk)
        {
            std::ofstream outfile(parm.out);
            char diag[2 * ERROR_MAXSIZE_MESSAGE];
            for (short k = 0; k < MFST_DIAGN_NUMBER; ++k)
            {
                char* msg = mfst.getDiagnosis(k, diag);
                if (msg && msg[0] != '\0')
                {
                    Log::WriteLine(log, msg, (char*)"");
                    if (outfile.is_open())
                        outfile << msg << "\n";
                }
            }
        }
        else
        {
            if (parm.mfst)
                mfst.printrules();

            ConvertAllExpressions(lextable, idtable);
            Semantic::check(lextable, idtable);
             
            std::cout << "Семантический анализ выполнен без ошибок."
                << std::endl;

            Log::WriteLine(log, (char*)"---- После преобразования в ПОЛИЗ ----",
                (char*)"");
            Log::WriteLexTable(log, lextable);

            std::wstring asmPath = std::wstring(parm.out) + L".asm";
            Gen::write(asmPath.c_str(), lextable, idtable);

            std::wcout << L"Создан ASM-файл: " << asmPath << std::endl;
        }
    }
    catch (Error::ERROR e)
    {
        Log::WriteError(log, e);

        if (parm.out[0] != L'\0')
        {
            std::ofstream outfile(parm.out);
            if (outfile.is_open())
            {
                outfile << "Ошибка " << e.id << ": " << e.message << "\n";
                if (e.inext.line != -1)
                    outfile << "Строка " << e.inext.line << ", позиция " << e.inext.col << "\n";
                outfile.close();
            }
        }

        cout << "Ошибка " << e.id << ": " << e.message << endl;
        if (e.inext.line != -1)
            cout << "Строка " << e.inext.line << ", позиция " << e.inext.col << endl;
    }

    LT::Delete(lextable);
    IT::Delete(idtable);
    delete[] in.text;
    delete[] in.srcLine;
    delete[] in.srcCol;
    Log::Close(log);
    system("pause");
    return 0;
}