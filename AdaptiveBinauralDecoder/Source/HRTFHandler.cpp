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

#include "HRTFHandler.h"

const float  IncompleteHRTFInterpolationMinDegDist = 3;          // minimum distance in degree
const int    IncompleteHRTFInterpolationOrder      = 3;
const bool   NormalizeHRTF                         = true;
const double NormalizationOffsetdB                 = 12;


using namespace std;
using namespace Eigen;
using namespace SHT;


//==============================================================================
HRTFHandler::HRTFHandler(int nfft, int nbins) :
m_nfft(nfft),
m_nbins(nbins)
{
    /* FFTW */
    m_timeFFTW         = (double *)       fftw_malloc(sizeof(double) * m_nfft);
    m_freqFFTW         = (fftw_complex *) fftw_malloc(sizeof(fftw_complex) * m_nfft);
    m_fftwPlanForward  = fftw_plan_dft_r2c_1d((int)m_nfft, m_timeFFTW, m_freqFFTW, FFTW_ESTIMATE);
    m_fftwPlanBackward = fftw_plan_dft_c2r_1d((int)m_nfft,  m_freqFFTW, m_timeFFTW, FFTW_ESTIMATE);
}


//==============================================================================
HRTFHandler::~HRTFHandler()
{
    fftw_free(m_timeFFTW);
    fftw_free(m_freqFFTW);
    fftw_destroy_plan(m_fftwPlanForward);
    fftw_destroy_plan(m_fftwPlanBackward);
}




//==============================================================================
// TODO: check receiver position and orientation
int HRTFHandler::loadHRTF(HrirData& data, String sofaFile) const
{
    int dim1, dim2, dim3;
//    NcError ncErr(NcError::verbose_nonfatal);
    int err;
    MYSOFA_HRTF* hrtf = nullptr;
    
    hrtf = mysofa_load(sofaFile.getCharPointer(), &err);
    if (hrtf == nullptr)
        return err;
  
    data.M = hrtf->M; // Number of measurements
    data.R = hrtf->R; // Number of receivers: 2 (num ears)
    data.N = hrtf->N; // Number of data samples describing one measurement
    data.E = hrtf->E; // Number of emitters
    data.I = hrtf->I;
    data.C = hrtf->C; // always 3
    
    
    // TODO: implement resampling
    // get sampling frequency
    if(hrtf->DataSamplingRate.elements != 1)
        throwBoostException(ERR_INVALID_SOFA, "SOFA file has invalid sampling rate.");
    data.fs = hrtf->DataSamplingRate.values[0];
    
    if (data.fs!=WeightsGenerationSampleRate)
        if(!mysofa_resample(hrtf, WeightsGenerationSampleRate))
            throwBoostException(ERR_INVALID_SOFA, "Resampling not possible.");
    
    /* check file */
    if ((data.R!=2) || (data.E!=1) || (data.I!=1) || (data.C!=3))
        throwBoostException(ERR_INVALID_DIMENSIONS, "SOFA file has invalid dimensions.");
    

//    boost::multi_array<double, 2> srcPos(boost::extents[data.M][data.C]);
//    boost::multi_array<double, 3> recPos(boost::extents[data.R][data.C][data.I]);
//
    
    
    const int nEars = 2;
//    boost::multi_array<double, 2> recPosLR(boost::extents[nEars][data.C]);

    
    mysofa_tospherical(hrtf); // got to spherical coordinats to normalize radius
    
    // check if unit is degree
    char queryAttUnits[] = "Units";
    String units (mysofa_getAttribute(hrtf->ReceiverPosition.attributes, queryAttUnits));
    cout << "query unit: " << units << endl;
    if((0 == NcAttDegreeDegreeMeterSpelling1.compareIgnoreCase(units))
       || (0 == NcAttDegreeDegreeMeterSpelling2.compareIgnoreCase(units)))
        cout << "Unit is degree" << endl;
    
    char queryAttType[] = "Type";
    cout << "units attribute: " << mysofa_getAttribute(hrtf->ReceiverPosition.attributes, queryAttType) << endl;
    
    // TODO check units
    // TODO check if radius is 1
    
    // set radius to one befor convert to cart
    const int radiusIdx = 2;
    if(0==NcAttSpherical.compareIgnoreCase(mysofa_getAttribute(hrtf->ReceiverPosition.attributes, queryAttType))) {
        dim1 = static_cast<int>(data.M);
        dim2 = static_cast<int>(data.C);
        for (int d1=0; d1<dim1; d1++) {
            hrtf->SourcePosition.values[d1*dim2 + radiusIdx] = 1;
        }
    }
    mysofa_tocartesian(hrtf); // try to convert to cartesion always!
    
    data.vEarL.resize(data.C);
    data.vEarR.resize(data.C);
    dim1 = static_cast<int>(data.R);
    dim2 = static_cast<int>(data.C);
    for (int d2=0; d2<dim2; d2++) {
        data.vEarL(d2)=  hrtf->ReceiverPosition.values[0*data.C + d2];
        data.vEarR(d2) = hrtf->ReceiverPosition.values[1*data.C + d2];
    }


    data.hdirs.resize(data.M, data.C);
    dim1 = static_cast<int>(data.M);
    dim2 = static_cast<int>(data.C);
    for (int d1=0; d1<dim1; d1++) {
        for (int d2=0; d2<dim2; d2++)
            data.hdirs(d1, d2) = hrtf->SourcePosition.values[d1*dim2 + d2];
    }
    
    
    data.hL.resize(data.N,data.M);
    data.hR.resize(data.N,data.M);
    dim1 = static_cast<int>(data.M);
    dim2 = nEars;
    dim3 = static_cast<int>(data.N);
    int d2;
    for (int d1=0; d1<dim1; d1++) {
        for (int d3=0; d3<dim3; d3++) {
            d2 = 0;
            data.hL(d3, d1) = hrtf->DataIR.values[d1*dim2*dim3 + d2*dim3 + d3];
            d2 = 1;
            data.hR(d3, d1) = hrtf->DataIR.values[d1*dim2*dim3 + d2*dim3 + d3];
            
        }
    }
    
    
    // normalization
    
    if (NormalizeHRTF) {
        double totalmax = 0;
        double lastmax = 0;
        
        // find total maximum
        for(int m=0; m<data.M; m++) {
            totalmax = max(data.hL.col(m).cwiseAbs().maxCoeff(), data.hR.col(m).cwiseAbs().maxCoeff());
            totalmax = max(lastmax, totalmax);
        }
        
        // downscale by a constant
        totalmax *= pow(10., NormalizationOffsetdB/20.);
        
        // normalize
        for(int m=0; m<data.M; m++) {
            for (int n=0; n<data.N; n++) {
                data.hL(n,m) /= totalmax;
                data.hR(n,m) /= totalmax;
            }
        }
    }

    return 0;
}


#if 0
//void HRTFHandler::loadHRTF(HrirData& data, String sofaFile) const
//{
//    NcError ncErr(NcError::verbose_nonfatal);
//    
//    NcFile netcdfDataFile(sofaFile.getCharPointer(), NcFile::ReadOnly);
//    if (!netcdfDataFile.is_valid())
//        throwBoostException(ERR_INVALID_SOFA, String("Couldn't open file: ") += sofaFile);
//    
//    
//    data.M = netcdfDataFile.get_dim("M")->size(); // Number of measurements: 2707
//    data.R = netcdfDataFile.get_dim("R")->size(); // Number of receivers: 2 (num ears)
//    data.N = netcdfDataFile.get_dim("N")->size(); // Number of data samples describing one measurement: 128
//    data.E = netcdfDataFile.get_dim("E")->size(); // Number of emitters; must be integer greater than zero.
//    data.I = netcdfDataFile.get_dim("I")->size();
//    data.C = netcdfDataFile.get_dim("C")->size(); // always 3
//    
//    NcVar *varFs;
//    if(!(varFs = netcdfDataFile.get_var("Data.SamplingRate")))
//        throwBoostException(ERR_INVALID_SOFA, "Couldn't read samplig rate.");
//    varFs->get(&data.fs,1);
//    
//    /* check file */
//    if ((data.R!=2) || (data.E!=1) || (data.I!=1) || (data.C!=3))
//        throwBoostException(ERR_INVALID_DIMENSIONS, "SOFA file has invalid dimensions.");
//    
//    // TODO: resample if needed
//    if (data.fs!=WeightsGenerationSampleRate)
//        throwBoostException(ERR_INVALID_SOFA_FS, "Invalid sampling rate.");
//    
//    
//    boost::multi_array<double, 2> srcPos(boost::extents[data.M][data.C]);
//    boost::multi_array<double, 3> recPos(boost::extents[data.R][data.C][data.I]);
//    
//    /* Receiver positions */
//    NcVar *varRecPos;
//    if(!(varRecPos = netcdfDataFile.get_var(NetcdfVarRecPos))) {
//        throwBoostException(ERR_INVALID_SOFA, "Couldn't read receiver position");
//    }
//    
//    varRecPos->get(&recPos[0][0][0],data.R,data.C,data.I);
//    
//    const int nEars = 2;
//    boost::multi_array<double, 2> recPosLR(boost::extents[nEars][data.C]);
//    recPosLR[0][0] = recPos[0][0][0];
//    recPosLR[0][1] = recPos[0][1][0];
//    recPosLR[0][2] = recPos[0][2][0];
//    recPosLR[1][0] = recPos[1][0][0];
//    recPosLR[1][1] = recPos[1][1][0];
//    recPosLR[1][2] = recPos[1][2][0];
//    
//    /* Convert to cartesian if necessary */
//    if(NcAttSpherical.compareIgnoreCase(varRecPos->get_att("Type")->values()->as_string(0)) == 0) {
//        // TODO: check units
//        netcdfSph2Cart(recPosLR, nEars, varRecPos->get_att("Units"), "setRadiusToOne");
//    }
//    
//    /* write vEars into matrix */
//    data.vEarL.resize(data.C);
//    data.vEarR.resize(data.C);
//    for (int xyz=0; xyz<data.C; xyz++) {
//        data.vEarL(xyz) = recPosLR[0][xyz];
//        data.vEarR(xyz) = recPosLR[1][xyz];
//    }
//    
//    /* Source positions */
//    NcVar *varSrcPos;
//    if(!(varSrcPos = netcdfDataFile.get_var(NetcdfVarSrcPos)))
//        throwBoostException(ERR_INVALID_SOFA, "Couldn't read source position");
//    varSrcPos->get(&srcPos[0][0],data.M,data.C);
//    
//    /* Convert to cartesian if necessary */
//    if(NcAttSpherical.compareIgnoreCase(varSrcPos->get_att("Type")->values()->as_string(0)) == 0) {
//        netcdfSph2Cart(srcPos, (int)data.M, varSrcPos->get_att("Units"), "setRadiusToOne");
//    }
//    
//    /* write hdirs into matrix */
//    data.hdirs.resize(data.M, data.C);
//    for(int m=0; m<data.M; m++) {
//        for (int xyz=0; xyz<data.C; xyz++) {
//            data.hdirs(m,xyz) = srcPos[m][xyz];
//        }
//    }
//    
//    /* Impulse responses*/
//    
//    NcVar *varIr;
//    if(!(varIr = netcdfDataFile.get_var(NetcdfVarHRIR)))
//        throwBoostException(ERR_INVALID_SOFA, "Couldn't read impulse responses");
//    
//    // get IR from file
//    boost::multi_array<double, 3> irarray(boost::extents[data.M][data.R][data.N]);
//    varIr->get(&irarray[0][0][0], data.M, data.R, data.N);
//    
//    // write IRs into matrices
//    data.hL.resize(data.N,data.M);
//    data.hR.resize(data.N,data.M);
//    for (int c1=0; c1<data.M; c1++) {
//        for (int c3=0; c3<data.N; c3++) {
//            data.hL(c3,c1) = irarray[c1][0][c3];
//            data.hR(c3,c1) = irarray[c1][1][c3];
//        }
//    }
//    
//    // normalization
//    
//    if (NormalizeHRTF) {
//        double totalmax = 0;
//        double lastmax = 0;
//        
//        // find total maximum
//        for(int m=0; m<data.M; m++) {
//            totalmax = max(data.hL.col(m).cwiseAbs().maxCoeff(), data.hR.col(m).cwiseAbs().maxCoeff());
//            totalmax = max(lastmax, totalmax);
//        }
//        
//        // downscale by a constant
//        totalmax *= pow(10., NormalizationOffsetdB/20.);
//        
//        // normalize
//        for(int m=0; m<data.M; m++) {
//            for (int n=0; n<data.N; n++) {
//                data.hL(n,m) /= totalmax;
//                data.hR(n,m) /= totalmax;
//            }
//        }
//    }
//}
//
//
//void HRTFHandler::netcdfSph2Cart(boost::multi_array<double, 2>& coord, int numEntries, const NcAtt *units, string normalization) const
//{
//    double azi, ele, rad, x, y, z;
//    
//    if(!NcAttDegreeDegreeMeterSpelling1.compareIgnoreCase(units->values()->as_string(0))
//       || !NcAttDegreeDegreeMeterSpelling2.compareIgnoreCase(units->values()->as_string(0))) {
//        for(int n=0; n<numEntries; n++) {
//            azi = 2.*M_PI/360. * coord[n][0];
//            ele = 2.*M_PI/360. * (90-coord[n][1]);
//            /* normalization */
//            if (normalization.compare("setRadiusToOne") == 0) {
//                rad = 1;
//            }
//            else if (normalization.compare("none") == 0) {
//                rad = coord[n][2];
//            }
//            else if (normalization.compare("norm") == 0) {
//                rad = coord[n][2];
//            }
//            else if (normalization.compare("norm") == 0) {
//                rad = coord[n][2];
//            }
//            else {
//                throwBoostException(ERR_INVALID_ARGUMENT, normalization);
//            }
//            x = rad * std::cos(azi) * std::sin(ele);
//            y = rad * std::sin(azi) * std::sin(ele);
//            z = rad * cos(ele);
//            
//            /* normalization */
//            if (normalization.compare("maxabs") == 0) {
//                double divideby = std::max(std::max(std::abs(x), std::abs(y)), std::abs(z)); // max(abs)
//                x /= divideby;
//                y /= divideby;
//                z /= divideby;
//            }
//            else if (normalization.compare("norm") == 0) {
//                double divideby = std::sqrt(std::pow(x,2)+std::pow(y,2)+std::pow(z,2)); // norm
//                x /= divideby;
//                y /= divideby;
//                z /= divideby;
//            }
//            else if (normalization.compare("setRadiusToOne") == 0) {
//                /* do nothing */
//            }
//            else if (normalization.compare("none") == 0) {
//                /* do nothing */
//            }
//            else {
//                throwBoostException(ERR_INVALID_ARGUMENT, normalization);
//            }
//            
//            coord[n][0] = x;
//            coord[n][1] = y;
//            coord[n][2] = z;
//        }
//    }
//    else {
//        throwBoostException(ERR_INVALID_ARGUMENT, units->values()->as_string(0));
//    }
//}
#endif


//==============================================================================
void HRTFHandler::loadT57Design(Eigen::MatrixXd& tDesign) const
{
    tDesign.resize(SphericalDesignT57NumPoints, 3);
    for(int l=0; l<SphericalDesignT57NumPoints; l++) {
        tDesign(l, 0) = SphericalDesignT57.at(l*3);
        tDesign(l, 1) = SphericalDesignT57.at(l*3+1);
        tDesign(l, 2) = SphericalDesignT57.at(l*3+2);
    }
}


//==============================================================================
void HRTFHandler::loadTDesign(Eigen::MatrixXd& tDesign, String filename) const
{
    // assuming format "x[whitespace]y[whitespace]z[newline]" per line
    ifstream infile;
    try {
        infile.open (filename.getCharPointer(), ifstream::in);
    }
    catch (exception& e)
    {
        cout << "loadTDesign: Invalid t-Design (1)" << endl;
        throwBoostException(e.what(), "couldn't open t-design file");
    }

    int numLines;
    int lineIdx;
    std::string unused;
    if (infile.is_open())
    {
        /* count lines */
        numLines = 0;
        while (getline(infile, unused) )
            ++numLines;

        tDesign.resize(numLines, 3);

        infile.clear();                 // clear file and eof bits
        infile.seekg(0, std::ios::beg); // back to the start

        string rawInput;

        char* endptr;
        lineIdx = 0;
        while( getline( infile, rawInput ) )
        {
            /* get x,y,z coordinates (assuming: cartesian coordinate system) */
            endptr = nullptr;
            tDesign(lineIdx, 0) = strtod(rawInput.c_str(),& endptr); // x
            tDesign(lineIdx, 1) = strtod(endptr,& endptr);           // y
            tDesign(lineIdx, 2) = strtod(endptr,& endptr);           // z

            lineIdx++;
        }
        infile.close();
    }
    else
    {
        cout << "loadTDesign: Invalid t-Design (2)" << endl;
        throwBoostException(ERR_INVALID_T_DESIGN, filename);
    }
}



//==============================================================================
void HRTFHandler::HRTFCompensateLinearPhase(Eigen::MatrixXcd& Hm,
                                           const Eigen::MatrixXcd& H,
                                           const Eigen::MatrixXd& vEar,
                                           const Eigen::MatrixXd& hdirs,
                                           /*int frIdx,*/ int fc,
                                           int nbins,
                                           int nfft,
                                           int fs) const
{
    if(!(H.rows() == nbins) || !(Hm.rows() == nbins))
        throwBoostException(ERR_GENERIC_CRITICAL, "!(H.rows() == nbins) || !(Hm.rows() == nbins)");

    long ndirs = H.cols();

    VectorXd Hj(nbins);
    VectorXd HjComp(nbins);
    VectorXd kvec = DenseBase<VectorXd>::LinSpaced(nbins, 0, nbins-1);
    VectorXd fvec = ((fs/2.)/(nbins-1.)) * kvec;

    MatrixXd ds(1,1);
    double dn;

    VectorXd win = DenseBase<VectorXd>::Ones(nfft, 1);
    VectorXd onesnbins = DenseBase<VectorXd>::Ones(nbins, 1);
    VectorXcd lf(nbins);
    VectorXcd debug(nbins);
    VectorXcd lfe(nfft);
    VectorXcd lfw(nbins);

    Index nc;

    static const std::complex<double> icomplex(0,1); // imaginary unit
    complex<double> conjlfnc1(0,0);

    for (int jj=0; jj<ndirs; jj++)
    {
        ds = vEar.transpose() * hdirs.row(jj).adjoint();
        dn = fs*ds(0)/static_cast<double>(SpeedOfSound);

        (fvec - fc*onesnbins).cwiseAbs().minCoeff(&nc);

        for(int n=0; n<nbins; n++) {
            lf(n) = exp(icomplex*2.*M_PI * dn * kvec(n)/static_cast<complex<double>>(nfft));
        }

        conjlfnc1 = conj(lf(nc+1));

        for(int n=0; n<nbins; n++) {
            lf(n) = (n<=nc) ? 1.0 : (lf(n) * conjlfnc1);
        }

        lf(nbins-1) = abs(lf(nbins-1));

        for(int n=0; n<nfft; n++) {
            lfe(n) = (n<nbins) ? lf(n) : lf(nfft-n);
        }

        for(int n=0; n<nbins; n++) {
            lfw(n) = lfe(n);
        }

        Hm.col(jj) = H.col(jj).cwiseProduct(lfw);
    }
}



//==============================================================================
void HRTFHandler::transformHRTFs(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR, const HrirData& data,
                                int nfft, int nbins) const
{
    for (int m=0; m<data.M; m++) {

        for (int n=0; n<nfft; n++)
            m_timeFFTW[n] = (n<data.N) ? data.hL(n, m) : 0.;

        fftw_execute(m_fftwPlanForward);

        for (int n=0; n<nbins; n++) {
            HL(n, m).real(m_freqFFTW[n][Real]);
            HL(n, m).imag(m_freqFFTW[n][Imag]);
        }

        for (int n=0; n<nfft; n++)
            m_timeFFTW[n] = (n<data.N) ? data.hR(n, m) : 0.;

        fftw_execute(m_fftwPlanForward);

        for (int n=0; n<nbins; n++) {
            HR(n, m).real(m_freqFFTW[n][Real]);
            HR(n, m).imag(m_freqFFTW[n][Imag]);
        }
    }
}



//==============================================================================
void HRTFHandler::addInterpolatedPoints(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR,
                                       Eigen::MatrixXd& coord, const Eigen::MatrixXd& tDesign) const
{
    const float mindist = 2*sin(0.5*IncompleteHRTFInterpolationMinDegDist/360*2*M_PI);
    const int interpOrder = IncompleteHRTFInterpolationOrder;

    const long nbins = HL.rows();
    const long ndirsh = HL.cols();

    long ndirst = tDesign.rows();

    /* determine far points in t-Design */
    Eigen::VectorXi faridx(ndirst,1);
    long numAdded = ndirst;

    for(int tcnt=0; tcnt<ndirst; tcnt++) {
        faridx(tcnt) = true;
        for(int hcnt=0; hcnt<ndirsh; hcnt++) {
            if( (coord.row(hcnt)-tDesign.row(tcnt)).norm() < mindist) {
                faridx(tcnt) = false;
                numAdded--;
                break;
            }
        }
    }

    if(numAdded) {
        Eigen::MatrixXd fardirs(numAdded,3);

        int fardirscnt = 0;
        for(int i=0; i<ndirst; i++) {
            if (faridx(i))
                fardirs.row(fardirscnt++) = tDesign.row(i);
        }


        /* transform and evaluate for additional points */
        MatrixXd YshMat;
        getSpatialHarmonicsReal3D(YshMat, interpOrder, fardirs);
        MatrixXcd HSH(nbins, getNumAmbiCh(interpOrder));

        // left
        sphericalFourierTransform(HSH, HL, coord, interpOrder, "pinv");
        HL.conservativeResize(nbins, ndirsh+numAdded);
        HL.block(0, ndirsh, nbins, numAdded) = HSH * YshMat.transpose();

        // right
        sphericalFourierTransform(HSH, HR, coord, interpOrder, "pinv");
        HR.conservativeResize(nbins, ndirsh+numAdded);
        HR.block(0, ndirsh, nbins, numAdded) = HSH * YshMat.transpose();

        coord.conservativeResize(ndirsh+numAdded, 3);
        coord.block(ndirsh, 0, numAdded, 3) = fardirs;
    }
}


////==============================================================================
//void HRTFHandler::netcdfSph2Cart(boost::multi_array<double, 2>& coord, int numEntries, const NcAtt *units, string normalization) const
//{
//    double azi, ele, rad, x, y, z;
//
//    if(!NcAttDegreeDegreeMeterSpelling1.compareIgnoreCase(units->values()->as_string(0))
//       || !NcAttDegreeDegreeMeterSpelling2.compareIgnoreCase(units->values()->as_string(0))) {
//        for(int n=0; n<numEntries; n++) {
//            azi = 2.*M_PI/360. * coord[n][0];
//            ele = 2.*M_PI/360. * (90-coord[n][1]);
//            /* normalization */
//            if (normalization.compare("setRadiusToOne") == 0) {
//                rad = 1;
//            }
//            else if (normalization.compare("none") == 0) {
//                rad = coord[n][2];
//            }
//            else if (normalization.compare("norm") == 0) {
//                rad = coord[n][2];
//            }
//            else if (normalization.compare("norm") == 0) {
//                rad = coord[n][2];
//            }
//            else {
//                throwBoostException(ERR_INVALID_ARGUMENT, normalization);
//            }
//            x = rad * std::cos(azi) * std::sin(ele);
//            y = rad * std::sin(azi) * std::sin(ele);
//            z = rad * cos(ele);
//
//            /* normalization */
//            if (normalization.compare("maxabs") == 0) {
//                double divideby = std::max(std::max(std::abs(x), std::abs(y)), std::abs(z)); // max(abs)
//                x /= divideby;
//                y /= divideby;
//                z /= divideby;
//            }
//            else if (normalization.compare("norm") == 0) {
//                double divideby = std::sqrt(std::pow(x,2)+std::pow(y,2)+std::pow(z,2)); // norm
//                x /= divideby;
//                y /= divideby;
//                z /= divideby;
//            }
//            else if (normalization.compare("setRadiusToOne") == 0) {
//                /* do nothing */
//            }
//            else if (normalization.compare("none") == 0) {
//                /* do nothing */
//            }
//            else {
//                throwBoostException(ERR_INVALID_ARGUMENT, normalization);
//            }
//
//            coord[n][0] = x;
//            coord[n][1] = y;
//            coord[n][2] = z;
//        }
//    }
//    else {
//        throwBoostException(ERR_INVALID_ARGUMENT, units->values()->as_string(0));
//    }
//}

