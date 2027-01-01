#include "Ensemble.h"
#include "Lyrics.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <fstream>
using namespace fauna;
void check(bool ok, const std::string& why)
{
    if (!ok)
        throw std::runtime_error(why);
}
int main(int argc, char** argv)
{
    auto engine = std::make_unique<Ensemble>();
    const auto& bank = library();
    check(bank.size() == total, "factory size");
    constexpr int n = 48000;
    std::vector<float> right;
    auto run = [&](const Preset& s, int key, float rate, int frames, int size, int held)
    {
        engine->prepare(rate);
        std::vector<float> left(frames);
        right.assign(frames, 0);
        engine->input(s.p, s.score, 144, key, 103);
        for (int start = 0; start < frames;)
        {
            if (start == held)
                engine->input(s.p, s.score, 128, key, 0);
            int amount = std::min(size, (start < held ? held : frames) - start);
            engine->render(s.p, left.data() + start, right.data() + start, amount);
            start += amount;
        }
        for (int i = 0; i < frames; ++i)
            check(std::isfinite(left[i]) && std::isfinite(right[i]) &&
                      std::max(std::abs(left[i]), std::abs(right[i])) < .941f,
                  "output bounds");
        return left;
    };
    if ((argc == 4 || argc == 5) && std::string(argv[1]) != "--measure")
    {
        int index = std::stoi(argv[1]) - 1;
        auto s = bank.at(index);
        if (std::string(argv[2]) != "-")
        {
            std::string why;
            check(helio::tract::compile(argv[2], s.score, why), "bad lyrics");
        }
        if (argc == 5)
        {
            int profile = std::stoi(argv[4]);
            check(profile >= 0 && profile < helio::fauna::count, "profile index");
            s.p[Species] = float(profile);
        }
        auto v = run(s, 57, n, n * 5, 187, n * 4);
        std::ofstream f(argv[3], std::ios::binary);
        f.write((char*)v.data(), v.size() * sizeof(float));
        return !f;
    }
    if (argc >= 2 && argc <= 4 && std::string(argv[1]) == "--measure")
    {
        int first = argc >= 3 ? std::stoi(argv[2]) : 1;
        int last = argc == 4 ? std::stoi(argv[3]) : total;
        check(first >= 1 && first <= last && last <= total, "measurement range");
        int index = 0;
        for (auto preset : bank)
        {
            if (++index < first || index > last)
                continue;
            preset.p[Volume] = -7;
            for (int key : {36, 43, 48, 55, 60, 67, 72, 79, 84})
            {
                auto v = run(preset, key, n, 2 * n, 256, n * 3 / 2);
                double energy = 0, peak = 0;
                for (int i = 0; i < int(v.size()); ++i)
                {
                    energy += .5 * (v[i] * v[i] + right[i] * right[i]);
                    peak = std::max(peak, double(std::max(std::abs(v[i]), std::abs(right[i]))));
                }
                std::cout << index << ' ' << key << ' ' << std::sqrt(energy / v.size()) << ' ' << peak << ' '
                          << preset.name << std::endl;
            }
        }
        return 0;
    }
    int id = 0;
    if (argc == 1)
        for (const auto& preset : bank)
        {
            for (int j = 0; j < N; ++j)
                check(preset.p[j] >= dials[j].lo && preset.p[j] <= dials[j].hi, preset.name);
            check(!preset.tags.empty() && !preset.description.empty() && !preset.family.empty(), "metadata");
            check(preset.p[Sustain] > 0 && preset.words.empty() && !preset.score.size,
                  "natural voice " + preset.name);
            const auto route = Routing(preset.p);
            check(route.output != 0 && route.output == unsigned(preset.p[Outlets]),
                  "unwired output " + preset.name);
            for (int i = 0; i < 4; ++i)
                check(route.input[i] == unsigned(preset.p[Inputs1 + 4 * i]), "dead branch " + preset.name);
            auto v = run(preset, 60, n, 2 * n, 256, n * 3 / 2);
            double energy = 0, pk = 0;
            for (auto x : v)
            {
                energy += x * x;
                pk = std::max(pk, double(std::abs(x)));
            }
            std::cout << ++id << ' ' << std::sqrt(energy / v.size()) << ' ' << pk << ' ' << preset.name
                      << std::endl;
            check(pk > .0001, "silent " + preset.name);
        }
    for (int i : {0, 4, 11, 17, 23, 24, 29, 34, 40, 47})
        for (int rate : {32000, 44100, 96000})
        {
            auto v = run(bank[i], 57, rate, 4 * rate, 71, rate);
            check(engine->status().active == 0, "hanging voice " + bank[i].name);
            check(v == run(bank[i], 57, rate, 4 * rate, 512, rate), "block dependence " + bank[i].name);
        }

    // The source profile must survive the lyrics layer and every profile
    // must be able to sing different lyrics without changing oscillators.
    std::vector<float> first;
    for (int j = 0; j < helio::fauna::count; j++)
    {
        Preset x = bank[10];
        x.p[Species] = float(j);
        naturalStructure(x.p, j);
        auto a = run(x, 54, n, n, 213, n);
        if (j == 0)
            first = a;
        else
            check(a != first, "species lost during lyrics");
        std::string why;
        check(helio::tract::compile("/ m iy n", x.score, why), "custom phones");
        auto b = run(x, 54, n, n, 213, n);
        check(a != b, "phonemes lost");
    }
    // Sustained motion comes from the organism with no score attached.
    for (int i : {0, 8, 12, 16, 18, 20, 22, 23, 24, 30, 39, 47})
    {
        const auto& s = bank[i];
        engine->prepare(n);
        engine->input(s.p, s.score, 144, 60, 103);
        std::array<float, 800> left{}, rightChannel{};
        const float expected = 440 * std::exp2((60 - 69 + s.p[Register]) / 12);
        double cents = 0;
        int count = 0;
        struct Span
        {
            float lo = 1e6f, hi = -1e6f;
            void add(float x)
            {
                lo = std::min(lo, x);
                hi = std::max(hi, x);
            }
            float range() const { return hi - lo; }
        } jaw, tongue, pressure, pitch, aperture, contact, sac, membrane, sound, movement;
        for (int frame = 0; frame < 5 * n; frame += int(left.size()))
        {
            left.fill(0);
            rightChannel.fill(0);
            engine->render(s.p, left.data(), rightChannel.data(), int(left.size()));
            if (frame < 2 * n)
                continue;
            const auto d = engine->status();
            check(d.active == 1 && d.cursor == -1, "lost natural movement " + s.name);
            movement.add(d.movement[0]);
            jaw.add(d.jaw);
            tongue.add(d.tongue);
            pressure.add(d.pressure);
            pitch.add(d.pitch);
            cents += 1200 * std::log2(d.pitch / expected);
            ++count;
            aperture.add(d.valveExcursion);
            contact.add(d.contact);
            sac.add(d.sacInflation);
            membrane.add(d.membraneMotion);
            for (auto sample : left)
                sound.add(sample);
        }
        check(movement.range() > .0001f, "static source " + s.name);
        if (i == 0 || i == 8 || i == 12)
        {
            check(jaw.range() > .04f && tongue.range() > .04f, "static articulation " + s.name);
            check(pressure.range() > .1f, "static breath " + s.name);
            check(aperture.range() > .01f && contact.range() > .01f, "static valve " + s.name);
        }
        check(pitch.lo > 0 && pitch.range() > .005f * pitch.lo, "static pitch " + s.name);
        check(std::abs(cents / count) < 15, "off-centre sustain " + s.name);
        check(sound.range() > .001f, "silent sustain " + s.name);
    }
    // Direct radiation bypasses all cavities and the oral solver.
    auto insect = bank[20];
    insect.p[Outlets] = 1;
    auto pure = run(insect, 60, n, n, 191, n);
    insect.p[Teeth] = 1;
    insect.p[Beak] = 1;
    insect.p[Tongue] = 1;
    insect.p[Stage1] = float(Chamber::Mouth);
    insect.p[Scale1] = .97f;
    check(run(insect, 60, n, n, 191, n) == pure, "disconnected mouth leaked");
    insect.p[Outlets] = 4;
    check(run(insect, 60, n, n, 191, n) != pure, "attached mouth inaudible");
    insect.p[Inputs1] = 0;
    auto disconnected = run(insect, 60, n, n, 191, n);
    check(std::all_of(disconnected.begin(), disconnected.end(), [](float v) { return v == 0; }),
          "jet from disconnected branch");
    for (int type = 1; type <= 7; ++type)
    {
        auto dry = bank[12];
        dry.p[Outlets] = 1;
        dry.p[SourceA] = float(type);
        auto plain = run(dry, 60, n, n, 191, n);
        std::string why;
        check(helio::tract::compile("/ s iy m aa", dry.score, why), "articulation compiler");
        check(run(dry, 60, n, n, 191, n) != plain, "script not applied to non-oral source");
        check(helio::tract::compile("", dry.score, why) && !dry.score.size, "clear script");
        check(run(dry, 60, n, n, 191, n) == plain, "articulation leaked after removal");
    }
    // B drives a separate mouth. Its jets and releases must follow the
    // same gain as its vibrating tissue, even when routed via two stages.
    {
        auto b = bank[12];
        std::string why;
        check(helio::tract::compile("/ s iy t aa", b.score, why), "compile branch test");
        b.p[SourceB] = float(Organ::Larynx);
        b.p[Stage1] = float(Chamber::Mouth);
        b.p[Inputs1] = 2;
        b.p[Stage2] = float(Chamber::Sac);
        b.p[Inputs2] = 4;
        b.p[Outlets] = 8;
        auto energy = [](const std::vector<float>& samples)
        {
            double sum = 0;
            for (auto v : samples)
                sum += v * v;
            return sum;
        };
        b.p[MixB] = 1;
        double full = energy(run(b, 60, n, n, 191, n));
        b.p[MixB] = .001f;
        double low = energy(run(b, 60, n, n, 191, n));
        check(full > .01 && low < full * .000002, "unattenuated mouth jet on B");
        b.p[MixB] = 0;
        check(energy(run(b, 60, n, n, 191, n)) == 0, "muted B leaks");
        b.p[Outlets] = 3;
        auto a = energy(run(b, 60, n, n, 191, n));
        b.p[MixB] = .001f;
        check(std::abs(energy(run(b, 60, n, n, 191, n)) / a - 1) < .01, "discontinuous gain at B mute");
    }
    auto struck = bank[0];
    struck.p[Decay] = .25f;
    struck.p[Sustain] = 0;
    run(struck, 60, n, n, 241, n);
    check(engine->status().active == 0, "fully decayed notes release their slots under a held key");
    auto x = bank[12];
    auto score = x.score;
    std::string why;
    check(!helio::tract::compile("/ wrong", score, why) && score.size == x.score.size,
          "transactional phones");
    check(!helio::tract::compile(std::string(241, 'a'), score, why), "oversized lyric");
    check(helio::tract::compile("/ m uw n _ l ay t", score, why), "consonant script");
    engine->prepare(n);
    std::vector<float> l(n), r(n);
    auto render = [&]
    {
        std::fill(l.begin(), l.end(), 0);
        std::fill(r.begin(), r.end(), 0);
        engine->render(x.p, l.data(), r.data(), n);
        for (int i = 0; i < n; i++)
            check(std::isfinite(l[i]) && std::abs(l[i]) < .941f && std::isfinite(r[i]), "polyphony");
    };
    auto send = [&](int status, int a, int b) { engine->input(x.p, score, status, a, b); };
    send(176, 64, 127);
    for (int i = 0; i < 33; i++)
    {
        send(144, 40 + i, 92);
        send(128, 40 + i, 0);
    }
    render();
    check(engine->status().active == 16, "sustain and stealing");
    send(176, 64, 0);
    render();
    render();
    check(engine->status().active == 0, "pedal up");
    send(144, 52, 117);
    render();
    render();
    render();
    check(engine->status().cursor == 5 && std::abs(engine->status().phase - holdPhase) < .001f,
          "hold last vowel");
    send(128, 52, 0);
    engine->render(x.p, l.data(), r.data(), n / 12);
    check(engine->status().cursor == 6, "release into final consonant");
    render();
    render();
    check(engine->status().active == 0, "consonant release");
    send(144, 56, 110);
    engine->render(x.p, l.data(), r.data(), n / 20);
    check(engine->status().cursor == 0, "new key restarts score");
    engine->panic();
    render();
    check(engine->status().active == 0 && *std::max_element(l.begin(), l.end()) == 0, "panic");
    std::cout << "Pass all profiles with lyrics, repeatability, sustain, voice stealing and motor score\n";
}
