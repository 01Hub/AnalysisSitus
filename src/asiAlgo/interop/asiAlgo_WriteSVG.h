//-----------------------------------------------------------------------------
// Created on: 07 March 2022
//-----------------------------------------------------------------------------
// Copyright (c) 2022-present, Sergey Kiselev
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

#ifndef asiAlgo_WriteSVG_h
#define asiAlgo_WriteSVG_h

// asiAlgo includes
#include "asiAlgo.h"

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// OCCT includes
#include <TCollection_AsciiString.hxx>
#include <TopTools_HSequenceOfShape.hxx>

// Standard includes
#include <optional>

//! \ingroup ASI_INTEROP
//!
//! Service tool to save a drawing as an SVG file.
class asiAlgo_WriteSVG : public ActAPI_IAlgorithm
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_WriteSVG, ActAPI_IAlgorithm)

public:

  //! Auxiliary structure to control drawing settings.
  struct t_drawingStyle
  {
    int    CanvasPadding;
    double PaddingScaleCoeff;   //!< Coeff controlling a ratio between padding and canvas size.
    double LineWidthScaleCoeff; //!< Coeff controlling a line width which is defined as a ratio between image and canvas sizes
    double DiscrCurveLinDefl;
    double DiscrCurveAngDefl;

    std::optional<double> CanvasMaxDim; //!< Max canvas dimension (optional).

    //! Default ctor.
    t_drawingStyle()
    //
    : CanvasPadding       ( 25 ),
      PaddingScaleCoeff   ( 0.01f ),
      LineWidthScaleCoeff ( 0.3f ),
      DiscrCurveLinDefl   ( 0.1f ),
      DiscrCurveAngDefl   ( (float)(1.0 * M_PI / 180.0) )
    {}

    //! Complete ctor.
    t_drawingStyle(const int    canvasPadding,
                   const double paddingScaleCoeff,
                   const double lineWidthScaleCoeff,
                   const double discrCurveLinDefl,
                   const double discrCurveAngDefl)
    //
    : CanvasPadding       ( canvasPadding ),
      PaddingScaleCoeff   ( paddingScaleCoeff ),
      LineWidthScaleCoeff ( lineWidthScaleCoeff ),
      DiscrCurveLinDefl   ( discrCurveLinDefl ),
      DiscrCurveAngDefl   ( discrCurveAngDefl )
    {}
  };

public:

  //! Ctor.
  asiAlgo_EXPORT
    asiAlgo_WriteSVG(ActAPI_ProgressEntry progress = nullptr,
                     ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Saves the passed shape to SVG after preprocessing it with the HLR algorithm.
  //! \param[in] shape the shape to dump to SVG.
  //! \param[in] dir   the projection direction.
  //! \param[in] path  the SVG path to save to.
  //! \param[in] tol   the discretization tolerance for edges.
  //! \param[in] style the drawing settings.
  //! \return true if the SVG file was saved, false -- otherwise.
  asiAlgo_EXPORT bool
    WriteWithHLR(const TopoDS_Shape&   shape,
                 const gp_Dir&         dir,
                 const t_asciiString&  path,
                 const double          tol,
                 const t_drawingStyle& style = t_drawingStyle());

  //! Saves the passed shape to SVG.
  //! The given shape is expected to be planar and located in XOY plane. If not,
  //! make sure to relocate the drawing to XOY before using this function.
  //!
  //! \param[in] shape the shape to dump to SVG.
  //! \param[in] path  the SVG path to save to.
  //! \param[in] tol   the discretization tolerance for edges.
  //! \param[in] style the drawing settings.
  //! \return true if the SVG file was saved, false -- otherwise.
  asiAlgo_EXPORT bool
    Write(const TopoDS_Shape&   shape,
          const t_asciiString&  path,
          const double          tol,
          const t_drawingStyle& style = t_drawingStyle());

protected:

  //! Serializes the provided shape to SVG format. The default implementation iterates
  //! over all of the edges of the given shape and dumps them in one of various ways,
  //! depending on the analytical type of associated curve. You may want to override
  //! this function to modify the default behavior, e.g., add grouping of some entities
  //! using unique IDs.
  //!
  //! \param[in] shape     the shape to serialize.
  //! \param[in] lineWidth the desired line width.
  //! \param[in] angDef    the angular deflection for discretization of edges.
  //! \param[in] linDef    the linear deflection for discretization of edges.
  //! \param[in] scale     the scaling coefficient.
  //! \param[in] out       the output (target) stream.
  asiAlgo_EXPORT virtual void
    serialize(const TopoDS_Shape& shape,
              const double        lineWidth,
              const double        angDef,
              const double        linDef,
              const double        scale,
              std::stringstream&  out);

  //! Breaks down the passed shape into its edges and serializes them one after another
  //! in the order of topology exploration.
  //!
  //! \param[in] shape  the shape to serialize.
  //! \param[in] angDef the angular deflection for discretization of edges.
  //! \param[in] linDef the linear deflection for discretization of edges.
  //! \param[in] scale  the scaling coefficient.
  //!
  //! \return the string representation of the shape in SVG format.
  asiAlgo_EXPORT std::string
    exportEdges(const TopoDS_Shape& shape,
                const double        angDef,
                const double        linDef,
                const double        scale);

};

#endif // asiAlgo_WriteSVG_h
