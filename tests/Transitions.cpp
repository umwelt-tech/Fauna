#include "Ensemble.h"
#include "Lyrics.h"
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>

// Exercise changes between notes and also while resonators store energy.
// Build with ASan and UBSan for an offline release check.
int main()
{
    using namespace fauna;
    auto engine = std::make_unique<Ensemble>();
    helio::tract::Sequence script;
    std::string why;
    if (!helio::tract::compile("/ s aa tr iy m uw n", script, why))
        throw std::runtime_error(why);
    std::mt19937 random(12373);
    int count = 0;
    std::array<float, 1026> left{}, right{};
    for (const int rate : {8000, 22050, 44100, 48000, 96000, 192000, 384000})
    {
        engine->prepare(rate);
        for (int step = 0; step < 768; ++step)
        {
            auto& voice = library()[random() % total];
            auto p = voice.p;
            for (int id = SourceA; id < N; ++id)
            {
                auto& d = dials[id];
                int steps = int(std::round((d.hi - d.lo) / d.step));
                p[id] = d.lo + float(random() % (steps + 1)) * d.step;
            }
            if (step % 7 == 0)
                p[Outlets] = 0;
            if (step % 4 == 0)
                engine->input(p, step % 8 == 0 ? script : voice.score, 144, int(random() % 128), 117);
            if (step % 5 == 0)
                engine->input(p, script, 224, int(random() % 128), int(random() % 128));
            if (step % 11 == 0)
                engine->input(p, script, 176, 123, 0);
            if (step % 35 == 34)
                engine->input(p, script, 176, 120, 0);
            constexpr int blocks[] = {1, 7, 15, 16, 17, 31, 137, 256, 511, 1024};
            const int n = blocks[random() % std::size(blocks)];
            left.fill(0);
            right.fill(0);
            left[0] = right[0] = left[n + 1] = right[n + 1] = 42;
            engine->render(p, left.data() + 1, right.data() + 1, n);
            if (left[0] != 42 || left[n + 1] != 42 || right[0] != 42 || right[n + 1] != 42)
                throw std::runtime_error("render beyond block");
            for (int i = 1; i <= n; ++i)
                if (!std::isfinite(left[i]) || !std::isfinite(right[i]) || std::abs(left[i]) > .941f ||
                    std::abs(right[i]) > .941f || (step % 35 == 34 && (left[i] != 0 || right[i] != 0)))
                    throw std::runtime_error("output bounds or stuck sound");
            const auto v = engine->status();
            if (v.active > 16 || v.cursor >= script.size || !std::isfinite(v.pitch) ||
                !std::isfinite(v.pressure) || !std::isfinite(v.flow))
                throw std::runtime_error("invalid status");
            ++count;
        }
    }
    std::cout << count << " graph changes passed at seven sample rates\n";
}
