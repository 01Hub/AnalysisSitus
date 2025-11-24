//-----------------------------------------------------------------------------
// Created on: 14 November 2025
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

#ifndef asiAlgo_CollectSolids_h
#define asiAlgo_CollectSolids_h

// asiAlgo includes
#include "asiAlgo_Collections.h"
#include "asiAlgo_FeatureFaces.h"

// Active Data includes
#include <ActAPI_IAlgorithm.h>

class asiAlgo_AAG;

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Collects all solids from the passed partition.
class asiAlgo_CollectSolids : public ActAPI_IAlgorithm
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_CollectSolids, ActAPI_IAlgorithm)

public:

  //! Ctor.
  asiAlgo_EXPORT
    asiAlgo_CollectSolids(ActAPI_ProgressEntry progress = nullptr,
                          ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Collects solids.
  asiAlgo_EXPORT void
    operator()(const TopoDS_Shape&         partition,
               asiAlgo_IndexedMapOfTShape& solids) const;

private:

  //! Recursively propagates across manifold edges in the model to
  //! collect solid cells.
  asiAlgo_EXPORT void
    recurse(const int                                        seed,
            const Handle(asiAlgo_AAG)&                       aag,
            const asiAlgo_IndexedMapOfTShape&                nmFaces,
            const asiAlgo_IndexedMapOfTShape&                mFaces,
            const asiAlgo_IndexedDataMapOfTShapeListOfShape& EFs,
            asiAlgo_Feature&                                 processed) const;

};

#endif
