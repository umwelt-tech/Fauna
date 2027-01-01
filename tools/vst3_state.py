"""Read and replace Fauna's JSON in a Pedalboard VST3 preset in memory."""
import json


def state_range(data):
    # The VST3 header contains a little-endian offset that can itself
    # contain a '{' byte. Locate the JSON through the component record.
    table = int.from_bytes(data[40:48], 'little')
    assert data[:4] == b'VST3' and data[table:table+4] == b'List'
    assert data[table+8:table+12] == b'Comp'
    start = int.from_bytes(data[table+12:table+20], 'little')
    return start, data.index(b'\0', start)  # JUCE appends private bypass data


def read(plugin):
    data = plugin.preset_data
    start, end = state_range(data)
    return json.loads(data[start:end])


def select(plugin, program):
    plugin.program = program
    # Pedalboard 0.9.26 replays its cached parameter values on reset. Refresh
    # the external controller cache from the component after changing programs.
    plugin.raw_state = plugin.raw_state
    return read(plugin)


def write(plugin, patch):
    # Replace only the processor payload. Keep the original component
    # length, JUCE bypass data and offsets in the VST3 table.
    data = plugin.preset_data
    start, end = state_range(data)
    payload = json.dumps(patch, separators=(',', ':')).encode()
    if len(payload) > end - start:
        raise ValueError('Patch exceeds available space in this component')
    plugin.preset_data = data[:start] + payload.ljust(end - start) + data[end:]
    plugin.raw_state = plugin.raw_state
    return read(plugin)
