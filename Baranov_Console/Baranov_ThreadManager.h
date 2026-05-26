#pragma once
#include <thread>
#include <vector>
#include <map>
#include <memory>
#include <string>
#include "Baranov_Session.h"
#include "../Baranov_DLLTCP/Baranov_ITransport.h"

class Baranov_ThreadManager {
public:
    static void createWorker(int id, Baranov_ITransport* netBus);
    static void removeWorker(int id);
    static void broadcastActiveSessions(Baranov_ITransport* netBus);
    static void checkTimeouts(Baranov_ITransport* netBus);

    static std::shared_ptr<Baranov_Session> getSession(int id);
    static std::vector<std::shared_ptr<Baranov_Session>> getAllSessions();

    static void processMessage(Baranov_Message& m, Baranov_ITransport* netBus);

private:
    static std::map<int, std::shared_ptr<Baranov_Session>> sessions;
    static std::map<int, std::thread> workers;
    static std::mutex managerMtx;

    static void workerLogic(int id, Baranov_ITransport* netBus);
};