//-----------------------------------------------------------------------------
// Created on: 22 June 2018
//-----------------------------------------------------------------------------
// Copyright (c) 2018-present, Sergey Slyadnev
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
#include <asiTest_SuppressBlends.h>

// asiAlgo includes
#include <asiAlgo_RecognizeBlends.h>
#include <asiAlgo_SuppressBlendChain.h>

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::runTestScript(const int   funcID,
                                              const char* filename)
{
  // Get filename of script to execute.
  TCollection_AsciiString fullFilename = GetFilename(filename);

  // Execute test script.
  outcome res = evaluate(fullFilename, DescriptionFn(), funcID);

  // Set description variables.
  SetVarDescr("filename", fullFilename,       ID(), funcID);
  SetVarDescr("time",     res.elapsedTimeSec, ID(), funcID);

  // Return status.
  return res;
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::runTest(const int   funcID,
                                        const char* shortFilename,
                                        const int   seedFaceId)
{
  outcome res(DescriptionFn(), funcID);

  // Get common facilities.
  Handle(asiTest_CommonFacilities) cf = asiTest_CommonFacilities::Instance();

  // Prepare filename.
  std::string
    filename = asiAlgo_Utils::Str::Slashed( asiAlgo_Utils::Env::AsiTestData() )
             + shortFilename;

  // Read shape.
  TopoDS_Shape shape;
  if ( !asiAlgo_Utils::ReadBRep(filename.c_str(), shape) )
  {
    cf->Progress.SendLogMessage( LogErr(Normal) << "Cannot read file %1."
                                                << filename.c_str() );
    return res.failure();
  }

  // Perform recognition starting from the guess face.
  asiAlgo_RecognizeBlends recognizer(shape, cf->Progress);
  //
  if ( !recognizer.Perform(seedFaceId) )
  {
    cf->Progress.SendLogMessage(LogErr(Normal) << "Recognition failed.");
    return res.failure();
  }

  // Perform suppression.
  asiAlgo_SuppressBlendChain suppressor(recognizer.GetAAG(), cf->Progress);
  //
  if ( !suppressor.Perform(seedFaceId) )
  {
    cf->Progress.SendLogMessage(LogErr(Normal) << "Suppression failed.");
    return res.failure();
  }

  return res.success();
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend001(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_001.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend002(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_002.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend003(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_003.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend004(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_004.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend005(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_005.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend006(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_006.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend007(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_007.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend008(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_008.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend009(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_009.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend010(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_010.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend011(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_011.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend012(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_012.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend013(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_013.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend014(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_014.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend015(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_015.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend016(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_016.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend017(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_017.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend018(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_018.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend019(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_019.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend020(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_020.tcl");
}

//-----------------------------------------------------------------------------

//! In this test case, skipping frozen vertices at the
//! edge normalization stage allows to avoid inaccuracy.
outcome asiTest_SuppressBlends::testSuppressBlend021(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_021.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend022(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_022.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend023(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_023.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend024(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_024.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend025(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_025.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend026(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_026.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend027(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_027.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend028(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_028.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend029(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_029.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend030(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_030.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend031(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_031.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend032(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_032.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend033(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_033.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend034(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_034.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend035(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_035.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend036(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_036.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend037(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_037.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend038(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_038.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend039(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_039.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend040(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_040.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend041(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_041.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend042(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_042.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend043(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_043.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend044(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_044.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend045(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_045.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend046(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_046.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend047(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_047_metadata.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend048(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_048_metadata.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend049(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_049_metadata.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend050(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_050_metadata.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend051(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_051.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend052(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_052.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend053(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_053.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend054(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_054.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend055(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_055.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend056(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_056.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend057(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_057.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend058(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_058.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend059(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_059.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend060(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_060.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend061(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_061.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend062(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_062.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend063(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_063.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend064(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_064.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend065(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_065.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend066(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_066.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend067(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_067.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend068(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_068.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend069(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_069.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend070(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_070.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend071(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_071.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend072(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_072.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend073(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_073.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend074(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_074.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend075(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_075.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend076(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_076.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend077(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_077.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend078(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_078.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend079(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_079.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend080(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_080.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend081(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_081.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend082(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_082.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend083(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_083.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend084(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_084.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend085(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_085.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend086(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_086.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend087(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_087.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend088(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_088.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend089(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_089.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend090(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_090.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend091(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_091.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend092(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_092.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend093(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_093.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend094(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_094.tcl");
}

//-----------------------------------------------------------------------------

outcome asiTest_SuppressBlends::testSuppressBlend095(const int funcID, const bool)
{
  return runTestScript(funcID, "editing/kill-blend/kill-blend_095.tcl");
}
