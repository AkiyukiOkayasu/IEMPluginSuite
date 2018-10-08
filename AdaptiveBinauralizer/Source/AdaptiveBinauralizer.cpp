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

#include "AdaptiveBinauralizer.h"

using namespace std;
using namespace chrono;


/* Algorithm Parameters */
const unsigned NumThreads            = 4;
const bool DoubleWindowing           = true;
const bool Use2xZeroPadding          = false;
const unsigned HopsPerFrame          = 2;
const unsigned DefaultFFTSize        = 1024;
const unsigned DefaultSHOrder        = 12;
const unsigned MaxFFTSize            = 4096;
const unsigned FFTSizeStep           = 512;
const unsigned GenWeightsNFFT        = 512; // must be even
const unsigned GenWeightsOrderMax    = 31;  // Original HRTF
const unsigned GenWeightsOrderMod    = 26;  // Modified HRTF //TODO: too high?
const unsigned GenWeightsOrderOut    = 20;  // Max. Order of weights
const unsigned GenWeightsNumThreads  = 4;   // must be even or 0


//==============================================================================
AdaptiveBinauralizer::AdaptiveBinauralizer(int numInCh, int numOutCh, int fs) :
STFT(numInCh, numOutCh, NumThreads, DoubleWindowing, Use2xZeroPadding, HopsPerFrame, DefaultFFTSize),
ProcessWeights(numInCh, numOutCh),
m_allocAfterAddAudioParamsWasCalled(false),
m_fs(fs),
m_requestedFs(fs),
m_defaultSHOrder(DefaultSHOrder),
m_defaultFftSize(DefaultFFTSize),
m_minFftSize(MinFFTSize),
m_maxFftSize(MaxFFTSize),
m_fftSizeStep(FFTSizeStep),
m_initialSearchPath(File::getSpecialLocation(File::userHomeDirectory)),
m_curSearchPath(m_initialSearchPath),
m_curWeightsPath(""),
m_curSofa(""),
m_gwNfft(GenWeightsNFFT), /* must be even */
m_gwnbins(m_gwNfft/2+1),
m_gwOrderMax(GenWeightsOrderMax), // HSH
m_gwOrderMod(GenWeightsOrderMod), //TODO: too high?
m_gwOrderOut(GenWeightsOrderOut),
m_gwNumThreads(GenWeightsNumThreads), /* must be even or 0 */
m_userDataPath("Library/binauralFileTest/"),  /* must be followe by a "/" */
m_eps(numeric_limits<float>::epsilon()),
m_requestedShOrder(m_defaultSHOrder),
m_requestedFftSize(DefaultFFTSize),
m_weightMatMaxShOrd(MaxAllowedExpansionOrder),
// Debugging:
m_exTimeCnt(0),
m_maxExTime(0),
m_exTimeAcc(0),
m_exTimeMean(0),
// OSC Params
//m_useSN3D("useSN3D", "Input Normalization", 0.5f, "N3D", "SN3D")
m_fftSize(nullptr),
m_shOrder(nullptr),
m_useSN3D(nullptr)
{
    // TODO: automatic check
    /* Audio parameters need to be added in child class! */
}


//==============================================================================
AdaptiveBinauralizer::~AdaptiveBinauralizer()
{
    // If allocAfterAddAudioParams() was not called by the inheriting class after adding
    // the audio parameters, deallocate() would produce an invalid memory access error.
    assert(m_allocAfterAddAudioParamsWasCalled);
    deallocate();
}


//==============================================================================
/** The AudioParameters should be added in the child class. After that this method
 should be called in order to make allocations that use these AudioParameters in order
 to avoid an access error if the destructor is called before allocation.
 */
void AdaptiveBinauralizer::allocAfterAddAudioParams()
{
    updateAlgorithmParams();
    allocAndInit();
    m_allocAfterAddAudioParamsWasCalled = true;
}


//==============================================================================
/** Processing in the inheriting class should be suspended during execution of
 this method.
 */
void AdaptiveBinauralizer::paramChangeProcedureNoSuspend()
{
    deallocate();
    updateAlgorithmParams();
    loadWeightsAndHandleExceptions(); // might change sh order
    allocAndInit();
}


//==============================================================================
/** Processing in the inheriting class should be suspended during execution of
 this method.
 */
void AdaptiveBinauralizer::paramRestoreProcedureNoSuspend()
{
    deallocate();
    restoreAlgorithmParams();
    loadWeightsAndHandleExceptions(); // might change sh order
    allocAndInit();
}


//==============================================================================
/** DOA estimation for B-Format based on the intensity vector */
void AdaptiveBinauralizer::estimateDOA(int fstart, int fstop, Vec2Float& doa) //const
{
    float dirNorm;
    
    for (int bin=fstart; bin<=fstop; bin++) {
        // computation of direction buffer (negative intensity)
        // dir = - int = - real(conj(W) .* V) = - (real(W).*real(V) + imag(W).*imag(V))
        doa[X][bin] = (m_freqManyFFTWIn[m_WDist + bin][Real]
                       * m_freqManyFFTWIn[m_XDist + bin][Real]
                       + m_freqManyFFTWIn[m_WDist + bin][Imag]
                       * m_freqManyFFTWIn[m_XDist + bin][Imag]);
        doa[Y][bin] = (m_freqManyFFTWIn[m_WDist + bin][Real]
                       * m_freqManyFFTWIn[m_YDist + bin][Real]
                       + m_freqManyFFTWIn[m_WDist + bin][Imag]
                       * m_freqManyFFTWIn[m_YDist + bin][Imag]);
        doa[Z][bin] = (m_freqManyFFTWIn[m_WDist + bin][Real]
                       * m_freqManyFFTWIn[m_ZDist + bin][Real]
                       + m_freqManyFFTWIn[m_WDist + bin][Imag]
                       * m_freqManyFFTWIn[m_ZDist + bin][Imag]);
        
        /* averaging */
//        doa[X][bin] += *a_doaAvgIIR * m_lastDoa[X][bin];
//        doa[Y][bin] += *a_doaAvgIIR * m_lastDoa[Y][bin];
//        doa[Z][bin] += *a_doaAvgIIR * m_lastDoa[Z][bin];
        
        /* save doa for averaging (before normalization) */
        m_lastDoa[X][bin] = doa[X][bin];
        m_lastDoa[Y][bin] = doa[Y][bin];
        m_lastDoa[Z][bin] = doa[Z][bin];
        
        dirNorm = sqrt(p2(doa[X][bin]) + p2(doa[Y][bin]) + p2(doa[Z][bin]));
        
        doa[X][bin] /= dirNorm + m_eps;
        doa[Y][bin] /= dirNorm + m_eps;
        doa[Z][bin] /= dirNorm + m_eps;
    }
}


//==============================================================================
/** Process frequency-domain block of samples using multi-threading */
void AdaptiveBinauralizer::frequencyProcessing(int task)
{
    /* compute sound direction */
    estimateDOA(m_startIdx[task], m_stopIdx[task], m_doa);
    
    /* evaluate spherical harmonics */
    for (int bin=m_startIdx[task]; bin<=m_stopIdx[task]; bin++)
        SHEval.at(getShOrder())(m_doa[X][bin], m_doa[Y][bin], m_doa[Z][bin], m_sh[bin]);
    
    /* multiply weights */
    multiplyWeights(m_startIdx[task], m_stopIdx[task],
                                   m_sh, m_freqManyFFTWIn, m_freqManyFFTWOut, m_fftwDist);
}



//==============================================================================
void AdaptiveBinauralizer::allocAndInit()
{
    /* direction accumulator for mean computation and current direction vector */
    vecresize(m_lastDoa,  NUM_CARTESIAN_AXES, m_fftSize2Total+1);
    vecresize(m_doa,      NUM_CARTESIAN_AXES, m_fftSize2Total+1);

    /* freq dependent sh vector [sh][bin] */
    m_sh.resize(m_fftSize2Total+1);
    for (int bin=0; bin<m_fftSize2Total+1; bin++)
        m_sh[bin] = new float [(int)p2(getShOrder()+1)];
}



//==============================================================================
void AdaptiveBinauralizer::deallocate()
{
    deallocateFFTData();
    m_doa.clear();                 m_doa.shrink_to_fit();
    m_lastDoa.clear();             m_lastDoa.shrink_to_fit();
    m_sh.clear();                  m_sh.shrink_to_fit();
    clearWeights();
}



//==============================================================================
void AdaptiveBinauralizer::updateAlgorithmParams()
{
    *m_fftSize = static_cast<float>(m_requestedFftSize);
    updateFFTSize(getFftSize());
    *m_shOrder = static_cast<float>(m_requestedShOrder);
    m_fs = m_requestedFs;
}



//==============================================================================
void AdaptiveBinauralizer::restoreAlgorithmParams()
{
    m_requestedFftSize = getFftSize();
    updateFFTSize(getFftSize());
    m_requestedShOrder = getShOrder();
    m_fs = m_requestedFs;
}


//==============================================================================
void AdaptiveBinauralizer::loadWeightsAndHandleExceptions()
{
    if (!m_curWeightsPath.isEmpty()) {
        try {
            loadWeights(/* output: */ m_weightMatMaxShOrd,
                        /* input:  */ m_curWeightsPath, m_fftSizeTotal, m_fs, getShOrder());
        }
        catch (MyException& e) {
            clearWeights();
            m_curWeightsPath = "";
            e.print();
            AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "File could not be loaded.", e.get_msg());
        }
        catch (exception& e) {
            clearWeights();
            m_curWeightsPath = "";
            cout << e.what() << endl;
            AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "File could not be loaded.", String(e.what()) +
                                             String("\nPlease let the developer know this error occured."));
        }
    }
    
    if ((getShOrder() > m_weightMatMaxShOrd) /*|| (*a_inputOrder > orderInMax)*/ ) {
        setRequestedShOrder(m_weightMatMaxShOrd);
        updateAlgorithmParams();
    }
}



//==============================================================================
void AdaptiveBinauralizer::genWeights()
{
    m_genWeightsSPtr = unique_ptr<GenWeights>(new GenWeights(m_gwNfft, m_gwnbins, m_gwOrderMax, m_gwOrderMod, m_gwOrderOut, m_gwNumThreads, m_curSofa));
    const int priority = 10; // 10 is max
    m_genWeightsSPtr->launchThread(priority);
}


//==============================================================================
void AdaptiveBinauralizer::printMaxExTime()
{
    m_exTimeMean = m_exTimeAcc/(m_exTimeCnt+1);
    std::cout << "CB ex. time: max " << m_maxExTime <<  " mean " << m_exTimeMean << "\n";
    m_maxExTime  = 0;
    m_exTimeMean = 0;
    m_exTimeCnt  = 0;
    m_exTimeAcc  = 0;
}

