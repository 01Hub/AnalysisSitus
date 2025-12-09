//-----------------------------------------------------------------------------
// Created on: 26 November 2024
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Quaoar Studio LLC
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
//    * Redistributions of source code must retain the above copyright
//      notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above copyright
//      notice, this list of conditions and the following disclaimer in the
//      documentation and/or other materials provided with the distribution.
//    * Neither the name of the copyright holder(s) nor the
//      names of all contributors may be used to endorse or promote products
//      derived from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
// ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
// WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE AUTHORS OR CONTRIBUTORS BE LIABLE FOR ANY
// DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
// LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
// ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//-----------------------------------------------------------------------------

// Own include
#include "asiAlgo_PolygonBestOrientation.h"

// asiAlgo includes
#include "asiAlgo_BaseCloud.h"
#include "asiAlgo_Timer.h"

// Mobius includes
#include <mobius/cascade.h>
#include <mobius/nest_VariantFactory.h>

#define ANGLE_CONFUSION_DEG 5.

using namespace asiAlgo::polygon;
using namespace mobius;

namespace {

  bool computeOccupancyScores(const t_ptr<nest_Part>& part,
                              int&                    top)
  {
    const std::vector<nest_Pos>& pattern = part->GetPattern();
    //
    if ( pattern.empty() )
      return false;

    // Get the upper corner.
    int max_i = 0, max_j = 0;
    //
    for ( const auto& pos : pattern )
    {
      if ( pos.i > max_i )
        max_i = pos.i;

      if ( pos.j > max_j )
        max_j = pos.j;
    }

    // Get the midpoint in `i`/`j`.
    int mid_i = max_i / 2;
    int mid_j = max_j / 2;

    // Starting from the midpoint, compute free positions.
    int topSpace = 0;
    //
    for ( int j = mid_j; j <= max_j; ++j )
    {
      for ( int i = 0; i <= max_i; ++i )
      {
        // Lookup.
        bool occupied = false;
        for ( const auto& pos : pattern )
        {
          if ( (pos.i == i) && pos.j == j )
          {
            occupied = true;
            break;
          }
        }

        if ( !occupied )
          topSpace++;
      }
    }

    top = topSpace;
    return true;
  }

  Handle(asiAlgo_BaseCloud<double>)
    getPointCloud(const t_ptr<SheetGrid>& grid,
                  const int               filter)
  {
    Handle(asiAlgo_BaseCloud<double>)
      pts = new asiAlgo_BaseCloud<double>;
    //
    for ( int j = 0; j < grid->Nv; ++j )
    {
      for ( int i = 0; i < grid->Nu; ++i )
      {
        bool addPt = false;
        if ( filter == nest_Sheet::PointFilter_All )
        {
          addPt = true;
        }
        else
        {
          const bool occupied = grid->Access(i, j).occupied;
          const bool locked   = grid->Access(i, j).locked;

          if ( (filter & nest_Sheet::PointFilter_Vacant) && (!occupied && !locked) )
            addPt = true;

          if ( (filter & nest_Sheet::PointFilter_Occupied) && occupied )
            addPt = true;

          if ( (filter & nest_Sheet::PointFilter_Locked) && locked )
            addPt = true;
        }

        if ( addPt )
          pts->AddElement( grid->Access(i, j).P.U(),
                           grid->Access(i, j).P.V(),
                           0. );
      }
    }

    return pts;
  }

  //! Creates as many copies of the part `part` as many rotated versions
  //! of it we will be attempting to nest. The prepared copies are all
  //! transformed properly.
  void prepareVariants(const t_ptr<nest_VariantFactory>& factory,
                       const t_ptr<nest_Sheet>&          container,
                       const t_ptr<nest_Part>&           part,
                       std::vector< t_ptr<nest_Part> >&  variants)
  {
    const double angStepDeg = std::fabs( part->GetAngleStepDeg() );
    //
    if ( angStepDeg < core_Precision::Resolution3D() )
    {
      // Make a named copy.
      t_ptr<nest_Part> copy = t_ptr<nest_Part>::DownCast( factory->Instance(part, 0., container)->Copy() );

      // Add a variant.
      variants.push_back(copy);
      return;
    }

    // Collect rotated variants.
    double accumAngle = 0.;
    do
    {
      // Make a named copy.
      t_ptr<nest_Part>
        copy = t_ptr<nest_Part>::DownCast( factory->Instance(part, accumAngle, container) );

      // Add a variant.
      variants.push_back(copy);

      // Increment the angle.
      accumAngle += angStepDeg;
      //
      if ( std::fabs(accumAngle - 360.) < ANGLE_CONFUSION_DEG )
        accumAngle = 360.;
    }
    while ( accumAngle < 360. );
  }

  //! Collects all grid points occupied by the given part. This method
  //! takes the point pattern precomputed for a part and moves it by
  //! the given cursor position `pos`.
  void getSpannedPoints(const t_ptr<nest_Part>& part,
                        std::vector<nest_Pos>&  pts)
  {
    const std::vector<nest_Pos>& pattern = part->GetPattern();

    for ( const auto& pt : pattern )
    {
      pts.push_back( {pt.i, pt.j} );
    }
  }
}

//-----------------------------------------------------------------------------

BestOrientation::BestOrientation(ActAPI_ProgressEntry progress,
                                 ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool BestOrientation::operator()(const t_ptr<geom_Polygon>& pgon,
                                 const double               stepAngleDeg,
                                 const int                  mode) const
{
  // Allocate a part from the outer polygon.
  t_ptr<nest_Part> part = new nest_Part(pgon);
  //
  part->SetAngleStepDeg(stepAngleDeg);

  // Compute bounds to set a sample stock.
  double uMin = 0., uMax = 0., vMin = 0., vMax = 0.;
  part->GetBounds(uMin, uMax, vMin, vMax);

  /* =======================
   *  Build a decision grid.
   * ======================= */

  // Grain size is 10% of minimal side.
  const double gz = Min(uMax - uMin, vMax - vMin)*0.1;

  // Allocate a probe sheet with the dimensions of a part.
  t_ptr<nest_Sheet> container = new nest_Sheet((uMax - uMin)*1.5, (vMax - vMin)*1.5, 1.);
  //
  t_ptr<SheetGrid> grid = container->BuildGrid(gz);

  nest_Sheet::GetPointCloud(container->GetGrid(), nest_Sheet::PointFilter_Vacant);

  if ( mode & Mode_Grid )
  {
    m_plotter.DRAW_POINTS(::getPointCloud(container->GetGrid(),
                                          nest_Sheet::PointFilter_Vacant)->GetCoordsArray(),
                          Color_White, "vacant");
  }

  /* ===================
   *  Generate variants.
   * =================== */

  t_ptr<nest_VariantFactory> factory = new nest_VariantFactory;

  // Create rotated copies of the part to nest.
  std::vector< t_ptr<nest_Part> > variants;
  //
  ::prepareVariants(factory, container, part, variants);

  // Check all variants.
  for ( const auto& variant : variants )
  {
    // Get all the grid points spanned by the part.
    std::vector<nest_Pos> R;
    //
    ::getSpannedPoints(variant, R);

    // Occupy all these points.
    for ( const auto& next_ijk : R )
    {
      grid->Access(next_ijk.i, next_ijk.j).occupied = true;
    }

    if ( mode & Mode_Variants )
    {
      m_plotter.DRAW_POINTS(::getPointCloud(container->GetGrid(),
                                            nest_Sheet::PointFilter_Occupied)->GetCoordsArray(),
                            Color_Red, "V");
    }

    int topSpace = 0;
    //
    if ( !::computeOccupancyScores(variant, topSpace) )
      return false;

    t_asciiString variantName("P_top");
    variantName += topSpace;

    m_plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(variant), Color_Default, 1., true, variantName);

    // Deoccupy points.
    for ( const auto& next_ijk : R )
    {
      grid->Access(next_ijk.i, next_ijk.j).occupied = false;
    }
  }

  return true;

}
