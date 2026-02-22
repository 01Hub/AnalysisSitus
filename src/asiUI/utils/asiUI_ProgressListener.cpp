//-----------------------------------------------------------------------------
// Created on: 29 December 2016
//-----------------------------------------------------------------------------
// Copyright (c) 2017, Sergey Slyadnev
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
#include <asiUI_ProgressListener.h>

// STL includes
#include <algorithm>

// asiUI includes
#include <asiUI_ProgressNotifier.h>
#include <asiUI_StatusBar.h>
#include <asiUI_StatusBarImpl.h>

// Qt includes
#pragma warning(push, 0)
#include <QCoreApplication>
#include <QMainWindow>
#pragma warning(pop)

#ifdef _WIN32
// We cannot include <shobjidl.h> or even <combaseapi.h> because OCCT's
// glext.h includes <windows.h> with WIN32_LEAN_AND_MEAN, making the
// include guard _WINDOWS_ active without OLE types (LPMSG, etc.).
// Any COM header that transitively pulls in <oleidl.h> will fail.
// Instead, we declare CoCreateInstance manually and define a minimal
// ITaskbarList3-compatible vtable struct. Basic types (HWND, HRESULT,
// GUID, etc.) are available from the already-included <windows.h>.

#ifndef CLSCTX_INPROC_SERVER
#define CLSCTX_INPROC_SERVER 0x1
#endif

#ifndef _OBJBASE_H_
extern "C" __declspec(dllimport)
HRESULT __stdcall CoCreateInstance(const GUID& rclsid,
                                   void*       pUnkOuter,
                                   DWORD       dwClsContext,
                                   const GUID& riid,
                                   void**      ppv);
#endif

namespace
{
  // Taskbar progress flags (TBPF_*).
  enum
  {
    asiTBPF_NOPROGRESS    = 0x00,
    asiTBPF_INDETERMINATE = 0x01,
    asiTBPF_NORMAL        = 0x02,
    asiTBPF_ERROR         = 0x04
  };

  // CLSID_TaskbarList {56FDF344-FD6D-11d0-958A-006097C9A090}
  static const GUID asiCLSID_TaskbarList =
    {0x56FDF344, 0xFD6D, 0x11d0, {0x95, 0x8A, 0x00, 0x60, 0x97, 0xC9, 0xA0, 0x90}};

  // IID_ITaskbarList3 {ea1afb91-9e28-4b86-90e9-9e9f8a5eefaf}
  static const GUID asiIID_ITaskbarList3 =
    {0xea1afb91, 0x9e28, 0x4b86, {0x90, 0xe9, 0x9e, 0x9f, 0x8a, 0x5e, 0xef, 0xaf}};

  // Minimal vtable-compatible struct matching ITaskbarList3 layout.
  // Includes IUnknown methods directly to avoid depending on <unknwn.h>.
  struct asiITaskbarList3
  {
    // IUnknown
    virtual HRESULT       __stdcall QueryInterface(const GUID&, void**) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    // ITaskbarList
    virtual HRESULT __stdcall HrInit() = 0;
    virtual HRESULT __stdcall AddTab(HWND) = 0;
    virtual HRESULT __stdcall DeleteTab(HWND) = 0;
    virtual HRESULT __stdcall ActivateTab(HWND) = 0;
    virtual HRESULT __stdcall SetActiveAlt(HWND) = 0;
    // ITaskbarList2
    virtual HRESULT __stdcall MarkFullscreenWindow(HWND, BOOL) = 0;
    // ITaskbarList3
    virtual HRESULT __stdcall SetProgressValue(HWND, ULONGLONG, ULONGLONG) = 0;
    virtual HRESULT __stdcall SetProgressState(HWND, int) = 0;
  };
}

#endif

//-----------------------------------------------------------------------------

//! Constructor accepting all necessary facilities.
//! \param statusBar     [in] status bar.
//! \param notifier      [in] progress notifier.
//! \param logger        [in] logger instance.
//! \param processEvents [in] enables/disables Qt events processing. The processing
//!                           is done to make the progress indication more responsive,
//!                           though it may slow down the application and lead to
//!                           strange side effects on VTK visualization.
asiUI_ProgressListener::asiUI_ProgressListener(const Handle(asiUI_IStatusBar)&         statusBar,
                                               const Handle(ActAPI_IProgressNotifier)& notifier,
                                               const Handle(asiUI_Logger)&             logger,
                                               const bool                              processEvents)
: QObject          (),
  m_statusBar      (statusBar),
  m_notifier       (notifier),
  m_logger         (logger),
  m_bProcessEvents (processEvents)
#ifdef _WIN32
  , m_pTaskbar (nullptr)
  , m_hwnd     (nullptr)
#endif
{}

//-----------------------------------------------------------------------------

//! Constructor with main window for Windows taskbar progress.
//! \param statusBar     [in] status bar.
//! \param notifier      [in] progress notifier.
//! \param logger        [in] logger instance.
//! \param processEvents [in] enables/disables Qt events processing.
//! \param mainWindow    [in] main window. If non-null, progress will be
//!                           reflected on the Windows taskbar icon.
asiUI_ProgressListener::asiUI_ProgressListener(const Handle(asiUI_IStatusBar)&         statusBar,
                                               const Handle(ActAPI_IProgressNotifier)& notifier,
                                               const Handle(asiUI_Logger)&             logger,
                                               const bool                              processEvents,
                                               QMainWindow*                            mainWindow)
: QObject          (),
  m_statusBar      (statusBar),
  m_notifier       (notifier),
  m_logger         (logger),
  m_bProcessEvents (processEvents)
#ifdef _WIN32
  , m_pTaskbar (nullptr)
  , m_hwnd     (nullptr)
#endif
{
#ifdef _WIN32
  if ( mainWindow )
  {
    m_hwnd = (HWND)mainWindow->winId();

    asiITaskbarList3* pTaskbar = nullptr;
    HRESULT hr = CoCreateInstance(asiCLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER,
                                  asiIID_ITaskbarList3, (void**)&pTaskbar);

    if ( SUCCEEDED(hr) && pTaskbar )
    {
      hr = pTaskbar->HrInit();

      if ( SUCCEEDED(hr) )
        m_pTaskbar = pTaskbar;
      else
        pTaskbar->Release();
    }
  }
#endif
}

//-----------------------------------------------------------------------------

//! Destructor.
asiUI_ProgressListener::~asiUI_ProgressListener()
{
#ifdef _WIN32
  if ( m_pTaskbar )
    ((asiITaskbarList3*)m_pTaskbar)->Release();
#endif
}

//-----------------------------------------------------------------------------

//! Connects this listener to the sender object.
void asiUI_ProgressListener::Connect()
{
  // Get progress signaler
  Handle(asiUI_ProgressNotifier)
    notifierImpl = Handle(asiUI_ProgressNotifier)::DownCast(m_notifier);
  //
  QObject* pSignaler = notifierImpl->SignalNotifier();

  // Get status bar signaler
  Handle(asiUI_StatusBarImpl)
    statusImpl = Handle(asiUI_StatusBarImpl)::DownCast(m_statusBar);
  //
  asiUI_StatusBar* pStatusBar = statusImpl->GetStatusBar();

  connect( pSignaler, SIGNAL ( ProgressUpdated() ),
           this,      SLOT   ( onStep() ),
           Qt::AutoConnection );
  //
  connect( pSignaler, SIGNAL ( MessageUpdated() ),
           this,      SLOT   ( onMessage() ),
           Qt::AutoConnection );
  //
  connect( pSignaler, SIGNAL ( LogMessageSent() ),
           this,      SLOT   ( onLogMessage() ),
           Qt::AutoConnection );
  //
  connect( pSignaler, SIGNAL ( StatusChanged(const int) ),
           this,      SLOT   ( onStatus(const int) ),
           Qt::AutoConnection );
  //
  connect( pStatusBar, SIGNAL ( CancelClicked() ),
           this,       SLOT   ( onCancel() ) );
  //
  connect( pStatusBar, SIGNAL ( InfoClicked() ),
           this,       SLOT   ( onInfo() ) );
}

//-----------------------------------------------------------------------------

void asiUI_ProgressListener::SetProcessEvents(const bool on)
{
  m_bProcessEvents = on;
}

//-----------------------------------------------------------------------------

//! Progress updated.
void asiUI_ProgressListener::onStep()
{
  // Get status bar signaler
  Handle(asiUI_StatusBarImpl)
    statusImpl = Handle(asiUI_StatusBarImpl)::DownCast(m_statusBar);
  //
  asiUI_StatusBar* pStatusBar = statusImpl->GetStatusBar();

  if ( m_notifier->ProgressStatus() == Progress_Undefined )
    return;

  if ( !m_notifier->IsInfinite() )
  {
    const int Capacity = m_notifier->Capacity();
    if ( Capacity )
    {
      double Progress = (double) m_notifier->CurrentProgress() / Capacity;

      pStatusBar->UpdateProgress( int(Progress * 100) );

#ifdef _WIN32
      if ( m_pTaskbar )
        ((asiITaskbarList3*)m_pTaskbar)->SetProgressValue((HWND)m_hwnd,
                                                       m_notifier->CurrentProgress(),
                                                       Capacity);
#endif
    }
    else
      pStatusBar->UpdateProgress(0);
  }
  else
  {
    int Progress = m_notifier->CurrentProgress();

    // Enrich message with summary step
    TCollection_AsciiString Msg = m_notifier->MessageKey();
    Msg += TCollection_AsciiString(" (") + Progress + TCollection_AsciiString(")");

    // Set message
    m_statusBar->SetProgressText(Msg);
  }

  if ( m_bProcessEvents )
    QCoreApplication::processEvents();
}

//-----------------------------------------------------------------------------

//! Message changed.
void asiUI_ProgressListener::onMessage()
{
  m_statusBar->SetProgressText( m_notifier->MessageKey() );

  if ( m_bProcessEvents )
    QCoreApplication::processEvents();
}

//-----------------------------------------------------------------------------

//! Log message sent.
void asiUI_ProgressListener::onLogMessage()
{
  // Get progress signaler
  Handle(asiUI_ProgressNotifier)
    notifierImpl = Handle(asiUI_ProgressNotifier)::DownCast(m_notifier);

  ActAPI_LogMessageList listFromAlgo = notifierImpl->AlgoLogger()->PopMessageList();

  // Sort the collection of messages by their timestamps
  //std::sort( listFromAlgo.begin(), listFromAlgo.end() );

  // Show messages to the user
  m_logger->Dispatch(listFromAlgo);

  if ( m_bProcessEvents )
    QCoreApplication::processEvents();
}

//-----------------------------------------------------------------------------

//! Status changed.
//! \param status [in] new progress status.
void asiUI_ProgressListener::onStatus(const int status)
{
  // Get status bar signaler
  Handle(asiUI_StatusBarImpl)
    statusImpl = Handle(asiUI_StatusBarImpl)::DownCast(m_statusBar);
  //
  asiUI_StatusBar* pStatusBar = statusImpl->GetStatusBar();

  switch (status)
  {
    case Progress_Running:
    {
      pStatusBar->ShowProgress(true);
      pStatusBar->EnableCancelButton(true);
      pStatusBar->SetProgressInfinite( m_notifier->IsInfinite() );

#ifdef _WIN32
      if ( m_pTaskbar )
        ((asiITaskbarList3*)m_pTaskbar)->SetProgressState(
          (HWND)m_hwnd,
          m_notifier->IsInfinite() ? asiTBPF_INDETERMINATE : asiTBPF_NORMAL);
#endif
    }
    break;

    case Progress_Canceled:
    {
      pStatusBar->ShowProgress(false);

#ifdef _WIN32
      if ( m_pTaskbar )
        ((asiITaskbarList3*)m_pTaskbar)->SetProgressState((HWND)m_hwnd, asiTBPF_NOPROGRESS);
#endif
    }
    break;

    case Progress_Succeeded:
    {
      pStatusBar->ShowProgress(false);

#ifdef _WIN32
      if ( m_pTaskbar )
        ((asiITaskbarList3*)m_pTaskbar)->SetProgressState((HWND)m_hwnd, asiTBPF_NOPROGRESS);
#endif
    }
    break;

    case Progress_Failed:
    {
      pStatusBar->ShowProgress(false);

#ifdef _WIN32
      if ( m_pTaskbar )
        ((asiITaskbarList3*)m_pTaskbar)->SetProgressState((HWND)m_hwnd, asiTBPF_ERROR);
#endif
    }
    break;

    default:
      break;
  }
}

//-----------------------------------------------------------------------------

//! Cancellation requested.
void asiUI_ProgressListener::onCancel()
{
  // Get status bar signaler
  Handle(asiUI_StatusBarImpl)
    statusImpl = Handle(asiUI_StatusBarImpl)::DownCast(m_statusBar);
  //
  asiUI_StatusBar* pStatusBar = statusImpl->GetStatusBar();

  if ( m_notifier->ProgressStatus() == Progress_Running )
    m_notifier->Cancel();

  // disable stop button...
  pStatusBar->EnableCancelButton(false);

  if ( m_bProcessEvents )
    QCoreApplication::processEvents();
}

//-----------------------------------------------------------------------------

//! Information requested.
void asiUI_ProgressListener::onInfo()
{
  // TODO: NYI
}
