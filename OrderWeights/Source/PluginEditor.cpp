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
OrderWeightsAudioProcessorEditor::OrderWeightsAudioProcessorEditor (OrderWeightsAudioProcessor& p, AudioProcessorValueTreeState& vts)
: AudioProcessorEditor (&p), processor (p), valueTreeState(vts)
{
    // ============== BEGIN: essentials ======================
    setLookAndFeel (&globalLaF);

    addAndMakeVisible (&title);
    title.setTitle (String ("Order"), String ("Weights"));
    title.setFont (globalLaF.robotoBold, globalLaF.robotoLight);
    addAndMakeVisible (&footer);
    // ============= END: essentials ========================


    cbNormalizationAtachement = new ComboBoxAttachment (valueTreeState, "useSN3D", *title.getInputWidgetPtr()->getNormCbPointer());
    cbOrderAtachement = new ComboBoxAttachment (valueTreeState, "orderSetting", *title.getInputWidgetPtr()->getOrderCbPointer());

    addAndMakeVisible (tbClipboard);
    tbClipboard.setButtonText("FROM CLIPBOARD");
    tbClipboard.setColour(TextButton::buttonColourId, Colours::cornflowerblue);
    tbClipboard.onClick = [this] () { loadFromClipboard(); };

    for (int o = 0; o < 8; ++o)
    {
        auto handle = lbWeightsForOrder.add (new Label());
        addAndMakeVisible (handle);
        handle->setJustificationType(Justification::centred);
        handle->setEditable (true);
        handle->setExplicitFocusOrder(o + 1);
        lbWeightsForOrderAttachment.add(new LabelAttachment (valueTreeState, "weightForOrder" + String(o), *handle));

        auto slbHandle = slbWeightsForOrder.add (new SimpleLabel());
        addAndMakeVisible(slbHandle);
        slbHandle->setText(getOrderString (o), false, Justification::right);
    }

    // start timer after everything is set up properly
    startTimer (20);

    setResizeLimits (500, 300, 800, 500); // use this to create a resizable GUI
}

OrderWeightsAudioProcessorEditor::~OrderWeightsAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

//==============================================================================
void OrderWeightsAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (globalLaF.ClBackground);
}

void OrderWeightsAudioProcessorEditor::resized()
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

    auto weightsArea = area.removeFromLeft (80);
    for (int i = 0; i < 8; ++i)
    {
        auto weightsRow = weightsArea.removeFromTop (18);
        slbWeightsForOrder.getUnchecked(i)->setBounds (weightsRow.removeFromLeft (20));
        weightsRow.removeFromLeft (8);
        lbWeightsForOrder.getUnchecked(i)->setBounds (weightsRow.removeFromLeft (100));
        weightsArea.removeFromTop (3);
    }

    area.removeFromLeft (20);
    auto loadArea = area.removeFromLeft (120);
    tbClipboard.setBounds (loadArea.removeFromTop(21));

}

void OrderWeightsAudioProcessorEditor::timerCallback()
{
    // === update titleBar widgets according to available input/output channel counts
    int maxInSize, maxOutSize;
    processor.getMaxSize (maxInSize, maxOutSize);
    title.setMaxSize (maxInSize, maxOutSize);
    // ==========================================

    // insert stuff you want to do be done at every timer callback
}

void OrderWeightsAudioProcessorEditor::loadFromClipboard()
{
    // the following code snippet was taken from Matthias Kronlachner's mcfx suite: https://github.com/kronihias/mcfx/

    Array<float> values;
    String content = SystemClipboard::getTextFromClipboard();

    if (content.isNotEmpty())
        return;
    
    content = content.replaceCharacter(',', ' ');
    content = content.replaceCharacter(';', ' ');
    content = content.replaceCharacter('\n', ' ');
    content = content.replaceCharacter('\t', ' ');
    content = content.retainCharacters("-0123456789. ");

    while (content.isNotEmpty())
    {
        const float nr = content.upToFirstOccurrenceOf(" ", false, true).getFloatValue();
        values.add(nr);
        content = content.fromFirstOccurrenceOf(" ", false, true).trim();
    }


    const int nValues = values.size();
    int i = 0;
    for (; i < jmin(8, nValues); ++i)
        lbWeightsForOrder.getUnchecked(i)->setText(String(values[i]), sendNotificationAsync);

    for (; i < 8; ++i)
        lbWeightsForOrder.getUnchecked(i)->setText("0.0", sendNotificationAsync);
}
