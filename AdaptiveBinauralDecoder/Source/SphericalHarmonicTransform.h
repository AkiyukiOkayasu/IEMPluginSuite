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

#include "../../resources/Eigen/Eigenvalues"
#include <complex.h>
#undef I
#include <boost/exception_ptr.hpp>

namespace SHT
{
    double getNumAmbiCh(double order);
    int getNumAmbiCh(int order);
    void getSpatialHarmonicsReal3D (Eigen::MatrixXd& YshMat, long N, const Eigen::MatrixXd& svecs);
    void pinv(Eigen::MatrixXd& svdpinv, const Eigen::MatrixXd& mat);
    void sphericalFourierTransform(Eigen::MatrixXcd& hOut, const Eigen::MatrixXcd& hIn,
                                   const Eigen::MatrixXd& hdirs, int order, std::string method);
    void sphericalFourierTrafoMulti(int taskID,  std::atomic<bool>& shouldExit,
                                    std::vector<Eigen::MatrixXcd>& hOut,
                                    const std::vector<Eigen::MatrixXcd>& hIn, const  Eigen::MatrixXd& hdirs,
                                    int order, int nbins, const std::vector<int> startIndices,
                                    const std::vector<int> stopIndices, std::string method);
}
