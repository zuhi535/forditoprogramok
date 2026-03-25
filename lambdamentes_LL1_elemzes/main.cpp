#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iomanip>

using namespace std;

struct Szabaly {
    char   balOldal;
    string jobbOldal;
};

vector<Szabaly> szabalyok = {
    {'S', "aS"},
    {'S', "bAc"},
    {'A', "bAc"},
    {'A', "d"}
};

vector<char> nemTerminalisok = {'S', 'A'};
vector<char> terminalisok    = {'a', 'b', 'c', 'd'};
char         kezdoSzimbulum  = 'S';

string bemenet;
int    pos;
bool   reszletes;
int    melyiseg;

bool NemTerminalis(char c) {
    for (char nt : nemTerminalisok) if (nt == c) return true;
    return false;
}

bool Terminalis(char c) {
    for (char t : terminalisok) if (t == c) return true;
    return false;
}

char Aktualis() {
    if (pos < (int)bemenet.size()) return bemenet[pos];
    return '$';
}

string Indent() {
    return string(melyiseg * 2, ' ');
}

// -------------------------------------------------------
// Lambdamentesseg ellenorzese
// Egy szabaly lambdas ha a jobb oldala ures string ""
// -------------------------------------------------------
bool LambdamentesCsekk() {
    cout << "========================================" << endl;
    cout << "  Lambdamentesseg ellenorzese" << endl;
    cout << "========================================" << endl;

    bool lambdamentes = true;
    for (auto& sz : szabalyok) {
        if (sz.jobbOldal.empty()) {
            cout << "  [FIGYELMEZETES] Lambda szabaly talalhato: "
                 << sz.balOldal << " -> epsilon" << endl;
            lambdamentes = false;
        } else {
            cout << "  [OK] " << sz.balOldal << " -> " << sz.jobbOldal
                 << "  (nem lambda)" << endl;
        }
    }

    if (lambdamentes) {
        cout << "\n  A nyelvtan LAMBDAMENTES. Az elemzes folytatodik." << endl;
    } else {
        cout << "\n  A nyelvtan NEM lambdamentes! Lambdas szabalyok vannak." << endl;
    }
    cout << "========================================\n" << endl;
    return lambdamentes;
}

// -------------------------------------------------------
// FIRST halmaz szamitasa
// FIRST(X) = azon terminalisok halmaza, amelyekkel X-bol
//            szarmaztathato szoveg kezdodhet
// Lambdamentes esetben nincs epsilon a FIRST-ben
// -------------------------------------------------------
map<char, set<char>> SzamitFIRST() {
    map<char, set<char>> first;

    // Terminalisok FIRST-je onmaguk
    for (char t : terminalisok) first[t].insert(t);

    // Iterativ szamitas amig valtozas tortenik
    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (auto& sz : szabalyok) {
            char bal = sz.balOldal;
            // Lambdamentes esetben: FIRST(A->X1X2...) = FIRST(X1)
            // (csak az elso szimbolum szamit, mert nincs epsilon)
            char elso = sz.jobbOldal[0];
            set<char>& elsoFirst = first[elso];
            for (char c : elsoFirst) {
                if (first[bal].find(c) == first[bal].end()) {
                    first[bal].insert(c);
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
map<char, set<char>> SzamitFOLLOW(const map<char, set<char>>& first) {
    map<char, set<char>> follow;

    // Kezdoszimbulum FOLLOW-ja: { $ }
    follow[kezdoSzimbulum].insert('$');

    bool valtozas = true;
    while (valtozas) {
        valtozas = false;
        for (auto& sz : szabalyok) {
            for (int i = 0; i < (int)sz.jobbOldal.size(); i++) {
                char B = sz.jobbOldal[i];
                if (!NemTerminalis(B)) continue;

                if (i + 1 < (int)sz.jobbOldal.size()) {
                    // Van kovetkezo szimbólum
                    char kovetkezo = sz.jobbOldal[i + 1];
                    // Lambdamentes: FIRST(kovetkezo) megy FOLLOW(B)-be
                    set<char> fKov = first.at(kovetkezo);
                    for (char c : fKov) {
                        if (follow[B].find(c) == follow[B].end()) {
                            follow[B].insert(c);
                            valtozas = true;
                        }
                    }
                } else {
                    // B a jobb oldal vegen van: FOLLOW(bal) subset FOLLOW(B)
                    for (char c : follow[sz.balOldal]) {
                        if (follow[B].find(c) == follow[B].end()) {
                            follow[B].insert(c);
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
// Elorejelzesi tabla epites es kiiras
// tabla[NT][t] = szabalyindex
// -------------------------------------------------------
map<char, map<char, int>> EpitTabla(
    const map<char, set<char>>& first,
    const map<char, set<char>>& follow)
{
    map<char, map<char, int>> tabla;

    // Inicializalas -1-re (nincs bejegyzes)
    for (char nt : nemTerminalisok)
        for (char t : terminalisok)
            tabla[nt][t] = -1;

    bool konfliktus = false;
    for (int i = 0; i < (int)szabalyok.size(); i++) {
        const Szabaly& sz = szabalyok[i];
        char bal = sz.balOldal;
        char elso = sz.jobbOldal[0];

        // FIRST(jobbOldal) -> lambdamentes: csak az elso szimbolum first-je
        set<char> f = first.at(elso);

        for (char t : f) {
            if (Terminalis(t)) {
                if (tabla[bal][t] != -1) {
                    cout << "  [KONFLIKTUS] tabla[" << bal << "]["
                         << t << "] mar foglalt!" << endl;
                    konfliktus = true;
                }
                tabla[bal][t] = i;
            }
        }
    }

    if (!konfliktus) {
        cout << "  A tabla konfliktus-mentes: a nyelvtan LL(1)." << endl;
    }

    return tabla;
}

// -------------------------------------------------------
// Fuggveny deklaraciok (rekurziv leszallas)
// -------------------------------------------------------
bool S(const map<char, map<char, int>>& tabla);
bool A(const map<char, map<char, int>>& tabla);

bool Egyeztet(char elvart) {
    if (Aktualis() == elvart) {
        if (reszletes)
            cout << Indent() << "  match('" << elvart << "') pos=" << pos << endl;
        pos++;
        return true;
    }
    if (reszletes)
        cout << Indent() << "  HIBA: '" << elvart << "' elvart, '"
             << Aktualis() << "' talalhato (pos=" << pos << ")" << endl;
    return false;
}

// -------------------------------------------------------
// S -> a S  |  b A c
// -------------------------------------------------------
bool S(const map<char, map<char, int>>& tabla) {
    melyiseg++;
    if (reszletes)
        cout << Indent() << "S() hivva, lookahead='" << Aktualis() << "'" << endl;

    bool eredmeny = false;
    char la = Aktualis();

    // Tabla alapjan valasztunk szabalyt
    auto itNT = tabla.find('S');
    if (itNT != tabla.end()) {
        auto itT = itNT->second.find(la);
        if (itT != itNT->second.end() && itT->second != -1) {
            int idx = itT->second;
            if (reszletes)
                cout << Indent() << "  Tabla: S -> "
                     << szabalyok[idx].jobbOldal << endl;

            if (idx == 0) {
                // S -> aS
                Egyeztet('a');
                eredmeny = S(tabla);
            } else if (idx == 1) {
                // S -> bAc
                Egyeztet('b');
                if (A(tabla)) eredmeny = Egyeztet('c');
            }
        } else {
            if (reszletes)
                cout << Indent() << "  HIBA: Nincs tabla bejegyzes S['"
                     << la << "']" << endl;
        }
    }

    if (reszletes)
        cout << Indent() << "S() visszater: " << (eredmeny ? "OK" : "HIBA") << endl;
    melyiseg--;
    return eredmeny;
}

// -------------------------------------------------------
// A -> b A c  |  d
// -------------------------------------------------------
bool A(const map<char, map<char, int>>& tabla) {
    melyiseg++;
    if (reszletes)
        cout << Indent() << "A() hivva, lookahead='" << Aktualis() << "'" << endl;

    bool eredmeny = false;
    char la = Aktualis();

    auto itNT = tabla.find('A');
    if (itNT != tabla.end()) {
        auto itT = itNT->second.find(la);
        if (itT != itNT->second.end() && itT->second != -1) {
            int idx = itT->second;
            if (reszletes)
                cout << Indent() << "  Tabla: A -> "
                     << szabalyok[idx].jobbOldal << endl;

            if (idx == 2) {
                // A -> bAc
                Egyeztet('b');
                if (A(tabla)) eredmeny = Egyeztet('c');
            } else if (idx == 3) {
                // A -> d
                eredmeny = Egyeztet('d');
            }
        } else {
            if (reszletes)
                cout << Indent() << "  HIBA: Nincs tabla bejegyzes A['"
                     << la << "']" << endl;
        }
    }

    if (reszletes)
        cout << Indent() << "A() visszater: " << (eredmeny ? "OK" : "HIBA") << endl;
    melyiseg--;
    return eredmeny;
}

// -------------------------------------------------------
// Elemzes inditasa
// -------------------------------------------------------
bool Elemez(const string& input,
            const map<char, map<char, int>>& tabla,
            bool reszl = true)
{
    bemenet   = input;
    pos       = 0;
    melyiseg  = 0;
    reszletes = reszl;

    if (reszletes)
        cout << "\n--- Elemzes: \"" << input << "\" ---" << endl;

    bool eredmeny = S(tabla);

    if (eredmeny && Aktualis() != '$') {
        if (reszletes)
            cout << "HIBA: Feldolgozatlan maradek: \""
                 << bemenet.substr(pos) << "\"" << endl;
        eredmeny = false;
    }
    return eredmeny;
}

// -------------------------------------------------------
// Halmazok es tabla szep kiirasa
// -------------------------------------------------------
void HalmazokKiir(const map<char, set<char>>& first,
                  const map<char, set<char>>& follow,
                  const map<char, map<char, int>>& tabla)
{
    cout << "========================================" << endl;
    cout << "  FIRST es FOLLOW halmazok" << endl;
    cout << "========================================" << endl;
    for (char nt : nemTerminalisok) {
        cout << "  FIRST(" << nt << ") = { ";
        for (char c : first.at(nt)) cout << c << " ";
        cout << "}" << endl;
    }
    cout << endl;
    for (char nt : nemTerminalisok) {
        cout << "  FOLLOW(" << nt << ") = { ";
        auto it = follow.find(nt);
        if (it != follow.end())
            for (char c : it->second) cout << (c == '$' ? '$' : c) << " ";
        cout << "}" << endl;
    }
    cout << endl;

    cout << "Elorejelzesi tabla:" << endl;
    cout << "       ";
    for (char t : terminalisok) cout << setw(9) << t;
    cout << setw(9) << "$" << endl;
    cout << "  " << string(terminalisok.size() * 9 + 11, '-') << endl;

    for (char nt : nemTerminalisok) {
        cout << "  " << nt << "  |";
        for (char t : terminalisok) {
            int idx = tabla.at(nt).count(t) ? tabla.at(nt).at(t) : -1;
            if (idx != -1) {
                string cell = string(1, szabalyok[idx].balOldal)
                            + "->" + szabalyok[idx].jobbOldal;
                cout << setw(9) << cell;
            } else {
                cout << setw(9) << "-";
            }
        }
        cout << setw(9) << "-" << endl;
    }
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Automatikus tesztek
// -------------------------------------------------------
void Tesztek(const map<char, map<char, int>>& tabla) {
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
        bool eredmeny = Elemez(input, tabla, false);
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
    cout << "========================================" << endl;
    cout << "  Lambdamentes LL(1) Elemzo" << endl;
    cout << "========================================" << endl;
    cout << "Szabalyok:" << endl;
    for (int i = 0; i < (int)szabalyok.size(); i++)
        cout << "  [" << i << "] " << szabalyok[i].balOldal
             << " -> " << szabalyok[i].jobbOldal << endl;
    cout << "========================================\n" << endl;

    // 1. Lambdamentesseg ellenorzese
    bool lambdamentes = LambdamentesCsekk();
    if (!lambdamentes) {
        cout << "Az elemzes leall, mert a nyelvtan nem lambdamentes!" << endl;
        return 1;
    }

    // 2. FIRST es FOLLOW szamitasa
    auto first  = SzamitFIRST();
    auto follow = SzamitFOLLOW(first);

    // 3. Elorejelzesi tabla epitese
    cout << "========================================" << endl;
    cout << "  Tabla epitese" << endl;
    cout << "========================================" << endl;
    auto tabla = EpitTabla(first, follow);
    cout << "========================================\n" << endl;

    // 4. Halmazok es tabla kiirasa
    HalmazokKiir(first, follow, tabla);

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
            Tesztek(tabla);
            continue;
        }

        bool eredmeny = Elemez(input, tabla, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
