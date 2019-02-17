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

#include "../JuceLibraryCode/JuceHeader.h"
#include "thirdparty/shgen/sh_acn_n3d_o36.h"
#include <vector>
#include <iostream>
#include <exception>



/* Constants and indices */

#define NUM_CARTESIAN_AXES 3
#ifndef M_PI
#define M_PI 3.14159265358979323846264338327950288
#endif

/* JUCE parameter IDs and names */
const String ValueTreeIdentifier = "AdaptiveBinauralDecoder";
const String OSCPortID = "OSCPortID";
const String WeightsFlnID = "WeightsFlnID";
const String SearchpathID = "SearchpathID";
const String UseSN3DID = "UseSN3DID";
const String UseSN3DName = "Input Normalization";
const String UseSN3DTrueSetting = "SN3D";
const String UseSN3DFalseSetting = "N3D";
const String FFTSizeID = "FFTSizeID";
const String FFTSizeName = "FFTSizeName";
const String SHOrderID = "SHOrderID";
const String SHOrderName = "SHOrderName";

const int Real = 0; //!< Index for the real part of a complex array
const int Imag = 1; //!< Index for the real part of a complex array
const int X    = 0; //!< Index for the x component of the intensity or direction vector
const int Y    = 1; //!< Index for the y component of the intensity or direction vector
const int Z    = 2; //!< Index for the z component of the intensity or direction vector

/* Weights file naming */

const String H5WeightsEnding          = ".h5";
const String H5WeightsWildcard        = "*.h5";
const String SofaWildcard             = "*.sofa";
//const String H5WeightsDimBins         = "impulseResponseLength";
//const String H5WeightsDimShIn         = "inputNumSH";
//const String H5WeightsDimShExp        = "weightsNumSH";
//const String H5WeightsDimEars         = "numEars";
const String H5WeightsVarWeights      = "weights";
const String H5WeightsAttFs           = "samplingFrequency";
const String H5WeightsAttExpOrder     = "weightsExpOrder";
const String H5WeightsAttOrderIn      = "inputOrder";
const String H5WeightsAttInfo         = "info";

struct WeightsMeta {
    int nshExp {-1};
    int nEars {-1};
    int nshIn {-1};
    int nsmpls {-1};
    int fs {-1};
    int orderIn {-1};
    int orderExp {-1};
};


/* Algorithm constants (that are not supposed to be changed) */

// TODO: make sure this is used in every file!
const int WeightsGenerationSampleRate = 48000.;
const int MinAllowedExpansionOrder    = 3;  /* match with sh evaluation code! */
const int MaxAllowedExpansionOrder    = 30; /* match with sh evaluation code! */
const int MinAccuracySliderValue      = MinAllowedExpansionOrder;
const int MaxAccuracySliderValue      = 20;
const int InputOrder                  = 1;  /* match with sh evaluation code! */
const int MinFFTSize                  = 512;


/* Typedefs and resize functions for std::vector */

typedef std::vector<int>           Vec1Int;
typedef std::vector<Vec1Int>       Vec2Int;
typedef std::vector<float>       Vec1Float;
typedef std::vector<Vec1Float>   Vec2Float;
typedef std::vector<Vec2Float>   Vec3Float;
typedef std::vector<Vec3Float>   Vec4Float;
typedef std::vector<Vec4Float>   Vec5Float;
typedef std::vector<double>     Vec1Double;
typedef std::vector<Vec1Double> Vec2Double;
typedef std::vector<Vec2Double> Vec3Double;
typedef std::vector<Vec3Double> Vec4Double;
typedef std::vector<Vec4Double> Vec5Double;


template <typename VecType>
void vecresize(VecType& v, const int d1)
{
    v.resize(d1);
};

template <typename VecType>
void vecresize(VecType& v, const int d1, const int d2)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2);
};

template <typename VecType>
void vecresize(VecType& v, const int d1, const int d2, const int d3)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3);
};

template <typename VecType>
void vecresize(VecType& v, const int d1, const int d2, const int d3, const int d4)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3, d4);
};

template <typename VecType>
void vecresize(VecType& v, const int d1, const int d2, const int d3, const int d4, const int d5)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3, d4, d5);
};


/*
 Call SHEval*() functions using a vector of lambdas since the order is not known
 at compile time.
 */

#define SHEVAL_ARG_DEF const float fX, const float fY, const float fZ, float *pSH
#define SHEVAL_ARG fX, fY, fZ, pSH
 const std::vector<std::function<void(SHEVAL_ARG_DEF)>> SHEval = { 
    [](SHEVAL_ARG_DEF){  SHEval0(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval1(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval2(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval3(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval4(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval5(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval6(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval7(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval8(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){  SHEval9(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval10(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval11(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval12(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval13(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval14(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval15(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval16(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval17(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval18(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval19(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval20(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval21(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval22(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval23(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval24(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval25(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval26(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval27(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval28(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval29(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval30(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval31(SHEVAL_ARG); },
    [](SHEVAL_ARG_DEF){ SHEval32(SHEVAL_ARG); },
};


/* Custom exception class */

class MyException : public std::exception
{
    
private:
    
    const String msg;
    const String info;
    const String fullMsg;
    
public:
    
    MyException(const String msg_, const String info_ = "") :
    msg(msg_),
    info (info_),
    fullMsg("Error: " + msg_ + ". " + info_)
    {
    }
    
    String get_msg() const { return msg; }
    String get_info() const { return info; }
    String get_full_msg() const { return fullMsg; }
    void print() { std::cout << fullMsg << std::endl; }
};


// TODO: Should not confuse the user too much...
#define ERR_GENERIC_IGNORE       "Unknown error (ignored)"
#define ERR_GENERIC_CRITICAL     "Unknown error"
#define ERR_INVALID_ARGUMENT     "Invalid argument"
#define ERR_INVALID_DIMENSIONS   "Invalid dimensions"
#define ERR_INVALID_SOFA         "Invalid sofa file"
#define ERR_INVALID_SOFA_FS      "Sampling frequency of HRTF must be 48 kHz"
#define ERR_SOFA_FORMAT          "Sofa format error"
#define ERR_INVALID_WEIGHTS_File "Invalid weights file"
#define ERR_INVALID_T_DESIGN     "Invalid t-design file"
#define ERR_INVALID_BASE         "No valid vector base found"
#define ERR_BAD_CONSTRAINT       "Could not satisfy constraints (ignored - " \
                                 "probably caused by a insufficient measurement " \
                                 "point density of the HRTF)."
#define ERR_WRITE                "Could not write file"



