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

#pragma once


#include "Common.h"
#include <fftw3.h>
#include <netcdfcpp.h>
#include "boost/multi_array.hpp"
#include <hdf5.h>

#include "thirdparty/c_arrays/nik-mdarray-hpp/nik-mdarray2.hpp"
#include "thirdparty/c_arrays/nik-mdarray-hpp/nik-mdarray3.hpp"
#include "thirdparty/c_arrays/nik-mdarray-hpp/nik-mdarray4.hpp"

#define READ_WEIGHTS_RECORD_WISE false

struct WeightsMeta
{
    int nshExp;
    int nEars;
    int nshIn;
    int nsmpls;
    int fs;
    int orderIn;
    int orderExp;
};


class ProcessWeights
{
public:

    ProcessWeights(int nInCh, int nOutCh);
    ~ProcessWeights();
    
protected:

    void loadWeights(int& expOrderMax, String netCDFWeightsFln, int fftSize, int fsUser, int expOrderUser);
    void clearWeights();
    void multiplyWeights(int fstart, int fstop, const std::vector<float*>& sh,
                         const fftwf_complex* input, fftwf_complex* output, int fftwDist);
    bool validFileLoaded() const { return m_validFileLoaded; };
    
private:
    void h5read(const String& fln, MDArray4<float> &md_weights, WeightsMeta &meta) const;

    void loadWeightsFromFile(const String& ncWeightsFln, const int padded_length, const int fsUser, Vec4Float& paddedWeights, WeightsMeta &meta) const;
   // int& orderIn, int& orderMax, int& nEars, const String& ncWeightsFln, const int pad,  const int fsUser) const;
    
    int resampleWeights( MDArray4<float> &weights,   MDArray4<float> &resampledWeights, int targetFs, int fs, int nshExp, int nEars, int nshIn, int nsmpl) const;
    
    const int m_maxInCh;
    int m_inCh;
    const int m_outCh;
    int m_nshExp;
    String m_name;
    bool m_init;
    bool m_validFileLoaded;
    Vec4Float m_wEval; //!< Weights evaluated for DOA (nbins x nears x wxyz x re/im)
    Vec5Float m_wSH;   //!< SH domain weights (nbins x nears x inputOrder x expOrder x re/im)
    
    bool m_isAllocated;
};

