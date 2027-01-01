#include "Fauna.h"
#include "Lyrics.h"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace
{
using namespace helio::tract;
constexpr float inv = 1.f / 48000, frame = 16 * inv;

void check(bool ok, const char* why)
{
    if (!ok)
        throw std::runtime_error(why);
}

Line script(std::string_view text)
{
    Line line;
    std::string why;
    if (!compile(text, line, why))
        throw std::runtime_error(why);
    return line;
}

float minimum(const Pose& pose)
{
    return *std::min_element(pose.area.begin(), pose.area.end());
}

void motorScore()
{
    const auto word = script("moon");
    const auto phones = script("/ M uw N");
    check(word.size == 3 && phones.size == word.size, "dictionary and phonetic event count");
    for (int i = 0; i < word.size; ++i)
    {
        check(word.event[i].ms > 0 && word.event[i].phone == phones.event[i].phone,
              "dictionary and phonetic sequence");
        for (int k = 0; k < muscles; ++k)
            if (k != Breath) // The dictionary also supplies lexical stress.
                check(word.motor[i].drive(Muscle(k), .5f) == phones.motor[i].drive(Muscle(k), .5f),
                      "dictionary and phonetic recruitment");
    }
    const auto glide = script("/ ay");
    check(glide.motor[0].drive(Root, 0) < 0 && glide.motor[0].drive(Root, 1) > 0, "tongue advances in ay");

    Mouth mouth;
    Anatomy body;
    auto tick = [&](int i) { return mouth.advance(word.motor[i], .5f, body, frame); };
    for (int k = 0; k < 180; ++k)
        tick(0);
    const Pose m = tick(0);
    check(minimum(m) < .001f && m.nasal > .8f && m.flow > .05f && m.place > .9f, "nasal bypass at m");
    check(minimum(tick(1)) < .02f, "muscle command teleported the lips");
    for (int k = 0; k < 180; ++k)
        tick(1);
    const Pose u = tick(1);
    check(minimum(u) > .1f && u.nasal < .01f && u.length > m.length, "rounded oral vowel after m");
    for (int k = 0; k < 180; ++k)
        tick(2);
    const Pose n = tick(2);
    check(minimum(n) < .01f && n.nasal > .8f && n.place < .9f && n.flow > .05f, "nasal bypass at n");
}

void flow()
{
    const auto line = script("/ s p t k tr");
    // Isolate turbulence, with no periodic excitation in the tract.
    auto play = [](Mouth& mouth)
    {
        float energy = 0;
        for (int k = 0; k < 16; ++k)
        {
            const float x = mouth.process(0, inv);
            energy += x * x;
        }
        return energy;
    };
    Anatomy body;
    body.pressure = 0;
    Mouth still;
    for (int i = 0; i < line.size; ++i)
        for (int k = 0; k < 300; ++k)
        {
            auto& p = still.advance(line.motor[i], k / 300.f, body, frame);
            check(p.flow == 0 && play(still) == 0, "airless motion produced a jet");
        }

    body.pressure = 1;
    auto vowel = script("/ aa");
    Mouth throat;
    auto inletFlow = [&](float inlet)
    {
        body.valveArea = inlet;
        float flow = 0;
        for (int j = 0; j < 150; ++j)
            flow = throat.advance(vowel.motor[0], .5f, body, frame).flow;
        return flow;
    };
    const auto blocked = inletFlow(0), narrow = inletFlow(.035f), open = inletFlow(.12f);
    check(blocked == 0 && narrow > 0 && open > 2 * narrow, "oral flow tracks the driving valve");
    body.valveArea = .077f;
    Mouth hiss;
    float energy = 0;
    for (int k = 0; k < 300; ++k)
    {
        auto& p = hiss.advance(line.motor[0], .5f, body, frame);
        check(minimum(p) > 0 && minimum(p) < .12f && p.voice < .05f, "s needs a narrow groove");
        energy += play(hiss);
    }
    check(energy > .01f, "constricted airflow should excite a fricative without voicing");

    for (int i : {1, 2, 3})
    {
        Mouth stop;
        float peakFlow = 0, closed = 0, release = 0;
        for (int k = 0; k < 300; ++k)
        {
            const auto& p = stop.advance(line.motor[i], k / 300.f, body, frame);
            const float power = play(stop);
            if (k >= 90 && k < 150)
            {
                check(minimum(p) < .001f && p.flow < .001f && p.pressure < .01f,
                      "sealed stop failed to equalise pressure");
                closed += power;
            }
            if (k >= 150)
            {
                peakFlow = std::max(peakFlow, p.flow);
                release += power;
            }
        }
        check(peakFlow > .7f && release > closed + .001f, "stop did not vent stored pressure");
    }

    // With the same constant motor drive and no periodic command, only
    // airflow should repeatedly open and close a relaxed tongue tip.
    for (float pressure : {0.f, 1.f})
    {
        body.pressure = pressure;
        Mouth trill;
        int openings = 0;
        bool shut = true;
        for (int k = 0; k < 600; ++k)
        {
            const auto& p = trill.advance(line.motor[4], .5f, body, frame);
            if (minimum(p) < .001f)
                shut = true;
            if (minimum(p) > .1f && shut)
            {
                ++openings;
                shut = false;
            }
        }
        check(pressure > 0 ? openings >= 3 : openings <= 1, "tongue flutter must depend on flow");
    }
}

void vowelsRemainOpen()
{
    // Keep the high front vowels playable at the jaw and diction extremes.
    for (int id = 0; id < sounds; ++id)
    {
        if (!vocalic(id))
            continue;
        const auto line = script(std::string("/ ") + phones[id].code);
        for (float beak : {0.f, 1.f})
            for (float jaw : {0.f, 1.f})
            {
                Anatomy body;
                body.beak = beak;
                body.jaw = jaw;
                body.tongue = 1 - jaw;
                Mouth mouth;
                for (int i = 0; i < 240; ++i)
                {
                    auto& p = mouth.advance(line.motor[0], i / 240.f, body, frame);
                    check(minimum(p) > .1f && p.flow > .05f, "vowel occluded");
                }
            }
    }
}

void hybridMouth()
{
    const auto consonants = script("/ f s sh th p");
    auto hiss = [&](int index, float teeth)
    {
        Mouth mouth;
        Anatomy body;
        body.teeth = teeth;
        float energy = 0;
        Pose pose;
        for (int k = 0; k < 320; ++k)
        {
            pose = mouth.advance(consonants.motor[index], .38f, body, frame);
            for (int n = 0; n < 16; ++n)
            {
                const float x = mouth.process(0, inv);
                if (k >= 160)
                    energy += x * x;
            }
        }
        return std::pair{pose, energy};
    };
    const auto [bare, smooth] = hiss(0, 0);
    const auto [bite, sharp] = hiss(0, 1);
    check(bite.dentalGap < bare.dentalGap && minimum(bite) < minimum(bare) && bite.flow < bare.flow,
          "incisors did not restrict the lip jet");
    check(sharp > smooth * 1.5f, "teeth had no effect on unvoiced frication");
    const auto s = hiss(1, .65f), sh = hiss(2, .65f), th = hiss(3, .65f), p = hiss(4, .65f);
    check(sh.first.place < s.first.place && s.second > 1.25f * std::max(sh.second, th.second) &&
              std::min(sh.second, th.second) > .001f,
          "tongue placement failed to redirect the jet at the teeth");
    check(p.first.flow < .001f && p.second < .0001f, "sealed lips leaked past the incisors");

    // All three mouths receive identical tissue excitation. The side
    // branches must change the radiated waveform, not only the UI meters.
    namespace bio = helio::fauna;
    const auto vowel = script("/ aa");
    for (float rate : {8000.f, 48000.f, 192000.f})
    {
        const float dt = 1 / rate;
        bio::Voice source;
        bio::Controls c;
        c.anatomy = bio::specimens[0].body;
        Anatomy body;
        body.teeth = body.beak = 1;
        Mouth plain, balloon, composite, still;
        float reference = 0, sacDiff = 0, membraneDiff = 0, vibration = 0, inflated = 0;
        for (int i = 0; i < int(.17f * rate); i += 16)
        {
            source.update(c, 220, dt, .9f, 1234, false);
            auto advance = [&](Mouth& m) { return m.advance(vowel.motor[0], .5f, body, 16 * dt); };
            body.sac = body.membrane = 0;
            body.pressure = 1;
            advance(plain);
            body.sac = 1;
            inflated = advance(balloon).sacInflation;
            body.membrane = 1;
            vibration = std::max(vibration, advance(composite).membraneMotion);
            body.pressure = 0;
            const auto atRest = advance(still);
            check(atRest.sacInflation == 0 && atRest.membraneMotion == 0, "undriven side branch moved");
            for (int n = 0; n < 16; ++n)
            {
                const auto drive = source.next().l;
                const float x = plain.process(drive, dt), y = balloon.process(drive, dt),
                            z = composite.process(drive, dt);
                check(still.process(0, dt) == 0, "hybrid mouth generated energy without pressure");
                reference += x * x;
                sacDiff += (y - x) * (y - x);
                membraneDiff += (z - y) * (z - y);
            }
        }
        check(reference > .001f && std::isfinite(sacDiff + membraneDiff) &&
                  std::min(sacDiff, membraneDiff) > .001f * reference,
              "hybrid anatomy did not alter the radiated voice");
        check(inflated > .1f && inflated <= 1 && vibration > .01f && vibration <= 1,
              "sac and membrane motion telemetry");
        for (int i = 0; i < int(.25f * rate); i += 16)
            balloon.advance(vowel.motor[0], .5f, body, 16 * dt);
        check(balloon.advance(vowel.motor[0], .5f, body, 16 * dt).sacInflation < .35f * inflated,
              "sac failed to deflate after pressure release");
    }
}

void pressurelessSource()
{
    namespace bio = helio::fauna;
    for (const auto& s : bio::specimens)
    {
        bio::Voice voice;
        bio::Controls c;
        c.species = s.species;
        c.anatomy = s.body;
        c.pressure = 0;
        for (int i = 0; i < 4096; ++i)
        {
            if (i % 16 == 0)
                voice.update(c, 220, inv, .9f, 1234, false);
            auto x = voice.next();
            check(x.l == 0 && x.r == 0, "silent valve emitted a carrier");
        }
        auto status = voice.status();
        check(status.tissueHz == 0 && status.organFlow == 0, "valve oscillated without pressure");
        c.pressure = 1;
        float peak = 0;
        for (int i = 0; i < 8192; ++i)
        {
            if (i % 16 == 0)
                voice.update(c, 220, inv, .9f, 1234, false);
            peak = std::max(peak, std::abs(voice.next().l));
        }
        check(peak > .001f && voice.status().tissueHz > 0, "valve failed to start under pressure");
    }
}
} // namespace

int main()
{
    motorScore();
    flow();
    vowelsRemainOpen();
    hybridMouth();
    pressurelessSource();
    std::cout << "Pass motor compilation, tissue inertia, contact, jets, teeth, side sac and membrane\n";
}
