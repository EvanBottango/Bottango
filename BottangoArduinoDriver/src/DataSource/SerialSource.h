#pragma once

#include <Arduino.h>
#include "CharStreamedSource.h"

/**
 * @brief Serial data source. It uses the default Arduino Serial interface to read incoming commands. Commands are expected to be terminated with a newline character ('\n') and include a hash for validation.
 */
class SerialSource : public CharStreamedSource
{
public:
	void init() override;
	void onPhase(Phase const p) override;
	void resetBuffer() override;

private:
	/**
	 * @brief Reads the available data from the Serial interface and processes it.
	 */
	void readData();
};