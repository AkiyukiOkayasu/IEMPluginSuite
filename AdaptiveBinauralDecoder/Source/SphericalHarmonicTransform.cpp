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

#include "SphericalHarmonicTransform.h"




//==============================================================================
double SHT::getNumAmbiCh(double order)
{
    return pow(order+1, 2);
}
int SHT::getNumAmbiCh(int order)
{
    return pow(order+1, 2);
}

//==============================================================================
void SHT::getSpatialHarmonicsReal3D (Eigen::MatrixXd& YshMat, long N, const Eigen::MatrixXd& svecs)
{
    int numSh = getNumAmbiCh((int)N);
    int numDirections = (int)svecs.rows();
    float* Ysh = new float[numSh];
    YshMat.resize(numDirections, numSh); /* meas x numSh */
    for (int row=0; row<numDirections; row++) {
        SHEval.at(N)(svecs(row,X), svecs(row,Y), svecs(row,Z), Ysh);
        for(int col=0; col<numSh; col++)
            YshMat(row, col) = Ysh[col];
    }
	delete[] Ysh;
}


//==============================================================================
void SHT::pinv(Eigen::MatrixXd& svdpinv, const Eigen::MatrixXd& mat)
{
    // TODO: adjust according to matlab
    double pinvtoler; // = 4.8e-12;
    double norm2; // 2-norm
    double eps = 2.2204e-16; // same as in matlab
    
    
    //Eigen::JacobiSVD<Eigen::MatrixXd> svd;
    Eigen::BDCSVD<Eigen::MatrixXd> svd;
    
    //MatrixXd singularValuesDiagonal;
    
    if(/* DISABLES CODE */ (1)) {
        // Thin
        svd.compute(mat, Eigen::ComputeThinU|Eigen::ComputeThinV);
    }
    else {
        // Full
        svd.compute(mat, Eigen::ComputeFullU|Eigen::ComputeFullV);
    }
    
    Eigen::MatrixXd singularValues = svd.singularValues();
    
    /* tolerance */
    norm2 = singularValues.maxCoeff();
    pinvtoler = std::max(mat.rows(),mat.cols()) * norm2 * eps;
    
    //    eout1 "pinvtoler" esep pinvtoler eout2;
    //    eout1 "singularValues" esep singularValues eout2;
    //    eout1 "singularValues.size()" esep singularValues.size() eout2;
    //    eout1 "norm2" esep norm2 eout2;
    
    Eigen::MatrixXd singularValues_inv=singularValues;
    for ( long i=0; i<singularValues.rows(); ++i) {
        if ( singularValues(i) > pinvtoler )
            singularValues_inv(i)=1.0/singularValues(i);
        else singularValues_inv(i)=0;
    }
    //Eigen::JacobiSVD<Eigen::MatrixXd>::MatrixUType matrixU = svd.matrixU();
    //Eigen::JacobiSVD<Eigen::MatrixXd>::MatrixVType matrixV = svd.matrixV();
    Eigen::BDCSVD<Eigen::MatrixXd>::MatrixUType matrixU = svd.matrixU();
    Eigen::BDCSVD<Eigen::MatrixXd>::MatrixVType matrixV = svd.matrixV();
    
    if(/* DISABLES CODE */ (1)) {
        //svdpinv= (matrixV * singularValues_inv.asDiagonal() * matrixU.adjoint());
        svdpinv= (matrixV * singularValues_inv.asDiagonal() * matrixU.transpose()); // adjoint?
    }
    else {
        // svdpinv= (matrixV * singularValuesDiagonal * matrixU.transpose());
    }
}



//==============================================================================
void SHT::sphericalFourierTransform(Eigen::MatrixXcd& hOut, const Eigen::MatrixXcd& hIn,
                                    const Eigen::MatrixXd& hdirs, int order, std::string method)
{
    // TODO: dimensions of computations
    
    if (hOut.cols()==getNumAmbiCh(order))
    {
        /* choose method: */
        if (!method.compare("pinv")) { // method: pseudoinverse
            Eigen::MatrixXd YshMat;
            getSpatialHarmonicsReal3D(YshMat, order, hdirs); /* numDir x numSh */
            
            /* multiply with pseudo-inverse */
            Eigen::MatrixXd pinvmat;
            pinv(pinvmat, YshMat);
            
            hOut = hIn * pinvmat.transpose();
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO: Not implemented.
            throw std::invalid_argument(method);
        }
        else {
            throw std::invalid_argument(method);
        }
    }
    else if (hOut.rows()==getNumAmbiCh(order)) // transpose
    {
        /* choose method: */
        if (!method.compare("pinv")) { // method: pseudoinverse
            Eigen::MatrixXd YshMat;
            getSpatialHarmonicsReal3D(YshMat, order, hdirs); /* numDir x numSh */
            
            /* multiply with pseudo-inverse */
            Eigen::MatrixXd pinvmat;
            pinv(pinvmat, YshMat);
            
            hOut = pinvmat * hIn;
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO: Not implemented.
            throw std::invalid_argument(method);
        }
        else {
            throw std::invalid_argument(method);
        }
    }
    else
    {
        //            throwBoostException(ERR_GENERIC_CRITICAL, "invalid dimensions (sh transform)");
        throw boost::enable_current_exception(MyException(ERR_GENERIC_CRITICAL, "invalid dimensions (sh transform)"));
    }
}

//==============================================================================
void SHT::sphericalFourierTrafoMulti(int taskID,  std::atomic<bool>& shouldExit,
                                     std::vector<Eigen::MatrixXcd>& hOut,
                                     const std::vector<Eigen::MatrixXcd>& hIn, const  Eigen::MatrixXd& hdirs,
                                     int order, int nbins, const std::vector<int> startIndices,
                                     const std::vector<int> stopIndices, std::string method)
{
    if (hOut.at(0).cols()==getNumAmbiCh(order))
    {
        /* choose method: */
        if (!method.compare("pinv")) { // method: pseudoinverse
            Eigen::MatrixXd YshMat;
            
            getSpatialHarmonicsReal3D(YshMat, order, hdirs); /* numDir x numSh */
            
            if (shouldExit) {
                std::cout << "sphericalFourierTrafoMulti(): aborted" << std::endl;
                return;
            }
            
            /* multiply with pseudo-inverse */
            Eigen::MatrixXd pinvmat;
            pinv(pinvmat, YshMat);
            
            for (int freq=startIndices[taskID]; freq<=stopIndices[taskID]; freq++) {
                if (shouldExit) {
                    std::cout << "sphericalFourierTrafoMulti(): aborted" << std::endl;
                    return;
                }
                hOut.at(freq) = hIn.at(freq) * pinvmat.transpose();
            }
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO:
            throw std::invalid_argument(method);
        }
        else {
            throw std::invalid_argument(method);
        }
    }
    else if (hOut.at(0).rows()==getNumAmbiCh(order)) // transpose
    {
        /* choose method: */
        if (!method.compare("pinv")) { // method: pseudoinverse
            Eigen::MatrixXd YshMat;
            getSpatialHarmonicsReal3D(YshMat, order, hdirs); /* numDir x numSh */
            
            if (shouldExit) {
                std::cout << "sphericalFourierTrafoMulti(): aborted" << std::endl;
                return;
            }
            
            /* multiply with pseudo-inverse */
            Eigen::MatrixXd pinvmat;
            pinv(pinvmat, YshMat);
            
            for (int freq=startIndices[taskID]; freq<=stopIndices[taskID]; freq++) {
                if (shouldExit) {
                    std::cout << "sphericalFourierTrafoMulti(): aborted" << std::endl;
                    return;
                }
                hOut.at(freq) = pinvmat * hIn.at(freq);
            }
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO:
            throw std::invalid_argument(method);
        }
        else {
            throw std::invalid_argument(method);
        }
    }
    else
    {
        //            throwBoostException(ERR_INVALID_DIMENSIONS, "(sphericalFourierTrafoMulti)");
        throw boost::enable_current_exception(MyException(ERR_INVALID_DIMENSIONS, "(sphericalFourierTrafoMulti)"));
    }
}

