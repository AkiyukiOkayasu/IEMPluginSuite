/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Daniel Rudrich
 Copyright (c) 2017 - Institute of Electronic Music and Acoustics (IEM)
 https://iem.at

 The IEM plug-in suite is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 The IEM plug-in suite is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this software.  If not, see <https://www.gnu.org/licenses/>.
 ==============================================================================
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"


//==============================================================================
DistanceAttenuatorAudioProcessor::DistanceAttenuatorAudioProcessor()
: AudioProcessorBase (
                      #ifndef JucePlugin_PreferredChannelConfigurations
                      BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                      .withInput ("Input",  AudioChannelSet::discreteChannels (64), true)
#endif
                      .withOutput ("Output", AudioChannelSet::discreteChannels (64), true)
#endif
                       ,
#endif
                       createParameterLayout())
{
    radius = parameters.getRawParameterValue ("radius");
    minRadius = parameters.getRawParameterValue ("minRadius");
    maxRadius = parameters.getRawParameterValue ("maxRadius");

    previousGain = calculateGain (*radius, *minRadius, *maxRadius);
}

DistanceAttenuatorAudioProcessor::~DistanceAttenuatorAudioProcessor()
{
}

//==============================================================================
int DistanceAttenuatorAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int DistanceAttenuatorAudioProcessor::getCurrentProgram()
{
    return 0;
}

void DistanceAttenuatorAudioProcessor::setCurrentProgram (int index)
{
}

const String DistanceAttenuatorAudioProcessor::getProgramName (int index)
{
    return {};
}

void DistanceAttenuatorAudioProcessor::changeProgramName (int index, const String& newName)
{
}

//==============================================================================
void DistanceAttenuatorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    checkInputAndOutput (this, 64, 64, true);

    previousGain = calculateGain (*radius, *minRadius, *maxRadius);
}

void DistanceAttenuatorAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

void DistanceAttenuatorAudioProcessor::processBlock (AudioSampleBuffer& buffer, MidiBuffer& midiMessages)
{
    checkInputAndOutput (this, 64, 64, false);
    ScopedNoDenormals noDenormals;

    const float startGain = previousGain;
    const float endGain = calculateGain (*radius, *minRadius, *maxRadius);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        buffer.applyGainRamp (channel, 0, buffer.getNumSamples(), startGain, endGain);

    previousGain = endGain;
}

const float DistanceAttenuatorAudioProcessor::calculateGain (const float radius, const float minRadius, const float maxRadius)
{
    const float constrainedRadius = jlimit (minRadius, jmax (minRadius, maxRadius), radius);
    return minRadius / constrainedRadius;
}

//==============================================================================
bool DistanceAttenuatorAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

AudioProcessorEditor* DistanceAttenuatorAudioProcessor::createEditor()
{
    return new DistanceAttenuatorAudioProcessorEditor (*this, parameters);
}

//==============================================================================
void DistanceAttenuatorAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    auto state = parameters.copyState();
    state.setProperty ("OSCPort", var (oscReceiver.getPortNumber()), nullptr);
    std::unique_ptr<XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}


void DistanceAttenuatorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (parameters.state.getType()))
        {
            parameters.replaceState (ValueTree::fromXml (*xmlState));
            if (parameters.state.hasProperty ("OSCPort"))
            {
                oscReceiver.connect (parameters.state.getProperty ("OSCPort", var (-1)));
            }
        }
}

//==============================================================================
void DistanceAttenuatorAudioProcessor::parameterChanged (const String &parameterID, float newValue)
{
}

void DistanceAttenuatorAudioProcessor::updateBuffers()
{
    DBG ("IOHelper:  input size: " << input.getSize());
    DBG ("IOHelper: output size: " << output.getSize());
}


//==============================================================================
std::vector<std::unique_ptr<RangedAudioParameter>> DistanceAttenuatorAudioProcessor::createParameterLayout()
{
    // add your audio parameters here
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (OSCParameterInterface::createParameterTheOldWay ("radius", "Radius", "m",
                                                       NormalisableRange<float> (0.0f, 50.0f, 0.01f), 1.0f,
                                                       [](float value) {return String (value);}, nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay ("minRadius", "Min/Reference Radius", "m",
                                                       NormalisableRange<float> (0.1f, 50.0f, 0.01f), 1.0f,
                                                       [](float value) {return String (value, 1);}, nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay ("maxRadius", "Max Radius", "m",
                                                                       NormalisableRange<float> (0.1f, 50.0f, 0.01f), 50.0f,
                                                                       [](float value) {return String (value, 1);}, nullptr));


    return params;
}


//==============================================================================
// This creates new instances of the plugin..
AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DistanceAttenuatorAudioProcessor();
}
