// Load a Windows VST3 and render a note from each exported Fauna state.
// Uses the VST3 headers bundled with JUCE. No audio device or GUI.
#include <windows.h>
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/common/memorystream.h"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;
using namespace Steinberg;
using namespace Steinberg::Vst;

void expect(bool truth, const char* label)
{
    if (!truth)
        throw std::runtime_error(label);
}

struct SingleEvent final : IEventList
{
    Event event{};
    uint32 refs = 1;
    tresult PLUGIN_API queryInterface(const TUID id, void** object) override
    {
        if (!object)
            return kInvalidArgument;
        if (!std::memcmp(id, IEventList_iid, sizeof(TUID)) || !std::memcmp(id, FUnknown_iid, sizeof(TUID)))
        {
            *object = static_cast<IEventList*>(this);
            addRef();
            return kResultOk;
        }
        *object = nullptr;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return ++refs; }
    uint32 PLUGIN_API release() override { return --refs; }
    int32 PLUGIN_API getEventCount() override { return 1; }
    tresult PLUGIN_API getEvent(int32 i, Event& out) override
    {
        if (i != 0)
            return kInvalidArgument;
        out = event;
        return kResultOk;
    }
    tresult PLUGIN_API addEvent(Event&) override { return kNotImplemented; }
};

void render(IPluginFactory& factory, const TUID uid, const fs::path& file)
{
    IComponent* component = nullptr;
    expect(factory.createInstance(uid, IComponent_iid, reinterpret_cast<void**>(&component)) == kResultOk,
           "create component");
    expect(component && component->initialize(nullptr) == kResultOk, "initialize");
    IAudioProcessor* audio = nullptr;
    expect(component->queryInterface(IAudioProcessor_iid, reinterpret_cast<void**>(&audio)) == kResultOk &&
               audio,
           "audio interface");
    expect(component->getBusCount(kAudio, kOutput) == 1 && component->getBusCount(kEvent, kInput) == 1,
           "bus count");
    expect(component->activateBus(kAudio, kOutput, 0, true) == kResultOk, "activate audio");
    expect(component->activateBus(kEvent, kInput, 0, true) == kResultOk, "activate MIDI");
    std::ifstream input(file);
    std::string json{std::istreambuf_iterator<char>(input), {}};
    expect(!json.empty(), "file");
    MemoryStream stream(json.data(), json.size());
    expect(component->setState(&stream) == kResultOk, "set state");
    MemoryStream output;
    expect(component->getState(&output) == kResultOk && output.getSize() > 100, "get state");
    std::string saved(output.getData(), output.getSize());
    auto program = [](const std::string& s)
    {
        auto colon = s.find(':', s.find("\"program\""));
        expect(colon != std::string::npos, "missing program");
        return std::stoi(s.substr(colon + 1));
    };
    expect(program(saved) == program(json), "program recall");
    constexpr int block = 137;
    ProcessSetup setup{kOffline, kSample32, block, 48000.0};
    expect(audio->setupProcessing(setup) == kResultOk, "setup");
    expect(component->setActive(true) == kResultOk, "activate");
    expect(audio->setProcessing(true) == kResultOk, "start");
    float left[block]{}, right[block]{};
    float* channels[] = {left, right};
    AudioBusBuffers bus{};
    bus.numChannels = 2;
    bus.channelBuffers32 = channels;
    ProcessData data{};
    data.processMode = kOffline;
    data.symbolicSampleSize = kSample32;
    data.numSamples = block;
    data.numOutputs = 1;
    data.outputs = &bus;
    SingleEvent midi;
    midi.event.type = Event::kNoteOnEvent;
    midi.event.sampleOffset = 37;
    midi.event.noteOn.pitch = 60;
    midi.event.noteOn.velocity = .85f;
    midi.event.noteOn.noteId = 1;
    float peak = 0;
    for (int i = 0; i < 190; ++i)
    {
        if (i == 150)
        {
            midi.event = {};
            midi.event.type = Event::kNoteOffEvent;
            midi.event.noteOff.pitch = 60;
            midi.event.noteOff.noteId = 1;
        }
        data.inputEvents = i == 0 || i == 150 ? &midi : nullptr;
        bus.silenceFlags = 0;
        expect(audio->process(data) == kResultOk, "process");
        for (auto* channel : channels)
            for (int j = 0; j < block; ++j)
            {
                const float a = std::abs(channel[j]);
                expect(std::isfinite(a) && a < .941f, "output bounds");
                if (!i && j < 37)
                    expect(a < 1.e-6f, "early output");
                peak = std::max(peak, a);
            }
    }
    expect(peak > .00001f, "silent output");
    expect(audio->setProcessing(false) == kResultOk, "stop");
    expect(component->setActive(false) == kResultOk, "deactivate");
    audio->release();
    expect(component->terminate() == kResultOk, "terminate");
    component->release();
}

int main(int argc, char** argv)
{
    try
    {
        expect(argc == 4, "host.exe DLL_PATH PRESET_DIRECTORY COUNT");
        expect(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)), "COM");
        auto handle = LoadLibraryW(fs::absolute(argv[1]).c_str());
        expect(handle, "LoadLibrary");
        auto init = reinterpret_cast<bool (*)()>(GetProcAddress(handle, "InitDll"));
        auto shutdown = reinterpret_cast<bool (*)()>(GetProcAddress(handle, "ExitDll"));
        auto get = reinterpret_cast<GetFactoryProc>(GetProcAddress(handle, "GetPluginFactory"));
        expect(init && shutdown && get && init(), "init module");
        auto* factory = get();
        expect(factory && factory->countClasses() >= 1, "factory");
        PClassInfo info{};
        expect(factory->getClassInfo(0, &info) == kResultOk && std::string(info.name) == "Fauna", "identity");
        std::vector<fs::path> patches;
        for (const auto& item : fs::directory_iterator(argv[2]))
            if (item.path().extension() == ".fauna")
                patches.push_back(item.path());
        std::sort(patches.begin(), patches.end());
        expect(!patches.empty() && int(patches.size()) == std::stoi(argv[3]), "bank length");
        for (const auto& patch : patches)
        {
            std::cout << patch.filename().string() << std::endl;
            render(*factory, info.cid, patch);
        }
        factory->release();
        expect(shutdown(), "shutdown");
        FreeLibrary(handle);
        CoUninitialize();
        std::cout << "Passed " << patches.size() << " Windows VST3 state and audio checks." << std::endl;
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Failed " << e.what() << std::endl;
        return 1;
    }
}
