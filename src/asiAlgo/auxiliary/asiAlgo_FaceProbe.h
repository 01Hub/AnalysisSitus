//-----------------------------------------------------------------------------
// Created on: 25 April 2024
//-----------------------------------------------------------------------------
// Copyright (c) 2024-present, Sergey Slyadnev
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

#ifndef asiAlgo_FaceProbe_h
#define asiAlgo_FaceProbe_h

// asiAlgo includes
#include <asiAlgo.h>

// OpenCascade includes
#include <gp_Vec.hxx>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Point data probed at a face.
struct asiAlgo_FaceProbe
{
  int    fid; //!< Face topo index.
  float  s;   //!< Scalar.
  gp_Pnt P;   //!< Face point.
  gp_Vec N;   //!< Face normal at a point.

  asiAlgo_FaceProbe() : fid(-1), s(0.) {} //!< Default ctor.

  //! Checks if this data structure equals the passed `other` one.
  //! \param[in] other       the other data structure to compare with.
  //! \param[in] linToler    the linear tolerance (in model units).
  //! \param[in] angTolerDeg the angular tolerance (in degrees).
  //! \return true in the case of equality, false -- otherwise.
  asiAlgo_EXPORT bool
    IsEqual(const asiAlgo_FaceProbe& other,
            const double             linToler,
            const double             angTolerDeg) const;
};

#endif
