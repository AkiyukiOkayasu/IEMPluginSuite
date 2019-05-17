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
void ProcessWeights::loadWeights(int& expOrderMax, String fln, int fftSize,  int fsUser, int expOrderUser)
{
    const int inputOrder = 1;
    
    Vec4Float input;
    
    WeightsMeta meta;
    loadWeightsFile(fln, fftSize, fsUser, input, meta);
    
    // H5TODO
    int ncnEars = meta.nEars;
    int inputOrderMax = meta.orderIn;
    expOrderMax = meta.orderExp;
    
    if (inputOrderMax != inputOrder)
        throw MyException(ERR_INVALID_WEIGHTS_FILE, String("Input order must be 1"));
    if (expOrderMax<MinAccuracySliderValue)
        throw MyException(ERR_INVALID_WEIGHTS_FILE, String("Too low expansion order."));
    if (expOrderMax<expOrderUser)
        DBG("Warning: File has smaller expansion order than requested." );
    
    // limit order to order chosen by user
    const int expOrder = min(expOrderMax, expOrderUser);
    m_nshExp = pow(expOrder+1,2);
    
    m_inCh  = meta.nshIn;
    
    m_validFileLoaded = true;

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
void ProcessWeights::loadWeightsFile(const String& fln, const int padded_length, const int fsUser, Vec4Float& paddedWeights, WeightsMeta &meta) const
{
    Vec4Float weights;
    h5read(fln, weights, meta);
    

    if(meta.nsmpls > MinFFTSize)
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nsmpl > MinFFTSize).");
    if(meta.nsmpls%2 != 0)
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nsmpl%2 != 0).");
    if(meta.nshIn > m_maxInCh )
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nshIn > m_maxInCh).");
    if(meta.nEars != m_outCh)
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nEars != m_outCh).");
    if(meta.nshExp<pow(MinAllowedExpansionOrder+1,2))
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (SH order too low).");
    if(meta.nshExp>pow(MaxAllowedExpansionOrder+1,2))
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (SH order too high).");
    if( (sqrt((double)meta.nshExp)-1. - floor(sqrt((double)meta.nshExp)-1.)) != 0. )
        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (invalid number of SHs).");
    
    if( (meta.orderExp > MaxAllowedExpansionOrder)
       || (meta.orderExp < MinAllowedExpansionOrder)
       || (pow(meta.orderExp+1,2) != meta.nshExp) )
        throw MyException(ERR_INVALID_WEIGHTS_FILE, "Invalid expansion order.");

    
    vecresize(paddedWeights, meta.nshExp, meta.nEars, meta.nshIn, padded_length); // TODO last dim = ?

    // resampling
    Vec4Float resampledWeights;
    meta.nsmpls = resampleWeights(weights, resampledWeights, fsUser, meta.fs, meta.nshExp, meta.nEars, meta.nshIn, meta.nsmpls);
    
    /* get full weights variable, zero padding */
    int n1;
    for (int sh=0; sh<meta.nshExp; sh++) {
        for (int ear=0; ear<meta.nEars; ear++) {
            for (int sh_in=0; sh_in<meta.nshIn; sh_in++) {
                n1 = 0;
                for (int n=0; n<meta.nsmpls/2; n++) /* first half */
                   paddedWeights[sh][ear][sh_in][n] = resampledWeights[sh][ear][sh_in][n1++];
                    // paddedWeights[sh][ear][sh_in][n] = resampledWeights(sh,ear,sh_in,n1++);
                
                /* (zero in between */
                for (int n2=meta.nsmpls/2; n2<(padded_length-meta.nsmpls/2); n2++)
                    paddedWeights[sh][ear][sh_in][n2] = 0;
                for (int n2=padded_length-meta.nsmpls/2; n2<padded_length; n2++) /* second half */
                   paddedWeights[sh][ear][sh_in][n2] = resampledWeights[sh][ear][sh_in][n1++];
                    // paddedWeights[sh][ear][sh_in][n2] = resampledWeights(sh,ear,sh_in,n1++);
            }
        }
    }
}


//==============================================================================
void ProcessWeights::h5read(const String& fln, Vec4Float &weights, WeightsMeta &meta) const
{
    const int weightsRank (4);
    hid_t       h5_file, h5_dataset;         /* handles */
    hid_t       h5_datatype, h5_dataspace;
    H5T_class_t h5_t_class;                 /* data type class */
    H5T_order_t h5_data_order;                 /* data order */
    size_t      h5_tsize;                  /* data element size */
    vector<hsize_t> h5_dims_in(weightsRank);
    herr_t      h5_err_status;
    int  h5_status_n, h5_rank;
    
    /*
     * Open the file and the dataset.
     */
    h5_file = H5Fopen(fln.getCharPointer(), H5F_ACC_RDONLY, H5P_DEFAULT);
    if (h5_file < 0) {
        jassertfalse;
        throw MyException(ERR_READ, "Could not read: " + fln );
    }
    h5_dataset = H5Dopen2(h5_file, H5WeightsVarWeights.getCharPointer(), H5P_DEFAULT);
    
    /*
     * Get datatype and dataspace handles and then query
     * dataset class, order, size, rank and dimensions.
     */
    h5_datatype  = H5Dget_type(h5_dataset);     /* datatype handle */
    h5_t_class     = H5Tget_class(h5_datatype);
    if (h5_t_class != H5T_FLOAT) throw MyException(ERR_INVALID_WEIGHTS_FILE, "Weights must be floating point.");
    h5_data_order     = H5Tget_order(h5_datatype);
    h5_tsize  = H5Tget_size(h5_datatype);
    printf(" Data size is %d \n", (int)h5_tsize);
    h5_dataspace = H5Dget_space(h5_dataset);    /* dataspace handle */
    h5_rank      = H5Sget_simple_extent_ndims(h5_dataspace);
    if(h5_rank!=weightsRank)
        throw MyException(ERR_INVALID_DIMENSIONS, "Weights must be rank 4.");
    h5_status_n  = H5Sget_simple_extent_dims(h5_dataspace, h5_dims_in.data(), NULL);
    if (h5_status_n < 0) {
        jassertfalse;
        throw MyException(ERR_READ, "Could not read dataspace.");
    }
    
    // read attributes
    int h5_fs, h5_orderExp, h5_orderIn;
    hid_t h5_status, attr, space;
    attr = H5Aopen(h5_dataset, H5WeightsAttFs.getCharPointer(), H5P_DEFAULT);
    space = H5Aget_space(attr);
    h5_status = H5Aread (attr, H5T_NATIVE_INT, &h5_fs);
    if (h5_status != 0)
        throw MyException(ERR_INVALID_WEIGHTS_FILE, "Could not read sampling frequency.");
    attr = H5Aopen(h5_dataset, H5WeightsAttExpOrder.getCharPointer(), H5P_DEFAULT);
    space = H5Aget_space(attr);
    h5_status = H5Aread (attr, H5T_NATIVE_INT, &h5_orderExp);
    if (h5_status != 0)
        throw MyException(ERR_INVALID_WEIGHTS_FILE, "Could not read expansion order.");
    if (pow(h5_orderExp+1, 2) != static_cast<int>(h5_dims_in.at(0)))
        throw MyException(ERR_INVALID_DIMENSIONS, "Mismatch between expansion order and number of SH coeff's.");
    attr = H5Aopen(h5_dataset, H5WeightsAttOrderIn.getCharPointer(), H5P_DEFAULT);
    space = H5Aget_space(attr);
    h5_status = H5Aread (attr, H5T_NATIVE_INT, &h5_orderIn);
    if (h5_status != 0)
        throw MyException(ERR_INVALID_WEIGHTS_FILE, "Could not read input order.");
    if (pow(h5_orderIn+1, 2) != static_cast<int>(h5_dims_in.at(2)))
        throw MyException(ERR_INVALID_DIMENSIONS, "Mismatch between expansion order and number of SH coeff's.");
   

    meta.fs       = h5_fs;
    meta.orderIn  = h5_orderIn;
    meta.orderExp = h5_orderExp;
    meta.nshExp = static_cast<int>(h5_dims_in.at(0));
    meta.nEars  = static_cast<int>(h5_dims_in.at(1));
    meta.nshIn  = static_cast<int>(h5_dims_in.at(2));
    meta.nsmpls = static_cast<int>(h5_dims_in.at(3));

    
    const int dim1 (static_cast<int>(h5_dims_in.at(0)));
    const int dim2 (static_cast<int>(h5_dims_in.at(1)));
    const int dim3 (static_cast<int>(h5_dims_in.at(2)));
    const int dim4 (static_cast<int>(h5_dims_in.at(3)));
    
    float* input = new float[dim1*dim2*dim3*dim4];
    
    h5_err_status = H5Dread(h5_dataset, H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL, H5P_DEFAULT, input);
    if (h5_err_status < 0) {
        jassertfalse;
        throw MyException(ERR_READ, "Could not read " + fln);

    }

    vecresize(weights, meta.nshExp, meta.nEars, meta.nshIn, meta.nsmpls);

    for (int d1=0; d1<dim1; d1++) {
        for (int d2=0; d2<dim2; d2++) {
            for (int d3=0; d3<dim3; d3++) {
                for (int d4=0; d4<dim4; d4++)
                    weights[d1][d2][d3][d4] = input[d1*dim2*dim3*dim4 + d2*dim3*dim4 + d3*dim4 + d4];
            }
        }
    }
    
    DBG("H5 DATASET " << (h5_dataset) );
    DBG("H5 ERR STATUS " << (h5_err_status) );
    DBG("h5 dims: " << h5_dims_in[0] << " " << h5_dims_in[1] << " "<< h5_dims_in[2] << " "<< h5_dims_in[3] << " ");
    
    
    h5_status = H5Aclose (attr);
    h5_status = H5Sclose (space);
    H5Tclose(h5_datatype);
    H5Dclose(h5_dataset);
    H5Sclose(h5_dataspace);
    H5Fclose(h5_file);
    
    delete[] input;
}


//==============================================================================
int ProcessWeights::resampleWeights(const Vec4Float &weights,   Vec4Float &resampledWeights, int targetFs, int fs, int nshExp, int nEars, int nshIn, int nsmpl) const
{
    double factorReading = (double)fs / (double)targetFs;
    int resampledLen = std::ceil((double)nsmpl / factorReading);

    vecresize(resampledWeights, nshExp, nEars, nshIn, resampledLen);
    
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
//                inBuf.copyFrom(0, 0, &weights(shRec,lr,shIn,0), nsmpl);  // input: convert to audio buffer
                resamplingSource.prepareToPlay(resampledLen, targetFs);
                info.startSample = 0;
                info.numSamples = resampledLen;
                info.buffer = &resampledIRsBuf;
                resamplingSource.getNextAudioBlock(info);
                for(int smpl=0; smpl<resampledLen; smpl++)  
                   resampledWeights[shRec][lr][shIn][smpl] = resampledIrsBufReadPtr[smpl];
                    // resampledWeights(shRec,lr,shIn,smpl) = resampledIrsBufReadPtr[smpl];
            }
        }
    }
    return resampledLen;
}


//==============================================================================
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




