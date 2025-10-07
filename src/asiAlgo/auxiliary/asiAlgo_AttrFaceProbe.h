//-----------------------------------------------------------------------------
// Created on: 06 October 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Julia Slyadneva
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

#pragma once

// asiAlgo includes
#include <asiAlgo_FeatureAttrFace.h>

//-----------------------------------------------------------------------------

//! \ingroup ASI_CORE
//!
//! Attribute for a probe point on a face.
class asiAlgo_AttrFaceProbe : public asiAlgo_FeatureAttrFace
{
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_AttrFaceProbe, asiAlgo_FeatureAttrFace)

public:

  //! Creates an attribute with the passed feature ID.
  //! \param[in] featureId 1-based feature ID.
  asiAlgo_AttrFaceProbe(const int featureId = 0) : asiAlgo_FeatureAttrFace(featureId)
  {}

  //! Creates an attribute with the passed probe point and feature ID.
  //! \param[in] pt        the probe point to store.
  //! \param[in] featureId the optional 1-based feature ID.
  asiAlgo_AttrFaceProbe(const gp_Pnt& pt,
                        const int     featureId = 0)
  : asiAlgo_FeatureAttrFace(featureId)
  {
    this->SetFaceProbe(pt);
  }

public:

  //! \return static GUID associated with this type of attribute.
  static const Standard_GUID& GUID()
  {
    static Standard_GUID guid("BDCE38F8-E91C-4EDF-A005-2A321C42EC50");
    return guid;
  }

  //! \return GUID associated with this type of attribute.
  virtual const Standard_GUID& GetGUID() const override
  {
    return GUID();
  }

  //! \return human-readable name of the attribute.
  virtual const char* GetName() const override
  {
    return "face probe";
  }

public:

  //! Sets a point to store.
  //! \param[in] pt the point to store.
  void SetFaceProbe(const gp_Pnt& pt)
  {
    m_pt = pt;
  }

  //! \return the probe point stored in the attribute.
  const gp_Pnt& GetFaceProbe() const
  {
    return m_pt;
  }

private:

  gp_Pnt m_pt;
};
