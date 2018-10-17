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

#include "AdaptiveBinauralDecoder.h"

using namespace std;
using namespace chrono;


/* Algorithm Parameters */
const int NumThreads            = 4;   // must be even or 0
const bool DoubleWindowing      = true;
const bool Use2xZeroPadding     = false;
const int HopsPerFrame          = 2;
const int DefaultFFTSize        = 1024;
const int DefaultSHOrder        = 12;
const int MaxFFTSize            = 4096;
const int FFTSizeStep           = 512;
const int GenWeightsNFFT        = 512; // must be even
const int GenWeightsOrderMax    = 31;  // Original HRTF
const int GenWeightsOrderMod    = 26;  // Modified HRTF //TODO: too high?
const int GenWeightsOrderOut    = 20;  // Max. Order of weights
const int GenWeightsNumThreads  = 4;   // must be even or 0


//==============================================================================
AdaptiveBinauralDecoder::AdaptiveBinauralDecoder(int numInCh, int numOutCh, int fs) :
STFT(numInCh, numOutCh, NumThreads, DoubleWindowing, Use2xZeroPadding, HopsPerFrame, DefaultFFTSize),
ProcessWeights(numInCh, numOutCh),
m_defaultSHOrder(DefaultSHOrder),
m_defaultFftSize(DefaultFFTSize),
m_minFftSize(MinFFTSize),
m_maxFftSize(MaxFFTSize),
m_fftSizeStep(FFTSizeStep),
m_gwNfft(GenWeightsNFFT), /* must be even */
m_gwnbins(m_gwNfft/2+1),
m_gwOrderMax(GenWeightsOrderMax), // HSH
m_gwOrderMod(GenWeightsOrderMod), //TODO: too high?
m_gwOrderOut(GenWeightsOrderOut),
m_gwNumThreads(GenWeightsNumThreads), /* must be even or 0 */
m_userDataPath("Library/binauralFileTest/"),  /* must be followed by a "/" */
m_initialSearchPath(File::getSpecialLocation(File::userHomeDirectory)),
m_curSearchPath(m_initialSearchPath),
m_curWeightsPath(""),
m_curSofa(""),
m_eps(numeric_limits<float>::epsilon()),
m_allocAfterAddAudioParamsWasCalled(false),
m_fs(fs),
m_requestedFs(fs),
m_curWeightsMaxSHOrder(MaxAllowedExpansionOrder),
// Debugging:
m_exTimeCnt(0),
m_maxExTime(0),
m_exTimeAcc(0),
m_exTimeMean(0)
{
    static_assert(!(NumThreads % 2), "Must be even or zero.");
    static_assert(!(GenWeightsNumThreads % 2), "Must be even or zero.");
    static_assert(MaxAllowedAccuracy>=GenWeightsOrderMod, "Mod. HRTF order is limited by MaxAllowedAccuracy");
    static_assert(GenWeightsOrderMod>=GenWeightsOrderOut, "Output order is limited by mod. HRTF order");
    /* Audio parameters need to be added in child class! */
    
    
    updateFFTSize(m_defaultFftSize);
//    m_fs = m_requestedFs; // TODO
    allocSHAndDOA();
    m_allocAfterAddAudioParamsWasCalled = true;
}


//==============================================================================
AdaptiveBinauralDecoder::~AdaptiveBinauralDecoder()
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
//void AdaptiveBinauralDecoder::allocAfterAddAudioParams(int fftSize)
//{
//    updateFFTSize(fftSize);
//    m_fs = m_requestedFs; // TODO
//    allocSHAndDOA();
//    m_allocAfterAddAudioParamsWasCalled = true;
//}


//==============================================================================
/** Processing in the inheriting class should be suspended during execution of
 this method.
 */
void AdaptiveBinauralDecoder::paramChangeProcedureNoSuspend(int fftSize, int shOrder)
{
    deallocate();
    if (fftSize != 0)
        updateFFTSize(fftSize);
    m_fs = m_requestedFs; // TODO
    m_shOrder = shOrder;
    loadWeightsAndHandleExceptions(); // might change sh order
    allocSHAndDOA();
}


//==============================================================================
/** DOA estimation for B-Format based on the intensity vector */
void AdaptiveBinauralDecoder::estimateDOA(int fstart, int fstop, Vec2Float& doa) //const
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
void AdaptiveBinauralDecoder::frequencyProcessing(int task)
{
    /* compute sound direction */
    estimateDOA(m_startIdx[task], m_stopIdx[task], m_doa);
    
    /* evaluate spherical harmonics */
    for (int bin=m_startIdx[task]; bin<=m_stopIdx[task]; bin++)
        SHEval.at(m_shOrder)(m_doa[X][bin], m_doa[Y][bin], m_doa[Z][bin], m_sh[bin]);
    
    /* multiply weights */
    multiplyWeights(m_startIdx[task], m_stopIdx[task],
                                   m_sh, m_freqManyFFTWIn, m_freqManyFFTWOut, m_fftwDist);
}



//==============================================================================
void AdaptiveBinauralDecoder::allocSHAndDOA()
{
    /* direction accumulator for mean computation and current direction vector */
    vecresize(m_lastDoa,  NUM_CARTESIAN_AXES, m_fftSize2Total+1);
    vecresize(m_doa,      NUM_CARTESIAN_AXES, m_fftSize2Total+1);

    /* freq dependent sh vector [sh][bin] */
    m_sh.resize(m_fftSize2Total+1);
    for (int bin=0; bin<m_fftSize2Total+1; bin++)
        m_sh[bin] = new float [(int)p2(m_shOrder+1)];
}



//==============================================================================
void AdaptiveBinauralDecoder::deallocate()
{
    deallocateFFTData();
    m_doa.clear();                 m_doa.shrink_to_fit();
    m_lastDoa.clear();             m_lastDoa.shrink_to_fit();
    m_sh.clear();                  m_sh.shrink_to_fit();
    clearWeights();
}



//==============================================================================
//void AdaptiveBinauralDecoder::updateAlgorithmParams()
//{
//    updateFFTSize(m_fftSize);
//    m_fs = m_requestedFs;
//}



//==============================================================================
//void AdaptiveBinauralDecoder::restoreAlgorithmParams()
//{
//    updateFFTSize(m_fftSize);
//    m_fs = m_requestedFs;
//}


//==============================================================================
void AdaptiveBinauralDecoder::loadWeightsAndHandleExceptions()
{
    if (!m_curWeightsPath.isEmpty()) {
        try {
            loadWeights(/* output: */ m_curWeightsMaxSHOrder,
                        /* input:  */ m_curWeightsPath, m_fftSizeTotal, m_fs, m_shOrder);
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
    
//    cout << "m_weightMatMaxShOrd of loaded file: " << m_curWeightsMaxSHOrder << endl;
    if (m_shOrder > m_curWeightsMaxSHOrder) {
        m_shOrder = m_curWeightsMaxSHOrder;
        
        setJuceParam(SHOrderID, m_curWeightsMaxSHOrder, true);
    }
}



//==============================================================================
void AdaptiveBinauralDecoder::genWeights()
{
    m_genWeightsSPtr = unique_ptr<GenWeights>(new GenWeights(m_gwNfft, m_gwnbins, m_gwOrderMax, m_gwOrderMod, m_gwOrderOut, m_gwNumThreads, m_curSofa));
    const int priority = 10; // 10 is max
    m_genWeightsSPtr->launchThread(priority);
}


//==============================================================================
void AdaptiveBinauralDecoder::printMaxExTime()
{
    m_exTimeMean = m_exTimeAcc/(m_exTimeCnt+1);
    std::cout << "CB ex. time: max " << m_maxExTime <<  " mean " << m_exTimeMean << "\n";
    m_maxExTime  = 0;
    m_exTimeMean = 0;
    m_exTimeCnt  = 0;
    m_exTimeAcc  = 0;
}

