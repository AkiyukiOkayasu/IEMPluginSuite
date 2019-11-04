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
#include "stft.h"
#include "ProcessWeights.h"
#include "GenWeights.h"
#include <stdexcept>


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


class AdaptiveBinauralDecoder : public STFT,
                                public ProcessWeights,
                                public Timer,
                                public ThreadWithProgressWindow::Listener
{
    
public:
    
    AdaptiveBinauralDecoder(int numInCh, int numOutCh, int fs);
    virtual ~AdaptiveBinauralDecoder();

    
    int getFftSizeStep() const { return FFTSizeStep; }
    int getFs() const { return m_fs; }
    int getSHOrder() const { return m_shOrder; }
    String getUserDataPath() const { return m_userDataPath; }
    String getWeightsFln() const { return m_curWeightsPath; }
    void setCurSofa(String sofa) { m_curSofa = sofa; };
    File getCurSearchPath() const { return m_curSearchPath; }
    void setCurSearchPath(File newPath) { m_curSearchPath = newPath; }
    bool checkForPresetChange();

    void genWeights();
    
    // Used to set SH order to its default value and load a new weights file
    void resetToDefaultsAndLoad(String newFln);
    
    void paramChangeProcedureNoSuspend(int fs, int fftSize, int shOrder);
    
    void exitSignalSent() override;

protected:

    int loadWeightsAndHandleExceptions(int fftSizeTotal, int shOrder);
    void genWeightsThread();
    
    // void printMaxExTime();
    
    //==============================================================================
    // This must be overridden in order to use JUCE parameter values as shown below
    virtual void setJuceParam(juce::String paramID, int newVal, bool notify) = 0;
    // {
    //     float f = m_parameters.getParameterRange(paramID).convertTo0to1(static_cast<float>(newVal));
    //     if (notify)
    //         m_parameters.getParameter(paramID)->setValueNotifyingHost(f);
    //     else
    //         m_parameters.getParameter(paramID)->setValue(f);
    // }
    
    //==============================================================================
    // This must be overridden in order to use JUCE parameter values as shown below
    virtual int getJuceParam(juce::String paramID) const = 0;
    // {
    //     return static_cast<int>(*(m_parameters.getRawParameterValue(paramID)));
    // }
    

    /* Properties of weight matrix generator */
    const int m_gwNfft;
    const int m_gwnbins;
    const int m_gwOrderMax;
    const int m_gwOrderMod;
    const int m_gwOrderOut;
    const int m_gwNumThreads;
    const String m_userDataPath;
    
    const File m_initialSearchPath;
    File m_curSearchPath;
    String m_curWeightsPath;
    String m_curSofa;
    
    const float m_eps;
    
private:
    
    void estimateDOA(int fstart, int fstop, Vec2Float& doa);// const;
    void frequencyProcessing(int task) override;
    void allocSHAndDOA();
    void deallocate();
    float p2(const float& i) const { return powf(i, 2); }
    void timerCallback() override;
    
    bool m_presetHasChangedFlag;
    String m_fileToLoadAfterGenWeights;
    std::atomic_bool m_genWeightsSucceeded;

    int m_fs;
    int m_shOrder;

    /* DOA estimation */
    Vec2Float m_doa;            // [xyz][bin]
    Vec2Float m_lastDoa;        // [xyz][bin]
    std::vector<float*> m_sh;   // [bin][wxyz...

    std::unique_ptr<GenWeights> m_genWeightsSPtr;
};
