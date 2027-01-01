// One editor for all parameters. Every control is attached to the same
// parameter object as the diagram handle and the host automation lane.
struct Advanced final : Component
{
    static constexpr int groups[4][10] = {
        {Effort, Air, Attack, Decay, Sustain, Tail, Volume, Pace, SpeechMix, -1},
        {Length, Throat, Tongue, Gape, Nose, Closure, Stretch, Material, Body, Teeth},
        {Register, Focus, Vibrato, Speed, Drift, Feeling, Depth, Roughness, Membrane, -1},
        {Colour, Resonance, Grit, Twin, Blend, Duet, Interval, Width, Beak, Sac}};
    std::array<Slider, N> values;
    std::array<std::unique_ptr<SliderParameterAttachment>, N> links;
    std::array<ComboBox, 2> animals;
    std::array<std::unique_ptr<ComboBoxParameterAttachment>, 2> choices;
    explicit Advanced(Instrument& s)
    {
        setComponentID("advancedPanel");
        for (int i : {Species, Partner})
        {
            auto& box = animals[i];
            addAndMakeVisible(box);
            box.setBounds(i ? 1097 : 731, 16, 277, 39);
            box.setComponentID(dials[i].id);
            for (int j = 0; j < helio::fauna::count; ++j)
                box.addItem(animalName(j), j + 1);
            choices[i] = std::make_unique<ComboBoxParameterAttachment>(*s.params[i], box);
        }
        for (int row = 0; row < 4; ++row)
            for (int j = 0; j < 10; ++j)
            {
                int id = groups[row][j];
                if (id < 0)
                    continue;
                Slider& v = values[id];
                addAndMakeVisible(v);
                v.setTitle(dials[id].label);
                v.setComponentID(dials[id].id);
                bool linear = row == 0 || id == Width || id == Blend || id == Duet;
                v.setColour(Slider::textBoxBackgroundColourId, bg);
                v.setColour(Slider::textBoxOutlineColourId, edge);
                v.setColour(Slider::textBoxTextColourId, ink);
                v.setSliderStyle(linear ? Slider::LinearHorizontal : Slider::RotaryHorizontalVerticalDrag);
                v.setTextBoxStyle(Slider::TextBoxBelow, false, 95, 23);
                auto r = cell(row, j).toNearestInt().reduced(5, 0);
                v.setBounds(r.withTrimmedTop(24).withTrimmedBottom(4));
                v.setColour(Slider::rotarySliderFillColourId, accent(row));
                v.setColour(Slider::trackColourId, accent(row));
                v.setColour(Slider::thumbColourId, accent(row));
                links[id] = std::make_unique<SliderParameterAttachment>(*s.params[id], v);
                v.textFromValueFunction = [id](double val)
                {
                    return String(val, dials[id].step == 1     ? 0
                                       : dials[id].step == .1f ? 1
                                                               : 3) +
                           String::fromUTF8(dials[id].unit);
                };
                v.updateText();
            }
    }
    static C accent(int row) { return std::array{mint, rose, blue, gold}[row]; }
    static R cell(int row, int j)
    {
        const float w = 1252.f / (row == 0 || row == 2 ? 9 : 10);
        return {126 + j * w, 83.f + row * 124, w, 112};
    }
    void paint(G& g) override
    {
        plate(g, getLocalBounds().toFloat());
        label(g, "Advanced", {19, 14, 190, 38}, 25, ink, Justification::centredLeft, true);
        label(g, "Type an exact value or double-click a control to reset.", {182, 14, 467, 38}, 15, dim);
        label(g, "Voice", {672, 14, 57, 40}, 16, ink);
        label(g, "Partner", {1027, 14, 68, 40}, 16, ink);
        const char* titles[] = {"Dynamics", "Anatomy", "Expression", "Timbre & pair"};
        for (int i = 0; i < 4; ++i)
        {
            float y = 76.f + 124 * i;
            g.setColour(edge);
            g.drawHorizontalLine(int(y), 16, 1376);
            label(g, titles[i], {19, y, 109, 124}, 15, accent(i), Justification::centredLeft, true);
            for (int j = 0; j < 10; ++j)
                if (int id = groups[i][j]; id >= 0)
                    label(g, dials[id].label, cell(i, j).withHeight(20), 15, ink, Justification::centred,
                          true);
        }
    }
};
