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


#include "PluginEditor.h"

#define CALLBACK_INTERVAL 200

const String InfoInvalidFile = "Invalid File.";

using namespace std;


//==============================================================================
BinauralAudioProcessorEditor::BinauralAudioProcessorEditor (BinauralAudioProcessor& p, AudioProcessorValueTreeState& vts)
    : AudioProcessorEditor(p),
      m_processor(p),
      m_valueTreeState(vts),
      m_footer(p.getOSCReceiver())
{
    setSize (430, 200);
    setLookAndFeel (&m_globalLaF);
    
    // make title and footer visible, and set the PluginName
    addAndMakeVisible(&m_title);
    m_title.setTitle(String("Adaptive"),String("BinauralDecoder"));
    m_title.setFont(m_globalLaF.robotoBold, m_globalLaF.robotoLight);
    addAndMakeVisible (&m_footer);
    
    // ============ BEGIN: header and footer ============
    const int leftRightMargin = 30;
    const int headerHeight = 60;
    const int footerHeight = 25;
    Rectangle<int> area (getLocalBounds());
    
    Rectangle<int> footerArea (area.removeFromBottom(footerHeight));
    m_footer.setBounds(footerArea);
    
    area.removeFromLeft(leftRightMargin);
    area.removeFromRight(leftRightMargin);
    Rectangle<int> headerArea = area.removeFromTop(headerHeight);
    m_title.setBounds (headerArea);
    area.removeFromTop(10);
    area.removeFromBottom(5);
    // =========== END: header and footer =================
    
    // create the connection between title component's comboBoxes and parameters
    m_cbNormalizationSettingAttachment = new ComboBoxAttachment(m_valueTreeState, UseSN3DID, *m_title.getInputWidgetPtr()->getNormCbPointer());

    m_cbSelPreset.reset (new ComboBox ("new combo box"));
    addAndMakeVisible (m_cbSelPreset.get());
    m_cbSelPreset->setEditableText (false);
    m_cbSelPreset->setJustificationType (Justification::centredLeft);
    m_cbSelPreset->setTextWhenNothingSelected (TRANS("(Select a Preset)"));
    m_cbSelPreset->setTextWhenNoChoicesAvailable (TRANS("(No files in current folder.)"));
    m_cbSelPreset->addListener (this);

    m_cbSelPreset->setBounds (44, 102, 176, 20);

    auto buttonColor = m_globalLaF.ClBackground.darker().darker().darker();
    
    m_tbSelDir.reset (new TextButton ("new button"));
    addAndMakeVisible (m_tbSelDir.get());
    m_tbSelDir->setButtonText (TRANS("Select Folder"));
    m_tbSelDir->addListener (this);
    m_tbSelDir->setColour (TextButton::buttonColourId, buttonColor);

    m_tbSelDir->setBounds (44, 134, 80, 24);

    m_tbCreatePreset.reset (new TextButton ("new button"));
    addAndMakeVisible (m_tbCreatePreset.get());
    m_tbCreatePreset->setButtonText (TRANS("Create Preset"));
    m_tbCreatePreset->addListener (this);
    m_tbCreatePreset->setColour (TextButton::buttonColourId, buttonColor);

    m_tbCreatePreset->setBounds (140, 134, 80, 24);

    /* custom components */
    addAndMakeVisible(&m_group1);
    m_group1.setText(TRANS("Preset"));
    m_group1.setTextLabelPosition (Justification::centredLeft);
    m_group1.setColour (GroupComponent::outlineColourId, m_globalLaF.ClSeperator);
    m_group1.setColour (GroupComponent::textColourId, Colours::white);
    m_group1.setVisible(true);

    addAndMakeVisible(&m_group3);
    m_group3.setText(TRANS("Settings"));
    m_group3.setTextLabelPosition (Justification::centredLeft);
    m_group3.setColour (GroupComponent::outlineColourId, m_globalLaF.ClSeperator);
    m_group3.setColour (GroupComponent::textColourId, Colours::white);
    m_group3.setVisible(true);


    addAndMakeVisible(&m_silFFTSlider);
    m_silFFTSlider.setText(TRANS("FFT Size"));
    m_silFFTSlider.setJustification(Justification::centredLeft);
    addAndMakeVisible(&m_silOsamp);
    addAndMakeVisible(&m_silOrder);
    m_silOrder.setText(TRANS("Accuracy"));
    m_silOrder.setJustification(Justification::centredLeft);
    addAndMakeVisible(&m_silInfo);
    
    // label to denote beta version
    addAndMakeVisible(&m_silBeta);
    m_silBeta.setText(TRANS("BETA VERSION (H5)"));
    m_silBeta.setTextColour((Colours::lightgrey).withMultipliedAlpha (0.5));
    m_silBeta.setJustification(Justification::centredLeft);
    m_silBeta.setBounds(170, footerArea.getY()+6, 80, 20);

    /* reverse slider adjustments */
    addAndMakeVisible(&m_slFFTSize);
    m_slFFTSizeAttachment = new SliderAttachment(m_valueTreeState, FFTSizeID, m_slFFTSize);
    m_slFFTSize.setBounds(316, 97, 55, 55);
    m_slFFTSize.setSliderStyle (Slider::RotaryVerticalDrag);
    m_slFFTSize.setTextBoxStyle (Slider::TextBoxBelow, false, 45, 12);
    m_slFFTSize.setColour (Slider::rotarySliderOutlineColourId, m_globalLaF.ClWidgetColours[0]);
    m_slFFTSize.setTooltip("FFT Size");
    m_slFFTSize.addListener(this);

    m_slFFTSize.setChangeNotificationOnlyOnRelease(true);
    m_slFFTSize.setValue((int)m_processor.getFFTSize());
    m_slFFTSize.valueChanged();
    m_slFFTSize.setColour(Slider::rotarySliderOutlineColourId, m_globalLaF.ClWidgetColours[1]);

    addAndMakeVisible(&m_slOrder);
    m_slOrderAttachment = new SliderAttachment(m_valueTreeState, SHOrderID, m_slOrder);
    m_slOrder.setBounds(250, 97, 55, 55);
    m_slOrder.setSliderStyle (Slider::RotaryVerticalDrag);
    m_slOrder.setTextBoxStyle (Slider::TextBoxBelow, false, 45, 12);
    m_slOrder.setColour (Slider::rotarySliderOutlineColourId, m_globalLaF.ClWidgetColours[0]);
    m_slOrder.setTooltip("SH Order");
    m_slOrder.addListener(this);

    m_slOrder.setChangeNotificationOnlyOnRelease(true);
    m_slOrder.setValue(m_processor.getSHOrder());
    m_slOrder.setColour(Slider::rotarySliderOutlineColourId, m_globalLaF.ClWidgetColours[0]);

    // fill preset ComboBox and set filename
    fillPresetComboBox(m_processor.getCurSearchPath(), m_processor.getWeightsFln());

    startTimer(CALLBACK_INTERVAL); // update timer every N ms
}

BinauralAudioProcessorEditor::~BinauralAudioProcessorEditor()
{
    m_cbSelPreset = nullptr;
    m_tbSelDir = nullptr;
    m_tbCreatePreset = nullptr;
    setLookAndFeel(nullptr);
}

//==============================================================================
void BinauralAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (m_globalLaF.ClBackground);
}

void BinauralAudioProcessorEditor::resized()
{
    m_group1.setBounds(44, 69, 176, 24);
    m_group3.setBounds(252, 69, 114, 24);
    m_silFFTSlider.setBounds(324, 153, 66, 23);
    m_silOrder.setBounds(256, 153, 67, 24);
}

void BinauralAudioProcessorEditor::sliderValueChanged (Slider* sliderThatWasMoved)
{
    cout << "editor: sliderValueChanged " << sliderThatWasMoved->getName() << endl;
}

void BinauralAudioProcessorEditor::comboBoxChanged (ComboBox* comboBoxThatHasChanged)
{
    // New Preset selected
    if (comboBoxThatHasChanged == m_cbSelPreset.get())
    {
        String fln = m_cbSelPreset->getItemText(m_cbSelPreset->getSelectedId()-1);
        File preset = m_processor.getCurSearchPath().getChildFile(fln);

        if (preset.existsAsFile()) {
            std::cout << "editor: paramchange triggered in editor" << std::endl;
            m_processor.resetToDefaultsAndLoad(preset.getFullPathName());
        }
        else {
            std::cout << "editor: paramchange triggered in editor with empty string" << std::endl;
            m_processor.resetToDefaultsAndLoad("");
        }
    }
}

void BinauralAudioProcessorEditor::buttonClicked (Button* buttonThatWasClicked)
{
    cout << "editor: buttonClicked " << buttonThatWasClicked->getName() << endl;

    // Select Directory
    if (buttonThatWasClicked == m_tbSelDir.get())
    {
        File newDir;
        File oldDir = m_processor.getCurSearchPath();
        FileChooser chooser ("Please select the SOFA file you want to process...", oldDir, SofaWildcard);

        if (chooser.browseForDirectory()) {
            newDir = chooser.getResult();
            cout << "editor: Selected directory: " << newDir.getFullPathName() << endl;
            m_processor.setCurSearchPath(newDir);
        }
        fillPresetComboBox(newDir, "");
    }
    // Create Preset
    else if (buttonThatWasClicked == m_tbCreatePreset.get())
    {
        loadAndProcessSofa();
    }
}




//==============================================================================
bool BinauralAudioProcessorEditor::fillPresetComboBox(File dir, String selectFln)
{
    if (dir.getFullPathName().isNotEmpty()) {
        cout << "editor: fill preset combo box." << endl;
        Array<File> presets = dir.findChildFiles(File::findFiles, false, H5WeightsWildcard);
        if (!presets.isEmpty()) {
            presets.sort();
            m_cbSelPreset->clear();
            for (int id=1; id<=presets.size(); id++)
                m_cbSelPreset->addItem(presets[id-1].getFileName(), id);
        }
        if (selectFln.isNotEmpty()) {
            String dirPath = dir.getFullPathName();
            const int numItems = m_cbSelPreset->getNumItems();
            // select the right file
            for (int id=0; id<numItems; id++) {
                String itemText = m_cbSelPreset->getItemText(id);
                String curFile = dirPath + "/" + itemText;
                if(curFile == selectFln) {
                    m_cbSelPreset->setSelectedId(m_cbSelPreset->getItemId(id));
                    cout << "editor: setting selected to restored: " << itemText << endl;
                    return true;
                }
            }
        }
        
    }
    return false;
}


//==============================================================================
void BinauralAudioProcessorEditor::loadAndProcessSofa()
{
    File sofa;
    File whereToLook = m_processor.getCurSearchPath();
    FileChooser myChooser ("Please select the SOFA file you want to process...", whereToLook, SofaWildcard);

    if (myChooser.browseForFileToOpen()) {
        sofa = myChooser.getResult();
        if (sofa.existsAsFile()) {
            cout << "editor: Selected file: " << sofa.getFullPathName() << endl;
            m_processor.setCurSearchPath(sofa.getParentDirectory());
            m_silSofaInfo.setVisible(false);
            m_processor.setCurSofa(sofa.getFullPathName());
//            m_teCurSofa->setText(sofa.getFullPathName());
            m_processor.genWeights();
        }
        else{
            m_silSofaInfo.setVisible(true);
            m_processor.setCurSofa("");
        }
    }
    else {
        m_silSofaInfo.setVisible(true);
        m_processor.setCurSofa("");
    }
}


void BinauralAudioProcessorEditor::timerCallback()
{
    if(m_processor.checkForPresetChange()) {
        fillPresetComboBox(m_processor.getCurSearchPath(), m_processor.getWeightsFln());
    }
    // === update titleBar widgets according to available input/output channel counts
    int maxInSize, maxOutSize;
    m_processor.getMaxSize (maxInSize, maxOutSize);
    m_title.setMaxSize (maxInSize, maxOutSize);
    // ==========================================
}
