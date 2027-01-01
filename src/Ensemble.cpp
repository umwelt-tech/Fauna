#include "Ensemble.h"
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
        a.whistle = .46f;
    if (id >= 32 && id <= 35)
    {
        a.volume = 8.5f;
        a.fold = 11;
        a.length = 94;
        a.port = .52f;
    }
    return a;
}
tract::Anatomy mouthFor(const Patch& p, const bio::Anatomy& geometry, float pressure)
{
    tract::Anatomy mouth;
    mouth.tongue = p[Tongue];
    mouth.throat = p[Throat];
    mouth.jaw = p[Gape];
    mouth.nasal = p[Nose];
    mouth.length = p[Length] * std::clamp(std::pow(geometry.length / 171.f, .22f), .78f, 1.24f);
    mouth.pressure = std::min(2.f, pressure);
    mouth.grit = p[Grit];
    mouth.diction = p[SpeechMix];
    mouth.teeth = p[Teeth];
    mouth.beak = p[Beak];
    mouth.sac = p[Sac];
    mouth.membrane = p[Membrane];
    return mouth;
}
void Ensemble::prepare(double rate)
{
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
    serial = 0;
    view = {};
}
void Ensemble::input(const Patch& p, const tract::Line& lyrics, int status, int a, int b) noexcept
{
    const int channel = status & 15, type = status & 240;
    auto& c = cc[channel];
    if (type == 144 && b)
    {
        if (!lyrics.size)
            return;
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
            v.velocity = b / 127.f;
            // The short mouth radiates the lowest notes less efficiently,
            // with a broad peak near C5 across the bank. Equalise gently
            // without compressing the transient or reacting to other keys.
            const float bass = std::clamp(.26f * (60 - a), 0.f, 5.5f);
            const float peak = 2.8f * std::max(0.f, 1 - std::abs(a - 71) / 11.f);
            v.balance = std::pow(10.f, .05f * (bass - peak));
            v.tick = 0;
            v.age = serial;
            v.seed = serial * 227u + part * 103u + a * 11u;
            v.phrase.begin(v.seed);
            v.inflection = 0;
            v.env = v.time = v.elapsed = v.releasedTime = v.gain = 0;
            v.held = true;
            v.sustained = v.releasing = false;
            v.line = lyrics;
            v.source.reset();
            v.tract = {};
            v.pos = 0;
            v.finalVowel = lastVowel(lyrics);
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
    constexpr int quantum = 16;
    const float dt = quantum * inv;
    const bool pressed = held || sustained;
    const int species = int(p[part ? Partner : Species]);
    // Every key runs the same motor score from its start. A note can stretch
    // the last vowel. On key-up, give the closing consonants time to form.
    if (!pressed)
    {
        releasedTime += dt;
        if (pos < finalVowel || finalVowel < 0 || finalVowel == line.size - 1 || releasedTime >= .42f)
            releasing = true;
        else if (pos == finalVowel)
            time = std::max(time, seconds(line.event[pos]) * .92f);
    }
    if (time >= seconds(line.event[pos]))
    {
        if (pos + 1 < line.size)
        {
            time -= seconds(line.event[pos]);
            ++pos;
        }
        else
            releasing = true;
    }
    const auto& event = line.event[pos];
    const float duration = seconds(event);
    const float progress = std::min(1.f, time / duration);
    time += dt * p[Pace];
    if (pressed && pos == finalVowel)
        time = std::min(time, duration * holdPhase);

    // The envelope is shared by respiratory pressure and projection. Keep
    // enough air for the lead-in to a word even on a struck, dying sound.
    elapsed += dt;
    if (releasing)
        env *= std::exp(-7.f * dt / p[Tail]);
    else if (elapsed < p[Attack])
        env = std::min(1.f, env + dt / p[Attack]);
    else
    {
        float sustain = pos < finalVowel ? std::max(.58f, p[Sustain]) : p[Sustain];
        if (elapsed - dt < p[Attack])
            env = 1;
        env = std::lerp(sustain, env, std::exp(-4.60517f * dt / p[Decay]));
    }
    const bool exhausted = p[Sustain] == 0 && elapsed >= p[Attack] && pos >= finalVowel;
    if ((releasing || exhausted) && env < .0001f)
    {
        key = -1;
        lastL = lastR = 0;
        return;
    }

    auto geometry = anatomy(species);
    // The held vowel is a posture around which the muscles keep moving.
    // Each player spends air independently, even when singing in unison.
    phrase.move(dt, species, p[Pace], velocity);
    const float motion = p[Feeling] * p[Depth] * std::clamp(elapsed * 6, 0.f, 1.f);
    const float support = motion * phrase.support;
    const float reach = motion * phrase.reach;
    const float opening = motion * phrase.opening;
    const float drive = std::pow(env, .3f) * (.65f + .42f * velocity);
    const float effort = p[Effort] * (1 + .32f * pressure) * (1 + .31f * support);
    auto mouth = mouthFor(p, geometry, effort * drive * (.55f + .51f * event.stress));
    if (tract::vocalic(event.phone))
    {
        // Don't lift the tongue off the teeth or disturb a consonant seal.
        auto unit = [](float x) { return std::clamp(x, 0.f, 1.f); };
        mouth.jaw = unit(mouth.jaw + .43f * opening - .12f * reach);
        mouth.tongue = unit(mouth.tongue + .42f * reach - .22f * opening);
        mouth.throat = unit(mouth.throat + .32f * opening + .21f * reach);
        mouth.nasal = unit(mouth.nasal + .19f * (reach - opening));
    }
    // Map the measured valve displacement to the speech tract's size.
    // The same fractional excursion feeds the beak and mammalian mouth.
    const float excursion = std::clamp(source.meanExcursion(), 0.f, 2.f);
    mouth.valveArea = .12f * excursion;
    const auto& poseNow = tract.advance(line.motor[pos], progress, mouth, dt);
    phrase.flow = poseNow.flow;
    // Smooth tension between phones, then resolve the final vowel to its
    // played pitch centre. Support and tongue motion keep bending around it.
    const float accent = pos == finalVowel ? std::clamp(1.5f - 2 * progress, 0.f, 1.f) : 1.f;
    inflection += (event.pitch * accent - inflection) * (dt * 28);
    bend += (inflection * p[Depth] + .58f * support + .29f * reach) * (1 - p[Focus]);
    float f = 440 * std::exp2((key - 69.f + bend + p[Register] + (part ? p[Interval] - .071f : 0)) / 12);
    bio::Controls c;
    c.species = species;
    c.borrow = int(p[part ? Species : Partner]);
    c.cross = p[Blend];
    c.rate = p[Pace];
    c.contour = p[Depth];
    c.colour = 2 * p[Colour] - 1;
    c.variation = p[Feeling];
    c.pressure = effort;
    c.voicing = poseNow.voice;
    c.breathDrive = std::clamp(poseNow.pressure / effort, 0.f, 1.5f);
    auto& a = c.anatomy;
    a = geometry;
    a.mix = p[Body];
    a.motion = p[Feeling];
    a.twin = p[Twin];
    a.interval = p[Interval];
    a.port = poseNow.nasal;
    a.length *= p[Length];
    a.feedback = p[Resonance];
    a.outlet *= .47f + .97f * poseNow.jaw;
    a.lock = .7f + .3f * p[Focus];
    a.muscles.blend = p[Material];
    a.muscles.stretch = std::clamp(p[Stretch] + .19f * support + .12f * reach, 0.f, 1.f);
    a.muscles.adduction = std::clamp(p[Closure] + .21f * support - .14f * reach, 0.f, 1.f);
    a.muscles.tongue = poseNow.tongue;
    a.muscles.throat = mouth.throat;
    a.muscles.hyoid = poseNow.jaw;
    a.muscles.variation = p[Feeling];
    a.muscles.body = .23f + .55f * p[Colour];
    a.muscles.abduction = (.035f + .28f * p[Air]) * (1 - .44f * opening);
    auto& song = c.song;
    song.drift = p[Drift];
    song.flutter = p[Roughness];
    song.vibrato = p[Vibrato] + wheel * 48;
    song.speed = p[Speed];
    song.focus = p[Focus];
    source.update(c, f, inv, velocity, seed, releasing);
    const float level = std::pow(env, .7f) * balance * velocity * (part ? p[Duet] : 1.f);
    gainStep = (level - gain) / quantum;
    pan = (part ? .55f : -.55f * p[Duet]) * p[Width];
    if (out)
    {
        const auto m = source.status();
        out->note = age;
        out->elapsed = elapsed;
        out->revision = line.revision;
        out->key = key;
        out->pitch = m.hz;
        out->envelope = env;
        out->area = poseNow.area;
        out->flow = poseNow.flow;
        out->pressure = poseNow.pressure;
        out->jaw = poseNow.jaw;
        out->tongue = poseNow.tongue;
        out->lips = poseNow.lips;
        out->nasal = poseNow.nasal;
        out->glottis = m.glottisArea;
        out->valveExcursion = std::min(1.f, excursion);
        out->contact = m.contactRatio;
        out->dentalGap = poseNow.dentalGap;
        out->sacInflation = poseNow.sacInflation;
        out->membraneMotion = poseNow.membraneMotion;
        out->tissue = m.tissueHz;
        out->cursor = pos;
        out->phone = event.phone;
        out->phase = progress;
    }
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
                v.gain += v.gainStep;
                const float wave = v.tract.process(v.source.next().l, inv) * v.gain * c.volume;
                v.lastL = std::lerp(wave * (1 - v.pan), v.tailL, v.fade);
                v.lastR = std::lerp(wave * (1 + v.pan), v.tailR, v.fade);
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
