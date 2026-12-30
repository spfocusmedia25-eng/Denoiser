#include <juce_audio_processors/juce_audio_processors.h>
#include "Denoiser.h"

class NoiseRemover : public juce::AudioProcessor
{
public:
    NoiseRemover()
        : AudioProcessor (BusesProperties()
              .withInput ("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    {
        addParameter (learn = new juce::AudioParameterBool ({ "learn", 1 }, "Learn Noise", false));
        addParameter (reduction = new juce::AudioParameterFloat ({ "reduction", 1 }, "Reduction (dB)", 0.0f, 40.0f, 18.0f));
        addParameter (sensitivity = new juce::AudioParameterFloat ({ "sensitivity", 1 }, "Sensitivity", 0.5f, 5.0f, 2.0f));
        addParameter (smoothing = new juce::AudioParameterFloat ({ "smoothing", 1 }, "Smoothing", 0.0f, 0.95f, 0.6f));
        addParameter (listen = new juce::AudioParameterBool ({ "listen", 1 }, "Listen to Removed", false));
    }

    void prepareToPlay (double, int) override
    {
        for (auto& d : dsp) d.reset();
        setLatencySamples (Denoiser::N);
    }
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return o == l.getMainInputChannelSet()
            && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo());
    }

    void processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        for (int ch = 0; ch < juce::jmin (2, audio.getNumChannels()); ++ch)
        {
            auto* data = audio.getWritePointer (ch);
            dsp[ch].setLearning (learn->get());
            for (int i = 0; i < audio.getNumSamples(); ++i)
                data[i] = dsp[ch].process (data[i], reduction->get(), sensitivity->get(),
                                           smoothing->get(), listen->get());
        }
    }

    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Noise Remover"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& block) override
    {
        juce::MemoryOutputStream s (block, false);
        s.writeFloat (reduction->get());
        s.writeFloat (sensitivity->get());
        s.writeFloat (smoothing->get());
    }
    void setStateInformation (const void* data, int size) override
    {
        if (size < 12) return;
        juce::MemoryInputStream s (data, (size_t) size, false);
        *reduction = s.readFloat();
        *sensitivity = s.readFloat();
        *smoothing = s.readFloat();
    }

private:
    juce::AudioParameterBool *learn, *listen;
    juce::AudioParameterFloat *reduction, *sensitivity, *smoothing;
    std::array<Denoiser, 2> dsp;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NoiseRemover(); }
