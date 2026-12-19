#pragma once
#include <fstream>
#include <string>
#include "Student.h"

struct IOStats {
    int pageReads = 0;
    int pageWrites = 0;
};

constexpr int RECORDS_PER_PAGE = 64;
constexpr int PAGE_BYTES = RECORD_BYTES * RECORDS_PER_PAGE;

class BlockFile {
private:
    std::fstream file;
    IOStats* stats;

public:
    BlockFile(const std::string& path, bool truncate, IOStats* stats);

    void readPage(int pageIdx, char* buffer);
    void writePage(int pageIdx, const char* buffer);
    void flush();
};
