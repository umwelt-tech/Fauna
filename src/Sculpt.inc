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
    bool numbered = false;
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
        g.setColour(ink.withAlpha(hot ? .94f : .59f));
        g.drawLine({pos, end}, hot ? 1.65f : .95f);
        g.setColour(bg);
        g.fillEllipse(R(13, 13).withCentre(pos));
        g.setColour(c);
        g.drawEllipse(R(11, 11).withCentre(pos), 1.65f);
        if (hot)
            g.fillEllipse(R(8, 8).withCentre(pos));
        g.setColour(hot ? c.withAlpha(.14f) : bg.withAlpha(.46f));
        g.fillRect(caption);
        auto text = caption.reduced(5, 0);
        if (numbered)
        {
            const auto index = String(int(handles.size()));
            const auto disc = text.removeFromLeft(22).withSizeKeepingCentre(18, 18);
            g.setColour(hot ? ink : rose);
            g.fillEllipse(disc);
            label(g, index, disc, 13, bg, Justification::centred, true);
        }
        auto value = valueText(id, p[id]);
        auto valueWidth =
            std::min(text.getWidth() * .51f, GlyphArrangement::getStringWidth(font(15), value) + 2);
        label(g, value, text.removeFromRight(valueWidth), 15, c, Justification::centredRight);
        label(g, dials[id].label, text.reduced(2, 0), 18, ink, Justification::centredLeft, false, true);
    }
    static void grid(G& g, R r)
    {
        for (int i = 0; i * 10 < std::max(r.getWidth(), r.getHeight()); ++i)
        {
            g.setColour(edge.withAlpha(i % 5 ? .36f : .8f));
            if (i * 10 < r.getWidth())
                g.drawVerticalLine(int(r.getX()) + 10 * i, r.getY(), r.getBottom());
            if (i * 10 < r.getHeight())
                g.drawHorizontalLine(int(r.getY()) + 10 * i, r.getX(), r.getRight());
        }
    }
    static void trace(G& g, const Path& path, C c, float width = 1.6f)
    {
        g.setColour(c);
        g.strokePath(path, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
    }
};
enum AnatomyView
{
    PartsView,
    AirwayView,
    TissueView,
    MotionView,
    MouthView,
    viewCount
};
#include "Plate.inc"
struct Sculpt final : Diagram
{
    int scene = PartsView, inspectedPhone = -1, sounding = -1, part = 0;
    Plate model;
    PointF pan, initialPan;
    R field() const { return {17, 79, float(getWidth() - 34), float(getHeight() - 157)}; }
    void clampPan()
    {
        // Use relative offsets, so a detail stays in view when enlarged.
        float reach = .5f * std::max(0.f, zoom - 1);
        pan.x = jlimit(-reach, reach, pan.x);
        pan.y = jlimit(-reach, reach, pan.y);
    }
    float turn = 0, tilt = 0, initialTurn = 0, initialTilt = 0, zoom = 1;
    tract::Motor first;
    std::optional<tract::Pose> scrubbed;
    void scrub(const tract::Line& line, int index, float progress)
    {
        scrubbed.reset();
        inspectedPhone = index < 0 ? -1 : line.event[index].phone;
        if (index >= 0)
        {
            // Preview the motion over the preceding and selected sound
            // at nominal pressure. Run no source, MIDI or audio callbacks.
            tract::Mouth rest;
            const auto geometry = mouthFor(p, anatomy(int(p[Species])), p[Effort]);
            for (int i = std::max(0, index - 1); i <= index; ++i)
            {
                const float end = i == index ? progress : 1.f;
                const float duration = line.cue[i].duration / p[Pace];
                const int frames = std::max(1, roundToInt(1000 * end * duration));
                for (int j = 0; j < frames; ++j)
                    scrubbed = rest.advance(line.motor[i], end * (j + 1) / frames, geometry, .001f);
            }
        }
        repaint();
    }
    explicit Sculpt(Instrument& instrument) : Diagram(instrument)
    {
        numbered = true;
        setComponentID("tract");
    }
    void choose(int next)
    {
        scene = next;
        handles.clear();
        hover = -1;
        repaint();
    }
    bool hasCamera() const { return scene != MotionView; }
    void home()
    {
        turn = tilt = 0;
        zoom = 1;
        pan = {};
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        Diagram::mouseDown(e);
        initialTurn = turn;
        initialTilt = tilt;
        initialPan = pan;
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (active < 0 && hasCamera())
        {
            if (e.mods.isShiftDown() && zoom > 1)
            {
                pan = initialPan + PointF(e.getDistanceFromDragStartX() / field().getWidth(),
                                          e.getDistanceFromDragStartY() / field().getHeight());
                clampPan();
            }
            else
            {
                turn = std::remainder(initialTurn + .008f * e.getDistanceFromDragStartX(), 2 * pi);
                tilt = jlimit(-1.52f, 1.52f, initialTilt - .008f * e.getDistanceFromDragStartY());
            }
            repaint();
        }
        else
            Diagram::mouseDrag(e);
    }
    void mouseDoubleClick(const MouseEvent& e) override
    {
        if (!hit(e.position) && hasCamera())
            home();
        else
            Diagram::mouseDoubleClick(e);
    }
    void mouseWheelMove(const MouseEvent& e, const MouseWheelDetails& wheel) override
    {
        if (hasCamera())
        {
            auto centre = e.position - field().getCentre();
            PointF target(centre.x / field().getWidth(), centre.y / field().getHeight());
            float next = jlimit(.65f, 2.75f, zoom * std::exp(.65f * wheel.deltaY));
            pan = target + (pan - target) * (next / zoom);
            zoom = next;
            clampPan();
            repaint();
        }
    }
    Display pose() const
    {
        const bool preview = (scene == AirwayView || scene == MouthView) && !Routing::hasMouth(p);
        if (view.active && !scrubbed && !preview)
            return view;
        tract::Pose idle;
        if (scrubbed)
            idle = *scrubbed;
        else
        {
            tract::Mouth rest;
            auto geometry = mouthFor(p, anatomy(int(p[Species])), p[Effort]);
            for (int i = 0; i < 55; ++i)
                idle = rest.advance(first, 0, geometry, .001f);
        }
        Display d;
        d.area = idle.area;
        d.jaw = idle.jaw;
        d.tongue = idle.tongue;
        d.lips = idle.lips;
        d.nasal = idle.nasal;
        d.dentalGap = idle.dentalGap;
        d.sacInflation = idle.sacInflation;
        if (scrubbed)
        {
            d.pressure = idle.pressure;
            d.flow = idle.flow;
            d.membraneMotion = idle.membraneMotion;
        }
        return d;
    }
    void anatomyView(G& g)
    {
        const float width = float(getWidth()), height = float(getHeight());
        auto field = this->field();
        auto camera = AffineTransform::scale(zoom, zoom, field.getCentreX(), field.getCentreY())
                          .translated(pan.x * field.getWidth(), pan.y * field.getHeight());
        {
            G::ScopedSaveState save(g);
            g.reduceClipRegion(field.toNearestInt());
            g.addTransform(camera);
            model.draw(g, field, p, pose(), turn, tilt, scene == PartsView ? 10 + part : scene);
        }
        auto row = [&](bool above, std::initializer_list<int> ids)
        {
            float step = (width - 28) / ids.size();
            int index = 0;
            for (auto id : ids)
            {
                float col = index++ + .5f;
                if (std::cos(turn) < 0)
                    col = ids.size() - col;
                auto q = model.anchors[id].transformedBy(camera);
                auto pos = field.reduced(4).getConstrainedPoint(q);
                R caption(14 + step * col - 87, above ? 50.f : height - 78.f, 174, 30);
                float horizontal = id == Tongue || id == Length || id == Air || id == Twin ? 1
                                   : id == Beak                                            ? -1
                                                                                           : 0;
                node(g, id, pos, caption, rose, horizontal, id == Gape || id == Teeth ? 1 : -1);
            }
        };
        if (scene == PartsView)
        {
            const int id = module(part);
            String caption = String(nodes[part]) + "    " + partName(p, part);
            if (!(Routing(p).live & (1u << part)))
                caption += "    /    Disconnected";
            label(g, caption, {width * .5f - 200, height - 78, 400, 30}, 20, mint, Justification::centred,
                  false, true);
            if (part < 2)
            {
                if (part == 1)
                {
                    auto centre = field.getCentre();
                    model.anchors[PitchB] =
                        centre + PointF(-field.getWidth() * .23f, field.getHeight() * .24f);
                    model.anchors[MixB] = centre + PointF(field.getWidth() * .23f, field.getHeight() * .24f);
                    row(false, {PitchB, MixB});
                }
                row(true, {id + 1, id + 2, id + 3});
            }
            else
                row(true, {id + 2, id + 3});
        }
        else if (scene == AirwayView)
        {
            row(true, {Beak, Nose, Throat, Stretch, Air});
            row(false, {Gape, Tongue, Length, Closure, Effort});
        }
        else if (scene == TissueView)
        {
            row(true, {Material, Roughness, Interval, Resonance});
            row(false, {Colour, Body, Twin, Grit});
        }
        else
        {
            row(true, {Beak, Nose, Sac});
            row(false, {Teeth, Membrane, Twin});
        }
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
        node(g, Depth, wave(.655f), {577, 291, 175, 30}, gold);
        node(g, Pace, wave(.88f), {811, 291, 175, 30}, mint, -1);
    }
    void paint(G& g) override
    {
        handles.clear();
        plate(g, getLocalBounds().toFloat());
        const float width = float(getWidth()), height = float(getHeight());
        if (hasCamera())
        {
            anatomyView(g);
            const bool preview = (scene == AirwayView || scene == MouthView) && !Routing::hasMouth(p);
            const auto* hint = preview    ? "Mouth disconnected"
                               : zoom > 1 ? "Shift-drag to pan   /   Scroll to zoom"
                                          : "Drag to rotate    /    Scroll to zoom";
            label(g, hint, {537, 12, width - 772, 34}, 15, preview ? rose : dim, Justification::centred,
                  false, true);
        }
        else
        {
            grid(g, {22, 98, 986, 188});
            pitchView(g);
            label(g, "Drag points or labels    /    Shift for precision", {565, 12, 439, 34}, 15, dim,
                  Justification::centredRight, false, true);
        }
        g.setColour(edge);
        g.drawHorizontalLine(int(height) - 42, 19, width - 19);
        auto stat = [&](int index, String caption, String value)
        {
            float x = 22 + index * (width - 34) / 5;
            label(g, caption, {x, height - 41, 74, 40}, 16, dim, Justification::centredLeft, false, true);
            label(g, value, {x + 74, height - 41, 118, 40}, 16, ink, Justification::centredLeft, true);
        };
        int phone = scrubbed ? inspectedPhone : sounding;
        stat(0, "Sound", phone >= 0 ? String(tract::phones[phone].code).toUpperCase() : "Natural");
        stat(1, "Pitch", scrubbed ? "Preview" : view.active ? String(view.pitch, 1) + " Hz" : "At rest");
        stat(2, "Airflow", String(scrubbed ? scrubbed->flow : view.flow, 2) + " L/s");
        stat(3, "Pressure", String(scrubbed ? scrubbed->pressure : view.pressure, 2) + " kPa");
        if (scene == PartsView)
        {
            float movement = part < 2 ? view.movement[part] : view.vibration[part - 2];
            stat(4, part < 2 ? "Motion" : "Response", String(roundToInt(movement * 100)) + "%");
        }
        else
            stat(4, "Opening",
                 scrubbed ? String::fromUTF8("—") : String(view.glottis, 2) + String::fromUTF8(" mm²"));
    }
};
