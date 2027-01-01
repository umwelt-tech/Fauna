// These are local editor choices. Never put them in a preset, an automation
// parameter or a host session. The standalone and plug-in have separate files.
struct Settings final : Component, private Timer
{
    struct RendererChoice final : TextButton
    {
        bool gpu;
        explicit RendererChoice(bool gl) : TextButton(gl ? "OpenGL" : "Software"), gpu(gl) {}
        void paintButton(G& g, bool hot, bool down) override
        {
            auto selected = getToggleState();
            auto colour = selected ? mint : isEnabled() ? ink : dim;
            const auto r = getLocalBounds().toFloat();
            plate(g, r, selected ? C(0xff143832) : hot && isEnabled() ? raised : bg, 8);
            g.setColour(selected ? mint : hot ? dim : edge);
            g.drawRoundedRectangle(r.reduced(1), 8, down ? 2.5f : 1.4f);
            g.setColour(colour);
            if (gpu)
            {
                for (int i = 0; i < 5; ++i)
                {
                    g.drawLine(19, 32.f + 5 * i, 55, 23.f + 5 * i, 1.5f);
                    g.drawLine(19.f + 9 * i, 32.f - 2.25f * i, 19.f + 9 * i, 52.f - 2.25f * i, 1.5f);
                }
            }
            else
            {
                g.drawRoundedRectangle(23, 26, 28, 28, 4, 2);
                g.fillRoundedRectangle(30, 33, 14, 14, 2);
                for (float i : {30.f, 37.f, 44.f})
                {
                    g.drawLine(i, 21, i, 26, 2);
                    g.drawLine(i, 54, i, 59, 2);
                    g.drawLine(18, i + 3, 23, i + 3, 2);
                    g.drawLine(51, i + 3, 56, i + 3, 2);
                }
            }
            label(g, getButtonText(), {74, 12, 224, 30}, 20, colour, Justification::centredLeft, true);
            label(g,
                  gpu ? (isEnabled() ? "Use the graphics driver" : "Unavailable on this display")
                      : "Draw on the CPU",
                  {74, 42, 232, 25}, 16, dim);
        }
    };
    Instrument& s;
    const bool desktop;
    PropertiesFile::Options storage;
    const String overrideName = SystemStats::getEnvironmentVariable("FAUNA_RENDERER", "");
    bool openGL = false, saveFailed = false;
#if JUCE_LINUX
    static constexpr bool defaultGL = false;
#else
    static constexpr bool defaultGL = true;
#endif
    double deadline = 0;
    int remaining = 0;
    static constexpr int rates[] = {12, 24, 48};
    static constexpr float levels[] = {1.f, 48.f / 127, 88.f / 127, 1.f};
    int rate = 1, octave = 3, velocity = 0;
    String audio;
    RendererChoice software{false}, gl{true};
    TextButton keep{"Keep OpenGL"}, reset{"Restore defaults"}, devices{"Audio & MIDI devices"};
    Logo company{false};
    std::array<TextButton, 3> refresh;
    std::array<TextButton, 5> typing;
    std::array<TextButton, 4> touch;
    std::function<void(bool)> render;
    std::function<void()> controlsChanged;

    explicit Settings(Instrument& processor)
        : s(processor), desktop(s.wrapperType == AudioProcessor::wrapperType_Standalone)
    {
        setComponentID("settingsPanel");
        storage.applicationName = desktop ? "Fauna-2-desktop" : "Fauna-2-plugin";
        storage.folderName = "Umwelt Technologies";
#if JUCE_LINUX
        storage.folderName = "~/.config/umwelt-tech";
#endif
        storage.osxLibrarySubFolder = "Application Support";
        storage.filenameSuffix = ".settings";
        storage.millisecondsBeforeSaving = -1;
        PropertiesFile file(storage);
        auto choice = [&](const String& name, int initial, int count)
        {
            int value = file.getIntValue(name, initial);
            return isPositiveAndBelow(value, count) ? value : initial;
        };
        rate = choice("refresh", rate, refresh.size());
        octave = choice("typing", octave, typing.size());
        velocity = choice("velocity", velocity, touch.size());
        openGL = overrideName.isEmpty() ? file.getBoolValue("openGL", defaultGL) : overrideName == "opengl";
        if (openGL)
            checkDisplay();

        auto button = [&](Button& b, String id, int x, int y, int width, int height)
        {
            addAndMakeVisible(b);
            b.setComponentID(id);
            b.setMouseCursor(MouseCursor::PointingHandCursor);
            b.setBounds(x, y, width, height);
        };
        button(software, "software", 24, 195, 312, 80);
        button(gl, "opengl", 347, 195, 317, 80);
        button(keep, "keepOpenGL", 518, 285, 146, 38);
        button(reset, "resetSettings", 1215, 14, 177, 42);
        button(company, "company", 1124, 557, 244, 77);
        if (desktop)
        {
            button(devices, "devices", 708, 574, 219, 45);
            devices.onClick = []
            {
                if (auto* app = dynamic_cast<DesktopAudio*>(JUCEApplicationBase::getInstance()))
                    app->showAudioSettings();
            };
        }
        software.onClick = [this] { selectRenderer(false); };
        gl.onClick = [this] { selectRenderer(true); };
        keep.onClick = [this]
        {
            if (!isTimerRunning())
                return;
            stopTimer();
            save("openGL", 1);
            updateButtons();
        };
        reset.onClick = [this]
        {
            rate = 1;
            octave = 3;
            velocity = 0;
            PropertiesFile file(storage);
            file.clear();
            saveFailed = !file.saveIfNeeded();
            stopTimer();
            switchRenderer(defaultGL && gl.isEnabled());
            controlsChanged();
        };
        auto group = [&](auto& buttons, const StringArray& names, String id, int& value, int x, int y)
        {
            const int width = 648 / int(buttons.size());
            for (int i = 0; i < int(buttons.size()); ++i)
            {
                auto& b = buttons[i];
                button(b, id + String(i), x + i * width, y, width - 8, 46);
                b.setButtonText(names[i]);
                b.onClick = [this, &value, id, i]
                {
                    value = i;
                    save(id, i);
                    updateButtons();
                    controlsChanged();
                };
            }
        };
        group(refresh, {"12 Hz", "24 Hz", "48 Hz"}, "refresh", rate, 24, 395);
        group(typing, {"Off", "C2", "C3", "C4", "C5"}, "typing", octave, 728, 211);
        group(touch, {"Position", "Soft", "Medium", "Full"}, "velocity", velocity, 728, 395);
        updateButtons();
    }
    void save(String key, int value)
    {
        // Merge just this field with any changes made by another open editor.
        PropertiesFile file(storage);
        file.setValue(key, value);
        saveFailed = !file.saveIfNeeded();
    }
    void checkDisplay()
    {
        gl.setEnabled(openGLAvailable());
        if (!gl.isEnabled())
            openGL = false;
    }
    void updateButtons()
    {
        auto highlight = [](auto& buttons, int value)
        {
            for (int i = 0; i < int(buttons.size()); ++i)
                buttons[i].setToggleState(i == value, dontSendNotification);
        };
        highlight(refresh, rate);
        highlight(typing, octave);
        highlight(touch, velocity);
        software.setToggleState(!openGL, dontSendNotification);
        gl.setToggleState(openGL, dontSendNotification);
        keep.setVisible(isTimerRunning());
        repaint();
    }
    void switchRenderer(bool enabled)
    {
        if (openGL != enabled)
        {
            openGL = enabled;
            render(openGL);
        }
        updateButtons();
    }
    void selectRenderer(bool enabled)
    {
        if (enabled && !openGL)
        {
            // A working GLX visual does not guarantee a visible frame. Only a
            // user who can see the confirmation may persist this choice.
            remaining = 12;
            deadline = Time::getMillisecondCounterHiRes() + 12000;
            startTimer(200);
        }
        else if (!enabled)
        {
            stopTimer();
            save("openGL", 0);
        }
        else if (!isTimerRunning())
            save("openGL", 1);
        switchRenderer(enabled);
    }
    void cancelTrial()
    {
        if (isTimerRunning())
        {
            stopTimer();
            switchRenderer(false);
        }
    }
    void timerCallback() override
    {
        const int seconds = int(std::ceil((deadline - Time::getMillisecondCounterHiRes()) / 1000));
        if (seconds <= 0)
            cancelTrial();
        else if (remaining != seconds)
        {
            remaining = seconds;
            repaint(20, 280, 490, 53);
        }
    }
    void paint(G& g) override
    {
        label(g, "Settings", {0, 11, 154, 45}, 30, ink, Justification::centredLeft, true);
        label(g,
              saveFailed ? "Could not save preferences. Changes apply to this window only."
              : desktop  ? "Saved on this computer for the standalone app."
                         : "Saved on this computer for the plug-in.",
              {158, 14, 1030, 42}, 17, saveFailed ? rose : dim);
        plate(g, {0, 80, 688, 430});
        plate(g, {704, 80, 688, 430});
        plate(g, {0, 526, 1392, 142});
        auto heading = [&](float x, String title)
        {
            label(g, title, {x, 97, 620, 40}, 25, ink, Justification::centredLeft, true);
            g.setColour(edge);
            g.drawHorizontalLine(148, x, x + 640);
            g.drawHorizontalLine(339, x, x + 640);
        };
        heading(24, "Display");
        heading(728, "Keyboard");
        auto field = [&](String name, float x, float y)
        { label(g, name, {x, y, 635, 30}, 18, ink, Justification::centredLeft, true); };
        field("Renderer", 24, 157);
        field("Animation refresh rate", 24, 354);
        String status = "Try OpenGL for 12 seconds before saving it.";
        if (isTimerRunning())
            status = "Switching back to software in " + String(remaining) + " seconds.";
        else if (!gl.isEnabled())
            status = "OpenGL is unavailable. Fauna is using software drawing.";
        else if (overrideName.isNotEmpty())
            status = "FAUNA_RENDERER overrides the saved choice at launch.";
        else if (openGL)
            status = "OpenGL is active. Select Software to return to CPU drawing.";
        label(g, status, {24, 284, isTimerRunning() ? 490.f : 640.f, 40}, 16, isTimerRunning() ? gold : dim);
        label(g, "Lower rates reduce drawing work. Audio timing stays the same.", {24, 452, 640, 34}, 16,
              dim);
        field("Computer keyboard", 728, 157);
        label(g, "Choose the note played by the A key.", {728, 267, 640, 30}, 17, dim);
        label(g,
              octave ? "Try the letter keys shown on the piano below."
                     : "Typing is off. The on-screen piano still works.",
              {728, 294, 640, 30}, 16, mint);
        field("Key velocity", 728, 354);
        label(g,
              velocity == 0 ? "Click lower on the keys for louder notes. Typing uses full velocity."
                            : "Fixed velocity applies to clicks and typing. MIDI input keeps its dynamics.",
              {728, 452, 640, 34}, 16, dim);
        label(g, "Audio & MIDI", {24, 547, 620, 35}, 23, ink, Justification::centredLeft, true);
        label(g, audio, {24, 587, 640, 28}, 18, mint, Justification::centredLeft, true);
        label(g,
              desktop ? "Choose your output, buffer size and MIDI inputs."
                      : "Use your host to change audio and MIDI devices.",
              {24, 620, 650, 28}, 16, dim);
        g.setColour(edge);
        g.drawVerticalLine(1083, 551, 643);
    }
};
