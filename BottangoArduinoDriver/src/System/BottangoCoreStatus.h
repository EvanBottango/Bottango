#pragma once

#include <Arduino.h>
#include "../../BottangoArduinoModules.h"

namespace BottangoCore
{
	enum class EPlaybackMode : uint8_t
	{
		Invalid,
		Online,
		Offline,
		OfflinePlayback,
		Red
	};

	extern bool initialized;
	extern bool handshake;
	extern EPlaybackMode playbackMode;
}