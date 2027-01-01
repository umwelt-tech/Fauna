struct Timeline final : Diagram
{
    tract::Line score;
    int inspect = -1;
    float phase = 0;
    std::array<float, tract::Line::max + 1> edges{};
    int first = 0, stop = 0;
    std::function<void(int, float)> preview;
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
        if (active < 0 && R(94, 99, 712, 114).contains(e.position))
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
        label(g, "Motor score", {19, 10, 142, 30}, 21, ink, Justification::centredLeft, true);
        if (!score.size)
            return;
        const bool playing = view.active && view.revision == score.revision;
        const int cursor = inspect >= 0 ? inspect : playing && view.cursor < score.size ? view.cursor : -1;
        // Use the same durations as the audio clock. Follow long phrases
        // in a moving window while preserving the relative event widths.
        int start = inspect >= 0 ? first : std::max(0, std::min(cursor - 6, score.size - 14));
        int end = std::min(score.size, start + 14);
        first = start;
        stop = end;
        int vowel = lastVowel(score);
        float duration = 0, window = 0;
        for (int i = 0; i < score.size; ++i)
        {
            float ms = seconds(score.event[i]);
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
        float width = 575 + 131 * (2.4f - p[Pace]) / 2.05f;
        for (int j = 0; j < 4; ++j)
        {
            label(g, captions[j], {20, y + 23 * j, 72, 24}, 14, colours[j]);
            g.setColour(edge);
            g.drawHorizontalLine(int(y + 12 + j * 23), 94, 802);
        }
        float pen = -1;
        for (int i = start; i < end; ++i)
        {
            edges[i] = x;
            float w = seconds(score.event[i]) / window * width;
            const auto& m = score.motor[i];
            bool current = i == cursor;
            if (current)
            {
                g.setColour(mint.withAlpha(.065f));
                g.fillRect(x, 102.f, w, 113.f);
                pen = x + w * (inspect >= 0 ? phase : view.phase);
            }
            g.setColour(current ? mint : raised);
            g.fillRoundedRectangle(x, 99, w - 2, 23, 4);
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
        if (view.active && !playing)
            hint = "Play a new note to hear your changes";
        if (score.size > 14)
            hint = String(start + 1) + " to " + String(end) + " of " + String(score.size);
        if (inspect >= 0)
            hint = String(tract::phones[score.event[inspect].phone].hint) + "   /   " +
                   String(roundToInt(1000 * seconds(score.event[inspect]) * phase / p[Pace])) + " ms";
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
        label(g, "Pressure envelope", {20, 11, 236, 30}, 21, ink, Justification::centredLeft, true);
        grid(g, {24, 69, 502, 130});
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
            ColourGradient(gold.withAlpha(.35f), 0, peak, gold.withAlpha(.015f), 0, zero, false));
        g.fillPath(curve);
        trace(g, curve, gold, 2.2f);
        g.setColour(dim.withAlpha(.37f));
        g.drawVerticalLine(int(gate), 66.f, zero + 1);
        label(g, "KEY UP", {gate + 9, 57, 100, 21}, 12, dim, Justification::centredLeft, true);
        g.setColour(gold.withAlpha(.55f));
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
        node(g, Attack, {a, peak}, {12, 217, 126, 32}, gold, 1);
        node(g, Decay, {d, std::lerp(sustain, peak, .01f)}, {144, 217, 125, 32}, gold, 1);
        node(g, Sustain, {gate, sustain}, {275, 217, 124, 32}, gold);
        node(g, Tail, {release, zero}, {405, 217, 131, 32}, gold, 1);
    }
};
