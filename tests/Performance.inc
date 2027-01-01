// Optional offline example. Capture the actual editor on the same clock as
// the PCM output, with pointer events for camera motion. No audio hardware.
static void renderPerformance(fauna::Instrument& s, AudioProcessorEditor& ed, const File& dir)
{
    check(dir.createDirectory().wasOk(), "capture folder");
    FileOutputStream video(dir.getChildFile("frames.rgb")), sound(dir.getChildFile("audio.f32"));
    for (auto* stream : {&video, &sound})
        check(stream->openedOk() && stream->setPosition(0) && stream->truncate().wasOk(), "capture file");
    ed.setSize(1440, 900);
    auto* tract = find(&ed, "tract");
    auto* panel = dynamic_cast<Timer*>(tract->getParentComponent());
    check(panel, "instrument clock");
    auto click = [&](String name) { dynamic_cast<Button*>(find(&ed, name))->onClick(); };
    auto mouse = [&](Point<float> delta)
    {
        Point<float> origin(24, 160);
        auto now = Time::getCurrentTime();
        return MouseEvent(Desktop::getInstance().getMainMouseSource(), origin + delta,
                          ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, tract, tract, now, origin, now, 1,
                          !delta.isOrigin());
    };
    struct Strike
    {
        int start, end, note, velocity;
    };
    const Strike score[] = {{3, 85, 50, 80},    {13, 85, 57, 78},    {23, 85, 65, 90},  {35, 85, 69, 79},
                            {102, 184, 62, 95}, {203, 290, 57, 100}, {302, 383, 62, 92}};
    AudioBuffer<float> buffer(2, 240);
    MidiBuffer midi;
    std::array<float, 480> interleaved;
    std::array<uint8, 1440 * 3> line;
    for (int frame = 0; frame < 400; ++frame)
    {
        if (frame == 100 || frame == 200 || frame == 300)
        {
            tract->mouseUp(mouse({}));
            click("resetView");
            s.setCurrentProgram(frame == 100 ? 44 : frame == 200 ? 41 : 45);
            if (frame == 100)
            {
                String problem;
                check(s.writeLine("Follow the moon", problem), "example words");
                s.set(fauna::Pace, .64f);
                s.set(fauna::Duet, 0);
            }
            if (frame == 200)
            {
                click("scene4");
                click("enlarge");
            }
            if (frame == 300)
                click("enlarge");
        }
        for (auto hit : score)
        {
            if (frame == hit.start)
                midi.addEvent(MidiMessage::noteOn(1, hit.note, (uint8)hit.velocity), 0);
            if (frame == hit.end)
                midi.addEvent(MidiMessage::noteOff(1, hit.note), 0);
        }
        for (int j = 0; j < 8; ++j)
        {
            s.processBlock(buffer, midi);
            for (int i = 0; i < 240; ++i)
                for (int channel = 0; channel < 2; ++channel)
                    interleaved[2 * i + channel] = buffer.getSample(channel, i);
            check(sound.write(interleaved.data(), sizeof(interleaved)), "capture PCM");
        }
        panel->timerCallback();
        if (frame % 100 == 0)
            tract->mouseDown(mouse({}));
        const float t = float(frame % 100) / 99.f;
        const float a = MathConstants<float>::twoPi * t;
        tract->mouseDrag(mouse({frame >= 200 && frame < 300 ? (a - std::sin(a)) / .008f : 64 * std::sin(a),
                                19 * (std::cos(a) - 1)}));
        Image picture = ed.createComponentSnapshot(ed.getLocalBounds());
        Image::BitmapData data(picture, Image::BitmapData::readOnly);
        for (int y = 0; y < 900; ++y)
        {
            for (int x = 0; x < 1440; ++x)
            {
                auto c = data.getPixelColour(x, y);
                line[x * 3] = c.getRed();
                line[x * 3 + 1] = c.getGreen();
                line[x * 3 + 2] = c.getBlue();
            }
            check(video.write(line.data(), line.size()), "capture RGB");
        }
    }
    tract->mouseUp(mouse({}));
}
