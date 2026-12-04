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

#include "PluginProcessor.h"
#include "PluginEditor.h"

#define FILTER_MIN_FREQ (50.0f)
#define FILTER_MAX_FREQ (15000.0f)

//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       parameters(*this, nullptr, "parameters", createParameterLayout()),
       autoWahs {
        AutoWah<float>(FILTER_MIN_FREQ, FILTER_MAX_FREQ),
        AutoWah<float>(FILTER_MIN_FREQ, FILTER_MAX_FREQ)}
{
    /* Add parameter listeners */
    parameters.addParameterListener(ParameterIDs::envAttack, this);
    parameters.addParameterListener(ParameterIDs::envDecay, this);
    parameters.addParameterListener(ParameterIDs::envAmount, this);
    parameters.addParameterListener(ParameterIDs::filterRes, this);
    parameters.addParameterListener(ParameterIDs::filterFreq, this);
    parameters.addParameterListener(ParameterIDs::filterType, this);
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);

    for (auto& wah : autoWahs)
    {
        wah.prepare(sampleRate);
    }

    /* Update initial autowah settings */
    updateAllWahSettings();
}

void AudioPluginAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

   if (layouts.getMainInputChannels() != layouts.getMainOutputChannels())
        return false;

    return true;
  #endif
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;

    for (int i = 0; i < buffer.getNumSamples(); i++)
    {
        for (int chan = 0; chan < buffer.getNumChannels(); chan++)
        {
            auto inSample = buffer.getWritePointer(chan)[i];
            buffer.setSample(chan, i, autoWahs[static_cast<size_t>(chan)].process(inSample));
        }
    }
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    copyXmlToBinary (*parameters.copyState().createXml(), destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr)
    {
        if (xmlState->hasTagName(parameters.state.getType()))
        {
            parameters.replaceState(juce::ValueTree::fromXml (*xmlState));
        }
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    /* Envelope follower parameters */
    layout.add(std::make_unique<juce::AudioParameterFloat>(ParameterIDs::envAttack,
                                                           ParameterIDs::envAttack,
                                                           juce::NormalisableRange<float>(0.1f, 5000.0f, 0.1f, 0.5f),
                                                           100.0f
                                                          ));

    layout.add(std::make_unique<juce::AudioParameterFloat>(ParameterIDs::envDecay,
                                                           ParameterIDs::envDecay,
                                                           juce::NormalisableRange<float>(10.0f, 2000.0f, 0.1f, 0.5f),
                                                           500.0f
                                                          ));

    layout.add(std::make_unique<juce::AudioParameterFloat>(ParameterIDs::envAmount,
                                                           ParameterIDs::envAmount,
                                                           /* Ensure that the skewing amount is in the middle. */
                                                           []{
                                                               juce::NormalisableRange<float> r(-20.0f, 20.0f, 1.0f);
                                                               r.setSkewForCentre(0.0f);
                                                               return r;
                                                           }(),
                                                           0.0f
                                                          ));

    /* Filter parameters */
    layout.add(std::make_unique<juce::AudioParameterFloat>(ParameterIDs::filterFreq,
                                                           ParameterIDs::filterFreq,
                                                           juce::NormalisableRange<float>(FILTER_MIN_FREQ, FILTER_MAX_FREQ, 1.0f, 0.5f),
                                                           1000.0f
                                                          ));

    layout.add(std::make_unique<juce::AudioParameterFloat>(ParameterIDs::filterRes,
                                                           ParameterIDs::filterRes,
                                                           juce::NormalisableRange<float>(0.1f, 5.0f, 0.01f, 0.5f),
                                                           0.7f
                                                          ));

    layout.add(std::make_unique<juce::AudioParameterFloat>(ParameterIDs::filterType,
                                                           ParameterIDs::filterType,
                                                           juce::NormalisableRange<float>(0.0f, 2.0f),
                                                           0.0f
                                                          ));

    return layout;
}

//==============================================================================
void AudioPluginAudioProcessor::updateAllWahSettings()
{
    wahSettings.envAttack = parameters.getRawParameterValue(ParameterIDs::envAttack)->load();
    wahSettings.envDecay = parameters.getRawParameterValue(ParameterIDs::envDecay)->load();
    wahSettings.envAmnt = parameters.getRawParameterValue(ParameterIDs::envAmount)->load();
    wahSettings.filtFreq = parameters.getRawParameterValue(ParameterIDs::filterFreq)->load();
    wahSettings.filtRes = parameters.getRawParameterValue(ParameterIDs::filterRes)->load();
    wahSettings.filterType = static_cast<filters_t>(
        parameters.getRawParameterValue(ParameterIDs::filterType)->load());

    for (auto& wah : autoWahs)
    {
        wah.updateSettings(wahSettings);
    }
}

//==============================================================================

void AudioPluginAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == ParameterIDs::envAttack)
    {
        for (auto& wah : autoWahs)
        {
            wah.updateEnvAttack(newValue);
        }
    }
    else if (parameterID == ParameterIDs::envDecay)
    {
        for (auto& wah : autoWahs)
        {
            wah.updateEnvDecay(newValue);
        }
    }
    else if (parameterID == ParameterIDs::envAmount)
    {
        for (auto& wah : autoWahs)
        {
            wah.updateEnvAmount(newValue);
        }
    }
    else if (parameterID == ParameterIDs::filterFreq)
    {
        for (auto& wah : autoWahs)
        {
            wah.updateFiltFreq(newValue);
        }
    }
    else if (parameterID == ParameterIDs::filterRes)
    {
        for (auto& wah : autoWahs)
        {
            wah.updateFiltRes(newValue);
        }
    }
    if (parameterID == ParameterIDs::filterType)
    {
        for (auto& wah : autoWahs)
        {
            wah.updateFilterType((filters_t)newValue);
        }
    }
}

AutoWah<float>& AudioPluginAudioProcessor::getWahFilter()
{
    return autoWahs[0];
}
