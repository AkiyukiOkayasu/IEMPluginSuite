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

#include "GenWeights.h"

#define GEN_WEIGHTS_DBG_OUT true
//#define GEN_WEIGHTS_DBG_IDX 17 /* where to start if DBG_OUT==true */

#if (GEN_WEIGHTS_DBG_OUT == true)
#define eout1    std::cout << std::endl <<
#define eout2 << std::endl << std::endl
#define esep  << std::endl <<
#define espace << " " <<
#else
#define eout1 (void)
#define eout2 ;
#define esep  ; (void)
#define espace ; (void)
#endif

const int    OrderInP                              = 1;          // FOA input
const int    NumSrcL                               = 1;          // one plane wave per time-frequency bin
const float  IncompleteHRTFInterpolationMinDegDist = 3;          // minimum distance in degree
const int    IncompleteHRTFInterpolationOrder      = 3;
const double HRTFModCutoffFreq                     = 3000;       // in Hz
const bool   NormalizeHRTF                         = true;
const double NormalizationOffsetdB                 = 12;

using namespace std;
using namespace Eigen;


//==============================================================================
GenWeights::GenWeights(int nfft, int nbins, int orderMaxS, int orderModQ, int orderOutQ2,
                       int numThreads, File sofaFile) :

ThreadWithProgressWindow ("Creating preset...", /* hasProgressBar: */ true, /* hasCancelButton: */ false),
m_nfft(nfft),
m_nbins(nbins),
m_orderMaxS(orderMaxS),
m_orderModQ(orderModQ),
m_orderOutQ2(orderOutQ2),
m_numThreads(numThreads)
{
#ifdef GEN_WEIGHTS_STANDALONE_MODE
    cout << "GenWeights: Standalone mode." << endl;
#endif
    
    
    /* get algorithm parameters */
    File usrHomeDir = File::getSpecialLocation(File::userHomeDirectory);
    m_sofa = sofaFile.getFullPathName();
    m_weightsFln = m_sofa + NcWeightsEnding;
    
    /* FFTW */
    m_timeFFTW         = (double *)       fftw_malloc(sizeof(double) * m_nfft);
    m_freqFFTW         = (fftw_complex *) fftw_malloc(sizeof(fftw_complex) * m_nfft);
    m_fftwPlanForward  = fftw_plan_dft_r2c_1d((int)m_nfft, m_timeFFTW, m_freqFFTW, FFTW_ESTIMATE);
    m_fftwPlanBackward = fftw_plan_dft_c2r_1d((int)m_nfft,  m_freqFFTW, m_timeFFTW, FFTW_ESTIMATE);
    
    /* threadpool */
    /* if number of threads is 0, we still need one partition to process: */
    int numPartitions = (m_numThreads == 0) ? 1 : m_numThreads;
    m_start.resize(numPartitions);
    m_stop.resize(numPartitions);
    int len = m_nfft/2/numPartitions;
    for (int i=0; i<numPartitions; i++) {
        m_start[i] = i*len;
        m_stop[i] = (i != numPartitions-1) ? (i+1)*len-1 : (i+1)*len;
    }
    
    m_threadPool.size_controller().resize(m_numThreads);
}


//==============================================================================
GenWeights::~GenWeights()
{
    fftw_free(m_timeFFTW);
    fftw_free(m_freqFFTW);
    fftw_destroy_plan(m_fftwPlanForward);
    fftw_destroy_plan(m_fftwPlanBackward);
}



//==============================================================================
//! Called to start the thread
void GenWeights::run()
{
    try {
        generate();
    }
    catch (MyException& e) {
        e.print();
        AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "Weights generation failed.", e.get_full_msg());
    }
    catch (exception& e) {
        cout << e.what() << endl;
        AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "Weights generation failed.", String(e.what()) +
                                         String("\nPlease let the developer know this error occured."));
    }
}


//==============================================================================
void GenWeights::generate()
{    
    chrono::high_resolution_clock::time_point t1;
    chrono::high_resolution_clock::time_point t2;
    t1 = chrono::high_resolution_clock::now();

    double progressStep = 0;
    const double numProgressSteps = 10;
    
    std::vector<boost::exception_ptr> errorPtrs(m_numThreads);
    for (int i=0; i<m_numThreads; i++)
        errorPtrs[i] = boost::exception_ptr();

    String msg;
    msg = "Starting weights generation.";
    cout << msg << endl;
    setStatusMessage(msg);
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;


    if (!(m_orderModQ<=m_orderMaxS))
        throwBoostException(ERR_INVALID_DIMENSIONS, "!(orderMod<=orderMax)");


    const int nshInP = getNumAmbiCh(OrderInP);        // N_P
    const int nshMaxS = getNumAmbiCh(m_orderMaxS);    // N_S
    const int nshModQ = getNumAmbiCh(m_orderModQ);    // N_Q
    const int nshOutQ2 = getNumAmbiCh(m_orderOutQ2);  // N_Q'

    /* ------- load HRIR set */

    msg = "Loading HRIRs.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    HrirData hrir;

    loadHRTF(hrir, m_sofa.getCharPointer());


    Eigen::MatrixXcd HL(m_nbins, hrir.M);
    Eigen::MatrixXcd HR(m_nbins, hrir.M);
    Eigen::MatrixXcd HSHL(m_nbins, nshMaxS);
    Eigen::MatrixXcd HSHR(m_nbins, nshMaxS);
    Eigen::MatrixXcd HmSHL(m_nbins, nshModQ);
    Eigen::MatrixXcd HmSHR(m_nbins, nshModQ);


    /* ------- load T Design */
    Eigen::MatrixXd tDesign;
    msg = "Loading t design";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    loadT57Design(tDesign);

    long ndirs = tDesign.rows();


#ifdef DBG_DONT_COMPUTE_ANYTHING

    cout << endl<< "DBG MODE, SKIP COMPUTATIONS" << endl << endl;

#else

    /* ------- transform HRIRs */

    msg = "Transforming HRIRs.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    transformHRTFs(HL, HR, hrir, m_nfft, m_nbins);

    /* ------- add additional points if needed */

    msg = "Interpolate HRTFs (if needed).";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    addInterpolatedPoints(HL, HR, hrir.hdirs, tDesign);

    /* ------- modify HRTFs */

    msg = "Compensating linear phase.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;


    Eigen::MatrixXcd HmL(m_nbins, hrir.hdirs.rows());
    Eigen::MatrixXcd HmR(m_nbins, hrir.hdirs.rows());

    HRTFCompensateLinearPhase(HmL, HL, hrir.vEarL, hrir.hdirs, HRTFModCutoffFreq, m_nbins, m_nfft,
        WeightsGenerationSampleRate);
    HRTFCompensateLinearPhase(HmR, HR, hrir.vEarR, hrir.hdirs, HRTFModCutoffFreq, m_nbins, m_nfft,
        WeightsGenerationSampleRate);



    /* ------- convert HRTFs to SH */

    msg = "SH transformation of HRTFs.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;
    
    /* schedule tasks */
    if (m_numThreads > 0) {
        auto shtWithExc = [&](Eigen::MatrixXcd& hOut, const Eigen::MatrixXcd& hIn, int order) {
            try {
                sphericalFourierTransform(hOut, hIn, hrir.hdirs, order, "pinv");
            }
            catch (exception& e) {
                errorPtrs[0] = boost::current_exception();
            }
        };
        m_threadPool.schedule([&]{ shtWithExc(HSHL, HL, m_orderMaxS); });
        m_threadPool.schedule([&]{ shtWithExc(HSHR, HR, m_orderMaxS); });
        m_threadPool.schedule([&]{ shtWithExc(HmSHL, HmL, m_orderModQ); });
        m_threadPool.schedule([&]{ shtWithExc(HmSHR, HmR, m_orderModQ); });
        m_threadPool.wait();
        // check for exceptions:
        for (int task=0; task<m_numThreads; task++) {
            if(errorPtrs[task])
                boost::rethrow_exception(errorPtrs[task]);
        }
    }
    else {
        sphericalFourierTransform(HSHL, HL, hrir.hdirs, m_orderMaxS, "pinv");
        sphericalFourierTransform(HSHR, HR, hrir.hdirs, m_orderMaxS, "pinv");
        sphericalFourierTransform(HmSHL, HmL, hrir.hdirs, m_orderModQ, "pinv");
        sphericalFourierTransform(HmSHR, HmR, hrir.hdirs, m_orderModQ, "pinv");
    }



    /* ------- compute B matrix */

    BeamformerWeights B, BSH;

    B.leftB.resize(m_nbins);
    B.rightB.resize(m_nbins);
    BSH.leftB.resize(m_nbins);
    BSH.rightB.resize(m_nbins);
    for(int freq=0; freq<m_nbins; freq++) {
        B.leftB[freq].resize(ndirs, nshInP);       // m_nbins x ndirs  x nshIn
        B.rightB[freq].resize(ndirs, nshInP);      // m_nbins x ndirs  x nshIn
        BSH.leftB[freq].resize(nshOutQ2, nshInP);  // m_nbins x nshOut x nshIn
        BSH.rightB[freq].resize(nshOutQ2, nshInP); // m_nbins x nshOut x nshIn
    }

    msg = "Computing weights.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;
    
    if (m_numThreads > 0) {
        auto computeWeightsWithExc = [&](int task) {
            try {
                getPrecomputedCLSweights(task, B, HSHL, HSHR, HmSHL, HmSHR,
                                         NumSrcL, OrderInP, m_orderModQ, m_orderMaxS, m_nbins,
                                         tDesign);
            }
            catch (exception& e) {
                errorPtrs[task] = boost::current_exception();
            }
        };
        /* schedule tasks */
        for (int task=0; task<m_numThreads; task++) {
            m_threadPool.schedule([&, task]{ computeWeightsWithExc(task); });
        }
        m_threadPool.wait();
        // check for exceptions:
        for (int task=0; task<m_numThreads; task++) {
            if(errorPtrs[task])
                boost::rethrow_exception(errorPtrs[task]);
        }
    }
    else {
        const int task = 0;
        getPrecomputedCLSweights(task, B, HSHL, HSHR, HmSHL, HmSHR,
                                 NumSrcL, OrderInP, m_orderModQ, m_orderMaxS, m_nbins,
                                 tDesign);
    }



    /* ------- SH transformation of weights */

    msg = "SH transformation of weights.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    
    /* schedule tasks */
    if (m_numThreads > 0) {
        auto shtMultiWithExc = [&](int task,
                                   std::vector<Eigen::MatrixXcd>& bOut,
                                   const std::vector<Eigen::MatrixXcd>& bIn) {
            try {
                sphericalFourierTrafoMulti(task, bOut,  bIn,  tDesign, m_orderOutQ2, m_nbins, "pinv");
            }
            catch(exception& e) {
                errorPtrs[task] = boost::current_exception();
                
            }
        };
        for (int task=0; task<m_numThreads; task++) {
            m_threadPool.schedule([&, task]{ shtMultiWithExc(task, BSH.leftB,  B.leftB); });   // left
            m_threadPool.schedule([&, task]{ shtMultiWithExc(task, BSH.rightB,  B.rightB); }); // right
        }
        m_threadPool.wait();
        // check for exceptions:
        for (int task=0; task<m_numThreads; task++) {
            if(errorPtrs[task])
                boost::rethrow_exception(errorPtrs[task]);
        }
    }
    else {
        const int task = 0;
        /* left */
        sphericalFourierTrafoMulti(task, BSH.leftB,  B.leftB,  tDesign, m_orderOutQ2, m_nbins, "pinv");
        /* right */
        sphericalFourierTrafoMulti(task, BSH.rightB, B.rightB, tDesign, m_orderOutQ2, m_nbins, "pinv");
    }

#endif // DBG_DONT_COMPUTE_ANYTHING

    /* ------- shift dimensions, inverse transform and save */

    msg = "IFFT and save.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    shiftDimAndInverseTransformAndSave(m_weightsFln, BSH.leftB, BSH.rightB, m_nfft, m_nbins);


    t2 = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::seconds>( t2 - t1 ).count();
    cout << "Weights generation took " << duration << " s"<< endl;
}


//==============================================================================
// TODO: check receiver position and orientation
void GenWeights::loadHRTF(HrirData& data, String sofaFile) const
{
    NcError ncErr(NcError::verbose_nonfatal);
    
    NcFile netcdfDataFile(sofaFile.getCharPointer(), NcFile::ReadOnly);
    if (!netcdfDataFile.is_valid())
        throwBoostException(ERR_INVALID_SOFA, String("Couldn't open file: ") += sofaFile);
    
    
    data.M = netcdfDataFile.get_dim("M")->size(); // Number of measurements: 2707
    data.R = netcdfDataFile.get_dim("R")->size(); // Number of receivers: 2 (num ears)
    data.N = netcdfDataFile.get_dim("N")->size(); // Number of data samples describing one measurement: 128
    data.E = netcdfDataFile.get_dim("E")->size(); // Number of emitters; must be integer greater than zero.
    data.I = netcdfDataFile.get_dim("I")->size();
    data.C = netcdfDataFile.get_dim("C")->size(); // always 3
    
    NcVar *varFs;
    if(!(varFs = netcdfDataFile.get_var("Data.SamplingRate")))
        throwBoostException(ERR_INVALID_SOFA, "Couldn't read samplig rate.");
    varFs->get(&data.fs,1);
    
    /* check file */
    if ((data.R!=2) || (data.E!=1) || (data.I!=1) || (data.C!=3))
        throwBoostException(ERR_INVALID_DIMENSIONS, "SOFA file has invalid dimensions.");
    
    // TODO: resample if needed
    if (data.fs!=WeightsGenerationSampleRate)
        throwBoostException(ERR_INVALID_SOFA_FS, "Invalid sampling rate.");
    
    
    boost::multi_array<double, 2> srcPos(boost::extents[data.M][data.C]);
    boost::multi_array<double, 3> recPos(boost::extents[data.R][data.C][data.I]);
    
    /* Receiver positions */
    NcVar *varRecPos;
    if(!(varRecPos = netcdfDataFile.get_var(NetcdfVarRecPos))) {
        throwBoostException(ERR_INVALID_SOFA, "Couldn't read receiver position");
    }
    
    varRecPos->get(&recPos[0][0][0],data.R,data.C,data.I);
    
    const int nEars = 2;
    boost::multi_array<double, 2> recPosLR(boost::extents[nEars][data.C]);
    recPosLR[0][0] = recPos[0][0][0];
    recPosLR[0][1] = recPos[0][1][0];
    recPosLR[0][2] = recPos[0][2][0];
    recPosLR[1][0] = recPos[1][0][0];
    recPosLR[1][1] = recPos[1][1][0];
    recPosLR[1][2] = recPos[1][2][0];
    
    /* Convert to cartesian if necessary */
    if(NcAttSpherical.compareIgnoreCase(varRecPos->get_att("Type")->values()->as_string(0)) == 0) {
        // TODO: check units
        netcdfSph2Cart(recPosLR, nEars, varRecPos->get_att("Units"), "setRadiusToOne");
    }
    
    /* write vEars into matrix */
    data.vEarL.resize(data.C);
    data.vEarR.resize(data.C);
    for (int xyz=0; xyz<data.C; xyz++) {
        data.vEarL(xyz) = recPosLR[0][xyz];
        data.vEarR(xyz) = recPosLR[1][xyz];
    }
    
    /* Source positions */
    NcVar *varSrcPos;
    if(!(varSrcPos = netcdfDataFile.get_var(NetcdfVarSrcPos)))
        throwBoostException(ERR_INVALID_SOFA, "Couldn't read source position");
    varSrcPos->get(&srcPos[0][0],data.M,data.C);
    
    /* Convert to cartesian if necessary */
    if(NcAttSpherical.compareIgnoreCase(varSrcPos->get_att("Type")->values()->as_string(0)) == 0) {
        netcdfSph2Cart(srcPos, (int)data.M, varSrcPos->get_att("Units"), "setRadiusToOne");
    }
    
    /* write hdirs into matrix */
    data.hdirs.resize(data.M, data.C);
    for(int m=0; m<data.M; m++) {
        for (int xyz=0; xyz<data.C; xyz++) {
            data.hdirs(m,xyz) = srcPos[m][xyz];
        }
    }
    
    /* Impulse responses*/
    
    NcVar *varIr;
    if(!(varIr = netcdfDataFile.get_var(NetcdfVarHRIR)))
        throwBoostException(ERR_INVALID_SOFA, "Couldn't read impulse responses");
    
    // get IR from file
    boost::multi_array<double, 3> irarray(boost::extents[data.M][data.R][data.N]);
    varIr->get(&irarray[0][0][0], data.M, data.R, data.N);
    
    // write IRs into matrices
    data.hL.resize(data.N,data.M);
    data.hR.resize(data.N,data.M);
    for (int c1=0; c1<data.M; c1++) {
        for (int c3=0; c3<data.N; c3++) {
            data.hL(c3,c1) = irarray[c1][0][c3];
            data.hR(c3,c1) = irarray[c1][1][c3];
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
}


//==============================================================================
void GenWeights::loadT57Design(Eigen::MatrixXd& tDesign) const
{
    tDesign.resize(SphericalDesignT57NumPoints, 3);
    for(int l=0; l<SphericalDesignT57NumPoints; l++) {
        tDesign(l, 0) = SphericalDesignT57.at(l*3);
        tDesign(l, 1) = SphericalDesignT57.at(l*3+1);
        tDesign(l, 2) = SphericalDesignT57.at(l*3+2);
    }
}


//==============================================================================
void GenWeights::loadTDesign(Eigen::MatrixXd& tDesign, String filename) const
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
void GenWeights::HRTFCompensateLinearPhase(Eigen::MatrixXcd& Hm,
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
void GenWeights::transformHRTFs(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR, const HrirData& data,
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
void GenWeights::addInterpolatedPoints(Eigen::MatrixXcd& HL, Eigen::MatrixXcd& HR,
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



//==============================================================================
// method: exactCov
void GenWeights::getPrecomputedCLSweights(int taskID,
                                          BeamformerWeights& B /* output */,
                                          const Eigen::MatrixXcd& HorigSHL,
                                          const Eigen::MatrixXcd& HorigSHR,
                                          const Eigen::MatrixXcd& HmodSHL,
                                          const Eigen::MatrixXcd& HmodSHR,
                                          const int L /* num src */,
                                          const int P /* input order */,
                                          const int Q /* hrtf modification order */,
                                          const int S /* original hrtf order */,
                                          const int nbins,
                                          const Eigen::MatrixXd& svecs) const
{
    if (L != 1) // one plane wave per time/frequency bin
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (L != 1)");
    if (P != 1) // TODO input order different from 1
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (P != 1)");
    if (HorigSHL.rows() != nbins)
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HorigSHL.rows() != nbins)");
    if (HorigSHR.rows() != nbins)  // bins x orderMax
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HorigSHR.rows() != nbins)");
    if (HorigSHL.cols() != getNumAmbiCh(S))
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HorigSHL.cols() != S)");
    if (HorigSHR.cols() != getNumAmbiCh(S))
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HorigSHR.cols() != S)");
    if (HmodSHL.rows()  != nbins)
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HmodSHL.rows()  != nbins)");
    if (HmodSHR.rows()  != nbins)   // bins x orderMod
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HmodSHR.rows()  != nbins)");
    if (HmodSHL.cols()  != getNumAmbiCh(Q))
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HmodSHL.cols()  != Q)");
    if (HmodSHR.cols()  != getNumAmbiCh(Q))
        throwBoostException(ERR_INVALID_DIMENSIONS, "GenWeights: (HmodSHR.cols()  != Q)");

    
    auto getgl = [](double g){ return g;  }; /* 'exactCov' */
    auto getgc = [](double g){ return 1.; }; /* 'exactCov' cov. constr. muss exakt eingehalten wrden */
    
    int nshIn = getNumAmbiCh(P);
    int nshApprox = getNumAmbiCh(Q);
    
    if(!(nshApprox<=HmodSHL.cols()))
        throwBoostException(ERR_INVALID_DIMENSIONS, "!(nshApprox<=HmodSHL.cols())");
    
    const long ndirs = svecs.rows(); // svecs x 1
    
    MatrixXd Yq;
    getSpatialHarmonicsReal3D(Yq, Q, svecs);

    VectorXd yq(nshApprox);
    VectorXd yp(nshIn);
    Eigen::MatrixXcd HqL(nbins, nshApprox);
    Eigen::MatrixXcd HqR(nbins, nshApprox);
    MatrixXcd fHSH(2, HorigSHL.cols()); // 2 x orderMax
    MatrixXcd Pl(nshIn, 2);  // orderIn x 2
    MatrixXcd fHq(2, nshApprox);
    Matrix<complex<double>, 2, 4> fHp;
    Matrix<complex<double>, 2, 1> hbar;
    Matrix<complex<double>, 2, 2> K, iK, Sh, C, Kc;
    MatrixXcd A, Sc, Vac, Pc;
    BDCSVD<MatrixXcd> svdh, svda;
    BDCSVD<MatrixXcd>::MatrixUType Uh, Ua;
    BDCSVD<MatrixXcd>::MatrixVType Vh, Va;
    ComplexEigenSolver<MatrixXcd> eigensolverC;
    ComplexEigenSolver<MatrixXcd>::EigenvectorType Uc;
    SelfAdjointEigenSolver<MatrixXd> eigensolverY;
    VectorXd Sy;
    SelfAdjointEigenSolver<MatrixXd>::EigenvectorsType Uy;
    SelfAdjointEigenSolver<MatrixXd>::EigenvectorsType Ny;
    Matrix<complex<double>, 4, 2> fBl, fBc, fB;
    Matrix<double, 2, 2> eye2 = MatrixBase<Matrix<double, 2, 2>>::Identity();
    double g, gl, gc, e1, e2;
    
    int e1count = 0;
    int e2count = 0;
    
    for(int row=0; row<nbins; row++) {
        for(int col=0; col<nshApprox; col++) {
            HqL(row, col) = HmodSHL(row, col);
            HqR(row, col) = HmodSHR(row, col);
        }
    }
    
    for (int freq=m_start[taskID]; freq<=m_stop[taskID]; freq++)
    {
        fHSH.row(0) = HorigSHL.row(freq);
        fHSH.row(1) = HorigSHR.row(freq);
        
        /* singular value decomposition */
        svdh.compute(fHSH, ComputeFullU|ComputeFullV);
        Sh = svdh.singularValues().asDiagonal();
        Uh = svdh.matrixU();
        Vh = svdh.matrixV();
        
        K = Sh * Uh.adjoint();
        iK = K.inverse();
        
        fHq.row(0) = HqL.row(freq);
        fHq.row(1) = HqR.row(freq);
        
        
        for(int jj=0; jj<ndirs; jj++)
        {
            yq = Yq.row(jj);
            yp = yq.head(nshIn);
            
            hbar = iK.adjoint() * fHq * yq;
            
            // g = gl/gc
            g = min(1., yp.norm()/hbar.norm());
            gl = getgl(g); // = g
            gc = getgc(g); // = 1
            
            /* least norm solution for linear constraint --> Pl */
            Pl = g * (yp * hbar.adjoint()) / (yp.adjoint() * yp);
            
            /* orthogonal solution --> Pc */
            C = eye2 - Pl.adjoint() * Pl;
            
            eigensolverC.compute(C, ComputeEigenvectors);
            Sc = eigensolverC.eigenvalues().asDiagonal();
            Uc = eigensolverC.eigenvectors();
            
            Kc = Sc.cwiseSqrt() * Uc.adjoint();
            
            fHp = fHq.block(0,0,fHp.rows(),nshIn);
            
            /* null space of yp -> eigenvectors for zero-eigenvalues*/
            // TODO: invalid ev handling
            eigensolverY.compute(yp*yp.transpose(), ComputeEigenvectors);
            
            Ny.resize(4, 3);
            
            Uy = eigensolverY.eigenvectors();
            Sy = eigensolverY.eigenvalues();
            
            int nullIdx = 0;
            for (int i=0; i<max(yp.rows(),yp.cols()); i++) {
                if (abs(Sy(i)) < EigZeroThreshNy) {
                    Ny.col(nullIdx) = Uy.col(i);
                    nullIdx++;
                }
            }
            
            /* check if invalid base dim */
            if (nullIdx<2)
                throwBoostException(ERR_INVALID_BASE, String("nullIdx=") += String(nullIdx));
            
            A = Kc * K * fHp * Ny.real(); // A = N_y H_P*  K K_c
            
            svda.compute(A, ComputeFullU|ComputeFullV);
            Ua = svda.matrixU();
            Va = svda.matrixV();
            Vac.resize(Va.rows(), 2);
            Vac.col(0) = Va.col(0);
            Vac.col(1) = Va.col(1);
            Pc = Vac * Ua.adjoint();
            
            fBl = gc * Pl * K;
            fBc = gc * Ny.real() * Pc * Kc * K;
            fB  = fBl + fBc;
            
            /* check constraints */
            // TODO: bad constraint handling
            e1 = ( fB.adjoint() * fB - pow(gc,2) * (K.adjoint() * K) ).norm(); /* quadratic constraint */
            e2 = ( fB.adjoint() * yp -       gl  *  fHq         * yq ).norm(); /* linear constraint    */
            if(e1>1.e-3) {
                eout1 "warning: e1=" espace e1 espace ", f=" espace freq espace ", jj=" espace jj eout2;
                e1count++;
            }
            if(e2>1.e-5) {
                e2count++;
                eout1 "warning: e2=" espace e2 espace ", f=" espace freq espace ", jj=" espace jj eout2;
            }
            
            B.leftB.at(freq).row(jj)  = fB.col(0).transpose();
            B.rightB.at(freq).row(jj) = fB.col(1).transpose();
        }
        if ((e1count>0) || (e2count>0)) {
            cout << "e1 not satisfied " << e1count << " times." << endl;
            cout << "e2 not satisfied " << e2count << " times." << endl;
            cout << "e1 or e2 not satisfied." << endl;
            throwBoostException(ERR_BAD_CONSTRAINT, "e1 or e2 not satisfied one or multiple times");
        }
    }
}



//==============================================================================
// inverse transform and save float values
// TODO: implement downsampling to save space?
void GenWeights::shiftDimAndInverseTransformAndSave(const String& filename,
                                                    const std::vector<Eigen::MatrixXcd>& leftB,
                                                    const std::vector<Eigen::MatrixXcd>& rightB,
                                                    int nfft, int nbins)
{
    if(!(nbins==leftB.capacity()))
        throwBoostException(ERR_GENERIC_CRITICAL, "invalid dimensions (!(nbins==leftB.capacity()))");
    long nshExp = leftB[0].rows();
    long nshIn    = leftB[0].cols();
    if(nshIn!=4)
        throwBoostException(ERR_GENERIC_CRITICAL, "invalid dimensions (!(nshIn==4))");
    
    const int inputOrder = sqrt(nshIn)-1;
    const int expansionOrder = sqrt(nshExp)-1;
    
    // dimension of records:
    const int dim1Len = (int)nshExp;  const String dim1Name = NcWeightsDimShExp;
    // other dimensions:
    const int dim2Len = 2;              const String dim2Name = NcWeightsDimEars;
    const int dim3Len = (int)nshIn;     const String dim3Name = NcWeightsDimShIn;
    const int dim4Len = nfft;           const String dim4Name = NcWeightsDimBins;
    
    // impulse responses are loaded record-wise
    float ir[dim2Len][dim3Len][dim4Len];

    NcFile dataFile(filename.getCharPointer(), NcFile::Replace);
    
    if (!dataFile.is_valid())
    {
        cout << "Couldn't open file!\n";
        throwBoostException(ERR_NETCDF, String("Couldn't open file") += " haha");
    }
    
    
    NcDim *dim1, *dim2, *dim3, *dim4;
    if (!(dim1 = dataFile.add_dim(dim1Name.getCharPointer(), dim1Len)))
        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim1Name);
    if (!(dim2 = dataFile.add_dim(dim2Name.getCharPointer(), dim2Len)))
        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim2Name);
    if (!(dim3 = dataFile.add_dim(dim3Name.getCharPointer(), dim3Len)))
        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim2Name);
    if (!(dim4 = dataFile.add_dim(dim4Name.getCharPointer(), dim4Len)))
        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim2Name);
    
    NcVar* var;
    if(!(var = dataFile.add_var(NcWeightsVarWeights.getCharPointer(), ncFloat, dim1, dim2, dim3, dim4)))
        throwBoostException(ERR_NETCDF, String("Couldn't add variable ") += NcWeightsVarWeights);
    
    int lridx;
    
    for (int sh=0; sh<nshExp; sh++) {
        
        // transform left IR
        lridx = 0;
        for (int wxyz=0; wxyz<nshIn; wxyz++) {
            
            for (int bin=0; bin<nfft; bin++) {
                m_freqFFTW[bin][Real] = (bin<nbins) ? leftB[bin](sh,wxyz).real() : 0.;
                m_freqFFTW[bin][Imag] = (bin<nbins) ? leftB[bin](sh,wxyz).imag() : 0.;
            }
            
            fftw_execute(m_fftwPlanBackward);
            
            for (int smpl=0; smpl<nfft; smpl++)
                ir[lridx][wxyz][smpl] = (float)m_timeFFTW[smpl]/(float)nfft;
        }
        
        // transform right IR
        lridx = 1;
        for (int wxyz=0; wxyz<nshIn; wxyz++) {
            
            for (int bin=0; bin<nfft; bin++) {
                m_freqFFTW[bin][Real] = (bin<nbins) ? rightB[bin](sh,wxyz).real() : 0.;
                m_freqFFTW[bin][Imag] = (bin<nbins) ? rightB[bin](sh,wxyz).imag() : 0.;
            }

            fftw_execute(m_fftwPlanBackward);
            
            for (int smpl=0; smpl<nfft; smpl++)
                ir[lridx][wxyz][smpl] = (float)m_timeFFTW[smpl]/(float)nfft;
        }
        
        // write record to file
        if (!var->put_rec(&ir[0][0][0], sh))
            throwBoostException(ERR_NETCDF, String("Couldn't write variable ") += NcWeightsVarWeights);
    }
    
    /* add attributes */
    
    if (!var->add_att(NcWeightsAttOrderIn.getCharPointer(), inputOrder))
        throwBoostException(ERR_NETCDF, String("Couldn't write attribute ") += NcWeightsAttOrderIn);
    
    if (!var->add_att(NcWeightsAttExpOrder.getCharPointer(), expansionOrder))
        throwBoostException(ERR_NETCDF, String("Couldn't write attribute ") += NcWeightsAttExpOrder);
    
    if (!var->add_att(NcWeightsAttFs.getCharPointer(), WeightsGenerationSampleRate))
        throwBoostException(ERR_NETCDF, String("Couldn't write attribute ") += NcWeightsAttFs);
}


//==============================================================================
//template<typename MatrixType>
void GenWeights::sphericalFourierTransform(Eigen::MatrixXcd& hOut,
                                           const Eigen::MatrixXcd& hIn,
                                           const  Eigen::MatrixXd& hdirs,
                                           int order,
                                           std::string method) const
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

            // TODO: Adjoint
            hOut = hIn * pinvmat.transpose();
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO:
            throw invalid_argument(method);
        }
        else {
            throw invalid_argument(method);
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

            // TODO: Adjoint
            hOut = pinvmat * hIn;
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO:
            throw invalid_argument(method);
        }
        else {
            throw invalid_argument(method);
        }
    }
    else
    {
        throwBoostException(ERR_GENERIC_CRITICAL, "invalid dimensions (sh transform)");
    }
}



//==============================================================================
void GenWeights::sphericalFourierTrafoMulti(int taskID,
                                            std::vector<Eigen::MatrixXcd>& hOut,
                                            const std::vector<Eigen::MatrixXcd>& hIn,
                                            const  Eigen::MatrixXd& hdirs,
                                            int order,
                                            int nbins,
                                            std::string method) const
{
    if (hOut.at(0).cols()==getNumAmbiCh(order))
    {
        /* choose method: */
        if (!method.compare("pinv")) { // method: pseudoinverse
            Eigen::MatrixXd YshMat;

            getSpatialHarmonicsReal3D(YshMat, order, hdirs); /* numDir x numSh */

            /* multiply with pseudo-inverse */
            Eigen::MatrixXd pinvmat;
            pinv(pinvmat, YshMat);

            for (int freq=m_start[taskID]; freq<=m_stop[taskID]; freq++) {
                hOut.at(freq) = hIn.at(freq) * pinvmat.transpose();
            }
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO:
            throw invalid_argument(method);
        }
        else {
            throw invalid_argument(method);
        }
    }
    else if (hOut.at(0).rows()==getNumAmbiCh(order)) // transpose
    {
        /* choose method: */
        if (!method.compare("pinv")) { // method: pseudoinverse
            Eigen::MatrixXd YshMat;
            getSpatialHarmonicsReal3D(YshMat, order, hdirs); /* numDir x numSh */

            /* multiply with pseudo-inverse */
            Eigen::MatrixXd pinvmat;
            pinv(pinvmat, YshMat);

            for (int freq=m_start[taskID]; freq<=m_stop[taskID]; freq++) {
                hOut.at(freq) = pinvmat * hIn.at(freq);
            }
        }
        else if(!method.compare("wpinv")) { // method: weighted pseudoinverse
            // TODO:
            throw invalid_argument(method);
        }
        else {
            throw invalid_argument(method);
        }
    }
    else
    {
        throwBoostException(ERR_INVALID_DIMENSIONS, "(sphericalFourierTrafoMulti)");
    }
}


//==============================================================================
void GenWeights::pinv(Eigen::MatrixXd& svdpinv, const Eigen::MatrixXd& mat) const
{
    // TODO: adjust according to matlab
    double  pinvtoler; // = 4.8e-12;
    double norm2; // 2-norm
    double eps = 2.2204e-16; // like matlab


    //Eigen::JacobiSVD<Eigen::MatrixXd> svd;
    BDCSVD<MatrixXd> svd;

    //MatrixXd singularValuesDiagonal;

    if(/* DISABLES CODE */ (1)) {
        // Thin
        svd.compute(mat, ComputeThinU|ComputeThinV);
    }
    else {
        // Full
        svd.compute(mat, ComputeFullU|ComputeFullV);
    }

    MatrixXd singularValues = svd.singularValues();

    /* tolerance */
    norm2 = singularValues.maxCoeff();
    pinvtoler = max(mat.rows(),mat.cols()) * norm2 * eps;

//    eout1 "pinvtoler" esep pinvtoler eout2;
//    eout1 "singularValues" esep singularValues eout2;
//    eout1 "singularValues.size()" esep singularValues.size() eout2;
//    eout1 "norm2" esep norm2 eout2;

    MatrixXd singularValues_inv=singularValues;
    for ( long i=0; i<singularValues.rows(); ++i) {
        if ( singularValues(i) > pinvtoler )
            singularValues_inv(i)=1.0/singularValues(i);
        else singularValues_inv(i)=0;
    }
    //Eigen::JacobiSVD<Eigen::MatrixXd>::MatrixUType matrixU = svd.matrixU();
    //Eigen::JacobiSVD<Eigen::MatrixXd>::MatrixVType matrixV = svd.matrixV();
    BDCSVD<MatrixXd>::MatrixUType matrixU = svd.matrixU();
    BDCSVD<MatrixXd>::MatrixVType matrixV = svd.matrixV();

    if(/* DISABLES CODE */ (1)) {
        //svdpinv= (matrixV * singularValues_inv.asDiagonal() * matrixU.adjoint());
        svdpinv= (matrixV * singularValues_inv.asDiagonal() * matrixU.transpose()); // adjoint?
    }
    else {
        // svdpinv= (matrixV * singularValuesDiagonal * matrixU.transpose());
    }
}


//==============================================================================
void GenWeights::getSpatialHarmonicsReal3D(Eigen::MatrixXd& YshMat, long N, const Eigen::MatrixXd& svecs) const
{
    int numSh = getNumAmbiCh((int)N);
    int numDirections = (int)svecs.rows();
    float Ysh[numSh];
    YshMat.resize(numDirections, numSh); /* meas x numSh */
    for (int row=0; row<numDirections; row++) {
        SHEval.at(N)(svecs(row,X), svecs(row,Y), svecs(row,Z), Ysh);
        for(int col=0; col<numSh; col++)
            YshMat(row, col) = Ysh[col];
    }
}


//==============================================================================
void GenWeights::netcdfSph2Cart(boost::multi_array<double, 2>& coord, int numEntries, const NcAtt *units, string normalization) const
{
    double azi, ele, rad, x, y, z;
    
    if(!NcAttDegreeDegreeMeterSpelling1.compareIgnoreCase(units->values()->as_string(0))
       || !NcAttDegreeDegreeMeterSpelling2.compareIgnoreCase(units->values()->as_string(0))) {
        for(int n=0; n<numEntries; n++) {
            azi = 2.*M_PI/360. * coord[n][0];
            ele = 2.*M_PI/360. * (90-coord[n][1]);
            /* normalization */
            if (normalization.compare("setRadiusToOne") == 0) {
                rad = 1;
            }
            else if (normalization.compare("none") == 0) {
                rad = coord[n][2];
            }
            else if (normalization.compare("norm") == 0) {
                rad = coord[n][2];
            }
            else if (normalization.compare("norm") == 0) {
                rad = coord[n][2];
            }
            else {
                throwBoostException(ERR_INVALID_ARGUMENT, normalization);
            }
            x = rad * std::cos(azi) * std::sin(ele);
            y = rad * std::sin(azi) * std::sin(ele);
            z = rad * cos(ele);
            
            /* normalization */
            if (normalization.compare("maxabs") == 0) {
                double divideby = std::max(std::max(std::abs(x), std::abs(y)), std::abs(z)); // max(abs)
                x /= divideby;
                y /= divideby;
                z /= divideby;
            }
            else if (normalization.compare("norm") == 0) {
                double divideby = std::sqrt(std::pow(x,2)+std::pow(y,2)+std::pow(z,2)); // norm
                x /= divideby;
                y /= divideby;
                z /= divideby;
            }
            else if (normalization.compare("setRadiusToOne") == 0) {
                /* do nothing */
            }
            else if (normalization.compare("none") == 0) {
                /* do nothing */
            }
            else {
                throwBoostException(ERR_INVALID_ARGUMENT, normalization);
            }
            
            coord[n][0] = x;
            coord[n][1] = y;
            coord[n][2] = z;
        }
    }
    else {
        throwBoostException(ERR_INVALID_ARGUMENT, units->values()->as_string(0));
    }
}


//==============================================================================
void GenWeights::throwBoostException(const String msg, const String info) const
{
    throw boost::enable_current_exception(MyException(msg, info));
}
