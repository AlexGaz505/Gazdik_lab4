#pragma once
#include <boost/asio.hpp>
#include <map>
#include <mutex>
#include <memory>
#include <queue>
#include <condition_variable>
#include "Gazdik_ITransport.h"
#include "Gazdik_Exports.h"

class GAZDIK_API Gazdik_NetTransport : public Gazdik_ITransport {
public:
    static boost::asio::io_context serverIo;
    static boost::asio::io_context clientIo;
    static std::map<int, std::shared_ptr<boost::asio::ip::tcp::socket>> clientTable;
    static std::mutex globalNetMutex;
    static std::condition_variable queueCV;
    static std::queue<Gazdik_Message> messageQueue;
    static int idGenerator;
    static std::shared_ptr<boost::asio::ip::tcp::socket> persistentSocket;

    static std::map<void*, std::shared_ptr<std::mutex>> socketMutexes;
    static std::mutex socketMutexesLock;

    std::shared_ptr<boost::asio::ip::tcp::socket> directSocket;

    Gazdik_NetTransport() : directSocket(nullptr) {}
    Gazdik_NetTransport(std::shared_ptr<boost::asio::ip::tcp::socket> sock) : directSocket(sock) {}

    void send(Gazdik_Message& m) override;
    void receive(Gazdik_Message& m) override;

    static void ListenProcedure(std::shared_ptr<boost::asio::ip::tcp::socket> sock, int id);
    static std::shared_ptr<std::mutex> getSocketMutex(void* sockPtr);
};