// Draw into JUCE's own note rectangles. The keyboard keeps its native
// velocity response, glissando, QWERTY mappings and MIDI note tracking.
struct Keybed final : MidiKeyboardComponent
{
    Keybed(MidiKeyboardState& notes, Orientation layout) : MidiKeyboardComponent(notes, layout)
    {
        setBlackNoteWidthProportion(.57f);
        setBlackNoteLengthProportion(.59f);
        setColour(whiteNoteColourId, C(0xff211009));
        setColour(keySeparatorLineColourId, Colours::transparentBlack);
        setColour(shadowColourId, Colours::transparentBlack);
    }

    int audition = -1;
    void showAudition(int key)
    {
        if (audition != key)
        {
            audition = key;
            repaint();
        }
    }

    // Tiny fissures along the boundaries of irregular cells, with a light
    // lip on one side. Bend the grain before sampling it to break up the
    // straight lines. Only generated once, never on a note event.
    struct Surfaces
    {
        std::array<Image, 13> ivory;
        Surfaces()
        {
            Random rng(1876);
            for (auto& face : ivory)
            {
                constexpr int w = 80, h = 216;
                PointF seeds[18][9];
                for (int j = 0; j < 18; ++j)
                    for (int i = 0; i < 9; ++i)
                        seeds[j][i] = PointF(i + rng.nextFloat(), j + rng.nextFloat());

                face = Image(Image::RGB, w, h, false);
                Image::BitmapData pixels(face, Image::BitmapData::writeOnly);
                const float age = rng.nextFloat() * 10.f;
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x)
                    {
                        const float u = x / 16.f + 2 + .08f * std::sin(.36f * y) + .016f * rng.nextFloat();
                        const float v = y / 16.f + 2 + .06f * std::sin(.39f * x + y * .18f);
                        float a = 10, b = 10;
                        for (int j = int(v) - 1; j <= int(v) + 1; ++j)
                            for (int i = int(u) - 1; i <= int(u) + 1; ++i)
                            {
                                const auto diff = seeds[j][i] - PointF(u, v);
                                float d = diff.x * diff.x + diff.y * diff.y;
                                b = std::min(b, std::max(a, d));
                                a = std::min(a, d);
                            }
                        const float gap = std::sqrt(b) - std::sqrt(a);
                        const float rim = 1.f - std::min(1.f, std::abs(gap - .1f) * 16.f);
                        const float seam = 1.f - std::min(1.f, gap * 9.f);
                        const float wear = std::max(0.f, (y - 175) / 41.f);
                        const float speckle = (rng.nextFloat() - .5f) * 9;
                        const float patina =
                            age + speckle + 9 * a + 16 * wear + (seam * 23 - rim * 11) * (.83f + wear);
                        auto channel = [](float c) { return uint8(std::clamp(c, 0.f, 255.f)); };
                        pixels.setPixelColour(x, y,
                                              C(channel(259 - patina * .65f), channel(239 - patina),
                                                channel(213 - patina * 1.32f)));
                    }
            }
        }
    };
    SharedResourcePointer<Surfaces> surfaces;

    static void polish(G& g, R r, bool across, std::initializer_list<std::pair<double, uint32>> stops,
                       float radius = 0)
    {
        ColourGradient gradient(C(stops.begin()->second), r.getTopLeft(), C((stops.end() - 1)->second),
                                across ? r.getTopRight() : r.getBottomLeft(), false);
        for (auto point = stops.begin() + 1; point != stops.end() - 1; ++point)
            gradient.addColour(point->first, C(point->second));
        g.setGradientFill(gradient);
        if (radius > 0)
            g.fillRoundedRectangle(r, radius);
        else
            g.fillRect(r);
    }

    void drawWhiteNote(int note, G& g, R key, bool down, bool over, C, C) override
    {
        down |= note == audition;
        if (!g.clipRegionIntersects(key.getSmallestIntegerContainer()))
            return;
        const float travel = down ? 4.5f : 0.f;
        auto body = key.reduced(.65f, 0).withTrimmedBottom(2);
        auto top = body.withTrimmedBottom(6 - travel);
        polish(g, body, false,
               {{0, 0xff633c27}, {.92, 0xff633c27}, {.95, 0xffbc8a5a}, {.972, 0xff92603a}, {1, 0xff41220f}},
               4);
        {
            G::ScopedSaveState clip(g);
            Path shape;
            shape.addRoundedRectangle(top, 3.6f);
            g.reduceClipRegion(shape);
            g.drawImage(surfaces->ivory[size_t(note) % surfaces->ivory.size()], top,
                        RectanglePlacement::stretchToFit);
            polish(g, top, true,
                   {{0, 0xa6592d11},
                    {.032, 0x89fffce8},
                    {.105, 0x20ffefcd},
                    {.76, 0x00fcf4d1},
                    {.962, 0x30633413},
                    {1, 0xa43e1d09}});
            if (down || over)
                polish(g, top, false,
                       {{0, 0x003a1106},
                        {.56, down ? 0x7fa04218u : 0x38ffffedu},
                        {1, down ? 0xb6b74513u : 0x84fffce1u}});
            polish(g, top, false,
                   {{0, 0xff1b0803},
                    {.045, 0xba391604},
                    {.115, 0x4c5c3216},
                    {.29, 0x00512b0e},
                    {.93, 0x00512b0e},
                    {.966, 0x24a26027},
                    {.986, 0xeafffff0},
                    {1, 0x9f9c5627}});
        }
        g.setColour(down ? C(0xff7b421c) : C(0xffcf9c69));
        g.drawRoundedRectangle(top.reduced(.28f), 3.5f, .55f);
    }

    void drawBlackNote(int note, G& g, R key, bool down, bool over, C) override
    {
        down |= note == audition;
        if (!g.clipRegionIntersects(key.expanded(6).getSmallestIntegerContainer()))
            return;
        // The cast shadow is stationary so that JUCE's per-note invalidation
        // always restores the full changed area on key-up.
        for (int i = 5; i >= 1; --i)
        {
            g.setColour(C(0xff361006).withAlpha(.055f + .12f / i));
            g.fillRoundedRectangle(key.translated(1, 2).expanded(float(i)), 3.f + i);
        }
        const auto body = key.reduced(.35f, 0);
        auto top = body.reduced(3.35f, 0).withTrimmedBottom(down ? 4.f : 11.f);
        polish(g, body, true,
               {{0, 0xff090603},
                {.085, 0xff291912},
                {.14, 0xff584131},
                {.23, 0xff16100b},
                {.67, 0xff302419},
                {.8, 0xff493324},
                {.88, 0xff19120b},
                {1, 0xff070302}},
               2);
        polish(g, body, false,
               {{0, 0xb0000000}, {.66, 0x97000000}, {.9, 0x17000000}, {.96, 0x26000000}, {1, 0xff050201}}, 2);
        auto a = top.getBottomLeft(), b = top.getBottomRight();
        g.setColour(C(0x775f4836));
        g.drawLine({a, body.getBottomLeft().translated(1, -1)}, .75f);
        g.setColour(C(0xb4000000));
        g.drawLine({b, body.getBottomRight().translated(-1, -1)}, 1);
        polish(g, top, true,
               {{0, 0xff352e27},
                {.065, 0xff726761},
                {.14, 0xff302e2a},
                {.3, 0xff18181a},
                {.79, 0xff09090b},
                {.93, 0xff232122},
                {1, 0xff5a5048}},
               2.25f);
        if (down || over)
            polish(g, top, false,
                   {{0, 0x00120c06},
                    {.62, down ? 0xad9a3211u : 0x44726655u},
                    {1, down ? 0xfece6324u : 0x886b6057u}},
                   2.25f);
        polish(g, top, false,
               {{0, 0xff080604},
                {.24, 0x78000000},
                {.78, 0x00000000},
                {.925, 0x1f69666a},
                {.97, 0xbf8f8981},
                {.985, 0xeae9e1ce},
                {1, 0xa5100a06}},
               2.25f);
    }

    void paintOverChildren(G& g) override
    {
        auto r = getLocalBounds().toFloat();
        polish(g, r.removeFromTop(5), false,
               {{0, 0xff471b11}, {.18, 0xffae6a43}, {.42, 0xff6d2717}, {.68, 0xff401208}, {1, 0xff120600}});
        polish(g, r.removeFromBottom(2), false, {{0, 0xff170901}, {1, 0xff76402c}});
    }
};
