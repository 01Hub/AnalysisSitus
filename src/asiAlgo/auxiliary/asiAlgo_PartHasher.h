//-----------------------------------------------------------------------------
// Created on: 13 October 2025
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

#ifndef asiAlgo_PartHasher_h
#define asiAlgo_PartHasher_h

// asiAlgo includes
#include <asiAlgo_AAG.h>

// OpenCascade includes
#include <GProp_GProps.hxx>
#include <TopoDS_Shape.hxx>

// Standard includes
#include <string>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Computes a hash code for a B-rep part based on its cardinal numbers and
//! global geometric props. This hash code is designed to be identical for
//! equal parts. If the geometries are not equal but somewhat similar, the
//! computed hash code is different.
class asiAlgo_PartHasher
{
public:

  //! Ctor with shape.
  asiAlgo_EXPORT
    asiAlgo_PartHasher(const TopoDS_Shape&  shape,
                       ActAPI_ProgressEntry progress = nullptr,
                       ActAPI_PlotterEntry  plotter  = nullptr);

  //! Ctor with AAG.
  asiAlgo_EXPORT
    asiAlgo_PartHasher(const Handle(asiAlgo_AAG)& aag,
                       ActAPI_ProgressEntry       progress = nullptr,
                       ActAPI_PlotterEntry        plotter  = nullptr);

public:

  //! Computes hash code and returns it as a string.
  //! \param[in] surfaceProps the precomputed global surface properties (if any).
  //! \param[in] volumeProps  the precomputed global volume properties (if any).
  //! \return hash code as a string.
  asiAlgo_EXPORT t_asciiString
    operator()(const std::optional<GProp_GProps>& surfaceProps = std::nullopt,
               const std::optional<GProp_GProps>& volumeProps  = std::nullopt);

protected:

  TopoDS_Shape        m_shape; //!< Input shape.
  Handle(asiAlgo_AAG) m_aag;   //!< Attributed adjacency graph of the input shape.

  /* Diagnostic tools. */
  mutable ActAPI_ProgressEntry m_progress;
  mutable ActAPI_PlotterEntry  m_plotter;

};

#endif
