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

#include "PluginProcessor.h"
#include "PluginEditor.h"


//==============================================================================
DistanceAttenuatorAudioProcessorEditor::DistanceAttenuatorAudioProcessorEditor (DistanceAttenuatorAudioProcessor& p, AudioProcessorValueTreeState& vts)
    : AudioProcessorEditor (&p), processor (p), valueTreeState (vts), footer (p.getOSCReceiver())
{
    // ============== BEGIN: essentials ======================
    // set GUI size and lookAndFeel
    //setSize(500, 300); // use this to create a fixed-size GUI
    setResizeLimits (300, 180, 800, 500); // use this to create a resizable GUI
    setLookAndFeel (&globalLaF);

    // make title and footer visible, and set the PluginName
    addAndMakeVisible (&title);
    title.setTitle (String ("Distance"), String ("Attenuator"));
    title.setFont (globalLaF.robotoBold, globalLaF.robotoLight);
    addAndMakeVisible (&footer);
    // ============= END: essentials ========================


    addAndMakeVisible (slRadius);
    slRadius.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slRadius.setTextBoxStyle (Slider::TextBoxBelow, false, 50, 15);
    slRadius.setColour (Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[0]);
    slRadiusAttachment.reset (new SliderAttachment (valueTreeState, "radius", slRadius));
    addAndMakeVisible (lbRadius);
    lbRadius.setText ("Radius");
    lbRadius.setJustification (Justification::centred);

    addAndMakeVisible (slMinRadius);
    slMinRadius.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slMinRadius.setTextBoxStyle (Slider::TextBoxBelow, false, 50, 15);
    slMinRadius.setColour (Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[1]);
    slMinRadiusAttachment.reset (new SliderAttachment (valueTreeState, "minRadius", slMinRadius));
    addAndMakeVisible (lbMinRadius);
    lbMinRadius.setText ("Reference");
    lbMinRadius.setJustification (Justification::centred);

    addAndMakeVisible (slMaxRadius);
    slMaxRadius.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slMaxRadius.setTextBoxStyle (Slider::TextBoxBelow, false, 50, 15);
    slMaxRadius.setColour (Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[2]);
    slMaxRadiusAttachment.reset (new SliderAttachment (valueTreeState, "maxRadius", slMaxRadius));
    addAndMakeVisible (lbMaxRadius);
    lbMaxRadius.setText ("Max radius");
    lbMaxRadius.setJustification (Justification::centred);

    // start timer after everything is set up properly
    startTimer (20);
}

DistanceAttenuatorAudioProcessorEditor::~DistanceAttenuatorAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

//==============================================================================
void DistanceAttenuatorAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (globalLaF.ClBackground);
}

void DistanceAttenuatorAudioProcessorEditor::resized()
{
    // ============ BEGIN: header and footer ============
    const int leftRightMargin = 30;
    const int headerHeight = 60;
    const int footerHeight = 25;
    Rectangle<int> area (getLocalBounds());

    Rectangle<int> footerArea (area.removeFromBottom (footerHeight));
    footer.setBounds (footerArea);

    area.removeFromLeft (leftRightMargin);
    area.removeFromRight (leftRightMargin);
    Rectangle<int> headerArea = area.removeFromTop (headerHeight);
    title.setBounds (headerArea);
    area.removeFromTop (10);
    area.removeFromBottom (5);
    // =========== END: header and footer =================


    // try to not use explicit coordinates to position your GUI components
    // the removeFrom...() methods are quite handy to create scalable areas
    // best practice would be the use of flexBoxes...
    // the following is medium level practice ;-)
    Rectangle<int> sliderRow = area.removeFromTop (70);
    slRadius.setBounds (sliderRow.removeFromLeft (70));
    sliderRow.removeFromLeft (10);
    slMinRadius.setBounds (sliderRow.removeFromLeft (70));
    sliderRow.removeFromLeft (10);
    slMaxRadius.setBounds (sliderRow.removeFromLeft (70));
    sliderRow.removeFromLeft (10);

    sliderRow = area.removeFromTop (14);
    lbRadius.setBounds (sliderRow.removeFromLeft (70));
    sliderRow.removeFromLeft (10);
    lbMinRadius.setBounds (sliderRow.removeFromLeft (70));
    sliderRow.removeFromLeft (10);
    lbMaxRadius.setBounds (sliderRow.removeFromLeft (70));
    sliderRow.removeFromLeft (10);
}

void DistanceAttenuatorAudioProcessorEditor::timerCallback()
{
    // === update titleBar widgets according to available input/output channel counts
    int maxInSize, maxOutSize;
    processor.getMaxSize (maxInSize, maxOutSize);
    title.setMaxSize (maxInSize, maxOutSize);
    // ==========================================

    // insert stuff you want to do be done at every timer callback
}
