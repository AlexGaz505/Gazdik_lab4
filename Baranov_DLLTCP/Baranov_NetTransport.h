#pragma once
#include <boost/asio.hpp>
#include <map>
#include <mutex>
#include <memory>
#include <queue>
#include <condition_variable>
#include "Baranov_ITransport.h"
#include "Baranov_Exports.h"

class BARANOV_API Baranov_NetTransport : public Baranov_ITransport {
public:
    static boost::asio::io_context serverIo;
    static boost::asio::io_context clientIo;
    static std::map<int, std::shared_ptr<boost::asio::ip::tcp::socket>> clientTable;
    static std::mutex globalNetMutex;
    static std::condition_variable queueCV;
    static std::queue<Baranov_Message> messageQueue;
    static int idGenerator;
    static std::shared_ptr<boost::asio::ip::tcp::socket> persistentSocket;

    static std::map<void*, std::shared_ptr<std::mutex>> socketMutexes;
    static std::mutex socketMutexesLock;

    std::shared_ptr<boost::asio::ip::tcp::socket> directSocket;

    Baranov_NetTransport() : directSocket(nullptr) {}
    Baranov_NetTransport(std::shared_ptr<boost::asio::ip::tcp::socket> sock) : directSocket(sock) {}

    void send(Baranov_Message& m) override;
    void receive(Baranov_Message& m) override;

    static void ListenProcedure(std::shared_ptr<boost::asio::ip::tcp::socket> sock, int id);
    static std::shared_ptr<std::mutex> getSocketMutex(void* sockPtr);
};