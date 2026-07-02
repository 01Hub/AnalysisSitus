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

// Own include
#include <asiVisu_InteractorStyleSketch.h>

// VTK includes
#pragma warning(push, 0)
#include <vtkActor.h>
#include <vtkCellArray.h>
#include <vtkObjectFactory.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPoints.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#pragma warning(pop)

// OCCT includes
#include <ElSLib.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <gp_Vec.hxx>
#include <Precision.hxx>
#include <Standard_Failure.hxx>

// Standard includes
#include <cmath>

vtkStandardNewMacro(asiVisu_InteractorStyleSketch)

//-----------------------------------------------------------------------------

asiVisu_InteractorStyleSketch::asiVisu_InteractorStyleSketch()
: vtkInteractorStyleTrackballCamera(),
  m_grainSize (0.),
  m_mode      (Mode_Line)
{}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetMode(const Mode mode)
{
  m_mode = mode;
  this->Reset();
}

//-----------------------------------------------------------------------------

asiVisu_InteractorStyleSketch::~asiVisu_InteractorStyleSketch()
{}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetRenderer(const vtkSmartPointer<vtkRenderer>& renderer)
{
  m_renderer = renderer;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetPlane(const gp_Ax3& plane)
{
  m_plane = plane;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetGrainSize(const double grainSize)
{
  m_grainSize = grainSize;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetSnapPoints(const std::vector<gp_Pnt>& pts)
{
  m_snapPoints = pts;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::AddSnapPoint(const gp_Pnt& pt)
{
  m_snapPoints.push_back(pt);
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetOnSegment(const std::function<void(const gp_Pnt&, const gp_Pnt&)>& fn)
{
  m_onSegment = fn;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetOnCircle(const std::function<void(const gp_Pnt&, const gp_Pnt&)>& fn)
{
  m_onCircle = fn;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetOnArc(const std::function<void(const gp_Pnt&, const gp_Pnt&, const gp_Pnt&)>& fn)
{
  m_onArc = fn;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::SetOnFinish(const std::function<void()>& fn)
{
  m_onFinish = fn;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::Reset()
{
  m_points.clear();
  this->clearPreview();
  this->clearSnapMarker();
  //
  if ( m_renderer && m_renderer->GetRenderWindow() )
    m_renderer->GetRenderWindow()->Render();
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::OnLeftButtonDown()
{
  const int x = this->Interactor->GetEventPosition()[0];
  const int y = this->Interactor->GetEventPosition()[1];
  //
  this->FindPokedRenderer(x, y);

  gp_Pnt S;
  //
  if ( this->snapCursor(x, y, S) )
  {
    m_points.push_back(S);

    // Commit the primitive once enough points are placed.
    switch ( m_mode )
    {
      case Mode_Line:
      {
        if ( m_points.size() == 2 )
        {
          if ( m_onSegment )
            m_onSegment(m_points[0], m_points[1]);

          // Continue the polyline from the just-placed point.
          const gp_Pnt last = m_points[1];
          m_points.clear();
          m_points.push_back(last);
        }
        break;
      }
      case Mode_Circle:
      {
        if ( m_points.size() == 2 )
        {
          if ( m_onCircle )
            m_onCircle(m_points[0], m_points[1]);

          m_points.clear(); // Next circle starts fresh.
        }
        break;
      }
      case Mode_Arc:
      {
        if ( m_points.size() == 3 )
        {
          if ( m_onArc )
            m_onArc(m_points[0], m_points[1], m_points[2]);

          m_points.clear();
        }
        break;
      }
    }

    this->updatePreview( this->samplePreview(S) );
  }

  // Note: the base class is intentionally NOT called. While the tool is active
  // the left button places points instead of rotating the camera.
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::OnMouseMove()
{
  const int x = this->Interactor->GetEventPosition()[0];
  const int y = this->Interactor->GetEventPosition()[1];

  gp_Pnt S;
  //
  if ( this->snapCursor(x, y, S) )
  {
    // Always indicate where snapping will land.
    this->updateSnapMarker(S);

    // Rubber-band the primitive in progress, if any.
    if ( !m_points.empty() )
      this->updatePreview( this->samplePreview(S) );
  }

  // Keep the base behavior so that pan/zoom via the other mouse buttons work.
  vtkInteractorStyleTrackballCamera::OnMouseMove();
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::OnKeyPress()
{
  const char* keySym = this->Interactor->GetKeySym();
  const std::string key = keySym ? keySym : "";
  //
  if ( key == "Escape" )
  {
    // Cancel the current polyline chain, but stay in the drawing mode.
    this->Reset();
  }
  else if ( key == "Return" || key == "KP_Enter" )
  {
    // Finish drawing: end the chain and let the caller leave the mode.
    this->Reset();
    //
    if ( m_onFinish )
      m_onFinish();
  }
  else
  {
    vtkInteractorStyleTrackballCamera::OnKeyPress();
  }
}

//-----------------------------------------------------------------------------

bool asiVisu_InteractorStyleSketch::displayToPlane(const int x, const int y, gp_Pnt& P) const
{
  if ( !m_renderer || !m_plane.has_value() )
    return false;

  // Two world points along the cursor ray (near and far planes).
  double w0[4], w1[4];
  //
  m_renderer->SetDisplayPoint(double(x), double(y), 0.0);
  m_renderer->DisplayToWorld();
  m_renderer->GetWorldPoint(w0);
  //
  m_renderer->SetDisplayPoint(double(x), double(y), 1.0);
  m_renderer->DisplayToWorld();
  m_renderer->GetWorldPoint(w1);
  //
  if ( w0[3] != 0. ) { w0[0] /= w0[3]; w0[1] /= w0[3]; w0[2] /= w0[3]; }
  if ( w1[3] != 0. ) { w1[0] /= w1[3]; w1[1] /= w1[3]; w1[2] /= w1[3]; }

  const gp_Pnt p0(w0[0], w0[1], w0[2]);
  const gp_Pnt p1(w1[0], w1[1], w1[2]);
  const gp_Vec dir(p0, p1);

  // Ray-plane intersection: t = ((planeLoc - p0) . n) / (dir . n).
  const gp_Vec n( m_plane->Direction() );
  const double denom = dir.Dot(n);
  //
  if ( Abs(denom) < Precision::Confusion() )
    return false;

  const double t = gp_Vec( p0, m_plane->Location() ).Dot(n) / denom;
  //
  P = p0.Translated(t*dir);
  return true;
}

//-----------------------------------------------------------------------------

gp_Pnt asiVisu_InteractorStyleSketch::snapToGrid(const gp_Pnt& P) const
{
  if ( !m_plane.has_value() )
    return P;

  double u = 0., v = 0.;
  ElSLib::PlaneParameters(*m_plane, P, u, v);
  //
  if ( m_grainSize > Precision::Confusion() )
  {
    u = std::round(u/m_grainSize)*m_grainSize;
    v = std::round(v/m_grainSize)*m_grainSize;
  }
  //
  return ElSLib::PlaneValue(u, v, *m_plane);
}

//-----------------------------------------------------------------------------

bool asiVisu_InteractorStyleSketch::snapCursor(const int x, const int y, gp_Pnt& out) const
{
  // 1) Prefer a nearby snap target (screen-space tolerance in pixels).
  if ( m_renderer && !m_snapPoints.empty() )
  {
    const double pxTol   = 12.;
    double       bestDst = pxTol;
    int          bestIdx = -1;
    //
    for ( size_t i = 0; i < m_snapPoints.size(); ++i )
    {
      const gp_Pnt& sp = m_snapPoints[i];

      m_renderer->SetWorldPoint(sp.X(), sp.Y(), sp.Z(), 1.);
      m_renderer->WorldToDisplay();
      //
      double d[3];
      m_renderer->GetDisplayPoint(d);

      const double dst = std::sqrt( (d[0] - x)*(d[0] - x) + (d[1] - y)*(d[1] - y) );
      //
      if ( dst < bestDst )
      {
        bestDst = dst;
        bestIdx = (int) i;
      }
    }
    //
    if ( bestIdx >= 0 )
    {
      out = m_snapPoints[bestIdx];
      return true;
    }
  }

  // 2) Fall back to the grid node.
  gp_Pnt P;
  //
  if ( !this->displayToPlane(x, y, P) )
    return false;

  out = this->snapToGrid(P);
  return true;
}

//-----------------------------------------------------------------------------

std::vector<gp_Pnt> asiVisu_InteractorStyleSketch::samplePreview(const gp_Pnt& cursor) const
{
  std::vector<gp_Pnt> poly;
  //
  if ( m_points.empty() )
    return poly;

  switch ( m_mode )
  {
    case Mode_Line:
    {
      poly.push_back( m_points.back() );
      poly.push_back( cursor );
      break;
    }
    case Mode_Circle:
    {
      // Center placed; the cursor gives a point on the circle.
      this->sampleArc(m_points[0], cursor, cursor, true, poly);
      break;
    }
    case Mode_Arc:
    {
      if ( m_points.size() == 1 )
      {
        // Start placed: rubber-band a chord to the cursor (the end point).
        poly.push_back( m_points[0] );
        poly.push_back( cursor );
      }
      else
      {
        // Start + end placed: preview the arc through start, cursor, end.
        this->sampleArcThrough(m_points[0], cursor, m_points[1], poly);
      }
      break;
    }
  }

  return poly;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::sampleArc(const gp_Pnt&        center,
                                              const gp_Pnt&        from,
                                              const gp_Pnt&        to,
                                              const bool           fullCircle,
                                              std::vector<gp_Pnt>& poly) const
{
  if ( !m_plane.has_value() )
    return;

  double cu, cv, fu, fv, tu, tv;
  ElSLib::PlaneParameters(*m_plane, center, cu, cv);
  ElSLib::PlaneParameters(*m_plane, from,   fu, fv);
  ElSLib::PlaneParameters(*m_plane, to,     tu, tv);

  const double radius = std::sqrt( (fu - cu)*(fu - cu) + (fv - cv)*(fv - cv) );
  //
  if ( radius < Precision::Confusion() )
    return;

  const double a0 = std::atan2(fv - cv, fu - cu);
  double       a1 = fullCircle ? (a0 + 2.*M_PI) : std::atan2(tv - cv, tu - cu);
  //
  if ( !fullCircle )
  {
    double sweep = a1 - a0;
    while ( sweep < 0. ) sweep += 2.*M_PI; // CCW sweep.
    a1 = a0 + sweep;
  }

  const int N = 48;
  //
  for ( int i = 0; i <= N; ++i )
  {
    const double t = a0 + (a1 - a0)*double(i)/double(N);
    const double u = cu + radius*std::cos(t);
    const double v = cv + radius*std::sin(t);
    poly.push_back( ElSLib::PlaneValue(u, v, *m_plane) );
  }
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::sampleArcThrough(const gp_Pnt&        p1,
                                                     const gp_Pnt&        p2,
                                                     const gp_Pnt&        p3,
                                                     std::vector<gp_Pnt>& poly) const
{
  Handle(Geom_TrimmedCurve) c;

  // GC_MakeArcOfCircle throws (Standard_ConstructionError) when the points are
  // coincident or collinear. Pre-check the distances and guard with a try/catch.
  const double tol = Precision::Confusion();
  //
  if ( p1.Distance(p2) > tol && p2.Distance(p3) > tol && p1.Distance(p3) > tol )
  {
    try
    {
      GC_MakeArcOfCircle mkArc(p1, p2, p3);
      //
      if ( mkArc.IsDone() )
        c = mkArc.Value();
    }
    catch ( Standard_Failure& )
    {
      c.Nullify();
    }
  }

  if ( c.IsNull() )
  {
    // Degenerate: fall back to a straight chord.
    poly.push_back(p1);
    poly.push_back(p3);
    return;
  }

  const double f = c->FirstParameter();
  const double l = c->LastParameter();

  const int N = 48;
  //
  for ( int i = 0; i <= N; ++i )
  {
    gp_Pnt P;
    c->D0( f + (l - f)*double(i)/double(N), P );
    poly.push_back(P);
  }
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::ensurePreview()
{
  if ( m_previewPD )
    return;

  m_previewPts = vtkSmartPointer<vtkPoints>::New();

  m_previewPD = vtkSmartPointer<vtkPolyData>::New();
  m_previewPD->SetPoints(m_previewPts);

  vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputData(m_previewPD);

  m_previewActor = vtkSmartPointer<vtkActor>::New();
  m_previewActor->SetMapper(mapper);
  m_previewActor->GetProperty()->SetColor(1., 1., 0.); // Yellow rubber-band.
  m_previewActor->GetProperty()->SetLineWidth(1.5);
  m_previewActor->PickableOff();

  if ( m_renderer )
    m_renderer->AddActor(m_previewActor);
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::updatePreview(const std::vector<gp_Pnt>& poly)
{
  if ( poly.size() < 2 )
    return;

  this->ensurePreview();

  m_previewPts->SetNumberOfPoints( (vtkIdType) poly.size() );

  vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
  lines->InsertNextCell( (vtkIdType) poly.size() );
  //
  for ( size_t i = 0; i < poly.size(); ++i )
  {
    m_previewPts->SetPoint( (vtkIdType) i, poly[i].X(), poly[i].Y(), poly[i].Z() );
    lines->InsertCellPoint( (vtkIdType) i );
  }

  m_previewPD->SetLines(lines);
  m_previewPts->Modified();
  m_previewPD->Modified();

  if ( m_renderer && m_renderer->GetRenderWindow() )
    m_renderer->GetRenderWindow()->Render();
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::clearPreview()
{
  if ( m_previewActor && m_renderer )
    m_renderer->RemoveActor(m_previewActor);

  m_previewActor = nullptr;
  m_previewPD    = nullptr;
  m_previewPts   = nullptr;
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::ensureSnapMarker()
{
  if ( m_snapPD )
    return;

  m_snapPts = vtkSmartPointer<vtkPoints>::New();

  m_snapPD = vtkSmartPointer<vtkPolyData>::New();
  m_snapPD->SetPoints(m_snapPts);

  vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputData(m_snapPD);

  m_snapActor = vtkSmartPointer<vtkActor>::New();
  m_snapActor->SetMapper(mapper);
  m_snapActor->GetProperty()->SetColor(1., 1., 1.); // White cross.
  m_snapActor->GetProperty()->SetLineWidth(1.5);
  m_snapActor->PickableOff();

  if ( m_renderer )
    m_renderer->AddActor(m_snapActor);
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::updateSnapMarker(const gp_Pnt& P)
{
  if ( !m_plane.has_value() )
    return;

  this->ensureSnapMarker();

  // Cross half-size: a fraction of the grid step (fallback to a small default).
  const double h = (m_grainSize > Precision::Confusion()) ? 0.35*m_grainSize : 1.0;
  const gp_Vec u( m_plane->XDirection() );
  const gp_Vec v( m_plane->YDirection() );

  const gp_Pnt a = P.Translated( u.Multiplied(-h) );
  const gp_Pnt b = P.Translated( u.Multiplied( h) );
  const gp_Pnt c = P.Translated( v.Multiplied(-h) );
  const gp_Pnt d = P.Translated( v.Multiplied( h) );

  m_snapPts->SetNumberOfPoints(4);
  m_snapPts->SetPoint(0, a.X(), a.Y(), a.Z());
  m_snapPts->SetPoint(1, b.X(), b.Y(), b.Z());
  m_snapPts->SetPoint(2, c.X(), c.Y(), c.Z());
  m_snapPts->SetPoint(3, d.X(), d.Y(), d.Z());

  vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
  lines->InsertNextCell(2); lines->InsertCellPoint(0); lines->InsertCellPoint(1);
  lines->InsertNextCell(2); lines->InsertCellPoint(2); lines->InsertCellPoint(3);
  m_snapPD->SetLines(lines);

  m_snapPts->Modified();
  m_snapPD->Modified();

  if ( m_renderer && m_renderer->GetRenderWindow() )
    m_renderer->GetRenderWindow()->Render();
}

//-----------------------------------------------------------------------------

void asiVisu_InteractorStyleSketch::clearSnapMarker()
{
  if ( m_snapActor && m_renderer )
    m_renderer->RemoveActor(m_snapActor);

  m_snapActor = nullptr;
  m_snapPD    = nullptr;
  m_snapPts   = nullptr;
}
