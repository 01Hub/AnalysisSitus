//-----------------------------------------------------------------------------
// Created on: 31 March 2016
//-----------------------------------------------------------------------------
// Copyright (c) 2016-present, Sergey Slyadnev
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

#ifndef asiUI_ControlsModeling_h
#define asiUI_ControlsModeling_h

// asiUI includes
#include <asiUI_Common.h>
#include <asiUI_ViewerPart.h>

// Active Data includes
#include <ActAPI_IPlotter.h>
#include <ActAPI_IProgressNotifier.h>

// Qt includes
#pragma warning(push, 0)
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#pragma warning(pop)

// asiVisu includes
#include <asiVisu_InteractorStyleSketch.h>

// OCCT include
#include <TopoDS_Compound.hxx>
#include <TopTools_IndexedMapOfShape.hxx>

// VTK includes
#pragma warning(push, 0)
#include <vtkInteractorStyle.h>
#include <vtkSmartPointer.h>
#pragma warning(pop)

class asiData_GcsArcNode;
class asiData_GcsLineNode;
class asiData_GcsSketchNode;
class asiUI_ObjectBrowser;

//-----------------------------------------------------------------------------

//! Widget for modeling controls.
class asiUI_ControlsModeling : public QScrollArea
{
  Q_OBJECT

public:

  //! Ctor.
  //! \param[in] model       Data Model instance.
  //! \param[in] pPartViewer Part viewer.
  //! \param[in] pBrowser    object browser (selection source for constraints).
  //! \param[in] notifier    progress notifier.
  //! \param[in] plotter     imperative plotter.
  //! \param[in] parent      parent widget.
  asiUI_EXPORT
    asiUI_ControlsModeling(const Handle(asiEngine_Model)& model,
                           asiUI_ViewerPart*              pPartViewer,
                           asiUI_ObjectBrowser*           pBrowser,
                           ActAPI_ProgressEntry           notifier,
                           ActAPI_PlotterEntry            plotter,
                           QWidget*                       parent = nullptr);

public slots:

  void onCreateSketch   ();          //!< On creation of a new sketch.
  void onDrawLine       (bool on);   //!< On toggling the interactive line tool.
  void onDrawCircle     (bool on);   //!< On toggling the interactive circle tool.
  void onDrawArc        (bool on);   //!< On toggling the interactive arc tool.
  void onTangent        ();          //!< On tangency constraint (line + arc).
  void onCoincident     ();          //!< On coincidence constraint (line + arc endpoints).
  //
  void onDeleteFaces    (); //!< On face removal (gap will emerge).
  void onSuppressFaces  (); //!< On face suppression (useful for isolated features).
  void onDefeatureFaces (); //!< On "smart" face removal.
  void onDetachFaces    (); //!< On face detaching (breaking sharing).
  void onDetachAll      (); //!< On detaching all faces.
  //
  void onSew            (); //!< On sewing.
  void onAutoRepair     (); //!< On automatic repair.
  void onMaximizeFaces  (); //!< On face maximization.
  void onHealSmallEdges (); //!< On merging "small" edges.
  void onFillGap        (); //!< On gap filling.

signals:

  //! Emitted when a new sketch has been created, so that the host can
  //! refresh the object browser.
  void sketchCreated();

  //! Emitted when sketch elements have changed (e.g., after leaving the line
  //! tool), so that the host can refresh the object browser.
  void sketchModified();

private:

  //! Activates the interactive drawing tool on the active sketch. All draw
  //! modes share a single interactor style. \return true on success.
  bool activateSketchTool();

  //! Deactivates the interactive drawing tool and restores navigation.
  void deactivateSketchTool();

  //! Shared handler for the draw-mode toggle buttons.
  void handleDrawToggle(const asiVisu_InteractorStyleSketch::Mode mode, const bool on);

  //! Gathers snap targets (endpoints/centers) from the sketch's elements and
  //! passes them to the active drawing style.
  void refreshSnapPoints(const Handle(asiData_GcsSketchNode)& sketch);

  //! Enables/disables picking of the sketch grid point clouds. The grid is made
  //! pickable only while drawing, so it does not interfere with selecting
  //! sketch entities the rest of the time.
  //! \param[in] on true to make the grids pickable.
  void setGridsPickable(const bool on);

  //! Finds one line and one arc among the current selection (viewer union
  //! browser) and resolves their common owning sketch. Emits a message and
  //! returns false if the selection is not exactly one line and one arc in the
  //! same sketch.
  //! \param[out] lineNode   the selected line.
  //! \param[out] arcNode    the selected arc.
  //! \param[out] sketchNode the common owning sketch.
  //! \return true on success.
  bool selectedLineAndArc(Handle(asiData_GcsLineNode)&   lineNode,
                          Handle(asiData_GcsArcNode)&    arcNode,
                          Handle(asiData_GcsSketchNode)& sketchNode);

  //! Collects the currently selected sketch elements (line/arc) from the
  //! viewer and the browser, de-duplicated.
  //! \param[out] elems the selected element Nodes.
  void collectSelectedElements(std::vector<Handle(ActAPI_INode)>& elems);

  //! Returns the sketch that owns the given element Node (element -> Elements
  //! -> Sketch), or null.
  //! \param[in] elem the element Node.
  //! \return the owning sketch.
  Handle(asiData_GcsSketchNode)
    ownerSketch(const Handle(ActAPI_INode)& elem);

  //! Finds any two selected elements sharing one sketch (for symmetric
  //! constraints such as coincidence).
  //! \param[out] a          the first element.
  //! \param[out] b          the second element.
  //! \param[out] sketchNode the common owning sketch.
  //! \return true on success.
  bool selectedTwoElements(Handle(ActAPI_INode)&          a,
                           Handle(ActAPI_INode)&          b,
                           Handle(asiData_GcsSketchNode)& sketchNode);

  //! Creates a constraint, solves the sketch and refreshes the constraint
  //! glyphs, the viewer and the browser -- all inside one transaction so the
  //! whole operation is a single atomic undo.
  //! \param[in] type     the constraint type.
  //! \param[in] elems    the referenced element Nodes.
  //! \param[in] pointPos per-reference point selectors (may be empty).
  //! \param[in] sketch   the owning sketch.
  void applyAndSolve(const int                            type,
                     const Handle(ActAPI_HNodeList)&      elems,
                     const std::vector<int>&              pointPos,
                     const Handle(asiData_GcsSketchNode)& sketch);

private:

  QVBoxLayout* m_pMainLayout; //!< Layout of the widget.

  //! Widgets.
  struct t_widgets
  {
    struct t_basics
    {
      t_basics() : pCreateSketch(nullptr), pDrawLine(nullptr),
                   pDrawCircle(nullptr), pDrawArc(nullptr) {}

      QPushButton* pCreateSketch; //!< Creates a new sketch.
      QPushButton* pDrawLine;     //!< Toggles the interactive line-drawing tool.
      QPushButton* pDrawCircle;   //!< Toggles the interactive circle-drawing tool.
      QPushButton* pDrawArc;      //!< Toggles the interactive arc-drawing tool.
    } Basics;

    struct t_constraints
    {
      t_constraints() : pTangent(nullptr), pCoincident(nullptr) {}

      QPushButton* pTangent;    //!< Tangency constraint between a line and an arc.
      QPushButton* pCoincident; //!< Coincidence of a line endpoint and an arc endpoint.
    } Constraints;

    struct t_edit
    {
      t_edit() : pDeleteFaces    (nullptr),
                 pSuppressFaces  (nullptr),
                 pDefeatureFaces (nullptr),
                 pDetachFaces    (nullptr),
                 pDetachAll      (nullptr)
      {}

      QPushButton* pDeleteFaces;    //!< Deletes selected faces (only).
      QPushButton* pSuppressFaces;  //!< Deletes selected faces with all contours.
      QPushButton* pDefeatureFaces; //!< Deletes selected faces and stitches neighbors.
      QPushButton* pDetachFaces;    //!< Detaches selected faces from B-Rep.
      QPushButton* pDetachAll;      //!< Detaches all faces.
    } Edit;

    struct t_healing
    {
      t_healing() : pSew            (nullptr),
                    pAutoRepair     (nullptr),
                    pMaximizeFaces  (nullptr),
                    pHealSmallEdges (nullptr),
                    pFillGap        (nullptr)
      {}

      QPushButton* pSew;            //!< Sewing.
      QPushButton* pAutoRepair;     //!< Automatic repair.
      QPushButton* pMaximizeFaces;  //!< Maximizes faces.
      QPushButton* pHealSmallEdges; //!< Heals small edges.
      QPushButton* pFillGap;        //!< Fills gaps.
    } Healing;
  };

  t_widgets               m_widgets;       //!< Involved widgets.
  Handle(asiEngine_Model) m_model;         //!< Data Model instance.
  asiUI_ViewerPart*       m_partViewer;    //!< Part viewer.
  asiUI_ObjectBrowser*    m_objectBrowser; //!< Object browser (selection source).
  ActAPI_ProgressEntry    m_notifier;   //!< Progress Notifier.
  ActAPI_PlotterEntry     m_plotter;    //!< Imperative Plotter.

  //! Interactive drawing tool and the interactor style to restore on exit.
  vtkSmartPointer<asiVisu_InteractorStyleSketch> m_sketchStyle;
  vtkSmartPointer<vtkInteractorStyle>            m_prevStyle;

  //! Guard to suppress recursive handling while toggling sibling draw buttons.
  bool m_muteDrawToggles = false;

};

#endif
