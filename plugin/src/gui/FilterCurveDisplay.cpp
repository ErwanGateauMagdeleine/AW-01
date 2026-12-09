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

#include "FilterCurveDisplay.h"
#include "colourScheme.h"
#include "customLookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include <juce_core/juce_core.h>

FilterCurveDisplay::FilterCurveDisplay(AudioPluginAudioProcessor& processorRef,
                                       float nDbMin,
                                       float nDbMax,
                                       float nFreqMin,
                                       float nFreqMax,
                                       float cSize) :
    processor(processorRef)
{
    dbMin = nDbMin;
    dbMax = nDbMax;
    freqMin = nFreqMin;
    freqMax = nFreqMax;
    cornerSize = cSize;

    filter.prepare(displaySampleRate);
    updateFilterParameters();
    startTimerHz(30);
}

void FilterCurveDisplay::timerCallback()
{
    const auto sampleRate = processor.getDisplaySampleRate();

    if (sampleRate > 0.0 && ! juce::approximatelyEqual(sampleRate, displaySampleRate))
    {
        filter.prepare(sampleRate);
        displaySampleRate = sampleRate;
        hasDisplayParameters = false;
    }

    updateFilterParameters();
    repaint();
}

void FilterCurveDisplay::updateFilterParameters()
{
    const auto state = processor.getFilterDisplayState();

    if (!hasDisplayParameters
        || ! juce::approximatelyEqual(state.cutoff, lastCutoff)
        || ! juce::approximatelyEqual(state.resonance, lastResonance)
        || ! juce::approximatelyEqual(state.filterType, lastFilterType))
    {
        filter.setFilterParameters(state.cutoff, state.resonance, state.filterType);
        filter.updateCoefficients();

        lastCutoff = state.cutoff;
        lastResonance = state.resonance;
        lastFilterType = state.filterType;
        hasDisplayParameters = true;
    }
}

void FilterCurveDisplay::paint(juce::Graphics& g)
{
    auto width = getWidth();
    juce::Path curve;
    juce::Path clipPath;

    clipPath.addRoundedRectangle(getLocalBounds(), cornerSize, cornerSize);
    g.reduceClipRegion(clipPath);

    for (int x = 0; x < width; x++)
    {
        float normalized = static_cast<float>(x) / static_cast<float>(width);
        float freq = freqMin * std::pow(freqMax / freqMin, normalized);

        float magnitude = filter.getMagnitudeFromFrequency(freq);

        float dB = 20.0f * std::log10(std::max(magnitude, 1e-6f));

        float y = juce::jmap(dB, dbMin, dbMax, static_cast<float>(getY() + getHeight()), static_cast<float>(getY()));

        if (x == 0)
        {
            curve.startNewSubPath(static_cast<float>(x), y);
        }
        else
        {
            curve.lineTo(static_cast<float>(x), y);
        }
    }
    g.setColour(findColour(colourScheme::FilterCurveColourId).withAlpha(0.35f));
    g.strokePath(curve, juce::PathStrokeType(8.0f,
                                             juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    g.setColour(findColour(colourScheme::FilterCurveColourId));
    g.strokePath(curve, juce::PathStrokeType(2.0f,
                                             juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
