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
    ScopedJuceInitialiser_GUI ready;
    auto instrument = std::make_unique<fauna::Instrument>();
    auto& s = *instrument;
    s.prepareToPlay(48000, 256);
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
        button->onClick();
        tick();
    };
    AudioBuffer<float> b(2, 256);
    MidiBuffer m;
    m.addEvent(MidiMessage::noteOn(1, 57, (uint8)114), 53);
    s.processBlock(b, m);
    check(b.getMagnitude(0, 53) == 0, "MIDI position");
    for (int i = 0; i < 143; ++i)
        s.processBlock(b, m);
    check(s.display().active && s.display().cursor >= 0 && b.getMagnitude(0, 256) > 0, "lyric voice");
    snap("Wolf");
    auto* text = dynamic_cast<TextEditor*>(find(ed.get(), "lyrics"));
    check(text, "lyrics editor");
    auto line = s.readLine();
    text->setText("qxxzzy");
    tick();
    click("apply");
    check(s.readLine() == line, "reject invalid word");
    text->setText("Hello my friend");
    tick();
    click("apply");
    check(s.readLine() == "Hello my friend", "accept text");
    click("mode3");
    click("page3");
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
    snap("Human");
    s.setCurrentProgram(41 + 22);
    click("page1");
    click("preview");
    for (int i = 0; i < 110; i++)
        s.processBlock(b, m);
    check(s.display().active > 0, "preview");
    ed->setSize(952, 595);
    snap("Raven");
    s.stop = true;
    s.processBlock(b, m);
    check(b.getMagnitude(0, 256) == 0, "stop");
    auto* search = dynamic_cast<TextEditor*>(find(ed.get(), "search"));
    check(search, "library");
    search->setText("humpback");
    tick();
    search->onReturnKey();
    std::cout << "Filtered " << s.getCurrentProgram() << std::endl;
    check(s.get(fauna::Species) == 10, "filtered preset");
    std::cout << "Pass editor, MIDI offset, audition, stop, text rejection, recall and browsing\n";
}
