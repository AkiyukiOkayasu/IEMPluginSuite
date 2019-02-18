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
//using namespace chrono;


/* Algorithm Parameters */
const int NumThreads            = 4;   // must be even or 0
const bool DoubleWindowing      = true;
const bool Use2xZeroPadding     = false;
const int HopsPerFrame          = 2;
const int DefaultFFTSize        = 1024;
const int DefaultSHOrder        = 14;
const int MaxFFTSize            = 4096;
const int FFTSizeStep           = 512;
const int GenWeightsNFFT        = 512; // must be even
const int GenWeightsOrderMax    = 31;  // Original HRTF
const int GenWeightsOrderMod    = 22;  // Modified HRTF //TODO: too high?
const int GenWeightsOrderOut    = 20;  // Max. Order of weights
const int GenWeightsNumThreads  = 4;   // must be even or 0


//==============================================================================
AdaptiveBinauralDecoder::AdaptiveBinauralDecoder(int numInCh, int numOutCh, int fs) :
STFT(numInCh, numOutCh, NumThreads, DoubleWindowing, Use2xZeroPadding, HopsPerFrame, DefaultFFTSize),
ProcessWeights(numInCh, numOutCh),
m_defaultSHOrder(DefaultSHOrder),
m_defaultFFTSize(DefaultFFTSize),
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
m_presetHasChangedFlag(false),
m_fileToLoadAfterGenWeights(""),
m_genWeightsSucceeded(false),
m_fs(fs),
m_shOrder(DefaultSHOrder),
// Debugging:
m_exTimeCnt(0),
m_maxExTime(0),
m_exTimeAcc(0),
m_exTimeMean(0)
{
    static_assert(!(NumThreads % 2), "Must be even or zero.");
    static_assert(!(GenWeightsNumThreads % 2), "Must be even or zero.");
//    static_assert(MaxAccuracySliderValue>=GenWeightsOrderMod, "Mod. HRTF order is limited by MaxAllowedAccuracy");
    static_assert(MaxAccuracySliderValue>=GenWeightsOrderOut, "Expansion order or weights is limited by MaxAllowedAccuracy");
    static_assert(GenWeightsOrderMod>=GenWeightsOrderOut, "Output order is limited by mod. HRTF order");
    /* Audio parameters need to be added in child class! */
    
    allocSHAndDOA();
    
    const int timerCallbackMilliSeconds = 200;
    startTimer(timerCallbackMilliSeconds); // update timer every N ms
}


//==============================================================================
AdaptiveBinauralDecoder::~AdaptiveBinauralDecoder()
{
    // If allocAfterAddAudioParams() was not called by the inheriting class after adding
    // the audio parameters, deallocate() would produce an invalid memory access error.
    deallocate();
}


//==============================================================================
/** Processing in the inheriting class should be suspended during execution of
 this method.
 */
void AdaptiveBinauralDecoder::paramChangeProcedureNoSuspend(int fs, int fftSize, int shOrder)
{
    cout << "Changing parameters to new values:" << endl;
    cout << "  fs:           " << fs      << endl;
    cout << "  fftSize:      " << fftSize << endl;
    cout << "  shOrder:      " << shOrder << endl;
    cout << "  weights file: " << m_curWeightsPath << endl << endl;
    deallocate();
    m_fs = fs;
    m_shOrder = shOrder;
    updateFFTSize(fftSize); // sets m_fftSizeTotal
    int possibleMaxSHOrder = loadWeightsAndHandleExceptions(m_fftSizeTotal, shOrder); // might change sh order
    if (m_shOrder > possibleMaxSHOrder) {
        cout << "Setting SH order to max. value: " << possibleMaxSHOrder << endl;
        m_shOrder = possibleMaxSHOrder;
        setJuceParam(SHOrderID, possibleMaxSHOrder, false);
    }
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
int AdaptiveBinauralDecoder::loadWeightsAndHandleExceptions(int fftSizeTotal, int shOrder)
{
    // TODO: better set -1 or 0 and make check when allocating
    int curWeightsMaxSHOrder = -1;
    if (!m_curWeightsPath.isEmpty()) {
        try {
            loadWeights(/* output: */ curWeightsMaxSHOrder,
                        /* input:  */ m_curWeightsPath, fftSizeTotal, m_fs, shOrder);
        }
        catch (MyException& e) {
            clearWeights();
            m_curWeightsPath = "";
            e.print();
            AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "File could not be loaded.", e.get_msg());
            return MinAccuracySliderValue;
        }
        catch (exception& e) {
            clearWeights();
            m_curWeightsPath = "";
            cout << e.what() << endl;
            AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "File could not be loaded.", String(e.what()) +
                                             String("\nPlease let the developer know this error occured."));
            return MinAccuracySliderValue;
        }
        return curWeightsMaxSHOrder;
    }
    else {
        return MinAccuracySliderValue;
    }
}


//==============================================================================
void AdaptiveBinauralDecoder::resetToDefaultsAndLoad(String newFln) {
    if (newFln != m_curWeightsPath) { // only start reload if filename has changed
        cout << "AdaptiveBinauralDecoder::resetToDefaultsAndLoad(), preset: " << newFln << endl;
        m_curWeightsPath = newFln;
        
        // TODO: This if statement is a workaround because a new weights file would not be loaded
        // otherwise if the order was not changed before.
        if (getJuceParam(SHOrderID) == getSHOrder()) {
            cout << "Additional order change to trigger file re-load if order is unchanged." << endl;
            setJuceParam(SHOrderID, MinAccuracySliderValue, false);
        }
        setJuceParam(SHOrderID, m_defaultSHOrder, false); // does not always trigger loading of file with filename m_curWeightsPath
//        paramChangeProcedureNoSuspend(getFs(), getJuceParam(FFTSizeID), getJuceParam(SHOrderID)); // TODO
         m_presetHasChangedFlag = true;
    }
    else {
        cout << "AdaptiveBinauralDecoder::resetToDefaultsAndLoad(), no need to reload." << endl;
    }
}


//==============================================================================
void AdaptiveBinauralDecoder::genWeights()
{
    resetToDefaultsAndLoad(String(""));
    String outFln = m_curSofa + H5WeightsEnding;
    m_fileToLoadAfterGenWeights = outFln;
    m_genWeightsSPtr = unique_ptr<GenWeights>(new GenWeights(m_gwNfft, m_gwnbins, m_gwOrderMax, m_gwOrderMod, m_gwOrderOut, m_gwNumThreads, m_curSofa,  outFln, m_genWeightsSucceeded));
    m_genWeightsSPtr->addListener(this);
    const int priority = 8; // 10 is max
    m_genWeightsSPtr->launchThread(priority);
}

//==============================================================================
void AdaptiveBinauralDecoder::exitSignalSent()
{
//    cout << "void AdaptiveBinauralDecoder::exitSignalSent()" << endl;
}


//==============================================================================
bool AdaptiveBinauralDecoder::checkForPresetChange()
{
    if (m_presetHasChangedFlag) {
        m_presetHasChangedFlag = false;
        return true;
    }
    return false;
}


//==============================================================================
void AdaptiveBinauralDecoder::timerCallback()
{
    if (m_genWeightsSucceeded.load()) {
        cout << "AdaptiveBinauralDecoder: Weights generated with success, loading new file!" << endl;
        m_genWeightsSucceeded.store(false);
        resetToDefaultsAndLoad(m_fileToLoadAfterGenWeights);
    }
}


////==============================================================================
//void AdaptiveBinauralDecoder::printMaxExTime()
//{
//    m_exTimeMean = m_exTimeAcc/(m_exTimeCnt+1);
//    std::cout << "CB ex. time: max " << m_maxExTime <<  " mean " << m_exTimeMean << "\n";
//    m_maxExTime  = 0;
//    m_exTimeMean = 0;
//    m_exTimeCnt  = 0;
//    m_exTimeAcc  = 0;
//}

