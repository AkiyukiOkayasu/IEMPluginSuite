/*
  ==============================================================================

  This is an automatically generated GUI class created by the Projucer!

  Be careful when adding custom code to these files, as only the code within
  the "//[xyz]" and "//[/xyz]" sections will be retained when the file is loaded
  and re-saved.

  Created with Projucer version: 5.3.2

  ------------------------------------------------------------------------------

  The Projucer is part of the JUCE library.
  Copyright (c) 2017 - ROLI Ltd.

  ==============================================================================
*/

//[Headers] You can add your own extra header files here...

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

//[/Headers]

#include "PluginEditor.h"


//[MiscUserDefs] You can add your own user definitions and misc code here...

#define CALLBACK_INTERVAL 200

const String InfoInvalidFile = "Invalid File.";

using namespace std;

//[/MiscUserDefs]

//==============================================================================
BinauralAudioProcessorEditor::BinauralAudioProcessorEditor (BinauralAudioProcessor* ownerFilter)
    : AudioProcessorEditor(ownerFilter)
{
    //[Constructor_pre] You can add your own custom stuff here..
    //[/Constructor_pre]

    m_slAvg.reset (new Slider ("new slider"));
    addAndMakeVisible (m_slAvg.get());
    m_slAvg->setRange (0, 1, 0.001);
    m_slAvg->setSliderStyle (Slider::RotaryVerticalDrag);
    m_slAvg->setTextBoxStyle (Slider::TextBoxBelow, false, 45, 12);
    m_slAvg->addListener (this);

    m_slAvg->setBounds (275, 196, 55, 55);

    m_lPlaceholderAvg.reset (new Label ("new label",
                                        TRANS("Averaging")));
    addAndMakeVisible (m_lPlaceholderAvg.get());
    m_lPlaceholderAvg->setFont (Font (13.00f, Font::plain).withTypefaceStyle ("Regular"));
    m_lPlaceholderAvg->setJustificationType (Justification::centredLeft);
    m_lPlaceholderAvg->setEditable (false, false, false);
    m_lPlaceholderAvg->setColour (TextEditor::textColourId, Colours::black);
    m_lPlaceholderAvg->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    m_lPlaceholderAvg->setBounds (280, 249, 77, 23);

    m_lTest.reset (new Label ("new label",
                              TRANS("bla\n")));
    addAndMakeVisible (m_lTest.get());
    m_lTest->setFont (Font (15.00f, Font::plain).withTypefaceStyle ("Regular"));
    m_lTest->setJustificationType (Justification::centredLeft);
    m_lTest->setEditable (false, false, false);
    m_lTest->setColour (TextEditor::textColourId, Colours::black);
    m_lTest->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    m_lTest->setBounds (456, 392, 30, 24);

    m_slOrder.reset (new Slider ("new slider"));
    addAndMakeVisible (m_slOrder.get());
    m_slOrder->setRange (1, 100, 1);
    m_slOrder->setSliderStyle (Slider::RotaryVerticalDrag);
    m_slOrder->setTextBoxStyle (Slider::TextBoxBelow, false, 45, 12);
    m_slOrder->addListener (this);

    m_slOrder->setBounds (75, 196, 55, 55);

    m_lPlaceholderOrder.reset (new Label ("new label",
                                          TRANS("Accuracy")));
    addAndMakeVisible (m_lPlaceholderOrder.get());
    m_lPlaceholderOrder->setFont (Font (13.00f, Font::plain).withTypefaceStyle ("Regular"));
    m_lPlaceholderOrder->setJustificationType (Justification::centredLeft);
    m_lPlaceholderOrder->setEditable (false, false, false);
    m_lPlaceholderOrder->setColour (TextEditor::textColourId, Colours::black);
    m_lPlaceholderOrder->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    m_lPlaceholderOrder->setBounds (81, 249, 67, 24);

    m_lPlaceholder3.reset (new Label ("new label",
                                      TRANS("Settings")));
    addAndMakeVisible (m_lPlaceholder3.get());
    m_lPlaceholder3->setFont (Font (15.00f, Font::plain).withTypefaceStyle ("Regular"));
    m_lPlaceholder3->setJustificationType (Justification::centred);
    m_lPlaceholder3->setEditable (false, false, false);
    m_lPlaceholder3->setColour (Label::backgroundColourId, Colour (0x652f5494));
    m_lPlaceholder3->setColour (TextEditor::textColourId, Colours::black);
    m_lPlaceholder3->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    m_lPlaceholder3->setBounds (42, 160, 324, 24);

    m_lPlaceholder1.reset (new Label ("new label",
                                      TRANS("Preset")));
    addAndMakeVisible (m_lPlaceholder1.get());
    m_lPlaceholder1->setFont (Font (15.00f, Font::plain).withTypefaceStyle ("Regular"));
    m_lPlaceholder1->setJustificationType (Justification::centred);
    m_lPlaceholder1->setEditable (false, false, false);
    m_lPlaceholder1->setColour (Label::backgroundColourId, Colour (0x5a9f5656));
    m_lPlaceholder1->setColour (TextEditor::textColourId, Colours::black);
    m_lPlaceholder1->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    m_lPlaceholder1->setBounds (42, 74, 324, 24);

    m_slFFTSize.reset (new Slider ("new slider"));
    addAndMakeVisible (m_slFFTSize.get());
    m_slFFTSize->setRange (1, 100, 1);
    m_slFFTSize->setSliderStyle (Slider::RotaryVerticalDrag);
    m_slFFTSize->setTextBoxStyle (Slider::TextBoxBelow, false, 45, 12);
    m_slFFTSize->addListener (this);

    m_slFFTSize->setBounds (175, 196, 55, 55);

    m_lPlaceholderFFTSlider.reset (new Label ("label fftsize slider",
                                              TRANS("FFT Size")));
    addAndMakeVisible (m_lPlaceholderFFTSlider.get());
    m_lPlaceholderFFTSlider->setFont (Font (13.00f, Font::plain).withTypefaceStyle ("Regular"));
    m_lPlaceholderFFTSlider->setJustificationType (Justification::centredLeft);
    m_lPlaceholderFFTSlider->setEditable (false, false, false);
    m_lPlaceholderFFTSlider->setColour (TextEditor::textColourId, Colours::black);
    m_lPlaceholderFFTSlider->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    m_lPlaceholderFFTSlider->setBounds (183, 249, 66, 23);

    m_cbSelPreset.reset (new ComboBox ("new combo box"));
    addAndMakeVisible (m_cbSelPreset.get());
    m_cbSelPreset->setEditableText (false);
    m_cbSelPreset->setJustificationType (Justification::centredLeft);
    m_cbSelPreset->setTextWhenNothingSelected (TRANS("(select preset)"));
    m_cbSelPreset->setTextWhenNoChoicesAvailable (TRANS("(no choices)"));
    m_cbSelPreset->addListener (this);

    m_cbSelPreset->setBounds (40, 117, 152, 20);

    m_tbSelDir.reset (new TextButton ("new button"));
    addAndMakeVisible (m_tbSelDir.get());
    m_tbSelDir->setButtonText (TRANS("Select Folder"));
    m_tbSelDir->addListener (this);
    m_tbSelDir->setColour (TextButton::buttonColourId, Colour (0xff1d1d1d));

    m_tbSelDir->setBounds (201, 115, 80, 24);

    m_tbCreatePreset.reset (new TextButton ("new button"));
    addAndMakeVisible (m_tbCreatePreset.get());
    m_tbCreatePreset->setButtonText (TRANS("Create Preset"));
    m_tbCreatePreset->addListener (this);
    m_tbCreatePreset->setColour (TextButton::buttonColourId, Colour (0xff1d1d1d));

    m_tbCreatePreset->setBounds (291, 115, 80, 24);


    //[UserPreSize]
    //[/UserPreSize]

    setSize (410, 300);


    //[Constructor] You can add your own custom stuff here..

    setLookAndFeel (&m_globalLaF);

    // make title and footer visible, and set the PluginName
    addAndMakeVisible(&m_title);
    m_title.setTitle(String("Adaptive"),String("BinauralDecoder"));
    m_title.setFont(m_globalLaF.robotoBold, m_globalLaF.robotoLight);
    addAndMakeVisible (&footer);

    // ============ BEGIN: header and footer ============
    const int leftRightMargin = 30;
    const int headerHeight = 60;
    const int footerHeight = 25;
    Rectangle<int> area (getLocalBounds());

    Rectangle<int> footerArea (area.removeFromBottom(footerHeight));
    footer.setBounds(footerArea);

    area.removeFromLeft(leftRightMargin);
    area.removeFromRight(leftRightMargin);
    Rectangle<int> headerArea = area.removeFromTop(headerHeight);
    m_title.setBounds (headerArea);
    area.removeFromTop(10);
    area.removeFromBottom(5);
    // =========== END: header and footer =================


    /* custom components */

    addAndMakeVisible(&m_group1);
    m_group1.setText(m_lPlaceholder1->getText());
    m_group1.setTextLabelPosition (Justification::centredLeft);
    m_group1.setColour (GroupComponent::outlineColourId, m_globalLaF.ClSeperator);
    m_group1.setColour (GroupComponent::textColourId, Colours::white);
    //group1.setLookAndFeel(&globalLaF);
    m_group1.setVisible(true);

//    addAndMakeVisible(&group2);
//    group2.setText(m_lPlaceholder2->getText());
//    group2.setTextLabelPosition (Justification::centredLeft);
//    group2.setColour (GroupComponent::outlineColourId, globalLaF.ClSeperator);
//    group2.setColour (GroupComponent::textColourId, Colours::white);
//    //group2.setLookAndFeel(&globalLaF);
//    group2.setVisible(true);

    addAndMakeVisible(&m_group3);
    m_group3.setText(m_lPlaceholder3->getText());
    m_group3.setTextLabelPosition (Justification::centredLeft);
    m_group3.setColour (GroupComponent::outlineColourId, m_globalLaF.ClSeperator);
    m_group3.setColour (GroupComponent::textColourId, Colours::white);
    //group3.setLookAndFeel(&globalLaF);
    m_group3.setVisible(true);


//    addAndMakeVisible(&m_silFft);
//    m_silFft.setText(m_lPlaceholderFft->getText());
    addAndMakeVisible(&m_silFFTSlider);
    m_silFFTSlider.setText(m_lPlaceholderFFTSlider->getText());
    m_silFFTSlider.setJustification(m_lPlaceholderFFTSlider->getJustificationType());
    addAndMakeVisible(&m_silAvg);
    m_silAvg.setText(m_lPlaceholderAvg->getText());
    m_silAvg.setJustification(m_lPlaceholderAvg->getJustificationType());
    addAndMakeVisible(&m_silOsamp);
    addAndMakeVisible(&m_silOrder);
    m_silOrder.setText(m_lPlaceholderOrder->getText());
    m_silOrder.setJustification(m_lPlaceholderOrder->getJustificationType());
    addAndMakeVisible(&m_silInfo);
//    m_silInfo.setText(m_lPlaceholderInfo->getText());


    /* standard component adjustments */
    m_slFFTSize->setChangeNotificationOnlyOnRelease(true);
    m_slFFTSize->setRange ((int)ownerFilter->getMinFftSize(), (int)ownerFilter->getMaxFftSize(),
                             (int)ownerFilter->getFftSizeStep());
    m_slFFTSize->setValue((int)ownerFilter->getFftSize());
    m_slFFTSize->valueChanged();
    m_slFFTSize->setColour(Slider::rotarySliderOutlineColourId, m_globalLaF.ClWidgetColours[1]);

    m_slAvg->setChangeNotificationOnlyOnRelease(false);
    m_slAvg->setRange(0, 1, 0.001);
    m_slAvg->setValue(ownerFilter->getDoaAvgIIRTimeConst());
    m_slAvg->setColour(Slider::rotarySliderOutlineColourId, Colours::blue);


    m_slOrder->setChangeNotificationOnlyOnRelease(true);
    m_slOrder->setRange (1, ownerFilter->getMaxShOrderToDisplay(), 1);
    m_slOrder->setValue(ownerFilter->getShOrder());
    m_slOrder->setColour(Slider::rotarySliderOutlineColourId, m_globalLaF.ClWidgetColours[0]);


    // fill preset ComboBox
    File dir = ownerFilter->getCurSearchPath();
    if (dir.getFullPathName().isNotEmpty()) {
        String restoredFln = ownerFilter->getWeightsFln();
        fillPresetComboBox(dir);
        // select the right file
        for (int id=1; id<=m_cbSelPreset->getNumItems(); id++) {
            if(dir.getFullPathName() + "/" + m_cbSelPreset->getItemText(id) == restoredFln) {
                m_cbSelPreset->setSelectedId(m_cbSelPreset->getItemId(id));
                break;
            }
        }
    }




    /* set placeholders invisible */
    m_lPlaceholder1->setVisible(false);
//    m_lPlaceholder2->setVisible(false);
    m_lPlaceholder3->setVisible(false);
//    m_lPlaceholderFft->setVisible(false);
    m_lPlaceholderFFTSlider->setVisible(false);
    m_lPlaceholderAvg->setVisible(false);
    m_lPlaceholderOrder->setVisible(false);
//    m_lPlaceholderInfo->setVisible(false);

    startTimer(CALLBACK_INTERVAL); // update timer every N ms

    //[/Constructor]
}

BinauralAudioProcessorEditor::~BinauralAudioProcessorEditor()
{
    //[Destructor_pre]. You can add your own custom destruction code here..
    //[/Destructor_pre]

    m_slAvg = nullptr;
    m_lPlaceholderAvg = nullptr;
    m_lTest = nullptr;
    m_slOrder = nullptr;
    m_lPlaceholderOrder = nullptr;
    m_lPlaceholder3 = nullptr;
    m_lPlaceholder1 = nullptr;
    m_slFFTSize = nullptr;
    m_lPlaceholderFFTSlider = nullptr;
    m_cbSelPreset = nullptr;
    m_tbSelDir = nullptr;
    m_tbCreatePreset = nullptr;


    //[Destructor]. You can add your own custom destruction code here..
    setLookAndFeel(nullptr);
    //[/Destructor]
}

//==============================================================================
void BinauralAudioProcessorEditor::paint (Graphics& g)
{
    //[UserPrePaint] Add your own custom painting code here..
    //[/UserPrePaint]

    //[UserPaint] Add your own custom painting code here..
    g.fillAll (m_globalLaF.ClBackground);
    //[/UserPaint]
}

void BinauralAudioProcessorEditor::resized()
{
    //[UserPreResize] Add your own custom resize code here..
    //[/UserPreResize]

    //[UserResized] Add your own custom resize handling here..

    m_group1.setBounds(m_lPlaceholder1->getBounds());
    m_group3.setBounds(m_lPlaceholder3->getBounds());
    m_silFFTSlider.setBounds(m_lPlaceholderFFTSlider->getBounds());
    m_silAvg.setBounds(m_lPlaceholderAvg->getBounds());
    m_silOrder.setBounds(m_lPlaceholderOrder->getBounds());

    //[/UserResized]
}

void BinauralAudioProcessorEditor::sliderValueChanged (Slider* sliderThatWasMoved)
{
    //[UsersliderValueChanged_Pre]
    cout << "sliderValueChanged " << sliderThatWasMoved->getName() << endl;
    BinauralAudioProcessor* ourProcessor = getProcesor();
    //[/UsersliderValueChanged_Pre]

    if (sliderThatWasMoved == m_slAvg.get())
    {
        //[UserSliderCode_m_slAvg] -- add your slider handling code here..
        float newValue = (float)m_slAvg->getValue();
        ourProcessor->setDoaAvgIIRCoeff(newValue);
        //[/UserSliderCode_m_slAvg]
    }
    else if (sliderThatWasMoved == m_slOrder.get())
    {
        //[UserSliderCode_m_slOrder] -- add your slider handling code here..
        int newValue = (int)m_slOrder->getValue();
        if (newValue != ourProcessor->getShOrder()) {
            ourProcessor->setRequestedShOrder(newValue);
            ourProcessor->paramChangeProcedure();
        }
        //[/UserSliderCode_m_slOrder]
    }
    else if (sliderThatWasMoved == m_slFFTSize.get())
    {
        //[UserSliderCode_m_slFFTSize] -- add your slider handling code here..
        int newFftSize = m_slFFTSize->getValue();
        if (newFftSize != ourProcessor->getFftSize()) {
            ourProcessor->setRequestedFftSize(newFftSize);
            ourProcessor->paramChangeProcedure();
        }
        //[/UserSliderCode_m_slFFTSize]
    }

    //[UsersliderValueChanged_Post]
    //[/UsersliderValueChanged_Post]
}

void BinauralAudioProcessorEditor::comboBoxChanged (ComboBox* comboBoxThatHasChanged)
{
    //[UsercomboBoxChanged_Pre]
    BinauralAudioProcessor* ourProcessor = getProcesor();
    //[/UsercomboBoxChanged_Pre]

    if (comboBoxThatHasChanged == m_cbSelPreset.get())
    {
        //[UserComboBoxCode_m_cbSelPreset] -- add your combo box handling code here..
        String fln = m_cbSelPreset->getItemText(m_cbSelPreset->getSelectedId()-1);
        File preset = ourProcessor->getCurSearchPath().getChildFile(fln);

        if (preset.existsAsFile()) {
            cout << "Selected preset: " << preset.getFullPathName() << endl;
            ourProcessor->setWeightsFln(preset.getFullPathName());
            ourProcessor->paramChangeProcedure();
            m_slOrder->setRange (1, ourProcessor->getMaxShOrderToDisplay(), 1);
        }
        else {
            ourProcessor->setWeightsFln("");
        }
        //[/UserComboBoxCode_m_cbSelPreset]
    }

    //[UsercomboBoxChanged_Post]
    //[/UsercomboBoxChanged_Post]
}

void BinauralAudioProcessorEditor::buttonClicked (Button* buttonThatWasClicked)
{
    //[UserbuttonClicked_Pre]
    cout << "buttonClicked " << buttonThatWasClicked->getName() << endl;
    BinauralAudioProcessor* ourProcessor = getProcesor();
    //[/UserbuttonClicked_Pre]

    if (buttonThatWasClicked == m_tbSelDir.get())
    {
        //[UserButtonCode_m_tbSelDir] -- add your button handler code here..
        File newDir;
        File oldDir = ourProcessor->getCurSearchPath();
        FileChooser chooser ("Please select the SOFA file you want to process...", oldDir, "*.sofa");
        if (chooser.browseForDirectory()) {
            newDir = chooser.getResult();
            cout << "Selected directory: " << newDir.getFullPathName() << endl;
            ourProcessor->setCurSearchPath(newDir);
        }
        fillPresetComboBox(newDir);
        //[/UserButtonCode_m_tbSelDir]
    }
    else if (buttonThatWasClicked == m_tbCreatePreset.get())
    {
        //[UserButtonCode_m_tbCreatePreset] -- add your button handler code here..
        loadAndProcessSofa();
        //[/UserButtonCode_m_tbCreatePreset]
    }

    //[UserbuttonClicked_Post]
    //[/UserbuttonClicked_Post]
}



//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...


//==============================================================================
void BinauralAudioProcessorEditor::fillPresetComboBox(File dir)
{
    Array<File> presets = dir.findChildFiles(File::findFiles, false, NcWeightsWildcard);
    presets.sort();
    m_cbSelPreset->clear();
    for (int id=1; id<=presets.size(); id++)
        m_cbSelPreset->addItem(presets[id-1].getFileName(), id);
}


//==============================================================================
void BinauralAudioProcessorEditor::loadAndProcessSofa()
{
    BinauralAudioProcessor* ourProcessor = getProcesor();
    File sofa;
    File whereToLook = ourProcessor->getCurSearchPath();
    FileChooser myChooser ("Please select the SOFA file you want to process...", whereToLook, "*.sofa");

    if (myChooser.browseForFileToOpen()) {
        sofa = myChooser.getResult();
        if (sofa.existsAsFile()) {
            cout << "Selected file: " << sofa.getFullPathName() << endl;
            ourProcessor->setCurSearchPath(sofa.getParentDirectory());
            m_silSofaInfo.setVisible(false);
            ourProcessor->setCurSofa(sofa.getFullPathName());
//            m_teCurSofa->setText(sofa.getFullPathName());
            ourProcessor->genWeights();
        }
        else{
            m_silSofaInfo.setVisible(true);
            ourProcessor->setCurSofa("");
        }
    }
    else {
        m_silSofaInfo.setVisible(true);
        ourProcessor->setCurSofa("");
    }
}


void BinauralAudioProcessorEditor::timerCallback()
{
}

//[/MiscUserCode]


//==============================================================================
#if 0
/*  -- Projucer information section --

    This is where the Projucer stores the metadata that describe this GUI layout, so
    make changes in here at your peril!

BEGIN_JUCER_METADATA

<JUCER_COMPONENT documentType="Component" className="BinauralAudioProcessorEditor"
                 componentName="" parentClasses="public AudioProcessorEditor, public Timer"
                 constructorParams="BinauralAudioProcessor* ownerFilter" variableInitialisers="AudioProcessorEditor(ownerFilter) "
                 snapPixels="8" snapActive="1" snapShown="1" overlayOpacity="0.330"
                 fixedSize="1" initialWidth="410" initialHeight="300">
  <BACKGROUND backgroundColour="0"/>
  <SLIDER name="new slider" id="13b11a44df31ca4b" memberName="m_slAvg"
          virtualName="" explicitFocusOrder="0" pos="275 196 55 55" min="0.00000000000000000000"
          max="1.00000000000000000000" int="0.00100000000000000002" style="RotaryVerticalDrag"
          textBoxPos="TextBoxBelow" textBoxEditable="1" textBoxWidth="45"
          textBoxHeight="12" skewFactor="1.00000000000000000000" needsCallback="1"/>
  <LABEL name="new label" id="2e8443c9138e7152" memberName="m_lPlaceholderAvg"
         virtualName="" explicitFocusOrder="0" pos="280 249 77 23" edTextCol="ff000000"
         edBkgCol="0" labelText="Averaging" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="13.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <LABEL name="new label" id="51e00e88d007b76a" memberName="m_lTest" virtualName=""
         explicitFocusOrder="0" pos="456 392 30 24" edTextCol="ff000000"
         edBkgCol="0" labelText="bla&#10;" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="15.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <SLIDER name="new slider" id="35b3b41928608aff" memberName="m_slOrder"
          virtualName="" explicitFocusOrder="0" pos="75 196 55 55" min="1.00000000000000000000"
          max="100.00000000000000000000" int="1.00000000000000000000" style="RotaryVerticalDrag"
          textBoxPos="TextBoxBelow" textBoxEditable="1" textBoxWidth="45"
          textBoxHeight="12" skewFactor="1.00000000000000000000" needsCallback="1"/>
  <LABEL name="new label" id="2fd354cba762eb5c" memberName="m_lPlaceholderOrder"
         virtualName="" explicitFocusOrder="0" pos="81 249 67 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Accuracy" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="13.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <LABEL name="new label" id="ced0efbef5be476" memberName="m_lPlaceholder3"
         virtualName="" explicitFocusOrder="0" pos="42 160 324 24" bkgCol="652f5494"
         edTextCol="ff000000" edBkgCol="0" labelText="Settings" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15.00000000000000000000" kerning="0.00000000000000000000"
         bold="0" italic="0" justification="36"/>
  <LABEL name="new label" id="e327deab95058d0b" memberName="m_lPlaceholder1"
         virtualName="" explicitFocusOrder="0" pos="42 74 324 24" bkgCol="5a9f5656"
         edTextCol="ff000000" edBkgCol="0" labelText="Preset" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15.00000000000000000000" kerning="0.00000000000000000000"
         bold="0" italic="0" justification="36"/>
  <SLIDER name="new slider" id="55444ef392dad61c" memberName="m_slFFTSize"
          virtualName="" explicitFocusOrder="0" pos="175 196 55 55" min="1.00000000000000000000"
          max="100.00000000000000000000" int="1.00000000000000000000" style="RotaryVerticalDrag"
          textBoxPos="TextBoxBelow" textBoxEditable="1" textBoxWidth="45"
          textBoxHeight="12" skewFactor="1.00000000000000000000" needsCallback="1"/>
  <LABEL name="label fftsize slider" id="63e1909b36bc73e6" memberName="m_lPlaceholderFFTSlider"
         virtualName="" explicitFocusOrder="0" pos="183 249 66 23" edTextCol="ff000000"
         edBkgCol="0" labelText="FFT Size" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="13.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <COMBOBOX name="new combo box" id="eac228a14d6444ab" memberName="m_cbSelPreset"
            virtualName="" explicitFocusOrder="0" pos="40 117 152 20" editable="0"
            layout="33" items="" textWhenNonSelected="(select preset)" textWhenNoItems="(no choices)"/>
  <TEXTBUTTON name="new button" id="83ed49f26f64c5d2" memberName="m_tbSelDir"
              virtualName="" explicitFocusOrder="0" pos="201 115 80 24" bgColOff="ff1d1d1d"
              buttonText="Select Folder" connectedEdges="0" needsCallback="1"
              radioGroupId="0"/>
  <TEXTBUTTON name="new button" id="7e3f0ca67dd6d5d1" memberName="m_tbCreatePreset"
              virtualName="" explicitFocusOrder="0" pos="291 115 80 24" bgColOff="ff1d1d1d"
              buttonText="Create Preset" connectedEdges="0" needsCallback="1"
              radioGroupId="0"/>
</JUCER_COMPONENT>

END_JUCER_METADATA
*/
#endif


//[EndFile] You can add extra defines here...
//[/EndFile]
