/*
 * LR(0) elemzo - teljes implementacio
 * =====================================
 * A program egy teljes LR(0) elemzot valosit meg:
 *   1. LR(0) tetelek (items) es halmazaik szamitasa
 *   2. Kanonikus LR(0) automatat epiti fel (allapotok + atmenetek)
 *   3. ACTION es GOTO tablat epiti
 *   4. Shift-Reduce elemzest vegez a tabla alapjan
 *
 * Beepitett nyelvtan (ugyanaz mint a Felulrol_lefele_elemzo.cpp):
 *   S' -> S        (augmentalt kezdoszabaly)
 *   S  -> a S
 *   S  -> b A c
 *   A  -> b A c
 *   A  -> d
 *
 * LR(0) tetel: A -> alpha . beta
 *   A pont (.) jelzi, hogy meddig jutottunk az elemzesben.
 *   Ha a pont a vegén van (A -> alpha .), az egy "reduce" tetel.
 *   Kulonben "shift" tetel.
 *
 * CODE::BLOCKS hasznalati utasitas:
 *   1. Nyisd meg a Code::Blocks programot
 *   2. File -> New -> Project -> Console Application -> C++
 *   3. Adj nevet a projektnek (pl. LR0_Teljes)
 *   4. Torold ki a legeneralt main.cpp tartalmat
 *   5. Masold be ezt a teljes kodot
 *   6. Build & Run: F9
 */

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

// -------------------------------------------------------
// Szabaly struktura
// -------------------------------------------------------
struct Szabaly {
    char   balOldal;
    string jobbOldal; // "" = epsilon
};

// -------------------------------------------------------
// LR(0) Tetel: A -> alpha . beta
// szabalyIdx: melyik szabaly
// pont:       a pont helye (0 = legelejere, jobbOldal.size() = legvegere)
// -------------------------------------------------------
struct Tetel {
    int szabalyIdx;
    int pont;

    bool operator<(const Tetel& o) const {
        if (szabalyIdx != o.szabalyIdx) return szabalyIdx < o.szabalyIdx;
        return pont < o.pont;
    }
    bool operator==(const Tetel& o) const {
        return szabalyIdx == o.szabalyIdx && pont == o.pont;
    }
};

// -------------------------------------------------------
// Beepitett augmentalt nyelvtan
//   0: S' -> S
//   1: S  -> aS
//   2: S  -> bAc
//   3: A  -> bAc
//   4: A  -> d
// -------------------------------------------------------
vector<Szabaly> szabalyok = {
    {'Z', "S"},    // 0: Z -> S  (augmentalt, Z = S')
    {'S', "aS"},   // 1: S -> aS
    {'S', "bAc"},  // 2: S -> bAc
    {'A', "bAc"},  // 3: A -> bAc
    {'A', "d"}     // 4: A -> d
};

vector<char> nemTerminalisok = {'Z', 'S', 'A'};
vector<char> terminalisok    = {'a', 'b', 'c', 'd'};
char         kezdoSzimbulum  = 'Z';

// -------------------------------------------------------
// Segedfuggvenyek
// -------------------------------------------------------
bool NemTerminalis(char c) {
    for (char nt : nemTerminalisok) if (nt == c) return true;
    return false;
}

// Tetel szep kiirasa: A -> alpha . beta
string TetelString(const Tetel& t) {
    const Szabaly& sz = szabalyok[t.szabalyIdx];
    string s = "";
    s += sz.balOldal;
    s += " -> ";
    for (int i = 0; i < (int)sz.jobbOldal.size(); i++) {
        if (i == t.pont) s += ".";
        s += sz.jobbOldal[i];
    }
    if (t.pont == (int)sz.jobbOldal.size()) s += ".";
    return s;
}

// A pont utan kovetkezo szimbólum (ha van)
// -1 ha a pont a vegén van
char PontUtaniSzimbólum(const Tetel& t) {
    const Szabaly& sz = szabalyok[t.szabalyIdx];
    if (t.pont < (int)sz.jobbOldal.size())
        return sz.jobbOldal[t.pont];
    return 0; // pont a vegen
}

// -------------------------------------------------------
// CLOSURE: adott tételhalmazhoz hozzaadjuk az összes
// levezetett tételt
// [A -> alpha . B beta] => hozzaadjuk [B -> . gamma] minden B -> gamma szabalyra
// -------------------------------------------------------
set<Tetel> Closure(const set<Tetel>& tetelek) {
    set<Tetel> eredmeny = tetelek;
    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (const Tetel& t : eredmeny) {
            char B = PontUtaniSzimbólum(t);
            if (B == 0 || !NemTerminalis(B)) continue;
            // B nem-terminalis: adjuk hozza B osszes szabalyat [B -> . gamma]
            for (int i = 0; i < (int)szabalyok.size(); i++) {
                if (szabalyok[i].balOldal == B) {
                    Tetel uj = {i, 0};
                    if (eredmeny.find(uj) == eredmeny.end()) {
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
// GOTO: ha X szimbolumot olvasunk, melyik allapotba lepünk
// GOTO(I, X) = Closure({ [A -> alpha X . beta] | [A -> alpha . X beta] in I })
// -------------------------------------------------------
set<Tetel> Goto(const set<Tetel>& allapot, char X) {
    set<Tetel> mag;
    for (const Tetel& t : allapot) {
        if (PontUtaniSzimbólum(t) == X) {
            mag.insert({t.szabalyIdx, t.pont + 1});
        }
    }
    if (mag.empty()) return {};
    return Closure(mag);
}

// -------------------------------------------------------
// Kanonikus LR(0) automata felépítése
// allapotok: vector<set<Tetel>>
// atmenetek: atmenetek[allapotIdx][szimbolum] = celAllapotIdx
// -------------------------------------------------------
struct Automata {
    vector<set<Tetel>>         allapotok;
    map<int, map<char, int>>   atmenetek; // atmenetek[i][X] = j
};

Automata EpitAutomata() {
    Automata aut;

    // Kezdo allapot: Closure({Z -> . S})
    set<Tetel> kezdo = Closure({{0, 0}});
    aut.allapotok.push_back(kezdo);

    // Osszes szimbólum (terminalisok + nemterminalisok)
    vector<char> osszesSzimbolum;
    for (char t : terminalisok)    osszesSzimbolum.push_back(t);
    for (char nt : nemTerminalisok) osszesSzimbolum.push_back(nt);

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (int i = 0; i < (int)aut.allapotok.size(); i++) {
            for (char X : osszesSzimbolum) {
                set<Tetel> cel = Goto(aut.allapotok[i], X);
                if (cel.empty()) continue;

                // Megvan-e mar ez az allapot?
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

// Akcio tipusok
enum AkcioTipus { SHIFT, REDUCE, ACCEPT, HIBA };

struct Akcio {
    AkcioTipus tipus;
    int        ertek; // SHIFT: celAllapot, REDUCE: szabalyIdx, ACCEPT/HIBA: 0
};

struct Tablak {
    map<int, map<char, Akcio>> action; // action[allapot][terminal]
    map<int, map<char, int>>   gotoT;  // gotoT[allapot][nemTerminal]
    bool konfliktus = false;
};

Tablak EpitTablak(const Automata& aut) {
    Tablak t;

    // Osszes terminalis + $
    vector<char> termPlusDollar = terminalisok;
    termPlusDollar.push_back(DOLLAR);

    for (int i = 0; i < (int)aut.allapotok.size(); i++) {
        const set<Tetel>& allapot = aut.allapotok[i];

        for (const Tetel& tetel : allapot) {
            char kovetkezo = PontUtaniSzimbólum(tetel);

            if (kovetkezo != 0) {
                // Shift vagy Goto
                if (!NemTerminalis(kovetkezo)) {
                    // ACTION[i][kovetkezo] = SHIFT celAllapot
                    auto it = aut.atmenetek.find(i);
                    if (it != aut.atmenetek.end()) {
                        auto it2 = it->second.find(kovetkezo);
                        if (it2 != it->second.end()) {
                            Akcio uj = {SHIFT, it2->second};
                            if (t.action[i].count(kovetkezo) &&
                                !(t.action[i][kovetkezo].tipus == SHIFT &&
                                  t.action[i][kovetkezo].ertek == uj.ertek)) {
                                cout << "  [KONFLIKTUS] action[" << i << "]["
                                     << kovetkezo << "]" << endl;
                                t.konfliktus = true;
                            }
                            t.action[i][kovetkezo] = uj;
                        }
                    }
                } else {
                    // GOTO tabla
                    auto it = aut.atmenetek.find(i);
                    if (it != aut.atmenetek.end()) {
                        auto it2 = it->second.find(kovetkezo);
                        if (it2 != it->second.end())
                            t.gotoT[i][kovetkezo] = it2->second;
                    }
                }
            } else {
                // Pont a vegen: REDUCE vagy ACCEPT
                if (tetel.szabalyIdx == 0) {
                    // Z -> S . => ACCEPT
                    t.action[i][DOLLAR] = {ACCEPT, 0};
                } else {
                    // REDUCE minden terminalisra + $
                    for (char term : termPlusDollar) {
                        Akcio uj = {REDUCE, tetel.szabalyIdx};
                        if (t.action[i].count(term)) {
                            cout << "  [KONFLIKTUS] action[" << i << "]["
                                 << term << "]" << endl;
                            t.konfliktus = true;
                        }
                        t.action[i][term] = uj;
                    }
                }
            }
        }
    }
    return t;
}

// -------------------------------------------------------
// Allapotok es tablak kiirasa
// -------------------------------------------------------
void AutomataKiir(const Automata& aut) {
    cout << "========================================" << endl;
    cout << "  LR(0) Kanonikus Automata Allapotai" << endl;
    cout << "========================================" << endl;
    for (int i = 0; i < (int)aut.allapotok.size(); i++) {
        cout << "I" << i << ":" << endl;
        for (const Tetel& t : aut.allapotok[i])
            cout << "  [ " << TetelString(t) << " ]" << endl;
        // Atmenetek
        auto it = aut.atmenetek.find(i);
        if (it != aut.atmenetek.end()) {
            for (auto& [szimb, cel] : it->second)
                cout << "  GOTO(" << szimb << ") = I" << cel << endl;
        }
        cout << endl;
    }
    cout << "========================================\n" << endl;
}

void TablakKiir(const Tablak& t, const Automata& aut) {
    vector<char> termPlusDollar = terminalisok;
    termPlusDollar.push_back(DOLLAR);

    cout << "========================================" << endl;
    cout << "  ACTION es GOTO tabla" << endl;
    cout << "========================================" << endl;

    // Fejlec
    cout << setw(6) << "Allap";
    cout << " | ";
    for (char c : termPlusDollar) cout << setw(7) << c;
    cout << " || ";
    for (char nt : nemTerminalisok)
        if (nt != kezdoSzimbulum) cout << setw(5) << nt;
    cout << endl;
    cout << string(6 + 3 + termPlusDollar.size()*7 + 4 + (nemTerminalisok.size()-1)*5, '-') << endl;

    for (int i = 0; i < (int)aut.allapotok.size(); i++) {
        cout << setw(6) << i << " | ";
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
// LR(0) Shift-Reduce elemzes a tabla alapjan
// -------------------------------------------------------
bool LR0Elemzes(const Tablak& t, const string& bemenet, bool reszletes = true) {
    string bemeneti = bemenet + DOLLAR;
    int pos = 0;

    stack<int>  allapotVerem;
    stack<char> szimbolumVerem;
    allapotVerem.push(0);

    if (reszletes) {
        cout << "\n--- LR(0) elemzes: \"" << bemenet << "\" ---" << endl;
        cout << left
             << setw(20) << "AllapotVerem"
             << setw(20) << "SzimbolumVerem"
             << setw(20) << "Bemenet"
             << "Akcio" << endl;
        cout << string(80, '-') << endl;
    }

    int lepesLimit = 300;
    int lepes = 0;

    while (lepes++ < lepesLimit) {
        int allapot   = allapotVerem.top();
        char aktualis = bemeneti[pos];

        if (reszletes) {
            // Allapot verem string
            stack<int> tmp1 = allapotVerem;
            vector<int> av;
            while (!tmp1.empty()) { av.push_back(tmp1.top()); tmp1.pop(); }
            reverse(av.begin(), av.end());
            string avStr = "";
            for (int x : av) avStr += to_string(x) + " ";

            // Szimbólum verem string
            stack<char> tmp2 = szimbolumVerem;
            string sv = "";
            while (!tmp2.empty()) { sv += tmp2.top(); tmp2.pop(); }
            reverse(sv.begin(), sv.end());

            cout << left
                 << setw(20) << avStr
                 << setw(20) << (sv.empty() ? "(ures)" : sv)
                 << setw(20) << bemeneti.substr(pos);
        }

        // Akció keresése
        auto itA = t.action.find(allapot);
        if (itA == t.action.end() || !itA->second.count(aktualis)) {
            if (reszletes) cout << "HIBA: Nincs akcio [" << allapot << "][" << aktualis << "]" << endl;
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
                     << (sz.jobbOldal.empty() ? "epsilon" : sz.jobbOldal) << endl;

            // Levesszük a jobb oldal hosszanyi szimbolumot
            int hossz = (int)sz.jobbOldal.size();
            for (int i = 0; i < hossz; i++) {
                allapotVerem.pop();
                szimbolumVerem.pop();
            }

            // Feltoljük a bal oldalt
            szimbolumVerem.push(sz.balOldal);

            // GOTO tabla alapján új allapot
            int teteje = allapotVerem.top();
            auto itG = t.gotoT.find(teteje);
            if (itG == t.gotoT.end() || !itG->second.count(sz.balOldal)) {
                if (reszletes)
                    cout << "HIBA: Nincs GOTO [" << teteje << "][" << sz.balOldal << "]" << endl;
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
        bool eredmeny = LR0Elemzes(tabla, input, false);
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
    cout << "  LR(0) Elemzo - Augmentalt Nyelvtan" << endl;
    cout << "========================================" << endl;
    for (int i = 0; i < (int)szabalyok.size(); i++)
        cout << "  [" << i << "] " << szabalyok[i].balOldal
             << " -> " << szabalyok[i].jobbOldal << endl;
    cout << "  (Z = S', az augmentalt kezdoszabaly)" << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Main
// -------------------------------------------------------
int main() {
    // 1. Nyelvtan
    NyelvtanKiir();

    // 2. Automata
    cout << "Automata epitese..." << endl;
    Automata aut = EpitAutomata();
    cout << "Allapotok szama: " << aut.allapotok.size() << "\n" << endl;
    AutomataKiir(aut);

    // 3. Tablak
    cout << "ACTION/GOTO tabla epitese..." << endl;
    Tablak tabla = EpitTablak(aut);
    if (!tabla.konfliktus)
        cout << "  Tabla konfliktus-mentes: a nyelvtan LR(0).\n" << endl;
    TablakKiir(tabla, aut);

    // 4. Interaktiv mod
    cout << "========================================" << endl;
    cout << "  Interaktiv LR(0) Elemzo" << endl;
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

        bool eredmeny = LR0Elemzes(tabla, input, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
