#include "Plugin.h"
#include "Lyrics.h"
namespace fauna
{
using namespace juce;
Instrument::Instrument()
    : AudioProcessor(BusesProperties().withOutput("Voice", AudioChannelSet::stereo(), true))
{
    StringArray species;
    for (int i = 0; i < helio::fauna::count; i++)
        species.add(helio::fauna::animal(i).name);
    for (int i = 0; i < N; ++i)
    {
        auto& d = dials[i];
        ParameterID pid{d.id, 1};
        String name = d.label;
        if (i == Species || i == Partner)
            params[i] = new AudioParameterChoice(pid, name, species, int(d.initial));
        else if (sourceType(i) || bodyType(i))
        {
            StringArray names;
            for (auto* part : sourceType(i) ? std::span(organNames) : std::span(chamberNames))
                names.add(part);
            params[i] = new AudioParameterChoice(pid, name, names, int(d.initial));
        }
        else
            params[i] =
                new AudioParameterFloat(pid, name, NormalisableRange<float>{d.lo, d.hi, d.step}, d.initial,
                                        AudioParameterFloatAttributes{}.withLabel(String::fromUTF8(d.unit)));
        addParameter(params[i]);
    }
    setCurrentProgram(0);
}
void Instrument::set(int id, float v, bool gesture)
{
    auto* param = params[id];
    if (gesture)
        param->beginChangeGesture();
    param->setValueNotifyingHost(param->convertTo0to1(v));
    if (gesture)
        param->endChangeGesture();
}
Patch Instrument::snapshot() const
{
    Patch p{};
    for (int i = 0; i < N; ++i)
        p[i] = get(i);
    return p;
}
const String Instrument::getProgramName(int n)
{
    if (!isPositiveAndBelow(n, total))
        return {};
    const auto& x = library()[n];
    return String(banks[x.collection]) + " / " + String(x.name);
}
void Instrument::publish(const std::string& words, const helio::tract::Sequence& score, bool enabled)
{
    const SpinLock::ScopedLockType lock(lineLock);
    current.score = score;
    current.enabled = enabled && score.size > 0;
    std::memcpy(current.content, words.c_str(), words.size() + 1);
    revision.fetch_add(1);
}
void Instrument::setCurrentProgram(int n)
{
    if (!isPositiveAndBelow(n, total))
        return;
    const auto& preset = library()[n];
    for (int i = 0; i < N; ++i)
        set(i, preset.p[i], false);
    selected = n;
    publish(preset.words, preset.score);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}
bool Instrument::attached() const
{
    const SpinLock::ScopedLockType lock(lineLock);
    return current.enabled;
}
void Instrument::attach(bool enabled)
{
    {
        const SpinLock::ScopedLockType lock(lineLock);
        if (!current.score.size || current.enabled == enabled)
            return;
        current.enabled = enabled;
        ++revision;
    }
    updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}
String Instrument::readLine(bool* enabled) const
{
    char buffer[241];
    {
        const SpinLock::ScopedLockType lock(lineLock);
        std::memcpy(buffer, current.content, sizeof(buffer));
        if (enabled)
            *enabled = current.enabled;
    }
    return String::fromUTF8(buffer);
}
bool Instrument::writeLine(String text, String& why)
{
    std::string words = text.trim().toStdString(), error;
    helio::tract::Sequence score;
    if (!helio::tract::compile(words, score, error))
    {
        why = error;
        return false;
    }
    publish(words, score);
    updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    return true;
}
String Instrument::encode()
{
    DynamicObject::Ptr o = new DynamicObject;
    o->setProperty("format", "umwelt.fauna.3");
    o->setProperty("program", getCurrentProgram());
    bool enabled = false;
    o->setProperty("lyrics", readLine(&enabled));
    o->setProperty("attached", enabled);
    auto p = snapshot();
    for (int i = 0; i < N; ++i)
        o->setProperty(dials[i].id, double(p[i]));
    return JSON::toString(var(o.get()), false, 9);
}
bool Instrument::decode(const String& text)
{
    auto data = JSON::parse(text);
    const bool legacy = data["format"].toString() == "umwelt.fauna.1";
    const bool v2 = data["format"].toString() == "umwelt.fauna.2";
    const bool modular = data["format"].toString() == "umwelt.fauna.3";
    if (!data.isObject() || (!legacy && !v2 && !modular) || (modular && !data["attached"].isBool()) ||
        !data["lyrics"].isString() || !data["program"].isInt())
        return false;
    Patch p = defaults();
    for (int i = 0; i < N; ++i)
    {
        if (!modular && i == SourceA)
        {
            // Legacy sessions used one source and a single mandatory mouth.
            p[SourceA] = float(anatomy(int(p[Species])).bird ? Organ::Syrinx : Organ::Larynx);
            break;
        }
        if (legacy && (i == Decay || i == Sustain))
            continue;
        const auto& d = dials[i];
        // Before 2.1 the profile determined the rigid outlet. Keep its shape
        // for older sessions, with no added resonating branches.
        if (!modular && i >= Teeth && !data.hasProperty(d.id))
        {
            if (anatomy(int(p[Species])).bird)
            {
                if (i == Teeth)
                    p[i] = 0;
                if (i == Beak)
                    p[i] = 1;
            }
            continue;
        }
        auto v = data[d.id];
        if (!v.isDouble() && !v.isInt() && !v.isInt64())
            return false;
        p[i] = float(double(v));
        if (!std::isfinite(p[i]) || p[i] < d.lo || p[i] > d.hi || (d.step == 1 && std::round(p[i]) != p[i]))
            return false;
    }
    std::string why, words = data["lyrics"].toString().toStdString();
    // Old single-vowel patches carried an unused text field. Convert
    // their active vowel once, without retaining a second performance mode.
    if (legacy)
    {
        const int mode = int(data["mode"]), vowel = int(data["vowel"]);
        if (!data.hasProperty("mode") || !data.hasProperty("vowel") || !isPositiveAndBelow(mode, 5) ||
            !isPositiveAndBelow(vowel, helio::tract::vowels))
            return false;
        if (mode < 2)
            words = std::string("/ ") + helio::tract::phones[vowel].code;
    }
    helio::tract::Sequence score;
    if (!helio::tract::compile(words, score, why))
        return false;
    for (int i = 0; i < N; ++i)
        set(i, p[i], false);
    selected = legacy ? 0 : jlimit(0, total - 1, int(data["program"]));
    publish(words, score, !modular || bool(data["attached"]));
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
    return true;
}
void Instrument::getStateInformation(MemoryBlock& dest)
{
    auto data = encode();
    dest.replaceAll(data.toRawUTF8(), data.getNumBytesAsUTF8());
}
void Instrument::setStateInformation(const void* data, int count)
{
    if (data && count > 0 && count <= 65536 &&
        CharPointer_UTF8::isValidString(static_cast<const char*>(data), count))
        decode(String::fromUTF8(static_cast<const char*>(data), count));
}
Display Instrument::display() const
{
    const SpinLock::ScopedLockType lock(meterLock);
    return meter;
}
void Instrument::prepareToPlay(double rate, int)
{
    sampleRate = rate;
    engine.prepare(rate);
    keyboard.reset();
    duration = 0;
    auditionKey = -1;
    preview = false;
    version = 0;
}
void Instrument::processBlock(AudioBuffer<float>& b, MidiBuffer& midi)
{
    ScopedNoDenormals guard;
    b.clear();
    if (b.getNumChannels() < 2 || !b.getNumSamples())
        return;
    const auto p = snapshot();
    bool changed = false;
    if (version != revision.load())
    {
        const SpinLock::ScopedTryLockType lock(lineLock);
        if (lock.isLocked())
        {
            playing = current.enabled ? current.score : helio::tract::Sequence{};
            playing.revision = version = revision.load();
            changed = true;
        }
    }
    if (stop.exchange(false))
    {
        preview = false;
        auditionKey = -1;
        engine.panic();
        keyboard.reset();
        midi.clear();
    }
    int frames = b.getNumSamples();
    keyboard.processNextMidiBuffer(midi, 0, frames, true);
    auto send = [&](int type, int key, int val) { engine.input(p, playing, type, key, val); };
    if (isNonRealtime())
        preview = false;
    const bool audition = preview.load();
    if (auditionKey >= 0 && (!audition || changed))
    {
        send(0x8f, auditionKey, 0);
        auditionKey = -1;
        previewStep = 0;
    }
    if (audition && auditionKey < 0)
    {
        previewStep = 0;
        duration = 0;
    }
    auto draw = [&](int pos, int count)
    {
        while (count > 0)
        {
            if (audition && duration <= 0)
            {
                if (auditionKey >= 0)
                    send(0x8f, auditionKey, 0);
                constexpr int melody[] = {57, 60, 64, 62, 60, 55, 57, 64};
                auditionKey = melody[previewStep++ % 8];
                send(0x9f, auditionKey, 104);
                float phrase = 0;
                for (int j = 0; j < playing.size; ++j)
                    phrase += playing.cue[j].duration / p[Pace];
                duration = int64_t(sampleRate * (playing.size ? std::max(.72f, phrase + .24f) : 1.62f));
            }
            int n = audition ? int(std::min<int64_t>(count, std::max<int64_t>(1, duration))) : count;
            engine.render(p, b.getWritePointer(0) + pos, b.getWritePointer(1) + pos, n);
            pos += n;
            count -= n;
            if (audition)
                duration -= n;
        }
    };
    int pos = 0;
    for (auto entry : midi)
    {
        int next = jlimit(pos, frames, entry.samplePosition);
        draw(pos, next - pos);
        pos = next;
        if (entry.numBytes >= 2 && entry.data[0] < 0xf0)
            send(entry.data[0], entry.data[1] & 127, entry.numBytes >= 3 ? entry.data[2] & 127 : 0);
    }
    draw(pos, frames - pos);
    midi.clear();
    peak.store(std::max(b.getMagnitude(0, frames), peak.load() * .92f));
    const SpinLock::ScopedTryLockType lock(meterLock);
    if (lock.isLocked())
        meter = engine.status();
}
} // namespace fauna
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new fauna::Instrument();
}
