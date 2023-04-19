/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Daniel Rudrich
 Copyright (c) 2017 - Institute of Electronic Music and Acoustics (IEM)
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

#include "../JuceLibraryCode/JuceHeader.h"

void SHEvalN (const float fX, const float fY, const float fZ, float* SHcoeffs, const int order);

#ifndef M_2_SQRTPI
    #define M_2_SQRTPI 1.12837916709551257389615890312154517
#endif

#ifndef sqrt4PI
    #define sqrt4PI 3.544907701811032
#endif

// encoding and decoding with same direction and order yields the same encoded signal
// normalization is done at the decoding stage
constexpr float decodeCorrection (const int N)
{
    return sqrt4PI / (N + 1) / (N + 1);
}

inline void SHEval (const int N,
                    const float fX,
                    const float fY,
                    const float fZ,
                    float* SHcoeffs,
                    const bool doEncode = true)
{
    SHEvalN (fX, fY, fZ, SHcoeffs, N);
    juce::FloatVectorOperations::multiply (SHcoeffs,
                                           doEncode ? sqrt4PI : decodeCorrection (N),
                                           (N + 1) * (N + 1));
}

inline void SHEval (const int N,
                    const juce::Vector3D<float> position,
                    float* pSH,
                    const bool doEncode = true)
{
    SHEval (N, position.x, position.y, position.z, pSH, doEncode);
}
