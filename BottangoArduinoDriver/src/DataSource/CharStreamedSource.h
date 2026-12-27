#pragma once

#include <Arduino.h>
#include "DataSource.h"
#include "../../BottangoArduinoConfig.h"

/**
 * @brief Char streamed data source. Commands are expected to be terminated with a newline character ('\n') and include a hash for validation.
 */
class CharStreamedSource : public DataSource
{
public:
	CharStreamedSource();

	bool tryConsumeData(char** out) override;
	void resetBuffer() override;

protected:
	/**
	 * @brief Process an incoming character for command assembly.
	 * @param incomingChar The character to process.
	 * @return false if a error occured (e.g. command too long, hash failure), true otherwise.
	 */
	bool processData(char const incomingChar);

	/**
	 * @brief Check if a command took too long to be received. If a timeout occurs, the command buffer is reset and a TIMEOUT message is sent.
	 */
	void checkTimeout();

private:
	/**
	 * @brief Checks the hash of a command string for validity.
	 * @param cmdString Pointer to the command string to check.
	 * @return true if the hash is valid, false otherwise.
	 */
	static bool checkHash(const char* cmdString);

	/**
	 * @brief Indicates whether a command is currently being received. Used for timeout handling.
	 */
	bool m_commandInProgress = false;

	/**
	 * @brief Point to the current position in the buffer for storing incoming characters.
	 */
	int m_serialCommandIdx = 0;

	/**
	 * @brief Stores the time (in ms) of the last received character for timeout handling.
	 */
	unsigned long m_timeOfLastChar = 0;

	/** @brief The buffer for a command. This buffer is used for all following phases: Decode, Parse and Execute, until the command is consumed.
	 * It is not copied, we work directly with this buffer
	 */
	char m_serialCommandBuffer[MAX_COMMAND_LENGTH];	
};