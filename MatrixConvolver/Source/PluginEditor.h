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

#include "../JuceLibraryCode/JuceHeader.h"
#include "PluginProcessor.h"

//Plugin Design Essentials
#include "../../resources/lookAndFeel/IEM_LaF.h"
#include "../../resources/customComponents/TitleBar.h"

//Custom Components
#include "../../resources/customComponents/ReverseSlider.h"
#include "../../resources/customComponents/SimpleLabel.h"
#include "../../resources/customComponents/MatrixConvolutionInfoBox.h"

// all ReverseSliders will make use of the parameters' valueToText() function
typedef ReverseSlider::SliderAttachment SliderAttachment; 
typedef AudioProcessorValueTreeState::ComboBoxAttachment ComboBoxAttachment;
typedef AudioProcessorValueTreeState::ButtonAttachment ButtonAttachment;


class MatrixConvolverAudioProcessorEditor : public AudioProcessorEditor,
											public ComboBox::Listener,
											private Timer, 
											private Button::Listener
{
public:
    MatrixConvolverAudioProcessorEditor (MatrixConvolverAudioProcessor&, AudioProcessorValueTreeState&);
    ~MatrixConvolverAudioProcessorEditor();

    void paint (Graphics&) override;
    void resized() override;


    void timerCallback() override;
    void buttonClicked (Button* button) override;
    void buttonStateChanged (Button* button) override;
	void comboBoxChanged (ComboBox *comboBoxThatHasChanged) override;
    void loadConfigurationFile();
	
private:
    // ====================== begin essentials ==================
    // lookAndFeel class with the IEM plug-in suite design
    LaF globalLaF;

    // stored references to the AudioProcessor and ValueTreeState holding all the parameters
	AudioProcessorValueTreeState& valueTreeState;
    MatrixConvolverAudioProcessor& processor;

    /* title and footer component
     title component can hold different widgets for in- and output:
        - NoIOWidget (if there's no need for an input or output widget)
        - AudioChannelsIOWidget<maxNumberOfChannels, isChoosable>
        - AmbisonicIOWidget<maxOrder>
        - DirectivitiyIOWidget
     */
    TitleBar<AudioChannelsIOWidget<64, false>, AudioChannelsIOWidget<64, false>> title;
    OSCFooter footer;
    // =============== end essentials ============

    GroupComponent gcConfiguration;
    TextButton btLoadFile;

	// ===== ComboBox for changing the partition size:
	ComboBox chPartition;
	std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> chPartitionAttachment;

	// ===============================================

    MatrixConvolutionInfoBox infoBox;
    MatrixConvolutionInformation info;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MatrixConvolverAudioProcessorEditor)
};