#pragma once
#include "Gazdik_Message.h"
#include "Gazdik_Exports.h"

class GAZDIK_API Gazdik_ITransport {
public:
    virtual void send(Gazdik_Message& m) = 0;
    virtual void receive(Gazdik_Message& m) = 0;
    virtual ~Gazdik_ITransport() = default;
};