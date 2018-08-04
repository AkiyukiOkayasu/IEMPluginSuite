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
    gwThreadRunning = false;
    //[/Constructor_pre]

    sliderAvg.reset (new Slider ("new slider"));
    addAndMakeVisible (sliderAvg.get());
    sliderAvg->setRange (0, 1, 0.001);
    sliderAvg->setSliderStyle (Slider::LinearHorizontal);
    sliderAvg->setTextBoxStyle (Slider::TextBoxRight, false, 45, 16);
    sliderAvg->addListener (this);

    sliderAvg->setBounds (161, 184, 170, 19);

    labelPlaceholderAvg.reset (new Label ("new label",
                                          TRANS("Averaging")));
    addAndMakeVisible (labelPlaceholderAvg.get());
    labelPlaceholderAvg->setFont (Font (13.00f, Font::plain).withTypefaceStyle ("Regular"));
    labelPlaceholderAvg->setJustificationType (Justification::centredLeft);
    labelPlaceholderAvg->setEditable (false, false, false);
    labelPlaceholderAvg->setColour (TextEditor::textColourId, Colours::black);
    labelPlaceholderAvg->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    labelPlaceholderAvg->setBounds (53, 178, 77, 23);

    label2.reset (new Label ("new label",
                             TRANS("bla\n")));
    addAndMakeVisible (label2.get());
    label2->setFont (Font (15.00f, Font::plain).withTypefaceStyle ("Regular"));
    label2->setJustificationType (Justification::centredLeft);
    label2->setEditable (false, false, false);
    label2->setColour (TextEditor::textColourId, Colours::black);
    label2->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    label2->setBounds (504, 306, 30, 24);

    sliderOrder.reset (new Slider ("new slider"));
    addAndMakeVisible (sliderOrder.get());
    sliderOrder->setRange (1, 100, 1);
    sliderOrder->setSliderStyle (Slider::LinearHorizontal);
    sliderOrder->setTextBoxStyle (Slider::TextBoxRight, false, 45, 16);
    sliderOrder->addListener (this);

    sliderOrder->setBounds (161, 156, 170, 19);

    labelPlaceholderOrder.reset (new Label ("new label",
                                            TRANS("Accuracy")));
    addAndMakeVisible (labelPlaceholderOrder.get());
    labelPlaceholderOrder->setFont (Font (13.00f, Font::plain).withTypefaceStyle ("Regular"));
    labelPlaceholderOrder->setJustificationType (Justification::centredLeft);
    labelPlaceholderOrder->setEditable (false, false, false);
    labelPlaceholderOrder->setColour (TextEditor::textColourId, Colours::black);
    labelPlaceholderOrder->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    labelPlaceholderOrder->setBounds (53, 152, 67, 23);

    textEditorCurPreset.reset (new TextEditor ("new text editor"));
    addAndMakeVisible (textEditorCurPreset.get());
    textEditorCurPreset->setMultiLine (false);
    textEditorCurPreset->setReturnKeyStartsNewLine (false);
    textEditorCurPreset->setReadOnly (true);
    textEditorCurPreset->setScrollbarsShown (true);
    textEditorCurPreset->setCaretVisible (false);
    textEditorCurPreset->setPopupMenuEnabled (true);
    textEditorCurPreset->setColour (TextEditor::textColourId, Colours::white);
    textEditorCurPreset->setText (String());

    textEditorCurPreset->setBounds (44, 100, 230, 20);

    textButtonLoadPreset.reset (new TextButton ("new button"));
    addAndMakeVisible (textButtonLoadPreset.get());
    textButtonLoadPreset->setButtonText (TRANS("Select"));
    textButtonLoadPreset->addListener (this);
    textButtonLoadPreset->setColour (TextButton::buttonColourId, Colour (0xff1d1d1d));

    textButtonLoadPreset->setBounds (285, 101, 60, 19);

    textEditorCurSofa.reset (new TextEditor ("new text editor"));
    addAndMakeVisible (textEditorCurSofa.get());
    textEditorCurSofa->setMultiLine (false);
    textEditorCurSofa->setReturnKeyStartsNewLine (false);
    textEditorCurSofa->setReadOnly (true);
    textEditorCurSofa->setScrollbarsShown (true);
    textEditorCurSofa->setCaretVisible (false);
    textEditorCurSofa->setPopupMenuEnabled (true);
    textEditorCurSofa->setColour (TextEditor::textColourId, Colours::white);
    textEditorCurSofa->setText (String());

    textEditorCurSofa->setBounds (44, 251, 230, 20);

    labelPlaceholder3.reset (new Label ("new label",
                                        TRANS("Process HRTF")));
    addAndMakeVisible (labelPlaceholder3.get());
    labelPlaceholder3->setFont (Font (15.00f, Font::plain).withTypefaceStyle ("Regular"));
    labelPlaceholder3->setJustificationType (Justification::centred);
    labelPlaceholder3->setEditable (false, false, false);
    labelPlaceholder3->setColour (TextEditor::textColourId, Colours::black);
    labelPlaceholder3->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    labelPlaceholder3->setBounds (44, 217, 150, 24);

    labelPlaceholder1.reset (new Label ("new label",
                                        TRANS("Load Weights")));
    addAndMakeVisible (labelPlaceholder1.get());
    labelPlaceholder1->setFont (Font (15.00f, Font::plain).withTypefaceStyle ("Regular"));
    labelPlaceholder1->setJustificationType (Justification::centred);
    labelPlaceholder1->setEditable (false, false, false);
    labelPlaceholder1->setColour (TextEditor::textColourId, Colours::black);
    labelPlaceholder1->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    labelPlaceholder1->setBounds (44, 66, 150, 24);

    textButtonLoadSofa.reset (new TextButton ("new button"));
    addAndMakeVisible (textButtonLoadSofa.get());
    textButtonLoadSofa->setButtonText (TRANS("Select"));
    textButtonLoadSofa->addListener (this);
    textButtonLoadSofa->setColour (TextButton::buttonColourId, Colour (0xff1d1d1d));

    textButtonLoadSofa->setBounds (285, 252, 60, 19);

    sliderFFTSize.reset (new Slider ("new slider"));
    addAndMakeVisible (sliderFFTSize.get());
    sliderFFTSize->setRange (0, 1, 1);
    sliderFFTSize->setSliderStyle (Slider::LinearHorizontal);
    sliderFFTSize->setTextBoxStyle (Slider::TextBoxRight, false, 45, 16);
    sliderFFTSize->addListener (this);

    sliderFFTSize->setBounds (161, 132, 170, 19);

    labelPlaceholderFFTSlider.reset (new Label ("label fftsize slider",
                                                TRANS("FFT Size")));
    addAndMakeVisible (labelPlaceholderFFTSlider.get());
    labelPlaceholderFFTSlider->setFont (Font (13.00f, Font::plain).withTypefaceStyle ("Regular"));
    labelPlaceholderFFTSlider->setJustificationType (Justification::centredLeft);
    labelPlaceholderFFTSlider->setEditable (false, false, false);
    labelPlaceholderFFTSlider->setColour (TextEditor::textColourId, Colours::black);
    labelPlaceholderFFTSlider->setColour (TextEditor::backgroundColourId, Colour (0x00000000));

    labelPlaceholderFFTSlider->setBounds (53, 128, 66, 23);


    //[UserPreSize]

    textEditorCurPreset->setColour(TextEditor::textColourId, Colours::lightgrey);
    textEditorCurSofa->setColour(TextEditor::textColourId, Colours::lightgrey);

    //[/UserPreSize]

    setSize (400, 300);


    //[Constructor] You can add your own custom stuff here..

    setLookAndFeel (&globalLaF);

    // make title and footer visible, and set the PluginName
    addAndMakeVisible(&title);
    title.setTitle(String("Adaptive"),String("BinauralDecoder"));
    title.setFont(globalLaF.robotoBold, globalLaF.robotoLight);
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
    title.setBounds (headerArea);
    area.removeFromTop(10);
    area.removeFromBottom(5);
    // =========== END: header and footer =================


    /* custom components */

    addAndMakeVisible(&group1);
    group1.setText(labelPlaceholder1->getText());
    group1.setTextLabelPosition (Justification::centredLeft);
    group1.setColour (GroupComponent::outlineColourId, globalLaF.ClSeperator);
    group1.setColour (GroupComponent::textColourId, Colours::white);
    //group1.setLookAndFeel(&globalLaF);
    group1.setVisible(true);

//    addAndMakeVisible(&group2);
//    group2.setText(labelPlaceholder2->getText());
//    group2.setTextLabelPosition (Justification::centredLeft);
//    group2.setColour (GroupComponent::outlineColourId, globalLaF.ClSeperator);
//    group2.setColour (GroupComponent::textColourId, Colours::white);
//    //group2.setLookAndFeel(&globalLaF);
//    group2.setVisible(true);

    addAndMakeVisible(&group3);
    group3.setText(labelPlaceholder3->getText());
    group3.setTextLabelPosition (Justification::centredLeft);
    group3.setColour (GroupComponent::outlineColourId, globalLaF.ClSeperator);
    group3.setColour (GroupComponent::textColourId, Colours::white);
    //group3.setLookAndFeel(&globalLaF);
    group3.setVisible(true);


//    addAndMakeVisible(&simpleLabelFft);
//    simpleLabelFft.setText(labelPlaceholderFft->getText());
    addAndMakeVisible(&simpleLabelFFTSlider);
    simpleLabelFFTSlider.setText(labelPlaceholderFFTSlider->getText());
    simpleLabelFFTSlider.setJustification(labelPlaceholderFFTSlider->getJustificationType());
    addAndMakeVisible(&simpleLabelAvg);
    simpleLabelAvg.setText(labelPlaceholderAvg->getText());
    simpleLabelAvg.setJustification(labelPlaceholderAvg->getJustificationType());
    addAndMakeVisible(&simpleLabelOsamp);
    addAndMakeVisible(&simpleLabelOrder);
    simpleLabelOrder.setText(labelPlaceholderOrder->getText());
    simpleLabelOrder.setJustification(labelPlaceholderOrder->getJustificationType());
    addAndMakeVisible(&simpleLabelInfo);
//    simpleLabelInfo.setText(labelPlaceholderInfo->getText());


    /* standard component adjustments */
    sliderFFTSize->setChangeNotificationOnlyOnRelease(true);
    sliderFFTSize->setRange (ownerFilter->getMinFftSize(), ownerFilter->getMaxFftSize(),
                             ownerFilter->getFftSizeStep());
    sliderFFTSize->setValue(ownerFilter->getFftSize());
    sliderFFTSize->valueChanged();
    sliderFFTSize->setColour(Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[1]);

    sliderAvg->setChangeNotificationOnlyOnRelease(false);
    sliderAvg->setRange(0, 1, 0.001);
    sliderAvg->setValue(ownerFilter->getDoaAvgIIR());
    sliderAvg->setColour(Slider::rotarySliderOutlineColourId, Colours::blue);


    sliderOrder->setChangeNotificationOnlyOnRelease(true);
    sliderOrder->setRange (1, ownerFilter->getMaxShOrderToDisplay(), 1);
    sliderOrder->setValue(ownerFilter->getShOrder());
    sliderOrder->setColour(Slider::rotarySliderOutlineColourId, globalLaF.ClWidgetColours[0]);

    textEditorCurSofa->setTextToShowWhenEmpty("No file selected.", juce::Colours::grey);
    textEditorCurPreset->setTextToShowWhenEmpty("No file selected.", juce::Colours::grey);

    if (!ownerFilter->getWeightsFln().isEmpty()) {
        textEditorCurPreset->setText(ownerFilter->getWeightsFln());
    }


    /* set placeholders invisible */
    labelPlaceholder1->setVisible(false);
//    labelPlaceholder2->setVisible(false);
    labelPlaceholder3->setVisible(false);
//    labelPlaceholderFft->setVisible(false);
    labelPlaceholderFFTSlider->setVisible(false);
    labelPlaceholderAvg->setVisible(false);
    labelPlaceholderOrder->setVisible(false);
//    labelPlaceholderInfo->setVisible(false);

    startTimer(CALLBACK_INTERVAL); // update timer every N ms

    //[/Constructor]
}

BinauralAudioProcessorEditor::~BinauralAudioProcessorEditor()
{
    //[Destructor_pre]. You can add your own custom destruction code here..
    //[/Destructor_pre]

    sliderAvg = nullptr;
    labelPlaceholderAvg = nullptr;
    label2 = nullptr;
    sliderOrder = nullptr;
    labelPlaceholderOrder = nullptr;
    textEditorCurPreset = nullptr;
    textButtonLoadPreset = nullptr;
    textEditorCurSofa = nullptr;
    labelPlaceholder3 = nullptr;
    labelPlaceholder1 = nullptr;
    textButtonLoadSofa = nullptr;
    sliderFFTSize = nullptr;
    labelPlaceholderFFTSlider = nullptr;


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
    g.fillAll (globalLaF.ClBackground);
    //[/UserPaint]
}

void BinauralAudioProcessorEditor::resized()
{
    //[UserPreResize] Add your own custom resize code here..
    //[/UserPreResize]

    //[UserResized] Add your own custom resize handling here..

    group1.setBounds(labelPlaceholder1->getBounds());
    group3.setBounds(labelPlaceholder3->getBounds());
    simpleLabelFFTSlider.setBounds(labelPlaceholderFFTSlider->getBounds());
    simpleLabelAvg.setBounds(labelPlaceholderAvg->getBounds());
    simpleLabelOrder.setBounds(labelPlaceholderOrder->getBounds());

    //[/UserResized]
}

void BinauralAudioProcessorEditor::sliderValueChanged (Slider* sliderThatWasMoved)
{
    //[UsersliderValueChanged_Pre]
    cout << "sliderValueChanged " << sliderThatWasMoved->getName() << endl;
    BinauralAudioProcessor* ourProcessor = getProcesor();
    //[/UsersliderValueChanged_Pre]

    if (sliderThatWasMoved == sliderAvg.get())
    {
        //[UserSliderCode_sliderAvg] -- add your slider handling code here..
        float newValue = (float)sliderAvg->getValue();
        ourProcessor->setDoaAvgIIR(newValue);
        //[/UserSliderCode_sliderAvg]
    }
    else if (sliderThatWasMoved == sliderOrder.get())
    {
        //[UserSliderCode_sliderOrder] -- add your slider handling code here..
        int newValue = (int)sliderOrder->getValue();
        if (newValue != ourProcessor->getShOrder()) {
            ourProcessor->setRequestedShOrder(newValue);
            ourProcessor->paramChangeProcedure();
        }
        //[/UserSliderCode_sliderOrder]
    }
    else if (sliderThatWasMoved == sliderFFTSize.get())
    {
        //[UserSliderCode_sliderFFTSize] -- add your slider handling code here..
//        ourProcessor->getFftSizeFromIdx(sliderFFTSize->getValue());
        int newFftSize = sliderFFTSize->getValue();
        if (newFftSize != ourProcessor->getFftSize()) {
            ourProcessor->setRequestedFftSize(newFftSize);
            ourProcessor->paramChangeProcedure();
        }
        //[/UserSliderCode_sliderFFTSize]
    }

    //[UsersliderValueChanged_Post]
    //[/UsersliderValueChanged_Post]
}

void BinauralAudioProcessorEditor::buttonClicked (Button* buttonThatWasClicked)
{
    //[UserbuttonClicked_Pre]
    cout << "buttonClicked " << buttonThatWasClicked->getName() << endl;
    BinauralAudioProcessor* ourProcessor = getProcesor();
    String path    = ourProcessor->getUserDataPath();
    //[/UserbuttonClicked_Pre]

    if (buttonThatWasClicked == textButtonLoadPreset.get())
    {
        //[UserButtonCode_textButtonLoadPreset] -- add your button handler code here..

        loadAndProcessWeights();

        //[/UserButtonCode_textButtonLoadPreset]
    }
    else if (buttonThatWasClicked == textButtonLoadSofa.get())
    {
        //[UserButtonCode_textButtonLoadSofa] -- add your button handler code here..

        loadAndProcessSofa();

        //[/UserButtonCode_textButtonLoadSofa]
    }

    //[UserbuttonClicked_Post]
    //[/UserbuttonClicked_Post]
}



//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...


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
            simpleLabelSofaInfo.setVisible(false);
            ourProcessor->setCurSofa(sofa.getFullPathName());
            textEditorCurSofa->setText(sofa.getFullPathName());
            ourProcessor->genWeights();
        }
        else{
            simpleLabelSofaInfo.setVisible(true);
            ourProcessor->setCurSofa("");
        }
    }
    else {
        simpleLabelSofaInfo.setVisible(true);
        ourProcessor->setCurSofa("");
    }
}


//==============================================================================
void BinauralAudioProcessorEditor::loadAndProcessWeights()
{
    BinauralAudioProcessor* ourProcessor = getProcesor();
    File weights;
    File whereToLook = ourProcessor->getCurSearchPath();
    String ending("*");
    ending.append(NcWeightsEnding, NcWeightsEnding.length());

    FileChooser myChooser ("Please select the weights file you want to load...", whereToLook, ending);

    if (myChooser.browseForFileToOpen()) {
        weights = myChooser.getResult();
        if (weights.existsAsFile()) {
            cout << "Selected file: " << weights.getFullPathName() << endl;
            ourProcessor->setCurSearchPath(weights.getParentDirectory());
            simpleLabelWeightsInfo.setVisible(false);
            ourProcessor->setWeightsFln(weights.getFullPathName());
            textEditorCurPreset->setText(ourProcessor->getWeightsFln());
            ourProcessor->paramChangeProcedure();
            sliderOrder->setRange (1, ourProcessor->getMaxShOrderToDisplay(), 1);
        }
        else {
            simpleLabelWeightsInfo.setVisible(true);
            ourProcessor->setWeightsFln("");
        }
    }
    else {
        simpleLabelWeightsInfo.setVisible(true);
        ourProcessor->setWeightsFln("");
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
                 fixedSize="1" initialWidth="400" initialHeight="300">
  <BACKGROUND backgroundColour="0"/>
  <SLIDER name="new slider" id="13b11a44df31ca4b" memberName="sliderAvg"
          virtualName="" explicitFocusOrder="0" pos="161 184 170 19" min="0.00000000000000000000"
          max="1.00000000000000000000" int="0.00100000000000000002" style="LinearHorizontal"
          textBoxPos="TextBoxRight" textBoxEditable="1" textBoxWidth="45"
          textBoxHeight="16" skewFactor="1.00000000000000000000" needsCallback="1"/>
  <LABEL name="new label" id="2e8443c9138e7152" memberName="labelPlaceholderAvg"
         virtualName="" explicitFocusOrder="0" pos="53 178 77 23" edTextCol="ff000000"
         edBkgCol="0" labelText="Averaging" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="13.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <LABEL name="new label" id="51e00e88d007b76a" memberName="label2" virtualName=""
         explicitFocusOrder="0" pos="504 306 30 24" edTextCol="ff000000"
         edBkgCol="0" labelText="bla&#10;" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="15.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <SLIDER name="new slider" id="35b3b41928608aff" memberName="sliderOrder"
          virtualName="" explicitFocusOrder="0" pos="161 156 170 19" min="1.00000000000000000000"
          max="100.00000000000000000000" int="1.00000000000000000000" style="LinearHorizontal"
          textBoxPos="TextBoxRight" textBoxEditable="1" textBoxWidth="45"
          textBoxHeight="16" skewFactor="1.00000000000000000000" needsCallback="1"/>
  <LABEL name="new label" id="2fd354cba762eb5c" memberName="labelPlaceholderOrder"
         virtualName="" explicitFocusOrder="0" pos="53 152 67 23" edTextCol="ff000000"
         edBkgCol="0" labelText="Accuracy" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="13.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
  <TEXTEDITOR name="new text editor" id="f4835814feb46e32" memberName="textEditorCurPreset"
              virtualName="" explicitFocusOrder="0" pos="44 100 230 20" textcol="ffffffff"
              initialText="" multiline="0" retKeyStartsLine="0" readonly="1"
              scrollbars="1" caret="0" popupmenu="1"/>
  <TEXTBUTTON name="new button" id="6711de947cde190a" memberName="textButtonLoadPreset"
              virtualName="" explicitFocusOrder="0" pos="285 101 60 19" bgColOff="ff1d1d1d"
              buttonText="Select" connectedEdges="0" needsCallback="1" radioGroupId="0"/>
  <TEXTEDITOR name="new text editor" id="2e3c91bef9b78d12" memberName="textEditorCurSofa"
              virtualName="" explicitFocusOrder="0" pos="44 251 230 20" textcol="ffffffff"
              initialText="" multiline="0" retKeyStartsLine="0" readonly="1"
              scrollbars="1" caret="0" popupmenu="1"/>
  <LABEL name="new label" id="ced0efbef5be476" memberName="labelPlaceholder3"
         virtualName="" explicitFocusOrder="0" pos="44 217 150 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Process HRTF" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15.00000000000000000000" kerning="0.00000000000000000000"
         bold="0" italic="0" justification="36"/>
  <LABEL name="new label" id="e327deab95058d0b" memberName="labelPlaceholder1"
         virtualName="" explicitFocusOrder="0" pos="44 66 150 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Load Weights" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15.00000000000000000000" kerning="0.00000000000000000000"
         bold="0" italic="0" justification="36"/>
  <TEXTBUTTON name="new button" id="61de2bd9cf8483" memberName="textButtonLoadSofa"
              virtualName="" explicitFocusOrder="0" pos="285 252 60 19" bgColOff="ff1d1d1d"
              buttonText="Select" connectedEdges="0" needsCallback="1" radioGroupId="0"/>
  <SLIDER name="new slider" id="55444ef392dad61c" memberName="sliderFFTSize"
          virtualName="" explicitFocusOrder="0" pos="161 132 170 19" min="0.00000000000000000000"
          max="1.00000000000000000000" int="1.00000000000000000000" style="LinearHorizontal"
          textBoxPos="TextBoxRight" textBoxEditable="1" textBoxWidth="45"
          textBoxHeight="16" skewFactor="1.00000000000000000000" needsCallback="1"/>
  <LABEL name="label fftsize slider" id="63e1909b36bc73e6" memberName="labelPlaceholderFFTSlider"
         virtualName="" explicitFocusOrder="0" pos="53 128 66 23" edTextCol="ff000000"
         edBkgCol="0" labelText="FFT Size" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="13.00000000000000000000"
         kerning="0.00000000000000000000" bold="0" italic="0" justification="33"/>
</JUCER_COMPONENT>

END_JUCER_METADATA
*/
#endif


//[EndFile] You can add extra defines here...
//[/EndFile]
