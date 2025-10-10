//-----------------------------------------------------------------------------
// Created on: 24 September 2025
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

// OS-dependent
#ifdef _WIN32
  #include <Windows.h>
  #include <WNT_Window.hxx>
  #include <WNT_WClass.hxx>
#else
  #include <Xw_Window.hxx>
  #include <X11/Xlib.h>
  #include <X11/Xutil.h>

  // Get rid of X11 macro conflicting with Eigen.
  #ifdef Success
    #undef Success
  #endif
#endif

// cmdTest includes
#include <cmdTest.h>

#include <cmdTest_Chronometer.h>

// asiEngine includes
#include <asiEngine_Model.h>

// asiTcl includes
#include <asiTcl_PluginMacro.h>

// asiUI includes
#include <asiUI_ProgressNotifier.h>

// asiAlgo includes
#include <asiAlgo_MeshGen.h>
#include <asiAlgo_MeshInfo.h>

// cmdEngine includes
#include <cmdEngine_IStream.h>

// STD includes
#include <chrono>
#include <ctime>
#include <iostream>
#include <stdlib.h>

// OCC includes
#include <AIS_ColoredShape.hxx>
#include <AIS_InteractiveContext.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Image_AlienPixMap.hxx>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <Message_PrinterOStream.hxx>
#include <OpenGl_Caps.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <OSD.hxx>
#include <OSD_Chronometer.hxx>
#include <OSD_Environment.hxx>
#include <OSD_Exception_CTRL_BREAK.hxx>
#include <OSD_MAllocHook.hxx>
#include <OSD_MemInfo.hxx>
#include <OSD_Parallel.hxx>
#include <OSD_PerfMeter.h>
#include <OSD_ThreadPool.hxx>
#include <Standard_Macro.hxx>
#include <Standard_SStream.hxx>
#include <Standard_Stream.hxx>
#include <Standard_Version.hxx>
#include <TCollection_AsciiString.hxx>
#include <V3d_DirectionalLight.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>

//-----------------------------------------------------------------------------

namespace
{

  Handle(Image_AlienPixMap)
    GeneratePixmap(const TopoDS_Shape&                shape,
                   const int                          width,
                   const int                          height,
                   const Quantity_Color&              shapeColor,
                   const Quantity_Color&              bgColor,
                   const Graphic3d_TypeOfShadingModel dm)
  {
    Handle(Aspect_DisplayConnection)
      displayConnection = new Aspect_DisplayConnection();

    // don't waste the time waiting for VSync when window is not displayed on the screen
    OpenGl_Caps caps;
    caps.buffersNoSwap = true;

    Handle(OpenGl_GraphicDriver)
      graphicDriver = new OpenGl_GraphicDriver(displayConnection, false);
    //
    graphicDriver->ChangeOptions() = caps;
    graphicDriver->InitContext();

    //* Viewer setup
    Handle(V3d_Viewer) viewer = new V3d_Viewer(graphicDriver);
    //
    viewer->SetDefaultBackgroundColor(bgColor);

    // Lightning
    Handle(V3d_DirectionalLight) lightDir =
      new V3d_DirectionalLight(gp_Dir(0., 0., -1.),
                               Quantity_NOC_WHITE,
                               true);
    //
    viewer->AddLight(lightDir);
    viewer->SetLightOn(lightDir);

    Handle(V3d_View)
      view = new V3d_View( viewer, viewer->DefaultTypeOfView() );
    //
    view->SetImmediateUpdate(false);

  #ifdef _WIN32
    /* Window - create a so called "virtual" WNT window that is a pure WNT window
       redefined to be never shown. */
    Handle(WNT_WClass) wClass = new WNT_WClass("GW3D_Class", (void*)DefWindowProcW,
                                               CS_VREDRAW | CS_HREDRAW, 0, 0,
                                               ::LoadCursor(NULL, IDC_ARROW));

    Handle(WNT_Window) win = new WNT_Window("",
                                            wClass,
                                            WS_POPUP,
                                            0, 0,
                                            width, height,
                                            Quantity_NOC_BLACK);

    win->SetVirtual(true);
    view->SetWindow(win);

  #else // Linux
    Handle(Xw_Window) win = new Xw_Window(graphicDriver->GetDisplayConnection(),
                                          "",
                                          0, 0,
                                          width, height);
                                          win->SetVirtual(true);
                                          view->SetWindow(win);
  #endif

    //* View setup
    view->SetWindow(win);
    view->SetComputedMode(false);
    view->SetProj(V3d_XposYnegZpos);
    view->AutoZFit();

    //* AIS context
    Handle(AIS_InteractiveContext) context = new AIS_InteractiveContext(viewer);
    context->SetDisplayMode(AIS_Shaded, false);
    context->DefaultDrawer()->SetFaceBoundaryDraw(true);

    // Render immediate structures into back buffer rather than front.
    view->View()->SetImmediateModeDrawToFront(false);

    //* Dump
    Handle(Image_AlienPixMap) pixmap = new Image_AlienPixMap;

    // Configure local "aspects"
    Handle(AIS_Shape) shapePrs = new AIS_ColoredShape(shape);
    //
    shapePrs->SetColor(shapeColor);
    shapePrs->Attributes()->ShadingAspect()->Aspect()->SetShadingModel(dm);

    Handle(Prs3d_LineAspect)
      lineAspect = new Prs3d_LineAspect(Quantity_Color(Quantity_NOC_BLACK), Aspect_TOL_SOLID, 1.0);
    //
    shapePrs->Attributes()->SetFaceBoundaryAspect(lineAspect);
    shapePrs->Attributes()->SetFreeBoundaryAspect(lineAspect);
    shapePrs->Attributes()->SetUnFreeBoundaryDraw(true);
    shapePrs->Attributes()->SetFreeBoundaryDraw(true);
 
    Graphic3d_MaterialAspect material = shapePrs->Attributes()->ShadingAspect()->Aspect()->FrontMaterial();

    shapePrs->Attributes()->ShadingAspect()->Aspect()->SetInteriorColor(shapeColor);
    shapePrs->Attributes()->ShadingAspect()->Aspect()->SetBackInteriorColor(Quantity_NOC_BLACK);
    shapePrs->Attributes()->ShadingAspect()->Aspect()->SetFrontMaterial(material);
    shapePrs->Attributes()->ShadingAspect()->Aspect()->SetBackMaterial(material);

    context->Display(shapePrs, false);
    view->FitAll(0.01, true);

    bool isOk = view->ToPixMap(*pixmap, width, height);

    return isOk ? pixmap : nullptr;
  }

  //-----------------------------------------------------------------------------

  bool GeneratePicture(const TopoDS_Shape&                shape,
                       const int                          width,
                       const int                          height,
                       const std::string&                 filename,
                       const Quantity_Color&              shapeColor,
                       const Quantity_Color&              bgColor,
                       const Graphic3d_TypeOfShadingModel dm)
  {
    Handle(Image_AlienPixMap)
      pixmap = GeneratePixmap(shape, width, height, shapeColor, bgColor, dm);

    if ( pixmap.IsNull() )
      return false;

    return pixmap->Save( filename.c_str() );
  }

  //-----------------------------------------------------------------------------

  Handle(asiAlgo_Logger) getLogger(const Handle(asiTcl_Interp)& interp)
  {
    Handle(asiAlgo_Logger) logger;

    const Handle(ActAPI_IProgressNotifier)& progressPtr = interp->GetProgress().Access();

    if ( progressPtr->IsKind( STANDARD_TYPE(asiUI_BatchNotifier) ) )
    {
      Handle(asiUI_BatchNotifier) notifier =
        Handle(asiUI_BatchNotifier)::DownCast( progressPtr );

      if ( !notifier.IsNull() )
      {
        logger = Handle(asiAlgo_Logger)::DownCast( notifier->GetLogger() );
      }
    }
    else if ( progressPtr->IsKind( STANDARD_TYPE(asiUI_ProgressNotifier) ) )
    {
      Handle(asiUI_ProgressNotifier) notifier =
        Handle(asiUI_ProgressNotifier)::DownCast( progressPtr );

      if ( !notifier.IsNull() )
      {
        logger = Handle(asiAlgo_Logger)::DownCast( notifier->AlgoLogger() );
      }
    }

    return logger;
  }
}

//-----------------------------------------------------------------------------

long long _seconds()
{
  auto now = std::chrono::system_clock::now();

  return std::chrono::duration_cast< std::chrono::seconds >( now.time_since_epoch() ).count();
}

//-----------------------------------------------------------------------------

std::string _format_time(long long          seconds_since_epoch,
                         const std::string& format_str)
{
  std::time_t raw_time = seconds_since_epoch;
  std::tm* time_info = std::localtime(&raw_time); // or std::gmtime for UTC

  std::ostringstream oss;

  oss << std::put_time( time_info, format_str.c_str() );

  return oss.str();
}

//-----------------------------------------------------------------------------

static int clock_seconds(const Handle(asiTcl_Interp)& interp,
                         int                          cmdTest_NotUsed( n ),
                         const char**                 cmdTest_NotUsed( a ))
{
  *interp << std::to_string( _seconds() );

  return 0;
}

//-----------------------------------------------------------------------------

static int clock_format(const Handle(asiTcl_Interp)& interp,
                        int                          n,
                        const char**                 a)
{
  std::string format_str = "%a %b %d/%m/%Y at %T";

  if ( n == 2 )
  {
    format_str = a[1];
  }

  *interp << _format_time( _seconds(), format_str );

  return 0;
}

//-----------------------------------------------------------------------------

static int source_tcl_commands(const Handle(asiTcl_Interp)& interp,
                               int                          cmdTest_NotUsed( n ),
                               const char**                 cmdTest_NotUsed( a ))
{
  std::string script = R"(
    foreach F { StandardCommands.tcl TestCommands.tcl } {
      if { [info exists ::env(ASI_TCL_SCRIPTS) ] && [file exists $env(ASI_TCL_SCRIPTS)/$F ] } {
        source "$env(ASI_TCL_SCRIPTS)/$F"
        dlog add notice "Tcl interpreter sourced '\$env(ASI_TCL_SCRIPTS)/$F'."
      } elseif { [file exists [pwd]/tcl/$F ] } {
        source "[pwd]/tcl/$F"
        dlog add notice "Tcl interpreter sourced '[pwd]/tcl/$F'."
      } else {
        dlog add error "Tcl interpreter failed to source '$F' ( attempts were '\$env(ASI_TCL_SCRIPTS)/$F' and '[pwd]/tcl/$F' )."
      }
    }
  )";

  int result = interp->Eval( script.c_str() );

  if ( result != TCL_OK )
  {
    interp->Eval( "dlog add error \"$errorInfo\"" );
  }

  return 0;
}

//-----------------------------------------------------------------------------

#ifdef _WIN32

#include <windows.h>
#include <winbase.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <limits>

#define RLIM_INFINITY   0x7fffffff

static clock_t CPU_CURRENT; // cpu time already used at last
                            // cpulimit call. (sec.) 
#else /* _WIN32 */

#include <sys/resource.h>
#include <signal.h>
#include <unistd.h>

#if defined (__hpux) || defined ( HPUX )
#define RLIM_INFINITY   0x7fffffff
#define	RLIMIT_CPU	0
#endif

#endif /* _WIN32 */

static clock_t CPU_LIMIT;   // Cpu_limit in Sec.
static OSD_Timer aTimer;

//=======================================================================
// chronom
//=======================================================================

Standard_Boolean Draw_Chrono = false;

//-----------------------------------------------------------------------------

static Standard_Integer dchronom(const Handle(asiTcl_Interp)& interp,
                                 int                          n,
                                 const char**                 a)
{
  if ((n == 1) || (*a[1] == '0') || (*a[1] == '1')) {
    if (n == 1)
      Draw_Chrono = !Draw_Chrono;
    else
      Draw_Chrono = (*a[1] == '1');

    if (Draw_Chrono) *interp << "Chronometers activated.\n";
    else             *interp << "Chronometers deactivated.\n";
  }
  else {
    Handle(asiTcl_Variable) D = interp->GetVar( a[1] );

    Handle(cmdTest_Chronometer) C;
    if ( !D.IsNull() )
    {
      C = Handle(cmdTest_Chronometer)::DownCast(D);
    }

    if ( C.IsNull() )
    {
      C = new cmdTest_Chronometer();
      interp->SetVar( a[1], C );
    }

    if (n <= 2) {
      C->Timer().Reset();
    }
    else {
      for (Standard_Integer anIter = 2; anIter < n; ++anIter)
      {
        TCollection_AsciiString anArg (a[anIter]);
        anArg.LowerCase();

        if (anArg == "reset")
        {
          C->Timer().Reset();
        }
        else if (anArg == "restart")
        {
          C->Timer().Restart();
        }
        else if (anArg == "start")
        {
          C->Timer().Start();
        }
        else if (anArg == "stop")
        {
          C->Timer().Stop();
        }
        else if (anArg == "show")
        {
          Standard_SStream ss;
          C->Timer().Show(ss);
          *interp << ss.str();
        }
        else if (anArg == "counter")
        {
          Standard_Real aSeconds,aCPUtime;
          Standard_Integer aMinutes, aHours;
          C->Timer().Show(aSeconds,aMinutes,aHours,aCPUtime);
          *interp << "COUNTER " << a[++anIter] << ": " << aCPUtime << "\n";
        }
        else
        {
          *interp << "Unknown argument '" << a[anIter] << "'!\n";
        }
      }
    }
  }
  return 0;
}

//=======================================================================
//function : cpulimit
//purpose  : 
//=======================================================================
#ifdef _WIN32
static unsigned int __stdcall CpuFunc (void * /*param*/)
{
  clock_t anElapCurrent;
  clock_t aCurrent;

  for(;;)
  {
    Sleep (5);
    Standard_Real anUserSeconds, aSystemSeconds;
    OSD_Chronometer::GetProcessCPU (anUserSeconds, aSystemSeconds);
    aCurrent = clock_t(anUserSeconds + aSystemSeconds);
    anElapCurrent = clock_t(aTimer.ElapsedTime());
    
    if (CPU_LIMIT > 0 && (aCurrent - CPU_CURRENT) >= CPU_LIMIT)
    {
      aTimer.Stop();
      if (IsDebuggerPresent())
      {
        std::cout << "Info: CPU limit (" << CPU_LIMIT << " sec) has been reached but ignored because of attached Debugger" << std::endl;
        return 0;
      }
      else
      {
        std::cout << "ERROR: Process killed by CPU limit (" << CPU_LIMIT << " sec)" << std::endl;
        ExitProcess (2);
      }
    }
    if (CPU_LIMIT > 0 && anElapCurrent >= CPU_LIMIT)
    {
      aTimer.Stop();
      if (IsDebuggerPresent())
      {
        std::cout << "Info: Elapsed limit (" << CPU_LIMIT << " sec) has been reached but ignored because of attached Debugger" << std::endl;
        return 0;
      }
      else
      {
        std::cout << "ERROR: Process killed by elapsed limit (" << CPU_LIMIT << " sec)" << std::endl;
        ExitProcess (2);
      }
    }
  }
}
#else
static void cpulimitSignalHandler (int)
{
  std::cout << "Process killed by CPU limit  (" << CPU_LIMIT << " sec)" << std::endl;
  exit(2);
}
static void *CpuFunc(void* /*threadarg*/)
{
  clock_t anElapCurrent;
  for(;;)
  {
    sleep (5);
    anElapCurrent = clock_t(aTimer.ElapsedTime());
    if (CPU_LIMIT >0 && (anElapCurrent) >= CPU_LIMIT) {
      std::cout << "Process killed by elapsed limit  (" << CPU_LIMIT << " sec)" << std::endl;
      exit(2);
    }
  }
  return NULL;
}
#endif

// Returns time in seconds defined by the argument string,
// multiplied by factor defined in environment variable
// CSF_CPULIMIT_FACTOR (if it exists, 1 otherwise)
static clock_t GetCpuLimit (const Standard_CString theParam)
{
  clock_t aValue = atoi (theParam);

  OSD_Environment aEnv("CSF_CPULIMIT_FACTOR");
  TCollection_AsciiString aEnvStr = aEnv.Value();
  if (!aEnvStr.IsEmpty())
  {
    aValue *= atoi (aEnvStr.ToCString());
  }
  return aValue;
}

//-----------------------------------------------------------------------------

static Standard_Integer cpulimit(const Handle(asiTcl_Interp)& interp,
                                 int                          n,
                                 const char**                 a)
{
  static int aFirst = 1;
#ifdef _WIN32
  // Windows specific code
  unsigned int __stdcall CpuFunc (void *);
  unsigned aThreadID;

  if (n <= 1){
    CPU_LIMIT = RLIM_INFINITY;
  } else {
    CPU_LIMIT = GetCpuLimit (a[1]);
    Standard_Real anUserSeconds, aSystemSeconds;
    OSD_Chronometer::GetProcessCPU (anUserSeconds, aSystemSeconds);
    CPU_CURRENT = clock_t(anUserSeconds + aSystemSeconds);
    aTimer.Reset();
    aTimer.Start();
    if (aFirst) // Launch the thread only at the 1st call.
    {
      aFirst = 0;
      _beginthreadex (NULL, 0, CpuFunc, NULL, 0, &aThreadID);
    }
  }

#else 
  // Unix & Linux
  rlimit rlp;
  rlp.rlim_max = RLIM_INFINITY;
  if (n <= 1)
    rlp.rlim_cur = RLIM_INFINITY;
  else
    rlp.rlim_cur = GetCpuLimit (a[1]);
  CPU_LIMIT = rlp.rlim_cur;

  int status;
  status=setrlimit(RLIMIT_CPU,&rlp);
  if (status !=0)
    di << "status cpulimit setrlimit : " << status << "\n";

  // set signal handler to print a message before death
  struct sigaction act, oact;
  memset (&act, 0, sizeof(act));
  act.sa_handler = cpulimitSignalHandler;
  sigaction (SIGXCPU, &act, &oact);

  // cpulimit for elapsed time
  aTimer.Reset();
  aTimer.Start();
  pthread_t cpulimitThread;
  if (aFirst) // Launch the thread only at the 1st call.
  {
    aFirst = 0;
    pthread_create(&cpulimitThread, NULL, CpuFunc, NULL);
  }
#endif
  *interp << "CPU and elapsed time limit set to " << (double)CPU_LIMIT << " seconds";
  return 0;
}

//-----------------------------------------------------------------------------

static int dperf (const Handle(asiTcl_Interp)& interp,
                  int                          n,
                  const char**                 a)
{
  // reset if argument is provided and it is not '0'
  int reset = (n > 1 ? a[1][0] != '0' && a[1][0] != '\0' : 0);
  char buffer[25600];
  perf_sprint_all_meters (buffer, 25600 - 1, reset);
  *interp << buffer;
  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer todo(const Handle(asiTcl_Interp)& interp,
                             int                          n,
                             const char**                 a)
{
  if ( n != 3 )
  {
    return 1;
  }

  std::string platform = a[1];
  std::string msg = a[2];

  interp->GetProgress().SendLogMessage( LogWarn(Normal) << "TODO %1: %2" << platform << msg );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer required(const Handle(asiTcl_Interp)& interp,
                                 int                          n,
                                 const char**                 a)
{
  if ( n != 3 )
  {
    return 1;
  }

  std::string platform = a[1];
  std::string msg = a[2];

  interp->GetProgress().SendLogMessage( LogNotice(Normal) << "REQUIRED %1: %2" << platform << msg );

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer dlog(const Handle(asiTcl_Interp)& interp,
                             int                          n,
                             const char**                 a)
{
  if (n != 2 && n != 3 && n != 4 )
  {
    Message::SendFail() << "Reset log: " << a[0] << " reset\n"
                        << "Get log content: " << a[0] << " get\n"
                        << "Add <msg> to log: " << a[0] << " add [ info | notice | warning | errror ] <msg>";
    return 1;
  }

  Handle(asiAlgo_Logger) logger = getLogger( interp );

  std::string type = a[1];

  std::transform( type.begin(), type.end(), type.begin(),
                  [](unsigned char c){ return std::tolower(c); } );

  if ( type == "reset" && n == 2 )
  {
    cmdTest::sstream.str("");

    if ( !logger.IsNull() )
    {
      logger->Clear();
    }
  }
  else if ( type == "get" && n == 2 )
  {
    *interp << cmdTest::sstream.str() << "\n";
  }
  else if ( type == "add" && n == 4 )
  {
    std::string arg = a[2];
    std::string msg = a[3];

    std::transform( arg.begin(), arg.end(), arg.begin(),
                   [](unsigned char c){ return std::tolower(c); } );

    if ( arg == "info" )
    {
      interp->GetProgress().SendLogMessage( LogInfo(Normal) << msg );
    }
    else if ( arg == "notice" )
    {
      interp->GetProgress().SendLogMessage( LogNotice(Normal) << msg );
    }
    else if ( arg == "warning" )
    {
      interp->GetProgress().SendLogMessage( LogWarn(Normal) << msg );
    }
    else if ( arg == "error" )
    {
      interp->GetProgress().SendLogMessage( LogErr(Normal) << msg );
    }
    else
    {
      Message::SendFail() << "Unrecognized option(s) of 'dlog add' command: " << arg;
      return 1;
    }
  }
  else
  {
    Message::SendFail() << "Unrecognized option(s): " << type;

    return 1;
  }

  return 0;
}

//-----------------------------------------------------------------------------

static Standard_Integer dbreak(const Handle(asiTcl_Interp)& interp,
                               int                          cmdTest_NotUsed( n ),
                               const char**                 cmdTest_NotUsed( a ))
{
  try {
    OSD::ControlBreak();
  }
  catch (OSD_Exception_CTRL_BREAK const&) {
    *interp << "User pressed Control-Break";
    return 1; // Tcl exception
  }

  return 0;
}


//==============================================================================
//function : dmeminfo
//purpose  :
//==============================================================================

static int dmeminfo (const Handle(asiTcl_Interp)& interp,
                     int                          n,
                     const char**                 a)
{
  if (n <= 1)
  {
    OSD_MemInfo aMemInfo;
    *interp << aMemInfo.ToString();
    return 0;
  }

  NCollection_Map<OSD_MemInfo::Counter> aCounters;
  for (Standard_Integer anIter = 1; anIter < n; ++anIter)
  {
    TCollection_AsciiString anArg (a[anIter]);
    anArg.LowerCase();
    if (anArg == "virt" || anArg == "v")
    {
      aCounters.Add (OSD_MemInfo::MemVirtual);
    }
    else if (anArg == "heap" || anArg == "h")
    {
      aCounters.Add (OSD_MemInfo::MemHeapUsage);
    }
    else if (anArg == "wset" || anArg == "w")
    {
      aCounters.Add (OSD_MemInfo::MemWorkingSet);
    }
    else if (anArg == "wsetpeak")
    {
      aCounters.Add (OSD_MemInfo::MemWorkingSetPeak);
    }
    else if (anArg == "swap")
    {
      aCounters.Add (OSD_MemInfo::MemSwapUsage);
    }
    else if (anArg == "swappeak")
    {
      aCounters.Add (OSD_MemInfo::MemSwapUsagePeak);
    }
    else if (anArg == "private")
    {
      aCounters.Add (OSD_MemInfo::MemPrivate);
    }
    else
    {
      std::cerr << "Unknown argument '" << a[anIter] << "'!\n";
    }
  }

  OSD_MemInfo aMemInfo (Standard_False);
  aMemInfo.SetActive (Standard_False);
  for (NCollection_Map<OSD_MemInfo::Counter>::Iterator aCountersIt (aCounters); aCountersIt.More(); aCountersIt.Next())
  {
    aMemInfo.SetActive (aCountersIt.Value(), Standard_True);
  }
  aMemInfo.Update();

  for (NCollection_Map<OSD_MemInfo::Counter>::Iterator aCountersIt (aCounters); aCountersIt.More(); aCountersIt.Next())
  {
    *interp << Standard_Real (aMemInfo.Value (aCountersIt.Value())) << " ";
  }
  *interp << "\n";
  return 0;
}

//-----------------------------------------------------------------------------

int vdump(const Handle(asiTcl_Interp)& interp,
          int                          n,
          const char**                 a)
{
  // Read the target filename.
  std::string filename;
  //
  if ( !interp->GetKeyValue( n, a, "filename", filename ) )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "Filename is not provided.");
    return TCL_ERROR;
  }

  // Read shape color.
  double shapeRgb[3] = { 150.0 / 255.0,
                         180.0 / 255.0,
                           0.0 / 255.0 };
  int k = -1;
  //
  if ( interp->HasKeyword( n, a, "color", k ) )
  {
    shapeRgb[0] = atof( a[++k] );
    shapeRgb[1] = atof( a[++k] );
    shapeRgb[2] = atof( a[++k] );
  }

  // Read image size. The default is 1024x1024 to work on limited devices and
  // avoid tiling:
  /*
    TKOpenGl | Type: Portability | ID: 0 | Severity: High | Message:
    OpenGL driver is too old! Context info:
      Vendor:   Microsoft Corporation
      Renderer: GDI Generic
      Version:  1.1.0
    Fallback using deprecated fixed-function pipeline.
    Visualization might work incorrectly.
    Consider upgrading the graphics driver.
    Info, tiling image dump is used, image size (1200x1200) exceeds hardware limits (1024x1024)
    Warning, on screen buffer is used for image dump - content might be invalid
  */
  double h = 1024.;
  double w = 1024.;
  //
  k = -1;
  if ( interp->HasKeyword( n, a, "height", k ) )
  {
    h = atof( a[++k] );
  }

  k = -1;
  if ( interp->HasKeyword( n, a, "width", k ) )
  {
    w = atof( a[++k] );
  }

  // Read background color.
  double bgRgb[3] = { 0., 0., 0. }; // black is the default
  k = -1;
  //
  if ( interp->HasKeyword( n, a, "bgcolor", k) )
  {
    bgRgb[0] = atof( a[++k] );
    bgRgb[1] = atof( a[++k] );
    bgRgb[2] = atof( a[++k] );
  }

  // Get shape to make picture of.
  Handle(asiEngine_Model)
    M = Handle(asiEngine_Model)::DownCast( interp->GetModel() );

  if ( M.IsNull() )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "Model is NULL.");
    return TCL_ERROR;
  }

  TopoDS_Shape partShape = M->GetPartNode()->GetShape();

  if ( partShape.IsNull() )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "Shape is NULL.");
    return TCL_ERROR;
  }

  OSD_Path filepath( filename.c_str() );

  if ( filepath.Extension() == ".glb" || filepath.Extension() == ".gltf" )
  {
    // Check if the shape should be meshed beforehand.
    asiAlgo_MeshInfo meshInfo = asiAlgo_MeshInfo::Extract( partShape );

    if ( !meshInfo.nFacets )
    {
      const double linDefl = asiAlgo_MeshGen::AutoSelectLinearDeflection( partShape );
      const double angDefl = asiAlgo_MeshGen::AutoSelectAngularDeflection( partShape );

      if ( !asiAlgo_MeshGen::DoNative( partShape,
                                       linDefl,
                                       angDefl,
                                       meshInfo ) )
      {
        interp->Eval( "dlog add error \"Failed to generate mesh for the glTF export.\"" );

        return TCL_ERROR;
      }
    }

    std::string script = "save-gltf -filename ";
    script += filename;

    int result = interp->Eval( script.c_str() );

    if ( result != TCL_OK )
    {
      interp->Eval( "dlog add error \"$errorInfo\"" );

      return TCL_ERROR;
    }
  }
  else
  {
    ::GeneratePicture( partShape,
                       w,
                       h,
                       filename,
                       Quantity_Color(shapeRgb[0], shapeRgb[1], shapeRgb[2],
                                      Quantity_TOC_RGB),
                       Quantity_Color(bgRgb[0], bgRgb[1], bgRgb[2],
                                      Quantity_TOC_RGB),
                       Graphic3d_TypeOfShadingModel_DEFAULT );
  }

  return TCL_OK;
}

//-----------------------------------------------------------------------------

void cmdTest::Commands_Utils(const Handle(asiTcl_Interp)&      interp,
                             const Handle(Standard_Transient)& cmdTest_NotUsed(data))
{
  static const char* group = "cmdTest";

  static Standard_Boolean Done = Standard_False;
  if (Done) return;
  Done = Standard_True;

  std::ios::sync_with_stdio();

  interp->AddCommand( "clock_seconds",
                      "clock_seconds",
                      __FILE__, group, clock_seconds );

  interp->AddCommand( "clock_format",
                      "clock_format [format]",
                      __FILE__, group, clock_format );

  interp->AddCommand( "cpulimit",
                      "cpulimit [nbseconds], no args remove limits",
                      __FILE__, group, cpulimit );

  interp->AddCommand("dchrono",
                      "вchrono [name action [action...]] \n  Operates named timer.\n"
                      "  Supported actions: reset, start, stop, restart, show, counter [text].\n"
                      "  Without arguments enables / disables global timer for all commands.",
                     __FILE__, group, dchronom );

  interp->AddCommand( "dperf",
                      "dperf [reset] -- show performance counters, reset if argument is provided",
                      __FILE__, group, dperf );

  interp->AddCommand( "dlog",
                      "manage logging of commands and output; run without args to get help",
                      __FILE__, group, dlog );

  interp->AddCommand( "dbreak",
                      "raises Tcl exception if user has pressed Control-Break key",
                      __FILE__, group, dbreak );

  interp->AddCommand( "meminfo",
                      "meminfo [virt|v] [heap|h] [wset|w] [wsetpeak] [swap] [swappeak] [private]"
                      " : memory counters for this process",
                      __FILE__, group, dmeminfo );

  interp->AddCommand( "source_tcl_commands",
                      "Sources files StandardCommands.tcl and TestCommands.tcl from 'ASI_TCL_SCRIPTS' directory to the Tcl Interpreter",
                      __FILE__, group, source_tcl_commands );

  interp->AddCommand( "vdump",
                      "vdump -filename <filename> [-color 255 255 255] [-bgcolor 255 255 255] [-width 600] [-height 600]",
                      __FILE__, group, vdump );

  interp->AddCommand( "todo",
                      "todo [?]<all|windows|linux> <msg>"
                      "Use '?' symbol for unstable errors",
                      __FILE__, group, todo );

  interp->AddCommand( "required",
                      "required <all|windows|linux > <msg>",
                      __FILE__, group, required );

  interp->Eval( "source_tcl_commands" );

  Handle(asiAlgo_Logger) logger = getLogger( interp );

  logger->AppendStream( &cmdTest::sstream );
}
