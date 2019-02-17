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

const String dataset_name = "weights";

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


    

//    loadWeightsFromFile(/* output: */ input, inputOrderMax, expOrderMax, ncnEars,
//                        /*  input: */ netCDFWeightsFln, fftSize, fsUser);
    
    WeightsMeta meta;
    loadWeightsFromFile(netCDFWeightsFln, fftSize, fsUser, input, meta);
    
    // H5TODO
    ncnEars = meta.nEars;
    inputOrderMax = meta.orderIn;
    expOrderMax = meta.orderExp;
    

    //const int ncnshIn (pow(ncInputOrder+1,2));
    //const int ncnshExp (pow(ncExpOrder+1,2));
    
    if (inputOrderMax != inputOrder)
        throw MyException(ERR_INVALID_WEIGHTS_File, String("Input order must be 1"));
    if (expOrderMax<MinAccuracySliderValue)
        throw MyException(ERR_INVALID_WEIGHTS_File, String("Too low expansion order."));
    if (expOrderMax<expOrderUser)
        cout << "Warning: File has smaller expansion order than requested." << endl;
    
    // limit order to order chosen by user
    const int expOrder = min(expOrderMax, expOrderUser);
    //const int inputOrder = min(inputOrderMax, inputOrderUser);
    m_nshExp = pow(expOrder+1,2);
    
//    m_inCh   = pow(inputOrder+1,2);
    m_inCh  = meta.nshIn;
    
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
void ProcessWeights::loadWeightsFromFile(const String& fln, const int padded_length, const int fsUser, Vec4Float& paddedWeights, WeightsMeta &meta) const
// int& orderIn, int& orderMax, int& nEars, const String& fln, const int pad,  const int fsUser) const;
{
    
//    NcError ncErr(NcError::verbose_nonfatal);
    
    /*
     dim order: ears, shExp, shInput, frequencyBins
     */
    
    // MDArray4<float> md_weights;
    Vec4Float weights;
    h5read(fln, weights, meta);
//    vecresize(weights, 441, 2, 4, 512);
    
    cout << "loadWeightsAndCheck, fln: " << fln << endl;
    
    
//    NcFile dataFile(fln.getCharPointer(), NcFile::ReadOnly);
//    if (!dataFile.is_valid()) {
//        throw MyException(ERR_INVALID_WEIGHTS_File, String("Couldn't open file: ") += fln );
//    }
    
//    if (dataFile.num_dims() != 4)
//        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid number of dimensions.");
//    if (dataFile.num_vars() != 1)
//        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid number of variables.");
    
    
//    int nshIn, nshExp, nsmpl;
    
//    try {
//        nshExp = (int)dataFile.get_dim(NcWeightsDimShExp.getCharPointer())->size();
//        nEars  = (int)dataFile.get_dim(NcWeightsDimEars.getCharPointer())->size();
//        nshIn  = (int)dataFile.get_dim(NcWeightsDimShIn.getCharPointer())->size();
//        nsmpl  = (int)dataFile.get_dim(NcWeightsDimBins.getCharPointer())->size();
//    }
//    catch (exception &e) {
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file");
//    }
    
//    if(nsmpl > MinFFTSize)
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nsmpl > MinFFTSize).");
//    if(nsmpl%2 != 0)
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nsmpl%2 != 0).");
//    if(nshIn > m_maxInCh )
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nshIn > m_maxInCh).");
//    if(nEars != m_outCh)
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (nEars != m_outCh).");
//    if(nshExp<pow(MinAllowedExpansionOrder+1,2))
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (SH order too low).");
//    if(nshExp>pow(MaxAllowedExpansionOrder+1,2))
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (SH order too high).");
//    if( (sqrt((double)nshExp)-1. - floor(sqrt((double)nshExp)-1.)) != 0. )
//        throw MyException(ERR_INVALID_DIMENSIONS, "Invalid dimensions in weights file (invalid number of SHs).");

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
    
//    NcVar *var;
//    if(!(var = dataFile.get_var(NcWeightsVarWeights.getCharPointer())))
//        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load variable ") += NcWeightsVarWeights);
    
    /* get and check sample rate */
//    NcAtt *weightsFs;
//    if(!(weightsFs = var->get_att(NcWeightsAttFs.getCharPointer())))
//        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load attribute ") += NcWeightsAttFs);
    // H5TODO
    
    /* get inputOrder */
//    NcAtt *weightsOrderIn;
//    if(!(weightsOrderIn = var->get_att(NcWeightsAttOrderIn.getCharPointer())))
//        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load attribute ") += NcWeightsAttOrderIn);
//    orderIn = weightsOrderIn->as_int(0);
    
    
    /* get expansion order */
//    NcAtt *weightsOrderExp;
//    if(!(weightsOrderExp = var->get_att(NcWeightsAttExpOrder.getCharPointer())))
//        throw MyException(ERR_INVALID_DIMENSIONS, String("Couldn't load attribute ") += NcWeightsAttExpOrder);
//
//    orderExp = weightsOrderExp->as_int(0);
//
    /* check expansion order */
//    if( (orderExp > MaxAllowedExpansionOrder)
//       || (orderExp < MinAllowedExpansionOrder)
//       || (pow(orderExp+1,2) != nshExp) )
//        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid expansion order.");
    if( (meta.orderExp > MaxAllowedExpansionOrder)
       || (meta.orderExp < MinAllowedExpansionOrder)
       || (pow(meta.orderExp+1,2) != meta.nshExp) )
        throw MyException(ERR_INVALID_WEIGHTS_File, "Invalid expansion order.");

    
    vecresize(paddedWeights, meta.nshExp, meta.nEars, meta.nshIn, padded_length); // TODO last dim = ?

//#if READ_WEIGHTS_RECORD_WISE
//    assert(false); // Resampling is not implemented here!
//    float weights[dim2Len][dim3Len][dim4Len];
//    int n1;
//    for (int shRec=0; shRec<nshExp; shRec++) {
//        // Read the data one record at a time.
//        if (!var->set_cur(shRec, 0, 0, 0))
//            throw MyException(ERR_NETCDF, "couldn't set record");
//        if (!var->get(&weights[0][0][0], 1, dim2Len, dim3Len, dim4Len))
//            throw MyException(ERR_NETCDF, "couldn't get variable");
//
//        // zero-padding, write to output
//        for (int lr=0; lr<nEars; lr++) {
//            for (int wxyz=0; wxyz<nshIn; wxyz++) {
//                n1 = 0;
//                for (int n=0; n<nsmpl/2; n++) /* first half */
//                    paddedWeights[shRec][lr][wxyz][n] = weights[lr][wxyz][n1++];
//                /* (zero in between */
//                for (int n2=nsmpl/2; n2<(pad-nsmpl/2); n2++)
//                    paddedWeights[shRec][lr][wxyz][n2] = 0;
//                for (int n2=pad-nsmpl/2; n2<pad; n2++) /* second half */
//                    paddedWeights[shRec][lr][wxyz][n2] = weights[lr][wxyz][n1++];
//            }
//        }
//    }
//#else
//    auto dims = boost::extents[meta.nshExp][meta.nEars][meta.nshIn][meta.nsmpls];
//    boost::multi_array<float, 4> weights(dims);
    
//    if(!var->get(&weights[0][0][0][0], nshExp, nEars, nshIn, nsmpl))
//        throw MyException(ERR_NETCDF, "couldn't read weights");
//
    // resampling
//    boost::multi_array<float, 4> resampledWeights;
    // MDArray4<float> resampledWeights;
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
//#endif
}








//==============================================================================
void ProcessWeights::h5read(const String& fln, Vec4Float &weights, WeightsMeta &meta) const
{
    hid_t       h5_file, h5_dataset;         /* handles */
    hid_t       h5_datatype, h5_dataspace;
    H5T_class_t h5_t_class;                 /* data type class */
    H5T_order_t h5_data_order;                 /* data order */
    size_t      h5_tsize;                  /* data element size */
    vector<hsize_t>     UNUSED_dimsm(3);              /* memory space dimensions */
    vector<hsize_t> h5_dims_in(4);
    herr_t      h5_err_status;
    int  h5_status_n, h5_rank;
    
    /*
     * Open the file and the dataset.
     */
    h5_file = H5Fopen(fln.getCharPointer(), H5F_ACC_RDONLY, H5P_DEFAULT);
    if (h5_file < 0)
        throw MyException(ERR_GENERIC_IGNORE, "h5_status_n");
    h5_dataset = H5Dopen2(h5_file, dataset_name.getCharPointer(), H5P_DEFAULT);
    
    /*
     * Get datatype and dataspace handles and then query
     * dataset class, order, size, rank and dimensions.
     */
    h5_datatype  = H5Dget_type(h5_dataset);     /* datatype handle */
    h5_t_class     = H5Tget_class(h5_datatype);
    if (h5_t_class == H5T_INTEGER) {printf("Data set has INTEGER type \n");}
    else if (h5_t_class == H5T_FLOAT) {printf("Data set has FLOAT type \n");}
    else {printf("Data set has UNKNOWN type \n");}
    h5_data_order     = H5Tget_order(h5_datatype);
    if (h5_data_order == H5T_ORDER_LE) printf("Little endian order \n");
    
    h5_tsize  = H5Tget_size(h5_datatype);
    printf(" Data size is %d \n", (int)h5_tsize);
    
    h5_dataspace = H5Dget_space(h5_dataset);    /* dataspace handle */
    h5_rank      = H5Sget_simple_extent_ndims(h5_dataspace);
    h5_status_n  = H5Sget_simple_extent_dims(h5_dataspace, h5_dims_in.data(), NULL);
    
    // TODO
    if (h5_status_n < 0)
        throw MyException(ERR_GENERIC_IGNORE, "h5_status_n");
    
    
    
    printf("rank %d, dimensions %lu x %lu \n", h5_rank,
           (unsigned long)(h5_dims_in[0]), (unsigned long)(h5_dims_in[1]));
    cout << "dims: "<< h5_dims_in.at(0) << " " << h5_dims_in.at(1) << " " << h5_dims_in.at(2) << " "<< h5_dims_in.at(3) << endl;
    
    assert(h5_rank==4);
    
    // H5TODO use Attributes/variables!
    meta.nshExp = static_cast<int>(h5_dims_in.at(0));
    meta.nEars = static_cast<int>(h5_dims_in.at(1));
    meta.nshIn = static_cast<int>(h5_dims_in.at(2));
    meta.nsmpls = static_cast<int>(h5_dims_in.at(3));
    meta.fs = 48000;
    meta.orderIn = sqrt(meta.nshIn)-1;
    meta.orderExp = sqrt(meta.nshExp)-1;
    
    const int dim1 (static_cast<int>(h5_dims_in.at(0)));
    const int dim2 (static_cast<int>(h5_dims_in.at(1)));
    const int dim3 (static_cast<int>(h5_dims_in.at(2)));
    const int dim4 (static_cast<int>(h5_dims_in.at(3)));
    
    float* input = new float[dim1*dim2*dim3*dim4];
    
    
    vecresize(weights, meta.nshExp, meta.nEars, meta.nshIn, meta.nsmpls);
    
//    h5_err_status = H5Dread(h5_dataset, H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL, H5P_DEFAULT, &md_weights(0,0,0,0));
    h5_err_status = H5Dread(h5_dataset, H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL, H5P_DEFAULT, input);
    if (h5_err_status < 0)
        throw MyException(ERR_GENERIC_IGNORE, "h5_err_status");

    for (int d1=0; d1<meta.nshExp; d1++) {
        for (int d2=0; d2<meta.nEars; d2++) {
            for (int d3=0; d3<meta.nshIn; d3++) {
                for (int d4=0; d4<meta.nsmpls; d4++) {
//                    weights[sh][ear][sh_in][n] = input[sh][ear][sh_in][n];
                    weights[d1][d2][d3][d4] = input[d1*dim2*dim3*dim4 + d2*dim3*dim4 + d3*dim4 + d4];
                }
            }
        }
    }
    
    cout << "H5 DATASET " << (h5_dataset) << endl;
    cout << "H5 ERR STATUS " << (h5_err_status) << endl;
    
    cout << "h5 dims: " << h5_dims_in[0] << " " << h5_dims_in[1] << " "<< h5_dims_in[2] << " "<< h5_dims_in[3] << " "<<endl;
    

    
    /*
     * Close/release resources.
     */
    H5Tclose(h5_datatype);
    H5Dclose(h5_dataset);
    H5Sclose(h5_dataspace);
    //    H5Sclose(memspace);
    H5Fclose(h5_file);
    
    delete[] input;
}



int ProcessWeights::resampleWeights(const Vec4Float &weights,   Vec4Float &resampledWeights, int targetFs, int fs, int nshExp, int nEars, int nshIn, int nsmpl) const
//resampleWeights(const boost::multi_array<float, 4> &weights,
//                                  boost::multi_array<float, 4> &resampledWeights,
//                                  int targetFs, int fs, int nshExp, int nEars, int nshIn, int nsmpl) const
{
    double factorReading = (double)fs / (double)targetFs;
    int resampledLen = std::ceil((double)nsmpl / factorReading);
//    auto resampledDims = boost::extents[nshExp][nEars][nshIn][resampledLen];
//    resampledWeights.resize(resampledDims);
    // resampledWeights.setdimensions(nshExp, nEars, nshIn, resampledLen);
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




