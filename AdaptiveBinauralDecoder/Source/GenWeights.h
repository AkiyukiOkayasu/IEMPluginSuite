/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Peter Maximilian Giller (see credit below)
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
 
 CREDIT
 
 The computations in this file are based on a recently proposed parametric
 extension of the constrained least-squares decoder [1] by Christian Schörkhuber.
 
 [1] Schörkhuber, C., Höldrich, R., "Linearly and Quadratically Constrained
 Least-Squares Decoder for Signal-Dependent Binaural Rendering of Ambisonic
 Signals", 2018 AES International Conference on Immersive and Interactive
 Audio, 2019 (submitted)
 ==============================================================================
 */

#pragma once

#include "Common.h"
#include "HRTFHandler.h"
#include "SphericalHarmonicTransform.h"
#include "thirdparty/t57-1683.h"

#include "thirdparty/boost/threadpool.hpp"
#include "../../resources/Eigen/Eigenvalues"
#include <fstream>
#include <complex.h>
#include <fftw3.h>
//#include <boost/multi_array.hpp>
#include <boost/exception_ptr.hpp>


//#include <netcdfcpp.h>
#include <hdf5.h>
//#include "thirdparty/c_arrays/nik-mdarray-hpp/nik-mdarray2.hpp"
//#include "thirdparty/c_arrays/nik-mdarray-hpp/nik-mdarray3.hpp"
//#include "thirdparty/c_arrays/nik-mdarray-hpp/nik-mdarray4.hpp"


class GenWeights : public HRTFHandler,
                   public ThreadWithProgressWindow
{
public:


    GenWeights(int nfft, int nbins, int orderMax, int orderMod, int orderOut, int numThreads,
               File sofaFile, String outFln, std::atomic_bool &succeededFlag);

    ~GenWeights();

    void run() override;

private:

    struct BeamformerWeights {
        std::vector<Eigen::MatrixXcd> leftB;
        std::vector<Eigen::MatrixXcd> rightB;
        std::vector<Eigen::MatrixXcd> Bl;
        std::vector<Eigen::MatrixXcd> Bc;
        std::vector<Eigen::MatrixXcd> Gl;
        std::vector<Eigen::MatrixXcd> Gc;
    };

    void generate();

    void getPrecomputedCLSweights(int taskID, std::atomic<bool>& shouldExit,
                                  BeamformerWeights& B,
                                  const Eigen::MatrixXcd& HorigSHL, const Eigen::MatrixXcd& HorigSHR,
                                  const Eigen::MatrixXcd& HmodSHL, const Eigen::MatrixXcd& HmodSHR,
                                  const int L, const int P, const int Q, const int S, const int nbins,
                                  const Eigen::MatrixXd& svecs) const;

    void ifftAndSave(const String& filename,
                                            const std::vector<Eigen::MatrixXcd>& leftB,
                                            const std::vector<Eigen::MatrixXcd>& rightB,
                                            int nfft, int nbins);

    void throwBoostException(const String msg, const String info) const override;
    
    int h5_writeWeights(const Vec4Float &weights, const std::vector<hsize_t> &dims, const String &fln) const;

    /* Algorithm Parameters */
    const int m_nfft;
    const int m_nbins;
    const int m_orderMaxS;
    const int m_orderModQ;
    const int m_orderOutQ2;
    const int m_numThreads;
    String m_sofa;
    String m_weightsFln;
    std::atomic_bool *m_succeededFlag;


    /* FFTW (double) */
    double *m_timeFFTW;
    fftw_complex *m_freqFFTW;
    fftw_plan m_fftwPlanForward;
    fftw_plan m_fftwPlanBackward;

    /* threading */
    std::vector<int> m_start, m_stop;
    boost::threadpool::pool m_threadPool;
};





