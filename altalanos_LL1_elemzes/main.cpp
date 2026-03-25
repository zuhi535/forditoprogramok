#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <stack>
#include <iomanip>
#include <algorithm>

using namespace std;

// -------------------------------------------------------
// Konstansok
// -------------------------------------------------------
const char EPS    = '@';   // epsilon jelolese a szabalyokban
const char DOLLAR = '$';   // bemenet vege / verem alja

// -------------------------------------------------------
// Szabaly struktura
// -------------------------------------------------------
struct Szabaly {
    char   balOldal;
    string jobbOldal;  // "@" = epsilon
};

// -------------------------------------------------------
// Nyelvtan struktura
// -------------------------------------------------------
struct Nyelvtan {
    vector<char>    terminalisok;
    vector<char>    nemTerminalisok;
    char            kezdoSzimbulum;
    vector<Szabaly> szabalyok;
};

// -------------------------------------------------------
// Beepitett nyelvtan definialasa
// -------------------------------------------------------
Nyelvtan BeepitettNyelvtan() {
    Nyelvtan ny;
    ny.terminalisok    = {'a', 'b', 'c', 'd'};
    ny.nemTerminalisok = {'S', 'A'};
    ny.kezdoSzimbulum  = 'S';
    ny.szabalyok = {
        {'S', "aS"},   // 0
        {'S', "bAc"},  // 1
        {'A', "bAc"},  // 2
        {'A', "d"}     // 3
    };
    return ny;
}

// -------------------------------------------------------
// Segedfuggvenyek
// -------------------------------------------------------
bool NemTerminalis(char c, const Nyelvtan& ny) {
    for (char nt : ny.nemTerminalisok) if (nt == c) return true;
    return false;
}

bool Terminalis(char c, const Nyelvtan& ny) {
    for (char t : ny.terminalisok) if (t == c) return true;
    return false;
}

// -------------------------------------------------------
// NULLABLE szamitas
// Egy nem-terminalis nullable ha levezethetunk belole epsilont
// -------------------------------------------------------
map<char, bool> SzamitNullable(const Nyelvtan& ny) {
    map<char, bool> nullable;
    for (char nt : ny.nemTerminalisok) nullable[nt] = false;

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (auto& sz : ny.szabalyok) {
            if (nullable[sz.balOldal]) continue;

            // Ha a jobb oldal epsilon
            if (sz.jobbOldal == string(1, EPS) || sz.jobbOldal.empty()) {
                nullable[sz.balOldal] = true;
                valtozas = true;
                continue;
            }

            // Ha minden szimbolum a jobb oldalon nullable
            bool mindNullable = true;
            for (char c : sz.jobbOldal) {
                if (NemTerminalis(c, ny)) {
                    if (!nullable[c]) { mindNullable = false; break; }
                } else {
                    mindNullable = false; break;
                }
            }
            if (mindNullable) {
                nullable[sz.balOldal] = true;
                valtozas = true;
            }
        }
    }
    return nullable;
}

// -------------------------------------------------------
// FIRST halmaz szamitasa (epsilon-kezeléssel)
// FIRST(X) = terminalisok amelyekkel X kezdodhet, + EPS ha nullable
// -------------------------------------------------------
map<char, set<char>> SzamitFIRST(
    const Nyelvtan& ny,
    const map<char, bool>& nullable)
{
    map<char, set<char>> first;

    // Terminalisok FIRST-je onmaguk
    for (char t : ny.terminalisok) first[t].insert(t);
    first[DOLLAR].insert(DOLLAR);

    // Epsilon
    first[EPS].insert(EPS);

    // Nem-terminalisok inicializalasa
    for (char nt : ny.nemTerminalisok) {
        if (nullable.at(nt)) first[nt].insert(EPS);
    }

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (auto& sz : ny.szabalyok) {
            char bal = sz.balOldal;

            // Ha epsilon szabaly
            if (sz.jobbOldal == string(1, EPS) || sz.jobbOldal.empty()) {
                if (first[bal].find(EPS) == first[bal].end()) {
                    first[bal].insert(EPS);
                    valtozas = true;
                }
                continue;
            }

            // Vegigmegyunk a jobb oldal szimbolumain
            bool epsilonAtment = true;
            for (char c : sz.jobbOldal) {
                set<char> fc = first.count(c) ? first[c] : set<char>{};
                for (char x : fc) {
                    if (x != EPS && first[bal].find(x) == first[bal].end()) {
                        first[bal].insert(x);
                        valtozas = true;
                    }
                }
                // Ha ez a szimbolum nem nullable, megallunk
                if (fc.find(EPS) == fc.end()) {
                    epsilonAtment = false;
                    break;
                }
            }
            // Ha minden szimbolum nullable, EPS is belekerül
            if (epsilonAtment) {
                if (first[bal].find(EPS) == first[bal].end()) {
                    first[bal].insert(EPS);
                    valtozas = true;
                }
            }
        }
    }
    return first;
}

// -------------------------------------------------------
// FOLLOW halmaz szamitasa
// -------------------------------------------------------
map<char, set<char>> SzamitFOLLOW(
    const Nyelvtan& ny,
    const map<char, set<char>>& first,
    const map<char, bool>& nullable)
{
    map<char, set<char>> follow;
    for (char nt : ny.nemTerminalisok) follow[nt] = {};
    follow[ny.kezdoSzimbulum].insert(DOLLAR);

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (auto& sz : ny.szabalyok) {
            for (int i = 0; i < (int)sz.jobbOldal.size(); i++) {
                char B = sz.jobbOldal[i];
                if (!NemTerminalis(B, ny)) continue;

                // FIRST(beta) ahol beta = jobbOldal[i+1..]
                bool betaNullable = true;
                for (int j = i + 1; j < (int)sz.jobbOldal.size(); j++) {
                    char betaJ = sz.jobbOldal[j];
                    set<char> fBeta = first.count(betaJ) ? first.at(betaJ) : set<char>{};
                    for (char x : fBeta) {
                        if (x != EPS && follow[B].find(x) == follow[B].end()) {
                            follow[B].insert(x);
                            valtozas = true;
                        }
                    }
                    if (fBeta.find(EPS) == fBeta.end()) {
                        betaNullable = false;
                        break;
                    }
                }

                // Ha beta nullable (vagy B a jobb oldal vegen): FOLLOW(bal) -> FOLLOW(B)
                if (betaNullable) {
                    for (char x : follow[sz.balOldal]) {
                        if (follow[B].find(x) == follow[B].end()) {
                            follow[B].insert(x);
                            valtozas = true;
                        }
                    }
                }
            }
        }
    }
    return follow;
}

// -------------------------------------------------------
// Elorejelzesi tabla epitese
// tabla[NT][t] = szabalyindex (-1 ha nincs)
// -------------------------------------------------------
map<char, map<char, int>> EpitTabla(
    const Nyelvtan& ny,
    const map<char, set<char>>& first,
    const map<char, set<char>>& follow,
    const map<char, bool>& nullable,
    bool& ll1OK)
{
    map<char, map<char, int>> tabla;

    // Inicializalas
    vector<char> osszesTerminalis = ny.terminalisok;
    osszesTerminalis.push_back(DOLLAR);
    for (char nt : ny.nemTerminalisok)
        for (char t : osszesTerminalis)
            tabla[nt][t] = -1;

    ll1OK = true;

    for (int i = 0; i < (int)ny.szabalyok.size(); i++) {
        const Szabaly& sz = ny.szabalyok[i];
        char bal = sz.balOldal;

        // FIRST(jobbOldal) szamitasa
        set<char> fJobb;
        bool jobbNullable = true;

        if (sz.jobbOldal == string(1, EPS) || sz.jobbOldal.empty()) {
            fJobb.insert(EPS);
        } else {
            for (char c : sz.jobbOldal) {
                set<char> fc = first.count(c) ? first.at(c) : set<char>{};
                for (char x : fc) if (x != EPS) fJobb.insert(x);
                if (fc.find(EPS) == fc.end()) { jobbNullable = false; break; }
            }
            if (jobbNullable) fJobb.insert(EPS);
        }

        // tabla[bal][t] = i minden t in FIRST(jobbOldal) \ {EPS}
        for (char t : fJobb) {
            if (t == EPS) continue;
            if (tabla[bal][t] != -1) {
                cout << "  [KONFLIKTUS] tabla[" << bal << "][" << t
                     << "]: szabaly " << tabla[bal][t]
                     << " es " << i << " is illeszkedik!" << endl;
                ll1OK = false;
            }
            tabla[bal][t] = i;
        }

        // Ha jobbOldal nullable: tabla[bal][t] = i minden t in FOLLOW(bal)
        if (fJobb.count(EPS)) {
            auto it = follow.find(bal);
            if (it != follow.end()) {
                for (char t : it->second) {
                    if (tabla[bal][t] != -1) {
                        cout << "  [KONFLIKTUS] tabla[" << bal << "][" << t
                             << "]: szabaly " << tabla[bal][t]
                             << " es " << i << " is illeszkedik!" << endl;
                        ll1OK = false;
                    }
                    tabla[bal][t] = i;
                }
            }
        }
    }
    return tabla;
}

// -------------------------------------------------------
// Halmazok es tabla kiirasa
// -------------------------------------------------------
void InfoKiir(
    const Nyelvtan& ny,
    const map<char, bool>& nullable,
    const map<char, set<char>>& first,
    const map<char, set<char>>& follow,
    const map<char, map<char, int>>& tabla,
    bool ll1OK)
{
    // Szabalyok
    cout << "========================================" << endl;
    cout << "  Altalanos LL(1) Elemzo - Nyelvtan" << endl;
    cout << "========================================" << endl;
    for (int i = 0; i < (int)ny.szabalyok.size(); i++) {
        const Szabaly& sz = ny.szabalyok[i];
        cout << "  [" << i << "] " << sz.balOldal << " -> "
             << (sz.jobbOldal.empty() || sz.jobbOldal == string(1,EPS)
                 ? "epsilon" : sz.jobbOldal) << endl;
    }
    cout << endl;

    // Nullable
    cout << "NULLABLE:" << endl;
    for (char nt : ny.nemTerminalisok)
        cout << "  " << nt << " : " << (nullable.at(nt) ? "igen" : "nem") << endl;
    cout << endl;

    // FIRST
    cout << "FIRST halmazok:" << endl;
    for (char nt : ny.nemTerminalisok) {
        cout << "  FIRST(" << nt << ") = { ";
        for (char c : first.at(nt))
            cout << (c == EPS ? '@' : c) << " ";
        cout << "}" << endl;
    }
    cout << endl;

    // FOLLOW
    cout << "FOLLOW halmazok:" << endl;
    for (char nt : ny.nemTerminalisok) {
        cout << "  FOLLOW(" << nt << ") = { ";
        auto it = follow.find(nt);
        if (it != follow.end())
            for (char c : it->second)
                cout << (c == DOLLAR ? '$' : c) << " ";
        cout << "}" << endl;
    }
    cout << endl;

    // Tabla
    vector<char> osszesT = ny.terminalisok;
    osszesT.push_back(DOLLAR);

    cout << "Elorejelzesi tabla:" << endl;
    cout << "      ";
    for (char t : osszesT) cout << setw(10) << (t == DOLLAR ? '$' : t);
    cout << endl;
    cout << "  " << string(osszesT.size() * 10 + 4, '-') << endl;

    for (char nt : ny.nemTerminalisok) {
        cout << "  " << nt << "  |";
        for (char t : osszesT) {
            int idx = tabla.at(nt).count(t) ? tabla.at(nt).at(t) : -1;
            if (idx != -1) {
                string cell = string(1, ny.szabalyok[idx].balOldal)
                            + "->" + ny.szabalyok[idx].jobbOldal;
                cout << setw(10) << cell;
            } else {
                cout << setw(10) << "-";
            }
        }
        cout << endl;
    }
    cout << endl;
    cout << "A nyelvtan " << (ll1OK ? "LL(1) - KONFLIKTUS MENTES" : "NEM LL(1) - KONFLIKTUS VAN!")
         << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Tabla-vezerlelt verem alapu LL(1) elemzo
// -------------------------------------------------------
bool Elemez(
    const Nyelvtan& ny,
    const map<char, map<char, int>>& tabla,
    const string& input,
    bool reszletes = true)
{
    string bemeneti = input + DOLLAR;
    size_t pos = 0;

    stack<char> verem;
    verem.push(DOLLAR);
    verem.push(ny.kezdoSzimbulum);

    if (reszletes) {
        cout << "\n--- Elemzes: \"" << input << "\" ---" << endl;
        cout << left
             << setw(22) << "Verem"
             << setw(22) << "Maradeek bemenet"
             << "Akcio" << endl;
        cout << string(70, '-') << endl;
    }

    while (!verem.empty()) {
        char teteje   = verem.top();
        char aktualis = bemeneti[pos];

        if (reszletes) {
            // Verem string
            stack<char> tmp = verem;
            string vs = "";
            while (!tmp.empty()) { vs += tmp.top(); tmp.pop(); }
            string vsFord(vs.rbegin(), vs.rend());
            cout << left
                 << setw(22) << (vsFord.empty() ? "(ures)" : vsFord)
                 << setw(22) << bemeneti.substr(pos);
        }

        // ACCEPT
        if (teteje == DOLLAR && aktualis == DOLLAR) {
            if (reszletes) cout << "ELFOGADAS" << endl;
            return true;
        }

        // Terminal egyeztetes
        if (Terminalis(teteje, ny) || teteje == DOLLAR) {
            if (teteje == aktualis) {
                if (reszletes) cout << "match('" << teteje << "')" << endl;
                verem.pop();
                pos++;
            } else {
                if (reszletes)
                    cout << "HIBA: '" << teteje << "' != '" << aktualis << "'" << endl;
                return false;
            }
            continue;
        }

        // Nem-terminal: tabla alapjan helyettesites
        if (NemTerminalis(teteje, ny)) {
            auto itNT = tabla.find(teteje);
            if (itNT == tabla.end()) {
                if (reszletes) cout << "HIBA: Ismeretlen NT '" << teteje << "'" << endl;
                return false;
            }
            auto itT = itNT->second.find(aktualis);
            if (itT == itNT->second.end() || itT->second == -1) {
                if (reszletes)
                    cout << "HIBA: Nincs tabla bejegyzes ["
                         << teteje << "][" << aktualis << "]" << endl;
                return false;
            }

            int idx = itT->second;
            const Szabaly& sz = ny.szabalyok[idx];

            if (reszletes)
                cout << sz.balOldal << " -> "
                     << (sz.jobbOldal.empty() || sz.jobbOldal == string(1,EPS)
                         ? "epsilon" : sz.jobbOldal)
                     << endl;

            verem.pop();

            // Epsilon szabaly: nem tolunk semmit
            if (!sz.jobbOldal.empty() && sz.jobbOldal[0] != EPS) {
                for (int i = (int)sz.jobbOldal.size() - 1; i >= 0; i--)
                    verem.push(sz.jobbOldal[i]);
            }
            continue;
        }

        if (reszletes) cout << "HIBA: Ismeretlen szimbólum '" << teteje << "'" << endl;
        return false;
    }
    return false;
}

// -------------------------------------------------------
// Automatikus tesztek
// -------------------------------------------------------
void Tesztek(const Nyelvtan& ny, const map<char, map<char, int>>& tabla) {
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
        bool eredmeny = Elemez(ny, tabla, input, false);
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
// Main
// -------------------------------------------------------
int main() {
    // 1. Nyelvtan beallitasa
    Nyelvtan ny = BeepitettNyelvtan();

    // 2. Automatikus szamitasok
    auto nullable = SzamitNullable(ny);
    auto first    = SzamitFIRST(ny, nullable);
    auto follow   = SzamitFOLLOW(ny, first, nullable);

    // 3. Tabla epites
    bool ll1OK = true;
    auto tabla = EpitTabla(ny, first, follow, nullable, ll1OK);

    // 4. Teljes info kiirasa
    InfoKiir(ny, nullable, first, follow, tabla, ll1OK);

    if (!ll1OK) {
        cout << "Figyelmezetes: A nyelvtan nem LL(1), az elemzes hibas eredmenyt adhat!" << endl;
    }

    // 5. Interaktiv mod
    cout << "========================================" << endl;
    cout << "  Interaktiv mod" << endl;
    cout << "========================================" << endl;
    cout << "Nyelvtan: S -> aS | bAc    A -> bAc | d" << endl;
    cout << "Pl. ervenyes bemenetek: bdc, abdc, bbdcc, abbdcc" << endl;
    cout << "Irj 'teszt' az automatikus tesztekhez" << endl;
    cout << "Irj 'quit' a kilepeshez" << endl;
    cout << endl;

    string input;
    while (true) {
        cout << "Adj meg egy bemeneti sztringet: ";
        getline(cin, input);

        if (input == "quit" || input == "exit") break;

        if (input == "teszt") {
            Tesztek(ny, tabla);
            continue;
        }

        bool eredmeny = Elemez(ny, tabla, input, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
