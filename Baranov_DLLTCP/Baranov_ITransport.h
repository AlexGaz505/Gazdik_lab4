#pragma once
#include "Baranov_Message.h"
#include "Baranov_Exports.h"

class BARANOV_API Baranov_ITransport {
public:
    virtual void send(Baranov_Message& m) = 0;
    virtual void receive(Baranov_Message& m) = 0;
    virtual ~Baranov_ITransport() = default;
};