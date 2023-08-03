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

#pragma once

#include "../../resources/customComponents/FilterVisualizer.h"
#include "../../resources/customComponents/PositionPlane.h"
#include "../../resources/customComponents/ReverseSlider.h"
#include "../../resources/customComponents/SimpleLabel.h"
#include "../../resources/customComponents/TitleBar.h"
#include "../../resources/lookAndFeel/IEM_LaF.h"
#include "../JuceLibraryCode/JuceHeader.h"
#include "PluginProcessor.h"
#include "ReflectionsVisualizer.h"

typedef ReverseSlider::SliderAttachment SliderAttachment;
typedef juce::AudioProcessorValueTreeState::ComboBoxAttachment ComboBoxAttachment;
typedef juce::AudioProcessorValueTreeState::ButtonAttachment ButtonAttachment;

//==============================================================================
/**
*/
class HRIRConvolverAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer,
                                          private juce::Slider::Listener,
                                          private juce::Button::Listener
{
public:
    HRIRConvolverAudioProcessorEditor (HRIRConvolverAudioProcessor&,
                                       juce::AudioProcessorValueTreeState&);
    ~HRIRConvolverAudioProcessorEditor();

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

    //==============================================================================
    void sliderValueChanged (juce::Slider* slider) override;

    //==============================================================================
    void buttonClicked (juce::Button* button) override {};
    void buttonStateChanged (juce::Button* button) override;

private:
    //==============================================================================
    const int plugin_width = 700;
    const int plugin_height = 600;

    LaF globalLaF;
    TitleBar<DirectivityIOWidget, BinauralIOWidget> title;
    OSCFooter footer;

    void timerCallback() override;

    HRIRConvolverAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& valueTreeState;

    TripleLabel lbRoomDim;

    juce::ComboBox cbSyncChannel;
    SimpleLabel lbSyncChannel;
    juce::ToggleButton tbSyncRoomSize, tbSyncListener, tbSyncListenerOrientation;
    std::unique_ptr<ComboBoxAttachment> cbSyncChannelAttachment;
    std::unique_ptr<ButtonAttachment> tbSyncRoomSizeAttachment, tbSyncListenerAttachment,
        tbSyncListenerOrientationAttachment;

    juce::GroupComponent gcRoomDimensions, gcSourcePosition, gcListenerPosition,
        gcListenerOrientation;
    juce::GroupComponent gcSync;

    SimpleLabel lbRoomX, lbRoomY, lbRoomZ;
    SimpleLabel lbListenerX, lbListenerY, lbListenerZ;
    SimpleLabel lbListenerYaw, lbListenerPitch, lbListenerRoll;
    SimpleLabel lbSourceX, lbSourceY, lbSourceZ;

    ReverseSlider slSourceX, slSourceY, slSourceZ;
    ReverseSlider slListenerX, slListenerY, slListenerZ;
    ReverseSlider slListenerYaw, slListenerPitch, slListenerRoll;
    ReverseSlider slRoomX, slRoomY, slRoomZ;

    std::unique_ptr<SliderAttachment> slSourceXAttachment, slSourceYAttachment, slSourceZAttachment;
    std::unique_ptr<SliderAttachment> slListenerXAttachment, slListenerYAttachment,
        slListenerZAttachment;
    std::unique_ptr<SliderAttachment> slListenerYawAttachment, slListenerPitchAttachment,
        slListenerRollAttachment;
    std::unique_ptr<SliderAttachment> slRoomXAttachment, slRoomYAttachment, slRoomZAttachment;

    std::unique_ptr<ComboBoxAttachment> cbNormalizationAttachement;
    std::unique_ptr<ComboBoxAttachment> cbOrderAttachement;
    std::unique_ptr<ComboBoxAttachment> cbDirectivityOrderAttachment;
    std::unique_ptr<ComboBoxAttachment> cbDirectivityNormalizationAttachment;

    juce::ComboBox cbRotationSequence;
    std::unique_ptr<ComboBoxAttachment> cbRotationSequenceAttachment;

    PositionPlane xyPlane, zyPlane;
    PositionPlane::ParameterElement sourceElement, listenerElement;

    juce::OpenGLContext mOpenGlContext;

    juce::TooltipWindow toolTipWin;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HRIRConvolverAudioProcessorEditor)
};
