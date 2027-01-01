// Draw the company's vector artwork at the editor's current scale.
struct Logo final : Button
{
    std::unique_ptr<Drawable> logo, title;
    explicit Logo(bool header)
        : Button("About Fauna"),
          logo(header ? Drawable::createFromImageData(AnatomyData::Mark_svg, AnatomyData::Mark_svgSize)
                      : Drawable::createFromImageData(AnatomyData::Umwelt_svg, AnatomyData::Umwelt_svgSize))
    {
        if (header)
            title = Drawable::createFromImageData(AnatomyData::Fauna_svg, AnatomyData::Fauna_svgSize);
        else if (logo)
            logo->replaceColour(C(0xff28180f), C(0xfffff1cb));
        setComponentID(header ? "about" : "company");
        setTooltip("About Fauna and Umwelt Technologies");
        setMouseCursor(MouseCursor::PointingHandCursor);
    }
    void paintButton(G& g, bool hot, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        if (hot || hasKeyboardFocus(false))
            plate(g, r, down ? bg : raised, 7);
        if (logo)
            logo->drawWithin(g, title ? R(3, 7, 46, 46) : r.reduced(10, 7), RectanglePlacement::centred, 1.f);
        if (title)
            title->drawWithin(g, {56, 9, 100, 42}, RectanglePlacement::centred, 1.f);
    }
};

String audioInfo(const Instrument& s)
{
    if (s.getSampleRate() <= 0 || s.getBlockSize() <= 0)
        return "Audio inactive";
    return String(roundToInt(s.getSampleRate())) + " Hz     /     " + String(s.getBlockSize()) + " samples";
}

struct About final : Component
{
    Instrument& s;
    TextButton close{"Back"}, copy{"Copy details"};
    std::unique_ptr<Drawable> logo =
        Drawable::createFromImageData(AnatomyData::Umwelt_svg, AnatomyData::Umwelt_svgSize);
    bool openGL = false;
    String audio;

    explicit About(Instrument& processor) : s(processor)
    {
        setComponentID("aboutPanel");
        addAndMakeVisible(close);
        close.setComponentID("closeAbout");
        close.setBounds(1262, 17, 106, 40);
        addAndMakeVisible(copy);
        copy.setComponentID("copyInfo");
        copy.setBounds(1204, 330, 143, 40);
        for (auto* button : {&close, &copy})
            button->setMouseCursor(MouseCursor::PointingHandCursor);
        copy.onClick = [this]
        {
            String text = "Fauna   /   Umwelt Technologies\n";
            for (auto& [name, value] : details())
                text += name + " — " + value + "\n";
            SystemClipboard::copyTextToClipboard(text);
            copy.setButtonText("Copied");
        };
    }
    using Row = std::pair<String, String>;
    std::array<Row, 7> details() const
    {
        return {{{"Version", JucePlugin_VersionString},
                 {"Build", String(__DATE__) + "    " + __TIME__},
                 {"Format", AudioProcessor::getWrapperTypeDescription(s.wrapperType)},
                 {"System", SystemStats::getOperatingSystemName() + "   /   " +
                                String(int(sizeof(void*) * 8)) + "-bit"},
                 {"Framework", SystemStats::getJUCEVersion()},
                 {"Renderer", openGL ? "OpenGL" : "Software"},
                 {"Audio", audio}}};
    }
    void paint(G& g) override
    {
        plate(g, getLocalBounds().toFloat());
        label(g, "About Fauna", {26, 16, 450, 42}, 26, ink, Justification::centredLeft, true);
        g.setColour(C(0xfffff1cb));
        g.fillRect(1, 75, 1390, 222);
        // Eight bands reach the organism. Two pass through its sensory window.
        const C bands[] = {C(0xff034344), C(0xff086867), C(0xff087675), C(0xffe99a1b), C(0xffed5219)};
        for (int i = 0; i < 8; ++i)
        {
            g.setColour(bands[i > 4 ? 7 - i : i]);
            g.fillRect(1, 123 + i * 12, 363, 9);
            if (i == 3 || i == 4)
                g.fillRect(1028, 123 + i * 12, 363, 9);
        }
        if (logo)
            logo->drawWithin(g, {407, 91, 578, 157}, RectanglePlacement::centred, 1.f);
        label(g, "An Umwelt is the part of the world an organism can perceive.", {60, 251, 1272, 33}, 18,
              C(0xff28180f), Justification::centred);
        g.setColour(edge);
        g.drawVerticalLine(680, 335, 738);
        label(g, "Fauna", {45, 330, 520, 52}, 42, ink, Justification::centredLeft, true);
        label(g, "Biomechanical vocal instrument", {46, 390, 580, 33}, 23, mint);
        const char* lines[] = {"A note drives simulated tissue with air pressure.",
                               "The motor score shapes the mouth as the voice plays.",
                               "Every profile uses the same model, from a single",
                               "thrush to a human duet. All sound is synthesised."};
        for (int i = 0; i < 4; ++i)
            label(g, lines[i], {46, 458.f + 31 * i, 600, 30}, 19, ink);
        label(g,
              String(helio::fauna::count) + " voice profiles     /     " + String(total) +
                  " presets     /     16 voices",
              {46, 605, 600, 37}, 18, gold, Justification::centredLeft, true);
        label(g, "Pronunciations from CMUdict", {46, 692, 600, 25}, 16, dim);
        label(g, "Photo credits appear on the animal portraits.", {46, 718, 600, 25}, 16, dim);
        label(g, "Build information", {727, 330, 420, 40}, 23, ink, Justification::centredLeft, true);
        float y = 393;
        for (auto& [name, value] : details())
        {
            g.setColour(edge);
            g.drawHorizontalLine(int(y), 728, 1346);
            label(g, name, {728, y, 140, 51}, 17, dim);
            label(g, value, {868, y, 478, 51}, 17, ink, Justification::centredRight, true);
            y += 51;
        }
    }
};
