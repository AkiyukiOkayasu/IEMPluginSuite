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
#include "SphericalHarmonicTransform.h"
#include "thirdparty/t57-1683.h"

#include "../../resources/Eigen/Eigenvalues"
#include <mysofa.h>
#include <fstream>
#include <complex.h>
#include <fftw3.h>
#include <boost/exception_ptr.hpp>



class HRTFHandler
{
public:
    const int SpeedOfSound = 343;
    const double EigZeroThreshNy = 1e-6; /* smaller values are considered zero */
    
    HRTFHandler(int nfft, int nbins);
    virtual ~HRTFHandler();

protected:

      /* SOFA Constants */
    const String NcAttSpherical = "spherical";
    const String NcAttDegreeDegreeMeterSpelling1 = "degree, degree, meter";
    const String NcAttDegreeDegreeMeterSpelling2 = "degree, degree, metre";
    const String NcAttRad = "radians";
    const String NcAttMeterSpelling1 = "meter";
    const String NcAttMeterSpelling2 = "metre";
//    const NcToken NetcdfVarSrcPos = "SourcePosition";
//    const NcToken NetcdfVarRecPos = "ReceiverPosition";
//    const NcToken NetcdfVarHRIR = "Data.IR";
    const String NetcdfVarSrcPos = "SourcePosition";
    const String NetcdfVarRecPos = "ReceiverPosition";
    const String NetcdfVarHRIR = "Data.IR";


    struct HrirData {
        // convention: double precision computations
        // size(hir)   = M x R x N
        // size(h)     = N x R x M
        // size(hdirs) = M x C
        // size(vEars) = R x C
        long M; // Number of measurements: 2707
        long R; // Number of receivers: 2 (num ears)
        long N; // Number of data samples describing one measurement: 128
        long E; // Number of emitters; must be integer greater than zero.
        long I; // always 1
        long C; // always 3
        int fs; // sampling frequency
        Eigen::VectorXd vEarL;
        Eigen::VectorXd vEarR;
        Eigen::MatrixXd hdirs;
        Eigen::MatrixXd hL;
        Eigen::MatrixXd hR;
    };

    virtual void throwBoostException(const String msg, const String info) const = 0;

    int loadHRTF(HrirData& data, String sofaFile) const;
//    void loadHRTF(HrirData& data, String sofaFile) const;

    void loadTDesign(Eigen::MatrixXd& tDesign, String filename) const;
    void loadT57Design(Eigen::MatrixXd& tDesign) const;

    void HRTFCompensateLinearPhase(Eigen::MatrixXcd& Hm, const Eigen::MatrixXcd& H,
                                   const Eigen::MatrixXd& vEar, const Eigen::MatrixXd& hdirs,
                                   int fc, int nbins, int nfft, int fs) const;

    void transformHRTFs(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR, const HrirData& data,
                        int nfft, int nbins) const;

    void addInterpolatedPoints(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR,
                               Eigen::MatrixXd& coord, const Eigen::MatrixXd& tDesign) const;

    

//    void netcdfSph2Cart(boost::multi_array<double, 2>& coord, int numEntries, const NcAtt *units,
//                        std::string normalization) const;
    


private:
    
    int m_nfft, m_nbins;
    
    /* FFTW (double) */
    double *m_timeFFTW;
    fftw_complex *m_freqFFTW;
    fftw_plan m_fftwPlanForward;
    fftw_plan m_fftwPlanBackward;
    
    /* threading */
//    std::vector<int> m_start, m_stop;

};
