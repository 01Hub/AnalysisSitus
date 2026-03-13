//-----------------------------------------------------------------------------
// Created on: 13 March 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2015-present, Sergey Slyadnev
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
#include <asiVisu_Legend.h>

// VTK includes
#pragma warning(push, 0)
#include <vtkCellArray.h>
#include <vtkCellData.h>
#include <vtkCoordinate.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper2D.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkTextProperty.h>
#include <vtkUnsignedCharArray.h>
#pragma warning(pop)

#include <algorithm>

//-----------------------------------------------------------------------------

asiVisu_Legend::asiVisu_Legend()
  : m_iBaseFontSize(16),
    m_iPosX        (10),
    m_iPosY        (10),
    m_bIsRendered  (false),
    m_pRenderer    (nullptr)
{
}

//-----------------------------------------------------------------------------

asiVisu_Legend::~asiVisu_Legend()
{
  // Intentionally no RemoveFromRenderer() here: actors stay alive
  // in the renderer (and in PrsManager overlay tracking) after the
  // Legend object is destroyed.
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::AddItem(const double r,
                             const double g,
                             const double b,
                             const char*  label)
{
  m_items.push_back( {r, g, b, std::string(label)} );
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::ClearItems()
{
  m_items.clear();
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::SetBaseFontSize(const int fontSize)
{
  m_iBaseFontSize = fontSize;
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::SetPosition(const int x, const int y)
{
  m_iPosX = x;
  m_iPosY = y;
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::AddToRenderer(vtkRenderer* renderer)
{
  if ( !renderer )
    return;

  RemoveFromRenderer();

  buildActors(renderer);

  for ( auto& actor : m_allActors )
    renderer->AddActor2D(actor);

  m_pRenderer   = renderer;
  m_bIsRendered = true;

  // Force a render so the legend appears immediately,
  // without waiting for a mouse-over event.
  if ( renderer->GetRenderWindow() )
    renderer->GetRenderWindow()->Render();
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::RemoveFromRenderer()
{
  if ( !m_bIsRendered || !m_pRenderer )
    return;

  for ( auto& actor : m_allActors )
    m_pRenderer->RemoveActor2D(actor);

  clearActors();
  m_pRenderer   = nullptr;
  m_bIsRendered = false;
}

//-----------------------------------------------------------------------------

const std::vector<vtkSmartPointer<vtkActor2D>>&
  asiVisu_Legend::GetActors() const
{
  return m_allActors;
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::buildActors(vtkRenderer* renderer)
{
  clearActors();

  if ( m_items.empty() )
    return;

  /* ============================================
   *  Compute DPI scale factor from window size.
   * ============================================ */

  double dpiScale = 1.0;

  if ( renderer->GetRenderWindow() )
  {
    int* winSize = renderer->GetRenderWindow()->GetSize();

    if ( winSize[1] > 0 )
      dpiScale = winSize[1] / 1080.0; // 1080p is the reference.
  }

  // Clamp so the legend is never absurdly small or large.
  dpiScale = std::max(0.8, std::min(dpiScale, 4.0));

  const int fontSize  = (int)(m_iBaseFontSize * dpiScale);
  const int rectSize  = fontSize;
  const int rowHeight = fontSize + (int)(6 * dpiScale);
  const int gap       = (int)(6 * dpiScale);
  const int posX      = (int)(m_iPosX * dpiScale);
  const int posY      = (int)(m_iPosY * dpiScale);
  const int n         = (int) m_items.size();

  /* ============================================
   *  Build colored rectangles as a single mesh.
   * ============================================ */

  vtkSmartPointer<vtkPoints>
    pts = vtkSmartPointer<vtkPoints>::New();

  vtkSmartPointer<vtkCellArray>
    quads = vtkSmartPointer<vtkCellArray>::New();

  vtkSmartPointer<vtkUnsignedCharArray>
    colors = vtkSmartPointer<vtkUnsignedCharArray>::New();
  //
  colors->SetNumberOfComponents(3);
  colors->SetName("Colors");

  for ( int i = 0; i < n; ++i )
  {
    const double y = posY + i * rowHeight;
    const double x = posX;

    const vtkIdType base = pts->GetNumberOfPoints();
    pts->InsertNextPoint(x,            y,            0);
    pts->InsertNextPoint(x + rectSize, y,            0);
    pts->InsertNextPoint(x + rectSize, y + rectSize, 0);
    pts->InsertNextPoint(x,            y + rectSize, 0);

    vtkIdType quad[4] = {base, base + 1, base + 2, base + 3};
    quads->InsertNextCell(4, quad);

    unsigned char rgb[3] = { static_cast<unsigned char>(m_items[i].R * 255),
                             static_cast<unsigned char>(m_items[i].G * 255),
                             static_cast<unsigned char>(m_items[i].B * 255) };
    colors->InsertNextTypedTuple(rgb);
  }

  vtkSmartPointer<vtkPolyData>
    polyData = vtkSmartPointer<vtkPolyData>::New();
  //
  polyData->SetPoints(pts);
  polyData->SetPolys(quads);
  polyData->GetCellData()->SetScalars(colors);

  vtkSmartPointer<vtkCoordinate>
    coord = vtkSmartPointer<vtkCoordinate>::New();
  //
  coord->SetCoordinateSystemToDisplay();

  vtkSmartPointer<vtkPolyDataMapper2D>
    mapper = vtkSmartPointer<vtkPolyDataMapper2D>::New();
  //
  mapper->SetInputData(polyData);
  mapper->SetTransformCoordinate(coord);

  m_rectActor = vtkSmartPointer<vtkActor2D>::New();
  m_rectActor->SetMapper(mapper);
  m_allActors.push_back(m_rectActor);

  /* =====================
   *  Build text actors.
   * ===================== */

  for ( int i = 0; i < n; ++i )
  {
    const int y = posY + i * rowHeight;
    const int x = posX + rectSize + gap;

    vtkSmartPointer<vtkTextActor>
      ta = vtkSmartPointer<vtkTextActor>::New();
    //
    ta->SetInput( m_items[i].Label.c_str() );
    ta->SetPosition(x, y);
    ta->GetTextProperty()->SetFontSize(fontSize);
    ta->GetTextProperty()->SetColor(m_items[i].R, m_items[i].G, m_items[i].B);

    m_textActors.push_back(ta);
    m_allActors.push_back(ta);
  }
}

//-----------------------------------------------------------------------------

void asiVisu_Legend::clearActors()
{
  m_rectActor = nullptr;
  m_textActors.clear();
  m_allActors.clear();
}
