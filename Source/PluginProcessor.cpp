#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
float parameterValue (const juce::AudioProcessorValueTreeState& state, const juce::String& id) noexcept
{
    if (auto* value = state.getRawParameterValue (id))
        return value->load (std::memory_order_relaxed);
    return 0.0f;
}

void makeBandPass (float frequency, float q, double sampleRate, float& b0, float& b1,
                   float& b2, float& a1, float& a2) noexcept
{
    const auto omega = juce::MathConstants<float>::twoPi * frequency / (float) sampleRate;
    const auto alpha = std::sin (omega) / (2.0f * q);
    const auto a0 = 1.0f + alpha;
    b0 = alpha / a0;
    b1 = 0.0f;
    b2 = -alpha / a0;
    a1 = -2.0f * std::cos (omega) / a0;
    a2 = (1.0f - alpha) / a0;
}

void makePeak (float frequency, float q, float gainDb, double sampleRate,
               float& b0, float& b1, float& b2, float& a1, float& a2) noexcept
{
    const auto omega = juce::MathConstants<float>::twoPi * frequency / (float) sampleRate;
    const auto cosine = std::cos (omega);
    const auto alpha = std::sin (omega) / (2.0f * q);
    const auto a = std::pow (10.0f, gainDb / 40.0f);
    const auto a0 = 1.0f + alpha / a;
    b0 = (1.0f + alpha * a) / a0;
    b1 = (-2.0f * cosine) / a0;
    b2 = (1.0f - alpha * a) / a0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha / a) / a0;
}

void makeFilter (int type, float frequency, float q, float gainDb, double sampleRate,
                 float& b0, float& b1, float& b2, float& a1, float& a2) noexcept
{
    const auto omega = juce::MathConstants<float>::twoPi * frequency / (float) sampleRate;
    const auto cosine = std::cos (omega);
    const auto sine = std::sin (omega);
    const auto alpha = sine / (2.0f * q);

    switch (type)
    {
        case 1: // Low shelf
        case 2: // High shelf
        {
            const auto a = std::pow (10.0f, gainDb / 40.0f);
            const auto rootA = std::sqrt (a);
            const auto shelfAlpha = sine * 0.5f * std::sqrt (2.0f);
            const auto beta = 2.0f * rootA * shelfAlpha;
            const auto a0 = (a + 1.0f) + (a - 1.0f) * cosine + beta;
            if (type == 1)
            {
                b0 = a * ((a + 1.0f) - (a - 1.0f) * cosine + beta) / a0;
                b1 = 2.0f * a * ((a - 1.0f) - (a + 1.0f) * cosine) / a0;
                b2 = a * ((a + 1.0f) - (a - 1.0f) * cosine - beta) / a0;
                a1 = -2.0f * ((a - 1.0f) + (a + 1.0f) * cosine) / a0;
                a2 = ((a + 1.0f) + (a - 1.0f) * cosine - beta) / a0;
            }
            else
            {
                b0 = a * ((a + 1.0f) + (a - 1.0f) * cosine + beta) / a0;
                b1 = -2.0f * a * ((a - 1.0f) + (a + 1.0f) * cosine) / a0;
                b2 = a * ((a + 1.0f) + (a - 1.0f) * cosine - beta) / a0;
                a1 = 2.0f * ((a - 1.0f) - (a + 1.0f) * cosine) / a0;
                a2 = ((a + 1.0f) - (a - 1.0f) * cosine - beta) / a0;
            }
            break;
        }
        case 3: // High pass
        case 4: // Low pass
        {
            const auto a0 = 1.0f + alpha;
            if (type == 3)
            {
                b0 = (1.0f + cosine) * 0.5f / a0;
                b1 = -(1.0f + cosine) / a0;
                b2 = b0;
            }
            else
            {
                b0 = (1.0f - cosine) * 0.5f / a0;
                b1 = (1.0f - cosine) / a0;
                b2 = b0;
            }
            a1 = -2.0f * cosine / a0;
            a2 = (1.0f - alpha) / a0;
            break;
        }
        case 5: // Band pass
            makeBandPass (frequency, q, sampleRate, b0, b1, b2, a1, a2);
            break;
        case 6: // Notch
        {
            const auto a0 = 1.0f + alpha;
            b0 = 1.0f / a0;
            b1 = -2.0f * cosine / a0;
            b2 = b0;
            a1 = b1;
            a2 = (1.0f - alpha) / a0;
            break;
        }
        case 0:
        default:
            makePeak (frequency, q, gainDb, sampleRate, b0, b1, b2, a1, a2);
            break;
    }
}
}

float EqualizadordinamicoAudioProcessor::Biquad::process (float x) noexcept
{
    const auto y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y;
    return y;
}

juce::String EqualizadordinamicoAudioProcessor::bandId (int band, const juce::String& suffix)
{
    return "band" + juce::String (band + 1) + suffix;
}

float EqualizadordinamicoAudioProcessor::getValue (const juce::String& id) const noexcept
{
    return parameterValue (parameters, id);
}

float EqualizadordinamicoAudioProcessor::getBandInputLevelDb (int band) const noexcept
{
    if (band < 0 || band >= bandCount) return -90.0f;
    return bandInputLevelDb[(size_t) band].load (std::memory_order_relaxed);
}

float EqualizadordinamicoAudioProcessor::getBandResponseAtFrequency (int band, float frequencyHz) const noexcept
{
    if (band < 0 || band >= bandCount || getValue (bandId (band, "On")) < 0.5f)
        return 0.0f;

    const auto frequency = juce::jlimit (20.0f, (float) (sampleRateHz * 0.48), frequencyHz);
    const auto centre = juce::jlimit (20.0f, (float) (sampleRateHz * 0.48), getValue (bandId (band, "Freq")));
    const auto q = juce::jlimit (0.2f, 8.0f, getValue (bandId (band, "Q")));
    const auto type = (int) getValue (bandId (band, "Type"));
    const auto gain = 0.5f * (currentBandGain[0][(size_t) band].load (std::memory_order_relaxed) + currentBandGain[1][(size_t) band].load (std::memory_order_relaxed));
    float b0, b1, b2, a1, a2;
    makeFilter (type, centre, q, gain, sampleRateHz, b0, b1, b2, a1, a2);

    const auto omega = juce::MathConstants<float>::twoPi * frequency / (float) sampleRateHz;
    const std::complex<float> z1 (std::cos (omega), -std::sin (omega));
    const auto z2 = z1 * z1;
    const auto numerator = b0 + b1 * z1 + b2 * z2;
    const auto denominator = 1.0f + a1 * z1 + a2 * z2;
    const auto magnitude = std::abs (numerator / denominator);
    return juce::jlimit (-60.0f, 24.0f, juce::Decibels::gainToDecibels (magnitude, -60.0f));
}

float EqualizadordinamicoAudioProcessor::getCombinedResponseAtFrequency (float frequencyHz) const noexcept
{
    auto responseDb = 0.0f;
    for (int band = 0; band < bandCount; ++band)
        responseDb += getBandResponseAtFrequency (band, frequencyHz);
    return juce::jlimit (-60.0f, 24.0f, responseDb);
}

EqualizadordinamicoAudioProcessor::EqualizadordinamicoAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (auto& value : spectrum)
        value.store (0.0f, std::memory_order_relaxed);
}

juce::AudioProcessorValueTreeState::ParameterLayout EqualizadordinamicoAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    const StringArray names { "Low", "Low Mid", "Mid", "High Mid", "Presence", "Air" };
    const std::array<float, bandCount> defaults { 80.0f, 250.0f, 800.0f, 2200.0f, 6000.0f, 12000.0f };

    for (int i = 0; i < bandCount; ++i)
    {
        layout.add (std::make_unique<AudioParameterBool> (bandId (i, "On"), names[i] + " On", true));
        layout.add (std::make_unique<AudioParameterChoice> (bandId (i, "Type"), names[i] + " Filter Type",
            StringArray { "Bell", "Low Shelf", "High Shelf", "High Pass", "Low Pass", "Band Pass", "Notch" }, 0));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Freq"), names[i] + " Frequency",
            NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.35f), defaults[(size_t) i], "Hz"));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Gain"), names[i] + " Gain",
            NormalisableRange<float> (-18.0f, 18.0f, 0.01f), 0.0f, "dB"));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Q"), names[i] + " Q",
            NormalisableRange<float> (0.2f, 8.0f, 0.01f, 0.5f), 1.0f));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Threshold"), names[i] + " Threshold",
            NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -24.0f, "dB"));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Range"), names[i] + " Dynamic Range",
            NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, "dB"));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Attack"), names[i] + " Attack",
            NormalisableRange<float> (1.0f, 200.0f, 0.1f, 0.5f), 15.0f, "ms"));
        layout.add (std::make_unique<AudioParameterFloat> (bandId (i, "Release"), names[i] + " Release",
            NormalisableRange<float> (10.0f, 1000.0f, 0.1f, 0.5f), 120.0f, "ms"));
    }

    layout.add (std::make_unique<AudioParameterChoice> ("satMode", "Saturation Mode",
        StringArray { "Off", "Tube", "Transistor", "Digital" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> ("satDrive", "Saturation Drive",
        NormalisableRange<float> (0.0f, 24.0f, 0.01f), 0.0f, "dB"));
    layout.add (std::make_unique<AudioParameterFloat> ("satMix", "Saturation Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, "%"));
    layout.add (std::make_unique<AudioParameterFloat> ("output", "Output",
        NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f, "dB"));
    return layout;
}

bool EqualizadordinamicoAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool EqualizadordinamicoAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool EqualizadordinamicoAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

void EqualizadordinamicoAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sampleRateHz = sampleRate;
    for (auto& channel : eqFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : detectorFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : envelopes)
        channel.fill (0.0f);
    previousInput.fill (0.0f);
    previousOutput.fill (0.0f);
    saturationLowState.fill (0.0f);
    fftWritePosition = 0;
    fftData.fill ({ 0.0f, 0.0f });
    updateCoefficients();
}

void EqualizadordinamicoAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool EqualizadordinamicoAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;
    return output == layouts.getMainInputChannelSet();
}
#endif

void EqualizadordinamicoAudioProcessor::updateCoefficients()
{
    const auto maxFrequency = (float) (sampleRateHz * 0.48);
    for (int band = 0; band < bandCount; ++band)
    {
        const auto frequency = juce::jlimit (20.0f, maxFrequency, getValue (bandId (band, "Freq")));
        const auto q = juce::jlimit (0.2f, 8.0f, getValue (bandId (band, "Q")));
        float detectorLevelDb = -90.0f;
        for (int channel = 0; channel < 2; ++channel)
        {
            auto& detector = detectorFilters[(size_t) channel][(size_t) band];
            makeBandPass (frequency, q, sampleRateHz, detector.b0, detector.b1, detector.b2, detector.a1, detector.a2);

            const auto envDb = juce::Decibels::gainToDecibels (envelopes[(size_t) channel][(size_t) band], -100.0f);
            detectorLevelDb = juce::jmax (detectorLevelDb, envDb);
            const auto threshold = getValue (bandId (band, "Threshold"));
            const auto activity = juce::jlimit (0.0f, 1.0f, (envDb - threshold) / 18.0f);
            const auto dynamicDb = juce::jlimit (-24.0f, 24.0f,
                getValue (bandId (band, "Gain")) + getValue (bandId (band, "Range")) * activity);
            currentBandGain[(size_t) channel][(size_t) band].store (dynamicDb, std::memory_order_relaxed);
            auto& eq = eqFilters[(size_t) channel][(size_t) band];
            const auto type = (int) getValue (bandId (band, "Type"));
            makeFilter (type, frequency, q, dynamicDb, sampleRateHz,
                        eq.b0, eq.b1, eq.b2, eq.a1, eq.a2);
        }
        bandInputLevelDb[(size_t) band].store (detectorLevelDb, std::memory_order_relaxed);
    }
}

float EqualizadordinamicoAudioProcessor::saturate (float input, int mode, float drive) const noexcept
{
    const auto driven = input * juce::Decibels::decibelsToGain (drive);
    switch (mode)
    {
        case 1: // Smooth, mostly even harmonic curve.
            return std::tanh (driven);
        case 2: // Transistor-like asymmetric soft clipping with even harmonics.
        {
            const auto x = driven * 2.0f;
            return std::tanh (x + 0.22f * x * x) * 0.5f;
        }
        case 3: // Deliberate hard clipping and coarse quantisation for a digital edge.
        {
            constexpr float clip = 0.70f;
            constexpr float steps = 31.0f;
            const auto clipped = juce::jlimit (-clip, clip, driven * 3.0f);
            return std::round (clipped * steps) / steps / 3.0f;
        }
        default:
            return input;
    }
}

void EqualizadordinamicoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;
    const auto inputChannels = getTotalNumInputChannels();
    const auto channels = juce::jmin (2, inputChannels);
    for (auto channel = inputChannels; channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    updateCoefficients();
    const auto mode = (int) getValue ("satMode");
    const auto drive = getValue ("satDrive");
    const auto mix = getValue ("satMix") * 0.01f;
    const auto outputGain = juce::Decibels::decibelsToGain (getValue ("output"));
    const auto saturationSplitCoefficient = std::exp (-juce::MathConstants<double>::twoPi * 3500.0 / sampleRateHz);
    const auto highBandDriveCompensation = juce::Decibels::decibelsToGain (6.0f);
    std::array<float, bandCount> attacks {}, releases {};
    std::array<bool, bandCount> enabled {};
    for (int band = 0; band < bandCount; ++band)
    {
        attacks[(size_t) band] = getValue (bandId (band, "Attack"));
        releases[(size_t) band] = getValue (bandId (band, "Release"));
        enabled[(size_t) band] = getValue (bandId (band, "On")) >= 0.5f;
    }

    for (int sampleIndex = 0; sampleIndex < buffer.getNumSamples(); ++sampleIndex)
    {
        float analyzerSample = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* data = buffer.getWritePointer (channel);
            const auto dryInput = data[sampleIndex];
            auto processed = dryInput;
            for (int band = 0; band < bandCount; ++band)
            {
                const auto detector = detectorFilters[(size_t) channel][(size_t) band].process (dryInput);
                const auto level = std::abs (detector);
                auto& envelope = envelopes[(size_t) channel][(size_t) band];
                const auto attack = attacks[(size_t) band];
                const auto release = releases[(size_t) band];
                const auto timeMs = level > envelope ? attack : release;
                const auto coefficient = std::exp (-1.0f / (0.001f * timeMs * (float) sampleRateHz));
                envelope = coefficient * envelope + (1.0f - coefficient) * level;

                if (enabled[(size_t) band])
                    processed = eqFilters[(size_t) channel][(size_t) band].process (processed);
            }

            auto& saturationLow = saturationLowState[(size_t) channel];
            saturationLow += (1.0f - (float) saturationSplitCoefficient) * (processed - saturationLow);
            const auto saturationHigh = processed - saturationLow;
            const auto fullBandShaped = saturate (processed, mode, drive);
            const auto highBandShaped = saturate (saturationHigh, mode, drive + 6.0f) / highBandDriveCompensation;
            const auto shaped = fullBandShaped + 0.35f * (highBandShaped - saturationHigh);
            processed += mix * (shaped - processed);
            const auto dcBlocked = processed - previousInput[(size_t) channel]
                + 0.9995f * previousOutput[(size_t) channel];
            previousInput[(size_t) channel] = processed;
            previousOutput[(size_t) channel] = dcBlocked;
            data[sampleIndex] = dcBlocked * outputGain;
            analyzerSample += data[sampleIndex] / (float) juce::jmax (1, channels);
        }
        updateSpectrum (channels > 0 ? analyzerSample : 0.0f);
    }
}

void EqualizadordinamicoAudioProcessor::updateSpectrum (float monoSample) noexcept
{
    constexpr auto twoPi = juce::MathConstants<float>::twoPi;
    const auto position = fftWritePosition++;
    const auto window = 0.5f - 0.5f * std::cos (twoPi * (float) position / (float) (fftSize - 1));
    fftData[(size_t) position] = { monoSample * window, 0.0f };
    if (fftWritePosition < fftSize)
        return;

    // In-place radix-2 FFT.
    int j = 0;
    for (int i = 1; i < fftSize; ++i)
    {
        int bit = fftSize >> 1;
        for (; (j & bit) != 0; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap (fftData[(size_t) i], fftData[(size_t) j]);
    }
    for (int length = 2; length <= fftSize; length <<= 1)
    {
        const auto angle = -twoPi / (float) length;
        const std::complex<float> step (std::cos (angle), std::sin (angle));
        for (int start = 0; start < fftSize; start += length)
        {
            std::complex<float> twiddle (1.0f, 0.0f);
            const auto half = length >> 1;
            for (int offset = 0; offset < half; ++offset)
            {
                const auto even = fftData[(size_t) (start + offset)];
                const auto odd = fftData[(size_t) (start + offset + half)] * twiddle;
                fftData[(size_t) (start + offset)] = even + odd;
                fftData[(size_t) (start + offset + half)] = even - odd;
                twiddle *= step;
            }
        }
    }

    const auto nyquist = (float) sampleRateHz * 0.5f;
    for (int band = 0; band < spectrumSize; ++band)
    {
        const auto lowHz = 20.0f * std::pow (1000.0f, (float) band / (float) spectrumSize);
        const auto highHz = 20.0f * std::pow (1000.0f, (float) (band + 1) / (float) spectrumSize);
        const auto firstBin = juce::jlimit (1, fftSize / 2 - 1, (int) std::floor (lowHz * fftSize / (float) sampleRateHz));
        const auto lastBin = juce::jlimit (firstBin, fftSize / 2 - 1,
            (int) std::ceil (juce::jmin (highHz, nyquist) * fftSize / (float) sampleRateHz));
        float magnitude = 0.0f;
        for (int bin = firstBin; bin <= lastBin; ++bin)
            magnitude = juce::jmax (magnitude, std::abs (fftData[(size_t) bin]) * (2.0f / (float) fftSize));
        const auto db = juce::Decibels::gainToDecibels (magnitude, -90.0f);
        const auto display = juce::jlimit (0.0f, 1.0f, (db + 72.0f) / 72.0f);
        auto& smooth = smoothedSpectrum[(size_t) band];
        const auto smoothing = display > smooth ? 0.55f : 0.18f;
        smooth += smoothing * (display - smooth);
        spectrum[(size_t) band].store (smooth, std::memory_order_relaxed);
    }
    fftWritePosition = 0;
}

void EqualizadordinamicoAudioProcessor::copySpectrumTo (std::array<float, spectrumSize>& destination) const noexcept
{
    for (size_t i = 0; i < spectrum.size(); ++i)
        destination[i] = spectrum[i].load (std::memory_order_relaxed);
}

juce::AudioProcessorEditor* EqualizadordinamicoAudioProcessor::createEditor()
{
    return new EqualizadordinamicoAudioProcessorEditor (*this);
}

void EqualizadordinamicoAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void EqualizadordinamicoAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EqualizadordinamicoAudioProcessor();
}
