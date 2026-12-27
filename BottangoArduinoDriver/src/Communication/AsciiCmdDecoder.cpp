#include "AsciiCmdDecoder.h"
#include "../System/Errors.h"
#include "../Communication/Outgoing.h"
#include "../../BottangoArduinoModules.h"
#include "../Communication/BasicCommands.h"

void AsciiCmdDecoder::init()
{

}

void AsciiCmdDecoder::onPhase(Phase p)
{
	// Only decode commands during the Logic phase
	if (p != Phase::Logic)
	{
		return;
	}

	decode();
}

void AsciiCmdDecoder::decode()
{
	char* stringToSplit = nullptr;

	// Check all sources, arranged by priority. The first one to return data wins, and the data is consumed. If no source has data, return.
	// Priority order: Primary source (at the moment only USB Serial) > Offline source (e.g. SD card) > Secondary source (e.g. ESP-Now, RS485, etc.)
	if (m_primarySource->tryConsumeData(&stringToSplit))
	{
		m_sourceIsPrimary = true;
	}
#if defined(USE_SD_CARD_COMMAND_STREAM) || defined(USE_CODE_COMMAND_STREAM)
	else if (m_offlineSource && m_offlineSource->tryConsumeData(&stringToSplit))
	{
		m_sourceIsPrimary = false;
	}
#endif
#ifdef RELAY_SUPPORTED
	else if (m_secondarySource && m_secondarySource->tryConsumeData(&stringToSplit))
	{
		m_sourceIsPrimary = false;
	}
#endif
	else
	{
		return;
	}

	m_splitData.reset();
	m_validCommandAvailable = false;
	m_splitData.stringToSplit = stringToSplit;
	if (splitCommand(&m_splitData))
	{
		m_validCommandAvailable = true;
	}
}

bool AsciiCmdDecoder::splitCommand(SplitCommandData* data) const
{
#ifdef RELAY_SUPPORTED
	if (strncmp_P(data->stringToSplit, BasicCommands::PASS_TO_RELAY, 2) == 0)
	{
		return splitRelayCommand(data);
	}
#endif

#ifdef ALLOW_SYNC_COMMANDS
	// Check for sync command. If found, set validCommandAvailable to true and return.
	// The command is split when calling tryConsumeCommand() next time.
	if (strncmp_P(data->stringToSplit, BasicCommands::SYNC_COMMAND, 3) == 0)
	{
		data->syncCommandInProgress = true;

		// Start sync command and get first frame
		beginSyncCommand(data);
		return true;
	}
#endif // ALLOW_SYNC_COMMANDS

	int idxResult = 0;
	char constexpr delimiters[] = ",";
	char* token = strtok(data->stringToSplit, delimiters);

	while (token != nullptr)
	{
		if (idxResult >= COMMANDS_PARAMS_SIZE) // Check buffer capacity
		{
			Error::reportError_TooManyParams(idxResult);
			return false;
		}
		data->splitCommandBuffer[idxResult++] = token;
		token = strtok(nullptr, delimiters);
	}

	return true;
}

char** AsciiCmdDecoder::tryConsumeCommand()
{
#ifdef ALLOW_SYNC_COMMANDS
	if (m_splitData.syncCommandInProgress)
	{
		if (hasMoreFrames(&m_splitData))
		{
			// Get next frame and split it
			getNextFrame(&m_splitData);
			splitCommand(&m_splitData);
			return m_splitData.splitCommandBuffer;
		}
		else
		{
			// Reset sync command state
			m_validCommandAvailable = false;
			return nullptr;
		}
		
	}
#endif // ALLOW_SYNC_COMMANDS

	if (m_validCommandAvailable)
	{
		m_validCommandAvailable = false;
		return m_splitData.splitCommandBuffer;
	}

	return nullptr;
}

#ifdef ALLOW_SYNC_COMMANDS
void AsciiCmdDecoder::beginSyncCommand(SplitCommandData* data) const
{
	data->expectNewCommand = true;

	// Flip pointers
	//data->syncCommandToSplit = data->stringToSplit;

	// Remove hash at the end (everything after the last comma before 'h')
	char* lastComma = strrchr(data->stringToSplit, ',');
	if (lastComma && lastComma[1] == 'h')
	{
		*lastComma = '\0';
	}

	// Skip MessageCommand (sSY,)
	char* pos = strchr(data->stringToSplit, ',');
	if (!pos)
	{
		data->nextFrameStart = nullptr;
		return;
	}

	data->nextFrameStart = pos + 1; // Points to first command
}

void AsciiCmdDecoder::getNextFrame(SplitCommandData* data) const
{
	if (data == nullptr || data->nextFrameStart == nullptr)
	{
		return;
	}

	if (*data->nextFrameStart == '\0')
	{
		data->stringToSplit = nullptr;
	}

	// Check if a new command starts (marked with asterisk)
	if (*data->nextFrameStart == '*')
	{
		data->nextFrameStart++; // Skip the asterisk
		data->expectNewCommand = true;
	}

	if (data->expectNewCommand)
	{
		// New command - find end of command
		data->stringToSplit = data->nextFrameStart;
		data->commandEnd = strchr(data->stringToSplit, ',');
		if (!data->commandEnd)
		{
			data->stringToSplit = nullptr;
		}

		// Place currentFrameStart after the command
		data->currentFrameStart = data->commandEnd + 1;
		data->expectNewCommand = false;
	}
	else
	{
		// No new command, use the previous one
		data->currentFrameStart = data->nextFrameStart;
	}

	// Find the end of the current frame (up to ; or end)
	char* frameEnd = data->currentFrameStart;
	while (*frameEnd != '\0' && *frameEnd != ';')
	{
		frameEnd++;
	}

	// Save what comes after this frame
	if (*frameEnd == ';')
	{
		data->nextFrameStart = frameEnd + 1;
		*frameEnd = '\0'; // Terminate the current frame
	}
	else
	{
		// End reached
		data->nextFrameStart = frameEnd;
	}

	// Now we build the frame: Command + , + FrameData
	// Calculate lengths
	size_t commandLen = data->commandEnd - data->stringToSplit;
	size_t frameDataLen = frameEnd - data->currentFrameStart;

	// Move frame data to the right to make space for command
	memmove(data->stringToSplit + commandLen + 1, data->currentFrameStart, frameDataLen + 1); // +1 for \0

	// Set comma after command
	data->stringToSplit[commandLen] = ',';
}

bool AsciiCmdDecoder::hasMoreFrames(SplitCommandData* data) const
{
	// For exported commands, we need to check for \n
	bool returnValue = data->nextFrameStart && *data->nextFrameStart != '\0' && *data->nextFrameStart != '\n';

	if (!returnValue)
	{
		// No more frames, reset sync command state
		data->syncCommandInProgress = false;
	}

	return returnValue;
}
#endif // ALLOW_SYNC_COMMANDS

#ifdef RELAY_SUPPORTED
bool AsciiCmdDecoder::splitRelayCommand(SplitCommandData* data) const
{
	// Find first comma (after sR)
	char* firstComma = strchr(data->stringToSplit, ',');
	if (!firstComma)
	{
		return false;
	}

	// Find second comma (after ID)
	char* secondComma = strchr(firstComma + 1, ',');
	if (!secondComma)
	{
		return false;
	}

	// Find last comma (for hash split)
	char* lastComma = strrchr(secondComma + 1, ',');
	if (!lastComma || lastComma <= secondComma)
	{
		return false;
	}

	// Set splitCommandBuffer[0] = sR
	size_t len0 = firstComma - data->stringToSplit;
	static char sRbuffer[8]; // enough for sR\0
	strncpy(sRbuffer, data->stringToSplit, len0);
	sRbuffer[len0] = '\0';
	data->splitCommandBuffer[0] = sRbuffer;

	// Set splitCommandBuffer[1] = ID
	size_t len1 = secondComma - (firstComma + 1);
	static char idBuffer[8]; // enough for id + \0
	strncpy(idBuffer, firstComma + 1, len1);
	idBuffer[len1] = '\0';
	data->splitCommandBuffer[1] = idBuffer;

	if (System::status.playbackMode == System::EPlaybackMode::OfflinePlayback)
	{
		// Set splitCommandBuffer[2] = everything after 2nd comma
		// except trim last char if it's a \n newline
		static char offlinePayloadBuffer[MAX_COMMAND_LENGTH];
		strcpy(offlinePayloadBuffer, secondComma + 1);

		size_t payloadLen = strlen(offlinePayloadBuffer);
		if (payloadLen > 0 && offlinePayloadBuffer[payloadLen - 1] == '\n')
		{
			offlinePayloadBuffer[payloadLen - 1] = '\0';
		}

		data->splitCommandBuffer[2] = offlinePayloadBuffer;

		// Set splitCommandBuffer[3] = to an empty string, since there's no hash in an offline command
		static char emptyString[] = "";
		data->splitCommandBuffer[3] = emptyString;
	}
	else
	{
		// Set splitCommandBuffer[2] = everything between 2nd and last comma
		size_t len2 = lastComma - (secondComma + 1);
		static char payloadBuffer[MAX_COMMAND_LENGTH];
		strncpy(payloadBuffer, secondComma + 1, len2);
		payloadBuffer[len2] = '\0';
		data->splitCommandBuffer[2] = payloadBuffer;

		// Set splitCommandBuffer[3] = hash (after last comma)
		data->splitCommandBuffer[3] = lastComma + 1;
	}

	return true;
}
#endif