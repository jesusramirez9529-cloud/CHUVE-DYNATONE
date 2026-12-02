#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AudioChuveLogoData.h"


void ConsoleKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                               float position, float startAngle, float endAngle,
                                               juce::Slider& slider)
{
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.46f;
    const float radius = juce::jmax (8.0f, juce::jmin (width, height) * 0.31f);
    const float angle = startAngle + position * (endAngle - startAngle);
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto outer = juce::Rectangle<float> (cx - radius - 5.0f, cy - radius - 5.0f,
                                               (radius + 5.0f) * 2.0f, (radius + 5.0f) * 2.0f);
    g.setColour (juce::Colour (0xff080c10));
    g.fillEllipse (outer.translated (0.0f, 3.0f));
    g.setColour (juce::Colour (0xff53626d));
    g.drawEllipse (outer, 1.4f);
    auto face = juce::Rectangle<float> (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff52616b), cx, cy - radius,
                                             juce::Colour (0xff202a33), cx, cy + radius, false));
    g.fillEllipse (face);
    g.setColour (juce::Colour (0xff111820));
    g.drawEllipse (face.reduced (2.0f), 1.2f);

    juce::Path scaleArc;
    scaleArc.addCentredArc (cx, cy, radius + 2.5f, radius + 2.5f, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff53626d));
    g.strokePath (scaleArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path valueArc;
    valueArc.addCentredArc (cx, cy, radius + 2.5f, radius + 2.5f, 0.0f, startAngle, angle, true);
    g.setColour (accent);
    g.strokePath (valueArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float pointerRadius = radius * 0.68f;
    juce::Path pointer;
    pointer.startNewSubPath (cx + std::sin (angle) * radius * 0.28f, cy - std::cos (angle) * radius * 0.28f);
    pointer.lineTo (cx + std::sin (angle) * pointerRadius, cy - std::cos (angle) * pointerRadius);
    g.setColour (juce::Colour (0xfff4f7f9));
    g.strokePath (pointer, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.withAlpha (0.8f));
    g.fillEllipse (cx - 2.8f, cy - 2.8f, 5.6f, 5.6f);
}
void EqualizadordinamicoAudioProcessorEditor::configureSlider (juce::Slider& slider, const juce::String& suffix)
{
    slider.setLookAndFeel (&consoleKnobLookAndFeel);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 17);
    slider.setTextValueSuffix (suffix);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff28c3cf));
    slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xfff3f6f8));
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xfff3f6f8));
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff202d38));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff40515e));
}

EqualizadordinamicoAudioProcessorEditor::EqualizadordinamicoAudioProcessorEditor (EqualizadordinamicoAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (1280.0 / 760.0);
    setResizeLimits (800, 475, 1280, 760);
    setSize (960, 570);
    brandLogo.setImage (juce::ImageCache::getFromMemory (AudioChuveLogoData::data, (int) sizeof (AudioChuveLogoData::data)));
    brandLogo.setImagePlacement (juce::RectanglePlacement::centred);
    addAndMakeVisible (brandLogo);
    title.setText ("CHUVE DYNATONE  |  DYNAMIC EQ + COLOR", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colour (0xfff3f6f8));
    addAndMakeVisible (title);
    selectedBandTitle.setFont (juce::Font (juce::FontOptions (18.0f, juce::Font::bold)));
    selectedBandTitle.setColour (juce::Label::textColourId, juce::Colour (0xfff3f6f8));
    selectedBandTitle.setText ("LOW  |  BAND CONTROLS", juce::dontSendNotification);
    addAndMakeVisible (selectedBandTitle);

    const juce::StringArray bandNames { "LOW", "LOW MID", "MID", "HIGH MID", "PRESENCE", "AIR" };
    const std::array<juce::String, 7> controlNames { "Freq", "Gain", "Q", "Threshold", "Range", "Attack", "Release" };
    const std::array<juce::String, 7> controlSuffix { " Hz", " dB", "", " dB", " dB", " ms", " ms" };

    for (int band = 0; band < EqualizadordinamicoAudioProcessor::bandCount; ++band)
    {
        bandOn[(size_t) band].setButtonText ("On");
        bandOn[(size_t) band].setColour (juce::ToggleButton::textColourId, juce::Colour (0xff28c3cf));
        bandOn[(size_t) band].setTooltip ("Enable or bypass this EQ band");
        addAndMakeVisible (bandOn[(size_t) band]);
        const auto id = juce::String ("band") + juce::String (band + 1);
        buttonAttachments.push_back (std::make_unique<ButtonAttachment> (audioProcessor.parameters, id + "On", bandOn[(size_t) band]));

        bandSelect[(size_t) band].setButtonText (juce::String (band + 1) + "  " + bandNames[band]);
        bandSelect[(size_t) band].setClickingTogglesState (true);
        bandSelect[(size_t) band].setRadioGroupId (1);
        bandSelect[(size_t) band].setToggleState (band == selectedBand, juce::dontSendNotification);
        bandSelect[(size_t) band].setColour (juce::ToggleButton::textColourId, juce::Colour (0xfff3f6f8));
        bandSelect[(size_t) band].setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff28c3cf));
        bandSelect[(size_t) band].onClick = [this, bandNames, band]
        {
            selectedBand = band;
            selectedBandTitle.setText (bandNames[band] + "  |  BAND CONTROLS", juce::dontSendNotification);
            for (int i = 0; i < EqualizadordinamicoAudioProcessor::bandCount; ++i)
            {
                const bool visible = i == selectedBand;
                filterType[(size_t) i].setVisible (visible);
                filterTypeLabel[(size_t) i].setVisible (visible);
                for (auto* slider : { &frequency[(size_t) i], &gain[(size_t) i], &q[(size_t) i],
                                      &threshold[(size_t) i], &range[(size_t) i], &attack[(size_t) i], &release[(size_t) i] })
                    slider->setVisible (visible);
                for (auto& label : controlLabels[(size_t) i])
                    label.setVisible (visible);
            }
            resized();
            repaint();
        };
        addAndMakeVisible (bandSelect[(size_t) band]);
        filterType[(size_t) band].addItemList ({ "Bell", "Low Shelf", "High Shelf", "High Pass", "Low Pass", "Band Pass", "Notch" }, 1);
        addAndMakeVisible (filterType[(size_t) band]);
        filterTypeLabel[(size_t) band].setText ("FILTER TYPE", juce::dontSendNotification);
        filterTypeLabel[(size_t) band].setJustificationType (juce::Justification::centredRight);
        filterTypeLabel[(size_t) band].setColour (juce::Label::textColourId, juce::Colour (0xffb7c4cc));
        addAndMakeVisible (filterTypeLabel[(size_t) band]);
        filterAttachments.push_back (std::make_unique<ComboAttachment> (audioProcessor.parameters,
            id + "Type", filterType[(size_t) band]));

        std::array<juce::Slider*, 7> sliders { &frequency[(size_t) band], &gain[(size_t) band], &q[(size_t) band],
            &threshold[(size_t) band], &range[(size_t) band], &attack[(size_t) band], &release[(size_t) band] };
        for (int control = 0; control < (int) sliders.size(); ++control)
        {
            configureSlider (*sliders[(size_t) control], controlSuffix[(size_t) control]);
            addAndMakeVisible (*sliders[(size_t) control]);
            auto& label = controlLabels[(size_t) band][(size_t) control];
            label.setText (controlNames[(size_t) control], juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setColour (juce::Label::textColourId, juce::Colour (0xffb7c4cc));
            addAndMakeVisible (label);
            sliderAttachments.push_back (std::make_unique<SliderAttachment> (
                audioProcessor.parameters, id + controlNames[(size_t) control], *sliders[(size_t) control]));
        }
    }

    saturationMode.addItemList ({ "Off", "Tube", "Transistor", "Digital" }, 1);
    addAndMakeVisible (saturationMode);
    modeAttachment = std::make_unique<ComboAttachment> (audioProcessor.parameters, "satMode", saturationMode);
    configureSlider (drive, " dB"); configureSlider (mix, " %"); configureSlider (output, " dB");
    addAndMakeVisible (drive); addAndMakeVisible (mix); addAndMakeVisible (output);
    sliderAttachments.push_back (std::make_unique<SliderAttachment> (audioProcessor.parameters, "satDrive", drive));
    sliderAttachments.push_back (std::make_unique<SliderAttachment> (audioProcessor.parameters, "satMix", mix));
    sliderAttachments.push_back (std::make_unique<SliderAttachment> (audioProcessor.parameters, "output", output));

    modeLabel.setText ("SATURATION", juce::dontSendNotification);
    driveLabel.setText ("Drive", juce::dontSendNotification);
    mixLabel.setText ("Mix", juce::dontSendNotification);
    outputLabel.setText ("Output", juce::dontSendNotification);
    for (auto* label : { &modeLabel, &driveLabel, &mixLabel, &outputLabel })
    {
        label->setJustificationType (juce::Justification::centred);
        label->setColour (juce::Label::textColourId, juce::Colour (0xfff3f6f8));
        addAndMakeVisible (*label);
    }
    startTimerHz (24);
}

void EqualizadordinamicoAudioProcessorEditor::paint (juce::Graphics& g)
{
    constexpr float designWidth = 1280.0f;
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / designWidth, (float) getHeight() / 760.0f));
    g.fillAll (juce::Colour (0xff111820));
    auto graph = juce::Rectangle<float> (58.0f, 54.0f, designWidth - 82.0f, 224.0f);
    g.setColour (juce::Colour (0xff1a2530));
    g.fillRoundedRectangle (graph, 14.0f);

    g.setColour (juce::Colour (0xff344552));
    constexpr std::array<float, 11> ticks { 20.0f, 40.0f, 80.0f, 160.0f, 320.0f, 640.0f,
                                             1280.0f, 2560.0f, 5120.0f, 10240.0f, 20000.0f };
    for (auto frequencyHz : ticks)
    {
        const auto proportion = std::log (frequencyHz / 20.0f) / std::log (1000.0f);
        const auto x = graph.getX() + proportion * graph.getWidth();
        g.drawVerticalLine ((int) x, graph.getY(), graph.getBottom());
    }
    for (int db = -18; db <= 18; db += 6)
    {
        const auto y = graph.getCentreY() - (float) db / 36.0f * graph.getHeight();
        g.setColour (db == 0 ? juce::Colour (0xff8599a6) : juce::Colour (0xff344552));
        g.drawHorizontalLine ((int) y, graph.getX(), graph.getRight());
        g.setColour (juce::Colour (0xffb7c4cc));
        g.drawText (juce::String (db) + " dB", 4, (int) y - 7, 50, 14, juce::Justification::right);
    }

    const auto spectrumAt = [this] (float position)
    {
        const float sample = juce::jlimit (0.0f, (float) spectrum.size() - 1.0f, position * ((float) spectrum.size() - 1.0f));
        const int i1 = (int) sample, i0 = juce::jmax (0, i1 - 1), i2 = juce::jmin ((int) spectrum.size() - 1, i1 + 1), i3 = juce::jmin ((int) spectrum.size() - 1, i1 + 2);
        const float t = sample - (float) i1, p0 = spectrum[(size_t) i0], p1 = spectrum[(size_t) i1], p2 = spectrum[(size_t) i2], p3 = spectrum[(size_t) i3];
        const float value = 0.5f * ((2.0f * p1) + (-p0 + p2) * t + (2.0f*p0 - 5.0f*p1 + 4.0f*p2 - p3) * t*t + (-p0 + 3.0f*p1 - 3.0f*p2 + p3) * t*t*t);
        return juce::jlimit (0.0f, 1.0f, value);
    };
    juce::Path rtaLine, rtaArea;
    constexpr int rtaPoints = 768;
    rtaArea.startNewSubPath (graph.getX(), graph.getBottom());
    for (int i = 0; i < rtaPoints; ++i)
    {
        const float proportion = (float) i / (float) (rtaPoints - 1);
        const float px = graph.getX() + proportion * graph.getWidth();
        const float py = graph.getBottom() - spectrumAt (proportion) * graph.getHeight();
        if (i == 0) rtaLine.startNewSubPath (px, py); else rtaLine.lineTo (px, py);
        rtaArea.lineTo (px, py);
    }
    rtaArea.lineTo (graph.getRight(), graph.getBottom());
    rtaArea.closeSubPath();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x7036c6d2), graph.getX(), graph.getY(),
                                             juce::Colour (0x0836c6d2), graph.getX(), graph.getBottom(), false));
    g.fillPath (rtaArea);
    g.setColour (juce::Colour (0x7036c6d2));
    g.strokePath (rtaLine, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff62e1e6));
    g.strokePath (rtaLine, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xffb7c4cc));
    g.setFont (12.0f);
    for (int i = 0; i < (int) ticks.size(); ++i)
    {
        const auto proportion = std::log (ticks[(size_t) i] / 20.0f) / std::log (1000.0f);
        const auto x = (int) (graph.getX() + proportion * graph.getWidth());
        auto label = ticks[(size_t) i] >= 1000.0f
            ? juce::String (ticks[(size_t) i] / 1000.0f, 0) + "k"
            : juce::String ((int) ticks[(size_t) i]);
        g.drawText (label, x - 20, 281, 42, 15, juce::Justification::centred);
    }

    const std::array<juce::Colour, 6> bandColours { juce::Colour (0xff28c3cf), juce::Colour (0xffd06a32),
        juce::Colour (0xff7257a8), juce::Colour (0xff316db5), juce::Colour (0xffbb4b73), juce::Colour (0xff57884d) };

    for (int band = 0; band < EqualizadordinamicoAudioProcessor::bandCount; ++band)
    {
        juce::Path bandCurve;
        constexpr int responsePoints = 256;
        for (int point = 0; point < responsePoints; ++point)
        {
            const auto proportion = (float) point / (float) (responsePoints - 1);
            const auto frequencyHz = 20.0f * std::pow (1000.0f, proportion);
            const auto responseDb = audioProcessor.getBandResponseAtFrequency (band, frequencyHz);
            const auto x = graph.getX() + proportion * graph.getWidth();
            const auto y = graph.getCentreY() - responseDb / 36.0f * graph.getHeight();
            if (point == 0) bandCurve.startNewSubPath (x, y); else bandCurve.lineTo (x, y);
        }
        g.setColour (bandColours[(size_t) band].withAlpha (band == selectedBand ? 0.95f : 0.55f));
        g.strokePath (bandCurve, juce::PathStrokeType (band == selectedBand ? 2.4f : 1.3f));
    }

    juce::Path combinedCurve;
    constexpr int combinedPoints = 256;
    for (int point = 0; point < combinedPoints; ++point)
    {
        const auto proportion = (float) point / (float) (combinedPoints - 1);
        const auto frequencyHz = 20.0f * std::pow (1000.0f, proportion);
        const auto responseDb = audioProcessor.getCombinedResponseAtFrequency (frequencyHz);
        const auto x = graph.getX() + proportion * graph.getWidth();
        const auto y = graph.getCentreY() - responseDb / 36.0f * graph.getHeight();
        if (point == 0) combinedCurve.startNewSubPath (x, y); else combinedCurve.lineTo (x, y);
    }
    g.setColour (juce::Colour (0xfff3f6f8));
    g.strokePath (combinedCurve, juce::PathStrokeType (2.6f));
    g.setFont (12.0f);
    g.drawText ("RTA", (int) graph.getRight() - 126, 36, 36, 16, juce::Justification::right);
    g.setColour (juce::Colour (0xfff3f6f8));
    g.drawText ("EQ RESPONSE", (int) graph.getRight() - 84, 36, 84, 16, juce::Justification::right);

    for (int band = 0; band < EqualizadordinamicoAudioProcessor::bandCount; ++band)
    {
        const auto id = juce::String ("band") + juce::String (band + 1);
        const auto* f = audioProcessor.parameters.getRawParameterValue (id + "Freq");
        const auto* db = audioProcessor.parameters.getRawParameterValue (id + "Gain");
        if (f == nullptr || db == nullptr)
            continue;
        const auto hz = juce::jlimit (20.0f, 20000.0f, f->load());
        const auto x = graph.getX() + std::log (hz / 20.0f) / std::log (1000.0f) * graph.getWidth();
        const auto y = graph.getCentreY() - audioProcessor.getBandResponseAtFrequency (band, hz) / 36.0f * graph.getHeight();
        g.setColour (bandColours[(size_t) band]);
        g.fillEllipse (x - 7.0f, y - 7.0f, 14.0f, 14.0f);
        g.setColour (juce::Colours::white);
        g.drawEllipse (x - 7.0f, y - 7.0f, 14.0f, 14.0f, 2.0f);
    }

    g.setColour (juce::Colour (0xff1a2530));
    g.fillRoundedRectangle (22.0f, 345.0f, designWidth - 44.0f, 213.0f, 12.0f);
    const auto selectedId = juce::String ("band") + juce::String (selectedBand + 1);
    const float inputDb = audioProcessor.getBandInputLevelDb (selectedBand);
    const auto* thresholdParameter = audioProcessor.parameters.getRawParameterValue (selectedId + "Threshold");
    const float thresholdDb = thresholdParameter != nullptr ? thresholdParameter->load() : -24.0f;
    constexpr float meterX = 564.0f, meterY = 523.0f, meterW = 166.0f, meterH = 12.0f;
    g.setFont (10.0f);
    g.setColour (juce::Colour (0xffdce6eb));
    g.drawText ("IN  " + juce::String (inputDb, 1) + " dB", (int) meterX, (int) meterY, 82, 16, juce::Justification::left);
    g.setColour (juce::Colour (0xffffb257));
    g.drawText ("THR  " + juce::String (thresholdDb, 1) + " dB", (int) meterX + 82, (int) meterY, 84, 16, juce::Justification::right);
    const juce::Rectangle<float> meter (meterX, meterY + 18.0f, meterW, meterH);
    g.setColour (juce::Colour (0xff10171e));
    g.fillRoundedRectangle (meter, 3.0f);
    const float inputPosition = juce::jlimit (0.0f, 1.0f, (inputDb + 60.0f) / 60.0f);
    const float thresholdPosition = juce::jlimit (0.0f, 1.0f, (thresholdDb + 60.0f) / 60.0f);
    const auto meterColour = inputDb >= thresholdDb ? juce::Colour (0xffffa347) : juce::Colour (0xff45d6b0);
    g.setColour (meterColour);
    g.fillRoundedRectangle (meter.withWidth (meterW * inputPosition), 3.0f);
    const float thresholdX = meter.getX() + meterW * thresholdPosition;
    g.setColour (juce::Colour (0xffffd08a));
    g.drawLine (thresholdX, meter.getY() - 3.0f, thresholdX, meter.getBottom() + 3.0f, 2.0f);
    g.setColour (bandColours[(size_t) selectedBand].withAlpha (0.2f));
    g.fillRoundedRectangle (22.0f, 345.0f, 7.0f, 213.0f, 3.0f);

    g.setColour (juce::Colour (0xff1a2530));
    g.fillRoundedRectangle (22.0f, 566.0f, designWidth - 44.0f, 172.0f, 12.0f);
    g.setColour (juce::Colour (0xffb7c4cc));
    g.setFont (11.0f);
    g.drawText ("Tube and Transistor are original saturation curves, not circuit emulations.",
                660, 716, (int) designWidth - 690, 16, juce::Justification::right);
}

void EqualizadordinamicoAudioProcessorEditor::resized()
{
    const float sx = (float) getWidth() / 1280.0f, sy = (float) getHeight() / 760.0f;
    const auto place = [sx, sy] (juce::Component& c, int x, int y, int w, int h)
    { c.setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy), juce::roundToInt (w * sx), juce::roundToInt (h * sy)); };
    place (brandLogo, 22, 8, 50, 50);
    place (title, 82, 12, 800, 38);
    constexpr int controlWidth = 166;
    place (selectedBandTitle, 40, 353, 510, 30);
    for (int band = 0; band < EqualizadordinamicoAudioProcessor::bandCount; ++band)
    {
        const int selectorX = 10 + band * 210;
        place (bandSelect[(size_t) band], selectorX, 307, 148, 32);
        place (bandOn[(size_t) band], selectorX + 150, 307, 52, 32);
        place (filterTypeLabel[(size_t) band], 650, 353, 110, 30);
        place (filterType[(size_t) band], 766, 351, 250, 34);
        const bool visible = band == selectedBand;
        filterType[(size_t) band].setVisible (visible); filterTypeLabel[(size_t) band].setVisible (visible);
        std::array<juce::Slider*, 7> sliders { &frequency[(size_t) band], &gain[(size_t) band], &q[(size_t) band], &threshold[(size_t) band], &range[(size_t) band], &attack[(size_t) band], &release[(size_t) band] };
        for (int control = 0; control < (int) sliders.size(); ++control)
        {
            const int x = 36 + control * 176;
            place (controlLabels[(size_t) band][(size_t) control], x, 391, controlWidth, 18);
            place (*sliders[(size_t) control], x, 409, controlWidth, control == 3 ? 110 : 138);
            sliders[(size_t) control]->setVisible (visible); controlLabels[(size_t) band][(size_t) control].setVisible (visible);
        }
    }
    place (modeLabel, 42, 579, 200, 20); place (saturationMode, 42, 604, 205, 34);
    place (driveLabel, 292, 579, 110, 20); place (drive, 292, 598, 110, 130);
    place (mixLabel, 434, 579, 110, 20); place (mix, 434, 598, 110, 130);
    place (outputLabel, 576, 579, 110, 20); place (output, 576, 598, 110, 130);
}

void EqualizadordinamicoAudioProcessorEditor::selectBand (int band)
{
    selectedBand = juce::jlimit (0, EqualizadordinamicoAudioProcessor::bandCount - 1, band);
    bandSelect[(size_t) selectedBand].setToggleState (true, juce::dontSendNotification);
    const juce::StringArray names { "LOW", "LOW MID", "MID", "HIGH MID", "PRESENCE", "AIR" };
    selectedBandTitle.setText (names[selectedBand] + "  |  BAND CONTROLS", juce::dontSendNotification);
    resized(); repaint();
}

void EqualizadordinamicoAudioProcessorEditor::setParameterFromGraph (const juce::String& id, float value)
{
    if (auto* parameter = audioProcessor.parameters.getParameter (id))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        parameter->endChangeGesture();
    }
}

void EqualizadordinamicoAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    const float sx = (float) getWidth() / 1280.0f, sy = (float) getHeight() / 760.0f;
    const float x = event.position.x / sx, y = event.position.y / sy;
    const juce::Rectangle<float> graph (58.0f, 54.0f, 1198.0f, 224.0f);
    if (! graph.contains (x, y)) return;
    float nearest = 20.0f; draggedBand = -1;
    for (int band = 0; band < EqualizadordinamicoAudioProcessor::bandCount; ++band)
    {
        const auto id = juce::String ("band") + juce::String (band + 1);
        const auto* f = audioProcessor.parameters.getRawParameterValue (id + "Freq");
        if (f == nullptr) continue;
        const float proportion = std::log (f->load() / 20.0f) / std::log (1000.0f);
        const float nodeX = graph.getX() + proportion * graph.getWidth();
        const float nodeY = graph.getCentreY() - audioProcessor.getBandResponseAtFrequency (band, f->load()) / 36.0f * graph.getHeight();
        const float distance = std::hypot (x - nodeX, y - nodeY);
        if (distance < nearest) { nearest = distance; draggedBand = band; }
    }
    if (draggedBand >= 0) selectBand (draggedBand);
}

void EqualizadordinamicoAudioProcessorEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (draggedBand < 0) return;
    const float sx = (float) getWidth() / 1280.0f, sy = (float) getHeight() / 760.0f;
    const float x = juce::jlimit (58.0f, 1256.0f, event.position.x / sx);
    const float y = juce::jlimit (54.0f, 278.0f, event.position.y / sy);
    const auto id = juce::String ("band") + juce::String (draggedBand + 1);
    const float proportion = (x - 58.0f) / 1198.0f;
    setParameterFromGraph (id + "Freq", 20.0f * std::pow (1000.0f, proportion));
    setParameterFromGraph (id + "Gain", juce::jlimit (-18.0f, 18.0f, (166.0f - y) / 224.0f * 36.0f));
    repaint (juce::Rectangle<int> (juce::roundToInt (58 * sx), juce::roundToInt (54 * sy), juce::roundToInt (1198 * sx), juce::roundToInt (224 * sy)));
}

void EqualizadordinamicoAudioProcessorEditor::mouseUp (const juce::MouseEvent&) { draggedBand = -1; }
void EqualizadordinamicoAudioProcessorEditor::timerCallback()
{
    audioProcessor.copySpectrumTo (spectrum);
    repaint();
}
