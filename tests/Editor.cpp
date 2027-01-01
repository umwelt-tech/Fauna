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
    if (argc == 4)
    {
        for (int i = 2; i <= 3; ++i)
        {
            auto dir = File::getCurrentWorkingDirectory().getChildFile(argv[i]);
            auto files = dir.findChildFiles(File::findFiles, false, "*.fauna");
            check(files.size() == (i == 2 ? fauna::total : 328), "export count");
            for (auto& file : files)
            {
                check(s.decode(file.loadFileAsString()), "cannot open exported patch");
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
    check(s.getNumPrograms() == 48 && s.getCurrentProgram() == 0, "piano startup");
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
    drag("score", {121, 109}, {467, 0});
    check(!s.preview && !s.display().active, "scrub must remain silent");
    auto pitch = s.get(fauna::Stretch);
    drag("tract", {230, 75}, {0, -40});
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
    check(s.display().active && s.display().cursor >= 0 && b.getMagnitude(0, 256) > 0, "lyric voice");
    snap("Playing");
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
    check(s.readLine() == "Hello my friend", "accept text");
    s.processBlock(b, m);
    check(s.display().revision != s.revision.load(), "held key keeps its earlier score");
    click("scene1");
    snap("Tissue");
    click("scene2");
    snap("Motion");
    click("scene3");
    snap("Duet");
    click("advanced");
    for (int j = 0; j < fauna::N; ++j)
    {
        auto* control = find(ed.get(), fauna::dials[j].id);
        check(control && control->isVisible(), "all parameters present");
    }
    auto* decay = dynamic_cast<Slider*>(find(ed.get(), "decay"));
    check(decay != nullptr, "advanced decay");
    decay->setValue(1.25, sendNotificationSync);
    check(std::abs(s.get(fauna::Decay) - 1.25f) < .001f, "numeric editing");
    auto* species = dynamic_cast<ComboBox*>(find(ed.get(), "species"));
    check(species != nullptr, "species selector");
    species->setSelectedId(41, sendNotificationSync);
    check(s.get(fauna::Species) == 40, "human profile");
    s.set(fauna::Duet, .6f);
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
    click("scene0");
    snap("Human");
    click("chooseVoice");
    snap("Voices");
    click("instrument");
    s.setCurrentProgram(10);
    tick();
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
    click("collection2");
    check(list->getListBoxModel()->getNumRows() == 24, "collection");
    click("tagWarm");
    int warm = list->getListBoxModel()->getNumRows();
    click("about");
    click("closeAbout");
    check(active("browse") && list->getListBoxModel()->getNumRows() == warm, "about lost filters");
    check(warm > 0 && warm < 24, "tag");
    click("tagEvolving");
    snap("Filters");
    check(list->getListBoxModel()->getNumRows() > 0 && list->getListBoxModel()->getNumRows() < warm,
          "combined tags");
    click("clear");
    click("sort1");
    list->selectRow(0);
    int first = s.getCurrentProgram();
    check(fauna::library()[first].name == "Acorn Kalimba", "ascending name sort");
    click("sort1");
    list->selectRow(0);
    check(first != s.getCurrentProgram(), "descending name sort");
    search->setText("no-such-patch", false);
    search->onTextChange();
    check(list->getListBoxModel()->getNumRows() == 0, "no matches");
    search->setText("thrush keys", false);
    search->onTextChange();
    check(list->getListBoxModel()->getNumRows() == 1, "combined words");
    search->onReturnKey();
    check(s.getCurrentProgram() == 0 && !find(ed.get(), "browser")->isVisible(), "search and load");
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
