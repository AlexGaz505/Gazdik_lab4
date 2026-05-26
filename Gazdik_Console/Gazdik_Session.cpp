#include "Gazdik_Session.h"

Gazdik_Session::Gazdik_Session(int id) : sessionId(id) {
    updateActivity();
}

void Gazdik_Session::addMessage(const Gazdik_Message& m) {
    std::lock_guard<std::mutex> lock(mtx);
    messages.push(m);
    cv.notify_one();
}

bool Gazdik_Session::getMessage(Gazdik_Message& m) {
    std::unique_lock<std::mutex> lock(mtx);
    cv.wait(lock, [this]() { return !messages.empty(); });

    m = messages.front();
    messages.pop();

    return true;
}

void Gazdik_Session::updateActivity() {
    std::lock_guard<std::mutex> lock(mtx);
    lastActivity = std::chrono::steady_clock::now();
}

bool Gazdik_Session::isTimedOut(int timeoutSeconds) {
    std::lock_guard<std::mutex> lock(mtx);
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now - lastActivity).count() > timeoutSeconds;
}