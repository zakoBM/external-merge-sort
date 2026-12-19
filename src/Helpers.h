#pragma once
#include <iostream>
#include <random>
#include "BufferedTape.h"

using namespace std;

bool isZeroRecord(const Student& s) {
    if (s.id != 0)
        return false;
    if (strnlen(s.name, NAME_LEN) != 0)
        return false;
    for (int i = 0; i < YEARS; i++)
        if (s.avgYear[i] != 0.0f)
            return false;
    return true;
}

int isEmpty(const string& binPath) {
    ifstream file(binPath, std::ios::binary | std::ios::ate);
    if (!file) {
        cerr << "ERROR: nie mozna otworzyc pliku binarnego: " << binPath << "\n";
        return true;
    }
    int bytes = static_cast<int>(file.tellg());
    if (bytes <= 0) {
        cerr << "Plik pusty.\n";
        return true;
    }
    return false;
}

int loadFromTXT(const string& txtPath, const string& binPath) {
    ifstream in(txtPath);
    if (!in) {
        cerr << "ERROR: nie mozna otworzyc pliku tekstowego: " << binPath << "\n";
        return 0;
    }

    IOStats stats;
    BufferedTape tape(binPath, true, &stats);
    tape.beginWrite();

    int count = 0;
    Student s;
    string name;

    while (in >> s.id >> name) {
        memset(s.name, 0, NAME_LEN);
        strncpy_s(s.name, NAME_LEN, name.c_str(), _TRUNCATE);
        for (int i = 0; i < YEARS; i++) {
            in >> s.avgYear[i];
            if (!in)
                break;
        }
        if (!in)
            break;

        tape.put(s);
        count++;
    }

    tape.endWrite();
    cout << "Wczytano " << count << " rekordow z " << txtPath << "\n";
    return count;
}

int generateRandom(const string& binPath, int N) {
    mt19937 rng(42);
    uniform_real_distribution<float> dist(2.0f, 5.0f);
    IOStats stats;
    BufferedTape tape(binPath, true, &stats);
    tape.beginWrite();
    for (int i = 1; i <= N; i++) {
        Student s;
        s.id = i;
        snprintf(s.name, NAME_LEN, "Student_%d", i);
        for (int j = 0; j < YEARS; j++)
            s.avgYear[j] = dist(rng);
        tape.put(s);
    }
    tape.endWrite();
    return N;
}

int loadFromKeyboard(const string& binPath, int records_number) {
    IOStats stats;
    BufferedTape tape(binPath, true, &stats);
    tape.beginWrite();

    int count = 0;

    for (int i = 0; i < records_number; i++) {
        Student s;
        cout << "\nRekord " << (i + 1) << ":\n";

        cout << "ID: ";
        cin >> s.id;

        cout << "Imie (bez spacji): ";
        string name;
        cin >> name;

        memset(s.name, 0, NAME_LEN);
        strncpy_s(s.name, NAME_LEN, name.c_str(), _TRUNCATE);

        cout << "Podaj " << YEARS << " ocen rocznych:\n";
        for (int y = 0; y < YEARS; y++) {
            cout << "Ocena rok " << (y + 1) << ": ";
            cin >> s.avgYear[y];
        }

        tape.put(s);
        count++;
    }

    tape.endWrite();

    cout << "Wprowadzono " << count << " rekordow.\n";
    return count;
}

bool exportBinToTxt(const string& binPath, const string& txtPath)
{
    if (isEmpty(binPath)) {
        return 0;
    }

    ofstream out(txtPath);
    if (!out) {
        cerr << "ERROR: nie mozna otworzyc pliku tekstowego: " << txtPath << "\n";
        return false;
    }

    IOStats stats;
    BufferedTape tape(binPath, false, &stats);
    tape.beginRead();

    Student s;
    int count = 0;

    while (tape.get(s)) {

        if (isZeroRecord(s))
            continue;

        out << s.id << " " << std::string(s.name, strnlen(s.name, NAME_LEN));

        for (int i = 0; i < YEARS; i++)
            out << " " << s.avgYear[i];

        out << "\n";
        count++;
    }
    remove(binPath.c_str());

    return true;
}

void showFile(const string& binPath) {
    if (isEmpty(binPath)) {
        return;
    }

    IOStats stats;
    BufferedTape tape(binPath, false, &stats);
    tape.beginRead();

    Student s;

    cout << "----------------------------------------";
    cout << "\n== Zawartosc pliku " << binPath << " ==\n";
    while (tape.get(s)) {
        if (isZeroRecord(s))
            continue;

        cout << setw(4) << s.id << "  "
            << setw(15) << string(s.name, strnlen(s.name, NAME_LEN))
            << "  avg=" << fixed << setprecision(2) << s.computeTotal() << "  [";
        for (int i = 0; i < YEARS; i++) {
            cout << setprecision(2) << s.avgYear[i];
            if (i < YEARS - 1) cout << ", ";
        }
        cout << "]\n";

    }
    cout << "----------------------------------------\n";
}