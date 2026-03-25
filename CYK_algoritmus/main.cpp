#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iomanip>

using namespace std;

// -------------------------------------------------------
// CNF Szabaly tipusok
// -------------------------------------------------------

// Terminalis szabaly: A -> a
struct TerminalisSzabaly {
    char balOldal;
    char terminalis;
};

// Binaris szabaly: A -> B C
struct BinarisSzabaly {
    char balOldal;
    char jobbB;
    char jobbC;
};

// -------------------------------------------------------
// CNF Nyelvtan
// -------------------------------------------------------
struct CNFNyelvtan {
    vector<char>             nemTerminalisok;
    vector<char>             terminalisok;
    char                     kezdoSzimbulum;
    vector<TerminalisSzabaly> tSzabalyok;  // A -> a
    vector<BinarisSzabaly>    bSzabalyok;  // A -> B C
};

// -------------------------------------------------------
// Beepitett CNF nyelvtan epitese
// Az eredeti S->aS|bAc, A->bAc|d CNF alakja:
//
//   S  -> A1 S    (a S)
//   S  -> B1 X1   (b A c)
//   A  -> B1 X1   (b A c)
//   A  -> d
//   X1 -> A  C1   (A c)
//   A1 -> a
//   B1 -> b
//   C1 -> c
// -------------------------------------------------------
CNFNyelvtan BeepitettCNF() {
    CNFNyelvtan ny;
    ny.nemTerminalisok = {'S', 'A', 'X', 'P', 'Q', 'R'};
    // X = X1 (Ac seged), P = A1 (a), Q = B1 (b), R = C1 (c)
    ny.terminalisok    = {'a', 'b', 'c', 'd'};
    ny.kezdoSzimbulum  = 'S';

    // Terminalis szabalyok: A -> a
    ny.tSzabalyok = {
        {'A', 'd'},   // A -> d
        {'P', 'a'},   // P(A1) -> a
        {'Q', 'b'},   // Q(B1) -> b
        {'R', 'c'},   // R(C1) -> c
    };

    // Binaris szabalyok: A -> B C
    ny.bSzabalyok = {
        {'S', 'P', 'S'},   // S -> P(a) S      (volt: S -> aS)
        {'S', 'Q', 'X'},   // S -> Q(b) X(Ac)  (volt: S -> bAc)
        {'A', 'Q', 'X'},   // A -> Q(b) X(Ac)  (volt: A -> bAc)
        {'X', 'A', 'R'},   // X -> A R(c)       (seged: Ac)
    };

    return ny;
}

// -------------------------------------------------------
// CYK tabla kiirasa
// -------------------------------------------------------
void TablaKiir(
    const vector<vector<set<char>>>& tabla,
    const string& bemenet,
    int n)
{
    cout << "\nCYK Tabla (tabla[i][j] = NT-k amelyekbol w[i..j] lezezetheto):" << endl;
    cout << string(60, '-') << endl;

    // Fejlec: karakterek
    cout << "       ";
    for (int j = 0; j < n; j++)
        cout << setw(6) << bemenet[j];
    cout << endl;
    cout << "       ";
    for (int j = 0; j < n; j++)
        cout << setw(6) << j;
    cout << endl;
    cout << string(60, '-') << endl;

    // Tabla sorai: hossz szerint (1-tol n-ig)
    for (int hossz = 1; hossz <= n; hossz++) {
        cout << "hossz=" << hossz << " |";
        for (int i = 0; i < n; i++) {
            int j = i + hossz - 1;
            if (j >= n) {
                cout << setw(6) << " ";
                continue;
            }
            // NT-k szep formaban
            string cell = "{";
            for (char nt : tabla[i][j])
                cell += nt;
            cell += "}";
            cout << setw(6) << cell;
        }
        cout << endl;
    }
    cout << string(60, '-') << endl;
}

// -------------------------------------------------------
// Szabalyok kiirasa
// -------------------------------------------------------
void NyelvtanKiir(const CNFNyelvtan& ny) {
    cout << "========================================" << endl;
    cout << "  CNF Nyelvtan (CYK alapja)" << endl;
    cout << "========================================" << endl;
    cout << "Kezdoszimbulum: " << ny.kezdoSzimbulum << endl;
    cout << endl;
    cout << "Eredeti nyelvtan:" << endl;
    cout << "  S -> a S  |  b A c" << endl;
    cout << "  A -> b A c  |  d" << endl;
    cout << endl;
    cout << "CNF szabalyok (binaris):" << endl;
    for (auto& sz : ny.bSzabalyok)
        cout << "  " << sz.balOldal << " -> " << sz.jobbB << " " << sz.jobbC << endl;
    cout << endl;
    cout << "CNF szabalyok (terminalis):" << endl;
    for (auto& sz : ny.tSzabalyok)
        cout << "  " << sz.balOldal << " -> " << sz.terminalis << endl;
    cout << endl;
    cout << "Segedszimbolumok:" << endl;
    cout << "  P = A1 (az 'a' terminalis helyettesitoje)" << endl;
    cout << "  Q = B1 (a 'b' terminalis helyettesitoje)" << endl;
    cout << "  R = C1 (a 'c' terminalis helyettesitoje)" << endl;
    cout << "  X = X1 (A c reszlanchoz)" << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// CYK algoritmus
// -------------------------------------------------------
bool CYK(
    const CNFNyelvtan& ny,
    const string& bemenet,
    bool reszletes = true)
{
    int n = (int)bemenet.size();
    if (n == 0) {
        cout << "Ures bemenet: csak akkor fogadjuk el, ha S -> epsilon letezik." << endl;
        return false;
    }

    // tabla[i][j] = NT-k halmaza amelyekbol bemenet[i..j] levezetheto
    vector<vector<set<char>>> tabla(n, vector<set<char>>(n));

    if (reszletes) {
        cout << "\n--- CYK elemzes: \"" << bemenet << "\" ---" << endl;
        cout << "\n1. LEPES: Terminalis szabalyok alkalmazasa (hossz=1)" << endl;
        cout << string(50, '-') << endl;
    }

    // 1. lepes: hossz = 1, terminalis szabalyok
    for (int i = 0; i < n; i++) {
        char c = bemenet[i];
        for (auto& tsz : ny.tSzabalyok) {
            if (tsz.terminalis == c) {
                tabla[i][i].insert(tsz.balOldal);
            }
        }
        if (reszletes) {
            cout << "  tabla[" << i << "][" << i << "] = '" << c << "' -> {";
            for (char nt : tabla[i][i]) cout << nt;
            cout << "}" << endl;
        }
    }

    // 2. lepes: hossz = 2..n, binaris szabalyok
    if (reszletes) {
        cout << "\n2. LEPES: Binaris szabalyok alkalmazasa (hossz=2.." << n << ")" << endl;
        cout << string(50, '-') << endl;
    }

    for (int hossz = 2; hossz <= n; hossz++) {
        for (int i = 0; i <= n - hossz; i++) {
            int j = i + hossz - 1;

            if (reszletes)
                cout << "\n  tabla[" << i << "][" << j
                     << "] (\"" << bemenet.substr(i, hossz) << "\"):" << endl;

            // Osszes lehetseges hasitas
            for (int k = i; k < j; k++) {
                // Megnezzuk: A -> B C ahol
                // B in tabla[i][k] es C in tabla[k+1][j]
                for (auto& bsz : ny.bSzabalyok) {
                    bool Bvan = tabla[i][k].count(bsz.jobbB) > 0;
                    bool Cvan = tabla[k+1][j].count(bsz.jobbC) > 0;

                    if (Bvan && Cvan) {
                        tabla[i][j].insert(bsz.balOldal);
                        if (reszletes) {
                            cout << "    k=" << k
                                 << ": " << bsz.balOldal
                                 << " -> " << bsz.jobbB
                                 << "[" << i << "," << k << "]"
                                 << " " << bsz.jobbC
                                 << "[" << k+1 << "," << j << "]"
                                 << " -> ILLESZKEDIK" << endl;
                        }
                    }
                }
            }

            if (reszletes) {
                cout << "    Eredmeny: {";
                for (char nt : tabla[i][j]) cout << nt;
                cout << "}" << endl;
            }
        }
    }

    // Tabla kiirasa
    if (reszletes) {
        TablaKiir(tabla, bemenet, n);
    }

    // Elfogadas: S in tabla[0][n-1]
    bool elfogadva = tabla[0][n-1].count(ny.kezdoSzimbulum) > 0;
    return elfogadva;
}

// -------------------------------------------------------
// Automatikus tesztek
// -------------------------------------------------------
void Tesztek(const CNFNyelvtan& ny) {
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
        {"bdc$",     false},
    };

    cout << "\n========================================" << endl;
    cout << "  Automatikus tesztek" << endl;
    cout << "========================================" << endl;

    int helyes = 0;
    for (auto& [input, elvart] : tesztek) {
        bool eredmeny = input.empty() ? false : CYK(ny, input, false);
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
    CNFNyelvtan ny = BeepitettCNF();
    NyelvtanKiir(ny);

    cout << "========================================" << endl;
    cout << "  Interaktiv CYK Elemzo" << endl;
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
            Tesztek(ny);
            continue;
        }

        bool eredmeny = input.empty() ? false : CYK(ny, input, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
