#pragma once
#include <string>
#include <cstdint>

enum Gazdik_Cmd {
    CMD_CONNECT = 0,
    CMD_DISCONNECT = 1,
    CMD_INFO = 2,
    CMD_DATA = 3,
    CMD_CLOSE = 4
};

const int GAZDIK_ID_BROADCAST = -1;
const int GAZDIK_ID_SERVER = -2;

struct Gazdik_Header {
    int32_t receiverId;
    int32_t senderId;
    int32_t command;
    int32_t payloadBytes;
};

class Gazdik_Message {
public:
    Gazdik_Header header = { 0 };
    std::wstring textPayload;

    Gazdik_Message() = default;

    Gazdik_Message(int target, int source, int cmd, const std::wstring& text = L"") {
        header.receiverId = target;
        header.senderId = source;
        header.command = cmd;
        header.payloadBytes = static_cast<int32_t>(text.length() * sizeof(wchar_t));
        textPayload = text;
    }
};

struct Gazdik_InteropMessage {
    int32_t to;
    int32_t msgType;
    wchar_t* data;
};