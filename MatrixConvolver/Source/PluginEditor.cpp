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
MatrixConvolverAudioProcessorEditor::MatrixConvolverAudioProcessorEditor
		(MatrixConvolverAudioProcessor& p, AudioProcessorValueTreeState& vts)
		: AudioProcessorEditor (&p), processor (p), valueTreeState (vts), 
		footer (p.getOSCReceiver())
{
    // ============== BEGIN: essentials ======================
    // set GUI size and lookAndFeel
    // setSize(500, 300); // use this to create a fixed-size GUI
	// use this to create a resizable GUI
	setResizeLimits (500, 300, 800, 500); 
    setLookAndFeel (&globalLaF);

    // make title and footer visible, and set the PluginName
    addAndMakeVisible (&title);
    title.setTitle (String ("Matrix"), String ("Convolver"));
    title.setFont (globalLaF.robotoBold, globalLaF.robotoLight);
    addAndMakeVisible (&footer);
    // ============= END: essentials ========================

    addAndMakeVisible (gcConfiguration);
    gcConfiguration.setText ("Matrix Configuration");

    addAndMakeVisible (btLoadFile);
    btLoadFile.setButtonText ("Load configuration");
    btLoadFile.setColour (TextButton::buttonColourId, Colours::orange);
    btLoadFile.addListener (this);

    infoBox.setErrorMessage (processor.getMessageForEditor());
    addAndMakeVisible (infoBox);
    infoBox.setInformation (processor.getCurrentInfo());

	// Implement the combo box for changing the partition size
	chPartition.setText ("Change the partition size");
	chPartition.addItem ("Default partition size", 1);
	chPartition.addItem ("Zero Pad factor of 2", 2);
	chPartition.addItem ("Zero Pad factor of 4", 3);
	chPartition.addItem ("Zero Pad factor of 8", 4);
	chPartition.addItem ("Zero Pad factor of 16", 5);
	chPartitionAttachment.reset (new AudioProcessorValueTreeState::
			ComboBoxAttachment (processor.parameters, "chPart", chPartition));
	chPartition.addListener (this);
	addAndMakeVisible(chPartition);

    // start timer after everything is set up properly
    startTimer (20);
}

MatrixConvolverAudioProcessorEditor::~MatrixConvolverAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void MatrixConvolverAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (globalLaF.ClBackground);
}

void MatrixConvolverAudioProcessorEditor::resized()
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

	// =========== Place the conif buttons ================
    gcConfiguration.setBounds (area);
    area.removeFromTop (25);
    auto buttonArea = area.removeFromTop (21).removeFromLeft (130);
    btLoadFile.setBounds (buttonArea);
	// ====================================================

	// =========== Place the combo box ====================
	int xPosition = leftRightMargin + 250;
	int yPosition = headerHeight + 35;
	int width = 120;
	int	height = 20;
	chPartition.setBounds (xPosition , yPosition, width, height);
	// ====================================================

    infoBox.setBounds (area);
}

void MatrixConvolverAudioProcessorEditor::timerCallback()
{
    // === update titleBar widgets according to available input/output channel counts
    int maxInSize, maxOutSize;
    processor.getMaxSize (maxInSize, maxOutSize);
    title.setMaxSize (maxInSize, maxOutSize);
    // ==========================================

    if (processor.updateInfo)
    {
        info = processor.getCurrentInfo();
        infoBox.setErrorMessage (processor.getMessageForEditor());
        infoBox.setInformation (info);
        processor.updateInfo = false;
    }

    title.getOutputWidgetPtr()->setSizeIfUnselectable (info.numOutputChannels);
    title.getInputWidgetPtr()->setSizeIfUnselectable (info.numInputChannels);
}

void MatrixConvolverAudioProcessorEditor::buttonClicked (Button* button)
{
    if (button == &btLoadFile)
    {
        loadConfigurationFile();
    }
}

void MatrixConvolverAudioProcessorEditor::buttonStateChanged (juce::Button *button)
{

}

void MatrixConvolverAudioProcessorEditor::loadConfigurationFile()
{
    FileChooser myChooser ("Please select the configuration you want to load...",
                           processor.getLastDir().exists() ? processor.getLastDir() : File::getSpecialLocation (File::userHomeDirectory),
                           "*.json");
    if (myChooser.browseForFileToOpen())
    {
        File configurationFile (myChooser.getResult());
        processor.setLastDir (configurationFile.getParentDirectory());
        processor.loadConfiguration (configurationFile);
    }
}

void  MatrixConvolverAudioProcessorEditor::comboBoxChanged (ComboBox *comboBoxThatHasChanged)
{
	if (comboBoxThatHasChanged == &chPartition)
	{
		// DBG(chPartition.getText());
	}
}