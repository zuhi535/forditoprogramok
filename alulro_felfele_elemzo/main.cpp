#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <iomanip>

using namespace std;

const char DOLLAR = '$';

// -------------------------------------------------------
// Szabaly struktura
// -------------------------------------------------------
struct Szabaly {
    char   balOldal;   // pl. 'S'
    string jobbOldal;  // pl. "aS"
};

// -------------------------------------------------------
// Beepitett nyelvtan
//   0: S -> aS
//   1: S -> bAc
//   2: A -> bAc
//   3: A -> d
// -------------------------------------------------------
vector<Szabaly> szabalyok = {
    {'S', "aS"},
    {'S', "bAc"},
    {'A', "bAc"},
    {'A', "d"}
};

// -------------------------------------------------------
// Segedfuggvenyek
// -------------------------------------------------------

// Verem tartalmanak stringkent visszaadasa (alulrol felfelre)
string VeremString(stack<char> v) {
    string s = "";
    while (!v.empty()) { s += v.top(); v.pop(); }
    return string(s.rbegin(), s.rend());
}

// Ellenorzi, hogy a verem teteje illeszkedik-e a szabaly jobb oldalara
// Ha igen, visszaadja a szabaly indexet, kulonben -1
int TalalReduce(const stack<char>& verem) {
    string vs = VeremString(verem);
    // Leghosszabb illeszkedest keressuk elore (prioritas: hosszabb elore)
    int legjobb = -1;
    int legjobb_hossz = 0;
    for (int i = 0; i < (int)szabalyok.size(); i++) {
        const string& jobb = szabalyok[i].jobbOldal;
        int jLen = (int)jobb.size();
        if ((int)vs.size() >= jLen &&
            vs.substr(vs.size() - jLen) == jobb &&
            jLen > legjobb_hossz)
        {
            legjobb = i;
            legjobb_hossz = jLen;
        }
    }
    return legjobb;
}

// -------------------------------------------------------
// Nyelvtan kiirasa
// -------------------------------------------------------
void NyelvtanKiir() {
    cout << "========================================" << endl;
    cout << "  Beepitett LR(0) Nyelvtan" << endl;
    cout << "========================================" << endl;
    cout << "Kezdoszimbulum: S" << endl;
    cout << "Szabalyok:" << endl;
    for (int i = 0; i < (int)szabalyok.size(); i++) {
        cout << "  [" << i << "] "
             << szabalyok[i].balOldal << " -> "
             << szabalyok[i].jobbOldal << endl;
    }
    cout << "========================================\n" << endl;
}

// -------------------------------------------------------
// Az altalanos LR(0) Shift-Reduce elemzo
// -------------------------------------------------------
bool LR0Elemzes(const string& bemenet, bool reszletes = true) {
    string bemeneti = bemenet + DOLLAR;
    size_t pos = 0;

    stack<char> verem;

    if (reszletes) {
        cout << "\n--- Elemzes lepesenkent ---" << endl;
        cout << left
             << setw(20) << "Verem"
             << setw(20) << "Maradeek bemenet"
             << "Akcio" << endl;
        cout << string(65, '-') << endl;
    }

    int lepesLimit = 200; // vegtelen ciklus ellen
    int lepes = 0;

    while (lepes++ < lepesLimit) {
        char aktualis = bemeneti[pos];
        string vs = VeremString(verem);

        if (reszletes) {
            cout << left
                 << setw(20) << (vs.empty() ? "(ures)" : vs)
                 << setw(20) << bemeneti.substr(pos);
        }

        // ACCEPT feltetel: veremben csak 'S' van es bemenet vege
        if (vs == "S" && aktualis == DOLLAR) {
            if (reszletes) cout << "ELFOGADAS" << endl;
            return true;
        }

        // REDUCE ellenorzes: illeszkedik-e valamelyik szabaly jobb oldala?
        int reduceIdx = TalalReduce(verem);

        if (reduceIdx != -1) {
            const Szabaly& sz = szabalyok[reduceIdx];

            // Levesszuk a jobb oldal karaktereit a veremrol
            for (int i = 0; i < (int)sz.jobbOldal.size(); i++) {
                verem.pop();
            }
            // Feltoljuk a bal oldalt
            verem.push(sz.balOldal);

            if (reszletes) {
                cout << "REDUCE: " << sz.balOldal << " -> " << sz.jobbOldal << endl;
            }
            continue;
        }

        // SHIFT: ha a bemenet nem $, toljuk a veremre
        if (aktualis != DOLLAR) {
            if (reszletes) cout << "SHIFT: '" << aktualis << "'" << endl;
            verem.push(aktualis);
            pos++;
            continue;
        }

        // Ha ide jutunk: hiba
        if (reszletes) {
            cout << "HIBA: Nem lehetseges sem SHIFT, sem REDUCE" << endl;
        }
        return false;
    }

    if (reszletes) cout << "HIBA: Tulleptuk a lepes limitet (vegtelen ciklus?)" << endl;
    return false;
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
    for (auto& [bemenet, elvart] : tesztek) {
        bool eredmeny = LR0Elemzes(bemenet, false);
        bool ok = (eredmeny == elvart);
        helyes += ok ? 1 : 0;

        cout << "  Bemenet: \"" << setw(12) << left << bemenet << "\"  "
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
    cout << "  Interaktiv LR(0) Alulrol-Felfelre Elemzo" << endl;
    cout << "========================================" << endl;
    cout << "Nyelvtan: S -> aS | bAc    A -> bAc | d" << endl;
    cout << "Pl. ervenyes bemenetek: bdc, abdc, bbdcc, abbdcc" << endl;
    cout << "Irj 'teszt' az automatikus tesztekhez" << endl;
    cout << "Irj 'quit' a kilepeshez" << endl;
    cout << endl;

    string bemenet;
    while (true) {
        cout << "Adj meg egy bemeneti sztringet: ";
        getline(cin, bemenet);

        if (bemenet == "quit" || bemenet == "exit") break;

        if (bemenet == "teszt") {
            Tesztek();
            continue;
        }

        bool eredmeny = LR0Elemzes(bemenet, true);
        cout << "\nEredmeny: " << (eredmeny ? "✓ ELFOGADVA" : "✗ ELUTASITVA") << "\n" << endl;
    }

    return 0;
}
