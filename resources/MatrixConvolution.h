/*
 ================================================================================================================================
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
 ================================================================================================================================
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
// Private Methods for our MatrixConvolution class.==============================================================================
private:
    class Worker
    {
	// Public Methods for our Worker Class.
    public:
        Worker() {};

        ~Worker()
        {
            reset();
        };

        // Init worker with a new IR of length numSamples and a partition size expectedBlocksize:--------------------------------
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
            DBG ("MatConvWorker: irLength: " <<  irLength << " partitionSize: " << partitionSize 
				<< " numPartitions: " << numPartitions);

            // allocate IR memory
            for (int p = 0; p < numPartitions; ++p)
            {
                frequencyDomainPartitionsReal.push_back (static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1))));
                frequencyDomainPartitionsImag.push_back (static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1))));
            }

            // prepare fftw (malloc and plan)
            float* fftInput = static_cast<float*> (fftwf_malloc (sizeof(float) * fftSize));
            
			// prepare output array
			float* fftOutputReal = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
            float* fftOutputImag = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
        
			// plan all resources for the forward transform of the input signal
            fftwf_iodim dims;
            dims.n = fftSize;
            dims.is = 1;
            dims.os = 1;

            fftwf_plan forwardTransform = fftwf_plan_guru_split_dft_r2c (1, &dims, 0, &dims, fftInput, fftOutputReal, fftOutputImag, FFTW_ESTIMATE);

            // transform ir partitions
            int numSamplesLeft = irLength;
            for (int p = 0; p < numPartitions; ++p)
            {
                const int numRead = numSamplesLeft > partitionSize ? partitionSize : numSamplesLeft;

                // Read partition from IR data:----------------------------------------------------------------------------------
				// Copies a vector of floats. 
				// static void JUCE_CALLTYPE copy(float* dest, const float* src, int numValues) noexcept;
                FloatVectorOperations::copy (fftInput, irData + (p * partitionSize), numRead);

                // zero pad:-----------------------------------------------------------------------------------------------------
				// Copies a repeated value into a vector of floats. 
				// static void JUCE_CALLTYPE fill(float* dest, float valueToFill, int numValues) noexcept;
                FloatVectorOperations::fill (fftInput + numRead, 0.0f, fftSize - numRead);

                // scale as forward+inverse will result in nFFT times the original amplitudes:-----------------------------------
				// Multiplies the destination values by the source values.
				// static void JUCE_CALLTYPE multiply(double* dest, const double* src, int numValues) noexcept;
                FloatVectorOperations::multiply (fftInput, 1.0f / fftSize, fftSize);

                // process forward transform
                fftwf_execute (forwardTransform);

                // copy transformed data
                FloatVectorOperations::copy (frequencyDomainPartitionsReal[p], fftOutputReal, fftSize / 2 + 1);
                FloatVectorOperations::copy (frequencyDomainPartitionsImag[p], fftOutputImag, fftSize / 2 + 1);

                numSamplesLeft -= numRead;
            }

            // release fftw (free and destroy)
            fftwf_free (fftInput);
            fftwf_free (fftOutputReal);
            fftwf_free (fftOutputImag);
            fftwf_destroy_plan (forwardTransform);

            return numPartitions;
        }

		//-----------------------------------------------------------------------------------------------------------------------
        const int getNumPartitions()
        {
            return numPartitions;
        }

		//-----------------------------------------------------------------------------------------------------------------------
        const int getFftSize()
        {
            return fftSize;
        }

		//-----------------------------------------------------------------------------------------------------------------------
        void process (float* inputReal, float* inputImag, int partitionIdx, float* &sumBufferReal, float* &sumBufferImag)
        {
            const int numSamples = fftSize / 2 + 1;

            const float* factorReal = frequencyDomainPartitionsReal[partitionIdx];
            const float* factorImag = frequencyDomainPartitionsImag[partitionIdx];

            FloatVectorOperations::addWithMultiply (sumBufferReal, inputReal, factorReal, numSamples); // real * real
            FloatVectorOperations::subtractWithMultiply (sumBufferReal, inputImag, factorImag, numSamples); // - imag * imag

            // calculate imag part
            FloatVectorOperations::addWithMultiply (sumBufferImag, inputReal, factorImag, numSamples); // real * imag
            FloatVectorOperations::addWithMultiply (sumBufferImag, inputImag, factorReal, numSamples); // imag * real
        };

		//-----------------------------------------------------------------------------------------------------------------------
        void reset()
        {
            numPartitions = 0;
            partitionSize = 0;
            fftSize = 0;

            for (auto iter = frequencyDomainPartitionsReal.begin(); iter != frequencyDomainPartitionsReal.end(); ++iter)
                fftwf_free (*iter);
            frequencyDomainPartitionsReal.resize (0);

            for (auto iter = frequencyDomainPartitionsImag.begin(); iter != frequencyDomainPartitionsImag.end(); ++iter)
                fftwf_free (*iter);
            frequencyDomainPartitionsImag.resize (0);
        }

	// Private variables of our Worker.
    private:
        int numPartitions = 0;
        int partitionSize = 0;
        int fftSize = 0;
        std::vector<float*> frequencyDomainPartitionsReal;
        std::vector<float*> frequencyDomainPartitionsImag;
    };

    struct MatrixSize
    {
        int inputs = 0;
        int outputs = 0;
    };

// Public Methods for our MatrixConvolution class.===============================================================================
public:
    MatrixConvolution() {};
    ~MatrixConvolution() {};

	//---------------------------------------------------------------------------------------------------------------------------
    /*
     Loads new multi-channel impulse response. The channels of the buffer should start with all the first inputChannel.
     */
    void loadImpulseResponses (AudioBuffer<float>& buffer, const double sampleRate, const int numInputChannels, const int numOutputChannels)
    {
        ScopedLock lock (updatingImpulseResponse);

        irBuffer = buffer;
        irBufferSampleRate = sampleRate;
        newNumInputChannels = numInputChannels;
        newNumOutputChannels = numOutputChannels;

        irBufferResampledSampleRate = -1;
        irBufferResampled.setSize (0, 0);

        newImpulseResponseAvailable = true;
    }


	//---------------------------------------------------------------------------------------------------------------------------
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

	//---------------------------------------------------------------------------------------------------------------------------
    void prepare (const ProcessSpec& specs)
    {
        const bool blockSizeHasChanged = this->specs.maximumBlockSize != specs.maximumBlockSize;
        const bool sampleRateHasChanged = this->specs.sampleRate != specs.sampleRate;

        this->specs = specs;

        if (newImpulseResponseAvailable)
        {
            setUpEngineForNewImpulseResponse();
        }
        else if (irBufferSampleRate > 0 && (sampleRateHasChanged || blockSizeHasChanged))
        {
            forwardImpulseResponsesToWorkersAndCreateFFTs();
        }


        overlapBuffer.clear();

        if (fftSize != 0)
        {
            for (int ch = 0; ch < matrixSize.inputs; ++ch)
            {
                FloatVectorOperations::clear (forwardTimeDomainBuffer[ch], specs.maximumBlockSize);

                for (int p = 0; p < maxNumPartitionsPerInputChannel[ch]; ++p)
                {
                    FloatVectorOperations::clear (savedFrequencyDomainBuffersReal[ch][p], fftSize / 2 + 1);
                    FloatVectorOperations::clear (savedFrequencyDomainBuffersImag[ch][p], fftSize / 2 + 1);
                }

                savedFrequencyDomainBufferIndex[ch] = 0;
            }

            writeIndex = 0;

            // ==== clear the split complex sum buffers
            for (int chOut = 0; chOut < matrixSize.outputs; ++chOut)
            {
                FloatVectorOperations::clear (fullBlockFreqDataReal[chOut], fftSize / 2 + 1);
                FloatVectorOperations::clear (fullBlockFreqDataImag[chOut], fftSize / 2 + 1);
            }
        }
    }


    void setUpEngineForNewImpulseResponse()
    {
        ScopedLock lock (updatingImpulseResponse);

        clearWorkers();
        matrixSize = {newNumInputChannels, newNumOutputChannels};

        workers.resize (matrixSize.inputs);
        for (int i = 0; i < matrixSize.inputs; ++i)
        {
            workers[i].resize(matrixSize.outputs);
            for (int o = 0; o < matrixSize.outputs; ++o)
                workers[i][o].reset (new Worker());
        }

        numPartitions.reset (new Matrix<int> (matrixSize.inputs, matrixSize.outputs));

        forwardImpulseResponsesToWorkersAndCreateFFTs();

        newImpulseResponseAvailable = false;
    }

	//---------------------------------------------------------------------------------------------------------------------------
    void reset()
    {
        clearWorkers();

        irBuffer.setSize (0, 0);
        irBufferSampleRate = -1;
        irBufferResampled.setSize (0, 0);
        irBufferResampledSampleRate = -1;

        workersReady = false;
        // TODO way more to do here...
    }

    void clearWorkers()
    {
        for (int i = 0; i < workers.size(); ++i)
                workers[i].clear();

        workers.clear();
    }

	//---------------------------------------------------------------------------------------------------------------------------
    void forwardImpulseResponsesToWorkersAndCreateFFTs()
    {
        fftSize = 0;
        maxNumPartitions = 0;

        const double expectedSampleRate = specs.sampleRate;

        const bool useResampled = expectedSampleRate != irBufferSampleRate;
        if (useResampled && irBufferResampledSampleRate != expectedSampleRate)
            resampleIRs (expectedSampleRate);

        const float** channelPointers = useResampled ? irBufferResampled.getArrayOfReadPointers() :
			irBuffer.getArrayOfReadPointers();
        
		const int irLength = useResampled ? irBufferResampled.getNumSamples() : irBuffer.getNumSamples();

        int channel = 0; // impulse response buffer iterator
        maxNumPartitionsPerOutputChannel.clear();
        for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
        {
            int tempMaxNumPartitionsPerOutputChannel = 0;
            for (int inCh = 0; inCh < matrixSize.inputs; ++inCh)
            {
                const int thisWorkersNumPartitions = workers[inCh][outCh]->prepare (channelPointers[channel++], 
					irLength, specs.maximumBlockSize);

                numPartitions->operator()(inCh, outCh) = thisWorkersNumPartitions;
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


        maxNumPartitionsPerInputChannel.resize (matrixSize.inputs);
        for (int inCh = 0; inCh < matrixSize.inputs; ++inCh)
        {
            int tempMaxNumPerInput = 0;
            for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
                if (numPartitions->operator()(inCh, outCh) > tempMaxNumPerInput)
                    tempMaxNumPerInput = numPartitions->operator()(inCh, outCh);

            maxNumPartitionsPerInputChannel[inCh] = tempMaxNumPerInput;
        }

        if (maxNumPartitions > 0)
        {
            overlapBuffer.setSize (matrixSize.outputs, fftSize / 2);
            overlapBuffer.clear(); // maybe redundant

            workersReady = true;
            prepareFFTs();
        }
        else
        {
            overlapBuffer.setSize (0, 0);
            workersReady = false;
        }
    }

	//---------------------------------------------------------------------------------------------------------------------------
    void process (const ProcessContextReplacing<float>& replacingContext)
    {
        const ProcessContextNonReplacing<float> nonReplacingContext (replacingContext.getInputBlock(), replacingContext.getOutputBlock());
        process (nonReplacingContext);
    };

	//---------------------------------------------------------------------------------------------------------------------------
    void process (const ProcessContextNonReplacing<float>& context)
    {
        auto inBlock = context.getInputBlock();
        auto outBlock = context.getOutputBlock();
        const int numChIn = static_cast<int> (inBlock.getNumChannels());
        const int numChOut = static_cast<int> (outBlock.getNumChannels());
        const int numSamples = static_cast<int> (inBlock.getNumSamples());

        {
            const ScopedLock lock (updatingImpulseResponse);
            if (newImpulseResponseAvailable)
                setUpEngineForNewImpulseResponse();
        }

        if (! workersReady) // TODO: maybe using locks to prevent IR update during processing
        {
            outBlock.clear();
            return;
        }


        // some constants
        const int numInputChannelsToProcess = jmin (matrixSize.inputs, numChIn);
        const int numOutputChannelsToProcess = jmin (matrixSize.outputs, numChOut);
        const int partitionSize = fftSize / 2;


        auto samplesLeft = numSamples;
        auto startIndex = 0;

        // we are doing overlap-add, so we have to fill partitionSize many samples and zero-pad the rest
        while (samplesLeft > 0)
        {
            const int samplesLeftInForwardBuffer = partitionSize - writeIndex;

            const bool bufferCanBeFilled = samplesLeftInForwardBuffer <= samplesLeft;
            const int numSamplesToWrite = bufferCanBeFilled ? samplesLeftInForwardBuffer : samplesLeft;

            const bool performAllPartitions = writeIndex == 0; // in case we start from 0, we have to calculate all previous partitions


            if (performAllPartitions)
            {
                for (int chOut = 0; chOut < matrixSize.outputs; ++chOut)
                {
                    FloatVectorOperations::clear (fullBlockFreqDataReal[chOut], fftSize / 2 + 1);
                    FloatVectorOperations::clear (fullBlockFreqDataImag[chOut], fftSize / 2 + 1);
                }

                for (int ch = 0; ch < numInputChannelsToProcess; ++ch)
                {
                    for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut) // process all previous partitions
                    {
                        const int nPartitions = (*numPartitions)(ch, chOut);

                        for (int p = 1; p < nPartitions; ++p)
                        {
                            int index = savedFrequencyDomainBufferIndex[ch] - p;
                            if (index < 0)
                                index += maxNumPartitionsPerInputChannel[ch];

                            float* realData = savedFrequencyDomainBuffersReal[ch][index];
                            float* imagData = savedFrequencyDomainBuffersImag[ch][index];

                            workers[ch][chOut]->process (realData, imagData, p, fullBlockFreqDataReal[chOut], fullBlockFreqDataImag[chOut]);
                        }

                    }
                }
            }


            for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
            {
                FloatVectorOperations::copy (sumBuffersReal[chOut], fullBlockFreqDataReal[chOut], fftSize / 2 + 1);
                FloatVectorOperations::copy (sumBuffersImag[chOut], fullBlockFreqDataImag[chOut], fftSize / 2 + 1);
            }


            // perform current one

            for (int ch = 0; ch < numInputChannelsToProcess; ++ch)
            {
                FloatVectorOperations::copy (forwardTimeDomainBuffer[ch] + writeIndex, inBlock.getChannelPointer (ch) + startIndex, numSamplesToWrite);
                fftwf_execute (forwardTransform[ch]);

                for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut) // process only first partition
                {
                    // let worker do the complex multiplications and add results to the complex sum buffers
                    workers[ch][chOut]->process (forwardFrequencyDomainBufferReal, forwardFrequencyDomainBufferImag, 0, sumBuffersReal[chOut], sumBuffersImag[chOut]);
                }

                if (bufferCanBeFilled) // last transform can be pushed back to saved buffers
                {
                    FloatVectorOperations::copy (savedFrequencyDomainBuffersReal[ch][savedFrequencyDomainBufferIndex[ch]], forwardFrequencyDomainBufferReal, fftSize / 2 + 1);
                    FloatVectorOperations::copy (savedFrequencyDomainBuffersImag[ch][savedFrequencyDomainBufferIndex[ch]], forwardFrequencyDomainBufferImag, fftSize / 2 + 1);

                    ++savedFrequencyDomainBufferIndex[ch];
                    if (savedFrequencyDomainBufferIndex[ch] >= maxNumPartitionsPerInputChannel[ch])
                        savedFrequencyDomainBufferIndex[ch] = 0;

                    FloatVectorOperations::clear (forwardTimeDomainBuffer[ch], fftSize);
                }
            }



            /*
             At this point, all the input channels have been transformed to the frequency domain and convolved (complex multiplication)
             with the partitions. What's left to do is inverse transform the complex sum buffers and write the results back to the output buffer and save the overlap
             */


            // == transform output ==
            for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
            {
                fftwf_execute (inverseTransforms[chOut]); // channel data is now in inverseTimeDomainBuffer

                // write to output;
                FloatVectorOperations::copy (outBlock.getChannelPointer (chOut) + startIndex, inverseTimeDomainBuffer + writeIndex, numSamplesToWrite);
                FloatVectorOperations::add (outBlock.getChannelPointer (chOut) + startIndex, overlapBuffer.getReadPointer(chOut) + writeIndex, numSamplesToWrite); //overlap


                if (bufferCanBeFilled)
                {
                    FloatVectorOperations::copy (overlapBuffer.getWritePointer (chOut), &(inverseTimeDomainBuffer[partitionSize]), fftSize / 2 - 1);
                }

            }

            samplesLeft -= numSamplesToWrite;
            startIndex += numSamplesToWrite;

            writeIndex += numSamplesToWrite;
            if (writeIndex >= partitionSize)
                writeIndex -= partitionSize;
        }
    };


// Private Methods for our MatrixConvolution class.==============================================================================
private:
	//---------------------------------------------------------------------------------------------------------------------------
	void prepareFFTs()
    {
        DBG ("Preparing FFTs");
        resetFFTs();

        // == forward transforms (input) ==
        // allocate input buffer

        forwardTimeDomainBuffer.resize (matrixSize.inputs);
        for (int ch = 0; ch < matrixSize.inputs; ++ch)
        {
            forwardTimeDomainBuffer[ch] = static_cast<float*> (fftwf_malloc (sizeof (float) * fftSize));
            FloatVectorOperations::clear (forwardTimeDomainBuffer[ch], fftSize);
        }

        // allocate output buffer
        forwardFrequencyDomainBufferReal = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
        forwardFrequencyDomainBufferImag = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));

        // plan fft
        fftwf_iodim dims;
        dims.n = fftSize;
        dims.is = 1;
        dims.os = 1;


        forwardTransform.resize (matrixSize.inputs);
        for (int ch = 0; ch < matrixSize.inputs; ++ch)
            forwardTransform[ch] = fftwf_plan_guru_split_dft_r2c (1, &dims, 0, &dims, forwardTimeDomainBuffer[ch], forwardFrequencyDomainBufferReal, forwardFrequencyDomainBufferImag, FFTW_MEASURE);

        forwardTransformIsPlanned = true;

        // == inverse transform ==

        // complex sum buffers
        inverseTimeDomainBuffer = static_cast<float*> (fftwf_malloc (sizeof (float) * fftSize));

        sumBuffersReal.resize (matrixSize.outputs);
        sumBuffersImag.resize (matrixSize.outputs);
        fullBlockFreqDataReal.resize (matrixSize.outputs);
        fullBlockFreqDataImag.resize (matrixSize.outputs);
        inverseTransforms.resize (matrixSize.outputs);


        for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
        {
            sumBuffersReal[outCh] = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
            sumBuffersImag[outCh] = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
            fullBlockFreqDataReal[outCh] = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
            fullBlockFreqDataImag[outCh] = static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1)));
            FloatVectorOperations::clear (fullBlockFreqDataReal[outCh], fftSize / 2 + 1);
            FloatVectorOperations::clear (fullBlockFreqDataImag[outCh], fftSize / 2 + 1);
            inverseTransforms[outCh] = fftwf_plan_guru_split_dft_c2r (1, &dims, 0, &dims, sumBuffersReal[outCh], sumBuffersImag[outCh], inverseTimeDomainBuffer, FFTW_MEASURE);
        }


        savedFrequencyDomainBuffersReal.resize (matrixSize.inputs);
        savedFrequencyDomainBuffersImag.resize (matrixSize.inputs);
        savedFrequencyDomainBufferIndex.resize (matrixSize.inputs);


        for (int inCh = 0; inCh < matrixSize.inputs; ++inCh)
        {
            savedFrequencyDomainBufferIndex[inCh] = 0;
            for (int p = 0; p < maxNumPartitionsPerInputChannel[inCh]; ++p)
            {
                savedFrequencyDomainBuffersReal[inCh].push_back (static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1))));
                savedFrequencyDomainBuffersImag[inCh].push_back (static_cast<float*> (fftwf_malloc (sizeof (float) * (fftSize / 2 + 1))));

                FloatVectorOperations::clear (savedFrequencyDomainBuffersReal[inCh][p], fftSize / 2 + 1);
                FloatVectorOperations::clear (savedFrequencyDomainBuffersImag[inCh][p], fftSize / 2 + 1);
            }
        }
    };

	//---------------------------------------------------------------------------------------------------------------------------
    void resetFFTs()
    {
        // == free forward transforms
        for (int ch = 0; ch < forwardTimeDomainBuffer.size(); ++ch)
            fftwf_free (forwardTimeDomainBuffer[ch]);
        forwardTimeDomainBuffer.resize (0);


        if (forwardFrequencyDomainBufferReal != nullptr)
            fftwf_free (forwardFrequencyDomainBufferReal);
        if (forwardFrequencyDomainBufferImag != nullptr)
            fftwf_free (forwardFrequencyDomainBufferImag);

        if (forwardTransformIsPlanned)
        {
            for (int ch = 0; ch < forwardTransform.size(); ++ch)
                fftwf_destroy_plan (forwardTransform[ch]);
            forwardTransform.resize (0);
            forwardTransformIsPlanned = false;
        }

        // == free inverse transforms
        if (inverseTimeDomainBuffer != nullptr)
            fftwf_free (inverseTimeDomainBuffer);

        while (sumBuffersReal.size() > 0)
        {
            const auto& realBuffer = &sumBuffersReal.back();
            fftwf_free (*realBuffer);
            sumBuffersReal.pop_back();
        }

        while (sumBuffersImag.size() > 0)
        {
            const auto& imagBuffer = &sumBuffersImag.back();
            fftwf_free (*imagBuffer);
            sumBuffersImag.pop_back();
        }


        while (fullBlockFreqDataReal.size() > 0)
        {
            const auto& realBuffer = &fullBlockFreqDataReal.back();
            fftwf_free (*realBuffer);
            fullBlockFreqDataReal.pop_back();
        }

        while (fullBlockFreqDataImag.size() > 0)
        {
            const auto& imagBuffer = &fullBlockFreqDataImag.back();
            fftwf_free (*imagBuffer);
            fullBlockFreqDataImag.pop_back();
        }


        while (savedFrequencyDomainBuffersReal.size() > 0)
        {
            const auto& inputs = &savedFrequencyDomainBuffersReal.back();
            while (inputs->size() > 0)
            {
                const auto& element = &inputs->back();
                fftwf_free (*element);
                inputs->pop_back();
            }
            savedFrequencyDomainBuffersReal.pop_back();
        }

        while (savedFrequencyDomainBuffersImag.size() > 0)
        {
            const auto& inputs = &savedFrequencyDomainBuffersImag.back();
            while (inputs->size() > 0)
            {
                const auto& element = &inputs->back();
                fftwf_free (*element);
                inputs->pop_back();
            }
            savedFrequencyDomainBuffersImag.pop_back();
        }


        if (inverseTransformIsPlanned)
        {
            for (auto iterOuts = inverseTransforms.begin(); iterOuts != inverseTransforms.end() ; ++iterOuts)
                    fftwf_destroy_plan (*iterOuts);

            inverseTransforms.clear();
            inverseTransformIsPlanned = false;
        }
    };

	//---------------------------------------------------------------------------------------------------------------------------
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

// Private Methods for our MatrixConvolution class.==============================================================================
private:
    // ---- layout and impulse response buffers --
    MatrixSize matrixSize {0, 0};
    
	// first all inputs for output 0, then all inputs for output 1, ...----------------------------------------------------------
	AudioBuffer<float> irBuffer; 
    double irBufferSampleRate = -1;
    
	// first all inputs for output 0, then all inputs for output 1, ...----------------------------------------------------------
	AudioBuffer<float> irBufferResampled; 
    double irBufferResampledSampleRate = -1;

    bool newImpulseResponseAvailable = false;
    int newNumInputChannels;
    int newNumOutputChannels;

	// is true, if at least one worker has at least one partition----------------------------------------------------------------
    bool workersReady = false; 

    ProcessSpec specs {48000.0, 0, 1};
    std::vector<std::vector<std::unique_ptr<Worker>>> workers;

    int fftSize = 0;
    std::unique_ptr<Matrix<int>> numPartitions;
    std::vector<int> maxNumPartitionsPerOutputChannel;
    std::vector<int> maxNumPartitionsPerInputChannel;


    // forward transforms--------------------------------------------------------------------------------------------------------
    std::vector<float*> forwardTimeDomainBuffer;
    float* forwardFrequencyDomainBufferReal = nullptr;
    float* forwardFrequencyDomainBufferImag = nullptr;
    std::vector<std::vector<float*>> savedFrequencyDomainBuffersReal;
    std::vector<std::vector<float*>> savedFrequencyDomainBuffersImag;
    std::vector<int> savedFrequencyDomainBufferIndex;

    std::vector<fftwf_plan> forwardTransform;
    bool forwardTransformIsPlanned = false;
    int writeIndex = 0;

    // inverse transforms--------------------------------------------------------------------------------------------------------
    float* inverseTimeDomainBuffer = nullptr;
    std::vector<float*> sumBuffersReal;
    std::vector<float*> sumBuffersImag;
    std::vector<float*> fullBlockFreqDataReal;
    std::vector<float*> fullBlockFreqDataImag;
    std::vector<fftwf_plan> inverseTransforms;
    bool inverseTransformIsPlanned = false;

    CriticalSection updatingImpulseResponse;

    // buffers-------------------------------------------------------------------------------------------------------------------
    AudioBuffer<float> overlapBuffer;

    int maxNumPartitions = 0;
};
