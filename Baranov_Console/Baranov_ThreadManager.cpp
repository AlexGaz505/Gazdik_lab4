#include "Baranov_ThreadManager.h"
#include <fstream>
#include <iostream>
#include <filesystem>
#include <windows.h>
#include <sstream>

std::map<int, std::shared_ptr<Baranov_Session>> Baranov_ThreadManager::sessions;
std::map<int, std::thread> Baranov_ThreadManager::workers;
std::mutex Baranov_ThreadManager::managerMtx;

void Baranov_ThreadManager::processMessage(Baranov_Message& incoming, Baranov_ITransport* netBus) {
    auto session = getSession(incoming.header.senderId);
    if (session) {
        session->updateActivity();
    }

    if (incoming.header.receiverId == BARANOV_ID_SERVER) {
        if (incoming.header.command == CMD_CONNECT) {
            createWorker(incoming.header.senderId, netBus);
            broadcastActiveSessions(netBus);
        }
        else if (incoming.header.command == CMD_DISCONNECT) {
            removeWorker(incoming.header.senderId);
            broadcastActiveSessions(netBus);
        }
        else if (incoming.header.command == CMD_INFO) {
            broadcastActiveSessions(netBus);
        }
    }
    else {
        std::lock_guard<std::mutex> lock(managerMtx);

        if (incoming.header.receiverId == BARANOV_ID_BROADCAST) {
            for (auto& pair : sessions) {
                if (pair.first != incoming.header.senderId) {
                    pair.second->addMessage(incoming);
                }
            }
        }
        else {
            auto it = sessions.find(incoming.header.receiverId);
            if (it != sessions.end()) {
                it->second->addMessage(incoming);
            }
        }
    }
}

void Baranov_ThreadManager::createWorker(int id, Baranov_ITransport* netBus) {
    std::lock_guard<std::mutex> lock(managerMtx);
    auto session = std::make_shared<Baranov_Session>(id);
    sessions[id] = session;
    workers[id] = std::thread(workerLogic, id, netBus);
    std::wcout << L"Поток (Клиент) [" << id << L"] подключен" << std::endl;
}

void Baranov_ThreadManager::removeWorker(int id) {
    std::thread t;
    std::shared_ptr<Baranov_Session> s;

    {
        std::lock_guard<std::mutex> lock(managerMtx);
        if (sessions.find(id) == sessions.end()) return;
        s = sessions[id];
        t = std::move(workers[id]);
        workers.erase(id);
        sessions.erase(id);
    }

    Baranov_Message msg(id, BARANOV_ID_SERVER, CMD_CLOSE);
    s->addMessage(msg);

    if (t.joinable()) {
        t.join();
    }
    std::wcout << L"Поток (Клиент) [" << id << L"] отключен" << std::endl;
}

void Baranov_ThreadManager::broadcastActiveSessions(Baranov_ITransport* netBus) {
    std::vector<std::shared_ptr<Baranov_Session>> activeSessions = getAllSessions();
    std::wstringstream ss;
    for (size_t i = 0; i < activeSessions.size(); ++i) {
        ss << activeSessions[i]->sessionId;
        if (i < activeSessions.size() - 1) ss << L",";
    }
    std::wstring activeStr = ss.str();

    for (const auto& session : activeSessions) {
        Baranov_Message msg(session->sessionId, BARANOV_ID_SERVER, CMD_INFO, activeStr);
        netBus->send(msg);
    }
}

void Baranov_ThreadManager::checkTimeouts(Baranov_ITransport* netBus) {
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        std::vector<int> toRemove;

        for (const auto& session : getAllSessions()) {
            if (session->isTimedOut(60)) {
                toRemove.push_back(session->sessionId);
            }
        }

        bool changed = false;
        for (int id : toRemove) {
            removeWorker(id);
            Baranov_Message closeNetMsg(id, BARANOV_ID_SERVER, CMD_DISCONNECT);
            netBus->send(closeNetMsg);
            changed = true;
        }

        if (changed) {
            broadcastActiveSessions(netBus);
        }
    }
}

std::shared_ptr<Baranov_Session> Baranov_ThreadManager::getSession(int id) {
    std::lock_guard<std::mutex> lock(managerMtx);
    if (sessions.find(id) != sessions.end()) return sessions[id];
    return nullptr;
}

std::vector<std::shared_ptr<Baranov_Session>> Baranov_ThreadManager::getAllSessions() {
    std::lock_guard<std::mutex> lock(managerMtx);
    std::vector<std::shared_ptr<Baranov_Session>> res;
    for (const auto& pair : sessions) {
        res.push_back(pair.second);
    }
    return res;
}

void Baranov_ThreadManager::workerLogic(int id, Baranov_ITransport* netBus) {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::filesystem::path sessionDir = std::filesystem::path(exePath).parent_path() / L"Sessions";

    if (!std::filesystem::exists(sessionDir)) {
        std::filesystem::create_directories(sessionDir);
    }

    bool isWorking = true;
    Baranov_Message msg;
    auto session = getSession(id);
    if (!session) return;

    while (isWorking) {
        if (!session->getMessage(msg)) continue;

        if (msg.header.command == CMD_CLOSE) {
            isWorking = false;
        }
        else if (msg.header.command == CMD_DATA) {
            std::wstring displayMsg = L"От [" + std::to_wstring(msg.header.senderId) + L"]: " + msg.textPayload;

            std::filesystem::path filePath = sessionDir / (std::to_wstring(id) + L".txt");
            std::wofstream outFile(filePath, std::ios::app);
            if (outFile.is_open()) {
                outFile.imbue(std::locale(""));
                outFile << displayMsg << std::endl;
                outFile.close();
            }

            msg.textPayload = displayMsg;
            msg.header.payloadBytes = static_cast<int32_t>(displayMsg.length() * sizeof(wchar_t));
            msg.header.receiverId = id;

            netBus->send(msg);
        }
    }
}