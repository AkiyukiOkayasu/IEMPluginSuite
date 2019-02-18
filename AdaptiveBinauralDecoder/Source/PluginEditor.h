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

#pragma once

#include "Common.h"
#include "PluginProcessor.h"
#include "../../resources/lookAndFeel/IEM_LaF.h"
#include "../../resources/customComponents/TitleBar.h"
#include "../../resources/customComponents/SimpleLabel.h"
#include "../../resources/customComponents/ReverseSlider.h"

typedef ReverseSlider::SliderAttachment SliderAttachment;
typedef AudioProcessorValueTreeState::ComboBoxAttachment ComboBoxAttachment;
typedef AudioProcessorValueTreeState::ButtonAttachment ButtonAttachment;


class BinauralAudioProcessorEditor  : public AudioProcessorEditor,
                                      public Timer,
                                      public Slider::Listener,
                                      public ComboBox::Listener,
                                      public Button::Listener
{
public:

    BinauralAudioProcessorEditor (BinauralAudioProcessor& p, AudioProcessorValueTreeState& vts);
    ~BinauralAudioProcessorEditor();
    void timerCallback() override;
    BinauralAudioProcessor* getProcesor() const  {return static_cast<BinauralAudioProcessor*>(getAudioProcessor());};
    void paint (Graphics& g) override;
    void resized() override;
    void sliderValueChanged (Slider* sliderThatWasMoved) override;
    void comboBoxChanged (ComboBox* comboBoxThatHasChanged) override;
    void buttonClicked (Button* buttonThatWasClicked) override;

private:

    void loadAndProcessSofa();
    bool fillPresetComboBox(File dir, String selectFln);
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
    LaF m_globalLaF;
    BinauralAudioProcessor& m_processor;
    AudioProcessorValueTreeState& m_valueTreeState;
    TitleBar<AmbisonicIOWidget<InputOrder, false>, BinauralIOWidget> m_title;
    OSCFooter m_footer;

    // Attachments to create a connection between IOWidgets comboboxes
    // and the associated parameters
    ScopedPointer<ComboBoxAttachment> m_cbOrderSettingAttachment;
    ScopedPointer<ComboBoxAttachment> m_cbNormalizationSettingAttachment;

    GroupComponent m_group1, m_group2, m_group3;
    SimpleLabel m_silFft, m_silFFTSlider, m_silOsamp, m_silOrder, m_silInfo,
    m_silWeightsInfo, m_silSofaInfo;
    SimpleLabel m_silBeta; // label to denote beta version
    ReverseSlider m_slOrder, m_slFFTSize;
    ScopedPointer<SliderAttachment> m_slOrderAttachment, m_slFFTSizeAttachment;
    std::unique_ptr<ComboBox> m_cbSelPreset;
    std::unique_ptr<TextButton> m_tbSelDir;
    std::unique_ptr<TextButton> m_tbCreatePreset;


    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BinauralAudioProcessorEditor)
};
