#pragma once

#ifdef GAZDIK_DLL_EXPORTS
#define GAZDIK_API __declspec(dllexport)
#else
#define GAZDIK_API __declspec(dllimport)
#endif

#include "Gazdik_Message.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

extern "C" {
    GAZDIK_API bool InitServerNode();
    GAZDIK_API bool InitClientNode();
    GAZDIK_API void CloseClientNode();
    GAZDIK_API void SendMessageFromSharp(Gazdik_InteropMessage msg);
    GAZDIK_API BOOL ReceiveMessageFromSharp(Gazdik_InteropMessage* msg);
}