//-----------------------------------------------------------------------------
// Created on: 25 November 2024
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
#include "asiAlgo_PolygonDecompose.h"

// asiAlgo includes
#include "asiAlgo_Timer.h"

// PolyPartition includes
#include "polypartition.h"

// Standard includes
#include <list>

using namespace asiAlgo::polygon;
using namespace mobius;

namespace
{
  //! Converts the passed Mobius polygon to the polygon of
  //! PolyPartition data type.
  void convert(const t_ptr<geom_Polygon>& mbPolygon,
               TPPLPoly&                  res)
  {
    const int nbPoints = mbPolygon->NbPoles();

    res.Init(nbPoints);

    const std::vector<t_uv>& mbPoles = mbPolygon->GetPoles();

    for ( int i = 0; i < nbPoints; ++i )
    {
      res[i].x = mbPoles[i].U();
      res[i].y = mbPoles[i].V();
    }
  }

  //! Converts the passed PolyPartition polygon to the Mobius
  //! data structure.
  t_ptr<geom_Polygon> convert(const TPPLPoly& polygon)
  {
    const int nbPoints = polygon.GetNumPoints();

    t_ptr<geom_Polygon> res = new geom_Polygon;

    for ( int i = 0; i < nbPoints; ++i )
    {
      res->AddPole( t_uv( polygon.GetPoint(i).x,
                          polygon.GetPoint(i).y ) );
    }

    return res;
  }
}

//-----------------------------------------------------------------------------

Decompose::Decompose(ActAPI_ProgressEntry progress,
                     ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool Decompose::operator()(const t_ptr<geom_Polygon>&          pgon,
                           std::vector< t_ptr<geom_Polygon> >& res,
                           const bool                          idle) const
{
  int failures = 0;
  TPPLPartition pp;

  std::list<TPPLPoly> testpolys, result, expectedResult;

  TPPLPoly tpplPoly;
  //
  ::convert(pgon, tpplPoly);
  //
  testpolys.push_back(tpplPoly);

  if ( idle )
  {
    res.push_back(pgon);
    return true;
  }

  //ReadPolyList("C:/Users/serge/Desktop/test_input.txt", &testpolys);

 /* printf("Testing Triangulate_EC: ");
    pp.Triangulate_EC(&testpolys, &result);
    DrawPolyList(&result, m_plotter);

    result.clear();
    expectedResult.clear();

    printf("Testing Triangulate_OPT: ");
    pp.Triangulate_OPT(&(*testpolys.begin()), &result);
    DrawPolyList(&result, m_plotter);

    result.clear();
    expectedResult.clear();

    printf("Testing Triangulate_MONO: ");
    pp.Triangulate_MONO(&testpolys, &result);
    DrawPolyList(&result, m_plotter);

    result.clear();
    expectedResult.clear();

    printf("Testing ConvexPartition_HM: ");
    pp.ConvexPartition_HM(&testpolys, &result);
    DrawPolyList(&result, m_plotter);

    result.clear();
    expectedResult.clear();
  */

  TIMER_NEW
  TIMER_GO

  pp.ConvexPartition_OPT(&(*testpolys.begin()), &result);
  //
  if ( result.empty() ) // One method fails, try another.
    pp.ConvexPartition_HM(&(*testpolys.begin()), &result);

  TIMER_FINISH
  TIMER_COUT_RESULT_NOTIFIER(m_progress, "Decompose")

  std::list<TPPLPoly>::iterator iter;
  //
  for ( iter = result.begin(); iter != result.end(); iter++ )
  {
    t_ptr<geom_Polygon> mbPoly = ::convert(*iter);
    //
    res.push_back(mbPoly);
  }

  return result.size() > 0;
}
