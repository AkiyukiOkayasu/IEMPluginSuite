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
const double DownscaleHRTFNormalizationdB                 = 12;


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
    const int nEars = 2;
    int dim1, dim2, dim3;
    int err;
    MYSOFA_HRTF* hrtf = nullptr;
    
    hrtf = mysofa_load(sofaFile.getCharPointer(), &err);
    if (hrtf == nullptr)
        return err;
  
    data.M = hrtf->M; // Number of measurements
    data.R = hrtf->R; // Number of receivers: 2 (num ears)
    data.N = hrtf->N; // Number of data samples describing one measurement
    data.E = hrtf->E; // Number of emitters
    data.I = hrtf->I; // always 1
    data.C = hrtf->C; // always 3
    
    // get sampling frequency
    if(hrtf->DataSamplingRate.elements != 1)
        throwBoostException(ERR_INVALID_SOFA, "SOFA file has invalid sampling rate.");
    data.fs = hrtf->DataSamplingRate.values[0];
    
    if (data.fs!=WeightsGenerationSampleRate)
        if(!mysofa_resample(hrtf, WeightsGenerationSampleRate))
            throwBoostException(ERR_INVALID_SOFA, "Resampling not possible.");
    
    /* check file */
    if ((data.R!=nEars) || (data.E!=1) || (data.I!=1) || (data.C!=3))
        throwBoostException(ERR_INVALID_DIMENSIONS, "SOFA file has invalid dimensions.");
    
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
    mysofa_tocartesian(hrtf); // convert to cartesian coordinates
    
    // Get receiver position
    data.recPosLeftEar.resize(data.C);
    data.recPosRightEar.resize(data.C);
    dim1 = static_cast<int>(data.R);
    dim2 = static_cast<int>(data.C);
    for (int d2=0; d2<dim2; d2++) {
        data.recPosLeftEar(d2)  =  hrtf->ReceiverPosition.values[0*data.C + d2];
        data.recPosRightEar(d2) = hrtf->ReceiverPosition.values[1*data.C + d2];
    }

    // get source position
    data.sourcePositions.resize(data.M, data.C);
    dim1 = static_cast<int>(data.M);
    dim2 = static_cast<int>(data.C);
    for (int d1=0; d1<dim1; d1++) {
        for (int d2=0; d2<dim2; d2++)
            data.sourcePositions(d1, d2) = hrtf->SourcePosition.values[d1*dim2 + d2];
    }
    
    // get impulse responses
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
        totalmax *= pow(10., DownscaleHRTFNormalizationdB/20.);
        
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

