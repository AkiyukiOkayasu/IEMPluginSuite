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

#pragma once

//[Headers]     -- You can add your own extra header files here --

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

#include "Common.h"
#include "PluginProcessor.h"
#include "../../resources/lookAndFeel/IEM_LaF.h"
#include "../../resources/customComponents/TitleBar.h"
#include "../../resources/customComponents/SimpleLabel.h"
//[/Headers]



//==============================================================================
/**
                                                                    //[Comments]
    An auto-generated component, created by the Projucer.

    Describe your class and how it works here!
                                                                    //[/Comments]
*/
class BinauralAudioProcessorEditor  : public AudioProcessorEditor,
                                      public Timer,
                                      public Slider::Listener,
                                      public Button::Listener
{
public:
    //==============================================================================
    BinauralAudioProcessorEditor (BinauralAudioProcessor* ownerFilter);
    ~BinauralAudioProcessorEditor();

    //==============================================================================
    //[UserMethods]     -- You can add your own custom methods in this section.

    void timerCallback() override;
    void loadAndProcessSofa();
    void loadAndProcessWeights();
    BinauralAudioProcessor* getProcesor() const  {return static_cast<BinauralAudioProcessor*>(getAudioProcessor());};

    //[/UserMethods]

    void paint (Graphics& g) override;
    void resized() override;
    void sliderValueChanged (Slider* sliderThatWasMoved) override;
    void buttonClicked (Button* buttonThatWasClicked) override;



private:
    //[UserVariables]   -- You can add your own custom variables in this section.

    int getInputOrderFromStr(String order)
    {
        if (order == "0th")
            return 1; // TODO
        else if (order == "1st")
            return 1;
        else if (order == "2nd")
            return 2;
        else if (order == "3rd")
            return 3;
        else if (order == "4th")
            return 4;
        else if (order == "5th")
            return 5;
        else if (order == "auto")
            return 1;
        else
            return -1;
    };

    // lookAndFeel class with the IEM plug-in suite design
    LaF globalLaF;
    TitleBar<NoIOWidget, NoIOWidget> title;
    //TitleBar<AmbisonicIOWidget<MaxAllowedInputOrder>, AudioChannelsIOWidget<0,false>> title;
    Footer footer;
    GroupComponent group1, group2, group3;
    SimpleLabel simpleLabelFft, simpleLabelFFTSlider,simpleLabelAvg, simpleLabelOsamp, simpleLabelOrder, simpleLabelInfo,
    simpleLabelWeightsInfo, simpleLabelSofaInfo;
    String m_keepTextAwayFromButton;

    bool gwThreadRunning;
    //[/UserVariables]

    //==============================================================================
    std::unique_ptr<Slider> sliderAvg;
    std::unique_ptr<Label> labelPlaceholderAvg;
    std::unique_ptr<Label> label2;
    std::unique_ptr<Slider> sliderOrder;
    std::unique_ptr<Label> labelPlaceholderOrder;
    std::unique_ptr<TextEditor> textEditorCurPreset;
    std::unique_ptr<TextButton> textButtonLoadPreset;
    std::unique_ptr<TextEditor> textEditorCurSofa;
    std::unique_ptr<Label> labelPlaceholder3;
    std::unique_ptr<Label> labelPlaceholder1;
    std::unique_ptr<TextButton> textButtonLoadSofa;
    std::unique_ptr<Slider> sliderFFTSize;
    std::unique_ptr<Label> labelPlaceholderFFTSlider;


    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BinauralAudioProcessorEditor)
};

//[EndFile] You can add extra defines here...
//[/EndFile]
