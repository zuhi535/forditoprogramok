#include <iostream>
#include <string>
#include <stack>
#include <map>
#include <vector>
#include <iomanip>

using namespace std;

// -------------------------------------------------------
// Tipusok es konstansok
// -------------------------------------------------------

// Specialis szimbolumok
const char EPS    = '@';  // epsilon (ures szoval valo helyettesites)
const char DOLLAR = '$';  // bemenet vege / verem alja

// Egy szabaly: bal oldal + jobb oldal szimbolumlistaja
struct Szabaly {
    char balOldal;
    string jobbOldal; // lehet tobbkarakteres, pl. "bAc"; '@' = epsilon
};

// Az elemzesi tabla: tabla[nemTerminalis][terminalis] = szabaly indexe (-1 ha nincs)
typedef map<char, map<char, int>> ElemzesiTabla;

// -------------------------------------------------------
// Nyelvtan definicio
// -------------------------------------------------------

struct Nyelvtan {
    vector<char>   terminalisok;
    vector<char>   nemTerminalisok;
    char           kezdoSzimbulum;
    vector<Szabaly> szabalyok;
    ElemzesiTabla  tabla;
};

// -------------------------------------------------------
// A beepitett nyelvtan felepitese
//
//   S -> aS   | bAc
//   A -> bAc  | d
//
// FIRST halmazok:
//   FIRST(S) = {a, b}
//   FIRST(A) = {b, d}
//
// FOLLOW halmazok:
//   FOLLOW(S) = {$}
//   FOLLOW(A) = {c}
//
// LL(1) elemzesi tabla:
//        a       b       c       d      $
//   S  [S->aS] [S->bAc]  -       -      -
//   A    -    [A->bAc]   -    [A->d]    -
// -------------------------------------------------------

Nyelvtan BeepitettNyelvtan() {
    Nyelvtan ny;

    ny.terminalisok    = {'a', 'b', 'c', 'd', DOLLAR};
    ny.nemTerminalisok = {'S', 'A'};
    ny.kezdoSzimbulum  = 'S';

    // Szabalyok indexei:
    // 0: S -> aS
    // 1: S -> bAc
    // 2: A -> bAc
    // 3: A -> d
    ny.szabalyok = {
        {'S', "aS"},
        {'S', "bAc"},
        {'A', "bAc"},
        {'A', "d"}
    };

    // Elemzesi tabla feltoltese
    // ny.tabla[nemTerminalis][terminalis] = szabalyindex
    ny.tabla['S']['a'] = 0;  // S -> aS
    ny.tabla['S']['b'] = 1;  // S -> bAc
    ny.tabla['A']['b'] = 2;  // A -> bAc
    ny.tabla['A']['d'] = 3;  // A -> d

    return ny;
}

// -------------------------------------------------------
// Segedfuggvenyek
// -------------------------------------------------------

bool NemTerminalis(char c, const Nyelvtan& ny) {
    for (char nt : ny.nemTerminalisok)
        if (nt == c) return true;
    return false;
}

bool Terminalis(char c, const Nyelvtan& ny) {
    for (char t : ny.terminalisok)
        if (t == c) return true;
    return false;
}

// Verem tartalmanak kiirasa (debughoz)
void VeremKiir(stack<char> v) {
    string s = "";
    while (!v.empty()) {
        s += v.top();
        v.pop();
    }
    // Megforditjuk, hogy alulrol felfelre mutasson
    string fordított(s.rbegin(), s.rend());
    cout << "  Verem: [" << fordított << "]" << endl;
}

// -------------------------------------------------------
// Az altalanos LL(1) elemzo
// -------------------------------------------------------

bool LL1Elemzes(const Nyelvtan& ny, const string& bemenet, bool reszletes = true) {
    // A bemenetet '$'-lel zarjuk le
    string bemeneti = bemenet + DOLLAR;
    size_t pos = 0; // aktualis pozicio a bemenetben

    // Verem inicializalasa: '$' alulra, kezdoszimbulum felulre
    stack<char> verem;
    verem.push(DOLLAR);
    verem.push(ny.kezdoSzimbulum);

    if (reszletes) {
        cout << "\n--- Elemzes lepesenkent ---" << endl;
        cout << left
             << setw(20) << "Verem teteje"
             << setw(20) << "Aktualis bemenet"
             << "Akcio" << endl;
        cout << string(65, '-') << endl;
    }

    while (!verem.empty()) {
        char teteje   = verem.top();
        char aktualis = bemeneti[pos];

        if (reszletes) {
            // Verem megjelenites
            stack<char> tmp = verem;
            string veremStr = "";
            while (!tmp.empty()) { veremStr += tmp.top(); tmp.pop(); }
            string veremFord(veremStr.rbegin(), veremStr.rend());

            cout << left
                 << setw(20) << veremFord
                 << setw(20) << bemeneti.substr(pos)
                 ;
        }

        // 1. eset: mindketto '$' -> elfogadas
        if (teteje == DOLLAR && aktualis == DOLLAR) {
            if (reszletes) cout << "ELFOGADAS" << endl;
            return true;
        }

        // 2. eset: verem teteje terminal -> egyeztetes
        if (Terminalis(teteje, ny) && teteje != DOLLAR) {
            if (teteje == aktualis) {
                if (reszletes) cout << "Egyeztetés: '" << teteje << "'" << endl;
                verem.pop();
                pos++;
            } else {
                if (reszletes) cout << "HIBA: Nem egyezik '" << teteje << "' != '" << aktualis << "'" << endl;
                return false;
            }
            continue;
        }

        // 3. eset: verem teteje nem-terminal -> tabla alapjan helyettesites
        if (NemTerminalis(teteje, ny)) {
            // Keressuk a tablaban
            auto itNT = ny.tabla.find(teteje);
            if (itNT == ny.tabla.end()) {
                if (reszletes) cout << "HIBA: Nincs szabaly '" << teteje << "' nem-terminalisra" << endl;
                return false;
            }
            auto itT = itNT->second.find(aktualis);
            if (itT == itNT->second.end()) {
                if (reszletes) cout << "HIBA: Nincs tabla bejegyzes [" << teteje << "][" << aktualis << "]" << endl;
                return false;
            }

            int szabalyIdx = itT->second;
            const Szabaly& sz = ny.szabalyok[szabalyIdx];

            if (reszletes) {
                cout << sz.balOldal << " -> " << sz.jobbOldal << endl;
            }

            verem.pop();

            // A jobb oldalt forditva toljuk a verembe (hogy balrol jobbra dolgozzuk fel)
            if (sz.jobbOldal[0] != EPS) {
                for (int i = (int)sz.jobbOldal.size() - 1; i >= 0; i--) {
                    verem.push(sz.jobbOldal[i]);
                }
            }
            // Epsilon eseten nem tolunk semmit a verembe
            continue;
        }

        // 4. eset: ismeretlen szimbólum
        if (reszletes) cout << "HIBA: Ismeretlen szimbólum a veremben: '" << teteje << "'" << endl;
        return false;
    }

    return false;
}

// -------------------------------------------------------
// Nyelvtan kiirasa
// -------------------------------------------------------

void NyelvtanKiir(const Nyelvtan& ny) {
    cout << "========================================" << endl;
    cout << "  Beepitett LL(1) Nyelvtan" << endl;
    cout << "========================================" << endl;
    cout << "Kezdoszimbulum: " << ny.kezdoSzimbulum << endl;
    cout << "Szabalyok:" << endl;
    for (size_t i = 0; i < ny.szabalyok.size(); i++) {
        const Szabaly& sz = ny.szabalyok[i];
        cout << "  [" << i << "] " << sz.balOldal << " -> "
             << (sz.jobbOldal[0] == EPS ? "epsilon" : sz.jobbOldal) << endl;
    }
    cout << endl;

    // Elemzesi tabla kiirasa
    cout << "Elemzesi tabla:" << endl;
    cout << "       ";
    for (char t : ny.terminalisok) {
        if (t == DOLLAR) cout << setw(8) << "$";
        else             cout << setw(8) << t;
    }
    cout << endl;
    cout << "  " << string(ny.terminalisok.size() * 8 + 5, '-') << endl;

    for (char nt : ny.nemTerminalisok) {
        cout << "  " << nt << "  |";
        for (char t : ny.terminalisok) {
            auto itNT = ny.tabla.find(nt);
            if (itNT != ny.tabla.end()) {
                auto itT = itNT->second.find(t);
                if (itT != itNT->second.end()) {
                    int idx = itT->second;
                    string cella = string(1, ny.szabalyok[idx].balOldal)
                                 + "->" + ny.szabalyok[idx].jobbOldal;
                    cout << setw(8) << cella;
                } else {
                    cout << setw(8) << "-";
                }
            } else {
                cout << setw(8) << "-";
            }
        }
        cout << endl;
    }
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Tesztek futtatasa
// -------------------------------------------------------

void Tesztek(const Nyelvtan& ny) {
    // Elfogadott bemenetek (a nyelvtan szerinti ervenyes szavak):
    //   "abdc"    -> S->bAc, A->d   : b d c  (a-val kezdve: a + bdc = abdc)
    //   "aabdc"   -> S->aS->a(bAc)->a(b d c)
    //   "abbdcc"  -> S->bAc, A->bAc, A->d
    //   "b d c"   = "bdc" (A->d, S->bAc)
    vector<pair<string, bool>> tesztek = {
        {"abdc",     true},
        {"aabdc",    true},
        {"abbdcc",   true},
        {"aaabdc",   true},
        {"bdc",      true},
        {"bbdcc",    true},
        {"bbbdccc",  true},
        // Hibas bemenetek:
        {"",         false},
        {"abc",      false},
        {"abdd",     false},
        {"bdcc",     false},
        {"x",        false},
    };

    cout << "\n========================================" << endl;
    cout << "  Automatikus tesztek" << endl;
    cout << "========================================" << endl;

    int helyes = 0;
    for (auto& [bemenet, elvart] : tesztek) {
        // Elemzes reszletek nelkul
        bool eredmeny = LL1Elemzes(ny, bemenet, false);
        bool ok = (eredmeny == elvart);
        helyes += ok ? 1 : 0;

        cout << "  Bemenet: \"" << setw(12) << left << bemenet << "\"  "
             << "Eredmeny: " << (eredmeny ? "ELFOGADVA" : "ELUTASITVA")
             << "  Elvart: " << (elvart ? "ELFOGADVA" : "ELUTASITVA")
             << "  " << (ok ? "[OK]" : "[HIBA!]")
             << endl;
    }
    cout << "\n  Sikeres tesztek: " << helyes << "/" << tesztek.size() << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Main
// -------------------------------------------------------

int main() {
    // Nyelvtan felepitese
    Nyelvtan ny = BeepitettNyelvtan();

    // Nyelvtan es tabla kiirasa
    NyelvtanKiir(ny);

    // Interaktiv mod
    cout << "========================================" << endl;
    cout << "  Interaktiv LL(1) Elemzo" << endl;
    cout << "========================================" << endl;
    cout << "Nyelvtan: S -> aS | bAc    A -> bAc | d" << endl;
    cout << "Pl. ervenyes bemenetek: abdc, aabdc, abbdcc, bdc" << endl;
    cout << "Irj 'quit' a kilepeshez, 'teszt' az auto-tesztekhez" << endl;
    cout << endl;

    string bemenet;
    while (true) {
        cout << "Adj meg egy bemeneti sztringet: ";
        getline(cin, bemenet);

        if (bemenet == "quit" || bemenet == "exit") break;

        if (bemenet == "teszt") {
            Tesztek(ny);
            continue;
        }

        bool eredmeny = LL1Elemzes(ny, bemenet, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
