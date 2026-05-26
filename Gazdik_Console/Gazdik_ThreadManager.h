#pragma once
#include <thread>
#include <vector>
#include <map>
#include <memory>
#include <string>
#include "Gazdik_Session.h"
#include "../Gazdik_DLLTCP/Gazdik_ITransport.h"

class Gazdik_ThreadManager {
public:
    static void createWorker(int id, Gazdik_ITransport* netBus);
    static void removeWorker(int id);
    static void broadcastActiveSessions(Gazdik_ITransport* netBus);
    static void checkTimeouts(Gazdik_ITransport* netBus);

    static std::shared_ptr<Gazdik_Session> getSession(int id);
    static std::vector<std::shared_ptr<Gazdik_Session>> getAllSessions();

    static void processMessage(Gazdik_Message& m, Gazdik_ITransport* netBus);

private:
    static std::map<int, std::shared_ptr<Gazdik_Session>> sessions;
    static std::map<int, std::thread> workers;
    static std::mutex managerMtx;

    static void workerLogic(int id, Gazdik_ITransport* netBus);
};