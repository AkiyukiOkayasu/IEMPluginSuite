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
HRIRConvolverAudioProcessor::HRIRConvolverAudioProcessor() :
    AudioProcessorBase (
#ifndef JucePlugin_PreferredChannelConfigurations
        BusesProperties()
    #if ! JucePlugin_IsMidiEffect
        #if ! JucePlugin_IsSynth
            .withInput ("Input", juce::AudioChannelSet::discreteChannels (64), true)
        #endif
            .withOutput ("Output", juce::AudioChannelSet::discreteChannels (64), true)
    #endif
            ,
#endif
        createParameterLayout())
{
    directivityOrderSetting = parameters.getRawParameterValue ("directivityOrderSetting");
    inputIsSN3D = parameters.getRawParameterValue ("inputIsSN3D");
    orderSetting = parameters.getRawParameterValue ("orderSetting");
    useSN3D = parameters.getRawParameterValue ("useSN3D");

    roomX = parameters.getRawParameterValue ("roomX");
    roomY = parameters.getRawParameterValue ("roomY");
    roomZ = parameters.getRawParameterValue ("roomZ");

    sourceX = parameters.getRawParameterValue ("sourceX");
    sourceY = parameters.getRawParameterValue ("sourceY");
    sourceZ = parameters.getRawParameterValue ("sourceZ");
    listenerX = parameters.getRawParameterValue ("listenerX");
    listenerY = parameters.getRawParameterValue ("listenerY");
    listenerZ = parameters.getRawParameterValue ("listenerZ");
    listenerYaw = parameters.getRawParameterValue ("listenerYaw");
    listenerPitch = parameters.getRawParameterValue ("listenerPitch");
    listenerRoll = parameters.getRawParameterValue ("listenerRoll");
    rotationSequence = parameters.getRawParameterValue ("rotationSequence");

    syncChannel = parameters.getRawParameterValue ("syncChannel");
    syncRoomSize = parameters.getRawParameterValue ("syncRoomSize");
    syncListener = parameters.getRawParameterValue ("syncListener");
    syncListenerOrientation = parameters.getRawParameterValue ("syncListenerOrientation");

    parameters.addParameterListener ("directivityOrderSetting", this);
    parameters.addParameterListener ("orderSetting", this);

    parameters.addParameterListener ("listenerX", this);
    parameters.addParameterListener ("listenerY", this);
    parameters.addParameterListener ("listenerZ", this);
    parameters.addParameterListener ("listenerYaw", this);
    parameters.addParameterListener ("listenerPitch", this);
    parameters.addParameterListener ("listenerRoll", this);
    parameters.addParameterListener ("sourceX", this);
    parameters.addParameterListener ("sourceY", this);
    parameters.addParameterListener ("sourceZ", this);
    parameters.addParameterListener ("roomX", this);
    parameters.addParameterListener ("roomY", this);
    parameters.addParameterListener ("roomZ", this);

    for (int i = 0; i < numHRIRs; ++i)
    {
        irs[i].setSize (2, irLengthKU100);
        irs[i].copyFrom (0, 0, HRIR_FULL2DEG_LEFT[i], irLengthKU100);
        irs[i].copyFrom (1, 0, HRIR_FULL2DEG_RIGHT[i], irLengthKU100);
        irs[i].applyGain (0.5f);
    }

    directionDotProducts.resize (numHRIRs);

    sourcePos = juce::Vector3D<float> (*sourceX, *sourceY, *sourceZ);
    listenerPos = juce::Vector3D<float> (*listenerX, *listenerY, *listenerZ);

    // init lastDirection DirectSound direction and distance norm
    float x = sourcePos.x - listenerPos.x;
    float y = sourcePos.y - listenerPos.y;
    float z = sourcePos.z - listenerPos.z;
    float norm = std::sqrt (x * x + y * y + z * z);
    x = x / norm;
    y = y / norm;
    z = z / norm;
    lastTargetDirection = juce::Vector3D<float> (x, y, z); // init value

    startTimer (50);
}

HRIRConvolverAudioProcessor::~HRIRConvolverAudioProcessor()
{
}

//==============================================================================
int HRIRConvolverAudioProcessor::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0 programs,
    // so this should be at least 1, even if you're not really implementing programs.
}

int HRIRConvolverAudioProcessor::getCurrentProgram()
{
    return 0;
}

void HRIRConvolverAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String HRIRConvolverAudioProcessor::getProgramName (int index)
{
    return {};
}

void HRIRConvolverAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void HRIRConvolverAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    checkInputAndOutput (this, *directivityOrderSetting, *orderSetting, true);

    const float rX = *roomX;
    const float rY = *roomY;
    const float rZ = *roomZ;

    const float rXHalfBound = rX / 2 - 0.1f;
    const float rYHalfBound = rY / 2 - 0.1f;
    const float rZHalfBound = rZ / 2 - 0.1f;

    sourcePos = juce::Vector3D<float> (juce::jlimit (-rXHalfBound, rXHalfBound, sourceX->load()),
                                       juce::jlimit (-rYHalfBound, rYHalfBound, sourceY->load()),
                                       juce::jlimit (-rZHalfBound, rZHalfBound, sourceZ->load()));

    listenerPos =
        juce::Vector3D<float> (juce::jlimit (-rXHalfBound, rXHalfBound, listenerX->load()),
                               juce::jlimit (-rYHalfBound, rYHalfBound, listenerY->load()),
                               juce::jlimit (-rZHalfBound, rZHalfBound, listenerZ->load()));
}

void HRIRConvolverAudioProcessor::releaseResources()
{
}

void HRIRConvolverAudioProcessor::parameterChanged (const juce::String& parameterID, float newValue)
{
    if (parameterID == "orderSetting" || parameterID == "directivityOrderSetting")
        userChangedIOSettings = true;
    else if (parameterID.startsWith ("source") || parameterID.startsWith ("listener"))
    {
        repaintPositionPlanes = true;
    }

    if (*syncChannel >= 0.5f && ! readingSharedParams)
    {
        const int ch = (int) *syncChannel - 1;
        RoomParams& roomParam = sharedParams.get().rooms.getReference (ch);

        bool sRoom (*syncRoomSize >= 0.5f);
        bool sListener (*syncListener >= 0.5f);
        bool sListenerOrientation (*syncListenerOrientation >= 0.5f);

        if (sRoom && (parameterID == "roomX" || parameterID == "roomY" || parameterID == "roomZ"))
        {
            roomParam.roomX = *roomX;
            roomParam.roomY = *roomY;
            roomParam.roomZ = *roomZ;
            roomParam.validRoomData = true;
        }
        else if (sListener
                 && (parameterID == "listenerX" || parameterID == "listenerY"
                     || parameterID == "listenerZ"))
        {
            roomParam.listenerX = *listenerX;
            roomParam.listenerY = *listenerY;
            roomParam.listenerZ = *listenerZ;
            roomParam.validListenerData = true;
        }
        else if (sListenerOrientation
                 && (parameterID == "listenerYaw" || parameterID == "listenerPitch"
                     || parameterID == "listenerRoll"))
        {
            roomParam.listenerYaw = *listenerYaw;
            roomParam.listenerPitch = *listenerPitch;
            roomParam.listenerRoll = *listenerRoll;
            roomParam.validListenerOrientationData = true;
        }
    }
}

void HRIRConvolverAudioProcessor::processBlock (juce::AudioSampleBuffer& buffer,
                                                juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    checkInputAndOutput (this, *directivityOrderSetting, *orderSetting);

    // =============================== settings and parameters
    const int maxNChIn = juce::jmin (buffer.getNumChannels(), input.getNumberOfChannels());
    if (maxNChIn < 1)
        return;
    const int blockSize = buffer.getNumSamples();

    // Limit moving speed of source/listener
    const float maxSpeed = 30.0f; // meters per second
    limitMovingSpeedSourceListener (maxSpeed);

    // prevent division by zero when source is at/close to listener's position
    const float minDist = 0.1f; // meters
    limitMinimumDistanceSourceListener (minDist);

    // calculate DirectSound direction and distance norm
    float x = sourcePos.x - listenerPos.x;
    float y = sourcePos.y - listenerPos.y;
    float z = sourcePos.z - listenerPos.z;
    float norm = std::sqrt (x * x + y * y + z * z);
    x = x / norm;
    y = y / norm;
    z = z / norm;

    // Decode input directivity signal in buffer to mono signal in monoBuffer
    decodeDirectivitySignalToMono (buffer, monoBuffer, x, y, z);

    // Rotate direction based on listener orientation
    float alpha = *listenerYaw / 180.0f * juce::MathConstants<float>::pi;
    float beta = *listenerPitch / 180.0f * juce::MathConstants<float>::pi;
    float gamma = *listenerRoll / 180.0f * juce::MathConstants<float>::pi;
    juce::Vector3D<float> srcListVec (x, y, z);
    RotationSequence rotSeq = static_cast<RotationSequence> (static_cast<int> (*rotationSequence));
    juce::Vector3D<float> targetDirection =
        rotateVectorYPR (srcListVec, alpha, beta, gamma, rotSeq);

    // Apply smooth distance gain to mono signal
    float distanceGain = 1 / norm;
    monoBuffer.applyGainRamp (0, 0, blockSize, previousDistanceGain, distanceGain);
    previousDistanceGain = distanceGain;

    // Find HRIR nearest to target x,y,z and convolve mono signal to stereo output
    juce::Vector3D<float> transitionVector =
        (targetDirection - lastTargetDirection) / (float) numSubBlocks;
    for (int i = 0; i < numSubBlocks; i++)
    {
        juce::Vector3D<float> subDir = lastTargetDirection + transitionVector * (float) (i + 1);
        subDir = subDir.normalised();
        targetHRIR = findNearestHRIRDirectionIndex (subDir.x, subDir.y, subDir.z);
        processSubBlock (i, targetHRIR);
    }
    lastTargetDirection = targetDirection;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    for (int i = 0; i < numSubBlocks; i++)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            juce::FloatVectorOperations::copy (buffer.getWritePointer (ch) + i * subBlockSize,
                                               binauralOutBuffer[i].getReadPointer (ch),
                                               subBlockSize);
        }
    }
}

void HRIRConvolverAudioProcessor::processSubBlock (int subIdx, int targetHRIR)
{
    const int L = subBlockSize;
    const int overlap = irLengthMinusOne; // equals overlapBuffer.getNumSamples();
    const int copyL = juce::jmin (L, overlap); // copy max L samples of the overlap data
    const int nZeros = fftLength - L;

    // prepare FFT convolution
    fadeInBuffer.copyFromWithRamp (0, 0, monoBuffer.getReadPointer (0) + subIdx * L, L, 0.0f, 1.0f);
    fadeOutBuffer
        .copyFromWithRamp (0, 0, monoBuffer.getReadPointer (0) + subIdx * L, L, 1.0f, 0.0f);

    juce::FloatVectorOperations::copy (reinterpret_cast<float*> (fftBuffer.data()),
                                       fadeInBuffer.getReadPointer (0),
                                       L);
    juce::FloatVectorOperations::copy (reinterpret_cast<float*> (fadeOutFftBuffer.data()),
                                       fadeOutBuffer.getReadPointer (0),
                                       L);

    juce::FloatVectorOperations::clear (reinterpret_cast<float*> (fftBuffer.data()) + L, nZeros);
    juce::FloatVectorOperations::clear (reinterpret_cast<float*> (fadeOutFftBuffer.data()) + L,
                                        nZeros);

    fft->performRealOnlyForwardTransform (reinterpret_cast<float*> (fftBuffer.data()));
    fft->performRealOnlyForwardTransform (reinterpret_cast<float*> (fadeOutFftBuffer.data()));

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto hrir_fft = reinterpret_cast<const std::complex<float>*> (
            irsFrequencyDomain[targetHRIR].getReadPointer (ch));
        const auto old_hrir_fft = reinterpret_cast<const std::complex<float>*> (
            irsFrequencyDomain[oldTargetHRIR].getReadPointer (ch));
        // FFT convolution for left and right ear signals
        for (int i = 0; i < fftLength / 2 + 1; ++i)
        {
            outputBuffer[ch][i] = fftBuffer[i] * hrir_fft[i];
            oldOutputBuffer[ch][i] = fadeOutFftBuffer[i] * old_hrir_fft[i];
        }

        // iFFT and copy + overlap-add to processBlock return buffer
        fft->performRealOnlyInverseTransform (reinterpret_cast<float*> (outputBuffer[ch].data()));
        juce::FloatVectorOperations::copy (binauralOutBuffer[subIdx].getWritePointer (ch),
                                           reinterpret_cast<float*> (outputBuffer[ch].data()),
                                           L);
        juce::FloatVectorOperations::add (binauralOutBuffer[subIdx].getWritePointer (ch),
                                          overlapBuffer.getReadPointer (ch),
                                          copyL);

        // iFFT and copy + overlap-add to processBlock return buffer
        fft->performRealOnlyInverseTransform (
            reinterpret_cast<float*> (oldOutputBuffer[ch].data()));
        juce::FloatVectorOperations::add (binauralOutBuffer[subIdx].getWritePointer (ch),
                                          reinterpret_cast<float*> (oldOutputBuffer[ch].data()),
                                          L);
        juce::FloatVectorOperations::add (binauralOutBuffer[subIdx].getWritePointer (ch),
                                          oldOverlapBuffer.getReadPointer (ch),
                                          copyL);
    }

    if (copyL < overlap) // there is some overlap left: L < irLengthMinusOne
    {
        const int howManyAreLeft = overlap - L;

        for (int ch = 0; ch < 2; ++ch)
        {
            //copy the 'old' remaining overlap samples to the left
            juce::FloatVectorOperations::copy (overlapBuffer.getWritePointer (ch),
                                               overlapBuffer.getReadPointer (ch, L),
                                               howManyAreLeft);
            //clear the tail from the copied samples
            juce::FloatVectorOperations::clear (overlapBuffer.getWritePointer (ch, howManyAreLeft),
                                                overlap - howManyAreLeft);
            // Add new overlap samples
            juce::FloatVectorOperations::add (overlapBuffer.getWritePointer (ch),
                                              reinterpret_cast<float*> (outputBuffer[ch].data())
                                                  + L,
                                              overlap);

            //copy the 'old' remaining overlap samples to the left
            juce::FloatVectorOperations::copy (oldOverlapBuffer.getWritePointer (ch),
                                               oldOverlapBuffer.getReadPointer (ch, L),
                                               howManyAreLeft);
            //clear the tail from the copied samples
            juce::FloatVectorOperations::clear (
                oldOverlapBuffer.getWritePointer (ch, howManyAreLeft),
                overlap - howManyAreLeft);
            // Add new overlap samples
            juce::FloatVectorOperations::add (oldOverlapBuffer.getWritePointer (ch),
                                              reinterpret_cast<float*> (oldOutputBuffer[ch].data())
                                                  + L,
                                              overlap);
        }
    }
    else
    {
        // L > irLengthMinusOne, is the case here for subBlockSize = 128, irLengthMinusOne = 127
        for (int ch = 0; ch < 2; ++ch)
        {
            // Copy new overlap samples
            juce::FloatVectorOperations::copy (overlapBuffer.getWritePointer (ch),
                                               reinterpret_cast<float*> (outputBuffer[ch].data())
                                                   + L,
                                               overlap);
            // Copy new overlap samples
            juce::FloatVectorOperations::copy (oldOverlapBuffer.getWritePointer (ch),
                                               reinterpret_cast<float*> (oldOutputBuffer[ch].data())
                                                   + L,
                                               overlap);
        }
    }

    oldTargetHRIR = targetHRIR;
}

void HRIRConvolverAudioProcessor::updateBuffers()
{
    DBG ("IOHelper:  input size: " << input.getSize());
    DBG ("IOHelper: output size: " << output.getSize());

    // NEW: HRIRConvolver updateBuffers()
    const double sampleRate = getSampleRate();
    const int blockSize = getBlockSize();

    if (blockSize % desiredSubBlockSize == 0)
    {
        subBlockSize = desiredSubBlockSize;
    }
    else
    {
        subBlockSize = blockSize;
    }

    bool useResampled = false;
    int irLength = irLengthKU100;

    if (sampleRate != irsSampleRate && sampleRate != lastSampleRate) // do resampling!
    {
        useResampled = true;
        double factorReading = irsSampleRate / sampleRate;
        irLength = juce::roundToInt (irLength / factorReading + 0.49);

        for (int i = 0; i < numHRIRs; i++)
        {
            juce::MemoryAudioSource memorySource (irs[i], false);
            juce::ResamplingAudioSource resamplingSource (&memorySource, false, 2);

            resamplingSource.setResamplingRatio (factorReading);
            resamplingSource.prepareToPlay (irLength, sampleRate);

            resampledIRs[i].setSize (2, irLength);
            juce::AudioSourceChannelInfo info;
            info.startSample = 0;
            info.numSamples = irLength;
            info.buffer = &resampledIRs[i];

            resamplingSource.getNextAudioBlock (info);

            // compensate for more (correlated) samples contributing to output signal
            resampledIRs[i].applyGain (irsSampleRate / sampleRate);
        }
    }

    irLengthMinusOne = irLength - 1;

    const int prevFftLength = fftLength;

    const int ergL = subBlockSize + irLength - 1; //max number of nonzero output samples
    fftLength = juce::nextPowerOfTwo (ergL); //fftLength >= ergL

    numSubBlocks = blockSize / subBlockSize;
    binauralOutBuffer.resize (numSubBlocks);

    for (int i = 0; i < numSubBlocks; i++)
    {
        binauralOutBuffer[i].setSize (2, subBlockSize);
        binauralOutBuffer[i].clear();
    }
    overlapBuffer.setSize (2, irLengthMinusOne);
    overlapBuffer.clear();

    monoBuffer.setSize (1, blockSize);
    monoBuffer.clear();
    fadeInBuffer.setSize (1, subBlockSize);
    fadeInBuffer.clear();
    fadeOutBuffer.setSize (1, subBlockSize);
    fadeOutBuffer.clear();

    oldOverlapBuffer.setSize (2, irLengthMinusOne);
    oldOverlapBuffer.clear();

    if (prevFftLength != fftLength || isFirstFFT || sampleRate != lastSampleRate)
    {
        const int fftOrder = std::log2 (fftLength);

        fft = std::make_unique<juce::dsp::FFT> (fftOrder);

        fftBuffer.resize (fftLength);
        fadeOutFftBuffer.resize (fftLength);

        outputBuffer[0].resize (fftLength);
        outputBuffer[1].resize (fftLength);

        oldOutputBuffer[0].resize (fftLength);
        oldOutputBuffer[1].resize (fftLength);

        for (int i = 0; i < numHRIRs; i++)
        {
            irsFrequencyDomain[i].setSize (2, 2 * (fftLength / 2 + 1));
            irsFrequencyDomain[i].clear();

            for (int ch = 0; ch < 2; ++ch)
            {
                float* inOut = reinterpret_cast<float*> (fftBuffer.data());
                const float* src =
                    useResampled ? resampledIRs[i].getReadPointer (ch) : irs[i].getReadPointer (ch);
                juce::FloatVectorOperations::copy (inOut, src, irLength);
                juce::FloatVectorOperations::clear (inOut + irLength,
                                                    fftLength - irLength); // zero padding
                fft->performRealOnlyForwardTransform (inOut);
                juce::FloatVectorOperations::copy (irsFrequencyDomain[i].getWritePointer (ch),
                                                   inOut,
                                                   2 * (fftLength / 2 + 1));
            }
        }

        isFirstFFT = false;
    }

    lastSampleRate = sampleRate;
}

//==============================================================================
bool HRIRConvolverAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* HRIRConvolverAudioProcessor::createEditor()
{
    return new HRIRConvolverAudioProcessorEditor (*this, parameters);
}

//==============================================================================
void HRIRConvolverAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();

    auto oscConfig = state.getOrCreateChildWithName ("OSCConfig", nullptr);
    oscConfig.copyPropertiesFrom (oscParameterInterface.getConfig(), nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void HRIRConvolverAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (parameters.state.getType()))
        {
            parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
            if (parameters.state.hasProperty ("OSCPort")) // legacy
            {
                oscParameterInterface.getOSCReceiver().connect (
                    parameters.state.getProperty ("OSCPort", juce::var (-1)));
                parameters.state.removeProperty ("OSCPort", nullptr);
            }

            auto oscConfig = parameters.state.getChildWithName ("OSCConfig");
            if (oscConfig.isValid())
                oscParameterInterface.setConfig (oscConfig);
        }
}

void HRIRConvolverAudioProcessor::timerCallback()
{
    if (*syncChannel > 0.5f)
    {
        int ch = (int) *syncChannel - 1;
        bool sRoom (*syncRoomSize >= 0.5f);
        bool sListener (*syncListener >= 0.5f);
        bool sListenerOrientation (*syncListenerOrientation >= 0.5f);

        RoomParams& roomParam = sharedParams.get().rooms.getReference (ch);

        if (sRoom)
        {
            if (roomParam.validRoomData)
            {
                readingSharedParams = true;
                parameters.getParameter ("roomX")->setValueNotifyingHost (
                    parameters.getParameterRange ("roomX").convertTo0to1 (roomParam.roomX));
                parameters.getParameter ("roomY")->setValueNotifyingHost (
                    parameters.getParameterRange ("roomY").convertTo0to1 (roomParam.roomY));
                parameters.getParameter ("roomZ")->setValueNotifyingHost (
                    parameters.getParameterRange ("roomZ").convertTo0to1 (roomParam.roomZ));
                readingSharedParams = false;
            }
            else
            {
                roomParam.roomX = *roomX;
                roomParam.roomY = *roomY;
                roomParam.roomZ = *roomZ;
                roomParam.validRoomData = true;
            }
        }
        if (sListener)
        {
            if (roomParam.validListenerData)
            {
                readingSharedParams = true;
                parameters.getParameter ("listenerX")
                    ->setValueNotifyingHost (parameters.getParameterRange ("listenerX")
                                                 .convertTo0to1 (roomParam.listenerX));
                parameters.getParameter ("listenerY")
                    ->setValueNotifyingHost (parameters.getParameterRange ("listenerY")
                                                 .convertTo0to1 (roomParam.listenerY));
                parameters.getParameter ("listenerZ")
                    ->setValueNotifyingHost (parameters.getParameterRange ("listenerZ")
                                                 .convertTo0to1 (roomParam.listenerZ));
                readingSharedParams = false;
            }
            else
            {
                roomParam.listenerX = *listenerX;
                roomParam.listenerY = *listenerY;
                roomParam.listenerZ = *listenerZ;
                roomParam.validListenerData = true;
            }
        }
        if (sListenerOrientation)
        {
            if (roomParam.validListenerData)
            {
                readingSharedParams = true;
                parameters.getParameter ("listenerYaw")
                    ->setValueNotifyingHost (parameters.getParameterRange ("listenerYaw")
                                                 .convertTo0to1 (roomParam.listenerYaw));
                parameters.getParameter ("listenerPitch")
                    ->setValueNotifyingHost (parameters.getParameterRange ("listenerPitch")
                                                 .convertTo0to1 (roomParam.listenerPitch));
                parameters.getParameter ("listenerRoll")
                    ->setValueNotifyingHost (parameters.getParameterRange ("listenerRoll")
                                                 .convertTo0to1 (roomParam.listenerRoll));
                readingSharedParams = false;
            }
            else
            {
                roomParam.listenerYaw = *listenerYaw;
                roomParam.listenerPitch = *listenerPitch;
                roomParam.listenerRoll = *listenerRoll;
                roomParam.validListenerOrientationData = true;
            }
        }
    }
}

const int HRIRConvolverAudioProcessor::findNearestHRIRDirectionIndex (float x_norm,
                                                                      float y_norm,
                                                                      float z_norm)
{
    if (useLinearIndex)
    {
        float x = std::clamp (x_norm, -1.0f, 1.0f);
        float y = std::clamp (y_norm, -1.0f, 1.0f);
        float z = std::clamp (z_norm, -1.0f, 1.0f);

        float target_azi = std::atan2 (y, x) * 180.0f / juce::MathConstants<float>::pi;
        if (isnan (target_azi))
            target_azi = 0.0f;
        if (target_azi < 0.0f)
            target_azi += 360.0f;
        target_azi = std::clamp (target_azi, 0.0f, 359.0f);
        jassert (target_azi >= 0.0f && target_azi < 360.0f);

        float target_ele = std::asin (z) * 180.0f / juce::MathConstants<float>::pi;
        if (isnan (target_ele))
            target_ele = 0.0f;
        target_ele = std::clamp (target_ele, -88.0f, 88.0f);
        jassert (target_ele >= -88.0f && target_ele <= 88.0f);

        const float num_ele = 44 + 44 + 1;
        const float max_ele = 88.0f;

        const float azi_res = 2.0f;
        const float ele_res = 2.0f;
        int idx3d = static_cast<int> (std::floor (target_azi / azi_res) * num_ele
                                      + std::round ((max_ele - target_ele) / ele_res));

        jassert (idx3d >= 0 && idx3d <= numHRIRs - 1);
        return idx3d;
    }
    else
    {
        for (int i = 0; i < numHRIRs; i++)
        {
            directionDotProducts[i] = x_norm * HRIR_FULL2DEG_XYZ[i][0]
                                      + y_norm * HRIR_FULL2DEG_XYZ[i][1]
                                      + z_norm * HRIR_FULL2DEG_XYZ[i][2];
        }

        // find the maximum dot product
        auto it = max_element (std::begin (directionDotProducts), std::end (directionDotProducts));
        // return the integer index of the max value
        return std::distance (directionDotProducts.begin(), it);
    }
}

juce::Vector3D<float>
    HRIRConvolverAudioProcessor::rotateVectorYPR (juce::Vector3D<float> inputVector,
                                                  float yaw,
                                                  float pitch,
                                                  float roll,
                                                  RotationSequence rotationOrder)
{
    float alpha = yaw;
    float beta = pitch;
    float gamma = roll;

    float x = inputVector.x;
    float y = inputVector.y;
    float z = inputVector.z;

    float cosAlpha = cos (alpha);
    float sinAlpha = sin (alpha);
    float cosBeta = cos (beta);
    float sinBeta = sin (beta);
    float cosGamma = cos (gamma);
    float sinGamma = sin (gamma);

    float rot_x = x;
    float rot_y = y;
    float rot_z = z;

    if (rotationOrder == RotationSequence::RollPitchYaw)
    {
        // Intrinsic: x - y' - z'' equal to Extrinsic: z - y - x
        rot_x = cosAlpha * cosBeta * x + (cosAlpha * sinBeta * sinGamma - sinAlpha * cosGamma) * y
                + (cosAlpha * sinBeta * cosGamma + sinAlpha * sinGamma) * z;
        rot_y = sinAlpha * cosBeta * x + (sinAlpha * sinBeta * sinGamma + cosAlpha * cosGamma) * y
                + (sinAlpha * sinBeta * cosGamma - cosAlpha * sinGamma) * z;
        rot_z = -sinBeta * x + cosBeta * sinGamma * y + cosBeta * cosGamma * z;
    }
    if (rotationOrder == RotationSequence::YawPitchRoll)
    {
        // Intrinsic: z - y' - x'' equal to Extrinsic: x - y - z
        rot_x = cosAlpha * cosBeta * x - cosBeta * sinAlpha * y + sinBeta * z;
        rot_y = (sinAlpha * cosGamma + cosAlpha * sinBeta * sinGamma) * x
                + (cosAlpha * cosGamma - sinAlpha * sinBeta * sinGamma) * y
                - cosBeta * sinGamma * z;
        rot_z = (sinAlpha * sinGamma - cosAlpha * sinBeta * cosGamma) * x
                + (cosAlpha * sinGamma + sinAlpha * sinBeta * cosGamma) * y
                + cosBeta * cosGamma * z;
    }

    juce::Vector3D<float> rotatedVector (rot_x, rot_y, rot_z);

    return rotatedVector;
}

void HRIRConvolverAudioProcessor::limitMovingSpeedSourceListener (const float maxSpeed)
{
    //===== LIMIT MOVING SPEED OF SOURCE AND LISTENER ===============================
    const float sampleRate = getSampleRate();
    const int L = getBlockSize();

    const float rX = *roomX;
    const float rY = *roomY;
    const float rZ = *roomZ;

    const float rXHalfBound = rX / 2 - 0.1f;
    const float rYHalfBound = rY / 2 - 0.1f;
    const float rZHalfBound = rZ / 2 - 0.1f;
    const float maxDist = maxSpeed / sampleRate * L;

    const juce::Vector3D<float> targetSourcePos (*sourceX, *sourceY, *sourceZ);
    const auto sourcePosDiff = targetSourcePos - sourcePos;
    const float sourcePosDiffLength = sourcePosDiff.length();

    if (sourcePosDiffLength > maxDist)
        sourcePos += sourcePosDiff * maxDist / sourcePosDiffLength;
    else
        sourcePos = targetSourcePos;

    sourcePos = juce::Vector3D<float> (juce::jlimit (-rXHalfBound, rXHalfBound, sourcePos.x),
                                       juce::jlimit (-rYHalfBound, rYHalfBound, sourcePos.y),
                                       juce::jlimit (-rZHalfBound, rZHalfBound, sourcePos.z));

    const juce::Vector3D<float> listenerSourcePos (*listenerX, *listenerY, *listenerZ);
    const auto listenerPosDiff = listenerSourcePos - listenerPos;
    const float listenerPosDiffLength = listenerPosDiff.length();

    if (listenerPosDiffLength > maxDist)
        listenerPos += listenerPosDiff * maxDist / listenerPosDiffLength;
    else
        listenerPos = listenerSourcePos;

    listenerPos = juce::Vector3D<float> (juce::jlimit (-rXHalfBound, rXHalfBound, listenerPos.x),
                                         juce::jlimit (-rYHalfBound, rYHalfBound, listenerPos.y),
                                         juce::jlimit (-rZHalfBound, rZHalfBound, listenerPos.z));
}

void HRIRConvolverAudioProcessor::limitMinimumDistanceSourceListener (const float minDistance)
{
    auto difPos = sourcePos - listenerPos;
    const auto length = difPos.length();
    if (length == 0.0)
        sourcePos =
            listenerPos
            - sourcePos * minDistance / sourcePos.length(); //Vector3D<float> (0.1f, 0.0f, 0.0f);
    else if (length < minDistance)
        sourcePos = listenerPos + difPos * minDistance / length;
}

void HRIRConvolverAudioProcessor::decodeDirectivitySignalToMono (
    juce::AudioBuffer<float>& buffer,
    juce::AudioBuffer<float>& monoBuffer,
    float x_norm,
    float y_norm,
    float z_norm)
{
    float sh[64];
    const int directivityOrder = input.getOrder();
    const int maxNChIn = juce::jmin (buffer.getNumChannels(), input.getNumberOfChannels());

    SHEval (directivityOrder, x_norm, y_norm, z_norm, sh, false);
    const int nCh = juce::jmin (buffer.getNumChannels(), maxNChIn);
    const int numSamples = buffer.getNumSamples();

    if (*useSN3D >= 0.5f)
        juce::FloatVectorOperations::multiply (sh, sh, sn3d2n3d, maxNChIn);
    // Actual dot product decoding
    monoBuffer.clear();
    for (int i = 0; i < nCh; i++)
    {
        monoBuffer
            .addFromWithRamp (0, 0, buffer.getReadPointer (i), numSamples, previousSH[i], sh[i]);
    }
    juce::FloatVectorOperations::copy (previousSH, sh, maxNChIn);
}

//==============================================================================
std::vector<std::unique_ptr<juce::RangedAudioParameter>>
    HRIRConvolverAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "directivityOrderSetting",
        "Input Directivity Order",
        "",
        juce::NormalisableRange<float> (0.0f, 8.0f, 1.0f),
        1.0f,
        [] (float value) {
            if (value >= 0.5f && value < 1.5f)
                return "0th";
            else if (value >= 1.5f && value < 2.5f)
                return "1st";
            else if (value >= 2.5f && value < 3.5f)
                return "2nd";
            else if (value >= 3.5f && value < 4.5f)
                return "3rd";
            else if (value >= 4.5f && value < 5.5f)
                return "4th";
            else if (value >= 5.5f && value < 6.5f)
                return "5th";
            else if (value >= 6.5f && value < 7.5f)
                return "6th";
            else if (value >= 7.5f)
                return "7th";
            else
                return "Auto";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "inputIsSN3D",
        "Input Directivity Normalization",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value) {
            if (value >= 0.5f)
                return "SN3D";
            else
                return "N3D";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "orderSetting",
        "Output Ambisonics Order",
        "",
        juce::NormalisableRange<float> (0.0f, 8.0f, 1.0f),
        0.0f,
        [] (float value) {
            if (value >= 0.5f && value < 1.5f)
                return "0th";
            else if (value >= 1.5f && value < 2.5f)
                return "1st";
            else if (value >= 2.5f && value < 3.5f)
                return "2nd";
            else if (value >= 3.5f && value < 4.5f)
                return "3rd";
            else if (value >= 4.5f && value < 5.5f)
                return "4th";
            else if (value >= 5.5f && value < 6.5f)
                return "5th";
            else if (value >= 6.5f && value < 7.5f)
                return "6th";
            else if (value >= 7.5f)
                return "7th";
            else
                return "Auto";
        },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "useSN3D",
        "Normalization",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value) {
            if (value >= 0.5f)
                return "SN3D";
            else
                return "N3D";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "roomX",
        "room size x",
        "m",
        juce::NormalisableRange<float> (1.0f, 30.0f, 0.01f),
        10.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "roomY",
        "room size y",
        "m",
        juce::NormalisableRange<float> (1.0f, 30.0f, 0.01f),
        11.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "roomZ",
        "room size z",
        "m",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.01f),
        7.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "sourceX",
        "source position x",
        "m",
        juce::NormalisableRange<float> (-15.0f, 15.0f, 0.001f),
        1.0f,
        [] (float value) { return juce::String (value, 3); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "sourceY",
        "source position y",
        "m",
        juce::NormalisableRange<float> (-15.0f, 15.0f, 0.001f),
        1.0f,
        [] (float value) { return juce::String (value, 3); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "sourceZ",
        "source position z",
        "m",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.001f),
        -1.0f,
        [] (float value) { return juce::String (value, 3); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "listenerX",
        "listener position x",
        "m",
        juce::NormalisableRange<float> (-15.0f, 15.0f, 0.001f),
        -1.0f,
        [] (float value) { return juce::String (value, 3); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "listenerY",
        "listener position y",
        "m",
        juce::NormalisableRange<float> (-15.0f, 15.0f, 0.001f),
        -1.0f,
        [] (float value) { return juce::String (value, 3); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "listenerZ",
        "listener position z",
        "m",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.001f),
        -1.0f,
        [] (float value) { return juce::String (value, 3); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "listenerYaw",
        "listener yaw angle",
        juce::CharPointer_UTF8 (R"(°)"),
        juce::NormalisableRange<float> (-180.0f, 180.0f, 0.01f),
        0.0,
        [] (float value) { return juce::String (value, 2); },
        nullptr,
        true));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "listenerPitch",
        "listener pitch angle",
        juce::CharPointer_UTF8 (R"(°)"),
        juce::NormalisableRange<float> (-180.0f, 180.0f, 0.01f),
        0.0,
        [] (float value) { return juce::String (value, 2); },
        nullptr,
        true));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "listenerRoll",
        "listener roll angle",
        juce::CharPointer_UTF8 (R"(°)"),
        juce::NormalisableRange<float> (-180.0f, 180.0f, 0.01f),
        0.0,
        [] (float value) { return juce::String (value, 2); },
        nullptr,
        true));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "rotationSequence",
        "rotation sequence",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        0.0f,
        [] (float value) {
            if (value >= 0.5f)
                return "RollPitchYaw";
            else
                return "YawPitchRoll";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "syncChannel",
        "Synchronize to Channel",
        "",
        juce::NormalisableRange<float> (0.0f, 4.0f, 1.0f),
        0.0f,
        [] (float value) {
            if (value >= 0.5f && value < 1.5f)
                return "Channel 1";
            else if (value >= 1.5f && value < 2.5f)
                return "Channel 2";
            else if (value >= 2.5f && value < 3.5f)
                return "Channel 3";
            else if (value >= 3.5f)
                return "Channel 4";
            else
                return "None";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "syncRoomSize",
        "Synchronize Room Dimensions",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value) {
            if (value >= 0.5f)
                return "YES";
            else
                return "NO";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "syncListener",
        "Synchronize Listener Position",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value) {
            if (value >= 0.5f)
                return "YES";
            else
                return "NO";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "syncListenerOrientation",
        "Synchronize Listener Orientation",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value) {
            if (value >= 0.5f)
                return "YES";
            else
                return "NO";
        },
        nullptr));

    return params;
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HRIRConvolverAudioProcessor();
}
