#include "pmi/app.h"

#include <windows.h>

namespace pmi {

Monitor::Monitor(SharedMemoryManager& shm) : shm_(shm) {}

Monitor::~Monitor() {
    Stop();
}

void Monitor::Start(LogCallback cb, AckCallback ackCb) {
    if (running_) return;
    cb_ = std::move(cb);
    ackCb_ = std::move(ackCb);
    running_ = true;
    DWORD tid = 0;
    thread_ = CreateThread(nullptr, 0, ThreadProc, this, 0, &tid);
}

void Monitor::Stop() {
    if (!running_) return;
    running_ = false;
    if (thread_) {
        WaitForSingleObject(thread_, 3000);
        CloseHandle(thread_);
        thread_ = nullptr;
    }
}

DWORD WINAPI Monitor::ThreadProc(LPVOID arg) {
    auto* self = (Monitor*)arg;
    self->Run();
    return 0;
}

void Monitor::Run() {
    SharedMemory* shm = shm_.Get();
    if (!shm) return;

    while (running_) {
        LONG w = shm->logWriteIdx;
        LONG r = shm->logReadIdx;
        while (r < w) {
            LogEntry& e = shm->log[r % kMaxLog];
            if (cb_) cb_(e);
            ++r;
        }
        shm->logReadIdx = r;

        LONG aw = shm->ackWriteIdx;
        LONG ar = shm->ackReadIdx;
        while (ar < aw) {
            MessageAck& ack = shm->acks[ar % kMaxAckEntries];
            if (ack.processed && ackCb_) {
                ackCb_(ack);
            }
            ++ar;
        }
        shm->ackReadIdx = ar;

        Sleep(50);
    }
}

} // namespace pmi
