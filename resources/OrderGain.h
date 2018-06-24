/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Daniel Rudrich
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

/*
 This processor is based on JUCE's dsp::Gain processor.
 */

#pragma once
#include "../JuceLibraryCode/JuceHeader.h"
#include "MultiChannelGain.h"

using namespace dsp;

template <typename FloatType>
class OrderGain : private MultiChannelGain<FloatType>
{
public:
    OrderGain()
    {}

    using MultiChannelGain<FloatType>::prepare;
    using MultiChannelGain<FloatType>::reset;
    using MultiChannelGain<FloatType>::process;
    using MultiChannelGain<FloatType>::setRampDurationSeconds;
    using MultiChannelGain<FloatType>::getRampDurationSeconds;

    void setGainLinear (const int order, FloatType newGain) noexcept
    {
        int ch = square (order);
        for (int i = 0; i <= 2 * order; ++i)
        {
            MultiChannelGain<FloatType>::setGainLinear(ch + i, newGain);
        }
    }

    /** Applies a new gain as a decibel value. */
    void setGainDecibels (const int order, FloatType newGainDecibels)
    {
        setGainLinear (order, Decibels::decibelsToGain<FloatType> (newGainDecibels));
    }
private:

};

