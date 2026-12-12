/* AW-01 - AutoWah JUCE based audio plugin
   Copyright (C) 2026 Erwan Gateau-Magdeleine

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/AutoWah.h"
#include "ParameterIDs.h"

struct FilterDisplayState
{
    float cutoff;
    float resonance;
    filters_t filterType;
};

namespace PluginDSP
{
enum class SmoothedParameter
{
    envAttack,
    envDecay,
    envAmount,
    filterFreq,
    filterRes,
    count
};

using LinearSmoother =
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
}

class AudioPluginAudioProcessor : public juce::AudioProcessor,
                                  public juce::AudioProcessorValueTreeState::Listener
{
public:
    AudioPluginAudioProcessor();
    ~AudioPluginAudioProcessor() override;

    void parameterChanged(const juce::String& parameterID, float newValue) override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState parameters;

    FilterDisplayState getFilterDisplayState() const noexcept;
    double getDisplaySampleRate() const noexcept;

#if defined(JUCE_UNIT_TESTS)
    AutoWah<float>& getWahFilter();
#endif

private:

    void updateAllWahSettings();
    static constexpr int kMaxNumChannels = 2; /* At max, the plugin is stereo */
    static constexpr float kSmoothingTime = 0.02f; /* 20ms smoothing. */

    autoWahSettings<float> wahSettings;

    std::array<AutoWah<float>, kMaxNumChannels> autoWahs;

    using LinearSmoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    std::array<LinearSmoother, static_cast<size_t>(PluginDSP::SmoothedParameter::count)> smoothers;
    PluginDSP::LinearSmoother& smootherFor(PluginDSP::SmoothedParameter parameter);

    void updateSmoothedParametersTargetValue();
    void updateSmoothedParameters();
    void updateFilterType();

    std::atomic<float> displayCutoff { 1000.0f };
    std::atomic<float> displayResonance { 0.7f };
    std::atomic<int> displayFilterType { static_cast<int>(LPF) };
    std::atomic<double> displaySampleRate { 0.0 };

    filters_t activeFilterType { LPF };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessor)
};
