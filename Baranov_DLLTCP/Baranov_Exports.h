#pragma once

#ifdef BARANOV_DLL_EXPORTS
#define BARANOV_API __declspec(dllexport)
#else
#define BARANOV_API __declspec(dllimport)
#endif

#include "Baranov_Message.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

extern "C" {
    BARANOV_API bool InitServerNode();
    BARANOV_API bool InitClientNode();
    BARANOV_API void CloseClientNode();
    BARANOV_API void SendMessageFromSharp(Baranov_InteropMessage msg);
    BARANOV_API BOOL ReceiveMessageFromSharp(Baranov_InteropMessage* msg);
}