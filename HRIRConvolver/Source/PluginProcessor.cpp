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
    initializeReflectionList();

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
    numRefl = parameters.getRawParameterValue ("numRefl");
    reflCoeff = parameters.getRawParameterValue ("reflCoeff");

    syncChannel = parameters.getRawParameterValue ("syncChannel");
    syncRoomSize = parameters.getRawParameterValue ("syncRoomSize");
    syncReflection = parameters.getRawParameterValue ("syncReflection");
    syncListener = parameters.getRawParameterValue ("syncListener");

    renderDirectPath = parameters.getRawParameterValue ("renderDirectPath");
    directPathZeroDelay = parameters.getRawParameterValue ("directPathZeroDelay");
    directPathUnityGain = parameters.getRawParameterValue ("directPathUnityGain");

    lowShelfFreq = parameters.getRawParameterValue ("lowShelfFreq");
    lowShelfGain = parameters.getRawParameterValue ("lowShelfGain");
    highShelfFreq = parameters.getRawParameterValue ("highShelfFreq");
    highShelfGain = parameters.getRawParameterValue ("highShelfGain");

    wallAttenuationFront = parameters.getRawParameterValue ("wallAttenuationFront");
    wallAttenuationBack = parameters.getRawParameterValue ("wallAttenuationBack");
    wallAttenuationLeft = parameters.getRawParameterValue ("wallAttenuationLeft");
    wallAttenuationRight = parameters.getRawParameterValue ("wallAttenuationRight");
    wallAttenuationCeiling = parameters.getRawParameterValue ("wallAttenuationCeiling");
    wallAttenuationFloor = parameters.getRawParameterValue ("wallAttenuationFloor");

    parameters.addParameterListener ("directivityOrderSetting", this);
    parameters.addParameterListener ("orderSetting", this);
    parameters.addParameterListener ("lowShelfFreq", this);
    parameters.addParameterListener ("lowShelfGain", this);
    parameters.addParameterListener ("highShelfFreq", this);
    parameters.addParameterListener ("highShelfGain", this);
    parameters.addParameterListener ("reflCoeff", this);
    parameters.addParameterListener ("numRefl", this);
    parameters.addParameterListener ("listenerX", this);
    parameters.addParameterListener ("listenerY", this);
    parameters.addParameterListener ("listenerZ", this);
    parameters.addParameterListener ("sourceX", this);
    parameters.addParameterListener ("sourceY", this);
    parameters.addParameterListener ("sourceZ", this);
    parameters.addParameterListener ("roomX", this);
    parameters.addParameterListener ("roomY", this);
    parameters.addParameterListener ("roomZ", this);

    parameters.addParameterListener ("wallAttenuationFront", this);
    parameters.addParameterListener ("wallAttenuationBack", this);
    parameters.addParameterListener ("wallAttenuationLeft", this);
    parameters.addParameterListener ("wallAttenuationRight", this);
    parameters.addParameterListener ("wallAttenuationCeiling", this);
    parameters.addParameterListener ("wallAttenuationFloor", this);

    for (int i = 0; i < numHRIRs; ++i)
    {
        irs[i].setSize (2, irLength);
        irs[i].copyFrom (0, 0, HRIR_FULL2DEG_LEFT[i], irLength);
        irs[i].copyFrom (1, 0, HRIR_FULL2DEG_RIGHT[i], irLength);
        //irs[i].applyGain (0.3f);
    }

    directionDotProducts.resize (numHRIRs);

    _numRefl = 0;

    sourcePos = juce::Vector3D<float> (*sourceX, *sourceY, *sourceZ);
    listenerPos = juce::Vector3D<float> (*listenerX, *listenerY, *listenerZ);

    for (int i = 0; i < nImgSrc; ++i)
    {
        oldDelay[i] = 44100 / 343.2f * interpMult; //init oldRadius
        allGains[i] = 0.0f;
        juce::FloatVectorOperations::clear (SHcoeffsOld[i], 64);
        juce::FloatVectorOperations::clear ((float*) &SHsampleOld[i], 64);
    }

    lowShelfCoefficients = IIR::Coefficients<float>::makeLowShelf (
        48000,
        *lowShelfFreq,
        0.707f,
        juce::Decibels::decibelsToGain (lowShelfGain->load()));
    highShelfCoefficients = IIR::Coefficients<float>::makeHighShelf (
        48000,
        *highShelfFreq,
        0.707f,
        juce::Decibels::decibelsToGain (highShelfGain->load()));

    lowShelfArray.clear();
    highShelfArray.clear();

    for (int o = 0; o < maxOrderImgSrc; ++o)
    {
        lowShelfArray.add (new juce::OwnedArray<IIR::Filter<IIRfloat>>);
        highShelfArray.add (new juce::OwnedArray<IIR::Filter<IIRfloat>>);
        for (int i = 0; i < 16; ++i)
        {
            lowShelfArray[o]->add (new IIR::Filter<IIRfloat> (lowShelfCoefficients));
            highShelfArray[o]->add (new IIR::Filter<IIRfloat> (highShelfCoefficients));
        }
    }

    startTimer (50);
}

HRIRConvolverAudioProcessor::~HRIRConvolverAudioProcessor()
{
}

//==============================================================================
void HRIRConvolverAudioProcessor::initializeReflectionList()
{
    reflectionList.clear(); // just to be save

    for (int i = 0; i < nImgSrc; ++i)
    {
        const int x = reflList[i][0];
        const int y = reflList[i][1];
        const int z = reflList[i][2];
        const int order = reflList[i][3];

        int xPosRefl = 0;
        int xNegRefl = 0;
        int yPosRefl = 0;
        int yNegRefl = 0;
        int zPosRefl = 0;
        int zNegRefl = 0;

        for (int i = x; i != 0;)
        {
            if (i > 0)
            {
                --i;
                ++xPosRefl;
            }
            else
            {
                ++i;
                ++xNegRefl;
            }

            i *= -1;
        }

        for (int i = y; i != 0;)
        {
            if (i > 0)
            {
                --i;
                ++yPosRefl;
            }
            else
            {
                ++i;
                ++yNegRefl;
            }

            i *= -1;
        }

        for (int i = z; i != 0;)
        {
            if (i > 0)
            {
                --i;
                ++zPosRefl;
            }
            else
            {
                ++i;
                ++zNegRefl;
            }

            i *= -1;
        }

        reflectionList.add (new ReflectionProperty { x,
                                                     y,
                                                     z,
                                                     order,
                                                     xPosRefl,
                                                     xNegRefl,
                                                     yPosRefl,
                                                     yNegRefl,
                                                     zPosRefl,
                                                     zNegRefl });
        //        DBG (xPosRefl << " " << xNegRefl << " " << yPosRefl << " " << yNegRefl << " " << zPosRefl << " " << zNegRefl);
    }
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
    dist2smpls =
        sampleRate / 343.2f * interpMult; //factor 128 is a small hack for Lagrange lookuptable

    checkInputAndOutput (this, *directivityOrderSetting, *orderSetting, true);

    readOffset = 0;
    bufferReadIdx = 0;

    interleavedData.clear();

    for (int i = 0; i < 16; ++i)
    {
        for (int o = 0; o < maxOrderImgSrc; ++o)
        {
            lowShelfArray[o]->getUnchecked (i)->reset (IIRfloat (0.0f));
            highShelfArray[o]->getUnchecked (i)->reset (IIRfloat (0.0f));
        }

        interleavedData.add (
            new juce::dsp::AudioBlock<IIRfloat> (interleavedBlockData[i], 1, samplesPerBlock));
        //interleavedData.getLast()->clear(); // broken in JUCE 5.4.5
        clear (*interleavedData.getLast());
    }

    zero = juce::dsp::AudioBlock<float> (zeroData, IIRfloat_elements, samplesPerBlock);
    zero.clear();

    updateFv = true;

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

    calculateImageSourcePositions (rX, rY, rZ);

    for (int q = 0; q < nImgSrc; ++q)
        oldDelay[q] = mRadius[q] * dist2smpls;

    updateFilterCoefficients (sampleRate);
}

void HRIRConvolverAudioProcessor::releaseResources()
{
}

void HRIRConvolverAudioProcessor::parameterChanged (const juce::String& parameterID, float newValue)
{
    if (parameterID == "orderSetting" || parameterID == "directivityOrderSetting")
        userChangedIOSettings = true;
    else if (parameterID == "reflCoeff")
    {
        updateFv = true;
    }
    else if (parameterID == "lowShelfFreq" || parameterID == "lowShelfGain"
             || parameterID == "highShelfFreq" || parameterID == "highShelfGain")
        userChangedFilterSettings = true;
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
        bool sReflections (*syncReflection >= 0.5f);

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
        else if (sReflections
                 && (parameterID == "reflCoeff" || parameterID == "numRefl"
                     || parameterID == "lowShelfFreq" || parameterID == "lowShelfGain"
                     || parameterID == "highShelfFreq" || parameterID == "highShelfGain"
                     || parameterID == "wallAttenuationFront"
                     || parameterID == "wallAttenuationBack" || parameterID == "wallAttenuationLeft"
                     || parameterID == "wallAttenuationRight"
                     || parameterID == "wallAttenuationCeiling"
                     || parameterID == "wallAttenuationFloor"))
        {
            roomParam.reflCoeff = *reflCoeff;
            roomParam.numRefl = *numRefl;
            roomParam.lowShelfFreq = *lowShelfFreq;
            roomParam.lowShelfGain = *lowShelfGain;
            roomParam.highShelfFreq = *highShelfFreq;
            roomParam.highShelfGain = *highShelfGain;
            roomParam.wallAttenuationFront = *wallAttenuationFront;
            roomParam.wallAttenuationBack = *wallAttenuationBack;
            roomParam.wallAttenuationLeft = *wallAttenuationLeft;
            roomParam.wallAttenuationRight = *wallAttenuationRight;
            roomParam.wallAttenuationCeiling = *wallAttenuationCeiling;
            roomParam.wallAttenuationFloor = *wallAttenuationFloor;

            roomParam.validReflectionData = true;
        }
    }
}

void HRIRConvolverAudioProcessor::updateFilterCoefficients (double sampleRate)
{
    const auto lowFreq = juce::jmin (static_cast<float> (0.5 * sampleRate), lowShelfFreq->load());
    *lowShelfCoefficients = *IIR::Coefficients<float>::makeLowShelf (
        sampleRate,
        lowFreq,
        0.707f,
        juce::Decibels::decibelsToGain (lowShelfGain->load()));

    const auto highFreq = juce::jmin (static_cast<float> (0.5 * sampleRate), highShelfFreq->load());
    *highShelfCoefficients = *IIR::Coefficients<float>::makeHighShelf (
        sampleRate,
        highFreq,
        0.707f,
        juce::Decibels::decibelsToGain (highShelfGain->load()));

    userChangedFilterSettings = false;
    updateFv = true;
}

void HRIRConvolverAudioProcessor::calculateImageSourcePositions (const float t,
                                                                 const float b,
                                                                 const float h)
{
    for (int q = 0; q < nImgSrc; ++q)
    {
        const int m = reflectionList[q]->x;
        const int n = reflectionList[q]->y;
        const int o = reflectionList[q]->z;
        mx[q] = m * t + mSig[m & 1] * sourcePos.x - listenerPos.x;
        my[q] = n * b + mSig[n & 1] * sourcePos.y - listenerPos.y;
        mz[q] = o * h + mSig[o & 1] * sourcePos.z - listenerPos.z;

        mRadius[q] = sqrt (mx[q] * mx[q] + my[q] * my[q] + mz[q] * mz[q]);
        mx[q] /= mRadius[q];
        my[q] /= mRadius[q];
        mz[q] /= mRadius[q];

        jassert (mRadius[q] >= mRadius[0]);
        smx[q] = -mSig[m & 1] * mx[q];
        smy[q] = -mSig[n & 1] * my[q];
        smz[q] = -mSig[o & 1] * mz[q];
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
    float x_norm = x / norm;
    float y_norm = y / norm;
    float z_norm = z / norm;
    juce::Vector3D<float> targetDirection (x_norm, y_norm, z_norm);

    // Decode input directivity signal in buffer to mono signal in buffer[0]
    decodeDirectivitySignalToMono (buffer, monoBuffer, x_norm, y_norm, z_norm);

    // Apply smooth distance gain to mono signal
    float distanceGain = 1 / norm;
    monoBuffer.applyGainRamp (0, 0, blockSize, previousDistanceGain, distanceGain);
    previousDistanceGain = distanceGain;

    // Find HRIR nearest to x,y,z and convolve mono signal to stereo output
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

    for (int i = 0; i < numSubBlocks; i++)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            juce::FloatVectorOperations::copy (buffer.getWritePointer (ch) + i * subBlockSize,
                                               binauralOutBuffer[i].getReadPointer (ch),
                                               subBlockSize);
        }
    }

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
}

void HRIRConvolverAudioProcessor::processSubBlock (int subIdx, int targetHRIR)
{
    const int L = subBlockSize;
    const int overlap = irLengthMinusOne; // equals overlapBuffer.getNumSamples();
    const int copyL = juce::jmin (L, overlap); // copy max L samples of the overlap data
    const int nZeros = fftLength - L;

    // prepare FFT convolution
    juce::FloatVectorOperations::copy (reinterpret_cast<float*> (fftBuffer.data()),
                                       monoBuffer.getReadPointer (0) + subIdx * L,
                                       L);
    juce::FloatVectorOperations::clear (reinterpret_cast<float*> (fftBuffer.data()) + L, nZeros);
    fft->performRealOnlyForwardTransform (reinterpret_cast<float*> (fftBuffer.data()));
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto hrir_fft = reinterpret_cast<const std::complex<float>*> (
            irsFrequencyDomain[targetHRIR].getReadPointer (ch));
        // FFT convolution for left and right ear signals
        for (int i = 0; i < fftLength / 2 + 1; ++i)
        {
            outputBuffer[ch][i] = fftBuffer[i] * hrir_fft[i];
        }

        // iFFT and copy + overlap-add to processBlock return buffer
        fft->performRealOnlyInverseTransform (reinterpret_cast<float*> (outputBuffer[ch].data()));
        juce::FloatVectorOperations::copy (binauralOutBuffer[subIdx].getWritePointer (ch),
                                           reinterpret_cast<float*> (outputBuffer[ch].data()),
                                           L);
        juce::FloatVectorOperations::add (binauralOutBuffer[subIdx].getWritePointer (ch),
                                          overlapBuffer.getReadPointer (ch),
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
        }
    }
    else
    {
        // L > irLengthMinusOne
        for (int ch = 0; ch < 2; ++ch)
        {
            // Copy new overlap samples
            juce::FloatVectorOperations::copy (overlapBuffer.getWritePointer (ch),
                                               reinterpret_cast<float*> (outputBuffer[ch].data())
                                                   + L,
                                               overlap);
        }
    }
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
    irLength = 128;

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

    if (prevFftLength != fftLength || isFirstFFT || sampleRate != lastSampleRate)
    {
        const int fftOrder = std::log2 (fftLength);

        fft = std::make_unique<juce::dsp::FFT> (fftOrder);

        fftBuffer.resize (fftLength);
        outputBuffer[0].resize (fftLength);
        outputBuffer[1].resize (fftLength);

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
        bool sReflections (*syncReflection >= 0.5f);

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
        if (sReflections)
        {
            if (roomParam.validReflectionData)
            {
                readingSharedParams = true;
                parameters.getParameter ("reflCoeff")
                    ->setValueNotifyingHost (parameters.getParameterRange ("reflCoeff")
                                                 .convertTo0to1 (roomParam.reflCoeff));
                parameters.getParameter ("numRefl")->setValueNotifyingHost (
                    parameters.getParameterRange ("numRefl").convertTo0to1 (roomParam.numRefl));
                parameters.getParameter ("lowShelfFreq")
                    ->setValueNotifyingHost (parameters.getParameterRange ("lowShelfFreq")
                                                 .convertTo0to1 (roomParam.lowShelfFreq));
                parameters.getParameter ("lowShelfGain")
                    ->setValueNotifyingHost (parameters.getParameterRange ("lowShelfGain")
                                                 .convertTo0to1 (roomParam.lowShelfGain));
                parameters.getParameter ("highShelfFreq")
                    ->setValueNotifyingHost (parameters.getParameterRange ("highShelfFreq")
                                                 .convertTo0to1 (roomParam.highShelfFreq));
                parameters.getParameter ("highShelfGain")
                    ->setValueNotifyingHost (parameters.getParameterRange ("highShelfGain")
                                                 .convertTo0to1 (roomParam.highShelfGain));

                parameters.getParameter ("wallAttenuationFront")
                    ->setValueNotifyingHost (parameters.getParameterRange ("wallAttenuationFront")
                                                 .convertTo0to1 (roomParam.wallAttenuationFront));
                parameters.getParameter ("wallAttenuationBack")
                    ->setValueNotifyingHost (parameters.getParameterRange ("wallAttenuationBack")
                                                 .convertTo0to1 (roomParam.wallAttenuationBack));
                parameters.getParameter ("wallAttenuationLeft")
                    ->setValueNotifyingHost (parameters.getParameterRange ("wallAttenuationLeft")
                                                 .convertTo0to1 (roomParam.wallAttenuationLeft));
                parameters.getParameter ("wallAttenuationRight")
                    ->setValueNotifyingHost (parameters.getParameterRange ("wallAttenuationRight")
                                                 .convertTo0to1 (roomParam.wallAttenuationRight));
                parameters.getParameter ("wallAttenuationCeiling")
                    ->setValueNotifyingHost (parameters.getParameterRange ("wallAttenuationCeiling")
                                                 .convertTo0to1 (roomParam.wallAttenuationCeiling));
                parameters.getParameter ("wallAttenuationFloor")
                    ->setValueNotifyingHost (parameters.getParameterRange ("wallAttenuationFloor")
                                                 .convertTo0to1 (roomParam.wallAttenuationFloor));
                readingSharedParams = false;
            }
            else
            {
                roomParam.reflCoeff = *reflCoeff;
                roomParam.numRefl = *numRefl;
                roomParam.lowShelfFreq = *lowShelfFreq;
                roomParam.lowShelfGain = *lowShelfGain;
                roomParam.highShelfFreq = *highShelfFreq;
                roomParam.highShelfGain = *highShelfGain;
                roomParam.validReflectionData = true;
            }
        }
    }
}

const int HRIRConvolverAudioProcessor::findNearestHRIRDirectionIndex (float x_norm,
                                                                      float y_norm,
                                                                      float z_norm)
{
    for (int i = 0; i < numHRIRs; i++)
    {
        directionDotProducts[i] = x_norm * HRIR_FULL2DEG_XYZ[i][0]
                                  + y_norm * HRIR_FULL2DEG_XYZ[i][1]
                                  + z_norm * HRIR_FULL2DEG_XYZ[i][2];
    }

    auto it = max_element (std::begin (directionDotProducts), std::end (directionDotProducts));
    return std::distance (directionDotProducts.begin(), it);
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
        [] (float value)
        {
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
        [] (float value)
        {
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
        [] (float value)
        {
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
        [] (float value)
        {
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
        "numRefl",
        "number of reflections",
        "",
        juce::NormalisableRange<float> (0.0f, nImgSrc - 1, 1.0f),
        33.0f,
        [] (float value) { return juce::String ((int) value); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "lowShelfFreq",
        "LowShelf Frequency",
        "Hz",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.2f),
        100.0,
        [] (float value) { return juce::String ((int) value); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "lowShelfGain",
        "LowShelf Gain",
        "dB",
        juce::NormalisableRange<float> (-15.0f, 5.0f, 0.1f),
        -5.0f,
        [] (float value) { return juce::String (value, 1); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "highShelfFreq",
        "HighShelf Frequency",
        "Hz",
        juce::NormalisableRange<float> (20., 20000.0f, 1.0f, 0.2f),
        8000.0,
        [] (float value) { return juce::String ((int) value); },
        nullptr));
    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "highShelfGain",
        "HighShelf Gain",
        "dB",
        juce::NormalisableRange<float> (-15.0f, 5.0f, 0.1f),
        -5.0f,
        [] (float value) { return juce::String (value, 1); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "reflCoeff",
        "Reflection Coefficient",
        "dB",
        juce::NormalisableRange<float> (-15.0f, 0.0f, 0.01f),
        -1.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "syncChannel",
        "Synchronize to Channel",
        "",
        juce::NormalisableRange<float> (0.0f, 4.0f, 1.0f),
        0.0f,
        [] (float value)
        {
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
        [] (float value)
        {
            if (value >= 0.5f)
                return "YES";
            else
                return "NO";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "syncReflection",
        "Synchronize Reflection Properties",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value)
        {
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
        [] (float value)
        {
            if (value >= 0.5f)
                return "YES";
            else
                return "NO";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "renderDirectPath",
        "Render Direct juce::Path",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        1.0f,
        [] (float value)
        {
            if (value >= 0.5f)
                return "YES";
            else
                return "NO";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "directPathZeroDelay",
        "Zero-Delay for Direct juce::Path",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        0.0f,
        [] (float value)
        {
            if (value >= 0.5f)
                return "ON";
            else
                return "OFF";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "directPathUnityGain",
        "Unity-Gain for Direct juce::Path",
        "",
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
        0.0f,
        [] (float value)
        {
            if (value >= 0.5f)
                return "ON";
            else
                return "OFF";
        },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "wallAttenuationFront",
        "Front wall attenuation",
        "dB",
        juce::NormalisableRange<float> (-50.0f, 0.0f, 0.01f, 3.0f),
        0.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "wallAttenuationBack",
        "Back wall attenuation",
        "dB",
        juce::NormalisableRange<float> (-50.0f, 0.0f, 0.01f, 3.0f),
        0.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "wallAttenuationLeft",
        "Left wall attenuation",
        "dB",
        juce::NormalisableRange<float> (-50.0f, 0.0f, 0.01f, 3.0f),
        0.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "wallAttenuationRight",
        "Right wall attenuation",
        "dB",
        juce::NormalisableRange<float> (-50.0f, 0.0f, 0.01f, 3.0f),
        0.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "wallAttenuationCeiling",
        "Ceiling attenuation",
        "dB",
        juce::NormalisableRange<float> (-50.0f, 0.0f, 0.01f, 3.0f),
        0.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    params.push_back (OSCParameterInterface::createParameterTheOldWay (
        "wallAttenuationFloor",
        "Floor attenuation",
        "dB",
        juce::NormalisableRange<float> (-50.0f, 0.0f, 0.01f, 3.0f),
        0.0f,
        [] (float value) { return juce::String (value, 2); },
        nullptr));

    return params;
}

inline void HRIRConvolverAudioProcessor::clear (juce::dsp::AudioBlock<IIRfloat>& ab)
{
    const int N = static_cast<int> (ab.getNumSamples()) * IIRfloat_elements;
    const int nCh = static_cast<int> (ab.getNumChannels());

    for (int ch = 0; ch < nCh; ++ch)
        juce::FloatVectorOperations::clear (reinterpret_cast<float*> (ab.getChannelPointer (ch)),
                                            N);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HRIRConvolverAudioProcessor();
}
