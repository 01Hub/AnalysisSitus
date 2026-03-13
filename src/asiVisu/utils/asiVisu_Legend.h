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

#ifndef asiVisu_Legend_h
#define asiVisu_Legend_h

// asiVisu includes
#include <asiVisu.h>

// VTK includes
#pragma warning(push, 0)
#include <vtkActor2D.h>
#include <vtkCallbackCommand.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSmartPointer.h>
#include <vtkTextActor.h>
#pragma warning(pop)

// STD includes
#include <string>
#include <vector>

class vtkRenderer;

//! Reusable legend overlay that draws colored rectangles with text labels.
//! Font size and layout are automatically scaled based on the render window
//! size so the legend is legible on high-DPI displays.
class asiVisu_EXPORT asiVisu_Legend
{
public:

  //! Single legend entry.
  struct Item
  {
    double      R, G, B; //!< Color (0-1 range).
    std::string Label;   //!< Text label.
  };

public:

  asiVisu_Legend();

  ~asiVisu_Legend();

public:

  //! Adds a legend item.
  void AddItem(const double r,
               const double g,
               const double b,
               const char*  label);

  //! Clears all items.
  void ClearItems();

  //! Sets the base font size in points at 1080p. The actual font size
  //! is scaled proportionally to the render window height.
  //! Default is 16.
  void SetBaseFontSize(const int fontSize);

  //! Sets the position of the legend's bottom-left corner in pixels.
  void SetPosition(const int x, const int y);

  //! Builds the legend actors, adds them to the renderer, and forces
  //! a render so the legend appears immediately.
  void AddToRenderer(vtkRenderer* renderer);

  //! Removes all legend actors from the renderer.
  void RemoveFromRenderer();

  //! \return true if the legend is currently rendered.
  bool IsRendered() const { return m_bIsRendered; }

  //! \return all managed 2D actors (for external overlay tracking).
  const std::vector<vtkSmartPointer<vtkActor2D>>& GetActors() const;

  //! Installs mouse event observers on the interactor so the user
  //! can drag the legend by clicking and holding on it.
  void EnableDrag(vtkRenderWindowInteractor* interactor);

  //! Removes all drag-related event observers.
  void DisableDrag();

private:

  void buildActors(vtkRenderer* renderer);
  void clearActors();

  // Drag support.
  static void ProcessEvents(vtkObject*    caller,
                             unsigned long eventId,
                             void*         clientData,
                             void*         callData);

  void onPress(int x, int y);
  void onMove(int x, int y);
  void onRelease();
  bool hitTest(int x, int y) const;
  void capturePositions();

private:

  std::vector<Item>  m_items;        //!< Legend entries.
  int                m_iBaseFontSize; //!< Font size at 1080p reference.
  int                m_iPosX;        //!< X origin (pixels).
  int                m_iPosY;        //!< Y origin (pixels).
  bool               m_bIsRendered;  //!< Whether actors are in a renderer.

  //! Single actor for all colored rectangles.
  vtkSmartPointer<vtkActor2D> m_rectActor;

  //! Text actors (one per item).
  std::vector<vtkSmartPointer<vtkTextActor>> m_textActors;

  //! All actors managed by this legend (for bulk add/remove).
  std::vector<vtkSmartPointer<vtkActor2D>> m_allActors;

  //! Renderer this legend is currently attached to.
  vtkRenderer* m_pRenderer;

  // --- Drag state ---

  vtkSmartPointer<vtkCallbackCommand> m_dragCallback;  //!< Event callback.
  vtkRenderWindowInteractor*          m_pInteractor;   //!< Non-owning.
  unsigned long m_tagPress;   //!< Observer tag for LeftButtonPress.
  unsigned long m_tagMove;    //!< Observer tag for MouseMove.
  unsigned long m_tagRelease; //!< Observer tag for LeftButtonRelease.
  bool          m_bDragging;  //!< True while the user is dragging.
  int           m_iDragStartMouseX; //!< Mouse X at drag start.
  int           m_iDragStartMouseY; //!< Mouse Y at drag start.

  //! Bounding box in display pixels (computed in buildActors).
  int m_iBBoxX0, m_iBBoxY0, m_iBBoxX1, m_iBBoxY1;

  //! Captured positions at drag start for delta-based repositioning.
  std::vector<std::pair<double,double>> m_origTextPositions;
  std::vector<double>                   m_origMeshPoints;
  int m_iOrigBBoxX0, m_iOrigBBoxY0, m_iOrigBBoxX1, m_iOrigBBoxY1;
};

#endif
