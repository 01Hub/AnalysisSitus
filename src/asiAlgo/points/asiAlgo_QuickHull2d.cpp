//-----------------------------------------------------------------------------
// Created on: 15 April 2016
//-----------------------------------------------------------------------------
// Copyright (c) 2016-present, Sergey Slyadnev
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
#include <asiAlgo_QuickHull2d.h>

// Standard includes
#include <algorithm>

#define CrossProductTol 1.e-12

#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

//-----------------------------------------------------------------------------

namespace
{
  //! Checks that two numbers are equal.
  //! \param[in] v1 first number.
  //! \param[in] v2 second number.
  //! \return result of the comparison. True, if the numbers are equal.
  bool isDoubleEqual(const double v1,
                     const double v2)
  {
    return std::abs( v1 - v2 ) < DBL_EPSILON;
  }

  //! Calculates cross product for a turn test. The cross product
  //! replaces expensive trigonometric angle calculations with
  //! simple multiplication and subtraction.
  //!
  //! \param[in] o the start of the probe vectors.
  //! \param[in] a the end of the first vector.
  //! \param[in] b the end of the second vector.
  //! \return the computed cross product.
  double cross(const gp_XY& o,
               const gp_XY& a,
               const gp_XY& b,
               ActAPI_PlotterEntry plotter)
  {
#if defined DRAW_DEBUG
    plotter.DRAW_VECTOR_AT( gp_XYZ(o.X(), o.Y(), 0.),
                            gp_XYZ(a.X() - o.X(), a.Y() - o.Y(), 0.), Color_Green, "a");
    plotter.DRAW_VECTOR_AT( gp_XYZ(o.X(), o.Y(), 0.),
                            gp_XYZ(b.X() - o.X(), b.Y() - o.Y(), 0.), Color_Blue, "b");

    plotter.DRAW_POINT( gp_XYZ(o.X(), o.Y(), 0.), Color_Red, "o");
    plotter.DRAW_POINT( gp_XYZ(a.X(), a.Y(), 0.), Color_Green, "a");
    plotter.DRAW_POINT( gp_XYZ(b.X(), b.Y(), 0.), Color_Blue, "b");
#endif

    const double
      cross = ( a.X() - o.X() ) * ( b.Y() - o.Y() ) - ( a.Y() - o.Y() ) * ( b.X() - o.X() );

    return cross;
  }
}

//-----------------------------------------------------------------------------

asiAlgo_QuickHull2d::asiAlgo_QuickHull2d(ActAPI_ProgressEntry progress,
                                         ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool asiAlgo_QuickHull2d::operator()(std::vector<gp_XY>& points,
                                     std::vector<gp_XY>& hullPoints)
{
  /* Monotone Chain (Andrew's Algorithm) */

  // Sort vector.
  std::sort( points.begin(), points.end(),
    [&](const gp_XY& p1, const gp_XY& p2) -> bool {
      if ( isDoubleEqual( p1.X(), p2.X() ) )
      {
        if ( isDoubleEqual( p1.Y(), p2.Y() ) )
        {
          return false;
        }

        return ( p1.Y() < p2.Y() );
      }

      return ( p1.X() < p2.X() );
    });

  hullPoints = std::vector<gp_XY>( points.size() * 2 );

  int pointLength = (int) points.size();
  int counter = 0;

  // Iterate for lowerHull.
  for ( int i = 0; i < pointLength; ++i )
  {
    while ( counter >= 2 && cross( hullPoints[ counter - 2 ], // o
                                   hullPoints[ counter - 1 ], // a
                                   points[i],                 // b
                                   m_plotter ) <= CrossProductTol )
    {
      counter--;
    }

    hullPoints[ counter++ ] = points[i];

    //
    
  }

  //for ( const auto& hp : hullPoints )
  //  m_plotter.DRAW_POINT( gp_XYZ(hp.X(), hp.Y(), 0.), Color_Red, "lowerHull");

  // Iterate for upperHull.
  for ( int i = (int) pointLength - 2, j = counter + 1; i >= 0; i-- )
  {
    while ( counter >= j && cross( hullPoints[ counter - 2 ], // o
                                   hullPoints[ counter - 1 ], // a
                                   points[i],                 // b
                                   m_plotter ) <= CrossProductTol )
    {
      counter--;
    }

    hullPoints[ counter++ ] = points[i];
  }

  //for ( const auto& hp : hullPoints )
  //  m_plotter.DRAW_POINT( gp_XYZ(hp.X(), hp.Y(), 0.), Color_Green, "upperHull");

  // Remove duplicate start points.
  hullPoints.erase( hullPoints.begin() + counter, hullPoints.end() );

  return true;
}
