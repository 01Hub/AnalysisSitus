//-----------------------------------------------------------------------------
// Created on: 07 July 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Sergey Slyadnev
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

// cmdEngine includes
#include "cmdEngine.h"

// asiEngine includes
#include <asiEngine_Sketch.h>

// asiTcl includes
#include <asiTcl_PluginMacro.h>

//-----------------------------------------------------------------------------

int ENGINE_GcsMakeSketch(const Handle(asiTcl_Interp)& interp,
                         int                          argc,
                         const char**                 argv)
{
  std::string name;
  //
  if ( !interp->GetKeyValue(argc, argv, "name", name) )
  {
    name = "noname";
  }
  //
  interp->GetProgress().SendLogMessage(LogInfo(Normal) << "Initializing a new sketch named '%1'."
                                                       << name);

  // API for sketches.
  asiEngine_Sketch api( cmdEngine::model,
                        interp->GetProgress(),
                        interp->GetPlotter() );

  Handle(asiData_GcsSketchNode) sketchNode;

  // Modify Data Model
  cmdEngine::model->OpenCommand();
  {
    sketchNode = api.CreateSketch( name, gp::XOY() );

    cmdEngine::model->FuncExecuteAll();
  }
  cmdEngine::model->CommitCommand();

  // Update UI.
  if ( cmdEngine::cf && cmdEngine::cf->ViewerPart )
    cmdEngine::cf->ViewerPart->PrsMgr()->Actualize(sketchNode, true);
  //
  cmdEngine::cf->ObjectBrowser->Populate();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

void cmdEngine::Commands_Sketch(const Handle(asiTcl_Interp)&      interp,
                                const Handle(Standard_Transient)& cmdEngine_NotUsed(data))
{
  static const char* group = "cmdEngine";

  //-------------------------------------------------------------------------//
  interp->AddCommand("gcs-make-sketch",
    //
    "gcs-make-sketch [-name <name>]\n"
    "\t Creates a new sketch.",
    //
    __FILE__, group, ENGINE_GcsMakeSketch);
}
