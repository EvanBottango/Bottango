#include "CustomMotorEffector.h"
#include "../System/BottangoCore.h"
#include "../Communication/Outgoing.h"

CustomMotorEffector::CustomMotorEffector(char *identifier, int minSignal, int maxSignal, int maxSignalSec, int startSignal, bool canReportPosition)
    : LoopDrivenEffector(minSignal, maxSignal, maxSignalSec, startSignal), canReportPosition(canReportPosition)
{
    strcpy(myIdentifier, identifier);
    Callbacks::onEffectorRegistered(this);
    if (canReportPosition)
    {
        // Read after the registration callback has initialized the motor.
        currentSignal = Callbacks::getEffectorSignal(this, currentSignal);
        targetSignal = currentSignal;
    }
}

CustomMotorEffector::~CustomMotorEffector()
{
    if (BottangoCore::activeOutgoingMultimessage == this)
    {
        BottangoCore::activeOutgoingMultimessage = nullptr;
    }
}

void CustomMotorEffector::requestPosition()
{
    if (canReportPosition)
    {
        BottangoCore::replaceActiveOutgoingMultimessage(this);
    }
}

void CustomMotorEffector::onMultiMessageStart()
{
}

bool CustomMotorEffector::emitNextChunk()
{
    if (hasEmittedAny())
    {
        // The app acknowledged sPOS and the core sent the final OK. Finish the poll.
        return false;
    }

    // The core acknowledged rPOS. Read the motor and send its position as sPOS.
    int signal = Callbacks::getEffectorSignal(this, currentSignal);
    double signalRange = (double)maxSignal - minSignal;
    double movement = signalRange == 0 ? 0 : ((double)signal - minSignal) / signalRange;
    long position = lround(movement * COMPRESSED_SIGNAL_MAX);

#ifdef RELAY_SUPPORTED
    if (secondary)
    {
        Outgoing::setSecondaryPeerOutgoing(true);
    }
#endif
    Outgoing::printOutputStringPROGMEM(REPLY_POSITION);
    Outgoing::printOutputStringFlash(F(","));
    Outgoing::printOutputStringMem(myIdentifier);
    Outgoing::printOutputStringFlash(F(","));
    Outgoing::printOutputStringMem(position);
    Outgoing::printLine();

#ifdef RELAY_SUPPORTED
    if (secondary)
    {
        Outgoing::setSecondaryPeerOutgoing(false);
    }
#endif

    // Wait for the app to acknowledge sPOS.
    return true;
}

void CustomMotorEffector::cleanUpMultiMessage()
{
#ifdef RELAY_SUPPORTED
    secondary = false;
#endif
}

void CustomMotorEffector::driveOnLoop()
{
    bool didChange = false;
    if (currentSignal != targetSignal)
    {
        currentSignal = targetSignal;
        didChange = true;
    }
    LoopDrivenEffector::driveOnLoop();
    AbstractEffector::callbackOnDriveComplete(currentSignal, didChange);
}

void CustomMotorEffector::getIdentifier(char *outArray, short arraySize)
{
    strcpy(outArray, myIdentifier);
}