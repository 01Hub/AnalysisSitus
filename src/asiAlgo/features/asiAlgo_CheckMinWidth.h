//-----------------------------------------------------------------------------
// Created on: 28 January 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2022-present, Sergey Slyadnev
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

#ifndef asiAlgo_CheckMinWidth_h
#define asiAlgo_CheckMinWidth_h

// asiAlgo includes
#include <asiAlgo.h>

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// OCCT includes
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>

//-----------------------------------------------------------------------------

//! \ingroup ASI_AFR
//!
//! Checks minimum material width (thickness) on a shape. This algorithm
//! identifies regions where the material thickness falls below a specified
//! threshold value.
class asiAlgo_CheckMinWidth : public ActAPI_IAlgorithm
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_CheckMinWidth, ActAPI_IAlgorithm)

public:

  //! Result of minimum width analysis at a specific location.
  struct t_result
  {
    gp_Pnt Point1;    //!< First point of the minimum distance pair.
    gp_Pnt Point2;    //!< Second point of the minimum distance pair.
    double Distance;  //!< Distance between Point1 and Point2.

    t_result() : Distance(0.0) {}
  };

public:

  //! Constructor.
  //! \param[in] progress progress notifier.
  //! \param[in] plotter  imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_CheckMinWidth(ActAPI_ProgressEntry progress = nullptr,
                          ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Performs minimum width analysis on the given shape.
  //! \param[in] shape     shape to analyze.
  //! \param[in] threshold minimum acceptable width.
  //! \return true if the check passes (no violations), false otherwise.
  asiAlgo_EXPORT bool
    Perform(const TopoDS_Shape& shape,
            const double        threshold);

  //! \return minimum width found during analysis.
  asiAlgo_EXPORT double
    GetMinWidth() const;

  //! \return results of the analysis (violation points).
  asiAlgo_EXPORT const std::vector<t_result>&
    GetResults() const;

protected:

  double                m_minWidth; //!< Minimum width found.
  std::vector<t_result> m_results;  //!< Analysis results.

};

#endif
