/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Peter Maximilian Giller
 Copyright (c) 2018 - Institute of Electronic Music and Acoustics (IEM)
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


using namespace std;

//==============================================================================
BinauralAudioProcessor::BinauralAudioProcessor() :
AudioProcessorBase (BusesProperties()
                    
//                      .withInput("Input", AudioChannelSet::canonicalChannelSet(pow(InputOrder+1,2)), true)  // W,Y,Z,X
//                      .withOutput("Output", AudioChannelSet::stereo(), true),
                    .withInput("Input", AudioChannelSet::discreteChannels(pow(InputOrder+1,2)), true)  // W,Y,Z,X
                    .withOutput("Output", AudioChannelSet::discreteChannels(2), true),
                    createParameterLayout()),
AdaptiveBinauralDecoder(getTotalNumInputChannels(), getTotalNumOutputChannels(), getSampleRate()),
m_fftSizeParamPtr(nullptr),
m_shOrderParamPtr(nullptr),
m_useSN3DParamPtr(nullptr)
{
    m_fftSizeParamPtr = parameters.getRawParameterValue (FFTSizeID);
    m_shOrderParamPtr = parameters.getRawParameterValue (SHOrderID);
    m_useSN3DParamPtr = parameters.getRawParameterValue (UseSN3DID);
    parameters.addParameterListener (FFTSizeID, this);
    parameters.addParameterListener (SHOrderID, this);
    parameters.addParameterListener (UseSN3DID, this);
}

//==============================================================================
BinauralAudioProcessor::~BinauralAudioProcessor()
{
}


//==============================================================================
void BinauralAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    checkInputAndOutput (this, 4, 2, true);

    if (sampleRate != getFs()) {
        paramChangeProcedureNoSuspend(sampleRate, getJuceParam(FFTSizeID), getJuceParam(SHOrderID));
    }
    setLatencySamples(static_cast<int>(*m_fftSizeParamPtr));
}


//==============================================================================
void BinauralAudioProcessor::processBlock(AudioSampleBuffer& buffer, MidiBuffer& midiMessages)
{
    checkInputAndOutput (this, 4, 2, false);

    if (buffer.getNumChannels() < 4) {  // we need at least 4 channels for the processing
        buffer.clear();
        return;
    }

    // Convert SN3D to N3D if selected
    if (*m_useSN3DParamPtr >= 0.5f) {
        for (int ch = 1; ch < buffer.getNumChannels(); ch++)
            buffer.applyGain(ch, 0, buffer.getNumSamples(), sn3d2n3d[ch]);
    }
    
    // Process samples
    process(buffer);
    
    // Clear 'leftovers'
    for (int ch = 2; ch < buffer.getNumChannels(); ch++)
        buffer.clear(ch, 0, buffer.getNumSamples());
}


//==============================================================================
void BinauralAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
    // deallocate();
}



//==============================================================================
void BinauralAudioProcessor::getStateInformation(MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    auto state = parameters.copyState();
    state.setProperty (OSCPortID, var (oscReceiver.getPortNumber()), nullptr);
    state.setProperty (WeightsFlnID, var(m_curWeightsPath), nullptr);
    state.setProperty (SearchpathID, var(m_curSearchPath.getFullPathName()), nullptr);
    std::unique_ptr<XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}


//==============================================================================
void BinauralAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr) {
        if (xmlState->hasTagName (parameters.state.getType())) {
            // get weights path and search path
            if (xmlState->hasAttribute(WeightsFlnID))
               m_curWeightsPath = xmlState->getStringAttribute(WeightsFlnID);
            if (xmlState->hasAttribute(SearchpathID))
                m_curSearchPath = xmlState->getStringAttribute(SearchpathID);
            // replace parameter state
            // weights path must be known at this point because this triggers
            // loading the weights file with the restored expansion order
            parameters.replaceState (ValueTree::fromXml (*xmlState));
            if (parameters.state.hasProperty (OSCPortID))
                oscReceiver.connect (parameters.state.getProperty (OSCPortID, var (-1)));
            
        }
    }
    suspendProcessing(true);
    paramChangeProcedureNoSuspend(getSampleRate(), getJuceParam(FFTSizeID), getJuceParam(SHOrderID));
    suspendProcessing(false);
}


//==============================================================================
void BinauralAudioProcessor::setJuceParam(juce::String paramID, int newVal, bool notify)
{
    float f = parameters.getParameterRange(paramID).convertTo0to1(static_cast<float>(newVal));
    if (notify)
        parameters.getParameter(paramID)->setValueNotifyingHost(f);
    else
        parameters.getParameter(paramID)->setValue(f);
}

//==============================================================================
int BinauralAudioProcessor::getJuceParam(juce::String paramID) const
{
    return static_cast<int>(*(parameters.getRawParameterValue(paramID)));
}


//==============================================================================
void BinauralAudioProcessor::parameterChanged(const String &parameterID, float newValue)
{
    if ((parameterID == SHOrderID) || (parameterID == FFTSizeID)) {
        if ((getJuceParam(SHOrderID) != getSHOrder()) || getJuceParam(FFTSizeID) != getFFTSize()) {
            suspendProcessing(true);
            paramChangeProcedureNoSuspend(getSampleRate(), getJuceParam(FFTSizeID), getJuceParam(SHOrderID));
            suspendProcessing(false);
        }
    }
}



//==============================================================================
const String BinauralAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BinauralAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool BinauralAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

double BinauralAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int BinauralAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
    // so this should be at least 1, even if you're not really implementing programs.
}

int BinauralAudioProcessor::getCurrentProgram()
{
    return 0;
}

void BinauralAudioProcessor::setCurrentProgram (int index)
{
}

const String BinauralAudioProcessor::getProgramName (int index)
{
    return {};
}

void BinauralAudioProcessor::changeProgramName (int index, const String& newName)
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BinauralAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return true;
}
#endif

//==============================================================================
bool BinauralAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

AudioProcessorEditor* BinauralAudioProcessor::createEditor()
{
    return new BinauralAudioProcessorEditor (*this, parameters);
}


//==============================================================================
// This creates new instances of the plugin..
AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BinauralAudioProcessor();
}


//==============================================================================
std::vector<std::unique_ptr<RangedAudioParameter>> BinauralAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> params;
    params.push_back (OSCParameterInterface::createParameterTheOldWay  (UseSN3DID, UseSN3DName, "",
                                         NormalisableRange<float>(0.0f, 1.0f, 1.0f), 1.0f,
                                         [](float value) {
                                             if (value >= 0.5f) return UseSN3DTrueSetting; // SN3D input
                                             else return UseSN3DFalseSetting; // N3D input
                                         }, nullptr));
    
    params.push_back (OSCParameterInterface::createParameterTheOldWay  (SHOrderID, SHOrderName, "",
                                           NormalisableRange<float>(static_cast<float>(MinAccuracySliderValue),
                                                                    static_cast<float>(MaxAccuracySliderValue),
                                                                    1.0f),
                                           static_cast<float>(m_defaultSHOrder),
                                           [](float value) { return String(value, 0); }, nullptr));
    
    params.push_back (OSCParameterInterface::createParameterTheOldWay (FFTSizeID, FFTSizeName, "",
                                           NormalisableRange<float>(static_cast<float>(m_minFftSize),
                                                                    static_cast<float>(m_maxFftSize),
                                                                    static_cast<float>(m_fftSizeStep)),
                                           static_cast<float>(m_defaultFFTSize),
                                           [](float value) { return String(value, 0); }, nullptr));
    return params;
}
