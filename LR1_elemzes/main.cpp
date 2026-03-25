#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <stack>
#include <iomanip>
#include <algorithm>

using namespace std;

const char DOLLAR = '$';
const char EPS    = '@';

// -------------------------------------------------------
// Szabaly struktura
// -------------------------------------------------------
struct Szabaly {
    char   balOldal;
    string jobbOldal;
};

// -------------------------------------------------------
// Beepitett augmentalt nyelvtan
//   0: Z -> S
//   1: S -> aS
//   2: S -> bAc
//   3: A -> bAc
//   4: A -> d
// -------------------------------------------------------
vector<Szabaly> szabalyok = {
    {'Z', "S"},    // 0
    {'S', "aS"},   // 1
    {'S', "bAc"},  // 2
    {'A', "bAc"},  // 3
    {'A', "d"}     // 4
};

vector<char> nemTerminalisok = {'Z', 'S', 'A'};
vector<char> terminalisok    = {'a', 'b', 'c', 'd'};
char         kezdoSzimbulum  = 'Z';

// -------------------------------------------------------
// LR(1) Tetel: [A -> alpha . beta, lookahead]
// -------------------------------------------------------
struct Tetel {
    int  szabalyIdx;
    int  pont;
    char lookahead;

    bool operator<(const Tetel& o) const {
        if (szabalyIdx != o.szabalyIdx) return szabalyIdx < o.szabalyIdx;
        if (pont != o.pont)             return pont < o.pont;
        return lookahead < o.lookahead;
    }
    bool operator==(const Tetel& o) const {
        return szabalyIdx == o.szabalyIdx &&
               pont       == o.pont       &&
               lookahead  == o.lookahead;
    }
};

// -------------------------------------------------------
// Segedfuggvenyek
// -------------------------------------------------------
bool NemTerminalis(char c) {
    for (char nt : nemTerminalisok) if (nt == c) return true;
    return false;
}

bool Terminalis(char c) {
    for (char t : terminalisok) if (t == c) return true;
    if (c == DOLLAR) return true;
    return false;
}

// Pont utani szimbólum (0 ha a pont a vegen van)
char PontUtani(const Tetel& t) {
    const string& jobb = szabalyok[t.szabalyIdx].jobbOldal;
    if (t.pont < (int)jobb.size()) return jobb[t.pont];
    return 0;
}

// Tetel szep kiirasa
string TetelStr(const Tetel& t) {
    const Szabaly& sz = szabalyok[t.szabalyIdx];
    string s = "[";
    s += sz.balOldal;
    s += " -> ";
    for (int i = 0; i < (int)sz.jobbOldal.size(); i++) {
        if (i == t.pont) s += ".";
        s += sz.jobbOldal[i];
    }
    if (t.pont == (int)sz.jobbOldal.size()) s += ".";
    s += ", ";
    s += (t.lookahead == DOLLAR ? '$' : t.lookahead);
    s += "]";
    return s;
}

// -------------------------------------------------------
// FIRST halmaz szamitasa
// -------------------------------------------------------
map<char, set<char>> SzamitFIRST() {
    map<char, set<char>> first;

    // Terminalisok
    for (char t : terminalisok) first[t].insert(t);
    first[DOLLAR].insert(DOLLAR);
    first[EPS].insert(EPS);

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (auto& sz : szabalyok) {
            char bal = sz.balOldal;
            if (sz.jobbOldal.empty()) {
                if (!first[bal].count(EPS)) { first[bal].insert(EPS); valtozas = true; }
                continue;
            }
            bool epszilonAtment = true;
            for (char c : sz.jobbOldal) {
                set<char> fc = first.count(c) ? first[c] : set<char>{};
                for (char x : fc) {
                    if (x != EPS && !first[bal].count(x)) {
                        first[bal].insert(x); valtozas = true;
                    }
                }
                if (!fc.count(EPS)) { epszilonAtment = false; break; }
            }
            if (epszilonAtment && !first[bal].count(EPS)) {
                first[bal].insert(EPS); valtozas = true;
            }
        }
    }
    return first;
}

// FIRST(beta a) szamitasa ahol beta string es a lookahead karakter
// Ez kell a closure-hoz: ha [A -> alpha . B beta, a], akkor
// a B szabalyaihoz a lookahead = FIRST(beta a)
set<char> FirstSor(const string& beta, char a,
                   const map<char, set<char>>& first)
{
    set<char> eredmeny;
    bool epszilonAtment = true;
    for (char c : beta) {
        set<char> fc = first.count(c) ? first.at(c) : set<char>{};
        for (char x : fc) if (x != EPS) eredmeny.insert(x);
        if (!fc.count(EPS)) { epszilonAtment = false; break; }
    }
    if (epszilonAtment) eredmeny.insert(a);
    return eredmeny;
}

// -------------------------------------------------------
// LR(1) CLOSURE
// -------------------------------------------------------
set<Tetel> Closure(const set<Tetel>& tetelek,
                   const map<char, set<char>>& first)
{
    set<Tetel> eredmeny = tetelek;
    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (const Tetel& t : eredmeny) {
            char B = PontUtani(t);
            if (B == 0 || !NemTerminalis(B)) continue;

            // beta = a pont utan B utan kovetkezo resz
            const string& jobb = szabalyok[t.szabalyIdx].jobbOldal;
            string beta = (t.pont + 1 < (int)jobb.size())
                          ? jobb.substr(t.pont + 1)
                          : "";

            // FIRST(beta, t.lookahead)
            set<char> lookaheads = FirstSor(beta, t.lookahead, first);

            // B osszes szabalyahoz uj tetelek
            for (int i = 0; i < (int)szabalyok.size(); i++) {
                if (szabalyok[i].balOldal != B) continue;
                for (char la : lookaheads) {
                    Tetel uj = {i, 0, la};
                    if (!eredmeny.count(uj)) {
                        eredmeny.insert(uj);
                        valtozas = true;
                    }
                }
            }
        }
    }
    return eredmeny;
}

// -------------------------------------------------------
// LR(1) GOTO
// -------------------------------------------------------
set<Tetel> Goto(const set<Tetel>& allapot, char X,
                const map<char, set<char>>& first)
{
    set<Tetel> mag;
    for (const Tetel& t : allapot) {
        if (PontUtani(t) == X)
            mag.insert({t.szabalyIdx, t.pont + 1, t.lookahead});
    }
    if (mag.empty()) return {};
    return Closure(mag, first);
}

// -------------------------------------------------------
// Kanonikus LR(1) automata
// -------------------------------------------------------
struct Automata {
    vector<set<Tetel>>        allapotok;
    map<int, map<char, int>>  atmenetek;
};

Automata EpitAutomata(const map<char, set<char>>& first) {
    Automata aut;

    // Kezdo allapot: Closure({[Z -> .S, $]})
    set<Tetel> kezdo = Closure({{0, 0, DOLLAR}}, first);
    aut.allapotok.push_back(kezdo);

    vector<char> osszesSzimb;
    for (char t : terminalisok)     osszesSzimb.push_back(t);
    for (char nt : nemTerminalisok) osszesSzimb.push_back(nt);

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (int i = 0; i < (int)aut.allapotok.size(); i++) {
            for (char X : osszesSzimb) {
                set<Tetel> cel = Goto(aut.allapotok[i], X, first);
                if (cel.empty()) continue;

                int celIdx = -1;
                for (int j = 0; j < (int)aut.allapotok.size(); j++) {
                    if (aut.allapotok[j] == cel) { celIdx = j; break; }
                }
                if (celIdx == -1) {
                    celIdx = (int)aut.allapotok.size();
                    aut.allapotok.push_back(cel);
                    valtozas = true;
                }
                aut.atmenetek[i][X] = celIdx;
            }
        }
    }
    return aut;
}

// -------------------------------------------------------
// ACTION es GOTO tablak
// -------------------------------------------------------
enum AkcioTipus { SHIFT, REDUCE, ACCEPT, HIBA };

struct Akcio {
    AkcioTipus tipus;
    int        ertek;
};

struct Tablak {
    map<int, map<char, Akcio>> action;
    map<int, map<char, int>>   gotoT;
    bool konfliktus = false;
};

Tablak EpitTablak(const Automata& aut) {
    Tablak t;

    for (int i = 0; i < (int)aut.allapotok.size(); i++) {
        for (const Tetel& tetel : aut.allapotok[i]) {
            char kovetkezo = PontUtani(tetel);

            if (kovetkezo != 0) {
                // Shift vagy Goto
                auto it = aut.atmenetek.find(i);
                if (it == aut.atmenetek.end()) continue;
                auto it2 = it->second.find(kovetkezo);
                if (it2 == it->second.end()) continue;

                if (!NemTerminalis(kovetkezo)) {
                    // ACTION SHIFT
                    Akcio uj = {SHIFT, it2->second};
                    if (t.action[i].count(kovetkezo)) {
                        auto& meglevo = t.action[i][kovetkezo];
                        if (!(meglevo.tipus == SHIFT && meglevo.ertek == uj.ertek)) {
                            cout << "  [KONFLIKTUS] action[" << i << "]["
                                 << kovetkezo << "]" << endl;
                            t.konfliktus = true;
                        }
                    }
                    t.action[i][kovetkezo] = uj;
                } else {
                    // GOTO
                    t.gotoT[i][kovetkezo] = it2->second;
                }
            } else {
                // Pont a vegen: REDUCE vagy ACCEPT
                if (tetel.szabalyIdx == 0 && tetel.lookahead == DOLLAR) {
                    // ACCEPT
                    t.action[i][DOLLAR] = {ACCEPT, 0};
                } else {
                    // REDUCE csak a lookahead tokenre!
                    char la = tetel.lookahead;
                    Akcio uj = {REDUCE, tetel.szabalyIdx};
                    if (t.action[i].count(la)) {
                        auto& meglevo = t.action[i][la];
                        if (!(meglevo.tipus == REDUCE && meglevo.ertek == uj.ertek)) {
                            cout << "  [KONFLIKTUS] action[" << i << "]["
                                 << la << "]" << endl;
                            t.konfliktus = true;
                        }
                    }
                    t.action[i][la] = uj;
                }
            }
        }
    }
    return t;
}

// -------------------------------------------------------
// Automata kiirasa
// -------------------------------------------------------
void AutomataKiir(const Automata& aut) {
    cout << "========================================" << endl;
    cout << "  LR(1) Kanonikus Automata Allapotai" << endl;
    cout << "========================================" << endl;
    for (int i = 0; i < (int)aut.allapotok.size(); i++) {
        cout << "I" << i << ":" << endl;
        for (const Tetel& t : aut.allapotok[i])
            cout << "  " << TetelStr(t) << endl;
        auto it = aut.atmenetek.find(i);
        if (it != aut.atmenetek.end())
            for (auto& [szimb, cel] : it->second)
                cout << "  GOTO('" << szimb << "') = I" << cel << endl;
        cout << endl;
    }
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Tabla kiirasa
// -------------------------------------------------------
void TablakKiir(const Tablak& t, const Automata& aut) {
    vector<char> termPlusDollar = terminalisok;
    termPlusDollar.push_back(DOLLAR);

    cout << "========================================" << endl;
    cout << "  LR(1) ACTION es GOTO tabla" << endl;
    cout << "========================================" << endl;

    cout << setw(5) << "Alla";
    cout << " | ";
    for (char c : termPlusDollar) cout << setw(7) << c;
    cout << " || ";
    for (char nt : nemTerminalisok)
        if (nt != kezdoSzimbulum) cout << setw(5) << nt;
    cout << endl;
    cout << string(5 + 3 + termPlusDollar.size()*7 + 4 +
                   (nemTerminalisok.size()-1)*5, '-') << endl;

    for (int i = 0; i < (int)aut.allapotok.size(); i++) {
        cout << setw(5) << i << " | ";
        for (char c : termPlusDollar) {
            string cell = "";
            auto it = t.action.find(i);
            if (it != t.action.end()) {
                auto it2 = it->second.find(c);
                if (it2 != it->second.end()) {
                    const Akcio& a = it2->second;
                    if (a.tipus == SHIFT)  cell = "s" + to_string(a.ertek);
                    if (a.tipus == REDUCE) cell = "r" + to_string(a.ertek);
                    if (a.tipus == ACCEPT) cell = "acc";
                }
            }
            cout << setw(7) << (cell.empty() ? "-" : cell);
        }
        cout << " || ";
        for (char nt : nemTerminalisok) {
            if (nt == kezdoSzimbulum) continue;
            string cell = "";
            auto it = t.gotoT.find(i);
            if (it != t.gotoT.end()) {
                auto it2 = it->second.find(nt);
                if (it2 != it->second.end())
                    cell = to_string(it2->second);
            }
            cout << setw(5) << (cell.empty() ? "-" : cell);
        }
        cout << endl;
    }
    cout << "  (s=shift, r=reduce, acc=elfogadas, -=hiba)" << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// LR(1) Shift-Reduce elemzes
// -------------------------------------------------------
bool LR1Elemzes(const Tablak& t, const string& bemenet,
                bool reszletes = true)
{
    string bemeneti = bemenet + DOLLAR;
    int pos = 0;

    stack<int>  allapotVerem;
    stack<char> szimbolumVerem;
    allapotVerem.push(0);

    if (reszletes) {
        cout << "\n--- LR(1) elemzes: \"" << bemenet << "\" ---" << endl;
        cout << left
             << setw(22) << "AllapotVerem"
             << setw(18) << "SzimbolumVerem"
             << setw(18) << "Bemenet"
             << "Akcio" << endl;
        cout << string(80, '-') << endl;
    }

    int lepesLimit = 400;
    int lepes = 0;

    while (lepes++ < lepesLimit) {
        int  allapot  = allapotVerem.top();
        char aktualis = bemeneti[pos];

        if (reszletes) {
            stack<int> tmp1 = allapotVerem;
            vector<int> av;
            while (!tmp1.empty()) { av.push_back(tmp1.top()); tmp1.pop(); }
            reverse(av.begin(), av.end());
            string avStr = "";
            for (int x : av) avStr += to_string(x) + " ";

            stack<char> tmp2 = szimbolumVerem;
            string sv = "";
            while (!tmp2.empty()) { sv += tmp2.top(); tmp2.pop(); }
            reverse(sv.begin(), sv.end());

            cout << left
                 << setw(22) << avStr
                 << setw(18) << (sv.empty() ? "(ures)" : sv)
                 << setw(18) << bemeneti.substr(pos);
        }

        auto itA = t.action.find(allapot);
        if (itA == t.action.end() || !itA->second.count(aktualis)) {
            if (reszletes)
                cout << "HIBA: Nincs akcio [" << allapot
                     << "][" << aktualis << "]" << endl;
            return false;
        }

        const Akcio& akcio = itA->second.at(aktualis);

        if (akcio.tipus == ACCEPT) {
            if (reszletes) cout << "ELFOGADAS" << endl;
            return true;
        }

        if (akcio.tipus == SHIFT) {
            if (reszletes) cout << "SHIFT -> I" << akcio.ertek << endl;
            szimbolumVerem.push(aktualis);
            allapotVerem.push(akcio.ertek);
            pos++;
            continue;
        }

        if (akcio.tipus == REDUCE) {
            const Szabaly& sz = szabalyok[akcio.ertek];
            if (reszletes)
                cout << "REDUCE: " << sz.balOldal << " -> "
                     << (sz.jobbOldal.empty() ? "epsilon" : sz.jobbOldal)
                     << endl;

            int hossz = (int)sz.jobbOldal.size();
            for (int i = 0; i < hossz; i++) {
                allapotVerem.pop();
                szimbolumVerem.pop();
            }
            szimbolumVerem.push(sz.balOldal);

            int teteje = allapotVerem.top();
            auto itG = t.gotoT.find(teteje);
            if (itG == t.gotoT.end() || !itG->second.count(sz.balOldal)) {
                if (reszletes)
                    cout << "HIBA: Nincs GOTO ["
                         << teteje << "][" << sz.balOldal << "]" << endl;
                return false;
            }
            allapotVerem.push(itG->second.at(sz.balOldal));
            continue;
        }

        if (reszletes) cout << "HIBA: Ismeretlen akcio" << endl;
        return false;
    }

    if (reszletes) cout << "HIBA: Lepes limit tullépve" << endl;
    return false;
}

// -------------------------------------------------------
// Automatikus tesztek
// -------------------------------------------------------
void Tesztek(const Tablak& tabla) {
    vector<pair<string, bool>> tesztek = {
        {"bdc",      true},
        {"abdc",     true},
        {"aabdc",    true},
        {"aaabdc",   true},
        {"bbdcc",    true},
        {"bbbdccc",  true},
        {"abbdcc",   true},
        {"",         false},
        {"abc",      false},
        {"bdcc",     false},
        {"abdd",     false},
        {"x",        false},
    };

    cout << "\n========================================" << endl;
    cout << "  Automatikus tesztek" << endl;
    cout << "========================================" << endl;

    int helyes = 0;
    for (auto& [input, elvart] : tesztek) {
        bool eredmeny = LR1Elemzes(tabla, input, false);
        bool ok = (eredmeny == elvart);
        helyes += ok ? 1 : 0;
        cout << "  Bemenet: \"" << setw(12) << left << input << "\"  "
             << "Eredmeny: " << setw(12) << (eredmeny ? "ELFOGADVA" : "ELUTASITVA")
             << "Elvart: "   << setw(12) << (elvart   ? "ELFOGADVA" : "ELUTASITVA")
             << (ok ? "[OK]" : "[HIBA!]") << endl;
    }
    cout << "\n  Sikeres tesztek: " << helyes << "/" << tesztek.size() << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Nyelvtan kiirasa
// -------------------------------------------------------
void NyelvtanKiir() {
    cout << "========================================" << endl;
    cout << "  LR(1) Elemzo - Augmentalt Nyelvtan" << endl;
    cout << "========================================" << endl;
    for (int i = 0; i < (int)szabalyok.size(); i++)
        cout << "  [" << i << "] " << szabalyok[i].balOldal
             << " -> " << szabalyok[i].jobbOldal << endl;
    cout << "  (Z = S', augmentalt kezdoszabaly)" << endl;
    cout << "\nLR(1) vs LR(0) kulonbseg:" << endl;
    cout << "  LR(0) tetel: [A -> alpha . beta]" << endl;
    cout << "  LR(1) tetel: [A -> alpha . beta, lookahead]" << endl;
    cout << "  REDUCE csak akkor, ha aktualis token == lookahead!" << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Main
// -------------------------------------------------------
int main() {
    // 1. Nyelvtan
    NyelvtanKiir();

    // 2. FIRST halmazok (lookaheadhoz kell)
    cout << "FIRST halmazok szamitasa..." << endl;
    auto first = SzamitFIRST();
    for (char nt : nemTerminalisok) {
        cout << "  FIRST(" << nt << ") = { ";
        for (char c : first[nt])
            cout << (c == EPS ? '@' : (c == DOLLAR ? '$' : c)) << " ";
        cout << "}" << endl;
    }
    cout << endl;

    // 3. Automata
    cout << "LR(1) automata epitese..." << endl;
    Automata aut = EpitAutomata(first);
    cout << "Allapotok szama: " << aut.allapotok.size()
         << "  (LR(0)-ban kevesebb lenne)\n" << endl;
    AutomataKiir(aut);

    // 4. Tablak
    cout << "ACTION/GOTO tabla epitese..." << endl;
    Tablak tabla = EpitTablak(aut);
    if (!tabla.konfliktus)
        cout << "  Tabla konfliktus-mentes: a nyelvtan LR(1).\n" << endl;
    TablakKiir(tabla, aut);

    // 5. Interaktiv mod
    cout << "========================================" << endl;
    cout << "  Interaktiv LR(1) Elemzo" << endl;
    cout << "========================================" << endl;
    cout << "Ervenyes bemenetek pl.: bdc, abdc, bbdcc, abbdcc" << endl;
    cout << "Irj 'teszt' az automatikus tesztekhez" << endl;
    cout << "Irj 'quit' a kilepeshez" << endl;
    cout << endl;

    string input;
    while (true) {
        cout << "Adj meg egy bemeneti sztringet: ";
        getline(cin, input);

        if (input == "quit" || input == "exit") break;

        if (input == "teszt") {
            Tesztek(tabla);
            continue;
        }

        bool eredmeny = LR1Elemzes(tabla, input, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
