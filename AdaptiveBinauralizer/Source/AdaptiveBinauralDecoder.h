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




class AdaptiveBinauralDecoder : public STFT,
                                public ProcessWeights
{
    
public:
    
    AdaptiveBinauralDecoder(int numInCh, int numOutCh, int fs);
    virtual ~AdaptiveBinauralDecoder();

    int getFftSize() const { return m_fftSize; }
    int getFftSizeStep() const { return m_fftSizeStep; }
    int getFs() const { return m_fs; }

    int getSHOrder() const { return m_shOrder; }
    int getCurWeightsMaxSHOrder() const { return m_curWeightsMaxSHOrder; }
    
    String getUserDataPath() const { return m_userDataPath; }
    String getWeightsFln() const { return m_curWeightsPath; }
    void setWeightsFln(String newValue) { m_curWeightsPath = newValue; }
    void setCurSofa(String sofa) { m_curSofa = sofa; };
    File getCurSearchPath() const { return m_curSearchPath; }
    void setCurSearchPath(File newPath) { m_curSearchPath = newPath; }

    void genWeights();
    
    void paramChangeProcedureNoSuspend(int fftSize, int shOrder);

protected:
    
    
    void setRequestedFs(int newValue) { m_requestedFs = newValue; }
    int getRequestedFs() const { return m_requestedFs; }
    
//    void setSHOrder(int newValue) { m_shOrder = newValue; }
//    void setFFTSize(int newValue) { m_fftSize = newValue; }

    void loadWeightsAndHandleExceptions();
    void genWeightsThread();
    
    void printMaxExTime();
    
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
//    virtual int getJuceParam(juce::String paramID) const = 0;
    // {
    //     return static_cast<int>(*(m_parameters.getRawParameterValue(paramID)));
    // }

//    void allocAfterAddAudioParams(int fftSize);
//    void paramRestoreProcedureNoSuspend();
    

    /* Algorithm parameters */
    const int m_defaultSHOrder;
    const int m_defaultFftSize;
    const int m_minFftSize;
    const int m_maxFftSize;
    const int m_fftSizeStep;
    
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
//    void updateAlgorithmParams();
    void allocSHAndDOA();
    void deallocate();
    float p2(const float& i) const { return powf(i, 2); }
    
    bool m_allocAfterAddAudioParamsWasCalled;

    int m_fs;
    int m_requestedFs;
    int m_curWeightsMaxSHOrder;
    int m_shOrder;
    int m_fftSize;

    /* DOA estimation */
    Vec2Float m_doa;            // [xyz][bin]
    Vec2Float m_lastDoa;        // [xyz][bin]
    std::vector<float*> m_sh;   // [bin][wxyz...

    std::unique_ptr<GenWeights> m_genWeightsSPtr;

    /* Time Measurement for debugging */
    long m_exTimeCnt;
    long m_maxExTime;
    long m_exTimeAcc;
    long m_exTimeMean;
};
