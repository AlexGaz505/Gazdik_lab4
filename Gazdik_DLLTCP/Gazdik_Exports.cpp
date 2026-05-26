#include "pch.h"
#include "Gazdik_Exports.h"
#include "Gazdik_NetTransport.h"
#include <thread>
#include <combaseapi.h>

extern "C" {
    __declspec(dllexport) bool InitServerNode() {
        std::thread([]() {
            try {
                boost::asio::ip::tcp::acceptor acc(Gazdik_NetTransport::serverIo,
                    boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), 8080));
                while (true) {
                    auto sock = std::make_shared<boost::asio::ip::tcp::socket>(Gazdik_NetTransport::serverIo);
                    acc.accept(*sock);
                    int newId;
                    {
                        std::scoped_lock lock(Gazdik_NetTransport::globalNetMutex);
                        newId = ++Gazdik_NetTransport::idGenerator;
                        Gazdik_NetTransport::clientTable[newId] = sock;
                    }
                    std::thread(Gazdik_NetTransport::ListenProcedure, sock, newId).detach();
                }
            }
            catch (...) {}
            }).detach();
        return true;
    }

    __declspec(dllexport) bool InitClientNode() {
        if (Gazdik_NetTransport::persistentSocket && Gazdik_NetTransport::persistentSocket->is_open())
            return true;

        try {
            if (!Gazdik_NetTransport::persistentSocket) {
                Gazdik_NetTransport::persistentSocket = std::make_shared<boost::asio::ip::tcp::socket>(Gazdik_NetTransport::clientIo);
            }

            if (!Gazdik_NetTransport::persistentSocket->is_open()) {
                boost::asio::ip::tcp::resolver res(Gazdik_NetTransport::clientIo);
                boost::asio::connect(*Gazdik_NetTransport::persistentSocket, res.resolve("127.0.0.1", "8080"));
            }
            return true;
        }
        catch (...) {
            if (Gazdik_NetTransport::persistentSocket) {
                boost::system::error_code ec;
                Gazdik_NetTransport::persistentSocket->close(ec);
            }
            return false;
        }
    }

    __declspec(dllexport) void CloseClientNode() {
        try {
            if (Gazdik_NetTransport::persistentSocket && Gazdik_NetTransport::persistentSocket->is_open()) {
                boost::system::error_code ec;
                Gazdik_NetTransport::persistentSocket->close(ec);
            }
        }
        catch (...) {}
    }

    __declspec(dllexport) void SendMessageFromSharp(Gazdik_InteropMessage msg) {
        if (!InitClientNode()) return;

        try {
            std::wstring payload = msg.data ? msg.data : L"";
            Gazdik_Message m(msg.to, 0, msg.msgType, payload);
            Gazdik_NetTransport netBus(Gazdik_NetTransport::persistentSocket);
            netBus.send(m);
        }
        catch (...) {
            CloseClientNode();
        }
    }

    __declspec(dllexport) BOOL ReceiveMessageFromSharp(Gazdik_InteropMessage* msg) {
        try {
            if (!Gazdik_NetTransport::persistentSocket || !Gazdik_NetTransport::persistentSocket->is_open()) {
                return FALSE;
            }

            Gazdik_Message m;
            Gazdik_NetTransport netBus(Gazdik_NetTransport::persistentSocket);
            netBus.receive(m);

            msg->to = m.header.receiverId;
            msg->msgType = m.header.command;

            if (msg->msgType == CMD_DISCONNECT) {
                CloseClientNode();
                return FALSE;
            }

            size_t sizeInBytes = (m.textPayload.length() + 1) * sizeof(wchar_t);
            wchar_t* buffer = (wchar_t*)CoTaskMemAlloc(sizeInBytes);

            if (!buffer) return FALSE;

            wcscpy_s(buffer, m.textPayload.length() + 1, m.textPayload.c_str());
            msg->data = buffer;

            return TRUE;
        }
        catch (...) {
            CloseClientNode();
            return FALSE;
        }
    }
}