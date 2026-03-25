#include <iostream>
#include <string>
#include <vector>
#include <iomanip>

using namespace std;

// -------------------------------------------------------
// Globalis elemzesi allapot
// -------------------------------------------------------
string bemenet;       // az elemzendo szoveg
int    pos;           // aktualis pozicio
bool   reszletes;     // lepsenkenti kiiras be/ki
int    melyiseg;      // rekurzios melyseg (indentaciohoz)

// -------------------------------------------------------
// Segedfuggvenyek
// -------------------------------------------------------

// Aktualis karakter visszaadasa (lookahead)
char Aktualis() {
    if (pos < (int)bemenet.size()) return bemenet[pos];
    return '$'; // bemenet vege
}

// Indentacio a rekurzios melyseg alapjan
string Indent() {
    return string(melyiseg * 2, ' ');
}

// Fuggveny deklaraciok
bool S();
bool A();

// Terminal egyeztetese: ha az aktualis karakter == elvart, lepunk egyet
bool Egyeztet(char elvart) {
    if (Aktualis() == elvart) {
        if (reszletes) {
            cout << Indent() << "  match('" << elvart << "') -- pozicio: " << pos << endl;
        }
        pos++;
        return true;
    }
    if (reszletes) {
        cout << Indent() << "  HIBA: '" << elvart << "' elvart, de '"
             << Aktualis() << "' talalhato (pozicio: " << pos << ")" << endl;
    }
    return false;
}

// -------------------------------------------------------
// S -> a S  |  b A c
// -------------------------------------------------------
bool S() {
    melyiseg++;
    if (reszletes) cout << Indent() << "S() hivva, lookahead='" << Aktualis() << "'" << endl;

    bool eredmeny = false;

    if (Aktualis() == 'a') {
        // S -> a S
        if (reszletes) cout << Indent() << "  Szabaly: S -> a S" << endl;
        Egyeztet('a');
        eredmeny = S();

    } else if (Aktualis() == 'b') {
        // S -> b A c
        if (reszletes) cout << Indent() << "  Szabaly: S -> b A c" << endl;
        Egyeztet('b');
        if (A()) {
            eredmeny = Egyeztet('c');
        }

    } else {
        if (reszletes) {
            cout << Indent() << "  HIBA: S nem tud illeszkedni '"
                 << Aktualis() << "' karakterre" << endl;
        }
        eredmeny = false;
    }

    if (reszletes) cout << Indent() << "S() visszater: " << (eredmeny ? "OK" : "HIBA") << endl;
    melyiseg--;
    return eredmeny;
}

// -------------------------------------------------------
// A -> b A c  |  d
// -------------------------------------------------------
bool A() {
    melyiseg++;
    if (reszletes) cout << Indent() << "A() hivva, lookahead='" << Aktualis() << "'" << endl;

    bool eredmeny = false;

    if (Aktualis() == 'b') {
        // A -> b A c
        if (reszletes) cout << Indent() << "  Szabaly: A -> b A c" << endl;
        Egyeztet('b');
        if (A()) {
            eredmeny = Egyeztet('c');
        }

    } else if (Aktualis() == 'd') {
        // A -> d
        if (reszletes) cout << Indent() << "  Szabaly: A -> d" << endl;
        eredmeny = Egyeztet('d');

    } else {
        if (reszletes) {
            cout << Indent() << "  HIBA: A nem tud illeszkedni '"
                 << Aktualis() << "' karakterre" << endl;
        }
        eredmeny = false;
    }

    if (reszletes) cout << Indent() << "A() visszater: " << (eredmeny ? "OK" : "HIBA") << endl;
    melyiseg--;
    return eredmeny;
}

// -------------------------------------------------------
// Elemzes inditasa
// -------------------------------------------------------
bool Elemez(const string& input, bool reszl = true) {
    bemenet  = input;
    pos      = 0;
    melyiseg = 0;
    reszletes = reszl;

    if (reszletes) {
        cout << "\n--- Elemzes: \"" << input << "\" ---" << endl;
    }

    bool eredmeny = S();

    // Csak akkor fogadjuk el, ha a teljes bemenetet feldolgoztuk
    if (eredmeny && Aktualis() != '$') {
        if (reszletes) {
            cout << "HIBA: Maradek bemenet feldolgozatlan: \""
                 << bemenet.substr(pos) << "\"" << endl;
        }
        eredmeny = false;
    }

    return eredmeny;
}

// -------------------------------------------------------
// Nyelvtan es FIRST/FOLLOW tablak kiirasa
// -------------------------------------------------------
void NyelvtanKiir() {
    cout << "========================================" << endl;
    cout << "  Egyszeru LL(1) Elemzo" << endl;
    cout << "========================================" << endl;
    cout << "Szabalyok:" << endl;
    cout << "  [0] S -> a S" << endl;
    cout << "  [1] S -> b A c" << endl;
    cout << "  [2] A -> b A c" << endl;
    cout << "  [3] A -> d" << endl;
    cout << endl;
    cout << "FIRST halmazok:" << endl;
    cout << "  FIRST(S) = { a, b }" << endl;
    cout << "  FIRST(A) = { b, d }" << endl;
    cout << endl;
    cout << "FOLLOW halmazok:" << endl;
    cout << "  FOLLOW(S) = { $ }" << endl;
    cout << "  FOLLOW(A) = { c }" << endl;
    cout << endl;
    cout << "Elorejelzesi tabla:" << endl;
    cout << "       " << setw(10) << "a"
                      << setw(10) << "b"
                      << setw(10) << "c"
                      << setw(10) << "d"
                      << setw(10) << "$" << endl;
    cout << "  " << string(52, '-') << endl;
    cout << "  S  |" << setw(10) << "S->aS"
                     << setw(10) << "S->bAc"
                     << setw(10) << "-"
                     << setw(10) << "-"
                     << setw(10) << "-" << endl;
    cout << "  A  |" << setw(10) << "-"
                     << setw(10) << "A->bAc"
                     << setw(10) << "-"
                     << setw(10) << "A->d"
                     << setw(10) << "-" << endl;
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Automatikus tesztek
// -------------------------------------------------------
void Tesztek() {
    vector<pair<string, bool>> tesztek = {
        // Ervenyes bemenetek
        {"bdc",      true},
        {"abdc",     true},
        {"aabdc",    true},
        {"aaabdc",   true},
        {"bbdcc",    true},
        {"bbbdccc",  true},
        {"abbdcc",   true},
        // Hibas bemenetek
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
        bool eredmeny = Elemez(input, false);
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
    NyelvtanKiir();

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
            Tesztek();
            continue;
        }

        bool eredmeny = Elemez(input, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
