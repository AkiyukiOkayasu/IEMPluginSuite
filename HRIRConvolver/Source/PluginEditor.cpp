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

#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================
HRIRConvolverAudioProcessorEditor::HRIRConvolverAudioProcessorEditor (
    HRIRConvolverAudioProcessor& p,
    juce::AudioProcessorValueTreeState& vts) :
    juce::AudioProcessorEditor (&p),
    footer (p.getOSCParameterInterface()),
    processor (p),
    valueTreeState (vts),
    sourceElement (*valueTreeState.getParameter ("sourceX"),
                   valueTreeState.getParameterRange ("sourceX"),
                   *valueTreeState.getParameter ("sourceY"),
                   valueTreeState.getParameterRange ("sourceY"),
                   *valueTreeState.getParameter ("sourceZ"),
                   valueTreeState.getParameterRange ("sourceZ")),
    listenerElement (*valueTreeState.getParameter ("listenerX"),
                     valueTreeState.getParameterRange ("listenerX"),
                     *valueTreeState.getParameter ("listenerY"),
                     valueTreeState.getParameterRange ("listenerY"),
                     *valueTreeState.getParameter ("listenerZ"),
                     valueTreeState.getParameterRange ("listenerZ"))

{
    setSize (plugin_width, plugin_height);
    setLookAndFeel (&globalLaF);

    toolTipWin.setLookAndFeel (&globalLaF);
    toolTipWin.setMillisecondsBeforeTipAppears (500);
    toolTipWin.setOpaque (false);

    addAndMakeVisible (&title);
    title.setTitle (juce::String ("HRIR"), juce::String ("Convolver"));
    title.setFont (globalLaF.robotoBold, globalLaF.robotoLight);

    cbDirectivityOrderAttachment.reset (
        new ComboBoxAttachment (valueTreeState,
                                "directivityOrderSetting",
                                *title.getInputWidgetPtr()->getOrderCbPointer()));
    cbDirectivityNormalizationAttachment.reset (
        new ComboBoxAttachment (valueTreeState,
                                "inputIsSN3D",
                                *title.getInputWidgetPtr()->getNormCbPointer()));
    addAndMakeVisible (&footer);

    addAndMakeVisible (&gcRoomDimensions);
    gcRoomDimensions.setText ("Room Dimensions");
    gcRoomDimensions.setTextLabelPosition (juce::Justification::left);
    gcRoomDimensions.setColour (juce::GroupComponent::outlineColourId, globalLaF.ClSeperator);
    gcRoomDimensions.setColour (juce::GroupComponent::textColourId, juce::Colours::white);

    addAndMakeVisible (&gcListenerPosition);
    gcListenerPosition.setText ("Listener Position");
    gcListenerPosition.setTextLabelPosition (juce::Justification::left);
    gcListenerPosition.setColour (juce::GroupComponent::outlineColourId, globalLaF.ClSeperator);
    gcListenerPosition.setColour (juce::GroupComponent::textColourId, juce::Colours::white);

    addAndMakeVisible (&gcListenerOrientation);
    gcListenerOrientation.setText ("Listener Orientation");
    gcListenerOrientation.setTextLabelPosition (juce::Justification::left);
    gcListenerOrientation.setColour (juce::GroupComponent::outlineColourId, globalLaF.ClSeperator);
    gcListenerOrientation.setColour (juce::GroupComponent::textColourId, juce::Colours::white);

    addAndMakeVisible (&gcSourcePosition);
    gcSourcePosition.setText ("Source Position");
    gcSourcePosition.setTextLabelPosition (juce::Justification::left);
    gcSourcePosition.setColour (juce::GroupComponent::outlineColourId, globalLaF.ClSeperator);
    gcSourcePosition.setColour (juce::GroupComponent::textColourId, juce::Colours::white);

    addAndMakeVisible (&gcSync);
    gcSync.setText ("Synchronize Settings");
    gcSync.setTextLabelPosition (juce::Justification::left);
    gcSync.setColour (juce::GroupComponent::outlineColourId, globalLaF.ClSeperator);
    gcSync.setColour (juce::GroupComponent::textColourId, juce::Colours::white);

    addAndMakeVisible (&lbRoomX);
    lbRoomX.setText ("Depth");
    addAndMakeVisible (&lbRoomY);
    lbRoomY.setText ("Width");
    addAndMakeVisible (&lbRoomZ);
    lbRoomZ.setText ("Height");

    addAndMakeVisible (&lbListenerX);
    lbListenerX.setText ("x");
    addAndMakeVisible (&lbListenerY);
    lbListenerY.setText ("y");
    addAndMakeVisible (&lbListenerZ);
    lbListenerZ.setText ("z");

    addAndMakeVisible (&lbListenerYaw);
    lbListenerYaw.setText ("Yaw");
    addAndMakeVisible (&lbListenerPitch);
    lbListenerPitch.setText ("Pitch");
    addAndMakeVisible (&lbListenerRoll);
    lbListenerRoll.setText ("Roll");

    addAndMakeVisible (cbRotationSequence);
    cbRotationSequence.setTooltip ("Sequence of intrinsic rotations");
    cbRotationSequence.addSectionHeading ("Rotation sequence");
    cbRotationSequence.addItem ("Yaw -> Pitch -> Roll", 1);
    cbRotationSequence.addItem ("Roll -> Pitch -> Yaw", 2);
    cbRotationSequence.setJustificationType (juce::Justification::centred);
    cbRotationSequenceAttachment.reset (
        new ComboBoxAttachment (valueTreeState, "rotationSequence", cbRotationSequence));

    addAndMakeVisible (&lbSourceX);
    lbSourceX.setText ("x");
    addAndMakeVisible (&lbSourceY);
    lbSourceY.setText ("y");
    addAndMakeVisible (&lbSourceZ);
    lbSourceZ.setText ("z");

    addAndMakeVisible (&slRoomX);
    slRoomXAttachment.reset (new SliderAttachment (valueTreeState, "roomX", slRoomX));
    slRoomX.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slRoomX.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slRoomX.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[0]);
    slRoomX.setTextValueSuffix (" m");
    slRoomX.setTooltip ("room size x");
    slRoomX.addListener (this);

    addAndMakeVisible (&slRoomY);
    slRoomYAttachment.reset (new SliderAttachment (valueTreeState, "roomY", slRoomY));
    slRoomY.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slRoomY.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slRoomY.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[0]);
    slRoomY.setTextValueSuffix (" m");
    slRoomY.setTooltip ("room size y");
    slRoomY.addListener (this);

    addAndMakeVisible (&slRoomZ);
    slRoomZAttachment.reset (new SliderAttachment (valueTreeState, "roomZ", slRoomZ));
    slRoomZ.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slRoomZ.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slRoomZ.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[0]);
    slRoomZ.setTextValueSuffix (" m");
    slRoomZ.setTooltip ("room size z");
    slRoomZ.addListener (this);

    addAndMakeVisible (&xyPlane);
    xyPlane.addElement (&sourceElement);
    xyPlane.addElement (&listenerElement);
    xyPlane.useAutoScale (false);

    addAndMakeVisible (&zyPlane);
    zyPlane.setPlane (PositionPlane::Planes::zy);
    zyPlane.addElement (&sourceElement);
    zyPlane.addElement (&listenerElement);
    zyPlane.useAutoScale (false);

    addAndMakeVisible (&slSourceX);
    slSourceXAttachment.reset (new SliderAttachment (valueTreeState, "sourceX", slSourceX));
    slSourceX.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slSourceX.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slSourceX.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[2]);
    slSourceX.setTextValueSuffix (" m");
    slSourceX.setTooltip ("source position x");
    slSourceX.addListener (this);

    addAndMakeVisible (&slSourceY);
    slSourceYAttachment.reset (new SliderAttachment (valueTreeState, "sourceY", slSourceY));
    slSourceY.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slSourceY.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slSourceY.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[2]);
    slSourceY.setTextValueSuffix (" m");
    slSourceY.setTooltip ("source position y");
    slSourceY.addListener (this);

    addAndMakeVisible (&slSourceZ);
    slSourceZAttachment.reset (new SliderAttachment (valueTreeState, "sourceZ", slSourceZ));
    slSourceZ.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slSourceZ.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slSourceZ.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[2]);
    slSourceZ.setTextValueSuffix (" m");
    slSourceZ.setTooltip ("source position z");
    slSourceZ.addListener (this);

    addAndMakeVisible (&slListenerX);
    slListenerXAttachment.reset (new SliderAttachment (valueTreeState, "listenerX", slListenerX));
    slListenerX.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slListenerX.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slListenerX.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[1]);
    slListenerX.setRotaryParameters (juce::MathConstants<float>::pi,
                                     3 * juce::MathConstants<float>::pi,
                                     false);
    slListenerX.setTextValueSuffix (" m");
    slListenerX.setTooltip ("listener position x");
    slListenerX.addListener (this);

    addAndMakeVisible (&slListenerY);
    slListenerYAttachment.reset (new SliderAttachment (valueTreeState, "listenerY", slListenerY));
    slListenerY.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slListenerY.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slListenerY.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[1]);
    slListenerY.setTextValueSuffix (" m");
    slListenerY.setTooltip ("listener position y");
    slListenerY.addListener (this);

    addAndMakeVisible (&slListenerZ);
    slListenerZAttachment.reset (new SliderAttachment (valueTreeState, "listenerZ", slListenerZ));
    slListenerZ.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slListenerZ.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slListenerZ.setColour (juce::Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[1]);
    slListenerZ.setTextValueSuffix (" m");
    slListenerZ.setTooltip ("listener position z");
    slListenerZ.addListener (this);

    addAndMakeVisible (&slListenerYaw);
    slListenerYawAttachment.reset (
        new SliderAttachment (valueTreeState, "listenerYaw", slListenerYaw));
    slListenerYaw.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slListenerYaw.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slListenerYaw.setColour (juce::Slider::rotarySliderOutlineColourId,
                             globalLaF.ClWidgetColours[1]);
    slListenerYaw.setRotaryParameters (juce::MathConstants<float>::pi,
                                       3 * juce::MathConstants<float>::pi,
                                       false);
    slListenerYaw.setTextValueSuffix (" Deg.");
    slListenerYaw.setTooltip ("listener yaw angle");
    slListenerYaw.addListener (this);

    addAndMakeVisible (&slListenerPitch);
    slListenerPitchAttachment.reset (
        new SliderAttachment (valueTreeState, "listenerPitch", slListenerPitch));
    slListenerPitch.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slListenerPitch.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slListenerPitch.setColour (juce::Slider::rotarySliderOutlineColourId,
                               globalLaF.ClWidgetColours[1]);
    slListenerPitch.setRotaryParameters (juce::MathConstants<float>::pi,
                                         3 * juce::MathConstants<float>::pi,
                                         false);
    slListenerPitch.setTextValueSuffix (" Deg.");
    slListenerPitch.setTooltip ("listener pitch angle");
    slListenerPitch.addListener (this);

    addAndMakeVisible (&slListenerRoll);
    slListenerRollAttachment.reset (
        new SliderAttachment (valueTreeState, "listenerRoll", slListenerRoll));
    slListenerRoll.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slListenerRoll.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    slListenerRoll.setColour (juce::Slider::rotarySliderOutlineColourId,
                              globalLaF.ClWidgetColours[1]);
    slListenerRoll.setRotaryParameters (juce::MathConstants<float>::pi,
                                        3 * juce::MathConstants<float>::pi,
                                        false);
    slListenerRoll.setTextValueSuffix (" Deg.");
    slListenerRoll.setTooltip ("listener roll angle");
    slListenerRoll.addListener (this);

    sourceElement.setColour (globalLaF.ClWidgetColours[2]);
    listenerElement.setColour (globalLaF.ClWidgetColours[1]);

    juce::Vector3D<float> dims (slRoomX.getValue(), slRoomY.getValue(), slRoomZ.getValue());
    float scale = juce::jmin (xyPlane.setDimensions (dims), zyPlane.setDimensions (dims));
    xyPlane.setScale (scale);
    zyPlane.setScale (scale);

    addAndMakeVisible (&cbSyncChannel);
    cbSyncChannel.setJustificationType (juce::Justification::centred);
    cbSyncChannel.addItem ("none", 1);
    cbSyncChannel.addItem ("1", 2);
    cbSyncChannel.addItem ("2", 3);
    cbSyncChannel.addItem ("3", 4);
    cbSyncChannel.addItem ("4", 5);
    cbSyncChannelAttachment.reset (
        new ComboBoxAttachment (valueTreeState, "syncChannel", cbSyncChannel));

    addAndMakeVisible (&lbSyncChannel);
    lbSyncChannel.setText ("Synchronize to Channel");

    addAndMakeVisible (&tbSyncRoomSize);
    tbSyncRoomSizeAttachment.reset (
        new ButtonAttachment (valueTreeState, "syncRoomSize", tbSyncRoomSize));
    tbSyncRoomSize.setButtonText ("Room Dimensions");
    tbSyncRoomSize.setColour (juce::ToggleButton::tickColourId, globalLaF.ClWidgetColours[0]);

    addAndMakeVisible (&tbSyncListener);
    tbSyncListenerAttachment.reset (
        new ButtonAttachment (valueTreeState, "syncListener", tbSyncListener));
    tbSyncListener.setButtonText ("Listener Position");
    tbSyncListener.setColour (juce::ToggleButton::tickColourId, globalLaF.ClWidgetColours[1]);

    addAndMakeVisible (&tbSyncListenerOrientation);
    tbSyncListenerOrientationAttachment.reset (new ButtonAttachment (valueTreeState,
                                                                     "syncListenerOrientation",
                                                                     tbSyncListenerOrientation));
    tbSyncListenerOrientation.setButtonText ("Listener Orientation");
    tbSyncListenerOrientation.setColour (juce::ToggleButton::tickColourId,
                                         globalLaF.ClWidgetColours[1]);

    startTimer (20);
}

HRIRConvolverAudioProcessorEditor::~HRIRConvolverAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

//==============================================================================
void HRIRConvolverAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (globalLaF.ClBackground);
}

void HRIRConvolverAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    const int leftRightMargin = 30;
    const int headerHeight = 60;
    const int footerHeight = 25;

    const int rotSliderHeight = 55;
    const int rotSliderSpacing = 10;
    const int sliderSpacing = 3;
    const int rotSliderWidth = 40;
    const int labelHeight = 15;

    juce::Rectangle<int> area (getLocalBounds());

    {
        juce::Rectangle<int> footerArea (area.removeFromBottom (footerHeight));
        footer.setBounds (footerArea);
    }

    area.removeFromLeft (leftRightMargin);
    area.removeFromRight (leftRightMargin);
    juce::Rectangle<int> headerArea = area.removeFromTop (headerHeight);
    title.setBounds (headerArea);
    area.removeFromTop (10);

    // Sync section
    {
        juce::Rectangle<int> bottomStrip (area.removeFromBottom (120));
        juce::Rectangle<int> syncArea (bottomStrip.removeFromLeft (230));
        //bottomStrip.removeFromRight (20);
        gcSync.setBounds (syncArea);
        syncArea.removeFromTop (25);
        juce::Rectangle<int> channelRow (syncArea.removeFromTop (20));
        lbSyncChannel.setBounds (channelRow.removeFromLeft (130));
        cbSyncChannel.setBounds (channelRow.removeFromLeft (50));
        syncArea.removeFromLeft (5);
        syncArea.removeFromRight (90);
        tbSyncRoomSize.setBounds (syncArea.removeFromTop (20));
        tbSyncListener.setBounds (syncArea.removeFromTop (20));
        tbSyncListenerOrientation.setBounds (syncArea.removeFromTop (20));
    }

    area.removeFromBottom (10);

    // XY and YZ Plane
    {
        juce::Rectangle<int> planeArea (area.removeFromLeft (300));
        int height = planeArea.getHeight() / 2;

        xyPlane.setBounds (planeArea.removeFromTop (height));
        zyPlane.setBounds (planeArea.removeFromTop (height));
    }

    area.removeFromLeft (30);

    const int rowHeight = 100;
    juce::Rectangle<int> propArea (
        area.removeFromLeft (6 * rotSliderWidth + 5 * rotSliderSpacing + 20));
    {
        juce::Rectangle<int> firstRowArea (propArea.removeFromTop (rowHeight));

        juce::Rectangle<int> roomArea (
            firstRowArea.removeFromLeft (3 * rotSliderWidth + 2 * rotSliderSpacing));
        gcRoomDimensions.setBounds (roomArea);
        roomArea.removeFromTop (25);

        juce::Rectangle<int> sliderRow = (roomArea.removeFromTop (rotSliderHeight));
        slRoomX.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slRoomY.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slRoomZ.setBounds (sliderRow.removeFromLeft (rotSliderWidth));

        lbRoomX.setBounds (roomArea.removeFromLeft (rotSliderWidth));
        roomArea.removeFromLeft (rotSliderSpacing);
        lbRoomY.setBounds (roomArea.removeFromLeft (rotSliderWidth));
        roomArea.removeFromLeft (rotSliderSpacing);
        lbRoomZ.setBounds (roomArea.removeFromLeft (rotSliderWidth));

        firstRowArea.removeFromLeft (20);
        juce::Rectangle<int> sourceArea (
            firstRowArea.removeFromLeft (3 * rotSliderWidth + 2 * rotSliderSpacing));
        gcSourcePosition.setBounds (sourceArea);
        sourceArea.removeFromTop (25);

        sliderRow = (sourceArea.removeFromTop (rotSliderHeight));
        slSourceX.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slSourceY.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slSourceZ.setBounds (sliderRow.removeFromLeft (rotSliderWidth));

        lbSourceX.setBounds (sourceArea.removeFromLeft (rotSliderWidth));
        sourceArea.removeFromLeft (rotSliderSpacing);
        lbSourceY.setBounds (sourceArea.removeFromLeft (rotSliderWidth));
        sourceArea.removeFromLeft (rotSliderSpacing);
        lbSourceZ.setBounds (sourceArea.removeFromLeft (rotSliderWidth));

        propArea.removeFromTop (10);
        juce::Rectangle<int> secondRowArea (propArea.removeFromTop (rowHeight));
        juce::Rectangle<int> listenerPositionArea (
            secondRowArea.removeFromLeft (3 * rotSliderWidth + 2 * rotSliderSpacing));
        gcListenerPosition.setBounds (listenerPositionArea);
        listenerPositionArea.removeFromTop (25);

        sliderRow = (listenerPositionArea.removeFromTop (rotSliderHeight));
        slListenerX.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slListenerY.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slListenerZ.setBounds (sliderRow.removeFromLeft (rotSliderWidth));

        lbListenerX.setBounds (listenerPositionArea.removeFromLeft (rotSliderWidth));
        listenerPositionArea.removeFromLeft (rotSliderSpacing);
        lbListenerY.setBounds (listenerPositionArea.removeFromLeft (rotSliderWidth));
        listenerPositionArea.removeFromLeft (rotSliderSpacing);
        lbListenerZ.setBounds (listenerPositionArea.removeFromLeft (rotSliderWidth));

        secondRowArea.removeFromLeft (20);
        juce::Rectangle<int> listenerOrientationArea (
            secondRowArea.removeFromLeft (3 * rotSliderWidth + 2 * rotSliderSpacing));
        gcListenerOrientation.setBounds (listenerOrientationArea);
        listenerOrientationArea.removeFromTop (25);

        sliderRow = (listenerOrientationArea.removeFromTop (rotSliderHeight));
        slListenerYaw.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slListenerPitch.setBounds (sliderRow.removeFromLeft (rotSliderWidth));
        sliderRow.removeFromLeft (rotSliderSpacing);
        slListenerRoll.setBounds (sliderRow.removeFromLeft (rotSliderWidth));

        lbListenerYaw.setBounds (listenerOrientationArea.removeFromLeft (rotSliderWidth));
        listenerOrientationArea.removeFromLeft (rotSliderSpacing);
        lbListenerPitch.setBounds (listenerOrientationArea.removeFromLeft (rotSliderWidth));
        listenerOrientationArea.removeFromLeft (rotSliderSpacing);
        lbListenerRoll.setBounds (listenerOrientationArea.removeFromLeft (rotSliderWidth));

        propArea.removeFromTop (10);
        juce::Rectangle<int> comboRow (propArea.removeFromTop (25));
        juce::Rectangle<int> cbArea =
            comboRow.removeFromRight (3 * rotSliderWidth + 2 * rotSliderSpacing);
        cbRotationSequence.setBounds (cbArea);
    }

    propArea.removeFromTop (10);
    propArea.removeFromTop (20);

    area.removeFromRight (10);
}

void HRIRConvolverAudioProcessorEditor::sliderValueChanged (juce::Slider* slider)
{
    if (slider == &slRoomX || slider == &slRoomY || slider == &slRoomZ)
    {
        juce::Vector3D<float> dims (slRoomX.getValue(), slRoomY.getValue(), slRoomZ.getValue());
        float scale = juce::jmin (xyPlane.setDimensions (dims), zyPlane.setDimensions (dims));
        xyPlane.setScale (scale);
        zyPlane.setScale (scale);
    }
}

void HRIRConvolverAudioProcessorEditor::buttonStateChanged (juce::Button* button)
{
}

void HRIRConvolverAudioProcessorEditor::timerCallback()
{
    // === update titleBar widgets according to available input/output channel counts
    title.setMaxSize (processor.getMaxSize());
    // ==========================================

    if (processor.repaintPositionPlanes.get())
    {
        processor.repaintPositionPlanes = false;
        xyPlane.repaint();
        zyPlane.repaint();
    }
}
