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
                --irLength;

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

            const int freqDomainBufferSize = fftSize + 2 * SIMDRegister<float>::size();
            const int freqDomainBufferHalf = freqDomainBufferSize / 2;

            // allocate memory for the partitions in frequency domain (split complex)
            for (int p = 0; p < numPartitions; ++p)
                frequencyDomainPartitions.push_back (static_cast<float*> (fftwf_malloc (sizeof (float) * freqDomainBufferSize)));

            // prepare fftw (malloc and plan)
            float* fftInput = static_cast<float*> (fftwf_malloc (sizeof(float) * fftSize));
            
			// prepare output array (split complex)
			float* fftOutput = static_cast<float*> (fftwf_malloc (sizeof (float) * freqDomainBufferSize));
        
			// plan all resources for the forward transform of the input signal
            fftwf_iodim dims;
            dims.n = fftSize;
            dims.is = 1;
            dims.os = 1;

            fftwf_plan forwardTransform = fftwf_plan_guru_split_dft_r2c (1, &dims, 0, &dims, fftInput, fftOutput, &fftOutput[freqDomainBufferHalf], FFTW_ESTIMATE);

            // transform ir partitions
            int numSamplesLeft = irLength;
            for (int p = 0; p < numPartitions; ++p)
            {
                const int numRead = numSamplesLeft > partitionSize ? partitionSize : numSamplesLeft;

                // prepare data for forward transform
                FloatVectorOperations::copy (fftInput, irData + (p * partitionSize), numRead); // copy input data
                FloatVectorOperations::fill (fftInput + numRead, 0.0f, fftSize - numRead); // fill with zeros
                FloatVectorOperations::multiply (fftInput, 1.0f / fftSize, numRead); // scale to make fft->ifft = unity

                // process forward transform
                fftwf_execute (forwardTransform);

                // copy transformed data
                FloatVectorOperations::copy (frequencyDomainPartitions[p], fftOutput, freqDomainBufferSize);

                numSamplesLeft -= numRead;
            }

            // release temporary buffers and fftw plan
            fftwf_free (fftInput);
            fftwf_free (fftOutput);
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
        void process (float* inputSplitComplex, int partitionIdx, float* sumBuffer)
        {
            const int numSamples = fftSize / 2 + SIMDRegister<float>::size();

            const float* factorReal = frequencyDomainPartitions[partitionIdx];
            const float* factorImag = factorReal + numSamples;

            float* outputReal = sumBuffer;
            float* outputImag = sumBuffer + numSamples;

            float* inputReal = inputSplitComplex;
            float* inputImag = inputSplitComplex + numSamples;


            FloatVectorOperations::addWithMultiply (outputReal, inputReal, factorReal, numSamples); // real * real
            FloatVectorOperations::subtractWithMultiply (outputReal, inputImag, factorImag, numSamples); // - imag * imag

            // calculate imag part
            FloatVectorOperations::addWithMultiply (outputImag, inputReal, factorImag, numSamples); // real * imag
            FloatVectorOperations::addWithMultiply (outputImag, inputImag, factorReal, numSamples); // imag * real
        };

        void processFirstPartition (float* inputSplitComplex, float* sumBuffer) // this will overwrite the sumBuffer
        {
            const int numSamples = fftSize / 2 + SIMDRegister<float>::size();

            const float* factorReal = frequencyDomainPartitions[0];
            const float* factorImag = factorReal + numSamples;

            float* outputReal = sumBuffer;
            float* outputImag = sumBuffer + numSamples;

            float* inputReal = inputSplitComplex;
            float* inputImag = inputSplitComplex + numSamples;


            FloatVectorOperations::multiply (outputReal, inputReal, factorReal, numSamples); // real * real
            FloatVectorOperations::subtractWithMultiply (outputReal, inputImag, factorImag, numSamples); // - imag * imag

            // calculate imag part
            FloatVectorOperations::multiply (outputImag, inputReal, factorImag, numSamples); // real * imag
            FloatVectorOperations::addWithMultiply (outputImag, inputImag, factorReal, numSamples); // imag * real
        };

		//-----------------------------------------------------------------------------------------------------------------------
        void reset()
        {
            numPartitions = 0;
            partitionSize = 0;
            fftSize = 0;

            for (auto iter = frequencyDomainPartitions.begin(); iter != frequencyDomainPartitions.end(); ++iter)
                fftwf_free (*iter);
            frequencyDomainPartitions.resize (0);

        }

	// Private variables of our Worker.
    private:
        int numPartitions = 0;
        int partitionSize = 0;
        int fftSize = 0;
        std::vector<float*> frequencyDomainPartitions;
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
            const int splitComplexSize = fftSize + 2 * SIMDRegister<float>::size();

            for (int ch = 0; ch < matrixSize.inputs; ++ch)
            {
                FloatVectorOperations::clear (forwardTimeDomainBuffer[ch], fftSize);

                for (int p = 0; p < maxNumPartitionsPerInputChannel[ch]; ++p)
                    FloatVectorOperations::clear (savedFrequencyDomainBuffers[ch][p], splitComplexSize);

                savedFrequencyDomainBufferIndex[ch] = 0;
            }

            writeIndex = 0;

            // ==== clear the split complex sum buffers
            for (int chOut = 0; chOut < matrixSize.outputs; ++chOut)
                FloatVectorOperations::clear (fullBlockFreqData[chOut], splitComplexSize);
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
        const int splitComplexSize = fftSize + 2 * SIMDRegister<float>::size();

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
                    FloatVectorOperations::clear (fullBlockFreqData[chOut], splitComplexSize);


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

                            workers[ch][chOut]->process (savedFrequencyDomainBuffers[ch][index], p, fullBlockFreqData[chOut]);
                        }
                    }
                }
            }


            for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut)
                FloatVectorOperations::copy (sumBuffers[chOut], fullBlockFreqData[chOut], splitComplexSize);


            // perform current one
            for (int ch = 0; ch < numInputChannelsToProcess; ++ch)
            {
                FloatVectorOperations::copy (forwardTimeDomainBuffer[ch] + writeIndex, inBlock.getChannelPointer (ch) + startIndex, numSamplesToWrite);
                fftwf_execute (forwardTransform[ch]);

                for (int chOut = 0; chOut < numOutputChannelsToProcess; ++chOut) // process only first partition
                {
                    // let worker do the complex multiplications and copy results to the complex sum buffers
                    workers[ch][chOut]->processFirstPartition (forwardFrequencyDomainBuffer, sumBuffers[chOut]);
                }

                if (bufferCanBeFilled) // last transform can be pushed back to saved buffers
                {
                    FloatVectorOperations::copy (savedFrequencyDomainBuffers[ch][savedFrequencyDomainBufferIndex[ch]], forwardFrequencyDomainBuffer, splitComplexSize);

                    ++savedFrequencyDomainBufferIndex[ch];
                    if (savedFrequencyDomainBufferIndex[ch] >= maxNumPartitionsPerInputChannel[ch])
                        savedFrequencyDomainBufferIndex[ch] = 0;

                    FloatVectorOperations::clear (forwardTimeDomainBuffer[ch], fftSize);
                }
            }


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

            if (bufferCanBeFilled)
                writeIndex = 0;
            else
                writeIndex += numSamplesToWrite;

            samplesLeft -= numSamplesToWrite;
            startIndex += numSamplesToWrite;

        } // while (samplesLeft > 0)
    };


// Private Methods for our MatrixConvolution class.==============================================================================
private:
	//---------------------------------------------------------------------------------------------------------------------------
	void prepareFFTs()
    {
        DBG ("Preparing FFTs");
        resetFFTs();

        const int freqDomainBufferSize = fftSize + 2 * SIMDRegister<float>::size();
        const int freqDomainBufferHalf = freqDomainBufferSize / 2;

        // == forward transforms (input) ==
        // allocate input buffer
        forwardTimeDomainBuffer.resize (matrixSize.inputs);
        for (int ch = 0; ch < matrixSize.inputs; ++ch)
        {
            forwardTimeDomainBuffer[ch] = static_cast<float*> (fftwf_malloc (sizeof (float) * fftSize));
            FloatVectorOperations::clear (forwardTimeDomainBuffer[ch], fftSize);
        }

        // allocate output buffer
        forwardFrequencyDomainBuffer = static_cast<float*> (fftwf_malloc (sizeof (float) * freqDomainBufferSize));

        // plan fft
        fftwf_iodim dims;
        dims.n = fftSize;
        dims.is = 1;
        dims.os = 1;


        forwardTransform.resize (matrixSize.inputs);
        for (int ch = 0; ch < matrixSize.inputs; ++ch)
            forwardTransform[ch] = fftwf_plan_guru_split_dft_r2c (1, &dims, 0, &dims, forwardTimeDomainBuffer[ch], forwardFrequencyDomainBuffer, &forwardFrequencyDomainBuffer[freqDomainBufferHalf], FFTW_MEASURE);

        forwardTransformIsPlanned = true;

        // == inverse transform ==

        // complex sum buffers
        inverseTimeDomainBuffer = static_cast<float*> (fftwf_malloc (sizeof (float) * fftSize));

        sumBuffers.resize (matrixSize.outputs);
        fullBlockFreqData.resize (matrixSize.outputs);
        inverseTransforms.resize (matrixSize.outputs);


        for (int outCh = 0; outCh < matrixSize.outputs; ++outCh)
        {
            sumBuffers[outCh] = static_cast<float*> (fftwf_malloc (sizeof (float) * freqDomainBufferSize));
            fullBlockFreqData[outCh] = static_cast<float*> (fftwf_malloc (sizeof (float) * freqDomainBufferSize));
            FloatVectorOperations::clear (fullBlockFreqData[outCh], freqDomainBufferSize);

            inverseTransforms[outCh] = fftwf_plan_guru_split_dft_c2r (1, &dims, 0, &dims, sumBuffers[outCh], &sumBuffers[outCh][freqDomainBufferHalf], inverseTimeDomainBuffer, FFTW_MEASURE);
        }



        savedFrequencyDomainBuffers.resize (matrixSize.inputs);
        savedFrequencyDomainBufferIndex.resize (matrixSize.inputs);


        for (int inCh = 0; inCh < matrixSize.inputs; ++inCh)
        {
            savedFrequencyDomainBufferIndex[inCh] = 0;
            for (int p = 0; p < maxNumPartitionsPerInputChannel[inCh]; ++p)
            {
                savedFrequencyDomainBuffers[inCh].push_back (static_cast<float*> (fftwf_malloc (sizeof (float) * freqDomainBufferSize)));
                FloatVectorOperations::clear (savedFrequencyDomainBuffers[inCh][p], freqDomainBufferSize);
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


        if (forwardFrequencyDomainBuffer != nullptr)
            fftwf_free (forwardFrequencyDomainBuffer);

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

        while (sumBuffers.size() > 0)
        {
            const auto& realBuffer = &sumBuffers.back();
            fftwf_free (*realBuffer);
            sumBuffers.pop_back();
        }


        while (fullBlockFreqData.size() > 0)
        {
            const auto& realBuffer = &fullBlockFreqData.back();
            fftwf_free (*realBuffer);
            fullBlockFreqData.pop_back();
        }


        while (savedFrequencyDomainBuffers.size() > 0)
        {
            const auto& inputs = &savedFrequencyDomainBuffers.back();
            while (inputs->size() > 0)
            {
                const auto& element = &inputs->back();
                fftwf_free (*element);
                inputs->pop_back();
            }
            savedFrequencyDomainBuffers.pop_back();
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
    float* forwardFrequencyDomainBuffer = nullptr;
    std::vector<std::vector<float*>> savedFrequencyDomainBuffers;
    std::vector<int> savedFrequencyDomainBufferIndex;

    std::vector<fftwf_plan> forwardTransform;
    bool forwardTransformIsPlanned = false;
    int writeIndex = 0;

    // inverse transforms--------------------------------------------------------------------------------------------------------
    float* inverseTimeDomainBuffer = nullptr;
    std::vector<float*> sumBuffers;
    std::vector<float*> fullBlockFreqData;
    std::vector<fftwf_plan> inverseTransforms;
    bool inverseTransformIsPlanned = false;

    CriticalSection updatingImpulseResponse;

    // buffers-------------------------------------------------------------------------------------------------------------------
    AudioBuffer<float> overlapBuffer;

    int maxNumPartitions = 0;
};
