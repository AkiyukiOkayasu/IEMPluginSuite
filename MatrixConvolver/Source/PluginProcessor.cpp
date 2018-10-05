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
MatrixConvolverAudioProcessor::MatrixConvolverAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  AudioChannelSet::discreteChannels (10), true)
                      #endif
                       .withOutput ("Output", AudioChannelSet::discreteChannels (64), true)
                     #endif
                       ),
#endif
parameters (*this, nullptr), oscParams (parameters)
{
    // this must be initialised after all calls to createAndAddParameter().
    parameters.state = ValueTree (Identifier ("MatrixConvolver"));
    // tip: you can also add other values to parameters.state, which are also saved and restored when the session is closed/reopened


    PropertiesFile::Options options;
    options.applicationName     = "MatrixConvolver";
    options.filenameSuffix      = "settings";
    options.folderName          = "IEM";
    options.osxLibrarySubFolder = "Preferences";

    properties = new PropertiesFile (options);
    lastDir = File(properties->getValue ("configurationFolder"));

    oscReceiver.addListener (this);
}

MatrixConvolverAudioProcessor::~MatrixConvolverAudioProcessor()
{
}

void MatrixConvolverAudioProcessor::setLastDir (File newLastDir)
{
    lastDir = newLastDir;
    const var v (lastDir.getFullPathName());
    properties->setValue ("configurationFolder", v);
}

//==============================================================================
const String MatrixConvolverAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MatrixConvolverAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool MatrixConvolverAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool MatrixConvolverAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double MatrixConvolverAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MatrixConvolverAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int MatrixConvolverAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MatrixConvolverAudioProcessor::setCurrentProgram (int index)
{
}

const String MatrixConvolverAudioProcessor::getProgramName (int index)
{
    return {};
}

void MatrixConvolverAudioProcessor::changeProgramName (int index, const String& newName)
{
}

//==============================================================================
void MatrixConvolverAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    checkInputAndOutput (this, 0, 0, true);

    // Use this method as the place to do any pre-playback
    // initialisation that you need..

    ProcessSpec specs;
    specs.maximumBlockSize = samplesPerBlock;
    specs.numChannels = 1;
    specs.sampleRate = sampleRate;

    matrixConvolution.loadImpulseResponses();
    matrixConvolution.prepare (specs);
    updateInfo = true;
}

void MatrixConvolverAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MatrixConvolverAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return true;
}
#endif

void MatrixConvolverAudioProcessor::processBlock (AudioSampleBuffer& buffer, MidiBuffer& midiMessages)
{
    checkInputAndOutput (this, 0, 0, false);
    ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    AudioBlock<float> abIn (buffer);
    AudioBlock<float> abOut (buffer);
    ProcessContextNonReplacing<float> context (abIn, abOut);
    matrixConvolution.process (context);
}

//==============================================================================
bool MatrixConvolverAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

AudioProcessorEditor* MatrixConvolverAudioProcessor::createEditor()
{
    return new MatrixConvolverAudioProcessorEditor (*this, parameters);
}

//==============================================================================
void MatrixConvolverAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    auto state = parameters.copyState();
    state.setProperty("lastOpenedConfigurationFile", var(lastFile.getFullPathName()), nullptr);
    state.setProperty ("OSCPort", var (oscReceiver.getPortNumber()), nullptr);
    std::unique_ptr<XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}


void MatrixConvolverAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (parameters.state.getType()))
        {
            parameters.replaceState (ValueTree::fromXml (*xmlState));
            if (parameters.state.hasProperty ("lastOpenedConfigurationFile"))
            {
                Value val = parameters.state.getPropertyAsValue ("lastOpenedConfigurationFile", nullptr);
                if (val.getValue().toString() != "")
                {
                    const File f (val.getValue().toString());
                    loadConfiguration (f);
                }
            }
            if (parameters.state.hasProperty ("OSCPort"))
            {
                oscReceiver.connect (parameters.state.getProperty ("OSCPort", var (-1)));
            }
        }
}

//==============================================================================
void MatrixConvolverAudioProcessor::parameterChanged (const String &parameterID, float newValue)
{
    DBG ("Parameter with ID " << parameterID << " has changed. New value: " << newValue);

    if (parameterID == "inputChannelsSetting" || parameterID == "outputOrderSetting" )
        userChangedIOSettings = true;
}

void MatrixConvolverAudioProcessor::updateBuffers()
{
    DBG ("IOHelper:  input size: " << input.getSize());
    DBG ("IOHelper: output size: " << output.getSize());
}

//==============================================================================
void MatrixConvolverAudioProcessor::loadConfiguration (const File& configurationFile)
{
    AudioBuffer<float> buffer;
    double sampleRate;
    String name;
    String description;
    String output;

    Result result = ConfigurationHelper::parseFileForConvolutionMatrix (configurationFile, buffer, sampleRate, &name, &description);
    if (! result.wasOk())
        DBG (result.getErrorMessage());
    else
        DBG ("everything went fine!");
    
//    ReferenceCountedMatrix::Ptr tempMatrix = nullptr;
//    String output;
//
//    Result result = ConfigurationHelper::parseFileForTransformationMatrix (configurationFile, &tempMatrix);
//    if (! result.wasOk())
//    {
//        output = "ERROR: Configuration couldn't be loaded!\n";
//        output += result.getErrorMessage();
//    }
//    else
//        lastFile = configurationFile;
//
//    matTrans.setMatrix (tempMatrix);
//    currentMatrix = tempMatrix;
    messageForEditor = output;
    updateInfo = true;
}


//==============================================================================
pointer_sized_int MatrixConvolverAudioProcessor::handleVstPluginCanDo (int32 index,
                                                                     pointer_sized_int value, void* ptr, float opt)
{
    auto text = (const char*) ptr;
    auto matches = [=](const char* s) { return strcmp (text, s) == 0; };

    if (matches ("wantsChannelCountNotifications"))
        return 1;
    return 0;
}

//==============================================================================
void MatrixConvolverAudioProcessor::oscMessageReceived (const OSCMessage &message)
{
    String prefix ("/" + String (JucePlugin_Name));
    if (! message.getAddressPattern().toString().startsWith (prefix))
        return;

    OSCMessage msg (message);
    msg.setAddressPattern (message.getAddressPattern().toString().substring (String (JucePlugin_Name).length() + 1));

    oscParams.processOSCMessage (msg);
}

void MatrixConvolverAudioProcessor::oscBundleReceived (const OSCBundle &bundle)
{
    for (int i = 0; i < bundle.size(); ++i)
    {
        auto elem = bundle[i];
        if (elem.isMessage())
            oscMessageReceived (elem.getMessage());
        else if (elem.isBundle())
            oscBundleReceived (elem.getBundle());
    }
}

//==============================================================================
// This creates new instances of the plugin..
AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MatrixConvolverAudioProcessor();
}
