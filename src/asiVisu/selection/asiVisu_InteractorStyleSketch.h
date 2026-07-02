//-----------------------------------------------------------------------------
// Created on: 02 July 2026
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

#ifndef asiVisu_InteractorStyleSketch_h
#define asiVisu_InteractorStyleSketch_h

// asiVisu includes
#include <asiVisu.h>

// VTK includes
#pragma warning(push, 0)
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkSmartPointer.h>
#pragma warning(pop)

// OCCT includes
#include <gp_Ax3.hxx>
#include <gp_Pnt.hxx>

// Standard includes
#include <functional>
#include <optional>
#include <vector>

class vtkActor;
class vtkPolyData;
class vtkPoints;
class vtkRenderer;

//-----------------------------------------------------------------------------

//! Modal interactor style for drawing connected line segments on a sketch
//! plane. Left click places a snapped grid point; consecutive clicks emit a
//! segment each (a running polyline); a live rubber-band preview follows the
//! cursor. The camera navigation of the base trackball style is preserved for
//! the middle/right mouse buttons, while the left button is repurposed for
//! point placement. Escape ends the current chain.
//!
//! The style is geometry-agnostic: each committed segment is reported through
//! the callback set with SetOnSegment(), so the caller decides how to persist
//! it (e.g., by creating a GCS line Node).
class asiVisu_EXPORT asiVisu_InteractorStyleSketch : public vtkInteractorStyleTrackballCamera
{
public:

  static asiVisu_InteractorStyleSketch* New();
  vtkTypeMacro(asiVisu_InteractorStyleSketch, vtkInteractorStyleTrackballCamera)

public:

  //! The primitive being drawn.
  enum Mode
  {
    Mode_Line = 0, //!< Connected line segments (polyline).
    Mode_Circle,   //!< Full circle: center then a point on it.
    Mode_Arc       //!< Arc: center, start, end.
  };

// Customization:
public:

  //! Sets the drawing mode (line/circle/arc). Resets any chain in progress.
  //! \param[in] mode the mode to set.
  void SetMode(const Mode mode);

  //! Sets the renderer used both for the preview actor and for the
  //! screen-to-world conversion.
  //! \param[in] renderer the renderer to set.
  void SetRenderer(const vtkSmartPointer<vtkRenderer>& renderer);

  //! Sets the sketch plane the points are placed onto.
  //! \param[in] plane the sketch plane.
  void SetPlane(const gp_Ax3& plane);

  //! Sets the grid grain size used for snapping. A non-positive value disables
  //! snapping (free placement on the plane).
  //! \param[in] grainSize the grid step in model units.
  void SetGrainSize(const double grainSize);

  //! Sets extra snap targets (e.g., endpoints/centers of existing primitives),
  //! given in 3D on the sketch plane. A target near the cursor is preferred
  //! over the regular grid.
  //! \param[in] pts the snap targets.
  void SetSnapPoints(const std::vector<gp_Pnt>& pts);

  //! Appends a single snap target.
  //! \param[in] pt the snap target.
  void AddSnapPoint(const gp_Pnt& pt);

  //! Sets the callback invoked with the two endpoints (in 3D, on the sketch
  //! plane) of every committed line segment.
  //! \param[in] fn the callback.
  void SetOnSegment(const std::function<void(const gp_Pnt&, const gp_Pnt&)>& fn);

  //! Sets the callback invoked with the center and a point on the circle for
  //! every committed circle.
  //! \param[in] fn the callback.
  void SetOnCircle(const std::function<void(const gp_Pnt&, const gp_Pnt&)>& fn);

  //! Sets the callback invoked with the center, start and end points for every
  //! committed arc.
  //! \param[in] fn the callback.
  void SetOnArc(const std::function<void(const gp_Pnt&, const gp_Pnt&, const gp_Pnt&)>& fn);

  //! Sets the callback invoked when the user finishes drawing (Enter). The
  //! caller typically uses it to leave the drawing mode.
  //! \param[in] fn the callback.
  void SetOnFinish(const std::function<void()>& fn);

  //! Cancels the polyline currently being drawn and removes the preview.
  void Reset();

// Overriding:
public:

  virtual void OnLeftButtonDown() override;
  virtual void OnMouseMove()      override;
  virtual void OnKeyPress()       override;

private:

  //! Intersects the cursor ray with the sketch plane.
  //! \param[in]  x display X.
  //! \param[in]  y display Y.
  //! \param[out] P the resulting 3D point on the plane.
  //! \return true if the intersection exists.
  bool displayToPlane(const int x, const int y, gp_Pnt& P) const;

  //! Snaps the passed point to the nearest grid node of the sketch plane.
  //! \param[in] P the point to snap.
  //! \return the snapped point.
  gp_Pnt snapToGrid(const gp_Pnt& P) const;

  //! Computes the snapped cursor position: a nearby snap target (screen-space)
  //! if any, otherwise the grid node.
  //! \param[in]  x   display X.
  //! \param[in]  y   display Y.
  //! \param[out] out the resulting snapped 3D point.
  //! \return false if no plane point can be computed.
  bool snapCursor(const int x, const int y, gp_Pnt& out) const;

  //! Builds the preview polyline for the current mode and placed points, with
  //! the given (snapped) cursor position as the rubber-band end.
  std::vector<gp_Pnt> samplePreview(const gp_Pnt& cursor) const;

  //! Samples an arc of the given radius (in-plane) around the center, from the
  //! angle of `from` to the angle of `to` (CCW), into `poly`. Used for circles.
  void sampleArc(const gp_Pnt& center, const gp_Pnt& from, const gp_Pnt& to,
                 const bool fullCircle, std::vector<gp_Pnt>& poly) const;

  //! Samples the arc passing through p1 -> p2 -> p3 into `poly` (falls back to
  //! a straight chord p1-p3 if the three points are collinear).
  void sampleArcThrough(const gp_Pnt& p1, const gp_Pnt& p2, const gp_Pnt& p3,
                        std::vector<gp_Pnt>& poly) const;

  void ensurePreview();
  void updatePreview(const std::vector<gp_Pnt>& poly);
  void clearPreview();

  void ensureSnapMarker();
  void updateSnapMarker(const gp_Pnt& P);
  void clearSnapMarker();

private:

  asiVisu_InteractorStyleSketch();
  ~asiVisu_InteractorStyleSketch() override;

  asiVisu_InteractorStyleSketch(const asiVisu_InteractorStyleSketch&) = delete;
  void operator=(const asiVisu_InteractorStyleSketch&) = delete;

private:

  vtkSmartPointer<vtkRenderer>                     m_renderer;   //!< Active renderer.
  std::optional<gp_Ax3>                            m_plane;      //!< Sketch plane.
  double                                           m_grainSize;  //!< Snapping step.
  Mode                                             m_mode;       //!< Active primitive mode.

  std::function<void(const gp_Pnt&, const gp_Pnt&)>                 m_onSegment; //!< Line-segment callback.
  std::function<void(const gp_Pnt&, const gp_Pnt&)>                 m_onCircle;  //!< Circle callback (center, on-circle).
  std::function<void(const gp_Pnt&, const gp_Pnt&, const gp_Pnt&)>  m_onArc;     //!< Arc callback (center, start, end).
  std::function<void()>                                            m_onFinish;  //!< Finish (Enter) callback.

  std::vector<gp_Pnt> m_points;     //!< Points placed for the primitive in progress.
  std::vector<gp_Pnt> m_snapPoints; //!< Extra snap targets (primitive endpoints/centers).

  vtkSmartPointer<vtkActor>    m_previewActor; //!< Rubber-band preview actor.
  vtkSmartPointer<vtkPolyData> m_previewPD;    //!< Preview poly data.
  vtkSmartPointer<vtkPoints>   m_previewPts;   //!< Preview endpoints.

  vtkSmartPointer<vtkActor>    m_snapActor;    //!< Snap-location cross actor.
  vtkSmartPointer<vtkPolyData> m_snapPD;       //!< Snap-cross poly data.
  vtkSmartPointer<vtkPoints>   m_snapPts;      //!< Snap-cross points.
};

#endif
