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
#include "../ReferenceCountedMatrix.h"
#include "../ambisonicTools.h"

//==============================================================================
/*
 */
class MatrixMultiplicationInfoBox    : public Component
{
public:
    MatrixMultiplicationInfoBox()
    {
    }

    ~MatrixMultiplicationInfoBox()
    {
    }

    void setMatrixConfig (ReferenceCountedMatrix::Ptr newMatrixConfig)
    {
        matrix = newMatrixConfig;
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

        if (matrix != nullptr)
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
            g.drawText (matrix->getName(), resStart, 1, resWidth, fontHeight, Justification::bottomLeft);

            String descriptionText = matrix->getDescription();
            font.setHeight (fontHeight);
            GlyphArrangement arr;
            arr.addJustifiedText (font, descriptionText, resStart, fontHeight + baselineOffset, resWidth, Justification::left);
            arr.draw (g);

            const int descEnd = jmax (fontHeight * 3.0f, arr.getBoundingBox (jmax (0, arr.getNumGlyphs() - 1), 1, true).getBottom());

            font.setHeight (attHeight);
            g.setFont (font);
            g.drawText ("INPUTS:", 0, descEnd, maxAttributeWidth, fontHeight, Justification::bottomRight);
            g.drawText ("OUTPUTS:", 0, descEnd + fontHeight, maxAttributeWidth, fontHeight, Justification::bottomRight);

            font.setHeight (fontHeight);
            g.setFont (font);
            const int nChIn = matrix->getNumInputChannels();
            const int nChOut = matrix->getNumOutputChannels();
            g.drawText (String (nChIn) + " channel" + (nChIn > 1 ? "s" : ""), resStart, descEnd + 1, resWidth, fontHeight, Justification::bottomLeft);
            g.drawText (String (nChOut) + " channel" + (nChOut > 1 ? "s" : ""), resStart, descEnd + fontHeight + 1, resWidth, fontHeight, Justification::bottomLeft);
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
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MatrixMultiplicationInfoBox)
    String errorText {""};
    ReferenceCountedMatrix::Ptr matrix {nullptr};
};
