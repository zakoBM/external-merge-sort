#include "BlockFile.h"
#include <cstring>
#include <iostream>

using namespace std;

BlockFile::BlockFile(const string& path, bool truncate, IOStats* stats)
    : stats(stats)
{
    if (truncate) {
        ofstream make_empty(path, ios::binary | ios::trunc);
    }

    file.open(path, ios::binary | ios::in | ios::out);
    if (!file) {
        ofstream create(path, ios::binary);
        file.open(path, ios::binary | ios::in | ios::out);
    }
    if (!file)
        cerr << "ERROR: open failed\n";
}

void BlockFile::readPage(int pageIdx, char* buffer) {
    file.seekg(static_cast<streamoff>(pageIdx * PAGE_BYTES), ios::beg);
    file.read(buffer, PAGE_BYTES);
    streamsize got = file.gcount();

    if (got != static_cast<streamsize>(PAGE_BYTES)) {
        if (got > 0)
            memset(buffer + got, 0, PAGE_BYTES - static_cast<int>(got));
        else
            memset(buffer, 0, PAGE_BYTES);
        file.clear();
    }

    if (stats)
        stats->pageReads++;
}

void BlockFile::writePage(int pageIdx, const char* buffer) {
    file.seekp(static_cast<streamoff>(pageIdx * PAGE_BYTES), ios::beg);
    file.write(buffer, PAGE_BYTES);

    if (!file)
        cerr << "ERROR: writePage failed\n";

    if (stats)
        stats->pageWrites++;
}

void BlockFile::flush() {
    file.flush();
}
