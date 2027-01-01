// A patch is a small acyclic network. Every connection on the drawing is
// the same bit that automation and the numeric editor change.
struct Workbench final : Diagram
{
    int selected = 0, origin = -1, over = -1, option = -1;
    PointF pointer;
    bool moving = false;
    std::function<void(int)> show;
    std::array<Image, 16> icons;
    explicit Workbench(Instrument& instrument) : Diagram(instrument)
    {
        setComponentID("construction");
        setTooltip("Choose an organ, then select its replacement below. Drag from a part to a later part or "
                   "the outlet to add or remove a connection.");
    }
    static R slot(int i)
    {
        if (i < 2)
            return {14, 49.f + i * 57, 124, 49};
        if (i == 6)
            return {738, 80, 76, 48};
        return {166.f + 143 * (i - 2), 80, 118, 48};
    }
    static R tile(int i) { return {12.f + 101 * i, 171, 97, 85}; }
    static int nodeAt(PointF q)
    {
        for (int i = 0; i <= 6; ++i)
            if (slot(i).contains(q))
                return i;
        return -1;
    }
    static int optionAt(PointF q)
    {
        for (int i = 0; i < 8; ++i)
            if (tile(i).contains(q))
                return i;
        return -1;
    }
    void choose(int index)
    {
        selected = index;
        show(index);
        repaint();
    }
    void applyPart(int value)
    {
        const int id = module(selected);
        p = s.snapshot();
        const unsigned bit = 1u << selected;
        bool used = false;
        for (int j = std::max(2, selected + 1); j <= 6; ++j)
            used |= (unsigned(p[routing(j)]) & bit) != 0;
        // A newly inserted resonator intercepts existing upstream taps.
        // Explicit wiring on an already connected stage always survives.
        if (value && p[id] == 0 && !used)
        {
            if (selected >= 2 && !p[id + 1])
            {
                auto taps = unsigned(p[Outlets]);
                unsigned take = taps & (bit - 1);
                s.set(id + 1, float(take ? take : 1));
                s.set(Outlets, float((taps & ~take) | bit));
            }
            else if (selected < 2)
            {
                bool linked = false;
                for (int j = 2; j <= 6; ++j)
                {
                    const int route = routing(j);
                    if (int(p[route]) & (1 << (1 - selected)))
                    {
                        s.set(route, float(unsigned(p[route]) | bit));
                        linked = true;
                    }
                }
                if (!linked)
                    s.set(Outlets, float(unsigned(p[Outlets]) | bit));
            }
            else
                s.set(Outlets, float(unsigned(p[Outlets]) | bit));
        }
        s.set(id, float(value));
        choose(selected);
    }
    void mouseMove(const MouseEvent& e) override
    {
        int next = nodeAt(e.position), part = optionAt(e.position);
        if (next == over && part == option)
            return;
        over = next;
        option = part;
        setMouseCursor((over >= 0 || option >= 0) ? MouseCursor::PointingHandCursor
                                                  : MouseCursor::NormalCursor);
        repaint();
    }
    void mouseExit(const MouseEvent&) override
    {
        over = option = -1;
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        origin = nodeAt(e.position);
        moving = false;
        if (int part = optionAt(e.position); part >= 0)
            applyPart(part);
    }
    void mouseDrag(const MouseEvent& e) override
    {
        if (origin < 0 || e.getDistanceFromDragStart() < 4)
            return;
        moving = true;
        pointer = e.position;
        over = nodeAt(pointer);
        repaint();
    }
    void mouseUp(const MouseEvent& e) override
    {
        int end = nodeAt(e.position);
        if (origin >= 0 && end >= 0 && end != origin && moving && std::max(origin, end) >= 2)
        {
            int from = std::min(origin, end), id = routing(std::max(origin, end));
            s.set(id, float(int(s.get(id)) ^ (1 << from)));
            show(selected);
        }
        else if (!moving && origin >= 0 && origin < 6)
            choose(origin);
        origin = -1;
        moving = false;
        repaint();
    }
    Image& icon(int part)
    {
        bool organ = selected < 2;
        auto& picture = icons[part + (organ ? 0 : 8)];
        if (!picture.isValid())
        {
            picture = Image(Image::ARGB, 186, 92, true);
            G pen(picture);
            Patch config = defaults();
            config[organ ? SourceA : Stage1] = float(part);
            Display pose;
            pose.jaw = pose.tongue = pose.lips = .5f;
            pose.area.fill(1.5f);
            pose.dentalGap = .4f;
            Plate specimen;
            specimen.draw(pen, {0, 0, 186, 92}, config, pose, .13f, -.12f, organ ? 10 : 12);
        }
        return picture;
    }
    void paint(G& g) override
    {
        plate(g, getLocalBounds().toFloat());
        const Routing graph(p);
        String hint = moving          ? "Release on another part to toggle the link"
                      : !graph.output ? "Silent path. Drag a sounding part to Out."
                                      : "Click to edit   /   Drag between parts to link or unlink";
        label(g, hint, {247, 8, 421, 31}, 16, graph.output ? dim : rose, Justification::centredRight, false,
              true);
        auto wire = [&](int from, int to)
        {
            auto a = slot(from), b = slot(to);
            PointF start{a.getRight(), a.getCentreY()}, end{b.getX(), b.getCentreY()};
            Path path;
            path.startNewSubPath(start);
            if (end.x - start.x < 100)
                path.cubicTo(start.x + 18, start.y, end.x - 18, end.y, end.x, end.y);
            else
            {
                bool up = from != 1 && (from == 0 || (from % 2) == 0);
                float y = up ? 49.f + 4.f * from : 162.f - 3.f * from;
                path.cubicTo(start.x + 19, start.y, start.x + 10, y, start.x + 38, y);
                path.lineTo(end.x - 33, y);
                path.cubicTo(end.x - 8, y, end.x - 16, end.y, end.x, end.y);
            }
            C colour = (graph.live & (1u << from)) && (to == 6 || (graph.live & (1u << to))) ? mint : edge;
            if (over == from || over == to)
                colour = rose;
            trace(g, path, colour, 1.65f);
            g.setColour(colour);
            Path arrow;
            arrow.addTriangle(end.x, end.y, end.x - 7, end.y - 4, end.x - 7, end.y + 4);
            g.fillPath(arrow);
        };
        for (int to = 2; to <= 6; ++to)
            for (int from = 0; from < to; ++from)
                if (unsigned(p[routing(to)]) & (1u << from))
                    wire(from, to);
        for (int i = 0; i <= 6; ++i)
        {
            bool on = i == 6 ? graph.output != 0 : (graph.live & (1u << i)) != 0;
            bool active = i == selected;
            auto rect = slot(i);
            g.setColour(active ? mint : i == over ? raised : bg);
            g.fillRect(rect);
            g.setColour(i == over ? rose : on ? mint : edge);
            g.drawRect(rect, i == over ? 2.f : 1.f);
            if (i == 6)
            {
                label(g, "Out", rect, 19, on ? mint : rose, Justification::centred, true);
                continue;
            }
            auto head = rect.removeFromTop(20);
            label(g, nodes[i], head, 14, active ? bg : rose, Justification::centred, true);
            label(g, partName(p, i), rect, 16,
                  active ? bg
                  : on   ? ink
                         : dim,
                  Justification::centred, false, true);
            if (view.active && on)
            {
                float drive = i < 2 ? view.movement[i] : view.vibration[i - 2];
                g.setColour(active ? bg : rose);
                g.fillEllipse(
                    R(3 + 8 * drive, 3 + 8 * drive).withCentre({head.getRight() - 12, head.getCentreY()}));
            }
        }
        if (moving)
        {
            g.setColour(rose);
            g.drawLine({slot(origin).getCentre(), pointer}, 2);
            g.fillEllipse(R(8, 8).withCentre(pointer));
        }
        for (int i = 0; i < 8; ++i)
        {
            auto r = tile(i);
            bool chosen = int(p[module(selected)]) == i;
            if (chosen || option == i)
            {
                g.setColour(raised);
                g.fillRect(r);
                g.setColour(chosen ? rose : dim);
                g.drawRect(r, 1);
            }
            auto name = r.removeFromBottom(28);
            label(g, selected < 2 ? organNames[i] : chamberNames[i], name, i == 5 ? 14 : 15,
                  chosen ? rose : ink, Justification::centred, false, true);
            g.drawImage(icon(i), r.reduced(3, 1), RectanglePlacement::centred);
        }
    }
};
