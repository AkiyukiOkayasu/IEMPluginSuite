/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Daniel Rudrich
 Copyright (c) 2017, 2018 - Institute of Electronic Music and Acoustics (IEM)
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

#include <fftw3.h>
using namespace dsp;

struct MatrixConvolutionInformation
{
    int numInputChannels = 0;
    int numOutputChannels = 0;
    int partitionSize = 0;
    int maxNumPartitions = 0;
    bool isValid = false;
    String name = "";
    String description = "";
};

class MatrixConvolution
{
private:
    class Worker
    {
    public:
        Worker() {};
        ~Worker() {};

        /*
         Init worker with a new IR of length numSamples and a partition size expectedBlocksize;
         */
        const int prepare (const float* irData, int irLength, const int expectedBlocksize, const float IRthreshold = 0.0000001f)
        {
            reset();

            // truncate IR values below threshold at the end of the impulse response
            while (irLength > 0 && abs (irData[irLength - 1]) < IRthreshold)
            {
                --irLength;
            }

            if (irLength == 0) // nothing to do, yay!
                return 0;

            if (expectedBlocksize == 0) // are you kidding me?
                return 0;

            // to be efficient, use a power-of-2 partition size
            partitionSize = nextPowerOfTwo (expectedBlocksize);
            numPartitions = static_cast<int> (ceil (static_cast<float> (irLength) / static_cast<float> (partitionSize)));
            fftSize = 2 * partitionSize;
            DBG ("MatConvWorker: irLength: " <<  irLength << " partitionSize: " << partitionSize << " numPartitions: " << numPartitions);

            // allocate IR memory
            for (int p = 0; p < numPartitions; ++p)
            {
                frequencyDomainPartitions.push_back (static_cast<fftwf_complex*> (fftwf_malloc (sizeof (fftwf_complex) * (fftSize / 2 + 1))));
            }

            // prepare fftw (malloc and plan)
            float* fftInput = static_cast<float*> (fftwf_malloc (sizeof(float) * fftSize));
            fftwf_complex* fftOutput = static_cast<fftwf_complex*> (fftwf_malloc (sizeof(fftwf_complex) * (fftSize / 2 + 1)));
            fftwf_plan forwardTransform = fftwf_plan_dft_r2c_1d (fftSize, fftInput, fftOutput, FFTW_ESTIMATE);

            // transform ir partitions
            int numSamplesLeft = irLength;

            for (int p = 0; p < numPartitions; ++p)
            {
                const int numRead = numSamplesLeft > partitionSize ? partitionSize : numSamplesLeft;

                // read partition from IR data
                FloatVectorOperations::copy (fftInput, irData + (p * partitionSize), numRead);

                // zero pad
                FloatVectorOperations::fill (fftInput + numRead, 0.0f, fftSize - numRead);

                // scale as forward+inverse will result in nFFT times the original amplitudes
                FloatVectorOperations::multiply (fftInput, 1.0f / fftSize, fftSize);

                // process forward transform
                fftwf_execute (forwardTransform);

                // copy transformed data
                FloatVectorOperations::copy (reinterpret_cast<float*> (frequencyDomainPartitions[p]), reinterpret_cast<float*> (fftOutput), fftSize + 2);

                numSamplesLeft -= numRead;
            }

            // release fftw (free and destroy)
            fftwf_free (fftInput);
            fftwf_free (fftOutput);
            fftwf_destroy_plan (forwardTransform);

            return numPartitions;
        }

        const int getNumPartitions()
        {
            return numPartitions;
        }

        const int getFftSize()
        {
            return fftSize;
        }

        void process (fftwf_complex* input, std::vector<fftwf_complex*>& outputs)
        {
            const int numSamples = fftSize / 2 + 1;
            for (int p = 0; p < numPartitions; ++p)
            {
                fftwf_complex* dest = outputs[p];
                const fftwf_complex* fact = frequencyDomainPartitions[p];
                for (int smpl = 0; smpl < numSamples; ++smpl)
                {
                    dest[smpl][0] += input[smpl][0] * fact[smpl][0] - input[smpl][1] * fact[smpl][1];
                    dest[smpl][1] += input[smpl][0] * fact[smpl][1] + input[smpl][1] * fact[smpl][0];
                }
            }
        };

        void reset()
        {
            numPartitions = 0;
            partitionSize = 0;
            fftSize = 0;

            // free complex partition memory
            for (auto iter = frequencyDomainPartitions.begin(); iter != frequencyDomainPartitions.end(); ++iter)
            {
                fftwf_free(*iter);
            }
            frequencyDomainPartitions.clear();
        }

    private:
        int numPartitions = 0;
        int partitionSize = 0;
        int fftSize = 0;
        std::vector<fftwf_complex*> frequencyDomainPartitions;
    };

    struct MatrixSize
    {
        int inputs = 0;
        int outputs = 0;
    };

public:
    MatrixConvolution() {};

    ~MatrixConvolution() {};

    void loadImpulseResponses()
    {
        workers.clear();

        // == create dummy IR for testing ==
        const int irLength = 40000;
        irBuffer.setSize (4, irLength);
        irBuffer.clear();
        irBufferSampleRate = 48000;

        float amp = 1.0f;
        for (int i = 0; i < irLength; i += 1000)
        {
            irBuffer.setSample (0, i, amp);
            irBuffer.setSample (2, i, 1 - amp);
            amp = amp * 0.9;
        }
        irBuffer.setSample (1, 0, 1.0);
        irBuffer.setSample (3, 0, 1.0);

        // dummy size
        matrixSize = {2, 2};

        irWasLoaded = true;


        // TODO this should become a separat method
        // create workers
        workers.resize (matrixSize.inputs);
        for (int i = 0; i < matrixSize.inputs; ++i)
        {
            workers[i].resize(matrixSize.outputs);
            for (int o = 0; o < matrixSize.outputs; ++o)
                workers[i][o].reset (new Worker());
        }

        // allocate memory for numPartitions matrix
        numPartitions.reset (new Matrix<int> (matrixSize.inputs, matrixSize.outputs));

        irBufferResampledSampleRate = -1;
        irBufferResampled.setSize(0, 0);

        irHasChanged = true;
        prepare (specs);
    }

    const MatrixConvolutionInformation getInfo()
    {
        MatrixConvolutionInformation info;
        info.numInputChannels = matrixSize.inputs;
        info.numOutputChannels = matrixSize.outputs;

        info.partitionSize = fftSize / 2;
        info.maxNumPartitions = maxNumPartitions;
        info.name = "DummyName";
        info.description = "This is a dummy description!";
        info.isValid = true;

        return info;
    }

    void prepare (const ProcessSpec& specs)
    {
        const bool blockSizeHasChanged = this->specs.maximumBlockSize != specs.maximumBlockSize;
        const bool sampleRateHasChanged = this->specs.sampleRate != specs.sampleRate;
        const bool numberOfChannelsHasChanged = this->specs.numChannels != specs.numChannels;

        this->specs = specs;

        if (! irWasLoaded)
            return;


        bool forwardImpulseResponses = false;
        bool useResampled = specs.sampleRate != irBufferSampleRate;

        // TODO: what if two things change? add flag to call forwardImpulseResponses only once per prepare call
        if (irHasChanged || sampleRateHasChanged)
        {
            forwardImpulseResponses = true;
            if (specs.sampleRate == irBufferSampleRate) // no need for resampling
                useResampled = false;
            else // we need to use resampled IRs
            {
                if (specs.sampleRate != irBufferResampledSampleRate) // we first need to resample
                    resampleIRs (specs.sampleRate);
                useResampled = true;
            }
        }

        if (blockSizeHasChanged)
        {
            forwardImpulseResponses = true;
        }

        if (forwardImpulseResponses)
            forwardImpulseResponsesToWorkersAndCreateFFTs (useResampled);

        savedInput.setSize (matrixSize.inputs, fftSize / 2);
        savedInput.clear();

        ringBuffer.setSize (matrixSize.outputs, maxNumPartitions * fftSize / 2);
        ringBuffer.clear();

        ringBufferReadPos = 0;
    }

    void resetAll()
    {
        workersReady = false;  // TODO Lock!
        irBuffer.setSize (0, 0);
        irBufferResampled.setSize (0, 0);
        irWasLoaded = false;
    }

    void forwardImpulseResponsesToWorkersAndCreateFFTs (bool useResampled = false)
    {
        { // this will prevent the audio thread to process data during an IR change
            const ScopedLock lock (irChangeLock);
            workersReady = false;
        }


        fftSize = -1;
        maxNumPartitions = 0;


        const float** channelPointers = useResampled ? irBufferResampled.getArrayOfReadPointers() : irBuffer.getArrayOfReadPointers();
        const int irLength = useResampled ? irBufferResampled.getNumSamples() : irBuffer.getNumSamples();

        int channel = 0; // impulse response buffer iterator
        maxNumPartitionsPerOutputChannel.clear();
        for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
        {
            int tempMaxNumPartitionsPerOutputChannel = 0;
            for (int inCh = 0; inCh < matrixSize.inputs; ++inCh)
            {
                const int thisWorkersNumPartitions = workers[inCh][outCh]->prepare (channelPointers[channel++], irLength, specs.maximumBlockSize);
                numPartitions->operator()(inCh, outCh) = thisWorkersNumPartitions;
                DBG(thisWorkersNumPartitions);
                if (thisWorkersNumPartitions > 0)
                    fftSize = workers[inCh][outCh].get()->getFftSize();
                else
                    continue;

                if (thisWorkersNumPartitions > maxNumPartitions)
                    maxNumPartitions = thisWorkersNumPartitions;
                if (thisWorkersNumPartitions > tempMaxNumPartitionsPerOutputChannel)
                    tempMaxNumPartitionsPerOutputChannel = thisWorkersNumPartitions;
            }
            maxNumPartitionsPerOutputChannel.push_back (tempMaxNumPartitionsPerOutputChannel);
        }

        irHasChanged = false;
        if (maxNumPartitions > 0)
        {
            prepareFFTs();
            { // this will prevent the audio thread to process data during an IR change
                const ScopedLock lock (irChangeLock);
                workersReady = true;
            }
        }
    }

    void process (const ProcessContextReplacing<float>& replacingContext)
    {
        const ProcessContextNonReplacing<float> nonReplacingContext (replacingContext.getInputBlock(), replacingContext.getOutputBlock());
        process (nonReplacingContext);
    };

    void process (const ProcessContextNonReplacing<float>& context)
    {
        auto inBlock = context.getInputBlock();
        auto outBlock = context.getOutputBlock();
        const int numChIn = static_cast<int> (inBlock.getNumChannels());
        const int numChOut = static_cast<int> (outBlock.getNumChannels());
        const int numSamples = static_cast<int> (inBlock.getNumSamples());

        const ScopedLock lock (irChangeLock);

        if (! workersReady) // TODO: maybe using locks to prevent IR update during processing
        {
            outBlock.clear();
            return;
        }


        // ==== convolve each input channel
        const int numInputChannelsToProcess = jmin (matrixSize.inputs, numChIn);
        const int numOutputChannelsToProcess = jmin (matrixSize.outputs, numChOut);
        const int numZerosToPad = jmax (0, fftSize / 2 - numSamples);
        const int partitionSize = fftSize / 2;

        // ==== clear the complex sum buffers
        for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
        {
            auto currentBuffers = complexSumBuffers[chOut];
            for (auto iter = currentBuffers.begin(); iter != currentBuffers.end(); ++iter)
                FloatVectorOperations::clear (reinterpret_cast<float*> (*iter), fftSize + 2);
        }

        // ==== process inputs =====
        for (int ch = 0; ch < numInputChannelsToProcess; ++ch)
        {
            // == transform input ==
            // copy saved input data (overlap and save)
            FloatVectorOperations::copy (forwardTimeDomainBuffer, savedInput.getReadPointer(ch), partitionSize);

            // copy input data to forwardTimeDomainBuffer
            FloatVectorOperations::copy (forwardTimeDomainBuffer + partitionSize, inBlock.getChannelPointer(ch), numSamples);

            // zero padding (if numSamples is smaller than partitionSize)
            FloatVectorOperations::fill (forwardTimeDomainBuffer + numSamples, 0.0f, numZerosToPad);

            // write back to saved channels
            FloatVectorOperations::copy (savedInput.getWritePointer(ch), forwardTimeDomainBuffer + numSamples, partitionSize);

            // forward transform
            fftwf_execute (forwardTransform);

            // convolution in frequency domain
            for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
            {
                // let worker do the complex multiplications and add results to the complex sum buffers
                workers[ch][chOut]->process (forwardFrequencyDomainBuffer, complexSumBuffers[chOut]);
            }
        }

        /*
         At this point, all the input channels have been transformed to the frequency domain and convolved (complex multiplication) with the partitions. What's left to do is inverse transform the complex sum buffers and write the clean audio parts (not affected by the circular convolution) into the ringbuffers
         */

        // == transform output ==
        for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
        {
            // inverse transform
            for (int p = 0; p < maxNumPartitionsPerOutputChannel[chOut]; ++p)
            {
                fftwf_execute (inverseTransforms[chOut][p]);

                // == write in ringbuffers ==
                const int start1 = (ringBufferReadPos + p * partitionSize) % ringBuffer.getNumSamples();
                const int smplsToEnd = ringBuffer.getNumSamples() - start1;
                const int num1 = smplsToEnd > numSamples ? numSamples : smplsToEnd;
                const int start2 = 0;
                const int num2 = numSamples - num1;
                FloatVectorOperations::add (ringBuffer.getWritePointer (chOut) + start1, inverseTimeDomainBuffer + partitionSize, num1);
                FloatVectorOperations::add (ringBuffer.getWritePointer (chOut) + start2, inverseTimeDomainBuffer + partitionSize + num1, num2);
            }

        }


        // == read from ringbuffers ==
        const int start1 = ringBufferReadPos;
        const int smplsToEnd = ringBuffer.getNumSamples() - start1;
        const int num1 = smplsToEnd > numSamples ? numSamples : smplsToEnd;
        const int start2 = 0;
        const int num2 = numSamples - num1;

        for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
        {
            FloatVectorOperations::copy (outBlock.getChannelPointer (chOut), ringBuffer.getReadPointer (chOut) + start1, num1);
            FloatVectorOperations::clear (ringBuffer.getWritePointer (chOut) + start1, num1);
            FloatVectorOperations::copy (outBlock.getChannelPointer (chOut) + num1, ringBuffer.getReadPointer (chOut) + start2, num2);
            FloatVectorOperations::clear (ringBuffer.getWritePointer (chOut) + start2, num2);
        }

        // update read Pos
        ringBufferReadPos += numSamples;
        if (ringBufferReadPos > ringBuffer.getNumSamples())
            ringBufferReadPos -= ringBuffer.getNumSamples();

        // == clear left over channels ==
        for (int ch = numOutputChannelsToProcess; ch < numChOut; ++ch)
            FloatVectorOperations::clear (outBlock.getChannelPointer(ch), numSamples);

    };


private:
    void prepareFFTs()
    {
        DBG ("Preparing FFTs");
        resetFFTs();

        // == forward transforms (input) ==
        // allocate input buffer
        forwardTimeDomainBuffer = static_cast<float*> (fftwf_malloc (sizeof(float) * fftSize));
        // allocate output buffer
        forwardFrequencyDomainBuffer = static_cast<fftwf_complex*> (fftwf_malloc (sizeof(fftwf_complex) * (fftSize / 2 + 1)));
        // plan fft
        forwardTransform = fftwf_plan_dft_r2c_1d (fftSize, forwardTimeDomainBuffer, forwardFrequencyDomainBuffer, FFTW_MEASURE);
        forwardTransformIsPlanned = true;

        // == inverse transform ==

        // complex sum buffers
        inverseTimeDomainBuffer = static_cast<float*> (fftwf_malloc (sizeof(float) * fftSize));

        complexSumBuffers.resize (matrixSize.outputs);
        inverseTransforms.resize (matrixSize.outputs);

        for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
        {
            inverseTransforms[outCh].resize (maxNumPartitionsPerOutputChannel[outCh]);
            for (int p = 0; p < maxNumPartitionsPerOutputChannel[outCh]; ++p)
            {
                complexSumBuffers[outCh].push_back (static_cast<fftwf_complex*> (fftwf_malloc (sizeof(fftwf_complex) * (fftSize / 2 + 1))));
                inverseTransforms[outCh][p] = fftwf_plan_dft_c2r_1d (fftSize, complexSumBuffers[outCh][p], inverseTimeDomainBuffer, FFTW_MEASURE);
            }
        }
    };

    void resetFFTs()
    {
        // == free forward transforms
        if (forwardTimeDomainBuffer != nullptr)
            fftwf_free (forwardTimeDomainBuffer);

        if (forwardFrequencyDomainBuffer != nullptr)
            fftwf_free (forwardFrequencyDomainBuffer);

        if (forwardTransformIsPlanned)
        {
            fftwf_destroy_plan(forwardTransform);
            forwardTransformIsPlanned = false;
        }

        // == free inverse transforms
        if (inverseTimeDomainBuffer != nullptr)
            fftwf_free (inverseTimeDomainBuffer);

        while (complexSumBuffers.size() > 0)
        {
            const auto& outputs = &complexSumBuffers.back();
            while (outputs->size() > 0)
            {
                const auto& element = &outputs->back();
                fftwf_free (*element);
                outputs->pop_back();
            }
            complexSumBuffers.pop_back();
        }

        if (inverseTransformIsPlanned)
        {
            for (auto iterOuts = inverseTransforms.begin(); iterOuts != inverseTransforms.end() ; ++iterOuts)
            {
                for (auto iterParts = iterOuts->begin(); iterParts != iterOuts->end(); ++iterParts)
                {
                    fftwf_destroy_plan (*iterParts);
                }
            }
            inverseTransforms.clear();
            inverseTransformIsPlanned = false;
        }
    };

    void resampleIRs (const double targetSampleRate)
    {
        DBG ("Resampling IRs!");
        const int nCh = irBuffer.getNumChannels();
        double factorReading = irBufferSampleRate / targetSampleRate;
        const int targetIrLength = ceil (irBuffer.getNumSamples() / factorReading);

        MemoryAudioSource memorySource (irBuffer, false);
        ResamplingAudioSource resamplingSource (&memorySource, false, nCh);

        resamplingSource.setResamplingRatio (factorReading);
        resamplingSource.prepareToPlay (targetIrLength, targetSampleRate);

        irBufferResampled.setSize (nCh, targetIrLength);
        AudioSourceChannelInfo info;
        info.startSample = 0;
        info.numSamples = targetIrLength;
        info.buffer = &irBufferResampled;

        resamplingSource.getNextAudioBlock (info);

        irBufferResampledSampleRate = targetSampleRate;
    }

private:
    // ---- layout and impulse response buffers --
    MatrixSize matrixSize {0, 0};
    AudioBuffer<float> irBuffer; // first all inputs for output 0, then all inputs for output 1, ...
    double irBufferSampleRate = -1;
    AudioBuffer<float> irBufferResampled; // first all inputs for output 0, then all inputs for output 1, ...
    double irBufferResampledSampleRate = -1;
    bool irWasLoaded = false;
    bool irHasChanged = false;

    bool workersReady = false; // is true, if at least one worker has at least one partition

    ProcessSpec specs {48000.0, 0, 1};

    std::vector<std::vector<std::unique_ptr<Worker>>> workers;

    int fftSize = 0;
    std::unique_ptr<Matrix<int>> numPartitions;
    std::vector<int> maxNumPartitionsPerOutputChannel;

    // forward transforms
    float* forwardTimeDomainBuffer = nullptr;
    fftwf_complex* forwardFrequencyDomainBuffer = nullptr;
    fftwf_plan forwardTransform;
    bool forwardTransformIsPlanned = false;

    // inverse transforms
    float* inverseTimeDomainBuffer = nullptr;
    std::vector<std::vector<fftwf_complex*>> complexSumBuffers;
    std::vector<std::vector<fftwf_plan>> inverseTransforms;
    bool inverseTransformIsPlanned = false;

    CriticalSection irChangeLock;

    // buffers
    AudioBuffer<float> savedInput;
    AudioBuffer<float> ringBuffer;
    int ringBufferReadPos = 0;
    int maxNumPartitions = 0;
};
