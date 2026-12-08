#include "stdafx.h"
#include "MFST.h"
#include "Error.h"

#define MFST_DIAGN_MAXSIZE 2 * ERROR_MAXSIZE_MESSAGE

namespace MFST
{
    int FST_TRACE_n = -1;

    struct ResolvedError
    {
        int id;
        int prio;
        short reportPos;
    };

    MfstState::MfstState() {
        lenta_position = 0;
        nrule = -1;
        nrulechain = -1;
    }

    MfstState::MfstState(short pposition, MFSTSTSTACK pst, short pnrule, short pnrulechain) {
        lenta_position = pposition;
        st = pst;
        nrule = pnrule;
        nrulechain = pnrulechain;
    }

    Mfst::MfstDiagnosis::MfstDiagnosis() {
        lenta_position = -1;
        rc_step = SURPRISE;
        nrule = -1;
        nrule_chain = -1;
        expectedT = 0;
        customError = 0;
    }

    Mfst::MfstDiagnosis::MfstDiagnosis(short plenta_position, RC_STEP prc_step, short pnrule, short pnrule_chain, GRBALPHABET pexpectedT, int pcustomError) {
        lenta_position = plenta_position;
        rc_step = prc_step;
        nrule = pnrule;
        nrule_chain = pnrule_chain;
        expectedT = pexpectedT;
        customError = pcustomError;
    }

    Mfst::Mfst() {
        lenta = 0;
        lenta_size = lenta_position = 0;
        nrule = nrulechain = -1;
        trace = false;
    }

    Mfst::Mfst(LT::LexTable plex, GRB::Greibach pgrebach, bool ptrace) {
        grebach = pgrebach;
        lex = plex;
        trace = ptrace;
        lenta_size = lex.size;
        lenta = new GRBALPHABET[lenta_size + 1];
        for (int i = 0; i < lenta_size; i++)
            lenta[i] = GRB::Rule::Chain::T(lex.table[i].lexema[0]);
        lenta[lenta_size] = grebach.stbottomT;
        lenta_size++;
        lenta_position = 0;
        st.push(grebach.stbottomT);
        st.push(grebach.startN);
        nrule = -1;
        nrulechain = -1;
    }

    Mfst::~Mfst() {
        delete[] lenta;
    }

    bool Mfst::push_chain(GRB::Rule::Chain chain) {
        for (int k = chain.size - 1; k >= 0; k--)
            st.push(chain.nt[k]);
        return true;
    }

    bool Mfst::savestate() {
        storestate.push(MfstState(lenta_position, st, nrule, nrulechain));
        if (trace)
        {
            std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                << std::setw(20) << std::left << "SAVESTATE:"
                << storestate.size() << std::endl;
        }
        return true;
    }

    bool Mfst::reststate() {
        bool rc = false;
        MfstState state;
        if (rc = (storestate.size() > 0)) {
            state = storestate.top();
            lenta_position = state.lenta_position;
            st = state.st;
            nrule = state.nrule;
            nrulechain = state.nrulechain;
            storestate.pop();

            if (trace)
            {
                char bufLenta[256];
                std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                    << std::setw(20) << std::left << "RESSTATE" << std::endl;
                std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                    << std::setw(20) << std::left << " "
                    << std::setw(30) << std::left << getCLenta(bufLenta, lenta_position)
                    << std::setw(20) << std::left << getCSt() << std::endl;
            }
        }
        return rc;
    }

    static char lexAt(const LT::LexTable& lex, int pos)
    {
        if (pos < 0 || pos >= lex.size)
            return '\0';
        return lex.table[pos].lexema[0];
    }

    static ResolvedError resolveDiagnosis(
        const LT::LexTable& lex,
        GRB::Greibach& grebach,
        short lpos,
        Mfst::RC_STEP rc_step,
        short nrule,
        GRBALPHABET expectedT)
    {
        char prev = lexAt(lex, lpos - 1);
        char cur = lexAt(lex, lpos);
        char next = lexAt(lex, lpos + 1);

        int ruleErr = 0;
        char ruleSym = '\0';
        if (nrule >= 0)
        {
            GRB::Rule r = grebach.getRule(nrule);
            ruleErr = r.iderror;
            ruleSym = GRB::Rule::Chain::alphabet_to_char(r.nn);
        }

        if (rc_step == Mfst::TS_NOK)
        {
            if (expectedT == grebach.stbottomT)
            {
                bool mainBefore = false;
                int depth = 0;

                for (int k = 0; k < lpos && k < lex.size; ++k)
                {
                    char c = lex.table[k].lexema[0];
                    if (c == LEX_LEFTBRACE) ++depth;
                    else if (c == LEX_BRACELET && depth > 0) --depth;
                    else if (c == LEX_MAIN && depth == 0)
                    {
                        mainBefore = true;
                        break;
                    }
                }

                if (mainBefore)
                    return { 615, 2, lpos };

                return { 600, 2, lpos };
            }

            if (GRB::Rule::Chain::isT(expectedT))
            {
                char exp = GRB::Rule::Chain::alphabet_to_char(expectedT);

                // Неверный тип локальной переменной: int a = 5; или float x;
                if ((exp == '=' || exp == LEX_LEFTHESIS) &&
                    prev == LEX_ID && cur == LEX_ID &&
                    (next == '=' || next == LEX_SEMICOLON))
                {
                    return { 616, 4, static_cast<short>(lpos - 1) };
                }

                // Глобальная переменная vs пропущенное ключевое слово function
                if (exp == LEX_FUNCTION)
                {
                    if (prev == 't' && cur == LEX_ID &&
                        (next == '=' || next == LEX_SEMICOLON))
                        return { 624, 4, static_cast<short>(lpos - 1) };

                    return { 614, 3, lpos };
                }

                // Пропущенная запятая между параметрами/аргументами
                if (exp == LEX_COMMA)
                {
                    if (cur == 't' || cur == LEX_ID || cur == LEX_LITERAL ||
                        cur == LEX_MINUS || cur == LEX_LEFTHESIS)
                        return { 622, 3, lpos };

                    return { 0, 0, lpos };
                }

                // Пропущена ';' или лишняя ')'
                // Пропущена ';' или лишняя ')'
                // Пропущена ';', лишняя ')' или опечатка в switch (switchh(x) {)
                if (exp == LEX_SEMICOLON)
                {
                    if (cur == LEX_RIGHTHESIS)
                        return { 625, 3, lpos };

                    if (prev == LEX_RIGHTHESIS && cur == LEX_LEFTBRACE)
                    {
                        int back = lpos - 1;
                        int depth = 0;
                        while (back >= 0)
                        {
                            char bc = lexAt(lex, back);
                            if (bc == LEX_RIGHTHESIS) ++depth;
                            else if (bc == LEX_LEFTHESIS)
                            {
                                --depth;
                                if (depth == 0)
                                    break;
                            }
                            --back;
                        }
                        short errPos = (back > 0 && lexAt(lex, back - 1) == LEX_ID)
                            ? static_cast<short>(back - 1)
                            : lpos;
                        return { 601, 4, errPos };
                    }

                    short reportPos = lpos;
                    if (lpos > 0 && lpos < lex.size &&
                        lex.table[lpos].sn != lex.table[lpos - 1].sn)
                    {
                        reportPos = static_cast<short>(lpos - 1);
                    }

                    return { 606, 2, reportPos };
                }

                // Пропущена '{' или лишняя ')' перед '{' (например, calc(integer a)) {)
                if (exp == LEX_LEFTBRACE)
                {
                    if (cur == LEX_RIGHTHESIS)
                        return { 625, 3, lpos };

                    return { 607, 2, lpos };
                }

                // Пропущен '=' в присваивании (отличаем от пропущенной '(' в вызове calc 1, 2);)
                if (exp == '=')
                {
                    int scan = lpos;
                    int pdepth = 0;
                    bool unmatchedClose = false;

                    while (scan < lex.size)
                    {
                        char sc = lexAt(lex, scan);
                        if (sc == LEX_SEMICOLON || sc == LEX_LEFTBRACE || sc == LEX_BRACELET)
                            break;
                        if (sc == LEX_LEFTHESIS) ++pdepth;
                        else if (sc == LEX_RIGHTHESIS)
                        {
                            if (pdepth == 0) { unmatchedClose = true; break; }
                            --pdepth;
                        }
                        ++scan;
                    }

                    if (unmatchedClose)
                        return { 0, 0, lpos };

                    if (cur == LEX_LITERAL || cur == LEX_ID ||
                        cur == LEX_MINUS || cur == LEX_LEFTHESIS)
                        return { 617, 3, lpos };

                    return { 617, 1, lpos };
                }

                if (exp == LEX_BRACELET)
                {
                    if (cur == LEX_OPERATOR || cur == LEX_MINUS ||
                        cur == '=' || cur == LEX_COMMA ||
                        cur == LEX_COLON || cur == LEX_SEMICOLON ||
                        cur == LEX_LEFTHESIS || cur == LEX_RIGHTHESIS ||
                        cur == LEX_LITERAL)
                    {
                        return { 601, 2, lpos };
                    }

                    return { 608, 2, lpos };
                }
                if (exp == LEX_LEFTHESIS)
                {
                    if (prev == LEX_ID && (cur == LEX_BRACELET || cur == LEX_SEMICOLON))
                        return { 601, 3, static_cast<short>(lpos - 1) };

                    return { 609, 2, lpos };
                }
                if (exp == LEX_ID)
                {
                    if (prev == 't' && cur == LEX_FUNCTION)
                    {
                        int openBraces = 0, closeBraces = 0;
                        for (int k = 0; k < lex.size; ++k)
                        {
                            char bc = lex.table[k].lexema[0];
                            if (bc == LEX_LEFTBRACE) ++openBraces;
                            else if (bc == LEX_BRACELET) ++closeBraces;
                        }

                        short pos = (lpos > 0) ? static_cast<short>(lpos - 1) : lpos;
                        if (openBraces > closeBraces)
                            return { 608, 3, pos };

                        return { 601, 3, pos };
                    }

                    return { 612, 3, lpos };
                }

                switch (exp)
                {
                case LEX_RIGHTHESIS: return { 610, 2, lpos };
                case LEX_COLON:     return { 611, 3, lpos };
                case LEX_LITERAL:   return { 613, 3, lpos };
                default: break;
                }
            }
        }
        else if (rc_step == Mfst::NS_NORULECHAIN)
        {
            // Неверный тип возвращаемого значения функции: int function f(...)
            if (ruleSym == 'S' && cur == LEX_ID && next == LEX_FUNCTION)
                return { 616, 4, lpos };

            // Неверный тип параметра функции: integer function f(float a)
            if (ruleSym == 'F' && cur == LEX_ID)
                return { 616, 4, lpos };

            // Лишняя запятая: calc(1, ) или function f(integer a, )
            if ((ruleSym == 'F' || ruleSym == 'W') &&
                cur == LEX_RIGHTHESIS && prev == LEX_COMMA)
                return { 623, 4, lpos };

            // Пустой блок: { }
            if (ruleSym == 'N' && cur == LEX_BRACELET)
                return { 618, 3, lpos };

            // В теле switch отсутствует ветвь case: switch (a) { }
            if (ruleSym == 'C')
            {
                if (prev == LEX_LEFTBRACE)
                    return { 619, 3, lpos };

                // После закрытой ветки case стоит мусор, а дальше в этом же switch ещё есть case
                if (prev == LEX_BRACELET)
                {
                    int depth = 0;
                    for (int scan = lpos; scan < lex.size; ++scan)
                    {
                        char sc = lexAt(lex, scan);
                        if (sc == LEX_LEFTBRACE) ++depth;
                        else if (sc == LEX_BRACELET)
                        {
                            if (depth == 0) break;
                            --depth;
                        }
                        else if (depth == 0 && sc == LEX_CASE)
                            return { 605, 3, lpos };
                    }
                }

                return { 605, 1, lpos };
            }

            // Пустое выражение или два оператора подряд
            if (ruleSym == 'E')
            {
                if (cur == LEX_OPERATOR)
                    return { 621, 3, lpos };

                if (cur == LEX_SEMICOLON || cur == LEX_RIGHTHESIS || cur == LEX_COMMA)
                {
                    if (prev == LEX_OPERATOR || prev == LEX_MINUS)
                        return { 621, 3, lpos };

                    return { 620, 3, lpos };
                }
            }
        }

        return { ruleErr, 1, lpos };
    }

    bool Mfst::savediagnosis(RC_STEP pprc_step, GRBALPHABET pexpectedT) {
        ResolvedError cand = resolveDiagnosis(
            lex, grebach, lenta_position, pprc_step, nrule, pexpectedT);

        if (cand.id == 0)
            return false;

        if (lenta_position > diagnosis[0].lenta_position)
        {
            diagnosis[0] = MfstDiagnosis(lenta_position, pprc_step, nrule, nrulechain, pexpectedT);
            for (short j = 1; j < MFST_DIAGN_NUMBER; j++)
                diagnosis[j].lenta_position = -1;
            return true;
        }

        if (lenta_position < diagnosis[0].lenta_position)
            return false;

        for (short k = 0; k < MFST_DIAGN_NUMBER; k++)
        {
            if (diagnosis[k].lenta_position == lenta_position)
            {
                ResolvedError oldErr = resolveDiagnosis(
                    lex, grebach, diagnosis[k].lenta_position,
                    diagnosis[k].rc_step, diagnosis[k].nrule, diagnosis[k].expectedT);

                if (oldErr.id == cand.id)
                    return false;
            }
        }

        short insertPos = -1;
        for (short k = 0; k < MFST_DIAGN_NUMBER; k++)
        {
            if (diagnosis[k].lenta_position < lenta_position)
            {
                insertPos = k;
                break;
            }

            ResolvedError oldErr = resolveDiagnosis(
                lex, grebach, diagnosis[k].lenta_position,
                diagnosis[k].rc_step, diagnosis[k].nrule, diagnosis[k].expectedT);

            if (cand.prio > oldErr.prio)
            {
                insertPos = k;
                break;
            }
        }

        if (insertPos < 0)
            return false;

        for (short j = MFST_DIAGN_NUMBER - 1; j > insertPos; j--)
            diagnosis[j] = diagnosis[j - 1];

        diagnosis[insertPos] = MfstDiagnosis(lenta_position, pprc_step, nrule, nrulechain, pexpectedT);
        return true;
    }

    char* Mfst::getDiagnosis(short n, char* buf) {
        char* rc = (char*)"";
        int lpos = -1;
        if (n < MFST_DIAGN_NUMBER && (lpos = diagnosis[n].lenta_position) >= 0) {
            int errId = diagnosis[n].customError;
            short pos = static_cast<short>(lpos);

            if (errId == 0)
            {
                ResolvedError res = resolveDiagnosis(
                    lex, grebach, diagnosis[n].lenta_position,
                    diagnosis[n].rc_step, diagnosis[n].nrule, diagnosis[n].expectedT);
                errId = res.id;
                pos = res.reportPos;
            }

            Error::ERROR err = Error::geterror(errId);

            if (pos >= 0 && pos < lex.size)
            {
                const LT::Entry& entry = lex.table[pos];

                sprintf_s(buf, MFST_DIAGN_MAXSIZE,
                    "%d: строка %d, позиция %d, %s",
                    err.id, entry.sn, entry.col, err.message);
            }
            else
            {
                sprintf_s(buf, MFST_DIAGN_MAXSIZE,
                    "%d: конец файла, %s",
                    err.id, err.message);
            }
            rc = buf;
        }
        return rc;
    }

    Mfst::RC_STEP Mfst::step() {
        RC_STEP rc = SURPRISE;
        char bufRule[256], bufLenta[256];

        if (lenta_position < lenta_size) {
            if (st.empty()) return LENTA_END;

            if (GRB::Rule::Chain::isN(st.top())) {
                GRB::Rule rule;
                if ((nrule = grebach.getRule(st.top(), rule)) >= 0) {
                    GRB::Rule::Chain chain;
                    if ((nrulechain = rule.getNextChain(lenta[lenta_position], chain, nrulechain)) >= 0) {
                        ++FST_TRACE_n;
                        if (trace)
                        {
                            std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                                << std::setw(20) << std::left << rule.getCRule(bufRule, nrulechain)
                                << std::setw(30) << std::left << getCLenta(bufLenta, lenta_position)
                                << std::setw(20) << std::left << getCSt() << std::endl;
                        }
                        savestate();
                        st.pop();
                        push_chain(chain);
                        rc = NS_OK;
                        if (trace)
                        {
                            std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                                << std::setw(20) << std::left << " "
                                << std::setw(30) << std::left << getCLenta(bufLenta, lenta_position)
                                << std::setw(20) << std::left << getCSt() << std::endl;
                        }
                    }
                    else {
                        ++FST_TRACE_n;
                        if (trace)
                        {
                            std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                                << "TNS_NORULECHAIN/NS_NORULE" << std::endl;
                        }
                        savediagnosis(NS_NORULECHAIN);
                        rc = reststate() ? NS_NORULECHAIN : NS_NORULE;
                    }
                }
                else rc = NS_ERROR;
            }
            else if (st.top() == lenta[lenta_position]) {
                lenta_position++;
                st.pop();
                nrulechain = -1;
                rc = TS_OK;
                ++FST_TRACE_n;
                if (trace)
                {
                    std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                        << std::setw(20) << std::left << " "
                        << std::setw(30) << std::left << getCLenta(bufLenta, lenta_position)
                        << std::setw(20) << std::left << getCSt() << std::endl;
                }
            }
            else {
                ++FST_TRACE_n;
                if (trace)
                {
                    std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                        << "TS_NOK/NS_NORULECHAIN" << std::endl;
                }
                savediagnosis(TS_NOK, st.top());
                rc = reststate() ? TS_NOK : NS_NORULE;
            }
        }
        else {
            rc = LENTA_END;
            ++FST_TRACE_n;
            if (trace)
            {
                std::cout << std::setw(4) << std::left << FST_TRACE_n << ": "
                    << "LENTA_END" << std::endl;
            }
        }
        return rc;
    }

    bool Mfst::start() {
        bool rc = false;
        RC_STEP rc_step = SURPRISE;
        char buf[MFST_DIAGN_MAXSIZE];
        FST_TRACE_n = -1;

        rc_step = step();
        while (rc_step == NS_OK || rc_step == NS_NORULECHAIN || rc_step == TS_OK || rc_step == TS_NOK)
            rc_step = step();

        switch (rc_step) {
        case LENTA_END:
        {
            int mains = 0;
            int braceDepth = 0;
            short secondMainPos = -1;

            for (int i = 0; i < lex.size; ++i)
            {
                char c = lex.table[i].lexema[0];

                if (c == LEX_LEFTBRACE)
                    ++braceDepth;
                else if (c == LEX_BRACELET && braceDepth > 0)
                    --braceDepth;
                else if (c == LEX_MAIN && braceDepth == 0)
                {
                    ++mains;
                    if (mains == 2)
                    {
                        secondMainPos = static_cast<short>(i);
                        break;
                    }
                }
            }

            if (mains == 0 || mains > 1)
            {
                int errCode = (mains == 0) ? 626 : 627;
                short errPos = (mains == 0)
                    ? static_cast<short>(lex.size)
                    : secondMainPos;

                diagnosis[0] = MfstDiagnosis(errPos, NS_NORULE, -1, -1, 0, errCode);
                for (short j = 1; j < MFST_DIAGN_NUMBER; ++j)
                    diagnosis[j].lenta_position = -1;

                if (trace)
                {
                    std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << "------>NS_NORULE" << std::endl;
                    std::cout << "-------------------------------------------------------------------------------------" << std::endl;
                }
                std::cout << getDiagnosis(0, buf) << std::endl;
                rc = false;
                break;
            }

            for (short k = 0; k < MFST_DIAGN_NUMBER; k++)
                diagnosis[k].lenta_position = -1;

            if (trace)
            {
                std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << "------>LENTA_END" << std::endl;
                std::cout << "-------------------------------------------------------------------------------------" << std::endl;
                sprintf_s(buf, MFST_DIAGN_MAXSIZE, "%d: всего строк %d, синтаксический анализ выполнен без ошибок", 0, lex.table[lex.size - 1].sn);
                std::cout << buf << std::endl;
            }
            rc = true;
            break;
        }
        case NS_NORULE:
            if (trace)
            {
                std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << "------>NS_NORULE" << std::endl;
                std::cout << "-------------------------------------------------------------------------------------" << std::endl;
            }
            {
                char* msg = getDiagnosis(0, buf);
                if (msg[0] != '\0')
                    std::cout << msg << std::endl;
            }
            break;
        case NS_NORULECHAIN:
            if (trace)
                std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << "------>NS_NORULECHAIN" << std::endl;
            break;
        case NS_ERROR:
            if (trace)
                std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << "------>NS_ERROR" << std::endl;
            break;
        case SURPRISE:
            if (trace)
                std::cout << std::setw(4) << std::left << ++FST_TRACE_n << ": " << "------>SURPRISE" << std::endl;
            break;
        }
        return rc;
    }

    std::string Mfst::getCSt() const
    {
        MFSTSTSTACK temp = st;
        std::string result;
        result.reserve(temp.size());

        while (!temp.empty())
        {
            result.push_back(GRB::Rule::Chain::alphabet_to_char(temp.top()));
            temp.pop();
        }

        return result;
    }

    char* Mfst::getCLenta(char* buf, short pos, short n) {
        int i = 0;
        for (; i < n && (pos + i) < lenta_size; i++)
            buf[i] = GRB::Rule::Chain::alphabet_to_char(lenta[pos + i]);
        buf[i] = '\0';
        return buf;
    }

    void Mfst::printrules() {
        MfstState state;
        GRB::Rule rule; 
        char buf[256];
        std::stack<MfstState> temp = storestate;
        std::stack<MfstState> rev;
        while (!temp.empty()) {
            rev.push(temp.top());
            temp.pop();
        }
        while (!rev.empty()) {
            state = rev.top();
            rev.pop();
            rule = grebach.getRule(state.nrule);
            std::cout << std::setw(4) << std::left << state.lenta_position << ": "
                << std::setw(20) << std::left << rule.getCRule(buf, state.nrulechain) << std::endl;
        }
    }
}