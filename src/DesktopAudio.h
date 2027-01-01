#pragma once

namespace fauna
{
// The standalone application owns the device manager. A hosted editor must
// always leave the host's audio and MIDI routing alone.
struct DesktopAudio
{
    virtual ~DesktopAudio() = default;
    virtual void showAudioSettings() = 0;
};
} // namespace fauna
