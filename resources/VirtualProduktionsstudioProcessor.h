#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
using namespace dsp;

class VirtualProduktionsstudioProcessor : public ProcessorBase
{
public:
	VirtualProduktionsstudioProcessor()
    {
		ConvolutionArr[0].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_01_FrontLeft_wav, BinaryData::Produktionsstudio_KU100_01_FrontLeft_wavSize, true, false, 0, false);
		ConvolutionArr[1].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_02_FrontRight_wav, BinaryData::Produktionsstudio_KU100_02_FrontRight_wavSize, true, false, 0, false);
		ConvolutionArr[2].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_03_Center_wav, BinaryData::Produktionsstudio_KU100_03_Center_wavSize, true, false, 0, false);
		ConvolutionArr[3].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_04_LFE_wav, BinaryData::Produktionsstudio_KU100_04_LFE_wavSize, true, false, 0, false);
		ConvolutionArr[4].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_05_RearLeft_wav, BinaryData::Produktionsstudio_KU100_05_RearLeft_wavSize, true, false, 0, false);
		ConvolutionArr[5].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_06_RearRight_wav, BinaryData::Produktionsstudio_KU100_06_RearRight_wavSize, true, false, 0, false);
		ConvolutionArr[6].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_07_SideLeft_wav, BinaryData::Produktionsstudio_KU100_07_SideLeft_wavSize, true, false, 0, false);
		ConvolutionArr[7].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_08_SideRight_wav, BinaryData::Produktionsstudio_KU100_08_SideRight_wavSize, true, false, 0, false);
		ConvolutionArr[8].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_09_TopFrontLeft_wav, BinaryData::Produktionsstudio_KU100_09_TopFrontLeft_wavSize, true, false, 0, false);
		ConvolutionArr[9].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_10_TopFrontRight_wav, BinaryData::Produktionsstudio_KU100_10_TopFrontRight_wavSize, true, false, 0, false);
		ConvolutionArr[10].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_11_TopRearLeft_wav, BinaryData::Produktionsstudio_KU100_11_TopRearLeft_wavSize, true, false, 0, false);
		ConvolutionArr[11].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_12_TopRearRight_wav, BinaryData::Produktionsstudio_KU100_12_TopRearRight_wavSize, true, false, 0, false);
		ConvolutionArr[12].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_13_VOG_wav, BinaryData::Produktionsstudio_KU100_13_VOG_wavSize, true, false, 0, false);
        ConvolutionArr[13].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_14_Behritone_wav, BinaryData::Produktionsstudio_KU100_14_Behritone_wavSize, true, false, 0, false);
        ConvolutionArr[14].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_15_TannoyLeft_wav, BinaryData::Produktionsstudio_KU100_15_TannoyLeft_wavSize, true, false, 0, false);
        ConvolutionArr[15].loadImpulseResponse(BinaryData::Produktionsstudio_KU100_16_TannoyRight_wav, BinaryData::Produktionsstudio_KU100_16_TannoyRight_wavSize, true, false, 0, false);
	};

	void prepare(const ProcessSpec & spec)
	{
        ProcessSpec stereoSpec = spec;
        stereoSpec.numChannels = 2;
		for (int i = 0; i < 16; i++)
		{
			ConvolutionArr[i].prepare (stereoSpec);
		}

		copyBuffer.setSize(32, spec.maximumBlockSize, true, true, true);
	};

	void process(const ProcessContextReplacing<float> &context)
	{
		AudioBlock<float> inBlock = context.getInputBlock();
		AudioBlock<float> outBlock = context.getOutputBlock();
		ProcessContextNonReplacing<float> forwardContext(inBlock, outBlock);
		process(forwardContext);
	}

	void process(const ProcessContextNonReplacing<float> &context)
	{
		AudioBlock<float> inBlock = context.getInputBlock();
		AudioBlock<float> outBlock = context.getOutputBlock();
		const int numSamples = (int) inBlock.getNumSamples();
		const int numSrcChan = (int) inBlock.getNumChannels();
		jassert (numSrcChan <= 16);

        const int nCh = jmin (numSrcChan, 16);

		for (int ch = 0; ch < nCh; ++ch) // copy
		{
			copyBuffer.copyFrom(2 * ch, 0, inBlock.getChannelPointer(ch), numSamples);
			copyBuffer.copyFrom(2 * ch + 1, 0, inBlock.getChannelPointer(ch), numSamples);
		}

		for (int ch = 0; ch < nCh; ++ch)  // processing
		{
			float *channelPointers[2];
			channelPointers[0] = copyBuffer.getWritePointer(2 * ch);
			channelPointers[1] = copyBuffer.getWritePointer(2 * ch + 1);

			AudioBlock<float> block(channelPointers, 2, numSamples);
			ProcessContextReplacing<float> context(block);

			ConvolutionArr[ch].process(context);

			//write back
            FloatVectorOperations::add(outBlock.getChannelPointer(0), copyBuffer.getWritePointer(2 * ch), numSamples);
            FloatVectorOperations::add(outBlock.getChannelPointer(1), copyBuffer.getWritePointer(2 * ch + 1), numSamples);
		}
	};

	void reset() {};

private:
	AudioBuffer<float> copyBuffer;
	Convolution ConvolutionArr[16];
};
