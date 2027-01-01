#include "Plugin.h"
#include <iostream>
#include <stdexcept>
using namespace juce;
static void check(bool v, const char* why)
{
    if (!v)
        throw std::runtime_error(why);
}
static Component* find(Component* parent, String id)
{
    if (parent->getComponentID() == id)
        return parent;
    for (auto* c : parent->getChildren())
        if (auto* hit = find(c, id))
            return hit;
    return nullptr;
}
#include "Performance.inc"
int main(int argc, char** argv)
{
#if JUCE_LINUX
    struct Home
    {
        File dir = File::createTempFile("fauna-editor");
        ~Home() { dir.deleteRecursively(); }
    } home;
    check(home.dir.createDirectory().wasOk() &&
              setenv("HOME", home.dir.getFullPathName().toRawUTF8(), 1) == 0,
          "could not isolate preferences");
#endif
    ScopedJuceInitialiser_GUI ready;
    auto instrument = std::make_unique<fauna::Instrument>();
    auto& s = *instrument;
    s.setRateAndBufferSizeDetails(48000, 256);
    s.prepareToPlay(48000, 256);
    if (argc >= 4 && argc <= 7)
    {
        for (int i = 2; i < argc; ++i)
        {
            auto dir = File::getCurrentWorkingDirectory().getChildFile(argv[i]);
            auto files = dir.findChildFiles(File::findFiles, false, "*.fauna");
            check(files.size() == (i == 2 ? fauna::total : i == 3 ? 328 : 48), "export count");
            for (auto& file : files)
            {
                check(s.decode(file.loadFileAsString()), "cannot open exported patch");
                if (i > 2 && i < 6)
                    check(s.get(fauna::Stage1) == float(fauna::Chamber::Mouth) && s.attached(),
                          "legacy body and score");
                if (i == 4)
                {
                    auto bird = fauna::anatomy(int(s.get(fauna::Species))).bird;
                    check(s.get(fauna::Beak) == float(bird) && s.get(fauna::Sac) == 0 &&
                              s.get(fauna::Membrane) == 0,
                          "v2.0 outlet migration");
                }
                if (i == 6)
                {
                    // The 3.0 bank already used the same graph. Its old
                    // secondary voice should disappear on the next save.
                    auto original = JSON::parse(file.loadFileAsString());
                    auto current = JSON::parse(s.encode());
                    check(!current.hasProperty("duet") && !current.hasProperty("partner") &&
                              !current.hasProperty("blend") && !current.hasProperty("width"),
                          "retired controls saved");
                    check(!s.attached() && s.readLine().isEmpty(), "v3 natural articulation");
                    for (int j = fauna::SourceA; j < fauna::N; ++j)
                        check(std::abs(s.get(j) - float(double(original[fauna::dials[j].id]))) < .0001f,
                              "v3 construction migration");
                }
                if (i == 2)
                {
                    auto& p = fauna::library()[s.getCurrentProgram()];
                    check(s.readLine() == String(p.words), "export lyrics");
                    for (int j = 0; j < fauna::N; ++j)
                        check(std::abs(s.get(j) - p.p[j]) < .0001f, "export control");
                }
            }
        }
        s.setCurrentProgram(0);
        std::cout << "Read all current and legacy exports\n";
    }
    auto ed = std::unique_ptr<AudioProcessorEditor>(s.createEditor());
    if (argc == 3 && String(argv[1]) == "--performance")
    {
        renderPerformance(s, *ed, File::getCurrentWorkingDirectory().getChildFile(argv[2]));
        return 0;
    }
    auto tick = []()
    {
        Thread::sleep(60);
        Timer::callPendingTimersSynchronously();
    };
    auto snap = [&](String name)
    {
        tick();
        tick();
        if (argc < 2)
            return;
        auto folder = File::getCurrentWorkingDirectory().getChildFile(argv[1]);
        folder.createDirectory();
        auto pic = ed->createComponentSnapshot(ed->getLocalBounds());
        FileOutputStream out(folder.getChildFile(name + ".png"));
        out.setPosition(0);
        out.truncate();
        check(PNGImageFormat().writeImageToStream(pic, out), "snapshot");
    };
    auto click = [&](String id)
    {
        auto* button = dynamic_cast<Button*>(find(ed.get(), id));
        check(button && button->isVisible() && button->isEnabled(), "inactive button");
        if (button->getClickingTogglesState())
            button->setToggleState(!button->getToggleState(), dontSendNotification);
        button->onClick();
        tick();
    };
    auto drag = [&](String name, Point<float> origin, Point<float> delta)
    {
        auto* c = find(ed.get(), name);
        check(c && c->isVisible(), "diagram visible");
        ed->createComponentSnapshot(ed->getLocalBounds());
        auto event = [&](Point<float> point)
        {
            Time t = Time::getCurrentTime();
            return MouseEvent(Desktop::getInstance().getMainMouseSource(), point,
                              ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, c, c, t, origin, t, 1,
                              point != origin);
        };
        c->mouseDown(event(origin));
        c->mouseDrag(event(origin + delta));
        c->mouseUp(event(origin + delta));
        tick();
    };
    check(!find(ed.get(), "browser")->isVisible(), "no sidebar");
    check(s.getNumPrograms() == 80 && s.getCurrentProgram() == 0, "wildlife startup");
    snap("Instrument");
    auto active = [&](String id)
    {
        auto* button = dynamic_cast<Button*>(find(ed.get(), id));
        return button && button->getToggleState();
    };
    const auto initialState = s.encode();
    click("settings");
    check(find(ed.get(), "settingsPanel")->isVisible() && !find(ed.get(), "score")->isVisible(),
          "settings page");
    snap("Settings");
    click("company");
    check(find(ed.get(), "aboutPanel")->isVisible(), "company logo opens about");
    snap("About");
    click("closeAbout");
    check(active("settings"), "return from about");
#if JUCE_LINUX
    // CTest explicitly selects software for component snapshots. A direct
    // run with no override should prefer OpenGL whenever it is available.
    const auto renderer = SystemStats::getEnvironmentVariable("FAUNA_RENDERER", "");
    const bool expectGL =
        (renderer.isEmpty() || renderer == "opengl") && find(ed.get(), "opengl")->isEnabled();
    check(active("opengl") == expectGL && active("software") == !expectGL, "initial renderer");
    check(active("typing3") && active("refresh1") && active("velocity0"), "initial preferences");
    click("typing2");
    click("refresh0");
    click("velocity2");
    ed.reset(s.createEditor());
    click("settings");
    check(active("opengl") == expectGL && active("software") == !expectGL, "renderer after reopen");
    check(active("typing2") && active("refresh0") && active("velocity2"), "reopen editor preferences");
    ed->setSize(1008, 630);
    snap("SmallSettings");
    ed->setSize(1296, 810);
    click("resetSettings");
    check(active("typing3") && active("refresh1") && active("velocity0"), "restore editor defaults");
#endif
    check(s.encode() == initialState, "settings affected patch state");
    click("instrument");
    check(!s.attached() && s.readLine().isEmpty(), "default has no script");
    check(find(ed.get(), "construction")->isVisible() && !find(ed.get(), "lyrics")->isVisible(),
          "independent construction");
    drag("construction", {64, 132}, {});
    drag("construction", {663, 204}, {});
    check(s.get(fauna::SourceB) == float(fauna::Organ::Tymbal) && s.get(fauna::Inputs1) == 3,
          "second organ insertion");
    drag("construction", {64, 132}, {160, -30});
    check(s.get(fauna::Inputs1) == 1, "unlink organ B");
    drag("construction", {64, 132}, {712, -30});
    check(int(s.get(fauna::Outlets)) == 10, "separate bypass outlet");
    drag("construction", {503, 100}, {});
    drag("construction", {760, 218}, {});
    check(s.get(fauna::Stage3) == float(fauna::Chamber::Membrane) && s.get(fauna::Outlets) == 16 &&
              s.get(fauna::Inputs3) == 10,
          "insert downstream membrane");
    snap("Construction");
    click("nativeBody");
    check(s.get(fauna::SourceB) == 0 && s.get(fauna::SourceA) == float(fauna::Organ::Syrinx),
          "species blueprint");
    s.setCurrentProgram(0);
    tick();
    click("wordsPage");
    snap("Words");
    click("sceneAirway");
    drag("score", {121, 109}, {467, 0});
    check(!s.preview && !s.display().active, "scrub must remain silent");
    auto* tract = find(ed.get(), "tract");
    auto initial = tract->createComponentSnapshot(tract->getLocalBounds());
    auto difference = [&](const Image& image)
    {
        int changed = 0;
        for (int x = 25; x < 980; x += 5)
            for (int y = 100; y < 280; y += 5)
                if (initial.getPixelAt(x, y) != image.getPixelAt(x, y))
                    ++changed;
        return changed;
    };
    drag("tract", {24, 180}, {142, -55});
    check(difference(tract->createComponentSnapshot(tract->getLocalBounds())) > 800, "camera drag");
    click("resetView");
    check(difference(tract->createComponentSnapshot(tract->getLocalBounds())) == 0, "reset camera");
    const auto now = Time::getCurrentTime();
    MouseWheelDetails wheel{};
    wheel.deltaY = .68f;
    const Point<float> target(208, 117);
    tract->mouseWheelMove(MouseEvent(Desktop::getInstance().getMainMouseSource(), target, {}, 1, 0, 0, 0, 0,
                                     tract, tract, now, target, now, 0, false),
                          wheel);
    check(difference(tract->createComponentSnapshot(tract->getLocalBounds())) > 800, "zoom around pointer");
    click("resetView");
    check(s.encode() == initialState, "camera affected patch");
    auto pitch = s.get(fauna::Stretch);
    drag("tract", {714, 65}, {0, -40});
    check(s.get(fauna::Stretch) > pitch, "drag folded tissue");
    drag("envelope", {332, 232}, {0, -65});
    check(s.get(fauna::Sustain) > .3f, "drag pressure envelope");
    drag("score", {124, 240}, {0, -30});
    check(s.get(fauna::SpeechMix) > .4f, "drag script");
    AudioBuffer<float> b(2, 256);
    MidiBuffer m;
    m.addEvent(MidiMessage::noteOn(1, 57, (uint8)114), 53);
    s.processBlock(b, m);
    check(b.getMagnitude(0, 53) == 0, "MIDI position");
    for (int i = 0; i < 143; ++i)
        s.processBlock(b, m);
    check(s.display().active && s.display().cursor == -1 && b.getMagnitude(0, 256) > 0, "natural voice");
    snap("Playing");
    click("sceneMouth");
    auto edit = [&](int id, Point<float> origin, Point<float> delta)
    {
        float v = s.get(id);
        drag("tract", origin, delta);
        check(std::abs(s.get(id) - v) > .05f, "voice box edit");
    };
    edit(fauna::Teeth, {180, 321}, {0, 130});
    edit(fauna::Beak, {180, 65}, {72, 0});
    edit(fauna::Sac, {845, 65}, {0, -109});
    edit(fauna::Membrane, {510, 321}, {0, -112});
    for (int i = 0; i < 48; ++i)
        s.processBlock(b, m);
    click("enlarge");
    check(tract->getWidth() > 1300 && !find(ed.get(), "score")->isVisible(), "enlarged anatomy");
    drag("tract", {30, 160}, {89, -39});
    snap("VoiceBox");
    click("resetView");
    click("enlarge");
    auto* text = dynamic_cast<TextEditor*>(find(ed.get(), "lyrics"));
    check(text, "lyrics editor");
    auto line = s.readLine();
    text->setText("qxxzzy");
    tick();
    click("apply");
    check(s.readLine() == line, "reject invalid word");
    text->setText("Hello my friend");
    tick();
    click("about");
    click("closeAbout");
    check(text->getText() == "Hello my friend" && s.readLine() == line, "about lost pending words");
    click("apply");
    check(s.readLine() == "Hello my friend" && s.attached(), "accept text");
    auto body = s.snapshot();
    click("attach");
    check(!s.attached() && s.snapshot() == body && s.readLine() == "Hello my friend",
          "detach without changing anatomy");
    auto paused = s.encode();
    click("attach");
    check(s.attached() && s.snapshot() == body, "reattach script");
    check(s.decode(paused) && !s.attached() && s.readLine() == "Hello my friend", "recall detached score");
    tick();
    click("attach");
    drag("score", {124, 108}, {391, 0});
    s.processBlock(b, m);
    check(s.display().revision != s.revision.load(), "held key keeps its earlier score");
    click("sceneTissue");
    edit(fauna::Interval, {632, 62}, {0, -18});
    snap("Tissue");
    click("sceneMotion");
    snap("Motion");
    click("advanced");
    for (int j = 0; j < fauna::N; ++j)
    {
        auto* control = find(ed.get(), fauna::dials[j].id);
        check(control && control->isVisible(), "all parameters present");
    }
    auto priorTaps = int(s.get(fauna::Outlets));
    click("outlets-A");
    check(int(s.get(fauna::Outlets)) == (priorTaps ^ 1), "advanced connections");
    auto* decay = dynamic_cast<Slider*>(find(ed.get(), "decay"));
    check(decay != nullptr, "advanced decay");
    decay->setValue(1.25, sendNotificationSync);
    check(std::abs(s.get(fauna::Decay) - 1.25f) < .001f, "numeric editing");
    auto* species = dynamic_cast<ComboBox*>(find(ed.get(), "species"));
    check(species != nullptr, "species selector");
    species->setSelectedId(41, sendNotificationSync);
    check(s.get(fauna::Species) == 40, "human profile");
    auto* interval = dynamic_cast<Slider*>(find(ed.get(), fauna::dials[fauna::Interval].id));
    check(interval && std::abs(interval->getValue() - s.get(fauna::Interval)) < .01f,
          "diagram interval shared with numeric control");
    interval->setValue(-7, sendNotificationSync);
    check(s.get(fauna::Interval) == -7, "advanced fold tuning");
    MemoryBlock state;
    s.getStateInformation(state);
    auto before = s.snapshot();
    s.setCurrentProgram(30);
    s.setStateInformation(state.getData(), int(state.getSize()));
    check(s.readLine() == "Hello my friend" && s.snapshot() == before, "restore all controls and text");
    check(!s.decode("{broken}") && s.snapshot() == before, "bad patch changed controls");
    s.stop = true;
    s.processBlock(b, m);
    snap("Advanced");
    click("instrument");
    click("sceneAirway");
    snap("Human");
    click("chooseVoice");
    snap("Voices");
    click("fieldPhotos");
    snap("Photographs");
    click("fieldPhotos");
    click("instrument");
    click("buildBody");
    for (int index : {16, 18, 20, 22, 23, 30})
    {
        s.setCurrentProgram(index);
        tick();
        snap("Organ" + String(index + 1));
    }
    s.setCurrentProgram(8);
    tick();
    click("wordsPage");
    click("sceneAirway");
    text->setText("/ m uw n");
    click("apply");
    check(s.readLine() == "/ m uw n", "explicit phonemes");
    click("preview");
    for (int i = 0; i < 110; i++)
        s.processBlock(b, m);
    check(s.display().active > 0, "preview");
    snap("Moon");
    ed->setSize(1008, 630);
    snap("Small");
    s.stop = true;
    s.processBlock(b, m);
    check(b.getMagnitude(0, 256) == 0, "stop");
    ed->setSize(1296, 810);
    click("browse");
    auto* search = dynamic_cast<TextEditor*>(find(ed.get(), "search"));
    auto* list = dynamic_cast<ListBox*>(find(ed.get(), "presets"));
    check(search && list && list->getListBoxModel()->getNumRows() == fauna::total, "full library");
    snap("Browser");
    click("collection3");
    check(list->getListBoxModel()->getNumRows() == 32, "oddities collection");
    click("next");
    check(s.getCurrentProgram() == 48, "advance into filtered bank");
    snap("Oddities");
    click("previous");
    check(s.getCurrentProgram() == 79, "wrap to final filtered program");
    click("next");
    check(s.getCurrentProgram() == 48, "wrap to first filtered program");
    search->setText("080", false);
    search->onTextChange();
    check(list->getListBoxModel()->getNumRows() == 1, "last program search");
    list->selectRow(0);
    check(s.getCurrentProgram() == 79, "last program recall");
    click("clear");
    click("tagHybrid");
    auto hybrids = std::count_if(fauna::library().begin(), fauna::library().end(),
                                 [](const auto& p) { return p.p[fauna::SourceB] > 0; });
    check(hybrids > 0 && list->getListBoxModel()->getNumRows() == hybrids, "hybrid tag");
    click("clear");
    click("collection2");
    check(list->getListBoxModel()->getNumRows() == 24, "collection");
    click("tagWarm");
    int warm = list->getListBoxModel()->getNumRows();
    click("about");
    click("closeAbout");
    check(active("browse") && list->getListBoxModel()->getNumRows() == warm, "about lost filters");
    check(warm > 0 && warm < 24, "tag");
    click("tagClear");
    snap("Filters");
    check(list->getListBoxModel()->getNumRows() > 0 && list->getListBoxModel()->getNumRows() < warm,
          "combined tags");
    click("clear");
    click("sort1");
    list->selectRow(0);
    int first = s.getCurrentProgram();
    const auto& bank = fauna::library();
    const auto [low, high] =
        std::minmax_element(bank.begin(), bank.end(), [](const auto& x, const auto& y)
                            { return String(x.name).compareNatural(String(y.name)) < 0; });
    check(first == low - bank.begin(), "ascending name sort");
    click("sort1");
    list->selectRow(0);
    check(s.getCurrentProgram() == high - bank.begin(), "descending name sort");
    search->setText("no-such-patch", false);
    search->onTextChange();
    check(list->getListBoxModel()->getNumRows() == 0, "no matches");
    search->setText("dawn thrush", false);
    search->onTextChange();
    check(list->getListBoxModel()->getNumRows() == 1, "combined words");
    search->onReturnKey();
    check(s.getCurrentProgram() == 0 && !find(ed.get(), "browser")->isVisible(), "search and load");
    auto damaged = JSON::parse(s.encode());
    damaged.getDynamicObject()->setProperty("inputs1", 8);
    auto beforeBad = s.encode();
    check(!s.decode(JSON::toString(damaged)) && s.encode() == beforeBad, "out-of-order wire accepted");
    auto v1 = juce::JSON::parse(s.encode());
    auto* obj = v1.getDynamicObject();
    obj->setProperty("format", "umwelt.fauna.1");
    obj->setProperty("mode", 1);
    obj->setProperty("vowel", 9);
    obj->removeProperty("sustain");
    obj->removeProperty("decay");
    check(s.decode(JSON::toString(v1)) && s.readLine() == "/ uw", "v1 vowel import");
    std::cout << "Passed editor, settings, about, MIDI offset, diagrams, advanced controls, state, script "
                 "and browsing\n";
}
