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
//#include "thirdparty/shgen/shgen_old.h"
#include "thirdparty/shgen/sh_acn_n3d_o36.h"
#include <vector>
#include <iostream>
#include <exception>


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



/* Constants and indices */
#define NUM_CARTESIAN_AXES 3

#ifndef M_PI
#define M_PI 3.14159265358979323846264338327950288
#endif

const int Real = 0; //!< Index for the real part of a complex array
const int Imag = 1; //!< Index for the real part of a complex array
const int X    = 0; //!< Index for the x component of the intensity or direction vector
const int Y    = 1; //!< Index for the y component of the intensity or direction vector
const int Z    = 2; //!< Index for the z component of the intensity or direction vector

/* Weights file naming */
const String NcWeightsEnding          = ".nc";
const String NcWeightsWildcard        = "*.nc";
const String NcWeightsDimBins         = "frequencyBins";
const String NcWeightsDimShIn         = "shInput";
const String NcWeightsDimShExp        = "shMax";
const String NcWeightsDimEars         = "ears";
const String NcWeightsVarWeights      = "weights";
const String NcWeightsAttFs           = "sampling_frequency";
const String NcWeightsAttExpOrder     = "expansion_order";
const String NcWeightsAttOrderIn      = "max_input_order";


/* Algorithm constants (that are not supposed to be changed) */
// TODO: make sure this is used in every file!
const int WeightsGenerationSampleRate = 48000.;
const int MinAllowedExpansionOrder    = 4; /* match with sh evaluation code! */
const int MaxAllowedExpansionOrder    = 30; /* match with sh evaluation code! */
const int InputOrder                  = 1; /* match with sh evaluation code! */
const int MinFFTSize                  = 512;

// shgen_old:
// #define SHEVAL_LAMBDA_PARAMS const float fX, const float fY, const float fZ, float *pSH
// /**
//  Call SHEval*() functions using a vector of lambdas since the order is not known
//  at compile time.
//  */
//  const std::vector<std::function<void(SHEVAL_LAMBDA_PARAMS)>> SHEval = { 
//     [](SHEVAL_LAMBDA_PARAMS){ throw std::out_of_range ("Invalid Order"); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval2(fX, fY, fZ, pSH); }, /* O1 */
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval3(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval4(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval5(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval6(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval7(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval8(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){  SHEval9(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval10(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval11(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval12(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval13(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval14(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval15(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval16(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval17(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval18(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval19(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval20(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval21(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval22(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval23(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval24(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval25(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval26(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval27(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval28(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval29(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval30(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval31(fX, fY, fZ, pSH); },
//     [](SHEVAL_LAMBDA_PARAMS){ SHEval32(fX, fY, fZ, pSH); }, /* O31 */
// };


#define SHEVAL_ARG_DEF const float fX, const float fY, const float fZ, float *pSH
#define SHEVAL_ARG fX, fY, fZ, pSH
/**
 Call SHEval*() functions using a vector of lambdas since the order is not known
 at compile time.
 */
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
#define ERR_COULDNT_WRITE_NCDF   "Couldn't write netcdf"
#define ERR_INVALID_WEIGHTS_File "Invalid weights file"
#define ERR_INVALID_T_DESIGN     "Invalid t-design file"
#define ERR_INVALID_BASE         "No valid vector base found"
#define ERR_BAD_CONSTRAINT       "Could not satisfy constraints (ignored - " \
                                 "probably caused by a insufficient measurement " \
                                 "point density of the HRTF)."
#define ERR_NETCDF               "netCDF error"


