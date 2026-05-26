#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include "../Baranov_DLLTCP/Baranov_Message.h"

class Baranov_Session {
private:
    std::queue<Baranov_Message> messages;
    std::mutex mtx;
    std::condition_variable cv;
    std::chrono::steady_clock::time_point lastActivity;
public:
    int sessionId;

    Baranov_Session(int id);
    ~Baranov_Session() = default;

    void addMessage(const Baranov_Message& m);
    bool getMessage(Baranov_Message& m);
    void updateActivity();
    bool isTimedOut(int timeoutSeconds);
};