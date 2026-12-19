#include <iostream>
#include <algorithm>
#include <random>
#include <iomanip>
#include <queue>
#include "BufferedTape.h"
#include "Helpers.h"

using namespace std;

// Stage 1
struct RunInfo {
    string path;
    int records;
};

vector<RunInfo> createInitialRuns(const string& inputBin, IOStats& stats, int buffer_number, int records_number) {
    vector<RunInfo> runs;

    if (isEmpty(inputBin)) {
        return runs;
    }

    cout << "\n== Tworzenie serii poczatkowych ==\n";

    BufferedTape tape_in(inputBin, false, &stats);
    tape_in.beginRead();

    vector<Student> buffer;
    buffer.reserve(buffer_number * RECORDS_PER_PAGE);

    int processed = 0;
    int runIndex = 1;

    while (processed < records_number) {
        buffer.clear();

        for (int i = 0; i < buffer_number * RECORDS_PER_PAGE && processed < records_number; i++, processed++) {
            Student s;
            if (!tape_in.get(s)) 
                break;
            if (!isZeroRecord(s)) 
                buffer.push_back(s);
        }

        if (buffer.empty()) 
            break;

        sort(buffer.begin(), buffer.end());

        string outPath = "run_0_" + to_string(runIndex++) + ".bin";
        BufferedTape tape_out(outPath, true, &stats);
        tape_out.beginWrite();
        for (auto& r : buffer)
            tape_out.put(r);
        tape_out.endWrite();

        runs.push_back({ outPath, static_cast<int>(buffer.size()) });

        cout << "-- " << outPath << " (" << buffer.size() << " rekordow)\n";
    }

    cout << "Utworzono " << runs.size() << " serii poczatkowych" << "\n";

    return runs;
}


// Stage 2
struct RunBuffer {
    BufferedTape* tape = nullptr;   
    vector<Student> buf;       
    int pos = 0;                   
    int size = 0;                   
    int remaining = 0;              

    const Student& current() const {
        return buf[pos];
    }

    bool refillBuffer() {
        buf.clear();
        pos = 0;
        size = 0;

        if (remaining <= 0 || tape == nullptr) 
            return false;

        int toRead = min(RECORDS_PER_PAGE, remaining);
        Student s;
        for (int i = 0; i < toRead; i++) {
            if (!tape->get(s)) 
                break;  
            if (isZeroRecord(s)) {
                i--;                     
                continue;
            }
            buf.push_back(s);
        }

        size = buf.size();
        remaining -= size;
        return (size > 0);
    }

    bool nextRecord() {
        pos++;
        if (pos < size) 
            return true;   

        return refillBuffer();
    }

    void flushOut() {
        for (int i = 0; i < buf.size(); i++) {
            tape->put(buf[i]);
        }
        buf.clear();
    }
};

struct HeapNode {
    Student s;
    int runIndex;
};

struct HeapCmp {
    bool operator()(const HeapNode& a, const HeapNode& b) const {
        return b.s < a.s;
    }
};

RunInfo mergeGroup(const vector<RunInfo>& group, int phaseIdx, int groupIdx, int buffer_number, IOStats& stats)
{
    int groups_number = group.size();

    vector<RunBuffer> buffers(groups_number + 1);

    for (int i = 0; i < groups_number; i++) {
        BufferedTape* tape = new BufferedTape(group[i].path, false, &stats);
        tape->beginRead();

        buffers[i].tape = tape;
        buffers[i].remaining = group[i].records;
        buffers[i].buf.reserve(RECORDS_PER_PAGE);
        buffers[i].refillBuffer();
    }

    string outPath = "run_" + to_string(phaseIdx) + "_" + to_string(groupIdx) + ".bin";
    buffers[groups_number].tape = new BufferedTape(outPath, true, &stats);;
    buffers[groups_number].tape->beginWrite();
    buffers[groups_number].buf.reserve(RECORDS_PER_PAGE);

    priority_queue<HeapNode, vector<HeapNode>, HeapCmp> pq;

    for (int i = 0; i < groups_number; i++) {
        HeapNode node;
        node.s = buffers[i].current();
        node.runIndex = i;
        pq.push(node);
    }

    int written = 0;

    while (!pq.empty()) {
        HeapNode top = pq.top();
        pq.pop();

        int idx = top.runIndex;

        buffers[groups_number].buf.push_back(top.s);
        written++;

        if (buffers[groups_number].buf.size() == RECORDS_PER_PAGE) {
            buffers[groups_number].flushOut();
        }

        if (buffers[idx].nextRecord()) {
            HeapNode next;
            next.s = buffers[idx].current();
            next.runIndex = idx;
            pq.push(next);
        }
    }

    if (!buffers[groups_number].buf.empty())
        buffers[groups_number].flushOut();
    buffers[groups_number].tape->endWrite();

    for (int i = 0; i < groups_number + 1; i++) {
        delete buffers[i].tape;
    }

    for (int i = 0; i < groups_number; i++) {
        remove(group[i].path.c_str());
    }

    return { outPath, written };
}

vector<RunInfo> mergePhase(const vector<RunInfo>& runs, int phaseIdx, int buffer_number, IOStats& stats)
{
    vector<RunInfo> newRuns;

    int inputBuffers_number = buffer_number - 1;

    for (int i = 0; i < runs.size(); i += inputBuffers_number) {
        int j = min(static_cast<size_t>(i + inputBuffers_number), runs.size());
        vector<RunInfo> group(runs.begin() + i, runs.begin() + j);

        if (group.size() == 1) {
            newRuns.push_back(group[0]);
        }
        else {
            RunInfo merged = mergeGroup(group, phaseIdx, i / inputBuffers_number, buffer_number, stats);
            newRuns.push_back(merged);
        }
    }

    cout << "\n== Po cyklu " << phaseIdx << " (serii: " << newRuns.size() << ") ==\n";
    for (int i = 0; i < newRuns.size(); i++) {
        cout << "-- " << newRuns[i].path << " (" << newRuns[i].records << " rekordow)\n";
    }

    return newRuns;
}


string mergeSortBigBuffers(const string& inputPath, int buffer_number, int records_number, bool show)
{
    IOStats stats;
    vector<RunInfo> runs = createInitialRuns(inputPath, stats, buffer_number, records_number);
    cout << "I/O stron: R=" << stats.pageReads << ", W=" << stats.pageWrites << "\n";
    if (show) {
        for (int i = 0; i < runs.size(); i++) {
            showFile(runs[i].path);
        }
    }

    int phase = 1;
    while (runs.size() > 1) {
        runs = mergePhase(runs, phase, buffer_number, stats);
        phase++;
        if (show) {
            for (int i = 0; i < runs.size(); i++) {
                showFile(runs[i].path);
            }
        }
    }

    string outPath;
    outPath = runs.front().path;

    cout << "\n== Sortowanie zakonczone ==\n";
    cout << "Wynikowy plik: " << outPath << "\n";
    cout << "Liczba cykli scalenia: " << phase - 1 << "\n";
    cout << "I/O stron: R=" << stats.pageReads << ", W=" << stats.pageWrites << "\n";

    return outPath;
}

void theoreticalValues(int N, int b, int n) {
    const long long pages = (static_cast<long long>(N) + b - 1) / b;
    const long long initialRuns = (pages + n - 1) / n;
    const int fanIn = n - 1;

    int mergePasses = 0;
    long long remainingRuns = initialRuns;
    while (remainingRuns > 1) {
        remainingRuns = (remainingRuns + fanIn - 1) / fanIn;
        ++mergePasses;
    }

    cout << "\n== Wartosci Teoretyczne ==\n";
    cout << "Liczba serii po Fazie pierwszej: " << initialRuns << endl;
    cout << "Koszt Fazy pierwszej: " << 2 * pages << endl;
    cout << "Liczba cykli w Fazie drugiej: " << mergePasses << endl;
    // The full-pass estimate assumes all pages are read and written in every pass.
    cout << "Szacowany calkowity koszt sortowania: " << 2 * pages * (mergePasses + 1) << endl;
}

void startSort(int records_number, int buffers_number, bool showResult, bool showStages) {
    if (records_number <= 0 || buffers_number < 3) {
        cerr << "ERROR: podaj co najmniej 1 rekord i 3 bufory.\n";
        return;
    }

    if (showResult) {
        showFile("input.bin");
    }

    string result = mergeSortBigBuffers("input.bin", buffers_number, records_number, showStages);

    theoreticalValues(records_number, RECORDS_PER_PAGE, buffers_number);

    if (showResult) {
        showFile(result);
    }

    exportBinToTxt(result, "result.txt");
   
}

int main(int argc, char* argv[]) {
    int records_number = 1000;
    int buffers_number = 10;
    bool showResult = false;
    bool showStages = false;

    if (argc >= 4 && string(argv[1]) == "f") {
        records_number = loadFromTXT(string(argv[2]), "input.bin");
        buffers_number = stoi(argv[3]);
        if (argc > 4 && string(argv[4]) == "y") {
            showResult = true;
        }
        if (argc > 5 && string(argv[5]) == "y") {
            showStages = true;
        }
        startSort(records_number, buffers_number, showResult, showStages);
    }
    if (argc >= 4 && string(argv[1]) == "g") {
        records_number = stoi(argv[2]);
        generateRandom("input.bin", records_number);
        buffers_number = stoi(argv[3]);
        if (argc > 4 && string(argv[4]) == "y") {
            showResult = true;
        }
        if (argc > 5 && string(argv[5]) == "y") {
            showStages = true;
        }
        startSort(records_number, buffers_number, showResult, showStages);
    }
    if (argc >= 4 && string(argv[1]) == "k") {
        records_number = stoi(argv[2]);
        loadFromKeyboard("input.bin", records_number);
        buffers_number = stoi(argv[3]);
        if (argc > 4 && string(argv[4]) == "y") {
            showResult = true;
        }
        if (argc > 5 && string(argv[5]) == "y") {
            showStages = true;
        }
        startSort(records_number, buffers_number, showResult, showStages);
    }
    if (argc == 2 && string(argv[1]) == "h") {
        cout << "Load data from file:     f file_name buffers_number opt_show_result(y) opt_show_stages(y)" << endl;
        cout << "Generate data:           g how_many_records buffers_number opt_show_result(y) opt_show_stages(y)" << endl;
        cout << "Load data from keyboard: k how_many_records buffers_number opt_show_result(y) opt_show_stages(y)" << endl;
        cout << "Help:                    h" << endl;
    }

    return 0;
}

/*
int main() {
    int buffers_number = 10;
    int records_number = 1000;

    for (int i = 128; i <= 262144; i *= 2) {
        generateRandom("input.bin", i);

        string result = mergeSortBigBuffers("input.bin", buffers_number, i, false);

        theoreticalValues(i, RECORDS_PER_PAGE, buffers_number);
    }
}
*/

