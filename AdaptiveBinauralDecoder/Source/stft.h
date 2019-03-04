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
 
 Part of the source code in this file is based on an STFT implementation
 by Stephan M. Bernsee which was published as part of [1] under the
 following license:
 
 COPYRIGHT 1999-2009 Stephan M. Bernsee <smb [AT] dspdimension [DOT] com>
 
 The Wide Open License (WOL)
 
 Permission to use, copy, modify, distribute and sell this software and its
 documentation for any purpose is hereby granted without fee, provided that
 the above copyright notice and this license appear in all source copies.
 THIS SOFTWARE IS PROVIDED "AS IS" WITHOUT EXPRESS OR IMPLIED WARRANTY OF
 ANY KIND. See http://www.dspguru.com/wol.htm for more information.
 
 [1] http://downloads.dspdimension.com/smbPitchShift.cpp
 ==============================================================================
 */

#pragma once


#include "Common.h"
#include <fftw3.h>

#define MOD(a,b) ((((a)%(b))+(b))%(b))


struct LambdaJobWrapper  : public ThreadPoolJob
{
    LambdaJobWrapper (std::function<void()> j) : ThreadPoolJob ("lambda"), job (j) {}
    JobStatus runJob() override      { job(); return ThreadPoolJob::jobHasFinished; }
    
    std::function<void()> job;
};

class STFT
{
public:
    
    //==============================================================================
    STFT(int numInCh, int numOutCh, int numThreads, bool doubleWindowing, bool use2xZeroPadding, int hopFactor, int defaultFFTSize) :
    m_numInCh(numInCh),
    m_numOutCh(numOutCh),
    m_numThreads(numThreads),  /* if > 0: number of frequency partitions to process in parallel */
    m_use2xZeroPadding(use2xZeroPadding),
    m_useDoubleWindowing(doubleWindowing),
    m_fftHopFactor(hopFactor), // = 1/Hopsize, must be even (or 1)
    m_fftSize(defaultFFTSize),
    m_fftSize2(defaultFFTSize/2),
    m_partitionedProcessingThreads (numThreads),
    m_isAllocated(false)
    {
        // checks for new implementation
        jassert(use2xZeroPadding);
        jassert(!doubleWindowing);
        
        /* Threadpool */
        updateFFTSize(m_fftSize);
        
        for (int task = 0; task < m_numThreads; ++task)
            jjobs[task] =  new LambdaJobWrapper ([this, task] {this->frequencyProcessingWrapper (task);});
        
        wait.signal();
        m_partitionedProcessingThreads.setThreadPriorities (9);
    };
    
    
    //==============================================================================
    virtual ~STFT()
    {
    };
    
    
    //==============================================================================
    int getFFTSize() const { return m_fftSize; };
    
    
    //==============================================================================
    int getStepSize() const { return m_stepSize; };
    
    
protected:
    
    
    //==============================================================================
    /** This must be overridden in order to implement frequency-domain processing */
    virtual void frequencyProcessing(int task) = 0;
    
    
    //==============================================================================
    void frequencyProcessingWrapper (int task)
    {
        frequencyProcessing (task);
        //waits[task]->signal();
    }
    
    
    //==============================================================================
    void process(AudioSampleBuffer &buffer)
    {
        for(int ch = 0; ch<m_numInCh; ch++)
            m_channelData[ch] = buffer.getWritePointer(ch);
        
        // if (m_anaBufWriteIdx == false)
        //     m_anaBufWriteIdx = m_inFIFOLatency;
        
        // if (m_synthBufReadIdx == false)
        //     m_synthBufReadIdx = m_inFIFOLatency;
        
        /* main processing loop - iterate through samples of the current input buffer */
        for (int inSmpl = 0; inSmpl < buffer.getNumSamples(); inSmpl++)
        {
            /* Add a new sample to the input FIFO of the respective channel... */
            for (int ch = 0; ch < m_numInCh; ++ch)
                m_anaBuf[ch][m_anaBufWriteIdx] = m_channelData[ch][inSmpl];
            
            /* ...and replace it by a sample from the output FIFO */
            for (int ch = 0; ch < m_numOutCh; ++ch) {
                m_channelData[ch][inSmpl] = m_synthBuf[ch][m_synthBufReadIdx];
                m_synthBuf[ch][m_synthBufReadIdx] = 0;
            }
            
            
            //            m_anaBufWriteIdx++; // increment input FIFO index
            
            
            
            m_anaBufWriteIdx  = ++m_anaBufWriteIdx % m_fftSize;
            m_synthBufReadIdx = ++m_synthBufReadIdx % m_fftSizeTotal;
            
            
            
            /* start processing if a new block of samples is ready */
            // if (m_anaBufWriteIdx >= m_fftSize)
            if ((m_anaBufWriteIdx % m_stepSize) == 0)
            {
                // m_anaBufWriteIdx = m_inFIFOLatency;
                /* prepare fftw input data */
                for (int ch = 0; ch < m_numInCh; ++ch) {
                    for (int k = 0; k < m_fftSize; k++)  // windowing
                        m_timeManyFFTWIn[m_pad+ch*m_fftwDist+k] = m_anaBuf[ch][MOD((k+m_anaBufWriteIdx), m_fftSize)] * m_fft_win[k];
//                    m_timeManyFFTWIn[m_pad+ch*m_fftwDist+k] = m_anaBuf[ch][MOD((k+m_anaBufWriteIdx), m_fftSize)] * m_fft_win[k];
                }
                /* forward transform */
                fftwf_execute(m_fftwPlanForwardMany);
                
                /* frequency domain processing */
                if (m_numThreads > 0)
                {
                    wait.wait();
                    
                    for (int i = 0; i < m_numThreads; ++i)
                        m_partitionedProcessingThreads.addJob (jjobs[i], false);
                    
                    for (int i = 0; i < m_numThreads; ++i)
                        m_partitionedProcessingThreads.waitForJobToFinish (jjobs[i], 100);
                    
                    wait.signal();
                }
                else {
                    int task = 0;
                    frequencyProcessing(task);
                }
                
                /* backward transform */
                fftwf_execute(m_fftwPlanBackwardMany);
                
                

                
                /* do windowing and add to output accumulator */
                for (int ch = 0; ch < m_numOutCh; ++ch){
                    for(int k=0; k < m_fftSizeTotal; k++)
                        // TODO Offset
                        m_synthBuf[ch][MOD(k+m_synthBufReadIdx, m_fftSizeTotal)] += m_timeManyFFTWOut[ch*m_fftwDist+k]
                        / (m_fftSize*m_fftHopFactor);
                }

            }
        }
    }
    
    
    
   
    
    
    
    //==============================================================================
    void updateFFTSize(int newFFTSize)
    {
        m_fftSize = newFFTSize;
        m_fftSize2 = newFFTSize/2;
        m_stepSize = newFFTSize/(m_fftHopFactor);
        m_inFIFOLatency = newFFTSize-m_stepSize;
        m_fftSizeTotal = m_use2xZeroPadding ? newFFTSize*2 : newFFTSize;
        m_fftSize2Total = m_use2xZeroPadding ? m_fftSize2*2 : m_fftSize2;
        m_pad = m_use2xZeroPadding ? m_fftSize2 : 0;
        
        //doaavg     int dirAvgLen = a_doaAvg->get();
        int fftSize = m_fftSize;
        // int fftSize2 = m_fftSize2;
        int fftSizeTotal = m_fftSizeTotal;
        int fftSize2Total = m_fftSize2Total;
        
        /* vector containing write pointers of current block */
        m_channelData.resize(std::max(m_numInCh,m_numOutCh));
        
        /* fftw arrays */
        m_timeManyFFTWIn      =         (float *) fftwf_malloc(        sizeof(float) * fftSizeTotal * m_numInCh  );
        m_timeManyFFTWOut     =         (float *) fftwf_malloc(        sizeof(float) * fftSizeTotal * m_numOutCh );
        m_freqManyFFTWIn      = (fftwf_complex *) fftwf_malloc(sizeof(fftwf_complex) * fftSizeTotal * m_numInCh  );
        m_freqManyFFTWOut     = (fftwf_complex *) fftwf_malloc(sizeof(fftwf_complex) * fftSizeTotal * m_numOutCh );
        
        /* initialize fftw arrays (because of zero padding) */
        for(int i=0; i < fftSizeTotal*m_numInCh; i++)
            m_timeManyFFTWIn[i] = 0;
        for(int i=0; i < fftSizeTotal*m_numOutCh; i++)
            m_timeManyFFTWOut[i] = 0;
        for(int i=0; i < fftSizeTotal * m_numInCh; i++) {
            m_freqManyFFTWIn[i][Real] = 0;
            m_freqManyFFTWIn[i][Imag] = 0;
        }
        for(int i=0; i < fftSizeTotal * m_numOutCh; i++) {
            m_freqManyFFTWOut[i][Real] = 0;
            m_freqManyFFTWOut[i][Imag] = 0;
        }
        
        
        /* fftw plans */
        int rank = 1;                           // 1D FFT
        int fftwN[] = {fftSizeTotal};           // Dim of input matrix (1D array with length of fft size)
        m_fftwDist = fftSizeTotal;              // distance in memory (same for input and output)
        int istride = 1, ostride = 1;           // array is contiguous in memory
        int *inembed = fftwN, *onembed = fftwN; // whatever
        m_fftwPlanForwardMany = fftwf_plan_many_dft_r2c(rank, fftwN, m_numInCh,
                                                        m_timeManyFFTWIn, inembed, istride, m_fftwDist,
                                                        m_freqManyFFTWIn, onembed, ostride, m_fftwDist,
                                                        FFTW_ESTIMATE);
        m_fftwPlanBackwardMany = fftwf_plan_many_dft_c2r(rank, fftwN, m_numOutCh,
                                                         m_freqManyFFTWOut, inembed, istride, m_fftwDist,
                                                         m_timeManyFFTWOut, onembed, ostride, m_fftwDist,
                                                         FFTW_ESTIMATE);
        
        
        /* offsets for W,X,Y,Z channels (ACN channel ordering W,Y,Z,X) */
        m_WDist = 0 * m_fftwDist;
        m_YDist = 1 * m_fftwDist;
        m_ZDist = 2 * m_fftwDist;
        m_XDist = 3 * m_fftwDist;
        
        /* multichannel OLA buffering */
        vecresize(m_anaBuf,      m_numInCh,    fftSize);
        vecresize(m_synthBuf,     m_numOutCh,   2*fftSize);
        vecresize(m_outputAccum, m_numOutCh, 2*fftSize);
        
        vecresize(m_fft_win, fftSize);
        vecresize(m_ifft_win, fftSize);
        
        if(m_useDoubleWindowing) {
            for (int i=0; i<fftSize; i++) {
                m_fft_win[i]  = sqrtf(.5*(1-cos(2.*M_PI*i / (fftSize-1.)))); // sqrt(hann)
                m_ifft_win[i] = m_fft_win[i];
            }
        }
        else {
            for (int i=0; i<fftSize; i++) {
                m_fft_win[i]  = .5*(1-cos(2.*M_PI*i / (fftSize-1.))); // hann
                m_ifft_win[i] = 1.;                                   // no double windowing!
            }
        }
        
        m_anaBufWriteIdx = 0; // initialize output FIFO index
        m_synthBufReadIdx = 0;
        
        
        
        /* if number of threads is 0, we still need one partition to process: */
        int numPartitions = (m_numThreads == 0) ? 1 : m_numThreads;
        
        m_startIdx.resize(numPartitions);
        m_stopIdx.resize(numPartitions);
        int len = fftSize2Total/numPartitions;
        for (int i=0; i<numPartitions; i++) {
            m_startIdx[i] = i*len;
            m_stopIdx[i] = (i != numPartitions-1) ? (i+1)*len-1 : (i+1)*len;
        }
        m_isAllocated = true;
    }
    
    
    //==============================================================================
    void deallocateFFTData()
    {
        if (m_isAllocated) {
            fftwf_destroy_plan(m_fftwPlanForwardMany);
            fftwf_destroy_plan(m_fftwPlanBackwardMany);
            fftwf_free(m_timeManyFFTWIn);
            fftwf_free(m_timeManyFFTWOut);
            fftwf_free(m_freqManyFFTWIn);
            fftwf_free(m_freqManyFFTWOut);
            
            m_anaBuf.clear();              m_anaBuf.shrink_to_fit();
            m_synthBuf.clear();             m_synthBuf.shrink_to_fit();
            m_outputAccum.clear();         m_outputAccum.shrink_to_fit();
            m_fft_win.clear();             m_fft_win.shrink_to_fit();
            m_ifft_win.clear();            m_ifft_win.shrink_to_fit();
            
            m_isAllocated = false;
        }
    }
    
    
    //==============================================================================
    // Protected member variables
    // TODO: Some of these should probably be private? Also, some need to be initialized
    // in STFT(). Implement getters?
    std::vector<float*> m_channelData;
    fftwf_complex* m_freqManyFFTWIn;
    fftwf_complex* m_freqManyFFTWOut;
    /* fft of input and output buffers */
    int m_fftwDist;
    int m_WDist, m_XDist, m_YDist, m_ZDist; // start indices of succeeding channenels in  fft array
    Vec1Int m_startIdx;
    Vec1Int m_stopIdx;
    int m_fftSizeTotal;
    int m_fftSize2Total;
    
    
private:
    //
    ////==============================================================================
    //void prepareInput()
    //{
    //
    //}
    //
    //
    ////==============================================================================
    //void moveInputFIFO()
    //{
    //
    //}
    //
    //
    ////==============================================================================
    //void transformAndProcess()
    //{
    //
    //}
    //
    //
    ////==============================================================================
    //void accumulateOutput()
    //{
    //
    //}
    //
    //
    ////==============================================================================
    //void getOutput()
    //{
    //
    //}
    
    
    //==============================================================================
    // Private member variables
    const int m_numInCh;
    const int m_numOutCh;
    const int m_numThreads;
    const bool m_use2xZeroPadding;
    const bool m_useDoubleWindowing;
    
    int m_anaBufWriteIdx;
    int m_synthBufReadIdx;
    int m_init;
    int m_stepSize;
    int m_inFIFOLatency;
    const int m_fftHopFactor;
    
    int m_fftSize;
    int m_fftSize2;
    int m_pad;
    
    
    Vec2Float m_anaBuf;
    Vec2Float m_synthBuf;
    Vec2Float m_outputAccum;
    Vec1Float m_fft_win;
    Vec1Float m_ifft_win;
    
    fftwf_plan m_fftwPlanForwardMany;
    fftwf_plan m_fftwPlanBackwardMany;
    
    float* m_timeManyFFTWIn; // TODO: use buffer write pointer instead of copying...?
    float* m_timeManyFFTWOut;
    
    /* Threading */
    ThreadPool m_partitionedProcessingThreads;
    //    ScopedPointer<ThreadPool> m_partitionedProcessingThreads;
    
    bool m_isAllocated;
    OwnedArray<LambdaJobWrapper> jobs;
    LambdaJobWrapper* jjobs[4];
    WaitableEvent wait;
};

