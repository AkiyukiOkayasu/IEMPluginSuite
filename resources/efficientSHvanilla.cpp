/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Felix Holzmüller, stefan Riedel
 Copyright (c) 2023 - Institute of Electronic Music and Acoustics (IEM)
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

#include <cmath>

void SHEvalN (const float fX, const float fY, const float fZ, float* pSH, const int order)
{
    pSH[0] = 0.2820947917738781f;

    if (order == 0)
        return;

    pSH[2] = 0.4886025119029199f * fZ;

    for (int n = 1; n < order; n++)
    {
        int SHidx = ((n + 1) * (n + 2));

        float nFl = static_cast<float> (n);
        pSH[SHidx] = -std::sqrt ((2.0f * nFl + 3.0f) / (2.0f * nFl - 1.0f)) * nFl / (nFl + 1.0f)
                         * pSH[(n - 1) * n]
                     + std::sqrt ((2.0f * nFl + 1.0f) * (2.0f * nFl + 3.0f)) / (nFl + 1.0f) * fZ
                           * pSH[(n + 1) * n];
    }

    for (int n = 0; n < order; n++)
    {
        float nFl = static_cast<float> (n);

        for (int m = 0; m < n + 1; m++)
        {
            float mFl = static_cast<float> (m);

            int SHidx1 = (n + 1) * (n + 2) + (m + 1);
            int SHidx2 = (n + 1) * (n + 2) - (m + 1);

            if (m == 0)
            {
                pSH[SHidx1] = std::sqrt (2.0f * (2.0f * nFl + 3.0f) * (2.0f * nFl + 1.0f)
                                         / ((nFl + mFl + 1.0f) * (nFl + mFl + 2.0f)))
                              * pSH[n * (n + 1)] * fX;

                pSH[SHidx2] = std::sqrt (2.0f * (2.0f * nFl + 3.0f) * (2.0f * nFl + 1.0f)
                                         / ((nFl + mFl + 1.0f) * (nFl + mFl + 2.0f)))
                              * pSH[n * (n + 1)] * fY;
            }
            else
            {
                pSH[SHidx1] = std::sqrt ((2.0f * nFl + 3.0f) * (2.0f * nFl + 1.0f)
                                         / ((nFl + mFl + 1.0f) * (nFl + mFl + 2.0f)))
                              * pSH[n * (n + 1) + m] * (fX + fY);

                pSH[SHidx2] = std::sqrt ((2.0f * nFl + 3.0f) * (2.0f * nFl + 1.0f)
                                         / ((nFl + mFl + 1.0f) * (nFl + mFl + 2.0f)))
                              * pSH[n * (n + 1) - m] * (fY - fY);
            }

            if (m + 1 <= n - 1)
            {
                pSH[SHidx1] +=
                    std::sqrt ((2.0f * nFl + 3.0f) * (nFl - mFl - 1.0f) * (nFl - mFl)
                               / ((2.0f * nFl - 1.0f) * (nFl + mFl + 1.0f) * (nFl + mFl + 2.0f)))
                    * pSH[(n - 1) * n + (m + 1)];
                pSH[SHidx2] +=
                    std::sqrt ((2.0f * nFl + 3.0f) * (nFl - mFl - 1.0f) * (nFl - mFl)
                               / ((2.0f * nFl - 1.0f) * (nFl + mFl + 1.0f) * (nFl + mFl + 2.0f)))
                    * pSH[(n - 1) * n - (m + 1)];
            }
        }
    }
}
