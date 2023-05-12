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
// TODO: Tidy up and generate at compile time/use already generated values

#pragma once

#ifndef sqrt4PI
    #define sqrt4PI 3.544907701811032
#endif

namespace Weights
{
constexpr const static float maxRe[11][11] = {
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 5.7754104119288496e-01f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f,
      7.7520766107019334e-01f,
      4.0142037667287966e-01f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      8.6155075887658639e-01f,
      6.1340456518123299e-01f,
      3.0643144179936538e-01f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      9.0644136637224459e-01f,
      7.3245392600617265e-01f,
      5.0224998490808703e-01f,
      2.4736484001129033e-01f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      9.3263709143129281e-01f,
      8.0471791647013236e-01f,
      6.2909156744472861e-01f,
      4.2321128963220900e-01f,
      2.0719132924646289e-01f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      9.4921830632793713e-01f,
      8.5152308960211620e-01f,
      7.1432330396679700e-01f,
      5.4794300713180655e-01f,
      3.6475291657556469e-01f,
      1.7813609450688817e-01f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      9.6036452263662697e-01f,
      8.8345002450861454e-01f,
      7.7381375334313540e-01f,
      6.3791321433685355e-01f,
      4.8368159255186721e-01f,
      3.2000849790781744e-01f,
      1.5616185043093761e-01f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      9.6821187253860719e-01f,
      9.0615134518707463e-01f,
      8.1676956951918755e-01f,
      7.0429698119896245e-01f,
      5.7402000256653396e-01f,
      4.3200298186005842e-01f,
      2.8477077038823628e-01f,
      1.3896946745092906e-01f,
      0.0f,
      0.0f },
    { 1.0f,
      9.7394286645996453e-01f,
      9.2284706069237810e-01f,
      8.4870527501816984e-01f,
      7.5439798905977162e-01f,
      6.4356875183517614e-01f,
      5.2046686648194795e-01f,
      3.8976462612773916e-01f,
      2.5635738660744556e-01f,
      1.2515551179321976e-01f,
      0.0f },
    { 1.0f,
      9.7825456929095156e-01f,
      9.3547300350793794e-01f,
      8.7304818735598366e-01f,
      7.9300615973035049e-01f,
      6.9793286873296723e-01f,
      5.9088089970138136e-01f,
      4.7525971544533147e-01f,
      3.5471356570062806e-01f,
      2.3299167842794244e-01f,
      1.1381562152435022e-01f }
};

constexpr const static float inPhase[11][11] = {
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 3.3333333333333331e-01f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f,
      5.0000000000000000e-01f,
      1.0000000000000001e-01f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      5.9999999999999998e-01f,
      2.0000000000000001e-01f,
      2.8571428571428571e-02f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      6.6666666666666663e-01f,
      2.8571428571428570e-01f,
      7.1428571428571425e-02f,
      7.9365079365079361e-03f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      7.1428571428571430e-01f,
      3.5714285714285715e-01f,
      1.1904761904761904e-01f,
      2.3809523809523808e-02f,
      2.1645021645021645e-03f,
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      7.5000000000000000e-01f,
      4.1666666666666669e-01f,
      1.6666666666666666e-01f,
      4.5454545454545456e-02f,
      7.5757575757575760e-03f,
      5.8275058275058275e-04f,
      0.0f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      7.7777777777777779e-01f,
      4.6666666666666667e-01f,
      2.1212121212121213e-01f,
      7.0707070707070704e-02f,
      1.6317016317016316e-02f,
      2.3310023310023310e-03f,
      1.5540015540015540e-04f,
      0.0f,
      0.0f,
      0.0f },
    { 1.0f,
      8.0000000000000004e-01f,
      5.0909090909090904e-01f,
      2.5454545454545452e-01f,
      9.7902097902097904e-02f,
      2.7972027972027972e-02f,
      5.5944055944055944e-03f,
      6.9930069930069930e-04f,
      4.1135335252982309e-05f,
      0.0f,
      0.0f },
    { 1.0f,
      8.1818181818181823e-01f,
      5.4545454545454541e-01f,
      2.9370629370629370e-01f,
      1.2587412587412589e-01f,
      4.1958041958041960e-02f,
      1.0489510489510490e-02f,
      1.8510900863842039e-03f,
      2.0567667626491157e-04f,
      1.0825088224469030e-05f,
      0.0f },
    { 1.0f,
      8.3333333333333337e-01f,
      5.7692307692307687e-01f,
      3.2967032967032966e-01f,
      1.5384615384615385e-01f,
      5.7692307692307696e-02f,
      1.6968325791855202e-02f,
      3.7707390648567120e-03f,
      5.9537985234579664e-04f,
      5.9537985234579660e-05f,
      2.8351421540276031e-06f }
};

constexpr const static float basic[11][11] = {
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
};

static constexpr const float n3d2sn3d[11] = { 1.0000000000000000e+00f, 5.7735026918962584e-01f,
                                              4.4721359549995793e-01f, 3.7796447300922720e-01f,
                                              3.3333333333333331e-01f, 3.0151134457776363e-01f,
                                              2.7735009811261457e-01f, 2.5819888974716110e-01f,
                                              2.4253562503633297e-01f, 2.2941573387056174e-01f,
                                              2.1821789023599239e-01f };
} // namespace Weights

struct WeightsHelper
{
public:
    enum Normalization
    {
        BasicDecode,
        OnAxis,
        ConstantEnergy
    };

    static void applyNormalization (float* weights,
                                    const float order,
                                    const int decodeOrder,
                                    const Normalization normalization,
                                    const bool useSN3D = false)
    {
        float orderBlend, integer;
        orderBlend = modff (order, &integer);
        int lowerOrder = juce::roundToInt (integer);

        if (lowerOrder == MAX_AMBISONIC_ORDER)
        {
            lowerOrder = MAX_AMBISONIC_ORDER - 1;
            orderBlend = 1.0f;
        }

        int higherOrder = lowerOrder + 1;

        if (normalization == Normalization::BasicDecode)
        {
            const float correction = decodeCorrection (order) / decodeCorrection (decodeOrder);

            for (int i = 0; i <= decodeOrder; ++i)
                weights[i] *= correction;
        }

        else if (normalization == Normalization::OnAxis)
        {
            const float ssqrt4PI = 3.544907701811032f;
            float correction;

            float sum = 0.0f;
            for (int i = 0; i <= decodeOrder; ++i)
                sum += (2 * i + 1) * weights[i];

            if (higherOrder > decodeOrder)
                correction = ssqrt4PI * decodeCorrection (order) / decodeCorrection (decodeOrder)
                             / decodeCorrection (decodeOrder);
            else
                correction = ssqrt4PI / decodeCorrection (decodeOrder);

            correction = correction / sum;

            for (int i = 0; i <= decodeOrder; ++i)
                weights[i] *= correction;
        }

        else // ConstantEnergy
        {
            float sum = 0.0f;
            for (int i = 0; i <= decodeOrder; ++i)
                sum += weights[i] * weights[i] * (2 * i + 1);
            sum = 1.0f / sqrt (sum) * (decodeOrder + 1);

            for (int i = 0; i < decodeOrder; ++i)
                weights[i] *= sum;
        }

        if (useSN3D) // apply SN3D normalization
        {
            juce::FloatVectorOperations::multiply (weights, Weights::n3d2sn3d, decodeOrder + 1);
        }
    }

    static void getWeights (const float order,
                            const float shape,
                            float* dest,
                            const int decodeOrder,
                            Normalization normalization)
    {
        float weights[MAX_AMBISONIC_ORDER + 1];
        for (int i = 0; i <= decodeOrder; ++i)
            weights[i] = 0.0f;

        getWeights (order, shape, weights);

        // Normalization
        applyNormalization (weights, order, decodeOrder, normalization);
        //

        for (int i = 0; i <= decodeOrder; ++i)
            dest[i] = weights[i];
    }

    /** Returns number of weights
     shape: 0: basic, 0.5: maxrE, 1.0: inPhase
     */
    static int getWeights (const float order, const float shape, float* dest)
    {
        float orderBlend, integer;
        modff (order, &integer);
        orderBlend = getFractionalOrderBlendFactor (order);
        int lowerOrder = juce::roundToInt (integer);

        if (lowerOrder == MAX_AMBISONIC_ORDER)
        {
            lowerOrder = MAX_AMBISONIC_ORDER - 1;
            orderBlend = 1.0f;
        }
        int higherOrder = lowerOrder + 1;

        float tempWeights[8];

        if (shape >= 0.5f)
        {
            const float blend = shape * 2.0f - 1.0f;
            for (int i = 0; i <= higherOrder; ++i)
            {
                tempWeights[i] = (1.0f - blend) * Weights::maxRe[lowerOrder][i]
                                 + blend * Weights::inPhase[lowerOrder][i];
                tempWeights[i] *= (1.0f - orderBlend);
                tempWeights[i] += orderBlend
                                  * ((1.0f - blend) * Weights::maxRe[higherOrder][i]
                                     + blend * Weights::inPhase[higherOrder][i]);
                ;
            }
        }
        else
        {
            const float blend = shape * 2.0f;
            for (int i = 0; i <= higherOrder; ++i)
            {
                tempWeights[i] = (1.0f - blend) * Weights::basic[lowerOrder][i]
                                 + blend * Weights::maxRe[lowerOrder][i];
                tempWeights[i] *= (1.0f - orderBlend);
                tempWeights[i] += orderBlend
                                  * ((1.0f - blend) * Weights::basic[higherOrder][i]
                                     + blend * Weights::maxRe[higherOrder][i]);
                ;
            }
        }

        // copy weights to destination
        for (int i = 0; i <= higherOrder; ++i)
        {
            dest[i] = tempWeights[i];
        }

        return higherOrder + 1;
    }

    static float decodeCorrection (const float N) { return sqrt4PI / (N + 1.0f) / (N + 1.0f); };

private:
    /*
     Returns the correction optimized order blend factor for the fractional order N.
     */
    static float getFractionalOrderBlendFactor (const float N)
    {
        float f, n;
        f = modff (N, &n);
        return getFractionalOrderBlendFactor (n, f);
    }

    /*
     Returns the correction optimized order blend factor for fractional orders.
     */
    static float getFractionalOrderBlendFactor (const float truncatedOrder, const float fraction)
    {
        return fraction * (fraction + 2 * truncatedOrder + 2) / (2 * truncatedOrder + 3);
    }
};
