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





//class ParamSetBase
//{
//public:
//    
//    ParamSetBase(std::string ID, std::string name) :
//    m_ID(ID),
//    m_name(name),
//    m_ptr(nullptr)
//    {}
//    
//    std::string getID() const { return m_ID; }
//    std::string getName() const { return m_name; }
//    float* getPtr() const { return m_ptr; }
//    void setPtr(float* ptr) { m_ptr = ptr; }
//    
//protected:
//    float* m_ptr;
//    
//private:
//    std::string m_ID;
//    std::string m_name;
//};
//
//
//class ParamSetBool : public ParamSetBase
//{
//public:
//    ParamSetBool(std::string ID, std::string name, float thresh, std::string lower, std::string upper) :
//    ParamSetBase(ID, name),
//    m_thresh(thresh),
//    m_lower(lower),
//    m_upper(upper),
//    m_normRange(0.0f, 1.0f, 1.0f),
//    m_default(1.0f)
//    {}
//    
//    bool isTrue() const { return (*m_ptr >= m_thresh) ? true : false; }
//    std::string getStr() const { return (*m_ptr >= m_thresh) ? getTrue() : getFalse(); }
//    float getThresh() { return m_thresh; }
//    std::string getFalse() const { return m_lower; }
//    std::string getTrue() const { return m_upper; }
//    NormalisableRange<float> getNormRange() const { return m_normRange; }
//    
//
//private:
//    NormalisableRange<float> m_normRange;
//    const float m_default;
//    float m_thresh;
//    std::string m_lower;
//    std::string m_upper;
//    
//    
//};


//class ParamSetInt : public ParamSetBase
//{
//public:
//    ParamSetInt(std::string ID, std::string name, int min, int max, int def, int step) :
//    ParamSetBase(ID, name),
//    m_normRange(0.0f, 1.0f, 1.0f),
//    m_min(min),
//    m_max(max),
//    m_default(def)
//    {}
//    
//    NormalisableRange<float> getNormRange() const { return m_normRange; }
//    int getMin() const { return m_min; }
//    int getMax() const { return m_max; }
//    int getDefault() const { return m_default; }
//    
//    
//private:
//    NormalisableRange<float> m_normRange;
//    const int m_min;
//    const int m_max;
//    const int m_default;
//    
//    
//};









class AdaptiveBinauralizer : public STFT,
                             public ProcessWeights
{
    
public:
    
    AdaptiveBinauralizer(int numInCh, int numOutCh, int fs);
    virtual ~AdaptiveBinauralizer();
    
    int getFs() const { return m_fs; }
    void setRequestedFs(int newValue) { m_requestedFs = newValue; }
    int getRequestedFs() const { return m_requestedFs; }
    
    int getFftSize() const { return getJuceParam(FFTSizeID); }
    
    void setRequestedFftSize(int newValue) { m_requestedFftSize = newValue; }
    int getRequestedFftSize() const { return m_requestedFftSize; }
    
    int getMinFftSize() const { return m_minFftSize; }
    int getMaxFftSize() const { return m_maxFftSize; }
    int getFftSizeStep() const { return m_fftSizeStep; }
    int getDefaultFftSize() const { return m_defaultFftSize; }
    
    int getShOrder() const { return getJuceParam(SHOrderID); }
    void setRequestedShOrder(int newValue) { m_requestedShOrder = newValue; }
    int getRequestedShOrder() const { return m_requestedShOrder; }
    int getDefaultShOrder() const {return m_defaultSHOrder; }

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
    
    //==============================================================================
    // This must be overridden in order to use JUCE parameter values using the following code:
    // float f = m_parameters.getParameterRange(paramID).convertTo0to1(static_cast<float>(newVal));
    // m_parameters.getParameter(paramID)->setValue(f);
    virtual void setJuceParam(juce::String paramID, int newVal) = 0;

    //==============================================================================
    // This must be overridden in order to use JUCE parameter values using the following code:
    // return static_cast<int>(*(m_parameters.getRawParameterValue(paramID)));
    virtual int getJuceParam(juce::String paramID) const = 0;
    
    void allocAfterAddAudioParams();
    void paramRestoreProcedureNoSuspend();
    void paramChangeProcedureNoSuspend();
    
    bool m_allocAfterAddAudioParamsWasCalled;
    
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

    std::unique_ptr<GenWeights> m_genWeightsSPtr;

    /* Time Measurement */
    long m_exTimeCnt;
    long m_maxExTime;
    long m_exTimeAcc;
    long m_exTimeMean;
};
