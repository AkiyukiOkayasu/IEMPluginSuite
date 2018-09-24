#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
using namespace dsp;

class VirtualProduktionsstudioProcessor : public ProcessorBase
{
public:
	VirtualProduktionsstudioProcessor()
    {
		ConvolutionArr[0].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR01_FL_wav, BinaryData::Produktionsstudio_BRIR01_FL_wavSize, true, false, 0, false);
		ConvolutionArr[1].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR02_FR_wav, BinaryData::Produktionsstudio_BRIR02_FR_wavSize, true, false, 0, false);
		ConvolutionArr[2].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR03_C_wav, BinaryData::Produktionsstudio_BRIR03_C_wavSize, true, false, 0, false);
		ConvolutionArr[3].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR04_LFE_wav, BinaryData::Produktionsstudio_BRIR04_LFE_wavSize, true, false, 0, false);
		ConvolutionArr[4].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR05_RL_wav, BinaryData::Produktionsstudio_BRIR05_RL_wavSize, true, false, 0, false);
		ConvolutionArr[5].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR06_RR_wav, BinaryData::Produktionsstudio_BRIR06_RR_wavSize, true, false, 0, false);
		ConvolutionArr[6].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR07_SL_wav, BinaryData::Produktionsstudio_BRIR07_SL_wavSize, true, false, 0, false);
		ConvolutionArr[7].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR08_SR_wav, BinaryData::Produktionsstudio_BRIR08_SR_wavSize, true, false, 0, false);
		ConvolutionArr[8].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR09_TFL_wav, BinaryData::Produktionsstudio_BRIR09_TFL_wavSize, true, false, 0, false);
		ConvolutionArr[9].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR10_TFR_wav, BinaryData::Produktionsstudio_BRIR10_TFR_wavSize, true, false, 0, false);
		ConvolutionArr[10].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR11_TRL_wav, BinaryData::Produktionsstudio_BRIR11_TRL_wavSize, true, false, 0, false);
		ConvolutionArr[11].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR12_TRR_wav, BinaryData::Produktionsstudio_BRIR12_TRR_wavSize, true, false, 0, false);
		ConvolutionArr[12].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR13_VOG_wav, BinaryData::Produktionsstudio_BRIR13_VOG_wavSize, true, false, 0, false);
        ConvolutionArr[13].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR14_Behringer_wav, BinaryData::Produktionsstudio_BRIR14_Behringer_wavSize, true, false, 0, false);
        ConvolutionArr[14].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR15_TannoyL_wav, BinaryData::Produktionsstudio_BRIR15_TannoyL_wavSize, true, false, 0, false);
        ConvolutionArr[15].loadImpulseResponse(BinaryData::Produktionsstudio_BRIR16_TannoyR_wav, BinaryData::Produktionsstudio_BRIR16_TannoyR_wavSize, true, false, 0, false);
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
