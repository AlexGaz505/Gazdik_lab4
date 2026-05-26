#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include "../Gazdik_DLLTCP/Gazdik_Message.h"

class Gazdik_Session {
private:
    std::queue<Gazdik_Message> messages;
    std::mutex mtx;
    std::condition_variable cv;
    std::chrono::steady_clock::time_point lastActivity;
public:
    int sessionId;

    Gazdik_Session(int id);
    ~Gazdik_Session() = default;

    void addMessage(const Gazdik_Message& m);
    bool getMessage(Gazdik_Message& m);
    void updateActivity();
    bool isTimedOut(int timeoutSeconds);
};