// Shared by every profile. Positions are schematic. The live areas and
// tissue/pressure readouts are sampled from the latest foreground note.
struct Sculpt final : Component, SettableTooltipClient
{
    Instrument& inst;
    Display view;
    Patch p{};
    int active = -1, highlight = -1;
    float turn = .23f, initial = 0, air = 0;
    static constexpr int handle[] = {Effort, Stretch, Throat, Gape, Air, Closure, Tongue, Length};
    std::array<PointF, 8> nodes{};
    explicit Sculpt(Instrument& i) : inst(i)
    {
        setTitle("Vocal tract");
        setComponentID("tract");
        p = inst.snapshot();
        setTooltip("Drag a point or its label. Drag empty space to turn the tract. Double-click a handle to "
                   "reset it.");
    }
    void update(const Display& d)
    {
        auto next = inst.snapshot();
        bool dirty = view.active || d.active || next != p;
        view = d;
        p = next;
        if (d.active)
            air += .019f * (.45f + p[Effort]);
        if (dirty)
            repaint();
    }
    R tag(int i) const { return {15.f + (i % 4) * 181.f, i < 4 ? 38.f : 199.f, 166, 27}; }
    int hit(PointF q) const
    {
        for (int i = 0; i < 8; ++i)
            if (tag(i).contains(q) || q.getDistanceFrom(nodes[i]) < 14)
                return i;
        return -1;
    }
    void mouseMove(const MouseEvent& e) override
    {
        int i = hit(e.position);
        if (highlight != i)
        {
            highlight = i;
            repaint();
        }
        setMouseCursor(i < 0 ? MouseCursor::DraggingHandCursor : MouseCursor::UpDownResizeCursor);
    }
    void mouseExit(const MouseEvent&) override
    {
        highlight = -1;
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        active = hit(e.position);
        initial = turn;
        if (active >= 0)
        {
            auto* a = inst.params[handle[active]];
            initial = a->getValue();
            a->beginChangeGesture();
        }
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (active < 0)
            turn = std::clamp(initial + .004f * e.getDistanceFromDragStartX(), -.65f, .78f);
        else
            inst.params[handle[active]]->setValueNotifyingHost(
                jlimit(0.f, 1.f,
                       initial + (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) /
                                     (e.mods.isShiftDown() ? 780.f : 145.f)));
        repaint();
    }
    void mouseUp(const MouseEvent&) override
    {
        if (active >= 0)
            inst.params[handle[active]]->endChangeGesture();
        active = -1;
        repaint();
    }
    void mouseDoubleClick(const MouseEvent& e) override
    {
        int i = hit(e.position);
        if (i >= 0)
            inst.set(handle[i], dials[handle[i]].initial);
        else
            turn = .23f;
        repaint();
    }
    void paint(G& g) override
    {
        auto full = getLocalBounds().toFloat();
        plate(g, full);
        auto body = anatomy(int(p[Species]));
        label(g, body.bird ? "SYRINX   /   TRACT" : "LARYNX   /   TRACT", {18, 6, 275, 26}, 14, mint,
              Justification::centredLeft, true);
        label(g, String::fromUTF8("Drag a point to shape the voice   ·   Drag the background to rotate"),
              {260, 6, 470, 26}, 13, dim, Justification::centredRight);
        for (int x = 18; x < 735; x += 15)
            for (int y = 76; y < 195; y += 15)
            {
                g.setColour(edge);
                g.fillEllipse(x, y, 1.6f, 1.6f);
            }
        auto idle =
            helio::tract::pose(int(p[Vowel]), 0, .5f, p[Tongue] * 2 - 1, p[Throat] * 2 - 1, p[Gape] * 2 - 1);
        float flow = view.active ? std::sin(air * 42) * 4.f : 0;
        const float start = 228, end = 637.f + (p[Length] - 1) * 110;
        auto tube = [&](float t, float a, float scale = 1.f)
        {
            const int k = jlimit(0, 31, roundToInt(t * 31));
            float area = view.active ? view.area[k] : idle.area[k];
            float r = (10 + 15 * std::sqrt(std::min(area, 6.f))) * scale;
            float centre = 133 + 14 * std::sin(6 * t + turn) + 13 * (.5f - p[Throat]);
            return PointF{std::lerp(start, end, t) + r * std::cos(a) * (.48f + .31f * turn),
                          centre + r * std::sin(a)};
        };
        // Two lung sacs, a closing valve and a mesh of variable cross sections.
        for (int side : {-1, 1})
        {
            for (int i = 0; i < 25; ++i)
            {
                float t = i / 24.f;
                float r = 6 + (12 + 9 * p[Effort]) * std::pow(std::sin(t * pi * .9999f), .72f) + flow * .32f;
                float y = 132 + side * (10 + 17 * std::sin(pi * t));
                R ring(37 + 147 * t, y - r, 1.46f * r, r * 2);
                g.setColour(mint.withAlpha(.055f));
                g.fillEllipse(ring);
                g.setColour(mint.withAlpha(.43f));
                g.drawEllipse(ring, 1);
            }
        }
        for (int u = 0; u <= 54; u++)
        {
            float t = u / 54.f;
            Path ring;
            ring.startNewSubPath(tube(t, 0));
            for (int z = 1; z <= 32; z++)
                ring.lineTo(tube(t, z * pi / 16));
            ring.closeSubPath();
            g.setColour(mint.withAlpha(.068f));
            g.fillPath(ring);
            g.setColour(mint.withAlpha(u == 54 ? .99f : .39f));
            g.strokePath(ring, PathStrokeType(u == 54 ? 2.f : .88f));
        }
        for (int j = 0; j < 16; ++j)
        {
            Path rib;
            rib.startNewSubPath(tube(0, j * pi / 8));
            for (int u = 1; u <= 64; u++)
                rib.lineTo(tube(u / 64.f, j * pi / 8));
            g.setColour(mint.withAlpha(j < 8 ? .36f : .13f));
            g.strokePath(rib, PathStrokeType(.8f));
        }
        for (int side : {-1, 1})
        {
            R fold(183.f, 119 + side * (23 - 11 * p[Closure] + flow) - 17 * p[Stretch], 54,
                   26 + 34 * p[Stretch]);
            Path a;
            a.addEllipse(fold);
            a.applyTransform(AffineTransform::rotation(side * .36f, 210, 132));
            g.setGradientFill(ColourGradient(rose.withAlpha(.78f), 206, 132, rose.withAlpha(.03f), 206,
                                             132 + side * 45, false));
            g.fillPath(a);
            g.setColour(rose);
            g.strokePath(a, PathStrokeType(1.3f));
        }
        if (view.active)
            for (int j = 0; j < 61; ++j)
            {
                float t = std::fmod(j * .618f + air, 1.f);
                auto q = tube(t, j * .37f + air * 5, .54f);
                float r = (j % 3 == 0 ? 3.f : 1.7f);
                g.setColour(ink.withAlpha(.75f));
                g.fillEllipse(q.x, q.y, r, r);
            }
        nodes = {PointF{88, 99},  PointF{210, 109}, tube(.41f, -1.45f), tube(.98f, -1.35f),
                 PointF{93, 164}, PointF{210, 154}, tube(.61f, 1.3f),   tube(.93f, 1.46f)};
        for (int i = 0; i < 8; ++i)
        {
            const auto box = tag(i);
            bool hot = i == highlight || i == active;
            auto accent = (i == 1 || i == 5) ? rose : mint;
            auto point = nodes[i];
            g.setColour(accent.withAlpha(hot ? .95f : .56f));
            g.drawLine(box.getCentreX(), i < 4 ? box.getBottom() : box.getY(), point.x, point.y, 1);
            g.setColour(bg);
            g.fillEllipse(point.x - 6, point.y - 6, 12, 12);
            g.setColour(accent);
            g.drawEllipse(point.x - 6, point.y - 6, 12, 12, 1.5f);
            g.fillEllipse(point.x - 2.7f, point.y - 2.7f, 5.4f, 5.4f);
            plate(g, box, hot ? edge : raised, 5);
            label(g, dials[handle[i]].label, box.reduced(10, 0), 14, ink, Justification::centredLeft, true);
            label(g, valueText(handle[i], p[handle[i]]), box.reduced(10, 0), 14, accent,
                  Justification::centredRight, true);
        }
        auto stat = [&](int col, String name, String value)
        {
            label(g, name, {19.f + col * 181, 232, 73, 28}, 13, dim);
            label(g, value, {83.f + col * 181, 232, 102, 28}, 14, ink, Justification::centredLeft, true);
        };
        stat(0, "Pitch", view.active ? String(view.pitch, 1) + " Hz" : "At rest");
        stat(1, "Tissue", view.tissue > 0 ? String(view.tissue, 1) + " Hz" : String::fromUTF8("—"));
        stat(2, "Airway", String(body.length * p[Length], 1) + " mm");
        stat(3, "Opening", view.glottis > 0 ? String(view.glottis, 2) + " mm²" : String::fromUTF8("—"));
    }
};
