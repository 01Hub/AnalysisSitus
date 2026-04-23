//-----------------------------------------------------------------------------
// Created on: 23 April 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2026-present, Sergey Slyadnev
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

#ifndef asiVisu_WriteDomainSVG_h
#define asiVisu_WriteDomainSVG_h

// asiVisu includes
#include <asiVisu.h>

// Active Data (API) includes
#include <ActAPI_IAlgorithm.h>

// VTK includes
#pragma warning(push, 0)
#include <vtkSmartPointer.h>
#pragma warning(pop)

// OCCT includes
#include <TCollection_AsciiString.hxx>

// Standard includes
#include <optional>
#include <set>
#include <sstream>

class vtkActor;
class vtkDataArray;
class vtkPolyData;
class vtkScalarsToColors;
class asiVisu_PrsManager;

//-----------------------------------------------------------------------------

//! Writes the 2D contents of a presentation manager to an SVG file, directly
//! from VTK polydata. Intended for the parametric-domain viewer, where the
//! scene already lies in XOY and every curve is a polyline computed by the
//! visualization pipeline.
//!
//! Per-actor color, line width, and point size are preserved; when a mapper
//! uses scalar visibility the per-cell LUT colors are resolved as well.
//! Trihedron axes owned by the presentation manager are filtered out. Z is
//! dropped, so feeding a 3D scene silently flattens it along Z and produces
//! a meaningless drawing (use `asiAlgo_WriteSVG` with HLR for 3D shapes).
//!
//! \sa asiAlgo_WriteSVG
class asiVisu_EXPORT asiVisu_WriteDomainSVG : public ActAPI_IAlgorithm
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiVisu_WriteDomainSVG, ActAPI_IAlgorithm)

public:

  //! Drawing style.
  //!
  //! `CanvasMaxDim` defaults to 600: the longest XY extent is scaled to
  //! 600 world-units, which most SVG viewers render as 600px at natural
  //! size. Combined with a `LineWidthScaleCoeff` of 1, that makes VTK's
  //! default line width of 2px come out at ~2px strokes and the
  //! default hilight point size (8px) at ~4px radius.
  struct t_drawingStyle
  {
    std::optional<double> CanvasMaxDim;
    double                CanvasPadding;
    double                PaddingScaleCoeff;
    double                LineWidthScaleCoeff;

    t_drawingStyle()
    : CanvasMaxDim        (600.0),
      CanvasPadding       (0.05),
      PaddingScaleCoeff   (1.0),
      LineWidthScaleCoeff (1.0)
    {}
  };

public:

  //! Ctor.
  //! \param[in] prsMgr   the presentation manager whose scene is to be dumped.
  //! \param[in] progress the progress notifier.
  //! \param[in] plotter  the imperative plotter.
  asiVisu_WriteDomainSVG(const vtkSmartPointer<asiVisu_PrsManager>& prsMgr,
                         ActAPI_ProgressEntry                       progress = nullptr,
                         ActAPI_PlotterEntry                        plotter  = nullptr);

public:

  //! Walks the scene and writes an SVG file.
  //! \param[in] path  the output filename.
  //! \param[in] style the drawing style.
  //! \return true if an SVG was written, false otherwise (empty scene or IO
  //!         error).
  bool
    Perform(const t_asciiString&  path,
            const t_drawingStyle& style = t_drawingStyle());

  //! If set to true, actors whose Visibility flag is off are also dumped.
  //! Default: false.
  void
    SetIncludeInvisible(const bool on) { m_bIncludeInvisible = on; }

private:

  //! Per-cell color resolver. When `scalars` and `lut` are both set, a
  //! cell's color is obtained by passing its scalar value through the LUT;
  //! otherwise the `fallback` RGB is returned.
  //!
  //! `cellOffset` shifts the local cell index to the global cell index used
  //! by the scalar array: VTK orders cells as Verts, Lines, Polys, Strips.
  struct t_cellColoring
  {
    vtkDataArray*       scalars     = nullptr;
    vtkScalarsToColors* lut         = nullptr;
    int                 cellOffset  = 0;
    double              fallback[3] = { 0., 0., 0. };

    void GetColor(const int localCellIdx, double rgb[3]) const;
    bool HasScalars() const { return scalars && lut; }
  };

private:

  bool computeBounds(double& xMin, double& xMax,
                     double& yMin, double& yMax);

  void writeActor(vtkActor*          actor,
                  const double       scaleCoeff,
                  const double       pxScale,
                  const int          actorIndex,
                  std::stringstream& out);

  void writePolyLines(vtkPolyData*          pd,
                      const t_cellColoring& coloring,
                      const double          lineWidth,
                      const double          scaleCoeff,
                      const double          pxScale,
                      std::stringstream&    out);

  void writeVerts(vtkPolyData*          pd,
                  const t_cellColoring& coloring,
                  const double          pointSize,
                  const double          scaleCoeff,
                  const double          pxScale,
                  std::stringstream&    out);

  void writePolygons(vtkPolyData*          pd,
                     const t_cellColoring& coloring,
                     const double          scaleCoeff,
                     const double          pxScale,
                     std::stringstream&    out);

private:

  vtkSmartPointer<asiVisu_PrsManager> m_prsMgr;            //!< Source presentation manager.
  bool                                m_bIncludeInvisible; //!< Include hidden actors.
  std::set<vtkActor*>                 m_skipActors;        //!< Actors to skip (trihedron sub-props).
};

#endif
