struct Timeline final : Diagram
{
    tract::Line score;
    bool linked = false;
    int inspect = -1;
    float phase = 0;
    std::array<float, tract::Line::max + 1> edges{};
    int first = 0, stop = 0;
    std::function<void(int, float)> preview;
    // The score describes the command. At the right, record the actual
    // response over the latest two seconds, including time on a held vowel.
    struct Sample
    {
        float time;
        std::array<float, 4> value;
    };
    std::array<Sample, 128> history;
    int write = 0, recorded = 0;
    void update(const Display& d, const Patch& patch)
    {
        if (!d.active || d.note != view.note)
            recorded = 0;
        if (d.active && (recorded == 0 || d.elapsed > view.elapsed))
        {
            history[write] = {d.elapsed, {d.jaw, d.tongue, d.lips, d.valveExcursion}};
            write = (write + 1) % int(history.size());
            recorded = std::min(recorded + 1, int(history.size()));
        }
        Diagram::update(d, patch);
    }
    void live(G& g, const C* colours)
    {
        label(g, "Live", {680, 99, 119, 23}, 15, mint, Justification::centred, false, true);
        g.setColour(dim);
        g.drawVerticalLine(671, 99, 217);
        if (recorded == 0)
        {
            label(g, "Play a key", {681, 144, 118, 33}, 15, dim, Justification::centred, false, true);
            return;
        }
        for (int j = 0; j < 4; ++j)
        {
            Path curve;
            for (int i = 0; i < recorded; ++i)
            {
                const auto& sample = history[(write + int(history.size()) - 1 - i) % history.size()];
                float age = view.elapsed - sample.time;
                if (age > 2.f)
                    break;
                PointF pos{799 - 60 * age, 137.f + 23 * j - 18 * (sample.value[j] - .5f)};
                if (i == 0)
                {
                    curve.startNewSubPath(pos);
                    g.setColour(colours[j]);
                    g.fillEllipse(R(6, 6).withCentre(pos));
                }
                else
                    curve.lineTo(pos);
            }
            trace(g, curve, colours[j]);
        }
    }
    void scrub(float x)
    {
        if (first == stop)
            return;
        inspect = first;
        while (inspect + 1 < stop && x >= edges[inspect + 1])
            ++inspect;
        phase = jlimit(0.f, 1.f, (x - edges[inspect]) / (edges[inspect + 1] - edges[inspect]));
        preview(inspect, phase);
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        Diagram::mouseDown(e);
        if (active < 0 && R(94, 99, 574, 114).contains(e.position))
            scrub(e.position.x);
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (inspect >= 0)
            scrub(e.position.x);
        else
            Diagram::mouseDrag(e);
    }
    void mouseUp(const MouseEvent& e) override
    {
        if (inspect >= 0)
        {
            inspect = -1;
            preview(-1, 0);
        }
        Diagram::mouseUp(e);
    }
    explicit Timeline(Instrument& inst) : Diagram(inst) { setComponentID("score"); }
    void paint(G& g) override
    {
        handles.clear();
        plate(g, getLocalBounds().toFloat());
        if (!score.size)
        {
            label(g, "Natural voice", {26, 100, 780, 38}, 23, mint, Justification::centred, false, true);
            label(g, "The anatomy plays on its own. Apply a phrase to move the parts over time.",
                  {20, 138, 788, 30}, 17, ink, Justification::centred);
            label(g,
                  Routing::hasMouth(p) ? "Try Follow the moon or enter phonemes with / m uw n."
                                       : "For speech sounds, connect a Mouth in Construction.",
                  {20, 170, 788, 30}, 16, dim, Justification::centred);
            node(g, Pace, {694, 208}, {633, 224, 172, 29}, mint, -1);
            node(g, SpeechMix, {170, 208}, {93, 224, 167, 29}, rose);
            return;
        }
        const bool playing = view.active && view.revision == score.revision;
        const int cursor = inspect >= 0 ? inspect : playing && view.cursor < score.size ? view.cursor : -1;
        // Use the same durations as the audio clock. Follow long phrases
        // in a moving window while preserving the relative event widths.
        int start = inspect >= 0 ? first : std::max(0, std::min(cursor - 6, score.size - 14));
        int end = std::min(score.size, start + 14);
        first = start;
        stop = end;
        int vowel = score.hold;
        float duration = 0, window = 0;
        for (int i = 0; i < score.size; ++i)
        {
            float ms = score.cue[i].duration;
            if (vowel < 0 || i < vowel)
                duration += ms;
            if (i == vowel)
                duration += ms * holdPhase;
            if (i >= start && i < end)
                window += ms;
        }
        String tally = String(score.size) + (score.size == 1 ? " sound" : " sounds") + "   /   " +
                       String(duration / p[Pace], 2) + (vowel < 0 ? " s" : " s before hold");
        label(g, tally, {453, 11, 353, 30}, 15, dim, Justification::centredRight);
        constexpr tract::Muscle muscles[] = {tract::Jaw, tract::Dorsum, tract::Lips, tract::Glottis};
        const char* captions[] = {"Jaw", "Tongue", "Lips", "Glottis"};
        C colours[] = {mint, rose, gold, blue};
        Path lines[4];
        float x = 94, y = 125;
        float width = 460 + 104 * (2.4f - p[Pace]) / 2.05f;
        for (int j = 0; j < 4; ++j)
        {
            label(g, captions[j], {20, y + 23 * j, 72, 24}, 14, colours[j]);
            g.setColour(edge);
            g.drawHorizontalLine(int(y + 12 + j * 23), 94, 669);
        }
        g.setColour(dim);
        g.drawHorizontalLine(98, 94, 802);
        g.drawHorizontalLine(123, 94, 802);
        live(g, colours);
        float pen = -1;
        for (int i = start; i < end; ++i)
        {
            edges[i] = x;
            float w = score.cue[i].duration / window * width;
            const auto& m = score.motor[i];
            bool current = i == cursor;
            if (current)
            {
                g.setColour(mint.withAlpha(.065f));
                g.fillRect(x, 102.f, w, 113.f);
                pen = x + w * (inspect >= 0 ? phase : view.phase);
            }
            g.setColour(dim.withAlpha(.5f));
            g.drawLine(x, 99, x, 217, 1);
            if (current)
            {
                g.setColour(mint);
                g.fillRect(x, 99.f, w - 1, 23.f);
            }
            label(g, String(tract::phones[score.event[i].phone].code).toUpperCase(), {x, 99, w - 2, 23}, 14,
                  current ? bg : ink, Justification::centred, true);
            for (int step = 0; step <= 24; ++step)
            {
                float f = step / 24.f;
                for (int j = 0; j < 4; ++j)
                {
                    float drive = m.drive(muscles[j], f) * (j == 3 ? 1 : .72f + .32f * p[SpeechMix]);
                    PointF q{x + f * w, y + 12 + 23 * j - 9 * drive};
                    if (i == start && step == 0)
                        lines[j].startNewSubPath(q);
                    else
                        lines[j].lineTo(q);
                }
            }
            x += w;
        }
        edges[end] = x;
        for (int j = 0; j < 4; ++j)
            trace(g, lines[j], colours[j], 1.7f);
        if (pen >= 0)
        {
            g.setColour(ink);
            g.drawLine(pen, 123, pen, 216, 1.7f);
        }
        node(g, SpeechMix, {190, 184 - 41 * p[SpeechMix]}, {93, 224, 167, 29}, rose);
        node(g, Pace, {x, 178}, {633, 224, 172, 29}, mint, -1);
        String hint = "Drag across the score to inspect the mouth";
        if (!linked)
            hint = "Detached. Attach to use on the next note";
        else if (view.active && !playing)
            hint = "Play a new note to hear your changes";
        else if (!Routing::hasMouth(p))
            hint = "Connect a Mouth for speech sounds";
        else if (score.size > 14)
            hint = String(start + 1) + " to " + String(end) + " of " + String(score.size);
        if (inspect >= 0)
            hint = String(tract::phones[score.event[inspect].phone].hint) + "   /   " +
                   String(roundToInt(1000 * score.cue[inspect].duration * phase / p[Pace])) + " ms";
        label(g, hint, {267, 224, 356, 29}, 14, dim, Justification::centred);
    }
};
struct Envelope final : Diagram
{
    explicit Envelope(Instrument& inst) : Diagram(inst) { setComponentID("envelope"); }
    void paint(G& g) override
    {
        handles.clear();
        plate(g, getLocalBounds().toFloat());
        label(g, "Pressure envelope", {20, 11, 236, 30}, 24, ink, Justification::centredLeft, false, true);
        grid(g, {20, 60, 506, 131});
        g.setColour(dim);
        g.drawRect(20, 60, 506, 131);
        const float zero = 190, peak = zero - (62 + 58 * (p[Volume] + 48) / 57);
        float a = 39 + 108 * std::sqrt(p[Attack] / .8f);
        float d = a + 52 + 101 * std::sqrt(p[Decay] / 5);
        float sustain = zero - (zero - peak) * p[Sustain];
        const float gate = 348, release = 392 + 129 * std::sqrt(p[Tail] / 1.8f);
        Path curve;
        curve.startNewSubPath(20, zero);
        curve.lineTo(a, peak);
        for (int i = 1; i <= 64; ++i)
        {
            float t = i / 64.f;
            curve.lineTo(std::lerp(a, d, t), std::lerp(sustain, peak, std::exp(-4.60517f * t)));
        }
        curve.lineTo(gate, sustain);
        for (int i = 1; i <= 64; ++i)
        {
            float t = i / 64.f;
            curve.lineTo(std::lerp(gate, release, t), std::lerp(zero, sustain, std::exp(-7 * t)));
        }
        g.setGradientFill(
            ColourGradient(rose.withAlpha(.35f), 0, peak, rose.withAlpha(.015f), 0, zero, false));
        g.fillPath(curve);
        trace(g, curve, rose, 2.2f);
        g.setColour(dim.withAlpha(.37f));
        g.drawVerticalLine(int(gate), 66.f, zero + 1);
        label(g, "KEY UP", {gate + 9, 57, 100, 21}, 12, dim, Justification::centredLeft, true);
        g.setColour(rose.withAlpha(.55f));
        g.drawLine(20, peak, 526, peak, 1);
        if (view.active)
        {
            g.setColour(mint);
            g.drawLine(20, zero - (zero - peak) * view.envelope, 526, zero - (zero - peak) * view.envelope,
                       1.4f);
        }
        node(g, Volume, {475, peak}, {363, 12, 165, 30}, mint);
        // Four direct time/height handles. Place time labels below the
        // curve so even a closed sustain is independently draggable.
        node(g, Attack, {a, peak}, {12, 217, 126, 32}, rose, 1);
        node(g, Decay, {d, std::lerp(sustain, peak, .01f)}, {144, 217, 125, 32}, rose, 1);
        node(g, Sustain, {gate, sustain}, {275, 217, 124, 32}, rose);
        node(g, Tail, {release, zero}, {405, 217, 131, 32}, rose, 1);
    }
};
