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

#ifndef HMGCELLQUALITY_H_
#define HMGCELLQUALITY_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

class hmgUnstructuredGrid;

/*! \brief Compute the quality of simplicial elements (tetrahedral and triangles).
 *
 *  This is used in the edge collapsing algorithm to prevent the edge collapsing
 *  from creating cells that have a quality that is too low (or a negative volume).
 */

class HMG_EXPORT hmgCellQuality
{
public:
	hmgCellQuality();
	virtual ~hmgCellQuality();

	/*! Initialize
	 */
	void Initialize(hmgUnstructuredGrid * iMesh);
	void Initialize();

	/*! ComputeSimplexQuality
	 *
	 *  Compute the quality of a triangle or tetrahedra element.
	 *  Lowest quality: 0.0
	 *  Highest quality: 1.0
	 *
	 *  Quality is measured as the volume (or area) divided by the average of the square of the edge length
	 *  (with proper exponent to non-dimensionalize it).
	 */
	double ComputeSimplexQuality(int iSimplexCellId);

	/*! ComputeSimplexQuality
	 *
	 *  The quality for tetra is signed.
	 */
	double ComputeTetraQuality(int iTetraCellId);
	double ComputeTetraQuality(hmgArray<hmgCoords, 4> & iTetraPointCoords);

	/*! GetComputedTetraVolume
	 *
	 *   Retrieve the volume that was compute when evaluating the quality of a tetra.
	 *   (This is only valide right after computing the quality of the tetra.)
	 */
	double GetComputedTetraVolume();

	/*! Set/GetUseReferenceNormalTriangle
	 *
	 */
	hmgSetMacro(UseReferenceNormalTriangle, bool);
	hmgGetMacro(UseReferenceNormalTriangle, bool);

	/*! SetReferenceNormalForTriangleQuality
	 *
	 *  If a reference normal is set before each computation of the triangle quality, then the
	 *  triangle quality will be signed. If the dot product of the reference normal and the
	 *  normal of the triangle for which the quality is measured is positive, then the quality
	 *  will be positive otherwise it will be negative.
	 *
	 */
	void SetReferenceNormalForTriangle(hmgCoords & iReferenceNormalTriangle);

	/*! GetTriangleNormalAndArea
	 *
	 *  IMPORTANT NOTE: The triangle quality is not signed. If you need a sign, use the normal
	 *                  to compute it with a dot product with a reference normal.
	 */
	double ComputeTriangleQuality(int iTriangleCellId);
	double ComputeTriangleQuality(hmgArray<hmgCoords, 3> & iTrianglePointCoords);

	/*! GetTriangleNormalAndArea
	 *
	 */
	double GetTriangleNormalAndArea(hmgCoords & oTriangleNormal);

	/*! ComputeTriangleNormal
	 *
	 */
	void ComputeTriangleNormal(int iTriangleCellId, hmgCoords & iTriangleNormal);

	/*! IsTriangleNormalFlipped
	 *
	 */
	bool IsTriangleNormalFlipped(hmgCoords & iReferenceNormal);

	/*! ComputeMeshQualityStatistics
	 *
	 *  Compute the mesh quality for the specified cell type and returns the number of cells of that type that was used
	 *  NOTE: The quality for triangles is not signed (because of 2-D topological domains that do not have tetra neighbors ...)
	 */
	int ComputeMeshQualityStatistics(int iCellType, double & oMinQuality, double & oMaxQuality, double & oAverageQuality);

protected:

	hmgCellQuality(const hmgCellQuality& ){};
	void operator=(const hmgCellQuality&) {};

	hmgUnstructuredGrid * Mesh;
	double                TetraUnitVolumeInverse;
	double                TriangleUnitAreaInverse;
	double                TetraVolume;
	bool                  UseReferenceNormalTriangle;
	bool                  IsReferenceNormalTriangle;
	hmgCoords             ReferenceNormalTriangle;
	double                TriangleArea;
	hmgCoords             TriangleNormal;
};

inline double hmgCellQuality::GetComputedTetraVolume()
{
	return this ->TetraVolume;
}

inline double hmgCellQuality::GetTriangleNormalAndArea(hmgCoords & oTriangleNormal)
{
	return this ->TriangleArea;
}

inline bool hmgCellQuality::IsTriangleNormalFlipped(hmgCoords & iReferenceNormal)
{
	double dotProduct;

	HMG_VDOT(dotProduct, iReferenceNormal, this ->TriangleNormal, 3);

	if(dotProduct < 0.0)
	{
		return true;
	}

	return false;
}

inline void hmgCellQuality::SetReferenceNormalForTriangle(hmgCoords & iReferenceNormalTriangle)
{
	HMG_VCOPY(this ->ReferenceNormalTriangle, iReferenceNormalTriangle, 3);

	this ->IsReferenceNormalTriangle = true;
}

#endif /* HMGCELLQUALITY_H_ */
