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

#include "ProcessWeights.h"

using namespace std;

ProcessWeights::ProcessWeights(int nInChMax, int nOutCh) :
m_maxInCh(nInChMax),
m_inCh(nInChMax),
m_outCh(nOutCh),
m_nshExp(0),
m_name(""),
m_init(false),
m_validFileLoaded(false),
m_isAllocated(false)
{
}


ProcessWeights::~ProcessWeights()
{
}


//==============================================================================
/**
 @brief         Load weights for selected order.
 
 @param[out]    expOrderMax maximum available expansion order
 @param[in]     netCDFWeightsFln File name of NetCDF file to load
 @param[in]     fftSize FFT Size
 @param[in]     expOrderUser selected expansion order
 */
void ProcessWeights::loadWeights(int& expOrderMax, String netCDFWeightsFln, int fftSize,  int fsUser, int expOrderUser)
{
    const int inputOrder = 1;
    
    // TODO: use only fftsize2+1

    Vec4Float input;
    
    /* read netCDF input file and check */
    int ncnEars;
    int inputOrderMax;

    loadWeightsFromFile(/* output: */ input, inputOrderMax, expOrderMax, ncnEars,
                        /*  input: */ netCDFWeightsFln, fftSize, fsUser);
    

    //const int ncnshIn (pow(ncInputOrder+1,2));
    //const int ncnshExp (pow(ncExpOrder+1,2));
    
    if (inputOrderMax != inputOrder)
        throw MyException(ERR_INVALID_WEIGHTS_File, String("Input order must be 1"));
    if (expOrderMax<MinAccuracySliderValue)
        throw MyException(ERR_INVALID_WEIGHTS_File, String("Too low expansion order."));
    if (expOrderMax<expOrderUser)
        cout << "Warning: File has smaller expansion order than requested." << endl;
    
    const int expOrder = min(expOrderMax, expOrderUser);
    //const int inputOrder = min(inputOrderMax, inputOrderUser);
    
    m_nshExp = pow(expOrder+1,2);
    m_inCh   = pow(inputOrder+1,2);
    
    m_validFileLoaded = true;
    //ncExpOrder = sqrt(ncnshExp)-1; // (return value)
    //ncInputOrder  = sqrt(ncnshIn)-1;  // (return value)
    //m_inCh = ncnshIn;

    float           *fftwIn = (float *)         fftwf_malloc(sizeof(float)         * fftSize);
    fftwf_complex  *fftwOut = (fftwf_complex *) fftwf_malloc(sizeof(fftwf_complex) * fftSize);
    fftwf_plan plan_forward = fftwf_plan_dft_r2c_1d(fftSize, fftwIn, fftwOut, FFTW_ESTIMATE);
    
    /* alloc weights matrix  fftSize2Total+1 (?) numInCh*/
    vecresize(m_wSH, fftSize, ncnEars, m_inCh, m_nshExp, 2 /* re, im */);
    
    /* fft of weight IRs */
    for (int d1c=0; d1c<ncnEars; d1c++) {
        for (int d2c=0; d2c<m_nshExp; d2c++) { // only until needed order
            for (int d3c=0; d3c<m_inCh; d3c++) {
                
                /* transform */
                for (int d4c=0; d4c<fftSize; d4c++)
                    //     f            sh   lr   in   f
                    fftwIn[d4c] = input[d2c][d1c][d3c][d4c];
                
                fftwf_execute(plan_forward);
                
                /* copy non-redundand part into weights vector */
                for (int d4c=0; d4c<fftSize; d4c++) {
                    //        f    lr   in   sh                   f
                    m_wSH[d4c][d1c][d3c][d2c][Real] = fftwOut[d4c][Real];
                    m_wSH[d4c][d1c][d3c][d2c][Imag] = fftwOut[d4c][Imag];
                }
            }
        }
    }
    
    /* alloc b_sh vector */
    vecresize(m_wEval, fftSize, ncnEars, m_inCh, 2);
    
    fftwf_destroy_plan(plan_forward);
    fftwf_free(fftwOut);
    
    m_isAllocated = true;
}


//==============================================================================
void ProcessWeights::loadWeightsFromFile(Vec4Float& paddedWeights, int& orderIn, int& orderExp, int& nEars,
                                  const String& ncWeightsFln, const int pad, const int fsUser) const
{
    
    NcError ncErr(NcError::verbose_nonfatal);
    
    /*
     dim order: ears, shExp, shInput, frequencyBins
     */
    
    cout << "loadWeightsAndCheck, fln: " << ncWeightsFln << endl;
    
    
    NcFile dataFile(ncWeightsFln.getCharPointer(), NcFile::ReadOnly);
    if (!dataFile.is_valid()) {
        throw MyException(ERR_INVALID_WEIGHTS_File, String("Couldn't open file: ") += ncWeightsFln );
    }
    
    if (dataFile.num_dims() != 4)
        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid number of dimensions.");
    if (dataFile.num_vars() != 1)
        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid number of variables.");
    
    
    int nshIn, nshExp, nsmpl;
    
    try {
        nshExp = (int)dataFile.get_dim(NcWeightsDimShExp.getCharPointer())->size();
        nEars  = (int)dataFile.get_dim(NcWeightsDimEars.getCharPointer())->size();
        nshIn  = (int)dataFile.get_dim(NcWeightsDimShIn.getCharPointer())->size();
        nsmpl  = (int)dataFile.get_dim(NcWeightsDimBins.getCharPointer())->size();
    }
    catch (exception &e) {
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file");
    }
    
    if(nsmpl > MinFFTSize)
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nsmpl > MinFFTSize).");
    if(nsmpl%2 != 0)
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nsmpl%2 != 0).");
    if(nshIn > m_maxInCh )
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nshIn > m_maxInCh).");
    if(nEars != m_outCh)
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nEars != m_outCh).");
    if(nshExp<pow(MinAllowedExpansionOrder+1,2))
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (SH order too low).");
    if(nshExp>pow(MaxAllowedExpansionOrder+1,2))
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (SH order too high).");
    if( (sqrt((double)nshExp)-1. - floor(sqrt((double)nshExp)-1.)) != 0. )
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (invalid number of SHs).");
    
    
    NcVar *var;
    if(!(var = dataFile.get_var(NcWeightsVarWeights.getCharPointer())))
        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load variable ") += NcWeightsVarWeights);
    
    /* get and check sample rate */
    NcAtt *weightsFs;
    if(!(weightsFs = var->get_att(NcWeightsAttFs.getCharPointer())))
        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load attribute ") += NcWeightsAttFs);
    
//    if(weightsFs->as_int(0) != WeightsGenerationSampleRate)
//        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid sample rate.");
    
    /* get inputOrder */
    NcAtt *weightsOrderIn;
    if(!(weightsOrderIn = var->get_att(NcWeightsAttOrderIn.getCharPointer())))
        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load attribute ") += NcWeightsAttOrderIn);
    
    
    orderIn = weightsOrderIn->as_int(0);
    
    /* check input order */
    //    if( (orderIn > MaxAllowedInputOrder) || (pow(orderIn+1,2) != nshIn) )
    //        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid input order.");
    
    /* get expansion order */
    NcAtt *weightsOrderExp;
    if(!(weightsOrderExp = var->get_att(NcWeightsAttExpOrder.getCharPointer())))
        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load attribute ") += NcWeightsAttExpOrder);
    
    orderExp = weightsOrderExp->as_int(0);
    
    /* check expansion order */
    if( (orderExp > MaxAllowedExpansionOrder)
       || (orderExp < MinAllowedExpansionOrder)
       || (pow(orderExp+1,2) != nshExp) )
        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid expansion order.");
    
    
    
    
    
    
    
    vecresize(paddedWeights, nshExp, nEars, nshIn, pad);

#if READ_WEIGHTS_RECORD_WISE
    assert(false); // Resampling is not implemented here!
    float weights[dim2Len][dim3Len][dim4Len];
    int n1;
    for (int shRec=0; shRec<nshExp; shRec++) {
        // Read the data one record at a time.
        if (!var->set_cur(shRec, 0, 0, 0))
            throw MyException(ERR_NETCDF, "couldn't set record");
        if (!var->get(&weights[0][0][0], 1, dim2Len, dim3Len, dim4Len))
            throw MyException(ERR_NETCDF, "couldn't get variable");
        
        // zero-padding, write to output
        for (int lr=0; lr<nEars; lr++) {
            for (int wxyz=0; wxyz<nshIn; wxyz++) {
                n1 = 0;
                for (int n=0; n<nsmpl/2; n++) /* first half */
                    paddedWeights[shRec][lr][wxyz][n] = weights[lr][wxyz][n1++];
                /* (zero in between */
                for (int n2=nsmpl/2; n2<(pad-nsmpl/2); n2++)
                    paddedWeights[shRec][lr][wxyz][n2] = 0;
                for (int n2=pad-nsmpl/2; n2<pad; n2++) /* second half */
                    paddedWeights[shRec][lr][wxyz][n2] = weights[lr][wxyz][n1++];
            }
        }
    }
#else
    auto dims = boost::extents[nshExp][nEars][nshIn][nsmpl];
    boost::multi_array<float, 4> weights(dims);
    
    if(!var->get(&weights[0][0][0][0], nshExp, nEars, nshIn, nsmpl))
        throw MyException(ERR_NETCDF, "couldn't read weights");
    
    // resampling
    boost::multi_array<float, 4> resampledWeights;
    nsmpl = resampleWeights(weights, resampledWeights, fsUser, weightsFs->as_int(0), nshExp, nEars, nshIn, nsmpl);
    
    
    /* get full weights variable, zero padding */
    int n1;
    for (int shRec=0; shRec<nshExp; shRec++) {
        for (int lr=0; lr<nEars; lr++) {
            for (int wxyz=0; wxyz<nshIn; wxyz++) {
                n1 = 0;
                for (int n=0; n<nsmpl/2; n++) /* first half */
                    paddedWeights[shRec][lr][wxyz][n] = resampledWeights[shRec][lr][wxyz][n1++];
                /* (zero in between */
                for (int n2=nsmpl/2; n2<(pad-nsmpl/2); n2++)
                    paddedWeights[shRec][lr][wxyz][n2] = 0;
                for (int n2=pad-nsmpl/2; n2<pad; n2++) /* second half */
                    paddedWeights[shRec][lr][wxyz][n2] = resampledWeights[shRec][lr][wxyz][n1++];
            }
        }
    }
#endif
}


int ProcessWeights::resampleWeights(const boost::multi_array<float, 4> &weights,
                                    boost::multi_array<float, 4> &resampledWeights,
                                    int targetFs, int fs, int nshExp, int nEars, int nshIn, int nsmpl) const
{
    double factorReading = (double)fs / (double)targetFs;
    int resampledLen = std::ceil((double)nsmpl / factorReading);
    auto resampledDims = boost::extents[nshExp][nEars][nshIn][resampledLen];
    resampledWeights.resize(resampledDims);
    int nCh = 1;
    AudioBuffer<float> resampledIRsBuf(nCh,resampledLen);
    const float* resampledIrsBufReadPtr = resampledIRsBuf.getReadPointer(0);
    AudioSampleBuffer inBuf(nCh,nsmpl);
    MemoryAudioSource memorySource (inBuf, false);
    ResamplingAudioSource resamplingSource (&memorySource, false, nCh);
    resamplingSource.setResamplingRatio (factorReading);
    AudioSourceChannelInfo info;

    for (int shRec=0; shRec<nshExp; shRec++) {
        for (int lr=0; lr<nEars; lr++) {
            for (int shIn=0; shIn<nshIn; shIn++) {
                inBuf.copyFrom(0, 0, &weights[shRec][lr][shIn][0], nsmpl);  // input: convert to audio buffer
                resamplingSource.prepareToPlay(resampledLen, targetFs);
                info.startSample = 0;
                info.numSamples = resampledLen;
                info.buffer = &resampledIRsBuf;
                resamplingSource.getNextAudioBlock(info);
                for(int smpl=0; smpl<resampledLen; smpl++)  // output: convert to boost multi_array
                    resampledWeights[shRec][lr][shIn][smpl] = resampledIrsBufReadPtr[smpl];
            }
        }
    }
    return resampledLen;
}


//==============================================================================
/**
 @brief     Clear member vectors.
 */
void ProcessWeights::clearWeights()
{
    if (m_isAllocated) {
        m_wSH.clear();
        m_wSH.shrink_to_fit();
        m_wEval.clear();
        m_wEval.shrink_to_fit();
        
        m_validFileLoaded = false;
        m_isAllocated = false;
    }
}




//==============================================================================
/**
 @brief         Weights evaluation for DOA and matrix multiplication with input.
 
 @param[in]     fstart      First bin to process in current thread
 @param[in]     fstop       Last bin to proces in current thread
 @param[in]     sh          Spherical harmonics evaluated at DOA for each frequency bin
 @param[in]     input       Frequency-domain ambisonic input signal
 @param[out]    output      Frequency-domain binaural output signal
 @param[in]     fftwDist    Distance between succeeding data block in FFTW array
 */
void ProcessWeights::multiplyWeights(int fstart, int fstop, const std::vector<float*>& sh,
                              const fftwf_complex* input, fftwf_complex* output, int fftwDist)
{
    if (m_validFileLoaded) {
        // TODO: verhindern, dass nsh>nshmax
        for (int bin=fstart; bin<=fstop; bin++) {
            for (int lr=0; lr<2; lr++) {
                for (int wxyz=0; wxyz<m_inCh; wxyz++) {
                    m_wEval[bin][lr][wxyz][Real] = 0;
                    m_wEval[bin][lr][wxyz][Imag] = 0;
                    for(int shid=0; shid<m_nshExp; shid++) {
                        // TODO: rename, bsh = sh weights evaluated at Omega_1
                        m_wEval[bin][lr][wxyz][Real] += m_wSH[bin][lr][wxyz][shid][Real] * sh[bin][shid];
                        m_wEval[bin][lr][wxyz][Imag] -= m_wSH[bin][lr][wxyz][shid][Imag] * sh[bin][shid];
                    }
                }
            }
        }
        
        /* multiply b vectors with in put signal vectors */
        for (int bin=fstart; bin<=fstop; bin++) {
            for (int lr=0; lr<2; lr++) {
                output[lr*fftwDist+bin][Real] = 0;
                output[lr*fftwDist+bin][Imag] = 0;
                for (int wxyz=0; wxyz<m_inCh; wxyz++) {
                    // TODO conjugate - signs?
                    output[lr*fftwDist+bin][Real] += input[wxyz*fftwDist+bin][Real] * m_wEval[bin][lr][wxyz][Real]
                                                   - input[wxyz*fftwDist+bin][Imag] * m_wEval[bin][lr][wxyz][Imag];
                    output[lr*fftwDist+bin][Imag] += input[wxyz*fftwDist+bin][Real] * m_wEval[bin][lr][wxyz][Imag]
                                                   + input[wxyz*fftwDist+bin][Imag] * m_wEval[bin][lr][wxyz][Real];
                }
            }
        }
    }
    else { /* set to zero  if invalid file */
        for (int bin=fstart; bin<=fstop; bin++) {
            for (int lr=0; lr<2; lr++) {
                output[lr*fftwDist+bin][Real] = 0;
                output[lr*fftwDist+bin][Imag] = 0;
            }
        }
    }
}




