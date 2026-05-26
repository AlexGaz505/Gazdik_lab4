#include "pch.h"
#include "Baranov_Exports.h"
#include "Baranov_NetTransport.h"
#include <thread>
#include <combaseapi.h>

extern "C" {
    __declspec(dllexport) bool InitServerNode() {
        std::thread([]() {
            try {
                boost::asio::ip::tcp::acceptor acc(Baranov_NetTransport::serverIo,
                    boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), 8080));
                while (true) {
                    auto sock = std::make_shared<boost::asio::ip::tcp::socket>(Baranov_NetTransport::serverIo);
                    acc.accept(*sock);
                    int newId;
                    {
                        std::scoped_lock lock(Baranov_NetTransport::globalNetMutex);
                        newId = ++Baranov_NetTransport::idGenerator;
                        Baranov_NetTransport::clientTable[newId] = sock;
                    }
                    std::thread(Baranov_NetTransport::ListenProcedure, sock, newId).detach();
                }
            }
            catch (...) {}
            }).detach();
        return true;
    }

    __declspec(dllexport) bool InitClientNode() {
        if (Baranov_NetTransport::persistentSocket && Baranov_NetTransport::persistentSocket->is_open())
            return true;

        try {
            if (!Baranov_NetTransport::persistentSocket) {
                Baranov_NetTransport::persistentSocket = std::make_shared<boost::asio::ip::tcp::socket>(Baranov_NetTransport::clientIo);
            }

            if (!Baranov_NetTransport::persistentSocket->is_open()) {
                boost::asio::ip::tcp::resolver res(Baranov_NetTransport::clientIo);
                boost::asio::connect(*Baranov_NetTransport::persistentSocket, res.resolve("127.0.0.1", "8080"));
            }
            return true;
        }
        catch (...) {
            if (Baranov_NetTransport::persistentSocket) {
                boost::system::error_code ec;
                Baranov_NetTransport::persistentSocket->close(ec);
            }
            return false;
        }
    }

    __declspec(dllexport) void CloseClientNode() {
        try {
            if (Baranov_NetTransport::persistentSocket && Baranov_NetTransport::persistentSocket->is_open()) {
                boost::system::error_code ec;
                Baranov_NetTransport::persistentSocket->close(ec);
            }
        }
        catch (...) {}
    }

    __declspec(dllexport) void SendMessageFromSharp(Baranov_InteropMessage msg) {
        if (!InitClientNode()) return;

        try {
            std::wstring payload = msg.data ? msg.data : L"";
            Baranov_Message m(msg.to, 0, msg.msgType, payload);
            Baranov_NetTransport netBus(Baranov_NetTransport::persistentSocket);
            netBus.send(m);
        }
        catch (...) {
            CloseClientNode();
        }
    }

    __declspec(dllexport) BOOL ReceiveMessageFromSharp(Baranov_InteropMessage* msg) {
        try {
            if (!Baranov_NetTransport::persistentSocket || !Baranov_NetTransport::persistentSocket->is_open()) {
                return FALSE;
            }

            Baranov_Message m;
            Baranov_NetTransport netBus(Baranov_NetTransport::persistentSocket);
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