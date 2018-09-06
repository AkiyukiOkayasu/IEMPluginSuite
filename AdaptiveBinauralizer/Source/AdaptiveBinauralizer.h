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
#include "utility.h"
#include <stdexcept>


class AdaptiveBinauralizer : public STFT,
                             public ProcessWeights
{
    
public:
    
    AdaptiveBinauralizer(int numInCh, int numOutCh, int fs);
    virtual ~AdaptiveBinauralizer();
    
    int getFs() const { return m_fs; }
    void setRequestedFs(int newValue) { m_requestedFs = newValue; }
    int getRequestedFs() const { return m_requestedFs; }
    
    int getFftSize() const { return a_fftSize->get(); }
    void setRequestedFftSize(int newValue) { m_requestedFftSize = newValue; }
    int getRequestedFftSize() const { return m_requestedFftSize; }
    
    int getMinFftSize() { return m_minFftSize; }
    int getMaxFftSize() { return m_maxFftSize; }
    int getFftSizeStep() { return m_fftSizeStep; }
    
    int getShOrder() const { return a_shOrder->get(); }
    void setRequestedShOrder(int newValue) { m_requestedShOrder = newValue; }
    int getRequestedShOrder() const { return m_requestedShOrder; }
    
//    float getDoaAvgIIRTimeConst() const { return (double)getStepSize()*((double)m_fs*log(a_doaAvgIIR->get())); }
//    void setDoaAvgIIRCoeff(float newTimeConstant) { *a_doaAvgIIR = exp(-1.0/((double)m_fs/(double)getStepSize() * newTimeConstant)); }

    int getMaxShOrderToDisplay() const { return m_weightMatMaxShOrd; };
    
    String getWeightsFln() const { return m_curWeightsPath; }
    void setWeightsFln(String newValue) { m_curWeightsPath = newValue; };

    String getUserDataPath() const { return m_userDataPath; };
    void setCurSofa(String sofa) { m_curSofa = sofa; };
    File getCurSearchPath() const { return m_curSearchPath; }
    void setCurSearchPath(File newPath) { m_curSearchPath = newPath; }
    
    void loadWeightsAndHandleExceptions();
    void genWeights();
    void genWeightsThread();
    
    void printMaxExTime();

protected:
    
    void allocAfterAddAudioParams();
    void paramRestoreProcedureNoSuspend();
    void paramChangeProcedureNoSuspend();
    
    bool m_allocAfterAddAudioParamsWasCalled;
    AudioParameterInt* a_fftSize;
//    AudioParameterFloat* a_doaAvgIIR;
    AudioParameterInt* a_shOrder;
    
    int m_fs;
    int m_requestedFs;

    /* Algorithm parameters */
    const int m_defaultSHOrder;
    const int m_defaultFftSize;
    const int m_minFftSize;
    const int m_maxFftSize;
    const int m_fftSizeStep;
    // TODO: check if initialized:
    const File m_initialSearchPath;
    File m_curSearchPath;
    String m_curWeightsPath;
    String m_curSofa;
    
private:
    
    void estimateDOA(int fstart, int fstop, Vec2Float& doa);// const;
    void frequencyProcessing(int task) override;
    void updateAlgorithmParams();
    void allocAndInit();
    void deallocate();
    float p2(const float& i) const { return powf(i, 2); }
    void restoreAlgorithmParams();

    /* Properties of weight matrix generator */
    const int m_gwNfft;
    const int m_gwnbins;
    const int m_gwOrderMax;
    const int m_gwOrderMod;
    const int m_gwOrderOut;
    const int m_gwNumThreads;
    const String m_userDataPath;
    
    float m_eps;
 
    int m_requestedShOrder;
    int m_requestedFftSize;

    int m_weightMatMaxShOrd;
    
    /* DOA estimation */
    Vec2Float m_doa;            // [xyz][bin]
    Vec2Float m_lastDoa;        // [xyz][bin]

    std::vector<float*> m_sh;   // [bin][wxyz...

    ProcessWeights *m_weightsPtr;
    std::unique_ptr<GenWeights> m_genWeightsSPtr;

    /* Time Measurement */
    long m_exTimeCnt;
    long m_maxExTime;
    long m_exTimeAcc;
    long m_exTimeMean;
};
