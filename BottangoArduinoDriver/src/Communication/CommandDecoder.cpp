#include "CommandDecoder.h"


bool CommandDecoder::hasCommand()
{
	return m_validCommandAvailable;
}

char** CommandDecoder::tryConsumeCommand()
{
	if (m_validCommandAvailable)
	{
		m_validCommandAvailable = false;
		return m_splitData.splitCommandBuffer;
	}

	return nullptr;
}

void CommandDecoder::setPrimaryDataSource(DataSource* src)
{
	m_primarySource = src;
}

#if defined(RELAY_SUPPORTED)  || defined(USE_ESP32_WIFI)
void CommandDecoder::setSecondaryDataSource(DataSource* src)
{
	m_secondarySource = src;
}
#endif

#if defined(USE_SD_CARD_COMMAND_STREAM) || defined(USE_CODE_COMMAND_STREAM)
void CommandDecoder::setOfflineDataSource(DataSource* src)
{
	m_offlineSource = src;
}
#endif // ALLOW_SYNC_COMMANDS