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


#include "utility.h"


// ==============================================================================
// Double
void vecresize(Vec1Double& v, const int d1)
{
    v.resize(d1);
}


void vecresize(Vec2Double& v, const int d1, const int d2)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2);
}


void vecresize(Vec3Double& v, const int d1, const int d2, const int d3)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3);
}


void vecresize(Vec4Double& v, const int d1, const int d2, const int d3, const int d4)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3, d4);
}

void vecresize(Vec5Double& v, const int d1, const int d2, const int d3, const int d4, const int d5)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3, d4, d5);
}


// ==============================================================================
// Float
void vecresize(Vec1Float& v, const int d1)
{
    v.resize(d1);
}


void vecresize(Vec2Float& v, const int d1, const int d2)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2);
}

void vecresize(Vec3Float& v, const int d1, const int d2, const int d3)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3);
}


void vecresize(Vec4Float& v, const int d1, const int d2, const int d3, const int d4)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3, d4);
}


void vecresize(Vec5Float& v, const int d1, const int d2, const int d3, const int d4, const int d5)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2, d3, d4, d5);
}


// ==============================================================================
// Int
void vecresize(Vec1Int& v, const int d1)
{
    v.resize(d1);
}


void vecresize(Vec2Int& v, const int d1, const int d2)
{
    v.resize(d1);
    for (int d1c=0; d1c<d1; d1c++)
        vecresize(v[d1c], d2);
}

