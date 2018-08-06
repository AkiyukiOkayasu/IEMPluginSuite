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


/*
 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ TODO ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 
 Update parameters only once after starting the plugin!
 
 partitions must be properly created, even if number of bins is not a multiple
 of NumThreads
 
 float* m_timeManyFFTWIn; TODO: use buffer write pointer instead of copying...?
 
 Reale Mikrofoncharakteristiken (eigenes Plugin?)
 
 LR/FB tauschen Option
 
 SN3D-Option (ambiX-Paper)
 
 Alle runtime errors abfangen?

 kein resize mit new! (sh vector)
 
 Was passiert wenn (1) DAW-fs und (2) sofa-fs sich ändern?
 
 wpinv
 
 gui error handling (invalid file etc)
 
 use scoped pointers, don't use delete
 
 HOA input, advanced generation settings
 
 29.03.18 falsche Ordnung angezeigt(30=m_gwOrderMax) beim ersten Oeffnen
 
 ==============================================================================
 */



#include "PluginProcessor.h"
#include "PluginEditor.h"


#define WEIGHTS_FLN_ID "WEIGHTS_FLN_ID"
#define CUR_SEARCHPATH_ID "CUR_SEARCHPATH_ID"

using namespace std;


//==============================================================================
BinauralAudioProcessor::BinauralAudioProcessor() :
AudioProcessor (BusesProperties()
                .withInput("Input", AudioChannelSet::canonicalChannelSet(pow(InputOrder+1,2)), true)  // W,Y,Z,X
                .withOutput("Output", AudioChannelSet::stereo(), true)), // L,R
//                .withInput("Input", AudioChannelSet::discreteChannels(64), true)
//                .withOutput("Output", AudioChannelSet::discreteChannels(64), true)),
//m_parameters (*this, nullptr),
//m_oscParams (m_parameters),
AdaptiveBinauralizer(getTotalNumInputChannels(), getTotalNumOutputChannels(), getSampleRate())
{
//    m_oscParams.createAndAddParameter ("roomZ", "room size z", "m",
//                                     NormalisableRange<float> (1.0f, 20.0f, 0.01f), 7.0f,
//                                     [](float value) { return String(value, 2); }, nullptr);
    /* Audio parameters */
    addParameter(a_fftSize = new AudioParameterInt ("fftSize", "fftSize", m_minFftSize, m_maxFftSize, m_defaultFftSize));
    addParameter(a_shOrder = new AudioParameterInt ("shOrder", "shOrder", 1, MaxAllowedExpansionOrder, m_defaultSHOrder));
    addParameter(a_doaAvgIIR = new AudioParameterFloat ("doaAvgIIR", "doaAvgIIR", 0., 1., 0.));
    allocAfterAddAudioParams();
    
//    m_oscReceiver.addListener (this);
}

//==============================================================================
BinauralAudioProcessor::~BinauralAudioProcessor()
{
}


//==============================================================================
void BinauralAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    setLatencySamples(*a_fftSize);
    if (getFs() != sampleRate) {
        setRequestedFs(sampleRate);
        paramChangeProcedure();
    }
}


//==============================================================================
void BinauralAudioProcessor::processBlock (AudioSampleBuffer& buffer, MidiBuffer& midiMessages)
{
    process(buffer);
}


//==============================================================================
void BinauralAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
    // deallocate();
}



//==============================================================================
void BinauralAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    
    //MemoryOutputStream(destData, true).writeInt(*a_fftSize);
    //MemoryOutputStream(destData, true).writeInt(*a_dirAvgLen);

    ScopedPointer<XmlElement> xml (new XmlElement ("FilterParameters"));
    xml->setAttribute (a_fftSize->name, (int) *a_fftSize);
    xml->setAttribute (a_shOrder->name, (int) *a_shOrder);
    xml->setAttribute (a_doaAvgIIR->name, (double) *a_doaAvgIIR);
    xml->setAttribute (WEIGHTS_FLN_ID, m_curWeightsPath);
    xml->setAttribute (CUR_SEARCHPATH_ID, m_curSearchPath.getFullPathName());
    copyXmlToBinary (*xml, destData);
}


//==============================================================================
void BinauralAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    
     ScopedPointer<XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
     if (xmlState != nullptr) {
         if (xmlState->hasTagName ("FilterParameters")) {
             *a_fftSize = xmlState->getIntAttribute (a_fftSize->name);
             *a_shOrder = xmlState->getIntAttribute(a_shOrder->name);
             *a_doaAvgIIR = (float)xmlState->getDoubleAttribute(a_doaAvgIIR->name);
             m_curWeightsPath = xmlState->getStringAttribute(WEIGHTS_FLN_ID);
             m_curSearchPath = File(xmlState->getStringAttribute(CUR_SEARCHPATH_ID));
             cout << "weights file from xml: " <<  xmlState->getStringAttribute(WEIGHTS_FLN_ID) << endl;
             
         }
     }
     paramRestoreProcedure();
}



//==============================================================================
//void BinauralAudioProcessor::oscMessageReceived (const OSCMessage &message)
//{
//    String prefix ("/" + String(JucePlugin_Name));
//    if (! message.getAddressPattern().toString().startsWith (prefix))
//        return;
//    
//    OSCMessage msg (message);
//    msg.setAddressPattern (message.getAddressPattern().toString().substring(String(JucePlugin_Name).length() + 1));
//    
//    m_oscParams.processOSCMessage (msg);
//}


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
#if JucePlugin_IsMidiEffect
    ignoreUnused (layouts);
    return true;
#else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != AudioChannelSet::stereo())
        return false;
    
    // This checks if the input layout matches the output layout
#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif
    
    return true;
#endif
}
#endif

//==============================================================================
bool BinauralAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

AudioProcessorEditor* BinauralAudioProcessor::createEditor()
{
    return new BinauralAudioProcessorEditor (this);
}


//==============================================================================
// This creates new instances of the plugin..
AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BinauralAudioProcessor();
}
