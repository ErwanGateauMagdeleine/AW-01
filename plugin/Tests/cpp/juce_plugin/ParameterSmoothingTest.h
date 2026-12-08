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
#include "PluginProcessor.h"
#include "ParameterIDs.h"

void setAllParametersToMinOrMax(AudioPluginAudioProcessor& processor, bool min)
{
    for(const char* id : {
            ParameterIDs::envAmount,
            ParameterIDs::envAttack,
            ParameterIDs::envDecay,
            ParameterIDs::filterFreq,
            ParameterIDs::filterRes })
    {
        processor.parameters.getParameter(id)->setValueNotifyingHost(min ? 0.0f : 1.0f);
    }
}

TEST_CASE("Parameter Smoothing makes a proper ramp", "[smoothing]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    AudioPluginAudioProcessor processor;
    auto& wah = processor.getWahFilter();

    /* This tests that processing audio using the plugin processor gives the same
       resut as using the AutoWah object directly. */
    constexpr int samplesPerBlock = 441;
    constexpr double sampleRate = 44100.0f;
    constexpr float frequency  = 440.0f;
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer(2, samplesPerBlock);
    autoWahSettings<float> updatedSettings;

    setAllParametersToMinOrMax(processor, true);

    /* Initialize the Plugin Processor */
    processor.prepareToPlay(sampleRate, samplesPerBlock);

    auto initSettings = wah.getWahSettings();
    REQUIRE_THAT(initSettings.envAmnt, Catch::Matchers::WithinAbs(-20.0f, 1e-4f));
    REQUIRE_THAT(initSettings.envAttack, Catch::Matchers::WithinAbs(0.1f, 1e-4f));
    REQUIRE_THAT(initSettings.envDecay, Catch::Matchers::WithinAbs(10.0f, 1e-4f));
    REQUIRE_THAT(initSettings.filtFreq, Catch::Matchers::WithinAbs(50.0f, 1e-4f));
    REQUIRE_THAT(initSettings.filtRes, Catch::Matchers::WithinAbs(0.1f, 1e-4f));

    setAllParametersToMinOrMax(processor, false);

    for (int nBlock = 0; nBlock < 2; nBlock++)
    {
        processor.processBlock(buffer, midi);
        updatedSettings = wah.getWahSettings();

        REQUIRE(updatedSettings.envAmnt != initSettings.envAmnt);
        REQUIRE(updatedSettings.envAttack != initSettings.envAttack);
        REQUIRE(updatedSettings.envDecay != initSettings.envDecay);
        REQUIRE(updatedSettings.filtFreq != initSettings.filtFreq);
        REQUIRE(updatedSettings.filtRes != initSettings.filtRes);

        if(nBlock < 1)
        {
            REQUIRE(updatedSettings.envAmnt  < 20.0f);
            REQUIRE(updatedSettings.envAttack < 5000.0f);
            REQUIRE(updatedSettings.envDecay < 2000.0f);
            REQUIRE(updatedSettings.filtFreq < 15000.0f);
            REQUIRE(updatedSettings.filtRes < 5.0f);
        }
    }

    REQUIRE_THAT(updatedSettings.envAmnt, Catch::Matchers::WithinAbs(20.0f, 1e-4f));
    REQUIRE_THAT(updatedSettings.envAttack, Catch::Matchers::WithinAbs(5000.0f, 1e-4f));
    REQUIRE_THAT(updatedSettings.envDecay, Catch::Matchers::WithinAbs(2000.0f, 1e-4f));
    REQUIRE_THAT(updatedSettings.filtFreq, Catch::Matchers::WithinAbs(15000.0f, 1e-4f));
    REQUIRE_THAT(updatedSettings.filtRes, Catch::Matchers::WithinAbs(5.0f, 1e-4f));
}
