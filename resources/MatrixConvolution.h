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

class MatrixConvolution
{
    float calculateSumAbs (float* src, int numSamples)
    {
        float sum = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            sum += abs (src[i]);
        }
        return sum;
    }

    class Worker
    {
    public:
        Worker() {};
        ~Worker() {};

        float calculateSumAbs (float* src, int numSamples)
        {
            float sum = 0.0f;
            for (int i = 0; i < numSamples; ++i)
            {
                sum += abs (src[i]);
            }
            return sum;
        }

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
                DBG("IRs to freq: " << calculateSumAbs (reinterpret_cast<float*> (frequencyDomainPartitions[p]), fftSize + 2));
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
            DBG("input: " << calculateSumAbs(reinterpret_cast<float*> (input), fftSize + 2));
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
    MatrixConvolution()
    {
        //loadImpulseResponses();
    };

    ~MatrixConvolution()
    {

    };

    void loadImpulseResponses ()
    {
        referenceWorker = nullptr;
        workers.clear();

        // == create dummy IR for testing ==
        const int irLength = 40000;
        ir.setSize (1, irLength);
        ir.clear();

        float amp = 1.0f;
        for (int i = 0; i < irLength; i += 1000)
        {
            ir.setSample (0, i, amp);
            amp = amp * 0.9;
        }
        //ir.setSample (0, 0, 1.0f);

        // dummy size
        matrixSize = {1, 1};

        // create workers
        workers.resize (matrixSize.inputs);
        for (int i = 0; i < matrixSize.inputs; ++i)
        {
            workers[i].resize(matrixSize.outputs);
            for (int o = 0; o < matrixSize.outputs; ++o)
                workers[i][i].reset (new Worker());
        }

        // allocate memory for numPartitions matrix
        numPartitions.reset (new Matrix<int> (matrixSize.inputs, matrixSize.outputs));

        irHasChanged = true;
        prepare (specs);


    }
    void prepare (const ProcessSpec& specs)
    {
        const bool blockSizeHasChanged = this->specs.maximumBlockSize != specs.maximumBlockSize;
        const bool sampleRateHasChanged = this->specs.sampleRate != specs.sampleRate;
        const bool numberOfChannelsHasChanged = this->specs.numChannels != specs.numChannels;

        referenceWorker = nullptr;

        if (sampleRateHasChanged)
        {
            // TODO: resample IRs
        }


        if (irHasChanged || blockSizeHasChanged)
        {
            maxNumberPartitions = 0;
            DBG ("Preparing workers");
            maxNumPartitionsPerOutputChannel.clear();
            for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
            {
                int tempMaxNumPartitionsPerOutputChannel = 0;
                for (int inCh = 0; inCh < matrixSize.inputs; ++inCh)
                {
                    const int thisWorkersNumPartitions = workers[inCh][outCh]->prepare (ir.getReadPointer(0), 40000 , specs.maximumBlockSize);
                    numPartitions->operator()(inCh, outCh) = thisWorkersNumPartitions;
                    if (thisWorkersNumPartitions > maxNumberPartitions)
                        maxNumberPartitions = thisWorkersNumPartitions;
                    if (thisWorkersNumPartitions > tempMaxNumPartitionsPerOutputChannel)
                        tempMaxNumPartitionsPerOutputChannel = thisWorkersNumPartitions;

                    if (referenceWorker == nullptr || thisWorkersNumPartitions > 0)
                        referenceWorker = workers[inCh][outCh].get(); // TODO: maybe replace this strategy by just getting the necessary information
                }
                maxNumPartitionsPerOutputChannel.push_back (tempMaxNumPartitionsPerOutputChannel);
            }
            prepareFFTs();
            irHasChanged = false;
        }


        savedInput.setSize (specs.numChannels, fftSize / 2);
        savedInput.clear();

        ringBuffer.setSize (matrixSize.outputs, maxNumberPartitions * fftSize / 2);
        ringBuffer.clear();
        this->specs = specs;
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



        // ==== convolve each input channel
        const int numInputChannelsToProcess = jmin (matrixSize.inputs, numChIn);
        const int numOutputChannelsToProcess = jmin (matrixSize.outputs, numChOut);
        const int numZerosToPad = jmax (0, fftSize / 2 - numSamples);
        const int partitionSize = fftSize / 2;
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
            fftwf_execute(forwardTransform);

            for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
            {
                auto currentBuffers = complexSumBuffers[chOut];
                // clear complex sum buffers ==
                for (auto iter = currentBuffers.begin(); iter != currentBuffers.end(); ++iter)
                    FloatVectorOperations::clear (reinterpret_cast<float*> (*iter), fftSize + 2);

                // let worker do the complex multiplications and add results to the complex sum buffers
                workers[ch][chOut]->process (forwardFrequencyDomainBuffer, currentBuffers);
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


        // == read from ringbuffers == TODO: I am very positive that this can be merged with the for loop above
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


    };

    void reset()
    {
    }

private:
    void prepareFFTs()
    {
        DBG ("Preparing FFTs");
        resetFFTs();
        fftSize = referenceWorker->getFftSize(); // get this from referece worker TODO: what if nullptr?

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
                inverseTransforms[outCh][p] = fftwf_plan_dft_c2r_1d (fftSize, complexSumBuffers[outCh].back(), inverseTimeDomainBuffer, FFTW_MEASURE);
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

        //std::vector<std::vector<std::vector<fftwf_complex*>>> complexSumBuffers;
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

        // std::vector<std::vector<std::vector<fftwf_plan>>> fftwPlans;

        for (auto iterOuts = inverseTransforms.begin(); iterOuts != inverseTransforms.end() ; ++iterOuts)
        {
            for (auto iterParts = iterOuts->begin(); iterParts != iterOuts->end(); ++iterParts)
            {
                fftwf_destroy_plan (*iterParts);
            }
        }
        inverseTransforms.clear();

    };



private:
    MatrixSize matrixSize {0, 0};
    AudioBuffer<float> ir;
    std::vector<std::vector<std::unique_ptr<Worker>>> workers;

    Worker *referenceWorker = nullptr;
    ProcessSpec specs {48000.0, 0, 1};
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


    bool irHasChanged = false;

    AudioBuffer<float> savedInput;

    AudioBuffer<float> ringBuffer;
    int ringBufferReadPos = 0;
    int maxNumberPartitions = 0;
};
