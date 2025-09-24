//-----------------------------------------------------------------------------
// Created on: 25 September 2025
// Created by: Sergey Kiselev
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Sergey Kiselev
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

// cmdTest includes
#include <cmdTest.h>

//-----------------------------------------------------------------------------

#define check_args( statement ) \
if ( !( statement ) ) { \
  interp->GetProgress().SendLogMessage(LogErr(Normal) << "Wrong number of arguments."); \
  \
  return 1; \
}

//-----------------------------------------------------------------------------

namespace
{
  static std::map< ActAPI_ProgressStatus, std::string > _statuses;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_init(const Handle(asiTcl_Interp)& interp,
                                      int                          n,
                                      const char**                 a)
{
  check_args( n == 1 || n == 2 )

  interp->GetProgress().Init( n == 2 ? std::atoi( a[1] )
                                     : INT_MAX );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_reset(const Handle(asiTcl_Interp)& interp,
                                       int                          n,
                                       const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  interp->GetProgress().Reset();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_capacity(const Handle(asiTcl_Interp)& interp,
                                          int                          n,
                                          const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().Capacity();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_is_infinite(const Handle(asiTcl_Interp)& interp,
                                             int                          n,
                                             const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().IsInfinite();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_set_message_key(const Handle(asiTcl_Interp)& interp,
                                                 int                          n,
                                                 const char**                 a)
{
  check_args( n == 2 )

  interp->GetProgress().SetMessageKey( a[1] );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_message_key(const Handle(asiTcl_Interp)& interp,
                                             int                          n,
                                             const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().MessageKey();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_set_progress_status(const Handle(asiTcl_Interp)& interp,
                                                     int                          n,
                                                     const char**                 a)
{
  check_args( n == 2 )

  bool isFound = false;
  ActAPI_ProgressStatus statusValue = ActAPI_ProgressStatus::Progress_Undefined;

  for ( const auto& status : _statuses )
  {
    if ( status.second == a[1] )
    {
      statusValue = status.first; 
      isFound = true;

      break;
    }
  }

  if ( !isFound ) 
  {
    interp->GetProgress().SendLogMessage( LogErr(Normal) << "Wrong argument '%1' for command '%2'." << a[1] << a[0] ); \

    return 1;
  }


  interp->GetProgress().SetProgressStatus( statusValue );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_progress_status(const Handle(asiTcl_Interp)& interp,
                                                 int                          n,
                                                 const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << ( *_statuses.find( interp->GetProgress().ProgressStatus() ) ).second;

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_cancel(const Handle(asiTcl_Interp)& interp,
                                        int                          n,
                                        const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  interp->GetProgress().Cancel();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_is_cancelling(const Handle(asiTcl_Interp)& interp,
                                               int                          n,
                                               const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().IsCancelling();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_is_running(const Handle(asiTcl_Interp)& interp,
                                            int                          n,
                                            const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().IsRunning();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_is_failed(const Handle(asiTcl_Interp)& interp,
                                           int                          n,
                                           const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().IsFailed();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_current_progress(const Handle(asiTcl_Interp)& interp,
                                                  int                          n,
                                                  const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  *interp << interp->GetProgress().CurrentProgress();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_set_progress_on(const Handle(asiTcl_Interp)& interp,
                                                 int                          n,
                                                 const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  interp->GetProgress().SetProgressOn();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_set_progress_off(const Handle(asiTcl_Interp)& interp,
                                                  int                          n,
                                                  const char**                 cmdTest_NotUsed( a ))
{
  check_args( n == 1 )

  interp->GetProgress().SetProgressOff();

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_step_progress(const Handle(asiTcl_Interp)& interp,
                                               int                          n,
                                               const char**                 a)
{
  check_args( n == 2 )

  interp->GetProgress().StepProgress( std::atoi( a[1] ) );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_set_progress(const Handle(asiTcl_Interp)& interp,
                                              int                          n,
                                              const char**                 a)
{
  check_args( n == 2 )

  interp->GetProgress().SetProgress( std::atoi( a[1] ) );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer notifier_process_events(const Handle(asiTcl_Interp)& interp,
                                                int                          n,
                                                const char**                 a)
{
  check_args( n == 1 )

  interp->GetProgress().ProcessEvents();

  return 0;
}

//-----------------------------------------------------------------------------

void cmdTest::Commands_Notifier(const Handle(asiTcl_Interp)&      interp,
                                const Handle(Standard_Transient)& cmdTest_NotUsed(data))
{
  static const char* group = "cmdTest";

  static Standard_Boolean Done = Standard_False;
  if (Done) return;
  Done = Standard_True;

  std::ios::sync_with_stdio();

  _statuses.insert( { Progress_Undefined, "undefined" } );
  _statuses.insert( { Progress_Running,   "running"   } );
  _statuses.insert( { Progress_Succeeded, "succeeded" } );
  _statuses.insert( { Progress_Failed,    "failed"    } );
  _statuses.insert( { Progress_Canceled,  "canceled"  } );

  interp->AddCommand( "notifier-init",
                      "notifier-init [N]"
                      "  Initializes the Progress Notifier with the deterministic capacity value."
                      "  Init notifier using INT_MAX steps in case of missed N argument.",
                      __FILE__, group, notifier_init );

  interp->AddCommand( "notifier-reset",
                      "notifier-reset"
                      "  Reset method for the Progress Notifier.",
                      __FILE__, group, notifier_reset );

  interp->AddCommand( "notifier-capacity",
                      "notifier-capacity"
                      "  Returns the capacity value.",
                      __FILE__, group, notifier_capacity );

  interp->AddCommand( "notifier-is-infinite",
                      "notifier-is-infinite"
                      "  Returns true if the capacity value is infinite.",
                      __FILE__, group, notifier_is_infinite );

  interp->AddCommand( "notifier-set-message-key",
                      "notifier-set-message-key <msg>"
                      "  Sets message (localization) key.",
                      __FILE__, group, notifier_set_message_key );

  interp->AddCommand( "notifier-message-key",
                      "notifier-message-key"
                      "  Returns message localization key.",
                      __FILE__, group, notifier_message_key );

  interp->AddCommand( "notifier-set-progress-status",
                      "notifier-set-progress-status < undefined | running | succeeded | failed | canceled >"
                      "  Sets the ultimate progress status for the job.",
                      __FILE__, group, notifier_set_progress_status );

  interp->AddCommand( "notifier-progress-status",
                      "notifier-progress-status"
                      "  Returns current progress status.",
                      __FILE__, group, notifier_progress_status );

  interp->AddCommand( "notifier-cancel",
                      "notifier-cancel"
                      "  Requests job cancellation.",
                      __FILE__, group, notifier_cancel );

  interp->AddCommand( "notifier-is-cancelling",
                      "notifier-is-cancelling"
                      "  Checks whether the job is being canceled.",
                      __FILE__, group, notifier_is_cancelling );

  interp->AddCommand( "notifier-is-running",
                      "notifier-is-running"
                      "  Checks whether the job is in running state.",
                      __FILE__, group, notifier_is_running );

  interp->AddCommand( "notifier-is-failed",
                      "notifier-is-failed"
                      "  Checks whether the job is in failed state.",
                      __FILE__, group, notifier_is_failed );

  interp->AddCommand( "notifier-current-progress",
                      "notifier-current-progress"
                      "  Returns the currently cumulated progress value.",
                      __FILE__, group, notifier_current_progress );

  interp->AddCommand( "notifier-set-progress-on",
                      "notifier-set-progress-on"
                      "  Enables progress reporting.",
                      __FILE__, group, notifier_set_progress_on );

  interp->AddCommand( "notifier-set-progress-off",
                      "notifier-set-progress-off"
                      "  Disables progress reporting.",
                      __FILE__, group, notifier_set_progress_off );

  interp->AddCommand( "notifier-step-progress",
                      "notifier-step-progress <N>"
                      "  Increment the progress value by the passed step <N>.",
                      __FILE__, group, notifier_step_progress );

  interp->AddCommand( "notifier-set-progress",
                      "notifier-set-progress <N>"
                      "  Set the progress value <N>.",
                      __FILE__, group, notifier_set_progress );

  interp->AddCommand( "notifier-process-events",
                      "notifier-process-events"
                      "  Callback to let the algorithmic thread pause so that UI events can be processed.",
                      __FILE__, group, notifier_process_events );

}
