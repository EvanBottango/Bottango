#pragma once

#include <Arduino.h>
#include "../../BottangoArduinoConfig.h"
#include "../Services/IService.h"
#include "../Services/ISchedulable.h"

/**
 * @brief Base class for data sources. A data source provides command data to the CommandDecoder. It can be a serial interface, a file, or any other source of command data.
 * This class provides the interface for data sources to implement.
 */
class DataSource : public IService, public ISchedulable
{
public:
	DataSource() = default;

	/**
	 * @brief Returns true if there is data available to consume.
	 * @return true if data is available, false otherwise.
	 */
	virtual bool hasData()
	{
		return m_validDataAvailable;
	}

	/**
	 * @brief Try to consume data from the source.
	 * @param out Pointer to a char* variable that will be set to point to the data if available
	 * @return true if data is available, false otherwise.
	 */
	virtual bool tryConsumeData(char** out)
	{
		return false;
	}

	/**
	 * @brief Reset the data buffer.
	 */
	virtual void resetBuffer() = 0;

protected:
	/**
	 * @brief Indicates, if valid data is available to consume
	 */
	bool m_validDataAvailable = false;
};