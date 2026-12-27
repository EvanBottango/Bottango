#include "CharStreamedSource.h"
#include "../Communication/Outgoing.h"
#include "../Communication/BasicCommands.h"

CharStreamedSource::CharStreamedSource()
{
	memset(m_serialCommandBuffer, 0, sizeof(m_serialCommandBuffer));
}

bool CharStreamedSource::processData(char const incomingChar)
{
	m_commandInProgress = true;
	m_timeOfLastChar = millis();

	// Look for end of string
	if (incomingChar == '\n')
	{
		m_commandInProgress = false;
		m_timeOfLastChar = 0;

		if (checkHash(m_serialCommandBuffer))
		{
			m_validDataAvailable = true;
		}
		else
		{
			Outgoing::printOutputStringPROGMEM(BasicCommands::HASH_FAIL);
			return false;
		}
	}
	// Ignore \0
	else if (incomingChar == '\0')
	{
		// Do Nothing
	}
	// Add char to receive buffer
	else if (m_serialCommandIdx <= MAX_COMMAND_LENGTH - 2)
	{
		m_serialCommandBuffer[m_serialCommandIdx++] = incomingChar;
		m_serialCommandBuffer[m_serialCommandIdx] = '\0';
	}
	// Command to long
	else
	{
		Error::reportError_CmdTooLong(m_serialCommandIdx);
		resetBuffer();

		Outgoing::printOutputStringPROGMEM(BasicCommands::READY);
		return false;
	}

	return true;
}

void CharStreamedSource::checkTimeout()
{
	if (m_commandInProgress && (millis() - m_timeOfLastChar > READ_TIMEOUT))
	{
		Outgoing::printOutputStringPROGMEM(BasicCommands::TIMEOUT);

		resetBuffer();
		/*m_serialCommandIdx = 0;
		m_serialCommandBuffer[m_serialCommandIdx] = '\0';

		m_commandInProgress = false;
		m_timeOfLastChar = 0;*/
	}
}

bool CharStreamedSource::tryConsumeData(char** out)
{
	if (m_validDataAvailable)
	{
		*out = m_serialCommandBuffer;
		m_validDataAvailable = false;
		m_serialCommandIdx = 0;
		return true;
	}

	return false;
}

void CharStreamedSource::resetBuffer()
{
	m_serialCommandIdx = 0;
	m_serialCommandBuffer[m_serialCommandIdx] = '\0';
	m_validDataAvailable = false;
	m_commandInProgress = false;
	m_timeOfLastChar = 0;
}

bool CharStreamedSource::checkHash(const char* cmdString)
{
	if (cmdString[0] == '\0')
	{
		return false;
	}

	char c = cmdString[0];
	int idx = 0;

	// Scan forward to end of string
	while (c != '\0')
	{
		c = cmdString[idx++];
	}
	// Scan backward to find start of hash (don't hash the hash)
	idx -= 1; // One for 'h', one for ','

	while (idx > 0)
	{
		if (cmdString[idx] == ',' && cmdString[idx + 1] == 'h')
		{
			break;
		}
		idx--;
	}

	int hashStartIdx = idx + 2;

	idx -= 1; // For ','

	int hsh = 0;
	while (idx >= 0)
	{
		c = cmdString[idx--];
		hsh += c;
	}

	int ati = atoi(cmdString + hashStartIdx);

	return ati == hsh;
}