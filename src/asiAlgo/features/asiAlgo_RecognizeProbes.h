//-----------------------------------------------------------------------------
// Created on: 06 October 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Sergey Slyadnev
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

#pragma once

// asiAlgo includes
#include <asiAlgo_BaseCloud.h>
#include <asiAlgo_Recognizer.h>

class TopoDS_Face;

//-----------------------------------------------------------------------------

//! \ingroup ASI_AFR
//!
//! Recognizes probe points over CAD faces.
class asiAlgo_RecognizeProbes : public asiAlgo_Recognizer
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_RecognizeProbes, asiAlgo_Recognizer)

public:

  //! Ctor with a shape.
  //! \param[in] shape    the shape to recognize.
  //! \param[in] progress the progress notifier.
  //! \param[in] plotter  the imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_RecognizeProbes(const TopoDS_Shape&  shape,
                            ActAPI_ProgressEntry progress = nullptr,
                            ActAPI_PlotterEntry  plotter  = nullptr);

  //! Ctor with AAG.
  //! \param[in] aag      the AAG instance for the shape to recognize.
  //! \param[in] progress the progress notifier.
  //! \param[in] plotter  the imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_RecognizeProbes(const Handle(asiAlgo_AAG)& aag,
                            ActAPI_ProgressEntry       progress = nullptr,
                            ActAPI_PlotterEntry        plotter  = nullptr);

public:

  //! Sets the tolerance for point-on-surface classification.
  //! \param[in] tol the tolerance to set.
  asiAlgo_EXPORT void
    SetTolerance(const double tol);

  //! \return point-on-surface classification tolerance.
  asiAlgo_EXPORT double
    GetTolerance() const;

public:

  //! Performs recognition.
  //! \return true in case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    Perform();

protected:

  //! Tolerance for checking if a point is on a surface.
  double m_fToler;

  //! Collected spatial probes.
  Handle(asiAlgo_BaseCloud<double>) m_pts;

};
