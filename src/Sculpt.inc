// Handles live in the coordinate system of each drawing. Dragging the
// annotation also works when two anatomical landmarks are close together.
struct Diagram : Component, SettableTooltipClient
{
    Instrument& s;
    Patch p;
    Display view;
    struct Handle
    {
        int id;
        PointF point;
        R caption;
        C colour;
        float dx, dy;
    };
    std::vector<Handle> handles;
    int hover = -1, active = -1;
    float start = 0, dx = 0, dy = 0;
    explicit Diagram(Instrument& processor) : s(processor), p(processor.snapshot()) { handles.reserve(10); }
    ~Diagram() override { finish(); }
    void update(const Display& next, const Patch& patch)
    {
        bool changed = view.active || next.active || p != patch;
        p = patch;
        view = next;
        if (changed && isVisible())
            repaint();
    }
    void finish()
    {
        if (active >= 0)
            s.params[active]->endChangeGesture();
        active = -1;
    }
    const Handle* hit(PointF q) const
    {
        const Handle* closest = nullptr;
        float distance = 17;
        for (auto& h : handles)
        {
            if (h.caption.contains(q))
                return &h;
            float d = h.point.getDistanceFrom(q);
            if (d < distance)
            {
                closest = &h;
                distance = d;
            }
        }
        return closest;
    }
    void mouseMove(const MouseEvent& e) override
    {
        auto* h = hit(e.position);
        int next = h ? h->id : -1;
        setMouseCursor(!h           ? MouseCursor::NormalCursor
                       : h->dx != 0 ? MouseCursor::LeftRightResizeCursor
                                    : MouseCursor::UpDownResizeCursor);
        if (hover != next)
        {
            hover = next;
            if (h)
            {
                String direction = h->dx ? (h->dx > 0 ? "right" : "left") : (h->dy > 0 ? "down" : "up");
                setTooltip("Drag " + direction + " to increase " + String(dials[h->id].label) +
                           ". Hold Shift for fine control. Double-click to reset.");
            }
            else
                setTooltip({});
            repaint();
        }
    }
    void mouseExit(const MouseEvent&) override
    {
        hover = -1;
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        if (auto* h = hit(e.position))
        {
            finish();
            active = h->id;
            start = s.params[active]->getValue();
            dx = h->dx;
            dy = h->dy;
            s.params[active]->beginChangeGesture();
            repaint();
        }
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (active < 0)
            return;
        float delta = e.getDistanceFromDragStartX() * dx + e.getDistanceFromDragStartY() * dy;
        auto* param = s.params[active];
        param->setValueNotifyingHost(
            jlimit(0.f, 1.f, start + delta / (e.mods.isShiftDown() ? 950.f : 168.f)));
        p[active] = s.get(active);
        repaint();
    }
    void mouseUp(const MouseEvent&) override
    {
        finish();
        repaint();
    }
    void mouseDoubleClick(const MouseEvent& e) override
    {
        if (auto* h = hit(e.position))
        {
            finish();
            s.set(h->id, dials[h->id].initial);
            p[h->id] = s.get(h->id);
            repaint();
        }
    }
    void node(G& g, int id, PointF pos, R caption, C c, float horizontal = 0, float vertical = -1)
    {
        handles.push_back({id, pos, caption, c, horizontal, horizontal ? 0 : vertical});
        bool hot = active == id || (active < 0 && hover == id);
        float y = pos.y < caption.getY() ? caption.getY() : caption.getBottom();
        auto end = PointF(caption.getCentreX(), y);
        g.setColour(c.withAlpha(hot ? .92f : .43f));
        g.drawLine({pos, end}, hot ? 1.6f : 1.f);
        g.setColour(c.withAlpha(hot ? .34f : .15f));
        g.fillEllipse(R(24, 24).withCentre(pos));
        g.setColour(bg);
        g.fillEllipse(R(14, 14).withCentre(pos));
        g.setColour(c);
        g.drawEllipse(R(14, 14).withCentre(pos), 1.5f);
        float dot = hot ? 9 : 6;
        g.fillEllipse(R(dot, dot).withCentre(pos));
        g.setColour(hot ? c.withAlpha(.23f) : raised);
        g.fillRoundedRectangle(caption, 5);
        auto text = caption.reduced(9, 0);
        float nameWidth = text.getWidth() * .59f;
        label(g, dials[id].label, text.removeFromLeft(nameWidth), 15, ink, Justification::centredLeft, true);
        label(g, valueText(id, p[id]), text, 14, c, Justification::centredRight, true);
    }
    static void grid(G& g, R r)
    {
        g.setColour(edge.brighter(.06f));
        for (float x = r.getX(); x < r.getRight(); x += 18)
            for (float y = r.getY(); y < r.getBottom(); y += 18)
                g.fillRect(x, y, 1.5f, 1.5f);
    }
    static void trace(G& g, const Path& path, C c, float width = 1.6f)
    {
        g.setColour(c);
        g.strokePath(path, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
    }
};
struct Sculpt final : Diagram
{
    int scene = 0;
    float air = 0, turn = .18f, initialTurn = 0;
    Portrait partner;
    tract::Motor first;
    std::optional<tract::Pose> scrubbed;
    void scrub(const tract::Line& line, int index, float progress)
    {
        scrubbed.reset();
        if (index >= 0)
        {
            // Preview the motion over the preceding and selected sound
            // at nominal pressure. Run no source, MIDI or audio callbacks.
            tract::Mouth rest;
            const auto geometry = mouthFor(p, anatomy(int(p[Species])), p[Effort]);
            for (int i = std::max(0, index - 1); i <= index; ++i)
            {
                const float end = i == index ? progress : 1.f;
                const float duration = seconds(line.event[i]) / p[Pace];
                const int frames = std::max(1, roundToInt(1000 * end * duration));
                for (int j = 0; j < frames; ++j)
                    scrubbed = rest.advance(line.motor[i], end * (j + 1) / frames, geometry, .001f);
            }
        }
        repaint();
    }
    explicit Sculpt(Instrument& instrument) : Diagram(instrument)
    {
        setComponentID("tract");
        addChildComponent(partner);
        partner.setComponentID("choosePartner");
        partner.setBounds(800, 92, 208, 185);
    }
    void choose(int next)
    {
        scene = next;
        handles.clear();
        hover = -1;
        partner.setVisible(scene == 3);
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        Diagram::mouseDown(e);
        initialTurn = turn;
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (active < 0 && scene == 0)
        {
            turn = std::clamp(initialTurn + .004f * e.getDistanceFromDragStartX(), -.6f, .85f);
            repaint();
        }
        else
            Diagram::mouseDrag(e);
    }
    void update(const Display& d, const Patch& patch)
    {
        Diagram::update(d, patch);
        if (d.active)
            air = std::fmod(air + .012f + .066f * d.flow, 1.f);
        partner.load(int(p[Partner]));
    }
    // The idle cross section uses the actual force solver, with the same
    // motor command as the first sound. No lookup of static vowel shapes.
    void anatomyView(G& g)
    {
        const auto a = anatomy(int(p[Species]));
        tract::Mouth rest;
        auto idle = rest.advance(first, 0, mouthFor(p, a, 1), .001f);
        if (scrubbed)
            idle = *scrubbed;
        const bool live = view.active && !scrubbed;
        const auto& area = live ? view.area : idle.area;
        float jaw = live ? view.jaw : idle.jaw;
        float tongue = live ? view.tongue : idle.tongue;
        float nasal = live ? view.nasal : idle.nasal;
        const float breath = view.active ? view.envelope : 0;
        const float startX = 284, endX = 895 + (p[Length] - 1) * 130;
        auto tube = [&](float t, float angle, float scale = 1.f)
        {
            float index = t * 31;
            int k = std::clamp(int(index), 0, 30);
            float aperture = std::lerp(area[k], area[k + 1], index - k);
            float r = (4 + 21 * std::sqrt(std::min(7.f, aperture))) * scale;
            float y = 198 + 23 * std::sin(5.8f * t + turn) - p[Throat] * 19 + 17 * t * t * (jaw - .45f);
            return PointF{std::lerp(startX, endX, t) + r * std::cos(angle) * (.47f + .37f * turn),
                          y + r * std::sin(angle)};
        };
        // Split respiratory reservoir. The bundles converge at the vibrating folds.
        for (int side : {-1, 1})
        {
            for (int i = 0; i <= 38; ++i)
            {
                float t = i / 38.f, f = std::sin(t * pi * .9999f);
                float r = 5 + (17 + 12 * p[Effort] + 6 * breath) * std::pow(f, .65f);
                float cy = 193 + side * (10 + 34 * f);
                R ring(42 + 191 * t, cy - r, r * 1.4f, r * 2);
                g.setColour(mint.withAlpha(.043f));
                g.fillEllipse(ring);
                g.setColour(mint.withAlpha(.44f));
                g.drawEllipse(ring, .9f);
            }
            for (int i = 0; i < 8; ++i)
            {
                Path vein;
                vein.startNewSubPath(238, 193 + side * 5);
                vein.cubicTo(195, 193 + side * 9, 166, 193 + side * (29 + i * 6), 77,
                             193 + side * (23 + i * 4));
                trace(g, vein, mint.withAlpha(.28f), .8f);
            }
        }
        for (int j = 0; j < 84 * p[Air]; ++j)
        {
            float t = std::fmod(j * .571f + air, 1.f);
            float y = 193 + (j % 2 ? 1 : -1) * (13 + 35 * std::sin(pi * t)) + 13 * std::sin(43.f * j);
            g.setColour(ink.withAlpha(.68f));
            g.fillEllipse(67 + t * 165, y, 3, 3);
        }
        // Nasal branch and soft palate.
        auto port = tube(14.f / 31, 0, 0);
        for (int i = 0; i <= 42; ++i)
        {
            float t = i / 42.f;
            float radius = 3 + 12 * nasal + 11 * std::sin(pi * t);
            float y = std::lerp(port.y, 116.f, 1 - (1 - t) * (1 - t) * (1 - t) * (1 - t));
            R ring(0, 0, radius * 1.28f, radius * 2);
            ring = ring.withCentre({std::lerp(port.x, endX - 68, t), y});
            g.setColour(blue.withAlpha(.073f));
            g.fillEllipse(ring);
            g.setColour(blue.withAlpha(.54f));
            g.drawEllipse(ring, 1);
        }
        for (int side : {-1, 1})
        {
            R fold(216, 193 + side * (35 - 19 * p[Closure] + view.glottis * .25f) - 20 - 15 * p[Stretch], 78,
                   40 + 30 * p[Stretch]);
            Path shape;
            shape.addEllipse(fold);
            shape.applyTransform(AffineTransform::rotation(side * .28f, 254, 193));
            g.setGradientFill(ColourGradient(rose.withAlpha(.87f), 247, 193, rose.withAlpha(.08f), 247,
                                             193 + side * 67, false));
            g.fillPath(shape);
            trace(g, shape, rose);
        }
        // A section through the contact surfaces. Teeth and beaks are rigid.
        const auto tooth = tube(.865f, -pi / 2);
        const auto tip = tube(.827f, pi / 2);
        Path muscle;
        muscle.startNewSubPath(tip);
        muscle.cubicTo(tip.x - 23, tip.y - 15, tip.x - 117, 255 - 61 * tongue, port.x, 240);
        muscle.cubicTo(port.x + 111, 267, tip.x - 10, 258, tip.x, tip.y);
        g.setGradientFill(
            ColourGradient(rose.withAlpha(.53f), 0, tip.y, rose.withAlpha(.06f), 0, 263, false));
        g.fillPath(muscle);
        trace(g, muscle, rose.withAlpha(.87f));
        for (int side : {-1, 1})
        {
            float y = side < 0 ? tooth.y : tip.y + 24 * jaw;
            Path bone;
            bone.startNewSubPath(tooth.x - 12, y + side * 15);
            bone.lineTo(endX + 49, y + side * (a.bird ? 0 : 23));
            bone.lineTo(tooth.x + 10, y + side * 33);
            bone.closeSubPath();
            g.setColour(gold.withAlpha(.18f));
            g.fillPath(bone);
            trace(g, bone, gold.withAlpha(.8f));
            if (!a.bird)
                for (int j = 0; j < 3; ++j)
                {
                    g.setColour(ink.withAlpha(.68f));
                    g.fillRoundedRectangle(tooth.x + j * 13, y + side * 10 - 8, 10, 17, 4);
                }
        }
        // Wireframe of the waveguide at the measured cross-sectional areas.
        for (int i = 0; i <= 70; ++i)
        {
            float t = i / 70.f;
            Path ring;
            ring.startNewSubPath(tube(t, 0));
            for (int n = 1; n <= 32; ++n)
                ring.lineTo(tube(t, n * pi / 16));
            ring.closeSubPath();
            g.setColour(mint.withAlpha(.054f));
            g.fillPath(ring);
            trace(g, ring, mint.withAlpha(i == 70 ? .98f : .47f), i == 70 ? 2 : .85f);
        }
        for (int j = 0; j < 19; ++j)
        {
            Path rib;
            rib.startNewSubPath(tube(0, j * pi / 9));
            for (int u = 1; u <= 62; ++u)
                rib.lineTo(tube(u / 62.f, j * pi / 9));
            trace(g, rib, mint.withAlpha(j < 10 ? .4f : .18f), .8f);
        }
        if (live && view.flow > .001f)
            for (int i = 0; i < 86; ++i)
            {
                float t = std::fmod(.618f * i + air, 1.f);
                auto q = tube(t, i * .53f + air * 2 * pi, .58f);
                g.setColour(ink.withAlpha(.8f));
                float d = i % 3 == 0 ? 3.5f : 2.f;
                g.fillEllipse(R(d, d).withCentre(q));
            }
        auto box = [](int x, int row) { return R(float(x), row ? 291.f : 57.f, 164, 29); };
        node(g, Effort, {121, 149 - 13 * p[Effort]}, box(19, 0), mint);
        node(g, Stretch, {249, 149 - 12 * p[Stretch]}, box(201, 0), rose);
        node(g, Throat, tube(.28f, -pi * .5f), box(390, 0), mint);
        node(g, Nose, {port.x + 110, 110 - 10 * nasal}, box(592, 0), blue);
        node(g, Length, tube(1, -pi * .5f), box(835, 0), mint, 1);
        node(g, Air, {99 + 81 * p[Air], 252}, box(33, 1), mint, 1);
        node(g, Closure, {257, 241 - 19 * p[Closure]}, box(229, 1), rose);
        node(g, Tongue, {port.x + 90 + 82 * tongue, 228 - 28 * tongue}, box(529, 1), rose, 1);
        node(g, Gape, {endX - 34, tip.y + 24 * jaw + 25}, box(818, 1), gold, 0, 1);
    }
    void tissueView(G& g)
    {
        float cx = 268, cy = 188;
        float split = p[Twin] * 55;
        for (int side : {-1, 1})
        {
            for (int j = 0; j < 22; ++j)
            {
                Path shape;
                for (int i = 0; i <= 90; ++i)
                {
                    float t = i / 90.f;
                    float ripple = p[Roughness] * std::sin(t * 72) * std::sin(t * 19) * 11;
                    float x = 70 + 404 * t;
                    float y = cy + side * (64 - std::sin(t * pi) * (52 - 2.4f * j) + ripple +
                                           17 * p[Material] * std::sin(2 * pi * t) + view.glottis * .25f);
                    if (i)
                        shape.lineTo(x, y);
                    else
                        shape.startNewSubPath(x, y);
                }
                trace(g, shape, rose.interpolatedWith(gold, p[Colour]).withAlpha(.67f - j * .021f), 1.45f);
            }
        }
        for (int side : {-1, 1})
        {
            Path path;
            path.startNewSubPath(299, cy + side * 8);
            path.cubicTo(478, cy + side * 7, 485, cy + side * split * 1.9f, 650, cy + side * split);
            trace(g, path, side < 0 ? mint : blue, 2.3f);
        }
        const float radius = 48 + 41 * p[Body];
        for (int j = 0; j <= 25; ++j)
        {
            float a = j / 25.f;
            auto ring = R(2 * radius, 2 * radius * (1 - a * .68f)).withCentre({721, cy});
            g.setColour(mint.withAlpha(.5f - .25f * a));
            g.drawEllipse(ring, 1);
        }
        Path arc;
        arc.addCentredArc(721, cy, radius + 12, radius + 12, 0, 0, .1f + 5.9f * p[Resonance], true);
        trace(g, arc, blue, 3);
        for (int i = 0; i < 63; ++i)
        {
            float t = i / 63.f;
            float y = std::sin(i * 88.f) * std::cos(i * 5.f) * t * (8 + 67 * p[Grit]);
            g.setColour(gold.withAlpha(.9f - .59f * t));
            g.fillEllipse(823 + t * 154, cy + y, 4, 4);
        }
        node(g, Material, {156, 146 - 17 * p[Material]}, {20, 57, 175, 30}, rose);
        node(g, Roughness, {325, 162 - 10 * p[Roughness]}, {242, 57, 175, 30}, rose);
        node(g, Twin, {563, cy - split}, {466, 57, 175, 30}, mint);
        node(g, Resonance, arc.getCurrentPosition(), {749, 57, 175, 30}, blue, 1);
        node(g, Colour, {166 + 153 * p[Colour], 233}, {154, 291, 175, 30}, gold, 1);
        node(g, Body, {721, cy + radius}, {618, 291, 175, 30}, mint, 0, 1);
        node(g, Grit, {945, cy + 43 * p[Grit]}, {835, 291, 165, 30}, gold, 0, 1);
    }
    void pitchView(G& g)
    {
        const auto base = 184 - p[Register] * 1.45f;
        float amplitude = p[Vibrato] * .54f;
        auto wave = [&](float t)
        {
            float animal = helio::fauna::gesture(int(p[Species]), t).pitch;
            float centre = base - std::clamp(animal, -9.f, 9.f) * p[Depth] * 2 * p[Feeling] * (1 - p[Focus]);
            float drift = std::sin(12 * t) * p[Drift] * .8f;
            float onset = 52 * p[Feeling] * p[Depth] * std::exp(-t * 11);
            return PointF{36 + t * 943, centre + drift + onset - amplitude * std::sin(2 * pi * t * p[Speed])};
        };
        g.setColour(edge.brighter(.28f));
        g.drawLine(35, base, 979, base, 1.3f);
        for (int j = -4; j <= 4; ++j)
        {
            Path shape;
            for (int i = 0; i <= 480; ++i)
            {
                auto q = wave(i / 480.f);
                q.y += j * (1 + 3.9f * (1 - p[Focus]));
                if (i)
                    shape.lineTo(q);
                else
                    shape.startNewSubPath(q);
            }
            trace(g, shape, blue.withAlpha(j == 0 ? 1.f : .21f), j == 0 ? 2.5f : 1.f);
        }
        node(g, Register, {48, base}, {19, 57, 175, 30}, mint);
        node(g, Vibrato, wave((std::floor(p[Speed] * .25f) + .25f) / p[Speed]), {232, 57, 175, 30}, blue);
        node(g, Speed, wave(.44f + .72f / p[Speed]), {489, 57, 175, 30}, blue, -1);
        node(g, Focus, {942, base - 4 - 16 * (1 - p[Focus])}, {826, 57, 175, 30}, mint, 0, 1);
        node(g, Feeling, wave(.06f), {48, 291, 175, 30}, rose, 0, 1);
        node(g, Drift, wave(.39f), {346, 291, 175, 30}, blue);
        node(g, Depth, wave(.795f), {704, 291, 175, 30}, gold);
    }
    void duetView(G& g)
    {
        float x = 398 - p[Width] * 183, y = 188, bx = 420 + p[Width] * 198, by = y - 2.35f * p[Interval];
        float radius = 24 + 46 * p[Duet];
        for (int j = 1; j < 13; ++j)
        {
            float t = j / 13.f;
            g.setColour(mint.withAlpha(.82f - .67f * t));
            g.drawEllipse(R(134 * t, 134 * t).withCentre({x, y}), 1.5f);
            g.setColour(gold.withAlpha(.17f + .62f * p[Duet]));
            g.drawEllipse(R(radius * 2 * t, radius * 2 * t).withCentre({bx, by}), 1.4f);
        }
        for (int i = 0; i < 16; ++i)
        {
            float d = (i - 7.5f) * 3;
            Path thread;
            thread.startNewSubPath(x, y + d);
            thread.cubicTo(393, y - 2 * d * p[Blend], 421, by + 2 * d * p[Blend], bx, by + d);
            trace(g, thread, mint.interpolatedWith(gold, p[Blend]).withAlpha(.56f), 1);
        }
        label(g, animalName(p[Species]), {x - 125, y + 67, 250, 27}, 16, ink, Justification::centred, true);
        node(g, Width, {x - 60, y}, {24, 57, 164, 30}, mint, -1);
        node(g, Interval, {bx, by}, {560, 57, 164, 30}, gold);
        node(g, Blend, {406, 213 + 25 * p[Blend]}, {235, 291, 164, 30}, mint, 0, 1);
        node(g, Duet, {bx + radius, by}, {590, 291, 164, 30}, gold, 1);
        label(g, "PARTNER", {799, 56, 207, 29}, 14, gold, Justification::centredLeft, true);
        label(g, "Starts with the next key", {790, 288, 228, 31}, 15, dim, Justification::centred);
    }
    void paint(G& g) override
    {
        handles.clear();
        plate(g, getLocalBounds().toFloat());
        grid(g, {22, 98, 986, 188});
        if (scene == 0)
            anatomyView(g);
        else if (scene == 1)
            tissueView(g);
        else if (scene == 2)
            pitchView(g);
        else
            duetView(g);
        label(g, "Drag points or labels   /   Shift for precision", {595, 13, 409, 34}, 15, dim,
              Justification::centredRight);
        g.setColour(edge);
        g.drawHorizontalLine(339, 19, 1003);
        auto stat = [&](float x, String caption, String value)
        {
            label(g, caption, {x, 343, 89, 40}, 14, dim);
            label(g, value, {x + 82, 343, 145, 40}, 16, ink, Justification::centredLeft, true);
        };
        stat(23, "Pitch", scrubbed ? "Preview" : view.active ? String(view.pitch, 1) + " Hz" : "At rest");
        stat(264, "Airflow", String(scrubbed ? scrubbed->flow : view.flow, 2) + " L/s");
        stat(515, "Pressure", String(scrubbed ? scrubbed->pressure : view.pressure, 2) + " kPa");
        stat(784, "Opening",
             scrubbed ? String::fromUTF8("—") : String(view.glottis, 2) + String::fromUTF8(" mm²"));
    }
};
