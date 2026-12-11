"""
WebSocket transport helpers for Bottango Live Input examples.

Most users should not need to edit this file. It contains the reusable
WebSocket boilerplate:
- connect to Bottango
- send the hello/source declaration
- send repeated inputFrame messages
- fail loudly if Bottango is not reachable

Edit Example_WebSocketLiveInput.py for your source id, channel list, and live
values. Come here only if you are building your own transport layer or changing
the Bottango WebSocket Live Input protocol itself.
"""

import asyncio
import json
import time

try:
    import websockets
except ImportError as exc:
    raise SystemExit(
        "Missing dependency: websockets\n"
        "Install it with:\n"
        "    python -m pip install websockets"
    ) from exc


## !!! Protocol Tokens !!!

TOKEN_MESSAGE_TYPE = "type"
TOKEN_MESSAGE_TYPE_HELLO = "hello"
TOKEN_MESSAGE_TYPE_FRAME = "inputFrame"

TOKEN_SOURCE_ID = "sourceId"
TOKEN_SOURCE_NAME = "sourceName"
TOKEN_CHANNELS = "channels"
TOKEN_CHANNEL_ID = "id"
TOKEN_CHANNEL_NAME = "name"
TOKEN_VALUE_TYPE = "valueType"
TOKEN_SEQUENCE_NUMBER = "seq"

VALUE_TYPE_ANALOG = "analog"              # Expected range: 0.0 to 1.0
VALUE_TYPE_SIGNED_ANALOG = "signedAnalog" # Expected range: -1.0 to 1.0
VALUE_TYPE_DIGITAL = "digital"            # Expected values: 0.0 or non-zero


def make_channel(channel_id, channel_name, value_type):
    """
    Build one channel declaration for the hello message.

    channel_id:
        Stable machine-readable identity. Bottango saves this in mappings.
    channel_name:
        Display name Bottango can show in UI.
    value_type:
        One of VALUE_TYPE_ANALOG, VALUE_TYPE_SIGNED_ANALOG, or VALUE_TYPE_DIGITAL.
    """
    return {
        TOKEN_CHANNEL_ID: channel_id,
        TOKEN_CHANNEL_NAME: channel_name,
        TOKEN_VALUE_TYPE: value_type,
    }


def build_hello_message(source_id, source_name, channels):
    """
    Build the sender declaration message.

    Send this once after connecting. You may send hello again later if the
    source's channel list changes; Bottango treats the latest hello as the
    authoritative declaration for that source.

    After a second hello on the same connection , only new channels or channels
    whose valueType changes need a fresh inputFrame value before their bindings
    become live. Channels with unchanged ids and value types keep
    their last samples.
    """
    return {
        TOKEN_MESSAGE_TYPE: TOKEN_MESSAGE_TYPE_HELLO,
        TOKEN_SOURCE_ID: source_id,
        TOKEN_SOURCE_NAME: source_name,
        TOKEN_CHANNELS: channels,
    }


def build_input_frame(seq, channel_values):
    """
    Build one live input frame.

    seq is optional from Bottango's perspective. It is included here because it
    is useful when debugging sender-side frame order or dropped frames.

    Values must be finite JSON numbers (not strings, booleans, or None). Send an
    initial value for every channel you want to bind; hello alone does not make
    a channel live. Bottango logs and ignores invalid samples, leaving any
    previous valid value unchanged. Valid sibling channels are still applied.
    """
    return {
        TOKEN_MESSAGE_TYPE: TOKEN_MESSAGE_TYPE_FRAME,
        TOKEN_SEQUENCE_NUMBER: seq,
        TOKEN_CHANNELS: channel_values,
    }


async def send_json(websocket, message):
    """
    Serialize and send one protocol message.

    Keeping this as a small helper makes it easier to add logging, validation,
    or metrics later without scattering json.dumps calls through the streamer.
    """
    # Fail at the sender if its data contains NaN/Infinity instead of streaming
    # those values continuously and making the developer chase server warnings.
    await websocket.send(json.dumps(message, allow_nan=False))


async def stream_live_input(
    bottango_host,
    bottango_port,
    source_id,
    source_name,
    channels,
    frame_rate,
    build_channel_values,
):
    """
    Connect to Bottango and stream until interrupted or the connection fails.

    build_channel_values is the user-provided callback. It receives elapsed
    seconds since stream start and returns a dictionary of:
        channel_id -> latest value
    """
    bottango_url = f"ws://{bottango_host}:{bottango_port}/"
    frame_interval_seconds = 1.0 / frame_rate

    print(f"Connecting to Bottango WebSocket Live Input at {bottango_url}")

    async with websockets.connect(bottango_url, compression=None) as websocket:
        print(f"Connected. Declaring source '{source_id}'.")
        await send_json(websocket, build_hello_message(source_id, source_name, channels))

        start_time = time.monotonic()
        seq = 0

        print("Streaming input frames. Press Ctrl+C to stop.")
        while True:
            elapsed_seconds = time.monotonic() - start_time
            channel_values = build_channel_values(elapsed_seconds)

            await send_json(websocket, build_input_frame(seq, channel_values))

            seq += 1
            await asyncio.sleep(frame_interval_seconds)


def run_live_input(
    bottango_host,
    bottango_port,
    source_id,
    source_name,
    channels,
    frame_rate,
    build_channel_values,
):
    """
    Synchronous entry point for example scripts.

    This intentionally fails loudly instead of reconnecting forever. That keeps
    setup problems obvious while you are first developing a sender.
    """
    asyncio.run(
        stream_live_input(
            bottango_host,
            bottango_port,
            source_id,
            source_name,
            channels,
            frame_rate,
            build_channel_values,
        )
    )
