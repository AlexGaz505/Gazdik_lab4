#pragma once
#include <string>
#include <cstdint>

enum Baranov_Cmd {
    CMD_CONNECT = 0,
    CMD_DISCONNECT = 1,
    CMD_INFO = 2,
    CMD_DATA = 3,
    CMD_CLOSE = 4
};

const int BARANOV_ID_BROADCAST = -1;
const int BARANOV_ID_SERVER = -2;

struct Baranov_Header {
    int32_t receiverId;
    int32_t senderId;
    int32_t command;
    int32_t payloadBytes;
};

class Baranov_Message {
public:
    Baranov_Header header = { 0 };
    std::wstring textPayload;

    Baranov_Message() = default;

    Baranov_Message(int target, int source, int cmd, const std::wstring& text = L"") {
        header.receiverId = target;
        header.senderId = source;
        header.command = cmd;
        header.payloadBytes = static_cast<int32_t>(text.length() * sizeof(wchar_t));
        textPayload = text;
    }
};

struct Baranov_InteropMessage {
    int32_t to;
    int32_t msgType;
    wchar_t* data;
};