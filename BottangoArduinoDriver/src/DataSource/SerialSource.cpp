#include "SerialSource.h"
#include "../Communication/OutgoingR.h"
#include "../Communication/BasicCommands.h"
#include "../Services/ServiceFactory.h"
#include "../Services/StatusLights.h"

void SerialSource::init()
{
	resetBuffer();

	Serial.begin(BAUD_RATE);

	// @Evan: Reminder: The "R" in "OutgoingR" stands for "Refactor" (and will be renamed at the end), not "Relay". Realised this only now, thats this might be confusing for the time being.
	OutgoingR::printLine();
	OutgoingR::printOutputStringPROGMEM(BasicCommands::BOOT);
	OutgoingR::printLine();

#ifdef ENABLE_STATUS_LIGHTS
	ServiceFactory::get<StatusLights>()->setDesiredColor(CONNECTION_STATUS_LIGHT, StatusLights::STATUS_COLOR_NO_CONNECTION_SERIAL);
	ServiceFactory::get<StatusLights>()->setLightMode(CONNECTION_STATUS_LIGHT, StatusLights::LightMode::MODE_BLINK);
#endif
}

void SerialSource::onPhase(Phase const p)
{
	// Only read data during the Communication phase
	if (p != Phase::Communication)
	{
		return;
	}
	readData();
}

void SerialSource::resetBuffer()
{
	while (Serial.available() > 0)
	{
		Serial.read();
	}

	CharStreamedSource::resetBuffer();
}

void SerialSource::readData()
{
	while (Serial.available() > 0)
	{
		if (!processData(Serial.read()))
		{
			// Error during processing, reset buffer
			resetBuffer();
			
			// ToDo: At this point we should leave the loop, as this might be a possible
			// deadlock situation, where the serial buffer is filled with garbage data and we keep reading it forever.
			// This issue also exists in the existing code-base (BottangoCore.cpp, Line 1214)
			break;
		}
	}

	checkTimeout();
}