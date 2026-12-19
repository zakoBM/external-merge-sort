#pragma once
#include <string>
#include <vector>
#include "BlockFile.h"

class BufferedTape {
private:
    std::string path;
    BlockFile file;

    int totalSlots = 0;
    int slotsRead = 0;

    std::vector<char> outPage;
    int outPos = 0;
    int outPageIdx = 0;
    bool writeMode = false;

    std::vector<char> inPage;
    int inPos = 0;
    int inPageIdx = 0;
    bool readMode = false;

    static int fileSizeBytes(const std::string& p);

public:
    BufferedTape(const std::string& path, bool truncate, IOStats* stats);

    void beginWrite();
    bool put(const Student& st);
    void endWrite();

    void beginRead(int startPage = 0);
    bool get(Student& st);
};
