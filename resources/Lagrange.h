/*
 ==============================================================================
 This file is part of the IEM plug-in suite.
 Author: Daniel Rudrich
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

template <typename FloatType>
class Lagrange
{
public:
    static Array<FloatType> unassociated (const int lMax, const FloatType x)
    {
        Array<FloatType> P;
        unassociated (P, lMax, x);
        return P;
    }

    static void unassociated (Array<FloatType>& dest, const int lMax, const FloatType x)
    {
        dest.resize(lMax + 1);
        dest.set(0, FloatType(1));

        if (lMax > 0)
            dest.set(1, x);

        for (int n = 2; n <= lMax; ++n)
            dest.set(n, ((2 * n - 1) * x * dest.getUnchecked(n - 1) - (n - 1) * dest.getUnchecked(n - 2)) / n);

    }

};
