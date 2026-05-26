#define GAZDIK_DLL_EXPORTS
#include "pch.h"
#include "Gazdik_NetTransport.h"
#include <thread>

boost::asio::io_context Gazdik_NetTransport::serverIo;
boost::asio::io_context Gazdik_NetTransport::clientIo;
std::map<int, std::shared_ptr<boost::asio::ip::tcp::socket>> Gazdik_NetTransport::clientTable;
std::mutex Gazdik_NetTransport::globalNetMutex;
std::condition_variable Gazdik_NetTransport::queueCV;
std::queue<Gazdik_Message> Gazdik_NetTransport::messageQueue;
int Gazdik_NetTransport::idGenerator = -1;
std::shared_ptr<boost::asio::ip::tcp::socket> Gazdik_NetTransport::persistentSocket;
std::map<void*, std::shared_ptr<std::mutex>> Gazdik_NetTransport::socketMutexes;
std::mutex Gazdik_NetTransport::socketMutexesLock;

std::shared_ptr<std::mutex> Gazdik_NetTransport::getSocketMutex(void* sockPtr) {
    std::scoped_lock lock(socketMutexesLock);
    if (socketMutexes.find(sockPtr) == socketMutexes.end()) {
        socketMutexes[sockPtr] = std::make_shared<std::mutex>();
    }
    return socketMutexes[sockPtr];
}

void Gazdik_NetTransport::send(Gazdik_Message& m) {
    std::shared_ptr<boost::asio::ip::tcp::socket> sock = directSocket;

    if (!sock && persistentSocket && persistentSocket->is_open()) {
        sock = persistentSocket;
    }

    if (!sock) {
        std::scoped_lock lock(globalNetMutex);
        if (clientTable.find(m.header.receiverId) != clientTable.end()) {
            sock = clientTable[m.header.receiverId];
        }
    }

    if (sock && sock->is_open()) {
        auto sockMutex = getSocketMutex(sock.get());
        std::scoped_lock lock(*sockMutex);

        boost::system::error_code ec;
        boost::asio::write(*sock, boost::asio::buffer(&m.header, sizeof(Gazdik_Header)), ec);
        if (ec) throw boost::system::system_error(ec);
        if (m.header.payloadBytes > 0) {
            boost::asio::write(*sock, boost::asio::buffer(m.textPayload.data(), m.header.payloadBytes), ec);
            if (ec) throw boost::system::system_error(ec);
        }
    }
}

void Gazdik_NetTransport::receive(Gazdik_Message& m) {
    std::shared_ptr<boost::asio::ip::tcp::socket> sock = directSocket;

    if (!sock && persistentSocket && persistentSocket->is_open()) {
        sock = persistentSocket;
    }

    if (sock && sock->is_open()) {
        Gazdik_Header h;
        boost::system::error_code ec;
        boost::asio::read(*sock, boost::asio::buffer(&h, sizeof(h)), ec);
        if (ec) throw boost::system::system_error(ec);

        std::wstring txt = L"";
        if (h.payloadBytes > 0) {
            txt.resize(h.payloadBytes / sizeof(wchar_t));
            boost::asio::read(*sock, boost::asio::buffer(&txt[0], h.payloadBytes), ec);
            if (ec) throw boost::system::system_error(ec);
        }
        m.header = h;
        m.textPayload = txt;
    }
    else {
        std::unique_lock<std::mutex> lock(globalNetMutex);
        queueCV.wait(lock, [] { return !messageQueue.empty(); });
        m = messageQueue.front();
        messageQueue.pop();
    }
}

void Gazdik_NetTransport::ListenProcedure(std::shared_ptr<boost::asio::ip::tcp::socket> sock, int id) {
    try {
        Gazdik_NetTransport transport(sock);
        while (sock->is_open()) {
            Gazdik_Message m;
            transport.receive(m);
            m.header.senderId = id;

            {
                std::scoped_lock lock(globalNetMutex);
                messageQueue.push(m);
            }
            queueCV.notify_one();
        }
    }
    catch (...) {
        boost::system::error_code ec;
        sock->close(ec);

        Gazdik_Message disconnectMsg(0, id, CMD_DISCONNECT, L"");
        disconnectMsg.header.receiverId = GAZDIK_ID_SERVER;

        {
            std::scoped_lock lock(globalNetMutex);
            if (clientTable.find(id) != clientTable.end()) {
                clientTable.erase(id);
            }
            messageQueue.push(disconnectMsg);
        }

        {
            std::scoped_lock lock(socketMutexesLock);
            socketMutexes.erase(sock.get());
        }

        queueCV.notify_one();
    }
}