//-----------------------------------------------------------------------------
// Created on: 13 April 2023
//-----------------------------------------------------------------------------
// Copyright (c) 2023-present, Elizaveta Krylova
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

#ifndef asiUI_DialogBuildGordon_h
#define asiUI_DialogBuildGordon_h

// asiUI includes
#include <asiUI_LineEdit.h>
#include <asiUI_ViewerPart.h>
// asiEngine include
#include <asiEngine_Model.h>

// VTK includes
#include <vtkSmartPointer.h>

class vtkActor;
class vtkActor2D;
class vtkLabeledDataMapper;
class vtkPolyDataMapper;
class vtkRenderer;

// Qt includes
#include <Standard_WarningsDisable.hxx>
//
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
//
#include <Standard_WarningsRestore.hxx>

class asiUI_DialogBuildGordonSelectEdges;

//-----------------------------------------------------------------------------

//! Dialog for Gordon surface building.
class asiUI_DialogBuildGordon : public QDialog
{
  Q_OBJECT

public:

  //! Ctor.
  //! \param[in] model    the data model instance.
  //! \param[in] pViewer  the connected viewer.
  //! \param[in] progress the progress notifier.
  //! \param[in] plotter  the imperative plotter.
  //! \param[in] parent   the parent widget.
  asiUI_EXPORT
    asiUI_DialogBuildGordon(const Handle(asiEngine_Model)&     model,
                            asiUI_ViewerPart*                  pViewer,
                            ActAPI_ProgressEntry               progress,
                            ActAPI_PlotterEntry                plotter,
                            QWidget*                           parent = nullptr);

  //! Dtor.
  asiUI_EXPORT
    virtual ~asiUI_DialogBuildGordon();

public:

  //! Grabs the selected edges from the selection dialogs into the main dialog.
  void grabPickedEdges(bool isProfile);

public slots:

  //! Reaction on clicking "Apply" button.
  void onApply();

  //! Profile edge selection button clicked.
  void onProfile();

  //! Guides edge selection button clicked.
  void onGuide();

  //! Highlights the currently specified profile edges in the viewer.
  void onHighlightProfiles();

  //! Highlights the currently specified guide edges in the viewer.
  void onHighlightGuides();

  //! Reaction on visual diagnostics (on/off).
  void onDiagnostics();

protected:

  //! Highlights in the connected viewer the edges whose 1-based indices are
  //! listed in the passed string (the contents of a profiles/guides field).
  //! \param[in] idsText the whitespace-separated edge indices.
  void highlightEdges(const QString& idsText);

  //! Cleans up temporary diagnostic objects (the GORDON_path_* polylines)
  //! when the dialog is closed.
  //! \param[in] evt the close event.
  virtual void closeEvent(QCloseEvent* evt) override;

protected:

  //! Widgets.
  struct t_widgets
  {
    QPushButton*      pApply;            //!< Apply surface fitting method.
    QPushButton*      pClose;            //!< Closes the dialog.
    QPushButton*      pChooseProfile;    //!< Choose profiles.
    QPushButton*      pChooseGuides;     //!< Choose guides.
    QPushButton*      pHighlightProfile; //!< Highlight profile edges.
    QPushButton*      pHighlightGuides;  //!< Highlight guide edges.
    asiUI_LineEdit*   pProfiles;         //!< Indices of profile edges.
    asiUI_LineEdit*   pGuides;           //!< Indices of guide edges.
    asiUI_LineEdit*   pNumDiscrPoints;   //!< Number of discretisated points.
    QCheckBox*        pDiagnostics;      //!< Visual diagnostics on/off.

    //! Default ctor.
    t_widgets() : pApply            (nullptr),
                  pClose            (nullptr),
                  pChooseProfile    (nullptr),
                  pChooseGuides     (nullptr),
                  pHighlightProfile (nullptr),
                  pHighlightGuides  (nullptr),
                  pProfiles         (nullptr),
                  pGuides           (nullptr),
                  pNumDiscrPoints   (nullptr),
                  pDiagnostics      (nullptr)
    {}

    void Release()
    {
      delete pApply;            pApply            = nullptr;
      delete pClose;            pClose            = nullptr;
      delete pChooseProfile;    pChooseProfile    = nullptr;
      delete pChooseGuides;     pChooseGuides     = nullptr;
      delete pHighlightProfile; pHighlightProfile = nullptr;
      delete pHighlightGuides;  pHighlightGuides  = nullptr;
      delete pProfiles;         pProfiles         = nullptr;
      delete pGuides;           pGuides           = nullptr;
      delete pNumDiscrPoints;   pNumDiscrPoints   = nullptr;
      delete pDiagnostics;      pDiagnostics      = nullptr;
    }
  };

  t_widgets                           m_widgets;           //!< UI controls.
  QVBoxLayout*                        m_pMainLayout;       //!< Layout of the widget.
  asiUI_ViewerPart*                   m_pViewer;           //!< External reference to viewer.
  Handle(asiEngine_Model)             m_model;             //!< Data Model instance.
  bool                                m_blockPointsChange; //!< block for points table change.
  asiUI_DialogBuildGordonSelectEdges* m_pProfileSelector;  //!< Selector for profile edges.
  asiUI_DialogBuildGordonSelectEdges* m_pGuideSelector;    //!< Selector for guide edges.
  bool                                m_bDiagnostics;      //!< Visual diagnostics on/off.

  /* Diagnostics */

  ActAPI_ProgressEntry m_progress; //!< Progress notifier.
  ActAPI_PlotterEntry  m_plotter;  //!< Imperative plotter.

};

//! Dialog for edge selection.
class asiUI_DialogBuildGordonSelectEdges : public QDialog
{
  Q_OBJECT

  public:

  //! Ctor.
  //! \param[in] model      the data model instance.
  //! \param[in] mainDialog the main dialog.
  //! \param[in] pViewer    the part viewer.
  //! \param[in] isProfile  the flag for correct edge ids transportation.
  //! \param[in] parent     the parent widget.
  asiUI_EXPORT
    asiUI_DialogBuildGordonSelectEdges(const Handle(asiEngine_Model)& model,
                                       asiUI_DialogBuildGordon*       mainDialog,
                                       asiUI_ViewerPart*              pViewer,
                                       bool                           isProfile,
                                       QWidget*                       parent = nullptr);

  //! Dtor.
  asiUI_EXPORT virtual
    ~asiUI_DialogBuildGordonSelectEdges();

public:

  //! Activates the selector: clears any existing selection, switches the
  //! viewer to edge-selection mode, resets the cached edges and the preview
  //! path actor.
  void activate();

  //! Removes the transient preview path actor from the viewer.
  void clearPath();

public slots:

  //! Reaction on clicking "Apply" button.
  void onApply();

  //! Cancel button clicked.
  void onCancel();

  //! Reaction on edge picking.
  void onEdgePicked(asiVisu_ActorPickerResult*);

public:

  std::vector<int>           CachedEdgeIds;
  TColStd_PackedMapOfInteger CachedEdgeIdsMap;

protected:

  //! Refreshes the read-only field with the selected edge IDs and rebuilds
  //! the transient preview polyline through the midpoints of the selected
  //! edges.
  void updatePath();

  //! \return the renderer of the connected part viewer (or null).
  vtkRenderer* renderer() const;

protected:

  //! Widgets.
  struct t_widgets
  {
    QPushButton*    pApply;    //!< Apply surface fitting method.
    QPushButton*    pClose;    //!< Closes the dialog.
    asiUI_LineEdit* pEdgeIds;  //!< Read-only field with the selected edge IDs.

    //! Default ctor.
    t_widgets() : pApply    (nullptr),
                  pClose    (nullptr),
                  pEdgeIds  (nullptr)
    {}

    void Release()
    {
      delete pApply;    pApply    = nullptr;
      delete pClose;    pClose    = nullptr;
      delete pEdgeIds;  pEdgeIds  = nullptr;
    }
  };

  Handle(asiEngine_Model)  m_model;       //!< Data model instance.
  t_widgets                m_widgets;     //!< UI controls.
  asiUI_DialogBuildGordon* m_mainDialog;  //!< Main dialog for surface constructing.
  asiUI_ViewerPart*        m_pViewer;     //!< External reference to viewer.
  QVBoxLayout*             m_pMainLayout; //!< Layout of the widget.
  bool                     m_isProfile;   //!< Boolean flag for correct edge ids transportation.

  /* Transient preview of the selected-edges path (not a Data Model object). */
  vtkSmartPointer<vtkActor>             m_pathActor;   //!< Preview polyline actor.
  vtkSmartPointer<vtkPolyDataMapper>    m_pathMapper;  //!< Mapper of the preview polyline.
  vtkSmartPointer<vtkActor2D>           m_labelActor;  //!< Preview section-index labels actor.
  vtkSmartPointer<vtkLabeledDataMapper> m_labelMapper; //!< Mapper of the section-index labels.

};

#endif // asiUI_DialogBuildGordon_h
