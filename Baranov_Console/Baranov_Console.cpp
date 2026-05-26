#include <iostream>
#include <thread>
#include "Baranov_ThreadManager.h"
#include "../Baranov_DLLTCP/Baranov_Exports.h"
#include "../Baranov_DLLTCP/Baranov_NetTransport.h"

int main() {
    setlocale(LC_ALL, "Russian");
    if (!InitServerNode()) return 1;

    std::wcout << L"Сервер сообщений запущен. Ожидание подключений..." << std::endl;

    Baranov_NetTransport networkBus;

    std::thread(Baranov_ThreadManager::checkTimeouts, &networkBus).detach();

    while (true) {
        Baranov_Message incoming;
        networkBus.receive(incoming);
        Baranov_ThreadManager::processMessage(incoming, &networkBus);
    }
    return 0;
}