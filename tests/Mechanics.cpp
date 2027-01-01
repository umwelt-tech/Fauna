#include "Fauna.h"
#include "Lyrics.h"
#include <iostream>
#include <stdexcept>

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
    pressurelessSource();
    std::cout
        << "Pass motor compilation, tissue inertia, contacts, nasal flow, jets and pressure-driven motion\n";
}
