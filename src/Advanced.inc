// Every control on this sheet edits the same host parameter as its
// counterpart on the instrument. The signal path reads from A and B
// through I, II, III and IV. Only earlier parts can feed an inlet.
struct Advanced final : Component
{
    static constexpr int groups[4][10] = {
        {Effort, Air, Attack, Decay, Sustain, Tail, Volume, Pace, SpeechMix, -1},
        {Length, Throat, Tongue, Gape, Nose, Closure, Stretch, Material, Body, Teeth},
        {Register, Focus, Vibrato, Speed, Drift, Feeling, Depth, Roughness, Membrane, -1},
        {Colour, Resonance, Grit, Twin, Blend, Duet, Interval, Width, Beak, Sac}};
    std::array<Slider, N> values;
    std::array<ComboBox, 8> selectors;
    std::array<std::array<TextButton, 6>, 5> ports;
    std::array<std::unique_ptr<SliderParameterAttachment>, N> links;
    std::array<std::unique_ptr<ComboBoxParameterAttachment>, 8> choices;

    explicit Advanced(Instrument& s)
    {
        setComponentID("advancedPanel");
        auto choice = [&](int index, int id, Rectangle<int> bounds)
        {
            auto& box = selectors[index];
            addAndMakeVisible(box);
            box.setTitle(dials[id].label);
            box.setComponentID(dials[id].id);
            box.setBounds(bounds);
            if (id == Species || id == Partner)
            {
                for (int j = 0; j < helio::fauna::count; ++j)
                    box.addItem(animalName(j), j + 1);
            }
            else
            {
                for (int j = 0; j <= int(dials[id].hi); ++j)
                    box.addItem(sourceType(id) ? organNames[j] : chamberNames[j], j + 1);
            }
            choices[index] = std::make_unique<ComboBoxParameterAttachment>(*s.params[id], box);
        };
        auto control = [&](int id, Rectangle<int> bounds, C colour, bool linear = false)
        {
            const bool mask = connection(id);
            auto& v = values[id];
            addAndMakeVisible(v);
            v.setTitle(dials[id].label);
            v.setComponentID(dials[id].id);
            v.setColour(Slider::textBoxBackgroundColourId, bg);
            v.setColour(Slider::textBoxOutlineColourId, edge);
            v.setColour(Slider::textBoxTextColourId, ink);
            v.setSliderStyle(mask     ? Slider::IncDecButtons
                             : linear ? Slider::LinearHorizontal
                                      : Slider::RotaryHorizontalVerticalDrag);
            v.setTextBoxStyle(Slider::TextBoxRight, false, mask ? 36 : 73, 24);
            v.setBounds(bounds);
            v.setColour(Slider::rotarySliderFillColourId, colour);
            v.setColour(Slider::trackColourId, colour);
            v.setColour(Slider::thumbColourId, colour);
            links[id] = std::make_unique<SliderParameterAttachment>(*s.params[id], v);
            v.textFromValueFunction = [id](double value)
            {
                return String(value, dials[id].step == 1     ? 0
                                     : dials[id].step == .1f ? 1
                                                             : 3) +
                       String::fromUTF8(dials[id].unit);
            };
            v.updateText();
        };
        // Show both representations of each connection. The mask remains
        // numerically editable and the ports follow recalls and automation.
        auto route = [&](int node, int x, int y, int step)
        {
            const int id = routing(node);
            for (int bit = 0; bit < node; ++bit)
            {
                auto& b = ports[node - 2][bit];
                addAndMakeVisible(b);
                b.setComponentID(String(dials[id].id) + "-" + nodes[bit]);
                b.setButtonText(nodes[bit]);
                b.setBounds(x + step * bit, y, step - 2, 27);
                b.setClickingTogglesState(true);
                b.setWantsKeyboardFocus(false);
                b.setTooltip("Connect " + String(nodes[bit]) + " to " +
                             (node == 6 ? String("the output") : String(nodes[node])));
                b.onClick = [&s, id, bit] { s.set(id, float(int(s.get(id)) ^ (1 << bit))); };
            }
            // Keep one column for the numeric masks even though each
            // successive body can take one additional input.
            control(id, {x + step * (node == 6 ? 6 : 5) + 4, y, 84, 27}, mint);
            auto sync = [this, id, node]
            {
                int mask = roundToInt(values[id].getValue());
                for (int bit = 0; bit < node; ++bit)
                    ports[node - 2][bit].setToggleState((mask & (1 << bit)) != 0, dontSendNotification);
            };
            values[id].onValueChange = sync;
            sync();
        };

        choice(0, Species, {731, 10, 277, 34});
        choice(1, Partner, {1097, 10, 277, 34});
        for (int j = 0; j < 2; ++j)
        {
            const int id = module(j);
            choice(2 + j, id, {95, 76 + 73 * j, 174, 34});
            for (int k = 0; k < 3; ++k)
                control(id + 1 + k, sourceCell(j, k).withTrimmedTop(21), rose);
        }
        route(6, 115, 226, 32);
        control(PitchB, sourceCell(2, 1).withTrimmedTop(21), rose);
        control(MixB, sourceCell(2, 2).withTrimmedTop(21), rose, true);
        for (int j = 0; j < 4; ++j)
        {
            const int id = module(2 + j);
            const int y = 81 + 50 * j;
            choice(4 + j, id, {708, y + 7, 164, 33});
            route(j + 2, 883, y + 10, 27);
            control(id + 2, {1113, y, 125, 47}, mint);
            control(id + 3, {1248, y, 126, 47}, mint);
        }
        for (int row = 0; row < 4; ++row)
            for (int j = 0; j < 10; ++j)
                if (int id = groups[row][j]; id >= 0)
                    control(id, cell(row, j).toNearestInt().reduced(3, 0).withTrimmedTop(19), accent(row),
                            row == 0 || id == Width || id == Blend || id == Duet);
    }

    static C accent(int row) { return std::array{mint, rose, blue, gold}[row]; }
    static Rectangle<int> sourceCell(int row, int col) { return {278 + 125 * col, 61 + row * 73, 119, 64}; }
    static R cell(int row, int j)
    {
        const float w = 1252.f / (row == 0 || row == 2 ? 9 : 10);
        return {126 + j * w, 287.f + row * 73, w, 65};
    }

    void paint(G& g) override
    {
        plate(g, getLocalBounds().toFloat());
        label(g, "Advanced", {19, 7, 158, 39}, 25, ink, Justification::centredLeft, true);
        label(g, "Click a value to type it. Double-click a dial to reset.", {178, 7, 470, 39}, 15, dim);
        label(g, "Voice", {672, 7, 57, 39}, 16, ink);
        label(g, "Partner", {1027, 7, 68, 39}, 16, ink);
        g.setColour(edge);
        g.drawHorizontalLine(54, 16, 1376);
        g.drawVerticalLine(657, 55, 281);
        auto heading = [&](int id)
        {
            auto bounds = values[id].getBounds().toFloat();
            label(g, dials[id].label, bounds.translated(0, -21).withHeight(20), 15, ink,
                  Justification::centred);
        };
        for (int j = 0; j < 2; ++j)
        {
            const int id = module(j);
            label(g, dials[id].label, {19, 76.f + 73 * j, 75, 34}, 16, rose, Justification::centredLeft,
                  true);
            for (int k = 0; k < 3; ++k)
                heading(id + k + 1);
        }
        label(g, dials[Outlets].label, {19, 223, 93, 33}, 15, mint, Justification::centredLeft, true);
        heading(PitchB);
        heading(MixB);
        label(g, "Body", {659, 56, 54, 24}, 14, dim, Justification::centred);
        label(g, "Resonator", {708, 56, 164, 24}, 15, ink, Justification::centred);
        label(g, "Inputs", {883, 56, 135, 24}, 15, ink, Justification::centred);
        label(g, "Mask", {1022, 56, 84, 24}, 15, dim, Justification::centred);
        label(g, "Size", {1113, 56, 125, 24}, 15, ink, Justification::centred);
        label(g, "Damping", {1248, 56, 126, 24}, 15, ink, Justification::centred);
        for (int j = 0; j < 4; ++j)
            label(g, nodes[2 + j], {661, 87.f + 50 * j, 45, 34}, 16, mint, Justification::centred, true);
        const char* titles[] = {"Dynamics", "Anatomy", "Expression", "Timbre & pair"};
        for (int i = 0; i < 4; ++i)
        {
            float y = 282.f + 73 * i;
            g.setColour(edge);
            g.drawHorizontalLine(int(y), 16, 1376);
            label(g, titles[i], {19, y, 109, 73}, 15, accent(i), Justification::centredLeft, true);
            for (int j = 0; j < 10; ++j)
                if (int id = groups[i][j]; id >= 0)
                    label(g, dials[id].label, cell(i, j).withHeight(20), 15, ink, Justification::centred);
        }
    }
};
