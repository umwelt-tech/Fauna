#include "Ensemble.h"
#include <bit>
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
        v.source = {};
        v.lastL = v.lastR = 0;
    }
    for (auto& x : cc)
        x = {};
    master = 0;
    serial = 0;
    view = {};
}
void Ensemble::input(const Patch& p, const tract::Sequence& motion, int status, int a, int b) noexcept
{
    const int channel = status & 15, type = status & 240;
    auto& c = cc[channel];
    if (type == 144 && b)
    {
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
            v.line = motion;
            v.source = {};
            v.bodies = {};
            v.kinds = {};
            v.route = {};
            v.last = v.prior = v.fadeWire = 0;
            v.mix = p[MixB];
            v.pos = 0;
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
    // A lack of motor commands is a normal, indefinitely playable body.
    // The controller supplies time, force, mobility and recruitment only.
    const bool scripted = line.size > 0;
    const int anchor = line.hold;
    if (!pressed)
    {
        releasedTime += dt;
        if (pos < anchor || anchor < 0 || anchor == line.size - 1 || releasedTime >= .42f)
            releasing = true;
        else if (pos == anchor)
            time = std::max(time, line.cue[pos].duration * .92f);
    }
    if (scripted && time >= line.cue[pos].duration)
    {
        if (pos + 1 < line.size)
        {
            time -= line.cue[pos].duration;
            ++pos;
        }
        else
            releasing = true;
    }
    const auto& cue = line.cue[pos];
    const auto& motor = scripted ? line.motor[pos] : resting;
    const float progress = scripted ? std::min(1.f, time / cue.duration) : 0;
    if (scripted)
    {
        time += dt * p[Pace];
        if (pressed && pos == anchor)
            time = std::min(time, cue.duration * holdPhase);
    }
    // The envelope is shared by respiratory pressure and projection. Keep
    // enough air for the lead-in to a word even on a struck, dying sound.
    elapsed += dt;
    if (releasing)
        env *= std::exp(-7.f * dt / p[Tail]);
    else if (elapsed < p[Attack])
        env = std::min(1.f, env + dt / p[Attack]);
    else
    {
        float sustain = pos < anchor ? std::max(.58f, p[Sustain]) : p[Sustain];
        if (elapsed - dt < p[Attack])
            env = 1;
        env = std::lerp(sustain, env, std::exp(-4.60517f * dt / p[Decay]));
    }
    const bool exhausted = p[Sustain] == 0 && elapsed >= p[Attack] && pos >= anchor;
    if ((releasing || exhausted) && env < .0001f)
    {
        key = -1;
        lastL = lastR = 0;
        return;
    }

    auto geometry = anatomy(species);
    phrase.move(dt, species, p[Pace], velocity);
    const float motion = p[Feeling] * p[Depth] * std::clamp(elapsed * 6, 0.f, 1.f);
    const float support = motion * phrase.support;
    const float reach = motion * phrase.reach;
    const float opening = motion * phrase.opening;
    const float drive = std::pow(env, .3f) * (.65f + .42f * velocity);
    const float effort = p[Effort] * (1 + .32f * pressure) * (1 + .31f * support);
    auto unit = [](float v) { return std::clamp(v, 0.f, 1.f); };
    auto force = [&](tract::Muscle m) { return motor.drive(m, progress); };
    // The same commands can deform a non-oral body. Changes in longitudinal
    // tension, outlet constriction and volume reach any attached organ.
    const float shaped = scripted ? p[SpeechMix] : 0;
    const float extend =
        shaped * (.3f * force(tract::Round) + .19f * force(tract::Root) - .14f * force(tract::Jaw));
    const float pinch =
        shaped * (.54f * force(tract::Lips) + .27f * force(tract::Tip) + .18f * force(tract::Dorsum));
    const float openingDrive = unit(1 - 1.3f * std::abs(force(tract::Glottis)) - .7f * pinch);
    const float supply = effort * drive * cue.force;
    auto mouth = mouthFor(p, geometry, supply);
    mouth.jaw = unit(mouth.jaw + cue.mobility * (.43f * opening - .12f * reach));
    mouth.tongue = unit(mouth.tongue + cue.mobility * (.42f * reach - .22f * opening));
    mouth.throat = unit(mouth.throat + cue.mobility * (.32f * opening + .21f * reach));
    mouth.nasal = unit(mouth.nasal + cue.mobility * .19f * (reach - opening));
    const auto next = Routing(p);
    bool changed = next != route;
    route = next;
    // A branch driven only by B can generate sound of its own (for
    // example a mouth jet). Apply B strength once, at its first junction
    // with A or the outlet. Normalise by the power actually entering it.
    const float strength = p[MixB];
    auto junctionGain = [&](unsigned mask)
    {
        int b = 0;
        for (unsigned bits = mask; bits; bits &= bits - 1)
            b += route.drivers[std::countr_zero(bits)] == 2;
        int a = std::popcount(mask) - b;
        return a ? 1 / std::sqrt(a + b * strength * strength) : 1 / std::sqrt(float(std::max(1, b)));
    };
    outputGain = junctionGain(route.output);
    int oral = -1;
    std::array<tract::Pose, 2> loads{};
    for (auto& pose : loads)
    {
        pose.pressure = supply * unit(force(tract::Breath));
        pose.voice = openingDrive;
        pose.jaw = mouth.jaw;
        pose.tongue = mouth.tongue;
        pose.nasal = mouth.nasal;
    }
    for (int j = 0; j < 4; ++j)
    {
        int index = Stage1 + 4 * j;
        auto type = route.input[j] ? Chamber(int(p[index])) : Chamber::Bypass;
        if (kinds[j] != type)
        {
            changed = true;
            kinds[j] = type;
        }
        auto& body = bodies[j];
        body.set(type, route.input[j], p[index + 2] + .045f * reach + extend * .56f,
                 p[index + 3] - .044f * support + pinch * .25f, inv, supply);
        body.gain = junctionGain(route.input[j]);
        if (type == Chamber::Mouth)
        {
            auto input = route.drivers[j + 2];
            float aperture = 0;
            for (int i = 0; i < 2; ++i)
                if (input & (1u << i))
                {
                    const float weight = input == 3 && i == 1 ? strength : 1.f;
                    aperture = std::max(aperture, weight * source[i].meanExcursion());
                }
            mouth.valveArea = .12f * std::clamp(aperture, 0.f, 2.f);
            auto& result = body.shape(motor, progress, mouth, dt);
            for (int i = 0; i < 2; ++i)
                if (input & (1u << i))
                {
                    loads[i] = result;
                    oral = i;
                }
        }
    }
    if (changed)
    {
        prior = last;
        fadeWire = 1;
    }
    // Smooth muscular pitch changes independently of the driving command.
    const float accent = pos == anchor ? unit(1.5f - 2 * progress) : 1.f;
    inflection += (cue.bend * accent - inflection) * (dt * 28);
    bend += (inflection * p[Depth] + .58f * support + .29f * reach) * (1 - p[Focus]);
    float f = 440 * std::exp2((key - 69.f + bend + p[Register] + (part ? p[Interval] - .071f : 0)) / 12);
    bio::Controls c;
    for (int i = 0; i < 2; ++i)
    {
        int idx = SourceA + 4 * i;
        auto type = (route.live & (1u << i)) ? Organ(int(p[idx])) : Organ::Off;
        const auto& poseNow = loads[i];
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
        const float hz = i ? f * std::exp2(p[PitchB] / 12) : f;
        source[i].update(type, c, hz, inv, velocity, seed + 719 * i, releasing, p[idx + 1] + extend * .21f,
                         p[idx + 2] + .042f * support - .049f * reach - .28f * extend,
                         p[idx + 3] + .07f * opening + .21f * pinch);
    }
    mixStep = (p[MixB] - mix) / quantum;
    const int lead = (route.live & 1u) ? 0 : 1;
    const auto& poseNow = loads[oral >= 0 ? oral : lead];
    const auto m = source[lead].status();
    phrase.flow = oral >= 0 ? poseNow.flow : std::max(0.f, m.organFlow * .001f);
    const float level = std::pow(env, .7f) * balance * velocity * (part ? p[Duet] : 1.f);
    gainStep = (level - gain) / quantum;
    pan = (part ? .55f : -.55f * p[Duet]) * p[Width];
    if (out)
    {
        for (int i = 0; i < 2; ++i)
        {
            out->movement[i] = source[i].movement();
            out->impact[i] = source[i].impact();
        }
        for (int i = 0; i < 4; ++i)
            out->vibration[i] = bodies[i].vibration();
        out->note = age;
        out->elapsed = elapsed;
        out->revision = line.revision;
        out->key = key;
        out->pitch = m.hz;
        out->envelope = env;
        out->area = poseNow.area;
        out->flow = phrase.flow;
        out->pressure = oral >= 0 ? poseNow.pressure : m.organPressure;
        out->jaw = poseNow.jaw;
        out->tongue = poseNow.tongue;
        out->lips = poseNow.lips;
        out->nasal = poseNow.nasal;
        out->glottis = m.glottisArea;
        out->valveExcursion = std::min(1.f, source[lead].meanExcursion());
        out->contact = m.contactRatio;
        out->dentalGap = poseNow.dentalGap;
        out->sacInflation = poseNow.sacInflation;
        out->membraneMotion = poseNow.membraneMotion;
        out->tissue = m.tissueHz;
        out->cursor = scripted ? pos : -1;
        out->phase = progress;
    }
}
float Ensemble::Note::next(float inv) noexcept
{
    float bus[6]{};
    mix += mixStep;
    if (route.live & 1)
        bus[0] = source[0].next();
    if (route.live & 2)
        bus[1] = source[1].next();
    auto sum = [&](unsigned bits, bool scaleB)
    {
        float pressure = 0;
        for (; bits; bits &= bits - 1)
        {
            const int j = std::countr_zero(bits);
            pressure += bus[j] * (scaleB && route.drivers[j] == 2 ? mix : 1.f);
        }
        return pressure;
    };
    for (int i = 0; i < 4; ++i)
        if (auto& stage = bodies[i]; stage.inputs)
            bus[i + 2] = stage.process(sum(stage.inputs, route.drivers[i + 2] == 3) * stage.gain, inv);
    fadeWire = std::max(0.f, fadeWire - 350 * inv);
    return last = std::lerp(sum(route.output, true) * outputGain, prior, fadeWire);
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
                const float wave = v.next(inv) * v.gain * c.volume;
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
