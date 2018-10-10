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
#pragma once

#include "AdaptiveBinauralizer.h"

#include "../JuceLibraryCode/JuceHeader.h"
#include "../../resources/IOHelper.h"
#include <fftw3.h>

// ===== OSC ====
#include "../../resources/OSCParameterInterface.h"
#include "../../resources/OSCReceiverPlus.h"



/**
 */
class BinauralAudioProcessor  : public AudioProcessor,
                                public AdaptiveBinauralizer,
                                public AudioProcessorValueTreeState::Listener,
                                public IOHelper<IOTypes::Ambisonics<>, IOTypes::AudioChannels<2>>,
                                public VSTCallbackHandler,
                                private OSCReceiver::Listener<OSCReceiver::RealtimeCallback>
{
    
public:
    BinauralAudioProcessor();
    ~BinauralAudioProcessor();
    
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    
#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
#endif
    
    void processBlock (AudioSampleBuffer&, MidiBuffer&) override;
    
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    
    const String getName() const override;
    
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    double getTailLengthSeconds() const override;
    
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const String getProgramName(int index) override;
    void changeProgramName(int index, const String& newName) override;
    
    void getStateInformation(MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    
    //======== Parameter (re-)allocation ===========================================
    void paramRestoreProcedure()
    {
        suspendProcessing(true);
        paramRestoreProcedureNoSuspend();
        suspendProcessing(false);
    };
    
    void paramChangeProcedure()
    {
        suspendProcessing(true);
        paramChangeProcedureNoSuspend();
        suspendProcessing(false);
    };
    //==============================================================================
    void parameterChanged (const String &parameterID, float newValue) override;
    
    //======== PluginCanDo =========================================================
    pointer_sized_int handleVstManufacturerSpecific (int32 index, pointer_sized_int value,
                                                     void* ptr, float opt) override { return 0; };
    pointer_sized_int handleVstPluginCanDo (int32 index, pointer_sized_int value,
                                            void* ptr, float opt) override;
    //==============================================================================
    
    //======== OSC =================================================================
    void oscMessageReceived (const OSCMessage &message) override;
    void oscBundleReceived (const OSCBundle &bundle) override;
    OSCReceiverPlus& getOSCReceiver () { return m_oscReceiver; }
    
    void setJuceParam(juce::String paramID, int newVal) override
    {
        float f = m_parameters.getParameterRange(paramID).convertTo0to1(static_cast<float>(newVal));
        m_parameters.getParameter(paramID)->setValue(f);
    }
    
    int getJuceParam(juce::String paramID) const override
    {
        return static_cast<int>(*(m_parameters.getRawParameterValue(paramID)));
    }
    
private:
    
// ====== parameters    
    float* m_shOrderParamPtr;
    float* m_fftSizeParamPtr;
    float* m_useSN3DParamPtr;
    AudioProcessorValueTreeState m_parameters;
    OSCParameterInterface m_oscParams;
    OSCReceiverPlus m_oscReceiver;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BinauralAudioProcessor)
    
};
