#include "Ensemble.h"
#include <memory>
namespace fauna
{
namespace bio = helio::fauna;
bio::Anatomy anatomy(int id)
{
    using namespace helio::fauna;
    int type = id == 3                            ? 2
               : id == 15                         ? 3
               : id >= 16 && id <= 31             ? (id >= 24 && id <= 30 ? 4 : 5)
               : (id >= 5 && id <= 9) || id >= 32 ? 1
                                                  : 0;
    Anatomy a = specimens[type].body;
    if (id == human)
    {
        a = Anatomy{};
        a.fold = 14;
        a.length = 171;
        a.bore = 19;
        a.outlet = 17;
        a.nose = 130;
        a.pressure = .98f;
    }
    // These are tract design ranges, not measured dimensions of each individual.
    if (id >= 10 && id <= 14)
    {
        a.length = id <= 11 ? 493 : 162;
        a.fold = id <= 11 ? 38 : 8;
        a.port = .7f;
        a.pads = .74f;
    }
    if (id == 6)
    {
        a.pads = .91f;
        a.cycle = .78f;
    }
    if (id == 3 || id == 9)
    {
        a.whistle = .46f;
        a.follow = .87f;
    }
    if (id >= 32 && id <= 35)
    {
        a.volume = 8.5f;
        a.fold = 11;
        a.length = 94;
        a.port = .52f;
    }
    return a;
}
void Ensemble::prepare(double rate)
{
    bio::prepareFolds();
    inv = 1.f / float(std::clamp(rate, 8000., 384000.));
    panic();
}
void Ensemble::panic() noexcept
{
    for (auto& v : notes)
    {
        v.key = -1;
        v.source.reset();
        v.lastL = v.lastR = 0;
    }
    for (auto& x : cc)
        x = {};
    master = 0;
    serial = cursor = 0;
    view = {};
    previousMode = -1;
}
void Ensemble::input(const Patch& p, const tract::Line& lyrics, int status, int a, int b) noexcept
{
    const int channel = status & 15, type = status & 240;
    auto& c = cc[channel];
    if (type == 144 && b)
    {
        if (previousMode != int(p[Mode]))
            cursor = 0;
        previousMode = int(p[Mode]);
        const auto syllable = cursor % std::max(1, lyrics.syllables);
        if (previousMode == Steps)
            ++cursor;
        ++serial;
        for (int part = 0; part < 1 + (p[Duet] > .001f); ++part)
        {
            auto* choice = &notes.front();
            for (auto& n : notes)
            {
                if (n.key < 0)
                {
                    choice = &n;
                    break;
                }
                if (n.held < choice->held || (n.held == choice->held && n.age < choice->age))
                    choice = &n;
            }
            auto& v = *choice;
            v.tailL = v.lastL;
            v.tailR = v.lastR;
            v.fade = 1;
            v.key = a;
            v.channel = channel;
            v.part = part;
            v.mode = previousMode;
            v.velocity = b / 127.f;
            v.tick = 0;
            v.age = serial;
            v.seed = serial * 227u + part * 103u + a * 11u;
            v.env = v.time = v.wet = 0;
            v.held = true;
            v.sustained = v.ended = false;
            v.line = lyrics;
            // Reset every delay and fold state on reuse, including an inactive second singer.
            // Reconstruct in the existing slot without allocating or using a large stack temporary.
            std::destroy_at(&v.source);
            std::construct_at(&v.source);
            v.tract = {};
            v.pos = v.start = v.mode == Steps ? lyrics.onset[syllable] : 0;
            v.end = v.mode == Steps ? lyrics.onset[syllable + 1] : lyrics.size;
            v.vowel = -1;
            for (int j = v.start; j < v.end; ++j)
                if (tract::vocalic(lyrics.event[j].phone))
                {
                    v.vowel = j;
                    break;
                }
        }
    }
    if (type == 128 || (type == 144 && !b))
        for (auto& v : notes)
            if (v.channel == channel && v.key == a && v.held)
            {
                v.held = false;
                v.sustained = c.pedal;
            }
    if (type == 224)
        c.bend = ((b * 128 + a) - 8192) / 4096.f;
    if (type == 208)
        c.touch = a / 127.f;
    if (type == 176)
    {
        if (a == 120)
        {
            panic();
            return;
        }
        if (a == 1)
            c.wheel = b / 127.f;
        if (a == 11)
            c.volume = b / 127.f;
        if (a == 64)
            c.pedal = b >= 64;
        if (a == 121)
            c = {};
        for (auto& v : notes)
            if (v.channel == channel)
            {
                if (a == 123)
                {
                    v.held = false;
                    v.sustained = c.pedal;
                }
                if (!c.pedal)
                    v.sustained = false;
            }
    }
}
void Ensemble::Note::frame(const Patch& p, float inv, float wheel, float bend, float pressure,
                           Display* out) noexcept
{
    using namespace helio::tract;
    const bool pressed = held || sustained;
    const bool words = mode >= Lyrics && end > start;
    const int species = int(p[part ? Partner : Species]);
    int sound = int(p[Vowel]), base = sound;
    float progress = .5f, stress = 1;
    if (words)
    {
        const auto& e = line.event[pos];
        float seconds = e.ms * .001f * (mode == Speech ? 1.f : vocalic(e.phone) ? 2.28f : 1.05f);
        progress = std::min(1.f, time / seconds);
        if (mode == Steps && pos == vowel && pressed && progress > .54f)
            time = seconds * .54f;
        else
            time += 16 * inv * p[Pace];
        sound = e.phone;
        stress = e.stress;
        if (mode == Speech)
            bend += e.pitch * p[Depth];
        for (int distance = 1; distance < 6; ++distance)
        {
            if (pos + distance < end && vocalic(line.event[pos + distance].phone))
            {
                base = line.event[pos + distance].phone;
                break;
            }
            if (pos - distance >= start && vocalic(line.event[pos - distance].phone))
            {
                base = line.event[pos - distance].phone;
                break;
            }
        }
        if (progress >= 1 && !ended)
        {
            if (pos + 1 < end)
            {
                ++pos;
                time = 0;
            }
            else if (mode == Lyrics && pressed)
            {
                pos = start;
                time = 0;
            }
            else
                ended = true;
        }
    }
    const bool released = ended || (!pressed && !(words && mode == Steps && vowel >= 0));
    float f = 440 * std::exp2((key - 69.f + bend + p[Register] + (part ? p[Interval] - .071f : 0)) / 12);
    auto poseNow = pose(sound, base, progress, 2 * p[Tongue] - 1, 2 * p[Throat] - 1, 2 * p[Gape] - 1);
    poseNow.nasal = std::max(poseNow.nasal, p[Nose] * .51f);
    poseNow.length *= std::clamp(p[Length], .72f, 1.44f);
    poseNow.pressure *= .55f + .51f * stress;
    poseNow.hiss *= .45f + 1.18f * p[Grit];
    poseNow.burst *= .44f + 1.2f * p[Grit];
    tract.shape(poseNow);
    diction = words ? .57f + .43f * p[SpeechMix] : p[SpeechMix];
    if (mode == Call)
        diction = 0;
    voicing = words ? poseNow.voice * poseNow.pressure : 1;
    bio::Controls c;
    c.species = species;
    c.borrow = int(p[part ? Species : Partner]);
    c.cross = p[Blend];
    c.rate = p[Pace];
    c.tuned = c.song.enabled = mode != Call;
    c.width = p[Width];
    c.contour = p[Depth];
    c.colour = 2 * p[Colour] - 1;
    c.variation = p[Feeling];
    c.pressure = p[Effort] * (1 + .32f * pressure);
    c.rough = p[Roughness] * 2.25f;
    c.air = .14f + 2.27f * p[Air];
    c.aperture = .66f * (p[Gape] - .5f);
    c.size = std::log2(p[Length]) * 10;
    c.split = .81f + p[Twin] * .95f;
    c.coupling = p[Resonance];
    c.tuning = p[Twin] * 1.9f;
    auto& a = c.anatomy;
    a = anatomy(species);
    a.mix = p[Body];
    a.motion = p[Feeling];
    a.twin = p[Twin];
    a.interval = p[Interval];
    a.port = std::max(p[Nose], poseNow.nasal * .67f * diction);
    a.length *= p[Length];
    a.pressure *= .67f + .47f * p[Effort];
    a.feedback = p[Resonance];
    a.outlet *= .47f + .97f * p[Gape];
    a.lock = .7f + .3f * p[Focus];
    a.muscles.blend = p[Material];
    a.muscles.stretch = p[Stretch];
    a.muscles.adduction = p[Closure];
    a.muscles.tongue = std::lerp(p[Tongue], poseNow.place, poseNow.strength * diction * .54f);
    a.muscles.throat = p[Throat];
    a.muscles.hyoid = p[Gape];
    a.muscles.variation = p[Feeling];
    a.muscles.body = .23f + .55f * p[Colour];
    a.muscles.abduction = .035f + .28f * p[Air];
    auto& song = c.song;
    song.key = key;
    song.posture = (p[Gape] - .5f) * 1.8f;
    song.tension = 2 * p[Stretch] - 1;
    song.closure = 2 * p[Closure] - 1;
    song.breath = p[Air];
    song.drift = p[Drift];
    song.flutter = p[Roughness];
    song.vibrato = p[Vibrato] + wheel * 48;
    song.speed = p[Speed];
    song.onset = p[Attack];
    song.end = p[Tail];
    song.focus = p[Focus];
    song.body = .35f + .87f * p[Body];
    song.scoop = -96 * p[Feeling];
    song.field.mix = species == bio::human ? 0.f : p[Field];
    song.field.inflection = .16f * p[Depth];
    song.field.motion = p[Feeling];
    song.field.pace = p[Pace];
    song.field.grain = .25f + 1.31f * p[Grit];
    source.update(c, f, inv, velocity, seed, released);
    float dt = 16 * inv;
    env += std::min(1.f, dt * (released ? 7 / p[Tail] : 4 / p[Attack])) * ((released ? 0.f : 1.f) - env);
    level = env * velocity * (part ? p[Duet] : 1.f);
    pan = (part ? .55f : -.55f * p[Duet]) * p[Width];
    if (out)
    {
        const auto m = source.status();
        out->key = key;
        out->pitch = m.hz;
        out->envelope = env;
        out->area = poseNow.area;
        out->flow = m.organFlow;
        out->glottis = m.glottisArea;
        out->tissue = m.tissueHz;
        out->cursor = words ? pos : -1;
        out->phone = sound;
        out->phase = mode == Call ? m.position : progress;
    }
    if (released && env < .0001f)
        key = -1;
}
void Ensemble::render(const Patch& p, float* left, float* right, int count) noexcept
{
    const float target = std::pow(10.f, p[Volume] * .05f);
    unsigned latest = 0;
    view.active = 0;
    for (auto& v : notes)
        if (v.key >= 0)
        {
            ++view.active;
            if (!v.part || !latest)
                latest = std::max(latest, v.age);
        }
    if (!latest)
        view = {};
    for (auto& v : notes)
        if (v.key >= 0)
        {
            const auto& c = cc[v.channel];
            for (int i = 0; i < count; ++i)
            {
                if (v.tick == 0)
                {
                    v.frame(p, inv, c.wheel, c.bend, c.touch, v.age == latest && !v.part ? &view : nullptr);
                    if (v.key < 0)
                        break;
                }
                v.tick = (v.tick + 1) & 15;
                auto x = v.source.next();
                // Both the exciter and its species resonances illuminate the same mouth.
                float input = .73f * v.source.vocalFeed() + .135f * (x.l + x.r);
                float y = v.tract.process(input, inv);
                v.wet += std::min(1.f, inv * 430) * (v.diction - v.wet);
                const float gain = c.volume * v.level;
                const float dry = gain * v.voicing * (1 - .91f * v.wet);
                const float mouth = y * gain * v.wet;
                v.lastL = std::lerp((x.l * dry + mouth) * (1 - v.pan), v.tailL, v.fade);
                v.lastR = std::lerp((x.r * dry + mouth) * (1 + v.pan), v.tailR, v.fade);
                v.fade = std::max(0.f, v.fade - 350 * inv);
                left[i] += v.lastL;
                right[i] += v.lastR;
            }
        }
    for (int i = 0; i < count; ++i)
    {
        master += (target - master) * std::min(1.f, inv * 193);
        for (float* b : {left, right})
        {
            const float x = b[i] * master;
            b[i] = std::isfinite(x) ? .94f * std::tanh(x) : 0;
        }
    }
}
} // namespace fauna
