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
#include "utility.h"
#include "Common.h"
#include <netcdfcpp.h>
#include <fstream>
#include <complex.h>
#include <fftw3.h>
#include "boost/multi_array.hpp"
#include <boost/exception_ptr.hpp>
#include "thirdparty/boost/threadpool.hpp"
#include "../../resources/Eigen/Eigenvalues"
#include "thirdparty/t57-1683.h"



class GenWeights : public ThreadWithProgressWindow
{
public:
    
    
    GenWeights(int nfft, int nbins, int orderMax, int orderMod, int orderOut, int numThreads,
               File sofaFile);
    
    ~GenWeights();
    
    void run();
    
private:
    
    
    /* Algorithm constants */
    //    const std::string CsvFile = "/Users/max/uni/ma/tiprojekt/scriptGiller/cpp.csv";
    const int SpeedOfSound = 343;
    const double EigZeroThreshNy = 1e-6; /* smaller values are considered zero */
    
    
    /* SOFA Constants */
    const String NcAttSpherical = "spherical";
    const String NcAttDegreeDegreeMeterSpelling1 = "degree, degree, meter";
    const String NcAttDegreeDegreeMeterSpelling2 = "degree, degree, metre";
    const String NcAttRad = "radians";
    const String NcAttMeterSpelling1 = "meter";
    const String NcAttMeterSpelling2 = "metre";
    const NcToken NetcdfVarSrcPos = "SourcePosition";
    const NcToken NetcdfVarRecPos = "ReceiverPosition";
    const NcToken NetcdfVarHRIR = "Data.IR";
    
    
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
    
    struct BeamformerWeights {
        std::vector<Eigen::MatrixXcd> leftB;
        std::vector<Eigen::MatrixXcd> rightB;
        std::vector<Eigen::MatrixXcd> Bl;
        std::vector<Eigen::MatrixXcd> Bc;
        std::vector<Eigen::MatrixXcd> Gl;
        std::vector<Eigen::MatrixXcd> Gc;
    };
    
//    void threadComplete(bool userPressedCancel)
//    {
//    };
    
    void generate();
    
    void loadHRTF(HrirData& data, String sofaFile) const;

    void loadTDesign(Eigen::MatrixXd& tDesign, String filename) const;
    void loadT57Design(Eigen::MatrixXd& tDesign) const;
    
    void HRTFCompensateLinearPhase(Eigen::MatrixXcd& Hm, const Eigen::MatrixXcd& H,
                                   const Eigen::MatrixXd& vEar, const Eigen::MatrixXd& hdirs,
                                   int fc, int nbins, int nfft, int fs) const;
    
    void transformHRTFs(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR, const HrirData& data,
                        int nfft, int nbins) const;
    
    void addInterpolatedPoints(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR,
                               Eigen::MatrixXd& coord, const Eigen::MatrixXd& tDesign) const;
    
    void getPrecomputedCLSweights(int taskID, BeamformerWeights& B,
                                  const Eigen::MatrixXcd& HorigSHL, const Eigen::MatrixXcd& HorigSHR,
                                  const Eigen::MatrixXcd& HmodSHL, const Eigen::MatrixXcd& HmodSHR,
                                  const int L, const int P, const int Q, const int S, const int nbins,
                                  const Eigen::MatrixXd& svecs) const;
    
    void shiftDimAndInverseTransformAndSave(const String& filename,
                                            const std::vector<Eigen::MatrixXcd>& leftB,
                                            const std::vector<Eigen::MatrixXcd>& rightB,
                                            int nfft, int nbins);
    
    void sphericalFourierTransform(Eigen::MatrixXcd& hOut, const Eigen::MatrixXcd& hIn,
                                   const Eigen::MatrixXd& hdirs, int order, std::string method) const;
    
    void sphericalFourierTrafoMulti(int taskID, std::vector<Eigen::MatrixXcd>& hOut,
                                    const std::vector<Eigen::MatrixXcd>& hIn, const  Eigen::MatrixXd& hdirs,
                                    int order, int nbins, std::string method) const;
    
    void pinv(Eigen::MatrixXd& svdpinv, const Eigen::MatrixXd& mat) const;
    
    void getSpatialHarmonicsReal3D (Eigen::MatrixXd& YshMat, long N, const Eigen::MatrixXd& svecs) const;
    
    void netcdfSph2Cart(boost::multi_array<double, 2>& coord, int numEntries, const NcAtt *units,
                        std::string normalization) const;
    
    double getNumAmbiCh(double order) const { return pow(order+1, 2); };
    
    int getNumAmbiCh(int order) const { return pow(order+1, 2); };
    
    void throwBoostException(const String msg, const String info) const;
    
    /* Algorithm Parameters */
    const int m_nfft;
    const int m_nbins;
    const int m_orderMaxS;
    const int m_orderModQ;
    const int m_orderOutQ2;
    const int m_numThreads;
    String m_sofa;
    String m_weightsFln;
    
    
    /* FFTW (double) */
    double *m_timeFFTW;
    fftw_complex *m_freqFFTW;
    fftw_plan m_fftwPlanForward;
    fftw_plan m_fftwPlanBackward;
    
    /* threading */
    std::vector<int> m_start, m_stop;
    boost::threadpool::pool m_threadPool;
};





