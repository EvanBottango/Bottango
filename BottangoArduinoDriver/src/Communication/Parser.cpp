#include "Parser.h"
#include "../Communication/BasicCommands.h"
#include "../Communication/OutgoingR.h"
#include "../System/BottangoCoreStatus.h"

#ifdef RELAY_SUPPORTED
#include "../BottangoCore.h"
#include "../Services/RelayComs/Relay.h"
#endif

#include "../Services/ServiceFactory.h"
#include "../Services/StatusLights.h"

void Parser::onPhase(Phase const p)
{
	// Only parse commands during the 'Logic' phase
	if (p != Phase::Logic)
	{
		return;
	}

	char** splitCommandBuffer = m_decoder->tryConsumeCommand();
	bool sourceIsUsbSerial = m_decoder->isPrimarySource();	

	// Split the command and execute it
	if (splitCommandBuffer != nullptr)
	{
#ifdef RELAY_SUPPORTED
		// In order to answer to the correct channel, we need to switch according to the source
		OutgoingBase* outRecovery = Outgoing::get();

		if (sourceIsUsbSerial)
		{
			OutgoingR::bind(OutgoingSerial::get());
		}
		else
		{
			OutgoingR::bind(OutgoingRelay::get());
		}
#endif

		bool sendReady = true;

		while (splitCommandBuffer)
		{
			if (commandIsAllowed(splitCommandBuffer[0], sourceIsUsbSerial))
			{
				sendReady = parseCommand(splitCommandBuffer, sourceIsUsbSerial);
			}
			
			splitCommandBuffer = m_decoder->tryConsumeCommand();
		}

		// Send "OK" back to the source if the last command was successfully parsed
		if (sendReady && (BottangoCore::playbackMode != BottangoCore::EPlaybackMode::OfflinePlayback || sourceIsUsbSerial))
		{
			OutgoingR::printOutputStringPROGMEM(BasicCommands::READY);
		}

#ifdef RELAY_SUPPORTED
		// Recover outgoing channel to previous value
		OutgoingR::bind(outRecovery);
#endif
	}
}

void Parser::setCommandDecoder(CommandDecoder* cmdDecoder)
{
	m_decoder = cmdDecoder;
}

bool Parser::parseCommand(char** splitCommandBuffer, bool const sourceIsUsbSerial) const
{
	if (splitCommandBuffer == nullptr)
	{
		return false;
	}

	bool sendReady = true;

#ifdef ENABLE_STATUS_LIGHTS
	bool flashCmdRcvLight = true;
#endif

	// The command name is the first string in the array, subsequent strings are parameters of that command
	char* commandName = splitCommandBuffer[0];

	if (strcmp_P(commandName, BasicCommands::SET_CURVE) == 0)
	{
		BasicCommands::addCurve(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::SET_INSTANTCURVE) == 0)
	{
		BasicCommands::addInstantCurve(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::STOP) == 0)
	{
		BasicCommands::stop(splitCommandBuffer);
	}
#ifdef RELAY_SUPPORTED
	else if (strcmp_P(commandName, BasicCommands::RELAY_POLL_REQUEST) == 0)
	{
		BasicCommands::requestPoll(splitCommandBuffer);
		sendReady = false;
#ifdef ENABLE_STATUS_LIGHTS
		flashCmdRcvLight = false;
#endif
	}
	else if (strcmp_P(commandName, BasicCommands::PASS_TO_RELAY) == 0)
	{
		BasicCommands::passToRelayController(splitCommandBuffer, paramsCount);
		// ToDo: Inactive during this stage of the refactor (naming consistency for relay module)
		//BasicCommands::passToPeer(splitCommandBuffer);
	}
#endif
	else if (strcmp_P(commandName, BasicCommands::TIME_SYNC) == 0)
	{
		BasicCommands::syncTime(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::DEREGISTER_ALL_EFFECTORS) == 0)
	{
		BasicCommands::deregisterAllEffectors(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::HANDSHAKE_REQUEST) == 0)
	{
		BasicCommands::sendHandshakeResponse(splitCommandBuffer, sourceIsUsbSerial);
	}
	else if (strcmp_P(commandName, BasicCommands::MODULES_REQUEST) == 0)
	{
		BasicCommands::startModulesResponse(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::READY_FOR_NEXT_RESPONSE) == 0)
	{
		BasicCommands::continueInProgressMultiMessageResponse(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::CLEAR_ALL_CURVES) == 0)
	{
		BasicCommands::clearAllCurves(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::UPDATE_EFFECTOR_SIGNAL_BOUNDS) == 0)
	{
		BasicCommands::updateEffectorSignalBounds(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::SET_ONOFFCURVE) == 0)
	{
		BasicCommands::addOnOffCurve(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::SET_TRIGGERCURVE) == 0)
	{
		BasicCommands::addTriggerCurve(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::CLEAR_EFFECTOR_CURVES) == 0)
	{
		BasicCommands::clearCurvesForEffector(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::SET_COLOR_CURVE) == 0)
	{
		BasicCommands::addColorCurve(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::SET_INSTANT_COLOR_CURVE) == 0)
	{
		BasicCommands::addInstantColorCurve(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::DEREGISTER_EFFECTOR) == 0)
	{
		BasicCommands::deregisterEffector(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_I2C_SERVO) == 0)
	{
		BasicCommands::registerI2CServo(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_PIN_SERVO) == 0)
	{
		BasicCommands::registerPinServo(splitCommandBuffer);
	}
#ifdef ADVANCED_FEATURES
	else if (strcmp_P(commandName, BasicCommands::REGISTER_PIN_STEPPER) == 0)
	{
		BasicCommands::registerPinStepper(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_DIR_STEPPER) == 0)
	{
		BasicCommands::registerDirStepper(splitCommandBuffer);
	}
#endif // ADVANCED_FEATURES
	else if (strcmp_P(commandName, BasicCommands::REGISTER_CURVED_EVENT) == 0)
	{
		BasicCommands::registerCurvedEvent(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_ONOFF_EVENT) == 0)
	{
		BasicCommands::registerOnOffEvent(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_TRIGGER_EVENT) == 0)
	{
		BasicCommands::registerTriggerEvent(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_CUSTOM_MOTOR) == 0)
	{
		BasicCommands::registerCustomMotor(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_TRIGGER_EVENT) == 0)
	{
		BasicCommands::registerTriggerEvent(splitCommandBuffer);
		}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_CUSTOM_MOTOR) == 0)
	{
		BasicCommands::registerCustomMotor(splitCommandBuffer);
		}
	else if (strcmp_P(commandName, BasicCommands::REQUEST_POSITION) == 0)
	{
		BasicCommands::requestPosition(splitCommandBuffer);
		}
	else if (strcmp_P(commandName, BasicCommands::SET_LIVE_INPUT) == 0)
	{
		BasicCommands::setLiveInput(splitCommandBuffer);
		}
	else if (strcmp_P(commandName, BasicCommands::REGISTER_COLOR_EVENT) == 0)
	{
		BasicCommands::registerColorEvent(splitCommandBuffer);
	}
#ifdef ADVANCED_FEATURES
	else if (strcmp_P(commandName, BasicCommands::STEPPER_SYNC) == 0)
	{
		BasicCommands::stepperSync(splitCommandBuffer);
	}
#endif // ADVANCED_FEATURES
#ifdef AUDIO_SD_I2S
	else if (strcmp_P(commandName, BasicCommands::REGISTER_AUDIO_EVENT) == 0)
	{
		BasicCommands::registerAudioEvent(splitCommandBuffer);
	}
#endif // AUDIO_SD_I2S
#ifdef RELAY_SUPPORTED
	else if (strcmp_P(commandName, BasicCommands::REGISTER_RELAY) == 0)
	{
		BasicCommands::registerRelayController(splitCommandBuffer);
		// ToDo: Inactive during this stage of the refactor (naming consistency for relay module)
		//BasicCommands::registerPeer(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::DEREGISTER_RELAY) == 0)
	{
		BasicCommands::deregisterRelayController(splitCommandBuffer);
		// ToDo: Inactive during this stage of the refactor (naming consistency for relay module)
		//BasicCommands::deregisterPeer(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::DEREGISTER_ALL_RELAY) == 0)
	{
		BasicCommands::deregisterAllRelayControllers(splitCommandBuffer);
		// ToDo: Inactive during this stage of the refactor (naming consistency for relay module)
		//BasicCommands::deregisterAllPeers(splitCommandBuffer);
	}
	else if (strcmp_P(commandName, BasicCommands::REQUEST_PEER_BOOT) == 0)
	{
		BasicCommands::requestBoot(splitCommandBuffer);
		sendReady = false;
	}
	else if (strcmp_P(commandName, BasicCommands::GET_MAC_ADDRESS) == 0)
	{
		BasicCommands::getMACAddress(splitCommandBuffer);
	}
#endif // RELAY_SUPPORTED
#ifdef ENABLE_ESP_OTA_UPDATE
	else if (strcmp_P(commandName, BasicCommands::OTA_UPDATE) == 0)
	{
		BasicCommands::processOTA(splitCommandBuffer);
		}
#endif
#if defined(ENABLE_DYNAMIC_ANIMATION_SOURCE_SWITCH) || defined(RELAY_SUPPORTED)
	else if (strcmp_P(commandName, BasicCommands::SET_CONFIG) == 0)
	{
		BasicCommands::setConfiguration(splitCommandBuffer);
	}
#endif // ENABLE_DYNAMIC_ANIMATION_SOURCE_SWITCH || RELAY_SUPPORTED

#ifdef ENABLE_STATUS_LIGHTS
	if (flashCmdRcvLight)
	{
		ServiceFactory::get<StatusLights>()->pulseSignalLight();
	}
#endif

	return sendReady;
}

unsigned long Parser::getStartTime(char* command) const
{
	CommandDecoder::SplitCommandData data;
	data.stringToSplit = command;

	unsigned long startTime = static_cast<unsigned long>(-1);
	bool commandWithTimeFound = false;

	// Split the incoming command
	// The splitCommand functions handles both regular and sync commands
	if (m_decoder->splitCommand(&data))
	{
#ifdef ALLOW_SYNC_COMMANDS
		// Sync command handling
		if (data.syncCommandInProgress)
		{
			// With multi-frame sync commands, we need to check all frames for the earliest start time
			while (m_decoder->hasMoreFrames(&data))
			{
				m_decoder->getNextFrame(&data);

				// Split command and test if this sub-command has a start time
				// First parameter is command name, second start time, third is duration
				if (m_decoder->splitCommand(&data) && commandHasStartTime(data.splitCommandBuffer[0]) && data.splitCommandBuffer[2] != nullptr)
				{
					unsigned long subCmdTime = strtoul(data.splitCommandBuffer[2], nullptr, 10);
					commandWithTimeFound = true;

					// Find the earliest start time
					if (subCmdTime < startTime)
					{
						startTime = subCmdTime;
					}
				}
			}

			*data.splitCommandBuffer[0] = '\0';	// Clear command to avoid re-processing
		}
#endif // ALLOW_SYNC_COMMANDS

		// To avoid re-processing when ALLOW_SYNC_COMMANDS is defined, splitCommandBuffer[0] is cleared above.
		// commandHasStartTime will return false if so.
		if (commandHasStartTime(data.splitCommandBuffer[0]) && data.splitCommandBuffer[2] != nullptr)
		{
			commandWithTimeFound = true;
			startTime = strtoul(data.splitCommandBuffer[2], nullptr, 10);
		}
	}

	// Command with start time found, return the calculated absolute time
	if (commandWithTimeFound)
	{
		return Time::getLastSyncedTimeInMs() + startTime;
	}
	// Even if no command with time was found, return at least the current time
	return Time::getCurrentTimeInMs();
}

unsigned long Parser::getEndTime(char* command) const
{
	CommandDecoder::SplitCommandData data;
	data.stringToSplit = command;

	bool commandWithTimeFound = false;
	unsigned long endTime = 0;

	// Split the incoming command
	// The splitCommand functions handles both regular and sync commands
	if (m_decoder->splitCommand(&data))
	{
#ifdef ALLOW_SYNC_COMMANDS
		// Sync command handling
		if (data.syncCommandInProgress)
		{
			// With multi-frame sync commands, we need to check all frames for the earliest start time
			while (m_decoder->hasMoreFrames(&data))
			{
				m_decoder->getNextFrame(&data);

				// Split command and test if this sub-command has a duration
				// First parameter is command name, second start time, third is duration
				if (m_decoder->splitCommand(&data)
					&& commandHasDuration(data.splitCommandBuffer[0])
					&& data.splitCommandBuffer[2] != nullptr
					&& data.splitCommandBuffer[3] != nullptr)
				{
					// We can assume, that every command with a duration, also has a start time
					unsigned long subCmdStartTime = strtoul(data.splitCommandBuffer[2], nullptr, 10);
					unsigned long subCmdDuration = strtoul(data.splitCommandBuffer[3], nullptr, 10);
					commandWithTimeFound = true;

					// Find the latest end time
					if (subCmdStartTime + subCmdDuration > endTime)
					{
						endTime = subCmdStartTime + subCmdDuration;
					}
				}
			}

			*data.splitCommandBuffer[0] = '\0';	// Clear command to avoid re-processing
		}
#endif // ALLOW_SYNC_COMMANDS


		// To avoid re-processing when ALLOW_SYNC_COMMANDS is defined, splitCommandBuffer[0] is cleared above.
		// commandHasStartTime will return false if so.
		if (commandHasDuration(data.splitCommandBuffer[0])
			&& data.splitCommandBuffer[2] != nullptr
			&& data.splitCommandBuffer[3] != nullptr)
		{
			commandWithTimeFound = true;
			// We can assume, that every command with a duration, also has a start time
			unsigned long startTime = Time::getLastSyncedTimeInMs() + strtoul(data.splitCommandBuffer[2], nullptr, 10);
			endTime = startTime + strtoul(data.splitCommandBuffer[3], nullptr, 10);
		}
	}

	// Command with end time found, return the calculated absolute time
	if (commandWithTimeFound)
	{
		return Time::getLastSyncedTimeInMs() + endTime;
	}
	// Even if no command with time was found, return at least the current time
	return Time::getCurrentTimeInMs();
}

bool Parser::commandHasStartTime(char* const commandName) const
{
	if (commandName == nullptr || *commandName == '\0')
	{
		return false;
	}

	if (strcmp_P(commandName, BasicCommands::SET_CURVE) == 0 ||
		strcmp_P(commandName, BasicCommands::SET_ONOFFCURVE) == 0 ||
		strcmp_P(commandName, BasicCommands::SET_TRIGGERCURVE) == 0 ||
		strcmp_P(commandName, BasicCommands::SET_COLOR_CURVE) == 0)
	{
		return true;
	}

	return false;
}

bool Parser::commandHasDuration(char* const commandName) const
{
	if (commandName == nullptr || *commandName == '\0')
	{
		return false;
	}

	if (strcmp_P(commandName, BasicCommands::SET_CURVE) == 0 ||
		strcmp_P(commandName, BasicCommands::SET_COLOR_CURVE) == 0)
	{
		return true;
	}

	return false;
}

bool Parser::commandIsAllowed(char* const commandName, bool const sourceIsUsbSerial) const
{
	bool limitedCmdSet = false;

#if defined(USE_CODE_COMMAND_STREAM) || defined(USE_SD_CARD_COMMAND_STREAM)
	if (sourceIsUsbSerial && System::status.playbackMode == System::EPlaybackMode::OfflinePlayback)
	{
		limitedCmdSet = true;
	}
#endif

#ifdef RELAY_SUPPORTED
	if (sourceIsUsbSerial && ServiceFactory::get<Relay>()->isPeer())
	{
		limitedCmdSet = true;
	}
#endif // RELAY_SUPPORTED

#if defined(USE_CODE_COMMAND_STREAM) || defined(USE_SD_CARD_COMMAND_STREAM) || defined(RELAY_SUPPORTED)
	if (limitedCmdSet)
	{
		// Handshake request is allowed
		if (strcmp_P(commandName, BasicCommands::HANDSHAKE_REQUEST) == 0)
		{
			return true;
		}
		// Modules request is allowed
		else if (strcmp_P(commandName, BasicCommands::MODULES_REQUEST) == 0)
		{
			return true;
		}
		// Continue modules request is allowed
		else if (strcmp_P(commandName, BasicCommands::READY_FOR_NEXT_RESPONSE) == 0)
		{
			return true;
		}
#ifdef ENABLE_ESP_OTA_UPDATE
		// ESP32 ota update is allowed
		else if (strcmp_P(commandName, BasicCommands::OTA_UPDATE) == 0)
		{
			return true;
		}
#endif // ENABLE_ESP_OTA_UPDATE
#ifdef ENABLE_DYNAMIC_ANIMATION_SOURCE_SWITCH
		// Switch configuration is allowed
		else if (strcmp_P(commandName, BasicCommands::SET_CONFIG) == 0)
		{
			return true;
		}
#endif // ENABLE_DYNAMIC_ANIMATION_SOURCE_SWITCH
#ifdef RELAY_SUPPORTED
		// get MAC address is allowed
		else if (strcmp_P(commandName, BasicCommands::GET_MAC_ADDRESS) == 0)
		{
			return true;
		}
#endif

		// Otherwise ignore
		return false;
	}
#endif

	// allowed, no Export_Playback
	return true;
}