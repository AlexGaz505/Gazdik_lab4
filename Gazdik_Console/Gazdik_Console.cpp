#include <iostream>
#include <thread>
#include "Gazdik_ThreadManager.h"
#include "../Gazdik_DLLTCP/Gazdik_Exports.h"
#include "../Gazdik_DLLTCP/Gazdik_NetTransport.h"

int main() {
    setlocale(LC_ALL, "Russian");
    if (!InitServerNode()) return 1;

    std::wcout << L"Сервер сообщений запущен. Ожидание подключений..." << std::endl;

    Gazdik_NetTransport networkBus;

    std::thread(Gazdik_ThreadManager::checkTimeouts, &networkBus).detach();

    while (true) {
        Gazdik_Message incoming;
        networkBus.receive(incoming);
        Gazdik_ThreadManager::processMessage(incoming, &networkBus);
    }
    return 0;
}