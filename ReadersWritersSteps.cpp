#include "ReadersWriters.h"

namespace syncsim {

std::string ReadersWritersEngine::stepReader(SyncProcess& process) {
    const int slot = process.pid - 1;
    switch (process.pc) {
    case 0:
        if (!mutex_.wait(process)) return "wait(mutex) -> BLOCKED";
        process.insideCritical = true;
        ++process.pc;
        return "wait(mutex) -> granted";
    case 1:
        ++readCount_;
        ++process.pc;
        return "readcount++";
    case 2:
        if (readCount_ == 1) {
            if (!wrt_.wait(process)) return "wait(wrt) -> BLOCKED";
        }
        ++process.pc;
        return readCount_ == 1
            ? "first reader acquired wrt"
            : "not first reader; wrt unchanged";
    case 3:
        signalMutex(process);
        ++process.pc;
        return "signal(mutex)";
    case 4:
        readerActive_[static_cast<std::size_t>(slot)] = true;
        process.insideCritical = true;
        ++process.pc;
        if (activeReaders() > maximumConcurrentReaders_) {
            maximumConcurrentReaders_ = activeReaders();
        }
        return "read database";
    case 5:
        readerActive_[static_cast<std::size_t>(slot)] = false;
        process.insideCritical = false;
        ++process.pc;
        return "finish read";
    case 6:
        if (!mutex_.wait(process)) return "wait(mutex) -> BLOCKED";
        process.insideCritical = true;
        ++process.pc;
        return "wait(mutex) -> granted";
    case 7:
        --readCount_;
        ++process.pc;
        return "readcount--";
    case 8:
        if (readCount_ == 0) {
            signalWriter(process);
            ++process.pc;
            return "last reader signaled wrt";
        }
        ++process.pc;
        return "readers remain; wrt retained";
    default:
        signalMutex(process);
        process.pc = 0;
        return "signal(mutex)";
    }
}

std::string ReadersWritersEngine::stepWriter(SyncProcess& process) {
    switch (process.pc) {
    case 0:
        if (!wrt_.wait(process)) return "wait(wrt) -> BLOCKED";
        ++process.pc;
        return "wait(wrt) -> granted";
    case 1:
        writerInside_ = process.pid;
        process.insideCritical = true;
        ++process.pc;
        return "write database";
    case 2:
        writerInside_ = 0;
        process.insideCritical = false;
        ++process.pc;
        return "finish write";
    default:
        signalWriter(process);
        process.pc = 0;
        return "signal(wrt)";
    }
}

} // namespace syncsim
