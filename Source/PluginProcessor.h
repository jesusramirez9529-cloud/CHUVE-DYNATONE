#pragma once

#include <JuceHeader.h>
#include <array>
#include <complex>

class EqualizadordinamicoAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 6;
    static constexpr int spectrumSize = 128;

    EqualizadordinamicoAudioProcessor();
    ~EqualizadordinamicoAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void copySpectrumTo (std::array<float, spectrumSize>& destination) const noexcept;
    float getBandResponseAtFrequency (int band, float frequencyHz) const noexcept;
    float getBandInputLevelDb (int band) const noexcept;
    float getCombinedResponseAtFrequency (float frequencyHz) const noexcept;

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f;
        float process (float x) noexcept;
        void reset() noexcept { x1 = x2 = y1 = y2 = 0.0f; }
    };
    std::array<std::array<Biquad, bandCount>, 2> eqFilters;
    std::array<std::array<Biquad, bandCount>, 2> detectorFilters;
    std::array<std::array<float, bandCount>, 2> envelopes {};
    std::array<std::array<std::atomic<float>, bandCount>, 2> currentBandGain {};
    std::array<std::atomic<float>, bandCount> bandInputLevelDb {};
    std::array<float, 2> previousInput {};
    std::array<float, 2> previousOutput {};
    std::array<float, 2> saturationLowState {};
    double sampleRateHz = 44100.0;

    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    std::array<std::complex<float>, fftSize> fftData {};
    int fftWritePosition = 0;
    std::array<std::atomic<float>, spectrumSize> spectrum {};
    std::array<float, spectrumSize> smoothedSpectrum {};

    static juce::String bandId (int band, const juce::String& suffix);
    float getValue (const juce::String& id) const noexcept;
    void updateCoefficients();
    void updateSpectrum (float monoSample) noexcept;
    float saturate (float input, int mode, float drive) const noexcept;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EqualizadordinamicoAudioProcessor)
};
