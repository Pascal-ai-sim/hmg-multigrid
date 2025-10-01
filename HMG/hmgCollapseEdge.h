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

#ifndef HMGCOLLAPSEEDGE_H_
#define HMGCOLLAPSEEDGE_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "hmgCellQuality.h"
#include "hmgCellAngle.h"
#include "hmgInterpolationCurve.h"

class hmgUnstructuredGrid;
class vtkIdList;
class hmgMeshViewer;
class hmgCheckMeshIntegrity;
class vtkPoints;

/*! \brief Performs edge collapsing.
 *
 *  Edge collapsing is only performed if the remaining cells have a quality that is above
 *  a prescribed threshold.
 *
 *  Options provided:
 *  - move the remaining point after the collapse to the mid-point of the initial edge or not.
 *    The mid-point edge option results in a better mesh quality in general, but the location
 *    of initial points is not preserved.
 *  - project the remaining points for edges that are on the boundary of the domain on
 *    a Bezier curve to better respect the initial geometry, which is not explicitly constructed.
 *  - prevent excessive coarsening on curved boundaries
 */

class HMG_EXPORT hmgCollapseEdge
{
public:
	hmgCollapseEdge();
	virtual ~hmgCollapseEdge();

	/*! Initialize
	 */
	void Initialize(hmgUnstructuredGrid * iMesh);

	/*! Set/GetUseMidPointOption
	 *
	 *  If this is to true, which is the default option, the collapse will be performed by placing
	 *  the point left after the collapse at the mid-point of the initial edge (if this is topologically
	 *  acceptable).
	 *
	 */
	hmgSetMacro(UseMidPointOption, bool);
	hmgGetMacro(UseMidPointOption, bool);

	/*! Set/GetProjectMidPointToBezierCurve
	 *
	 * For edges that are on the boundary of the domain, the mid-point edge is projected to a Bezier
	 * curve reconstructed using the normals at the point (before collapsing the edge).
	 */
	hmgSetMacro(ProjectMidPointToBezierCurve, bool);
	hmgGetMacro(ProjectMidPointToBezierCurve, bool);

	/*! Set/GetPreventExcessiveCoarseningOnCurvedSurfaces
	 *
	 */
	hmgSetMacro(PreventExcessiveCoarseningOnCurvedSurfaces, bool);
	hmgGetMacro(PreventExcessiveCoarseningOnCurvedSurfaces, bool);

	/*! Collapse
	 *
	 *  If the collapse is successful, then first point will be removed.
	 */
	bool Collapse(int iEdgeFirstPointId, int iEdgeSecondPointId);

	/*! MinQualityAfterCollapse
	 *
	 *  Default: 0.05/1.0
	 */
	hmgSetMacro(MinQualityAfterCollapse, double);
	hmgGetMacro(MinQualityAfterCollapse, double);

	/*! Set/GetFeatureAngle
	 *
	 * Specify in degrees the maximum angle acceptable to perform an edge collapsing.
	 * If the angle between two faces adjacent at the edge to be collapse is greater than
	 * that feature angle, the edge collapsing will be rejected (other edges can be collapse).
	 *
	 * This is done to prevent over coarsening a mesh with curved boundaries.
	 *
	 */
	void SetFeatureAngle(double iFeatureAngle);
	double GetFeatureAngle();

	/*! Set/GetPreservePointTopoDim
	 *
	 *  If this option is set to true, only edges with both end point having the same
	 *  topological dimension will be considered for collapsing.
	 *
	 *  This option is provided for the multigrid where a variable number of
	 *  unknowns per mesh point may exist. When this option is turned on, all the points in
	 *  the coarse mesh will have parents in the finer mesh that have the same number of
	 *  unknowns per node, which prevents the ambiguous case where some parents points
	 *  could have a different number of unknowns per point ...
	 *
	 *  The default is false.
	 */
	hmgSetMacro(PreservePointTopoDim, bool);
	hmgGetMacro(PreservePointTopoDim, bool);

protected:

	hmgCollapseEdge(const hmgCollapseEdge& ){};
	void operator=(const hmgCollapseEdge&) {};

	bool IsCollapseGeometricallyAcceptable(bool iBoundaryEdge, int iMeshSubDomainTopoDim, hmgArray<int, 2> & iEdgePointsMinTopoDim,
	                                       hmgCoords & oFinalPointCoords);

	hmgUnstructuredGrid          * Mesh;
	bool                           UseMidPointOption;
	bool                           ProjectMidPointToBezierCurve;
	bool                           PreventExcessiveCoarseningOnCurvedSurfaces;
	hmgCellQuality                 CellQuality;
	hmgCellAngle                   CellAngle;
	hmgInterpolationCurve          InterpolationCurve;
	double                         FeatureAngle;
	bool                           PreservePointTopoDim;
	double                         CosineFeatureAngle;
	double                         MinQualityAfterCollapse;
	hmgArray<int, 2>               EdgePointIds;
	int                            EdgeRemovePointIndex;
	hmgArray<vtkIdList *, 2>       CellIdsEdgePoints;
	vtkIdList                    * CellIdsToBeDeleted;
	vtkIdList                    * EdgeNeighborTopoDim;
	vtkIdList                    * TempCellIds;
	vtkIdList                    * CellPointIds;
	hmgMeshViewer                * MeshViewer;
	hmgCheckMeshIntegrity        * CheckMeshIntegrity;
};

#endif /*HMGCOLLAPSEEDGE_H_*/
