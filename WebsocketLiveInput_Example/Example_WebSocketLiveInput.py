"""
Bottango WebSocket Live Input Example

This is the file most users should edit.

The WebSocket connection and Bottango message formatting live in src/transport.py.
This file is for your sender identity, channel declarations, and live input
values. That split is intentional: most custom integrations should only need to
replace build_channel_values() with real sensor/device/game data.

Dependency:
    python -m pip install websockets

Target:
    Python 3.10+

Connection:
    Enable WebSocket Live Input in Bottango and match the host/port below.
    If this sender runs on another device, allow WebSocket network access in
    Bottango. This Python sender does not need a browser whitelist entry.
"""

import math

from src import transport


## !!! Configuration -- change these for your sender !!! ##

# Bottango listens on this port by default for WebSocket Live Input.
BOTTANGO_HOST = "127.0.0.1"
BOTTANGO_PORT = 59226

# sourceId is the stable identity Bottango saves in the control scheme binding.
# Change this if you want Bottango to treat your sender as a different device.
SOURCE_ID = "python-example-face"
SOURCE_NAME = "Python Example Face Tracker"

# Frames per second to stream. 30 FPS is a good conservative default for a
# networked live-control example: responsive, but not needlessly noisy.
FRAME_RATE = 30


## !!! Channel Declaration -- change these to match your live values !!! ##

# Channels are the bindable controls Bottango will show under this source.
# Think of them like axes/buttons on a gamepad.
#
# channel_id:
#   Stable machine-readable identity. Bottango saves this in mappings.
# channel_name:
#   Display name for Bottango UI.
# value_type:
#   Tells Bottango which existing control-axis behavior to use.
CHANNELS = [
    transport.make_channel(
        channel_id="face.headYaw",
        channel_name="Head Yaw",
        value_type=transport.VALUE_TYPE_SIGNED_ANALOG,
    ),
    transport.make_channel(
        channel_id="face.headPitch",
        channel_name="Head Pitch",
        value_type=transport.VALUE_TYPE_SIGNED_ANALOG,
    ),
    transport.make_channel(
        channel_id="face.jawOpen",
        channel_name="Jaw Open",
        value_type=transport.VALUE_TYPE_ANALOG,
    ),
    transport.make_channel(
        channel_id="face.blinkLeft",
        channel_name="Left Blink",
        value_type=transport.VALUE_TYPE_DIGITAL,
    ),
]


## !!! Live Value Callback -- put your custom input logic here !!! ##

def build_channel_values(elapsed_seconds):
    """
    Return the latest value for each declared channel.

    Replace this sample math with real input data from your device, sensor, AR
    face tracker, game, or other live system.

    Value ranges:
        analog:       0.0 to 1.0
        signedAnalog: -1.0 to 1.0
        digital:      0.0 for off, any non-zero value for on
    """

    # signedAnalog example:
    # Smoothly look left/right between -0.75 and 0.75.
    head_yaw = math.sin(elapsed_seconds * 1.2) * 0.75

    # signedAnalog example:
    # Nods up/down more gently than yaw.
    head_pitch = math.sin(elapsed_seconds * 0.85) * 0.35

    # analog example:
    # Opens and closes jaw between 0 and 1.
    jaw_open = (math.sin(elapsed_seconds * 2.0) + 1.0) * 0.5

    # digital example:
    # Blink briefly every two seconds. Any non-zero value is treated as on.
    blink_left = 1 if elapsed_seconds % 2.0 < 0.12 else 0

    return {
        "face.headYaw": head_yaw,
        "face.headPitch": head_pitch,
        "face.jawOpen": jaw_open,
        "face.blinkLeft": blink_left,
    }


## !!! Start Streaming -- most users should not need to change below this line !!! ##

def main():
    transport.run_live_input(
        bottango_host=BOTTANGO_HOST,
        bottango_port=BOTTANGO_PORT,
        source_id=SOURCE_ID,
        source_name=SOURCE_NAME,
        channels=CHANNELS,
        frame_rate=FRAME_RATE,
        build_channel_values=build_channel_values,
    )


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nStopped by user.")
