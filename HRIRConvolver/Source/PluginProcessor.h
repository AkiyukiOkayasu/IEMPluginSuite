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

#define JUCE_USE_VDSP_FRAMEWORK 1
#define USE_KEMAR 1

#pragma once

#include "../../resources/AudioProcessorBase.h"
#include "../../resources/ambisonicTools.h"
#include "../../resources/customComponents/FilterVisualizer.h"
#include "../../resources/efficientSHvanilla.h"
#include "../../resources/interpLagrangeWeights.h"
#include "../JuceLibraryCode/JuceHeader.h"
#include "reflections.h"

#if USE_KEMAR
    #include "KEMAR_FULL2DEG_DEQ_FS.h"
    #include "KEMAR_FULL2DEG_DEQ_LEFT.h"
    #include "KEMAR_FULL2DEG_DEQ_RIGHT.h"
    #include "KEMAR_FULL2DEG_DEQ_XYZ.h"
const int numHRIRs = 16020;
const bool useLinearIndex = true;
const float num_ele = 44 + 44 + 1;
const float max_ele = 88.0f;
const float azi_res = 2.0f;
const float ele_res = 2.0f;

#else
    #include "HRIR_FULL2DEG_FS.h"
    #include "HRIR_FULL2DEG_LEFT.h"
    #include "HRIR_FULL2DEG_RIGHT.h"
    #include "HRIR_FULL2DEG_XYZ.h"
const int numHRIRs = 16020;
const bool useLinearIndex = true;
const float num_ele = 44 + 44 + 1;
const float max_ele = 88.0f;
const float azi_res = 2.0f;
const float ele_res = 2.0f;

#endif

#ifdef JUCE_MAC
    #define VIMAGE_H // avoid namespace clashes
    #include <Accelerate/Accelerate.h>
#endif

#if JUCE_USE_SIMD
using IIRfloat = juce::dsp::SIMDRegister<float>;
static constexpr int IIRfloat_elements = juce::dsp::SIMDRegister<float>::size();
#else /* !JUCE_USE_SIMD */
using IIRfloat = float;
static constexpr int IIRfloat_elements = 1;
#endif /* JUCE_USE_SIMD */

#define ProcessorClass HRIRConvolverAudioProcessor

const int mSig[] = { 1, -1 };
using namespace juce::dsp;

struct RoomParams
{
    bool validRoomData = false;
    bool validListenerData = false;
    bool validReflectionData = false;
    bool validListenerOrientationData = false;
    float roomX, roomY, roomZ;
    float listenerX, listenerY, listenerZ;
    float listenerYaw, listenerPitch, listenerRoll;
    float reflCoeff, lowShelfFreq, lowShelfGain, highShelfFreq, highShelfGain, numRefl;
    float wallAttenuationFront, wallAttenuationBack, wallAttenuationLeft, wallAttenuationRight,
        wallAttenuationCeiling, wallAttenuationFloor;
};

struct SharedParams
{
    SharedParams()
    {
        rooms.add (RoomParams());
        rooms.add (RoomParams());
        rooms.add (RoomParams());
        rooms.add (RoomParams());
    }
    juce::Array<RoomParams> rooms;
};

struct ReflectionProperty
{
    const int x; // coordinate in image source space
    const int y; // coordinate in image source space
    const int z; // coordinate in image source space
    const int order; // image source order
    const int xPlusReflections; // number of reflections at front wall
    const int xMinusReflections; // number of reflections at back wall
    const int yPlusReflections; // number of reflections at left wall
    const int yMinusReflections; // number of reflections at right wall
    const int zPlusReflections; // number of reflections at ceiling
    const int zMinusReflections; // number of reflections at floor
};

enum RotationSequence
{
    YawPitchRoll,
    RollPitchYaw
};

//==============================================================================
/**
*/
class HRIRConvolverAudioProcessor
    : public AudioProcessorBase<IOTypes::Ambisonics<>, IOTypes::AudioChannels<2>>,
      private juce::Timer
{
public:
    constexpr static int numberOfInputChannels = 64;
    constexpr static int numberOfOutputChannels = 2;
    //==============================================================================
    HRIRConvolverAudioProcessor();
    ~HRIRConvolverAudioProcessor();

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    void processBlock (juce::AudioSampleBuffer&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void parameterChanged (const juce::String& parameterID, float newValue) override;

    //======= Parameters ===========================================================
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> createParameterLayout();

    //==============================================================================

    void updateBuffers() override;
    void processSubBlock (int subIdx, int targetHRIR);

    void timerCallback() override;

    const int findNearestHRIRDirectionIndex (float x_norm, float y_norm, float z_norm);

    juce::Vector3D<float> rotateVectorYPR (juce::Vector3D<float> inputVector,
                                           float yaw,
                                           float pitch,
                                           float roll,
                                           RotationSequence rotationOrder);

    void limitMovingSpeedSourceListener (const float maxSpeed);
    void limitMinimumDistanceSourceListener (const float minDistance);
    void decodeDirectivitySignalToMono (juce::AudioBuffer<float>& buffer,
                                        juce::AudioBuffer<float>& monoBuffer,
                                        float x_norm,
                                        float y_norm,
                                        float z_norm);

    juce::Atomic<bool> repaintPositionPlanes = true;

private:
    //==============================================================================
    bool readingSharedParams = false;

    // Parameters
    std::atomic<float>* directivityOrderSetting;
    std::atomic<float>* inputIsSN3D;
    std::atomic<float>* orderSetting;
    std::atomic<float>* useSN3D;

    std::atomic<float>* roomX;
    std::atomic<float>* roomY;
    std::atomic<float>* roomZ;

    std::atomic<float>* sourceX;
    std::atomic<float>* sourceY;
    std::atomic<float>* sourceZ;

    std::atomic<float>* listenerX;
    std::atomic<float>* listenerY;
    std::atomic<float>* listenerZ;

    std::atomic<float>* listenerYaw;
    std::atomic<float>* listenerPitch;
    std::atomic<float>* listenerRoll;
    std::atomic<float>* rotationSequence;

    std::atomic<float>* syncChannel;
    std::atomic<float>* syncRoomSize;
    std::atomic<float>* syncListener;
    std::atomic<float>* syncListenerOrientation;

    juce::SharedResourcePointer<SharedParams> sharedParams;

    juce::Vector3D<float> sourcePos, listenerPos;

    // NEW members HRIRConvolver
    std::vector<float> directionDotProducts;

    int fftLength = -1;

    std::vector<std::complex<float>> fftBuffer;
    std::vector<std::complex<float>> fadeOutFftBuffer;

    std::vector<std::complex<float>> outputBuffer[2];
    std::vector<std::complex<float>> oldOutputBuffer[2];

    std::unique_ptr<juce::dsp::FFT> fft;

    int targetHRIR = 0;
    int oldTargetHRIR = 0;

    juce::Vector3D<float> lastTargetDirection;

    juce::AudioBuffer<float> overlapBuffer;
    juce::AudioBuffer<float> oldOverlapBuffer;

    std::vector<juce::AudioBuffer<float>> binauralOutBuffer;

    juce::AudioBuffer<float> monoBuffer;

    juce::AudioBuffer<float> fadeInBuffer;
    juce::AudioBuffer<float> fadeOutBuffer;

    juce::AudioBuffer<float> irs[numHRIRs];
    juce::AudioBuffer<float> resampledIRs[numHRIRs];

    juce::AudioBuffer<float> irsFrequencyDomain[numHRIRs];
    const double irsSampleRate = HRIR_FULL2DEG_FS;
    const int irLengthKU100 = 128;
    int irLengthMinusOne = irLengthKU100 - 1;
    float lastSampleRate = HRIR_FULL2DEG_FS;
    bool isFirstFFT = true;

    const int desiredSubBlockSize = 128;
    int subBlockSize;
    int numSubBlocks;

    float previousSH[64];
    float previousDistanceGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HRIRConvolverAudioProcessor)
};
