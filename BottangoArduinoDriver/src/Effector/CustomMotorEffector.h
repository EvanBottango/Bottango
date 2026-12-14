#pragma once

#include <Arduino.h>
#include "LoopDrivenEffector.h"
#include "../Communication/AbstractMultiMessageOutgoingSource.h"

// -> rPOS,myMotor
// <- OK
// <- sPOS,myMotor,4096
// -> OK
// <- OK
const char REPLY_POSITION[] PROGMEM = "sPOS";

class CustomMotorEffector : public LoopDrivenEffector, public AbstractMultiMessageOutgoingSource
{
public:
    CustomMotorEffector(char *identifier, int minSignal, int maxSignal, int maxSignalSec, int startSignal, bool canReportPosition);
    ~CustomMotorEffector() override;
	virtual void driveOnLoop() override;
    virtual void requestPosition() override;

	virtual void getIdentifier(char* outArray, short arraySize) override;

private:
    void onMultiMessageStart() override;
    bool emitNextChunk() override;
    void cleanUpMultiMessage() override;

	char myIdentifier[9];
    bool canReportPosition;
};