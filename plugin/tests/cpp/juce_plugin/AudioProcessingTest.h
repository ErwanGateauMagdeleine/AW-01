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

#include <catch2/catch_all.hpp>
#include <numbers>
#include <span>
#include "PluginProcessor.h"
#include "ParameterIDs.h"

static juce::AudioBuffer<float> monoToStereo(const std::vector<float>& mono)
{
    juce::AudioBuffer<float> buffer(2, static_cast<int>(mono.size()));

    for (int i = 0; i < 2; i++)
    {
        buffer.copyFrom(i, 0, mono.data(), static_cast<int>(mono.size()));
    }

    return buffer;
}

TEST_CASE("Matching outputs", "[process]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    /* This tests that processing audio using the plugin processor gives the same
       resut as using the AutoWah object directly. */
    constexpr int numSamples  = 512;
    constexpr int samplesPerBlock = 512;
    constexpr double sampleRate = 44100.0f;
    constexpr float frequency  = 440.0f;
    juce::MidiBuffer midi;

    REQUIRE(numSamples % samplesPerBlock == 0); 

    AudioPluginAudioProcessor processor;
    AutoWah<float> autoWah(50.0f, 15000.0f);

    std::vector<float> input(numSamples);
    std::vector<float> autoWahOutput(numSamples);
    std::vector<float> PluginChannel0Output(numSamples);
    std::vector<float> PluginChannel1Output(numSamples);

    auto * param = processor.parameters.getParameter(ParameterIDs::envAmount);
    param->setValueNotifyingHost(param->convertTo0to1(5.0f));

    /* Initialize the Plugin Processor */
    processor.prepareToPlay(sampleRate, samplesPerBlock);

    /* Initialize the AutoWah */
    autoWahSettings<float> settings
    {
        100.0f, /* envAttack */
        500.0f, /* envDecay */
        5.0f,   /* envAmount */
        LPF,
        1000.0,  /* filtCutoff */
        0.7f,   /* filtRes */
    };

    autoWah.prepare(sampleRate);
    autoWah.updateSettings(settings);

    /* Generate sinus input signal with increasing amp */
    for (int n = 0; n < numSamples; ++n)
    {
        float t = static_cast<float>(n) / sampleRate;
        float amp = static_cast<float>(n) / numSamples;
        input[n] = amp * std::sin(2.0f * std::numbers::pi_v<float> * frequency * t);
    }

    /* Process the samples using AutoWah Object */
    for (int n = 0; n < numSamples; ++n)
    {
        autoWahOutput[n] = autoWah.process(input[n]);
    }

    for (int n = 0; n < numSamples; n += samplesPerBlock)
    {
        std::vector<float> block(std::span<const float>(input).subspan(n, samplesPerBlock).begin(),
                                 std::span<const float>(input).subspan(n, samplesPerBlock).end());

        auto buffer = monoToStereo(block);
        processor.processBlock(buffer, midi);

        auto* channel0Data = buffer.getReadPointer(0);
        std::copy(channel0Data, channel0Data + samplesPerBlock, PluginChannel0Output.data() + n);
        auto* channel1Data = buffer.getReadPointer(1);
        std::copy(channel1Data, channel1Data + samplesPerBlock, PluginChannel1Output.data() + n);
    }

    for (int n = 0; n < numSamples; n++)
    {
        REQUIRE(autoWahOutput[n] == Catch::Approx(PluginChannel0Output[n]).margin(0.000001));
        REQUIRE(autoWahOutput[n] == Catch::Approx(PluginChannel1Output[n]).margin(0.000001));
    }
}
