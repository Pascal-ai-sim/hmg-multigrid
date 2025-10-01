//=======================================================================
//
// BSD 3-Clause License
//
// Copyright (c) 2025, Pascal Tremblay (Pascal-ai-sim: pascal.tremblay.ai@gmail.com)
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//=======================================================================
//
// C++ Interface: hmgCellQuality
//

#include "hmgInterpolationCurve.h"

hmgInterpolationCurve::hmgInterpolationCurve()
{

}

hmgInterpolationCurve::~hmgInterpolationCurve()
{

}

//-------------------------------------------------------------------------
// Reference:
// Title  : "Point Normal Interpolation for Stereolithography Modelling
// Authors: Walton, DJ; Meek, DS
// Date   : 1995
// Ids    : IRN10053116 ISSN0097-8493
void hmgInterpolationCurve::ComputePointOnCubicBezierCurve(hmgCoords & iFirstPointCoords, hmgCoords & iSecondPointCoords,
                                                           hmgCoords & iFirstPointNormal, hmgCoords & iSecondPointNormal,
                                                           double iParametricCoordinate_U, hmgCoords & oInterpolatedPointCoords)
{
	HMG_VZERO(oInterpolatedPointCoords, 3);

	//Variable names follow what is in paper for clarity ...
	hmgCoords P1P0Vector;
	hmgArray<hmgCoords, 2>  P;
	double d;
	hmgCoords G;
	double a;
	double a0;
	double a1;
	double scale;
	hmgCoords V;
	hmgCoords W;
	double alpha;
	double beta;
	hmgArray<double, 4> uFactors;

	HMG_VCOPY(P[0], iFirstPointCoords,  3);
	HMG_VCOPY(P[1], iSecondPointCoords, 3);

	//Compute d
	HMG_VSUB(P1P0Vector, P[1], P[0], 3);
	HMG_VDOT(d, P1P0Vector, P1P0Vector, 3);
	d = sqrt(d);

	//Compute G
	scale = 1.0 / d;
	HMG_VSCALE(G, scale, P1P0Vector, 3);

	//Compute a, a0, a1
	HMG_VDOT(a, iFirstPointNormal, iSecondPointNormal, 3);
	HMG_VDOT(a0, iFirstPointNormal, G, 3);
	HMG_VDOT(a1, iSecondPointNormal, G, 3);

	//Compute alpha and beta
	double invDenominator = 1.0 / (4 - a * a);
	alpha = 6.0 * (2.0 * a0 + a * a1) * invDenominator;
	beta = 6.0 * (2.0 * a1 + a * a0) * invDenominator;

	//Compute V
	HMG_VSCALE(V, 6.0, G, 3);
	HMG_VSCALE_ADD(V, V, -2.0 * alpha, iFirstPointNormal, 3);
	HMG_VSCALE_ADD(V, V, beta, iSecondPointNormal, 3);
	HMG_VSCALE_ADD(V, P[0], d / 18.0, V, 3);

	//Compute W
	hmgCoords tempW;
	HMG_VSCALE(tempW, 6.0, G, 3);
	HMG_VSCALE_ADD(tempW, tempW, alpha, iFirstPointNormal, 3);
	HMG_VSCALE_ADD(tempW, tempW, -2.0 * beta, iSecondPointNormal, 3);
	HMG_VSCALE_ADD(W, P[1], -d / 18.0, tempW, 3);

	//Compute Q the mid point
	double u = iParametricCoordinate_U;
	double u2 = u * u;
	double oneMinusU = 1 - u;
	double oneMinusU2 = oneMinusU * oneMinusU;
	uFactors[0] = oneMinusU2 * oneMinusU;
	uFactors[1] = oneMinusU2 * u * 3.0;
	uFactors[2] = oneMinusU * u2 * 3.0;
	uFactors[3] = u2 * u;

	HMG_VSCALE(oInterpolatedPointCoords, uFactors[0], P[0], 3);
	HMG_VSCALE_ADD(oInterpolatedPointCoords, oInterpolatedPointCoords, uFactors[1], V, 3);
	HMG_VSCALE_ADD(oInterpolatedPointCoords, oInterpolatedPointCoords, uFactors[2], W, 3);
	HMG_VSCALE_ADD(oInterpolatedPointCoords, oInterpolatedPointCoords, uFactors[3], P[1], 3);
}
