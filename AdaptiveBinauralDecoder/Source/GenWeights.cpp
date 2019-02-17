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
const double HRTFModCutoffFreq                     = 3000;       // in Hz
const int    ThreadTimeout                         = 60000;      // in ms

using namespace std;
using namespace Eigen;
using namespace SHT;



//==============================================================================
GenWeights::GenWeights(int nfft, int nbins, int orderMaxS, int orderModQ, int orderOutQ2,
                       int numThreads, File sofaFile, String outFln, atomic_bool &succeededFlag) :
HRTFHandler(nfft, nbins),
ThreadWithProgressWindow ("Creating preset...", /* hasProgressBar: */ true, /* hasCancelButton: */ true, ThreadTimeout),
m_nfft(nfft),
m_nbins(nbins),
m_orderMaxS(orderMaxS),
m_orderModQ(orderModQ),
m_orderOutQ2(orderOutQ2),
m_numThreads(numThreads),
m_weightsFln(outFln),
m_succeededFlag(&succeededFlag)
{
#ifdef GEN_WEIGHTS_STANDALONE_MODE
    cout << "GenWeights: Standalone mode." << endl;
#endif

    // If threads are disabled, pressing the 'cancel' button may lead
    // to undesired behaviour (long response time, possible crash)
    assert(m_numThreads > 0);

    /* get algorithm parameters */
    File usrHomeDir = File::getSpecialLocation(File::userHomeDirectory);
    m_sofa = sofaFile.getFullPathName();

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
    
    atomic<bool> shouldExitFlag(false);
    const int sleepMilliseconds = 50;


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

    if (loadHRTF(hrir, m_sofa.getCharPointer()) != 0)
        throwBoostException(ERR_GENERIC_CRITICAL, "Failed to load HRTF.");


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
        while (m_threadPool.active() || m_threadPool.pending())
        {
            sleep(sleepMilliseconds);
            if (threadShouldExit()) {
                m_threadPool.clear();
                shouldExitFlag = true;
                m_threadPool.wait();
                return;
            }
        }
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
                getPrecomputedCLSweights(task, shouldExitFlag, B, HSHL, HSHR, HmSHL, HmSHR,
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
        while (m_threadPool.active() || m_threadPool.pending())
        {
            sleep(sleepMilliseconds);
            if (threadShouldExit()) {
                m_threadPool.clear();
                shouldExitFlag = true;
                m_threadPool.wait();
                return;
            }
        }
        // check for exceptions:
        for (int task=0; task<m_numThreads; task++) {
            if(errorPtrs[task])
                boost::rethrow_exception(errorPtrs[task]);
        }
    }
    else {
        const int task = 0;
        getPrecomputedCLSweights(task, shouldExitFlag, B, HSHL, HSHR, HmSHL, HmSHR,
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
                sphericalFourierTrafoMulti(task, shouldExitFlag, bOut,  bIn,  tDesign, m_orderOutQ2,
                                           m_nbins, m_start, m_stop, "pinv");
            }
            catch(exception& e) {
                errorPtrs[task] = boost::current_exception();

            }
        };
        for (int task=0; task<m_numThreads; task++) {
            m_threadPool.schedule([&, task]{ shtMultiWithExc(task, BSH.leftB,  B.leftB); });   // left
            m_threadPool.schedule([&, task]{ shtMultiWithExc(task, BSH.rightB,  B.rightB); }); // right
        }
        while (m_threadPool.active() || m_threadPool.pending())
        {
            sleep(sleepMilliseconds);
            if (threadShouldExit()) {
                m_threadPool.clear();
                shouldExitFlag = true;
                m_threadPool.wait();
                return;
            }
        }
        // check for exceptions:
        for (int task=0; task<m_numThreads; task++) {
            if(errorPtrs[task])
                boost::rethrow_exception(errorPtrs[task]);
        }
    }
    else {
        const int task = 0;
        /* left */
        sphericalFourierTrafoMulti(task, shouldExitFlag, BSH.leftB,  B.leftB,  tDesign,
                                   m_orderOutQ2, m_nbins, m_start, m_stop, "pinv");
        /* right */
        sphericalFourierTrafoMulti(task, shouldExitFlag, BSH.rightB, B.rightB, tDesign,
                                   m_orderOutQ2, m_nbins, m_start, m_stop, "pinv");
    }

#endif // DBG_DONT_COMPUTE_ANYTHING

    /* ------- shift dimensions, inverse transform and save */

    msg = "IFFT and save.";
    setStatusMessage(msg);
    cout << msg << endl;
    setProgress(progressStep++ / numProgressSteps);
    if (threadShouldExit())
        return;

    ifftAndSave(m_weightsFln, BSH.leftB, BSH.rightB, m_nfft, m_nbins);

    m_succeededFlag->store(true);

    t2 = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::seconds>( t2 - t1 ).count();
    cout << "Weights generation took " << duration << " s"<< endl;
}


//==============================================================================
// method: exactCov
void GenWeights::getPrecomputedCLSweights(int taskID,
                                          atomic<bool>& shouldExit,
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
        if (shouldExit) {
            cout << "getPrecomputedCLSWeights(): aborted" << endl;
            return;
        }
        fHSH.row(0) = HorigSHL.row(freq);
        fHSH.row(1) = HorigSHR.row(freq);

        /* singular value decomposition */
        svdh.compute(fHSH, ComputeFullU|ComputeFullV);

        // TODO: Use eigenvalue decomposition instead
        // for symmetric PSDs SVD can be used instead of
        // eigenvalue decomposition, but eigenvalue decomposition
        // is correct
        Sh = svdh.singularValues().asDiagonal();
        Uh = svdh.matrixU();
        Vh = svdh.matrixV();

        K = Sh * Uh.adjoint();
        iK = K.inverse();

        fHq.row(0) = HqL.row(freq);
        fHq.row(1) = HqR.row(freq);


        for(int jj=0; jj<ndirs; jj++)
        {
            if (shouldExit) {
                cout << "getPrecomputedCLSWeights(): aborted" << endl;
                return;
            }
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
void GenWeights::ifftAndSave(const String& filename,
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
    const int rank (4);
    const int dim1Len = (int)nshExp;  const String dim1Name = H5WeightsDimShExp;
    // other dimensions:
    const int dim2Len = 2;              const String dim2Name = H5WeightsDimEars;
    const int dim3Len = (int)nshIn;     const String dim3Name = H5WeightsDimShIn;
    const int dim4Len = nfft;           const String dim4Name = H5WeightsDimBins;

    // impulse responses are loaded record-wise
//    float impulseResponses[dim2Len][dim3Len][dim4Len];

//    NcFile dataFile(filename.getCharPointer(), NcFile::Replace);

//    if (!dataFile.is_valid())
//    {
//        cout << "Couldn't open file!\n";
//        throwBoostException(ERR_NETCDF, String("Couldn't open file") += " haha");
//    }

//
//    NcDim *dim1, *dim2, *dim3, *dim4;
//    if (!(dim1 = dataFile.add_dim(dim1Name.getCharPointer(), dim1Len)))
//        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim1Name);
//    if (!(dim2 = dataFile.add_dim(dim2Name.getCharPointer(), dim2Len)))
//        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim2Name);
//    if (!(dim3 = dataFile.add_dim(dim3Name.getCharPointer(), dim3Len)))
//        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim2Name);
//    if (!(dim4 = dataFile.add_dim(dim4Name.getCharPointer(), dim4Len)))
//        throwBoostException(ERR_NETCDF, String("Couldn't add dimension ") += dim2Name);
//
//    NcVar* var;
//    if(!(var = dataFile.add_var(NcWeightsVarWeights.getCharPointer(), ncFloat, dim1, dim2, dim3, dim4)))
//        throwBoostException(ERR_NETCDF, String("Couldn't add variable ") += NcWeightsVarWeights);

    
    
    vector<hsize_t> h5_dims;// = {static_cast<int>(dim1Len), static_cast<int>(dim2Len), static_cast<int>(dim3Len), static_cast<int>(dim4Len)};
    h5_dims.resize(rank);
    h5_dims[0] = static_cast<int>(dim1Len);
    h5_dims[1] = static_cast<int>(dim2Len);
    h5_dims[2] = static_cast<int>(dim3Len);
    h5_dims[3] = static_cast<int>(dim4Len);
//    Vec4Float h5_weights;
//    vecresize(h5_weights, dim1Len, dim2Len, dim3Len, dim4Len);
//    MDArray4<float> md_weights(h5_dims.at(0), h5_dims.at(2), h5_dims.at(2), h5_dims.at(3));
    Vec4Float output;
    vecresize(output, dim1Len, dim2Len, dim3Len, dim4Len);
    
    
    int ear;

    for (int sh_exp=0; sh_exp<nshExp; sh_exp++) {


        // transform left IR
        ear = 0;
        for (int sh_in=0; sh_in<nshIn; sh_in++) {

            for (int bin=0; bin<nfft; bin++) {
                m_freqFFTW[bin][Real] = (bin<nbins) ? leftB[bin](sh_exp,sh_in).real() : 0.;
                m_freqFFTW[bin][Imag] = (bin<nbins) ? leftB[bin](sh_exp,sh_in).imag() : 0.;
            }

            fftw_execute(m_fftwPlanBackward);

            for (int smpl=0; smpl<nfft; smpl++) {
//                impulseResponses[ear][sh_in][smpl] = (float)m_timeFFTW[smpl]/(float)nfft;
                output[sh_exp][ear][sh_in][smpl] = static_cast<float>(m_timeFFTW[smpl])/static_cast<float>(nfft);
            }
        }
        

        // transform right IR
        ear = 1;
        for (int sh_in=0; sh_in<nshIn; sh_in++) {

            for (int bin=0; bin<nfft; bin++) {
                m_freqFFTW[bin][Real] = (bin<nbins) ? rightB[bin](sh_exp,sh_in).real() : 0.;
                m_freqFFTW[bin][Imag] = (bin<nbins) ? rightB[bin](sh_exp,sh_in).imag() : 0.;
            }

            fftw_execute(m_fftwPlanBackward);

            for (int smpl=0; smpl<nfft; smpl++) {
//                impulseResponses[ear][sh_in][smpl] = (float)m_timeFFTW[smpl]/(float)nfft;
                output[sh_exp][ear][sh_in][smpl] = static_cast<float>(m_timeFFTW[smpl])/static_cast<float>(nfft);
            }
        }
        


        // write record to file
//        if (!var->put_rec(&impulseResponses[0][0][0], sh_exp))
//            throwBoostException(ERR_NETCDF, String("Couldn't write variable ") += NcWeightsVarWeights);
    }

    /* add attributes */

//    if (!var->add_att(NcWeightsAttOrderIn.getCharPointer(), inputOrder))
//        throwBoostException(ERR_NETCDF, String("Couldn't write attribute ") += NcWeightsAttOrderIn);
//
//    if (!var->add_att(NcWeightsAttExpOrder.getCharPointer(), expansionOrder))
//        throwBoostException(ERR_NETCDF, String("Couldn't write attribute ") += NcWeightsAttExpOrder);
//
//    if (!var->add_att(NcWeightsAttFs.getCharPointer(), WeightsGenerationSampleRate))
//        throwBoostException(ERR_NETCDF, String("Couldn't write attribute ") += NcWeightsAttFs);
    
    int ret;
    ret = h5_writeWeights(output, h5_dims, filename);
    if (ret != 0)
        throwBoostException(ERR_NETCDF, String("Couldn't write file "));
}


//==============================================================================
int GenWeights::h5_writeWeights(const Vec4Float &weights, const std::vector<hsize_t> &dims, const String &fln) const
{
    const int rank (4);
    const int dim1 (static_cast<int>(dims.at(0)));
    const int dim2  (static_cast<int>(dims.at(1)));
    const int dim3  (static_cast<int>(dims.at(2)));
    const int dim4 (static_cast<int>(dims.at(3)));
    

    float* output = new float[dim1*dim2*dim3*dim4];
    
    for (int d1=0; d1<dim1; d1++) {
        for (int d2=0; d2<dim2; d2++) {
            for (int d3=0; d3<dim3; d3++) {
                for (int d4=0; d4<dim4; d4++) {
                    output[d1*dim2*dim3*dim4 + d2*dim3*dim4 + d3*dim4 + d4] = weights[d1][d2][d3][d4];
                }
            }
        }
    }
    

    
    hid_t       h5_file, h5_dataset;         /* file and dataset handles */
    hid_t       h5_datatype, h5_dataspace;   /* handles */
    herr_t      h5_status;
    
    // create hdf5 file, dataspace, etc.
    h5_file = H5Fcreate(fln.getCharPointer(), H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
    h5_dataspace = H5Screate_simple(rank, dims.data(), NULL);
    h5_datatype = H5Tcopy(H5T_NATIVE_FLOAT);
    h5_status = H5Tset_order(h5_datatype, H5T_ORDER_LE);
    cout << "hf status datatype " << h5_status << endl;
    if (h5_status != 0) return h5_status;
    
    // create dataset within file
    h5_dataset = H5Dcreate2(h5_file, "weights", h5_datatype, h5_dataspace,
                            H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    
    // write data
//    h5_status = H5Dwrite(h5_dataset, H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL, H5P_DEFAULT, output);
//    cout << "hf status write 1 " << h5_status << endl;
    
    h5_status = H5Dwrite(h5_dataset, H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL, H5P_DEFAULT, output);
    cout << "hf status write 2 " << h5_status << endl;
    
    if (h5_status != 0) return h5_status;
    
    H5Sclose(h5_dataspace);
    H5Tclose(h5_datatype);
    H5Dclose(h5_dataset);
    H5Fclose(h5_file);
    
    delete[] output;

    return 0;
}


//==============================================================================
void GenWeights::throwBoostException(const String msg, const String info) const
{
    throw boost::enable_current_exception(MyException(msg, info));
}

