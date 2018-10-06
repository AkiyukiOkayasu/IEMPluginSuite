/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Daniel Rudrich
 Copyright (c) 2017, 2018 - Institute of Electronic Music and Acoustics (IEM)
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
#include "../MatrixConvolution.h"

//==============================================================================
/*
 */
class MatrixConvolutionInfoBox    : public Component
{
public:
    MatrixConvolutionInfoBox()
    {
    }

    ~MatrixConvolutionInfoBox()
    {
    }

    void setInformation (MatrixConvolutionInformation newInfo)
    {
        info = newInfo;
        repaint();
    }


    void paint (Graphics& g) override
    {
        Rectangle<int> bounds = getLocalBounds();
        const int width = bounds.getWidth();
        const int fontHeight = 17;
        const int baselineOffset = 15;
        const int attHeight = 12;

        g.setColour (Colours::white);
        g.setFont (getLookAndFeel().getTypefaceForFont (Font (12.0f, 2)));
        g.setFont (attHeight);

        if (info.isValid)
        {
            Font font = g.getCurrentFont();
            font.setHeight (attHeight);
            g.setFont (font);
            const int maxAttributeWidth = font.getStringWidth ("LOUDSPEAKERS:");
            const int resStart = maxAttributeWidth + 5;
            const int resWidth = jmax (width - resStart, 0);

            g.drawText ("NAME:", 0, 0, maxAttributeWidth, fontHeight, Justification::bottomRight);
            g.drawText ("DESCRIPTION:", 0, fontHeight, maxAttributeWidth, fontHeight, Justification::bottomRight);

            g.setFont (getLookAndFeel().getTypefaceForFont (Font (12.0f, 1)));
            g.setFont (fontHeight);
            g.drawText (info.name, resStart, 1, resWidth, fontHeight, Justification::bottomLeft);

            String descriptionText = info.description;
            font.setHeight (fontHeight);
            GlyphArrangement arr;
            arr.addJustifiedText (font, descriptionText, resStart, fontHeight + baselineOffset, resWidth, Justification::left);
            arr.draw (g);

            const int descEnd = jmax (fontHeight * 3.0f, arr.getBoundingBox (jmax (0, arr.getNumGlyphs() - 1), 1, true).getBottom());

            font.setHeight (attHeight);
            g.setFont (font);
            g.drawText ("INPUTS:", 0, descEnd, maxAttributeWidth, fontHeight, Justification::bottomRight);
            g.drawText ("OUTPUTS:", 0, descEnd + fontHeight, maxAttributeWidth, fontHeight, Justification::bottomRight);
            g.drawText ("PARTITIONSIZE:", 0, descEnd + 2 * fontHeight, maxAttributeWidth, fontHeight, Justification::bottomRight);
            g.drawText ("MAX N. PARTS.:", 0, descEnd + 3 * fontHeight, maxAttributeWidth, fontHeight, Justification::bottomRight);

            font.setHeight (fontHeight);
            g.setFont (font);
            const int nChIn = info.numInputChannels;
            const int nChOut = info.numOutputChannels;
            g.drawText (String (nChIn) + " channel" + (nChIn != 1 ? "s" : ""), resStart, descEnd + 1, resWidth, fontHeight, Justification::bottomLeft);
            g.drawText (String (nChOut) + " channel" + (nChOut !=  1 ? "s" : ""), resStart, descEnd + fontHeight + 1, resWidth, fontHeight, Justification::bottomLeft);
            g.drawText (String (info.partitionSize) + " samples" , resStart, descEnd + 2 * fontHeight + 1, resWidth, fontHeight, Justification::bottomLeft);
            g.drawText (String (info.maxNumPartitions) + " partitions" , resStart, descEnd + 3 * fontHeight + 1, resWidth, fontHeight, Justification::bottomLeft);

        }
        else
        {
            g.setFont (fontHeight);
            g.drawText ("No configuration loaded.", 20, 1, width, fontHeight, Justification::bottomLeft);
            g.drawMultiLineText (errorText, 20, 30, width - 20);
        }
    }

    void setErrorMessage (String errorMessage)
    {
        errorText = errorMessage;
        repaint();
    }

    void resized() override
    {
    }

private:
    MatrixConvolutionInformation info;
    String errorText {""};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MatrixConvolutionInfoBox)

};
