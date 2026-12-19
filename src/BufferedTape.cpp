#include "BufferedTape.h"
#include <fstream>
#include <cstring>

using namespace std;

int BufferedTape::fileSizeBytes(const std::string& p) {
    std::ifstream file(p, std::ios::binary | std::ios::ate);
    if (!file)
        return 0;
    return static_cast<int>(file.tellg());
}

BufferedTape::BufferedTape(const string& path, bool truncate, IOStats* stats)
    : path(path), file(path, truncate, stats), outPage(PAGE_BYTES), inPage(PAGE_BYTES) {}

void BufferedTape::beginWrite() {
    writeMode = true;
    outPos = 0;
    outPageIdx = 0;
    std::memset(outPage.data(), 0, PAGE_BYTES);
}

bool BufferedTape::put(const Student& st) {
    if (!writeMode)
        return false;
    if (outPos == RECORDS_PER_PAGE) {
        file.writePage(outPageIdx++, outPage.data());
        outPos = 0;
        std::memset(outPage.data(), 0, PAGE_BYTES);
    }
    st.serialize(outPage.data() + outPos * RECORD_BYTES);
    outPos++;
    return true;
}

void BufferedTape::endWrite() {
    if (!writeMode)
        return;
    if (outPos > 0) {
        std::memset(outPage.data() + outPos * RECORD_BYTES,
            0,
            PAGE_BYTES - outPos * RECORD_BYTES);
        file.writePage(outPageIdx++, outPage.data());
    }
    file.flush();
    writeMode = false;
}

void BufferedTape::beginRead(int startPage) {
    readMode = true;
    inPos = RECORDS_PER_PAGE;
    inPageIdx = startPage;

    int bytes = fileSizeBytes(path);
    if (bytes > 0) {
        totalSlots = bytes / RECORD_BYTES;
    }
    slotsRead = 0;
}

bool BufferedTape::get(Student& st) {
    if (!readMode)
        return false;
    if (slotsRead >= totalSlots)
        return false;

    if (inPos == RECORDS_PER_PAGE) {
        file.readPage(inPageIdx++, inPage.data());
        inPos = 0;
    }
    st.deserialize(inPage.data() + inPos * RECORD_BYTES);
    inPos++;
    slotsRead++;
    return true;
}
