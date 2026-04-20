//-----------------------------------------------------------------------------
// Created on: 19 June 2023
//-----------------------------------------------------------------------------
// Copyright (c) 2023-present, Sergey Slyadnev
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
//-----------------------------------------------------------------------------s

// Own include
#include <asiAsm_SceneTree.h>

// asiAlgo includes
#include <asiAlgo_JsonDict.h>
#include <asiAlgo_ShapeSerializer.h>
#include <asiAlgo_Utils.h>

// Standard includes
#include <algorithm>

#if defined USE_RAPIDJSON

// Rapidjson includes
#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>

#endif

// OpenCascade include
#include <BRepBuilderAPI_Transform.hxx>
#include <gp_Quaternion.hxx>

//-----------------------------------------------------------------------------

#if defined USE_RAPIDJSON

typedef rapidjson::Document::Array     t_jsonArray;
typedef rapidjson::Document::ValueType t_jsonValue;

#endif

//! Base scene tree object.
class asiAsm_SceneTree_Object : public Standard_Transient
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE( asiAsm_SceneTree_Object, Standard_Transient )

  public:

    //! Ctor.
    asiAsm_SceneTree_Object() : id(-1)
    {}

  public:

    int         id;
    std::string name;

  public:

    //! Checks if this scene tree's child is equal to the passed one.
    //! \param[in] other the item to test.
    //! \return true/false.
    bool IsEqual(const Handle(asiAsm_SceneTree_Object)& other) const
    {
      if ( this->id != other->id
        || this->name != other->name )
      {
        return false;
      }

      return isEqual( other );
    }

    //! Constructs the scene tree's child data structure from a JSON object.
    //! \param[in]  pJsonBlock the JSON object to construct the data structure from.
    //! \param[out] value      the outcome data structure.
    static void FromJSON(void*                                  pJsonBlock,
                         const Handle(asiAsm_SceneTree_Object)& value)
    {
#if defined USE_RAPIDJSON
      t_jsonValue*
        pJsonObj = reinterpret_cast< t_jsonValue* >( pJsonBlock );

      // Iterate members of the object.
      for ( t_jsonValue::MemberIterator mit = pJsonObj->MemberBegin();
            mit != pJsonObj->MemberEnd(); mit++ )
      {
        if ( mit->value.IsNull() )
        {
          continue;
        }

        std::string prop( mit->name.GetString() );

        // Id.
        if ( prop == asiPropName_SceneId )
        {
          value->id = mit->value.GetInt();
        }

        // Name.
        else if ( prop == asiPropName_SceneName )
        {
          value->name = mit->value.GetString();
        }

        // Handle other props.
        else
        {
          value->fromJSON( prop, &mit->value );
        }
      }
#endif
    }

  //! Converts the passed data structure to JSON (the passed `out` stream).
  //! \param[in]     value  the data structure to serialize.
  //! \param[in]     indent the pretty indentation shift.
  //! \param[in,out] out    the output JSON string stream.
  static void ToJSON(const Handle(asiAsm_SceneTree_Object)& value,
                     const int                              indent,
                     std::ostream&                          out)
  {
    std::string ws(indent, ' ');
    std::string nl = "\n" + ws;

    out        << nl << "\"" << asiPropName_SceneId   << "\"" << ": " << value->id;
    out << "," << nl << "\"" << asiPropName_SceneName << "\"" << ": " << "\"" << asiAlgo_Utils::Json::EscapeJson( value->name ) << "\"";

    // Dump delivered classes data.
    value->toJSON( indent, out );
  }

  protected:

    //! To handle properties of derived classes.
    virtual void fromJSON(const std::string&, void*)
    {}

    //! To dump properties of derived classes.
    virtual void toJSON(const int,
                        std::ostream&)
    {}

    //! To check equality of derived classes.
    virtual bool isEqual(const Handle(asiAsm_SceneTree_Object)&) const
    {
      return true;
    }

};

//-----------------------------------------------------------------------------

//! Base class for prototypes in the scene tree.
class asiAsm_SceneTree_Prototype : public asiAsm_SceneTree_Object
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE( asiAsm_SceneTree_Prototype, asiAsm_SceneTree_Object )

  public:

    //! Ctor.
    asiAsm_SceneTree_Prototype() : asiAsm_SceneTree_Object()
    {}

  public:

    std::string persistentId;
};

//-----------------------------------------------------------------------------

//! Provides properties of parts in assembly tree.
class asiAsm_SceneTree_Part : public asiAsm_SceneTree_Prototype
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE( asiAsm_SceneTree_Part, asiAsm_SceneTree_Prototype )

  public:

    //! Ctor.
    asiAsm_SceneTree_Part() : asiAsm_SceneTree_Prototype()
    {}

  public:

    std::string shape;

  protected:

    //! Fills this part data structure from a JSON object.
    //! \param[in] prop       the JSON property name.
    //! \param[in] pJsonBlock the JSON property value.
    virtual void fromJSON(const std::string& prop,
                          void*              pJsonBlock) override
    {
#if defined USE_RAPIDJSON
      t_jsonValue*
        pJsonObj = reinterpret_cast< t_jsonValue* >( pJsonBlock );

      // Persistent id.
      if ( prop == asiPropName_ScenePersistentId )
      {
        this->persistentId = pJsonObj->GetString();
      }

      // Shape
      else if ( prop == asiPropName_SceneShape )
      {
        this->shape = pJsonObj->GetString();
      }
#endif
    }

    //! Dumps this part data structure to JSON (the passed `out` stream).
    //! \param[in]     indent the pretty indentation shift.
    //! \param[in,out] out    the output JSON string stream.
    virtual void toJSON(const int     indent,
                        std::ostream& out) override
    {
      std::string ws(indent, ' ');
      std::string nl = "\n" + ws;

      out << "," << nl << "\"" << asiPropName_ScenePersistentId << "\"" << ": " << "\"" << this->persistentId << "\"";

      if ( !shape.empty() )
        out << "," << nl << "\"" << asiPropName_SceneShape << "\"" << ": " << "\"" << this->shape << "\"";
    }

    //! Checks is this part is equal to the passed one.
    //! \param[in] other the part to test.
    //! \return true/false.
    virtual bool isEqual(const Handle(asiAsm_SceneTree_Object)& other) const
    {
      Handle(asiAsm_SceneTree_Part)
        otherCasted = Handle(asiAsm_SceneTree_Part)::DownCast( other );

      return this->persistentId == otherCasted->persistentId;
    }
};

//-----------------------------------------------------------------------------

//! Provides properties of assemblies in assembly tree.
class asiAsm_SceneTree_Assembly : public asiAsm_SceneTree_Prototype
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE( asiAsm_SceneTree_Assembly, asiAsm_SceneTree_Prototype )

  public:

    //! Ctor.
    asiAsm_SceneTree_Assembly() : asiAsm_SceneTree_Prototype()
    {}

  public:

    std::vector<int> children;

  protected:

    //! Fills this assembly data structure from a JSON object.
    //! \param[in] prop       the JSON property name.
    //! \param[in] pJsonBlock the JSON property value.
    virtual void fromJSON(const std::string& prop,
                          void*              pJsonBlock) override
    {
#if defined USE_RAPIDJSON
      t_jsonValue*
        pJsonObj = reinterpret_cast< t_jsonValue* >( pJsonBlock );

      if ( prop == asiPropName_ScenePersistentId )
      {
        this->persistentId = pJsonObj->GetString();
      }

      // Children instances.
      else if ( prop == asiPropName_SceneChildInstances )
      {
        t_jsonArray arr = pJsonObj->GetArray();

        asiAlgo_Utils::Json::ReadVector( &arr, children );
      }
#endif
    }

    //! Dumps this assembly data structure to JSON (the passed `out` stream).
    //! \param[in]     indent the pretty indentation shift.
    //! \param[in,out] out    the output JSON string stream.
    virtual void toJSON(const int     indent,
                        std::ostream& out) override
    {
      std::string ws(indent, ' ');
      std::string nl = "\n" + ws;

      out << "," << nl << "\"" << asiPropName_ScenePersistentId << "\"" << ": " << "\"" << persistentId << "\"";
      out << "," << nl << "\"" << asiPropName_SceneChildInstances << "\"" << ": ";

      out << asiAlgo_Utils::Json::FromVector( children );
    }

    //! Checks is this assembly is equal to the passed one.
    //! \param[in] other the assembly to test.
    //! \return true/false.
    virtual bool isEqual(const Handle(asiAsm_SceneTree_Object)& other) const
    {
      Handle(asiAsm_SceneTree_Assembly)
        otherCasted = Handle(asiAsm_SceneTree_Assembly)::DownCast(other);

      if ( this->persistentId != otherCasted->persistentId )
      {
        return false;
      }

      if ( children.size() != otherCasted->children.size() )
      {
        return false;
      }

      for ( const auto i : children )
      {
        if ( std::find( children.begin(), children.end(), i ) == children.end() )
        {
          return false;
        }
      }

      return true;
    }
};

//-----------------------------------------------------------------------------

class asiAsm_SceneTree_Instance : public asiAsm_SceneTree_Object
{
  // OpenCascade RTTI
  DEFINE_STANDARD_RTTI_INLINE( asiAsm_SceneTree_Instance, asiAsm_SceneTree_Object )

  public:

    //! Ctor.
    asiAsm_SceneTree_Instance()
      : asiAsm_SceneTree_Object (),
        prototype               ( -1 ),
        angle                   ( 0. )
    {}

  public:

    int         prototype;
    std::string assemblyItemId;
    gp_XYZ      xyz;
    double      angle;
    gp_XYZ      translation;

  protected:

    //! Fills this instance data structure from a JSON object.
    //! \param[in] prop       the JSON property name.
    //! \param[in] pJsonBlock the JSON property value.
    virtual void fromJSON(const std::string& prop,
                          void*              pJsonBlock) override
    {
#if defined USE_RAPIDJSON
      t_jsonValue*
        pJsonObj = reinterpret_cast< t_jsonValue* >( pJsonBlock );

      // Prototype.
      if ( prop == asiPropName_ScenePrototype )
      {
        this->prototype = pJsonObj->GetInt();
      }
      // Id.
      else if (prop == asiPropName_SceneAssemblyItemId)
      {
        this->assemblyItemId = pJsonObj->GetString();
      }
      // Rotation
      else if (prop == asiPropName_SceneRotation)
      {
        t_jsonArray arr = pJsonObj->GetArray();

        this->xyz.ChangeCoord(1) = arr[0].GetDouble();
        this->xyz.ChangeCoord(2) = arr[1].GetDouble();
        this->xyz.ChangeCoord(3) = arr[2].GetDouble();
        this->angle              = arr[3].GetDouble();
      }
      // Translation
      else if (prop == asiPropName_SceneTranslation)
      {
        t_jsonArray arr = pJsonObj->GetArray();
        gp_XYZ coords;
        asiAlgo_Utils::Json::ReadCoords(&arr, coords);
        //
        if (coords.Modulus() > RealEpsilon())
          this->translation = coords;
      }
#endif
    }

    //! Dumps this assembly data structure to JSON (the passed `out` stream).
    //! \param[in]     indent the pretty indentation shift.
    //! \param[in,out] out    the output JSON string stream.
    virtual void toJSON(const int     indent,
                        std::ostream& out) override
    {
      std::string ws(indent, ' ');
      std::string nl = "\n" + ws;

      out << "," << nl << "\"" << asiPropName_ScenePrototype << "\"" << ": " << prototype;

      out << "," << nl << "\"" << asiPropName_SceneAssemblyItemId << "\"" << ": " << "\"" << assemblyItemId << "\"";

      out << "," << nl << "\"" << asiPropName_SceneRotation << "\"" << ": [ "
          << xyz.X() << ", "
          << xyz.Y() << ", "
          << xyz.Z() << ", "
          << angle   << " ]";

      out << "," << nl << "\"" << asiPropName_SceneTranslation << "\"" << ": [ "
          << translation.X() << ", "
          << translation.Y() << ", "
          << translation.Z() << " ]";

    }

    //! Checks is this instance is equal to the passed one.
    //! \param[in] other the instance to test.
    //! \return true/false.
    virtual bool isEqual(const Handle(asiAsm_SceneTree_Object)& other) const
    {
      Handle(asiAsm_SceneTree_Instance)
        otherCasted = Handle(asiAsm_SceneTree_Instance)::DownCast( other );

      if ( this->prototype != otherCasted->prototype )
        return false;

      if ( this->assemblyItemId != otherCasted->assemblyItemId )
        return false;

      return true;
    }
};

//-----------------------------------------------------------------------------

namespace
{
  template<typename T>
  void readChildren(void*                       pJsonBlock,
                    std::vector< Handle( T ) >& v)
  {
#if defined USE_RAPIDJSON
    t_jsonArray*
      jsonBlock = reinterpret_cast< t_jsonArray* >( pJsonBlock );

    for ( t_jsonValue::ValueIterator vit = jsonBlock->Begin();
          vit != jsonBlock->End(); vit++ )
    {
      Handle( T ) value = new T;

      t_jsonValue pJsonObj = vit->GetObject();

      asiAsm_SceneTree_Object::FromJSON( &pJsonObj, value );

      v.push_back( value );
    }
#endif
  }

  //---------------------------------------------------------------------------

  template<typename T>
  void dumpChildren(const int                         indent,
                    const std::vector< Handle( T ) >& v,
                    std::ostream&                     out)
  {
    std::string comma = "";
    std::string ws(indent, ' ');
    std::string nl = "\n" + ws;
    //
    for ( auto& value : v )
    {
      out << comma << nl << "{";

      asiAsm_SceneTree_Object::ToJSON( value, indent + 2, out );

      out << nl << "}";

      if ( comma.empty() )
        comma = ",";
    }
  }
}

//-----------------------------------------------------------------------------

asiAsm_SceneTree::asiAsm_SceneTree()
{}

//-----------------------------------------------------------------------------

bool asiAsm_SceneTree::Match(const asiAsm_SceneTree& R1,
                             const asiAsm_SceneTree& R2,
                             ActAPI_ProgressEntry    progress)
{
  // Check roots.
  auto resRoots = R1.GetRoots();
  auto refRoots = R2.GetRoots();

  if ( resRoots.size() != refRoots.size() )
  {
    progress.SendLogMessage( LogErr(Normal)  << "Wrong number of roots." );
    progress.SendLogMessage( LogInfo(Normal) << "Actual size of roots: %1. Referenced size of roots: %2"
                                             << static_cast< int >( resRoots.size() )
                                             << static_cast< int >( refRoots.size() ) );

    return false;
  }

  for ( const auto& resIter : resRoots )
  {
    if ( std::find( refRoots.begin(), refRoots.end(), resIter ) == refRoots.end() )
    {
      progress.SendLogMessage( LogErr(Normal)  << "Wrong index of root - %1." << resIter );

      return false;
    }
  }

  // Check assemblies.
  auto& resAssemblies = R1.GetAssemblies();
  auto& refAssemblies = R2.GetAssemblies();

  if ( resAssemblies.size() != refAssemblies.size() )
  {
    progress.SendLogMessage( LogErr(Normal)  << "Wrong number of assemblies." );
    progress.SendLogMessage( LogInfo(Normal) << "Actual size of assemblies: %1. Referenced size of assemblies: %2"
                                             << static_cast< int >( resAssemblies.size() )
                                             << static_cast< int >( refAssemblies.size() ) );

    return false;
  }

  for ( const auto& resIter : resAssemblies )
  {
    auto comparator = [ &resIter ] ( Handle( asiAsm_SceneTree_Assembly ) assembly )
    {
      return resIter->IsEqual( assembly );
    };

    if ( std::find_if( refAssemblies.begin(), refAssemblies.end(), comparator ) == refAssemblies.end() )
    {
      progress.SendLogMessage( LogErr(Normal)  << "Wrong assembly with id -  %1." << resIter->id );

      return false;
    }
  }

  // Check instances.
  auto& resInstances = R1.GetInstances();
  auto& refInstances = R2.GetInstances();

  if ( resInstances.size() != refInstances.size() )
  {
    progress.SendLogMessage( LogErr(Normal)  << "Wrong number of instances." );
    progress.SendLogMessage( LogInfo(Normal) << "Actual size of instances: %1. Referenced size of instances: %2"
                                             << static_cast< int >( resInstances.size() )
                                             << static_cast< int >( refInstances.size() ) );

    return false;
  }

  for ( const auto& resIter : resInstances )
  {
    auto comparator = [ &resIter ] ( Handle( asiAsm_SceneTree_Instance ) instance )
    {
      return resIter->IsEqual( instance );
    };

    if ( std::find_if( refInstances.begin(), refInstances.end(), comparator ) == refInstances.end() )
    {
      progress.SendLogMessage( LogErr(Normal)  << "Wrong instance with id -  %1." << resIter->id );

      return false;
    }
  }

  // Check parts.
  auto& resParts = R1.GetParts();
  auto& refParts = R2.GetParts();

  if ( resParts.size() != refParts.size() )
  {
    progress.SendLogMessage( LogErr(Normal)  << "Wrong number of parts." );
    progress.SendLogMessage( LogInfo(Normal) << "Actual size of parts: %1. Referenced size of parts: %2"
                                             << static_cast< int >( resParts.size() )
                                             << static_cast< int >( refParts.size() ) );

    return false;
  }

  for ( const auto& resIter : resParts )
  {
    auto comparator = [ &resIter ] ( Handle( asiAsm_SceneTree_Part ) part )
    {
      return resIter->IsEqual( part );
    };

    if ( std::find_if( refParts.begin(), refParts.end(), comparator ) == refParts.end() )
    {
      progress.SendLogMessage( LogErr(Normal)  << "Wrong part with id -  %1." << resIter->id );

      return false;
    }
  }

  return true;
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::cleanUpData()
{
  m_assemblies.clear();
  m_instances.clear();
  m_parts.clear();
  m_roots.clear();
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::getChildInfo(const Handle(asiAsm::xde::Doc)&        doc,
                                    const Handle(asiAsm::xde::Graph)&      graph,
                                    const Handle(asiAsm_SceneTree_Object)& child,
                                    const int                              childId,
                                    const std::string&                     path)
{
  // Get id.
  child->id = childId;

  // Get name.
  TCollection_ExtendedString extName;
  doc->GetObjectName( graph->GetPersistentId( childId ), extName );

  TCollection_AsciiString name( extName );
  child->name = name.ToCString();

  // Get persistent id.
  if ( child->DynamicType() == STANDARD_TYPE( asiAsm_SceneTree_Part ) )
  {
    Handle(asiAsm_SceneTree_Part)::DownCast( child )->persistentId =
      graph->GetPersistentId( childId ).ToCString();
  }
  else if ( child->DynamicType() == STANDARD_TYPE( asiAsm_SceneTree_Assembly ) )
  {
    Handle(asiAsm_SceneTree_Assembly)::DownCast( child )->persistentId =
      graph->GetPersistentId( childId ).ToCString();
  }
  else if ( child->DynamicType() == STANDARD_TYPE( asiAsm_SceneTree_Instance ) )
  {
    Handle(asiAsm_SceneTree_Instance)::DownCast( child )->assemblyItemId = path;
  }
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::Build(const Handle(asiAsm::xde::Doc)& doc,
                             const bool                      doDumpShapes)
{
  // Clean up previously saved data.
  this->cleanUpData();

  // Extract the new one.
  Handle(asiAsm::xde::Graph) graph = new asiAsm::xde::Graph( doc );

  const TColStd_PackedMapOfInteger& rootsFromGraph = graph->GetRoots();

  for ( TColStd_MapIteratorOfPackedMapOfInteger rit( rootsFromGraph ); rit.More(); rit.Next() )
  {
    const int rootId = rit.Key();

    m_roots.push_back( rootId );

    Handle(asiAsm_SceneTree_Object) child;

    populate( doc, graph, rootId, child, graph->GetPersistentId( rootId ).ToCString(), doDumpShapes);
  }
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::populate(const Handle(asiAsm::xde::Doc)&   doc,
                                const Handle(asiAsm::xde::Graph)& graph,
                                const int                         parentId,
                                Handle(asiAsm_SceneTree_Object)&  parent,
                                const std::string&                path,
                                const bool                        doDumpShapes)
{
  // Check parent. If it is a root, need to add it to the collection.
  // Otherwise, it has collected already being a child of another object.
  if ( graph->GetRoots().Contains( parentId ) )
  {
    asiAsm::xde::Graph::NodeType nodeType = graph->GetNodeType( parentId );

    auto name = graph->GetPersistentId( parentId ).ToCString();
    //
    if ( nodeType == asiAsm::xde::Graph::NodeType_Subassembly )
    {
      Handle(asiAsm_SceneTree_Assembly) assembly = new asiAsm_SceneTree_Assembly;

      getChildInfo( doc, graph, assembly, parentId, path + "/" + name );

      m_assemblies.push_back( assembly );

      parent = assembly;
    }
    //
    if ( ( nodeType == asiAsm::xde::Graph::NodeType_PartOccurrence ) ||
         ( nodeType == asiAsm::xde::Graph::NodeType_SubassemblyOccurrence ) )
    {
      Handle(asiAsm_SceneTree_Instance) instance = new asiAsm_SceneTree_Instance;

      getChildInfo( doc, graph, instance, parentId, path + "/" + name );

      m_instances.push_back( instance );

      parent = instance;
    }
    //
    if ( nodeType == asiAsm::xde::Graph::NodeType_Part )
    {
      Handle(asiAsm_SceneTree_Part) part = new asiAsm_SceneTree_Part;

      getChildInfo( doc, graph, part, parentId, path + "/" + name );

      m_parts.push_back( part );

      parent = part;
    }
  }
  //
  if ( graph->HasChildren( parentId ) )
  {
    const TColStd_PackedMapOfInteger& children = graph->GetChildren( parentId );

    // Check children and collect them.
    for ( TColStd_MapIteratorOfPackedMapOfInteger cit( children ); cit.More(); cit.Next() )
    {
      const int childId = cit.Key();
      //
      auto comparator = [ childId ] (const Handle( asiAsm_SceneTree_Object )& c)
      {
        return c->id == childId;
      };

      const asiAsm::xde::Graph::NodeType nodeType = graph->GetNodeType( childId );
      const auto                         name     = graph->GetPersistentId( childId ).ToCString();

      // Prototype records (Assembly, Part) are deduplicated by graph node id,
      // but the recursion into their children is performed unconditionally so
      // that every instance path is enumerated correctly even when a prototype
      // is referenced from multiple parent instances.
      if ( nodeType == asiAsm::xde::Graph::NodeType_Subassembly )
      {
        auto existing = std::find_if( m_assemblies.begin(), m_assemblies.end(), comparator );
        Handle(asiAsm_SceneTree_Assembly) assembly;
        //
        if ( existing == m_assemblies.end() )
        {
          assembly = new asiAsm_SceneTree_Assembly;
          getChildInfo( doc, graph, assembly, childId, path/* + "/" + name*/ );
          m_assemblies.push_back( assembly );
        }
        else
        {
          assembly = Handle(asiAsm_SceneTree_Assembly)::DownCast( *existing );
        }
        //
        populate( doc, graph, childId, assembly, path/* + "/" + name*/, doDumpShapes );
      }
      //
      else if ( ( nodeType == asiAsm::xde::Graph::NodeType_PartOccurrence ) ||
                ( nodeType == asiAsm::xde::Graph::NodeType_SubassemblyOccurrence ) )
      {
        // Occurrences have a unique graph node id per occurrence, so no dedup.
        Handle(asiAsm_SceneTree_Instance) instance = new asiAsm_SceneTree_Instance;

        getChildInfo( doc, graph, instance, childId, path + "/" + name );

        m_instances.push_back( instance );

        populate( doc, graph, childId, instance, path + "/" + name, doDumpShapes );
      }
      //
      else if ( nodeType == asiAsm::xde::Graph::NodeType_Part )
      {
        auto existing = std::find_if( m_parts.begin(), m_parts.end(), comparator );
        Handle(asiAsm_SceneTree_Part) part;
        //
        if ( existing == m_parts.end() )
        {
          part = new asiAsm_SceneTree_Part;
          getChildInfo( doc, graph, part, childId, path/* + "/" + name*/ );
          m_parts.push_back( part );
        }
        else
        {
          part = Handle(asiAsm_SceneTree_Part)::DownCast( *existing );
        }
        //
        populate( doc, graph, childId, part, path/* + "/" + name*/, doDumpShapes );
      }

      // If parent is an assembly, collect its child id (with dedup, since a
      // shared subassembly may be revisited under multiple parent instances
      // and its children list is a prototype-level record populated once).
      if ( parent->DynamicType() == STANDARD_TYPE( asiAsm_SceneTree_Assembly ) )
      {
        auto& childrenList = Handle(asiAsm_SceneTree_Assembly)::DownCast( parent )->children;
        //
        if ( std::find( childrenList.begin(), childrenList.end(), childId ) == childrenList.end() )
          childrenList.push_back( childId );
      }
      else if ( parent->DynamicType() == STANDARD_TYPE( asiAsm_SceneTree_Instance ) )
      {
        // If parent is an instance, collect its transformation info.
        Handle(asiAsm_SceneTree_Instance) instance = Handle(asiAsm_SceneTree_Instance)::DownCast( parent );

        instance->prototype = childId;

        asiAsm::xde::AssemblyItemId id( instance->assemblyItemId.c_str() );
        gp_Trsf trsf = doc->GetOwnLocation( id ).Transformation();

        gp_XYZ axis;
        double angle;
        trsf.GetRotation( axis, angle );

        instance->xyz = axis;
        instance->angle = angle;
        instance->translation = trsf.TranslationPart();
      }
    }
  }
  else if (doDumpShapes && parent->DynamicType() == STANDARD_TYPE(asiAsm_SceneTree_Part))
  {
    // If parent is a part, collect its boundary representation.
    Handle(asiAsm_SceneTree_Part) part = Handle(asiAsm_SceneTree_Part)::DownCast(parent);
    TopoDS_Shape shape = doc->GetShape(asiAsm::xde::PartId(part->persistentId.c_str()));
    asiAlgo_ShapeSerializer::Serialize(shape, part->shape);
  }
}

//-----------------------------------------------------------------------------

const std::vector< Handle(asiAsm_SceneTree_Assembly) >&
  asiAsm_SceneTree::GetAssemblies() const
{
  return m_assemblies;
}

//-----------------------------------------------------------------------------

const std::vector< Handle(asiAsm_SceneTree_Instance) >&
  asiAsm_SceneTree::GetInstances() const
{
  return m_instances;
}

//-----------------------------------------------------------------------------

const std::vector< Handle(asiAsm_SceneTree_Part) >&
  asiAsm_SceneTree::GetParts() const
{
  return m_parts;
}

//-----------------------------------------------------------------------------

const std::vector<int>& asiAsm_SceneTree::GetRoots() const
{
  return m_roots;
}

//-----------------------------------------------------------------------------

std::vector<Handle(asiAsm_SceneTree_Prototype)>
  asiAsm_SceneTree::GetPrototypes() const
{
  std::vector<Handle(asiAsm_SceneTree_Prototype)> prototypes;

  for ( const auto& part : m_parts )
    prototypes.push_back(part);

  for ( const auto& assm : m_assemblies )
    prototypes.push_back(assm);

  return prototypes;
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::FromJSON(std::ifstream&    in,
                                asiAsm_SceneTree& info)
{
#if defined USE_RAPIDJSON
  // Populate JSON document.
  rapidjson::Document doc;
  rapidjson::IStreamWrapper streamWrapper(in);
  doc.ParseStream(streamWrapper);

  t_jsonValue::MemberIterator it = doc.FindMember(asiPropName_SceneTree);
  if (it == doc.MemberEnd())
    return;

  asiAsm_SceneTree::FromJSON(&it->value, info);
#endif
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::FromJSON(void*             pJsonGenericObj,
                                asiAsm_SceneTree& info)
{
#if defined USE_RAPIDJSON
  t_jsonValue*
    pJsonObj = reinterpret_cast< t_jsonValue* >( pJsonGenericObj );

  // Iterate members of the object.
  for ( t_jsonValue::MemberIterator mit = pJsonObj->MemberBegin();
        mit != pJsonObj->MemberEnd(); mit++ )
  {
    if ( mit->value.IsNull() )
    {
      continue;
    }

    std::string prop( mit->name.GetString() );

    // Roots.
    if ( prop == asiPropName_SceneRoots )
    {
      t_jsonArray arr = mit->value.GetArray();

      asiAlgo_Utils::Json::ReadVector( &arr, info.m_roots );
    }

    // Prototypes.
    else if ( prop == asiPropName_ScenePrototypes )
    {
      asiAsm_SceneTree::FromJSON( &mit->value, info );
    }

    // Parts.
    else if ( prop == asiPropName_SceneParts )
    {
      t_jsonArray arr = mit->value.GetArray();

      readChildren< asiAsm_SceneTree_Part >( &arr, info.m_parts );
    }

    // Assemblies.
    else if ( prop == asiPropName_SceneAssemblies )
    {
      t_jsonArray arr = mit->value.GetArray();

      readChildren< asiAsm_SceneTree_Assembly >( &arr, info.m_assemblies );
    }

    // Instances.
    else if ( prop == asiPropName_SceneInstances )
    {
      t_jsonArray arr = mit->value.GetArray();

      readChildren< asiAsm_SceneTree_Instance >( &arr, info.m_instances );
    }
  }
#endif
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::ToJSON(const asiAsm_SceneTree& info,
                              const int               idnt,
                              const bool              self,
                              std::ostream&           out)
{
  int indent;
  //
  if ( self )
  {
    out << "{";
    indent = 2;
  }
  else
  {
    indent = idnt;
  }

  std::string ws(indent, ' ');
  std::string nl = "\n" + ws;

  out << nl << "\"" << asiPropName_SceneTree << "\"" << ": {";

  // Roots.
  out << nl << "  " << "\"" << asiPropName_SceneRoots << "\"" << ": ";

  out << asiAlgo_Utils::Json::FromVector( info.GetRoots() );

  // Prototypes.
  out << "," << nl << "  " << "\"" << asiPropName_ScenePrototypes << "\"" << ": {";

  {
    // Parts.
    out << nl << "    " << "\"" << asiPropName_SceneParts << "\"" << ": [";
    //
    dumpChildren< asiAsm_SceneTree_Part >( indent + 6, info.GetParts(), out );

    out << nl << "    ]"; // End parts.

    // Assemblies.
    out << "," << nl << "    " << "\"" << asiPropName_SceneAssemblies << "\"" << ": [";
    //
    dumpChildren< asiAsm_SceneTree_Assembly >( indent + 6, info.GetAssemblies(), out );

    out << nl << "    ]"; // End assemblies.
  }

  out << nl << "  }"; // End prototypes.

  // Instances.
  out << "," << nl << "  " << "\"" << asiPropName_SceneInstances << "\"" << ": [";

  dumpChildren< asiAsm_SceneTree_Instance >( indent + 4, info.GetInstances(), out );

  out << nl << "  ]"; // End instances.

  out << nl << "}"; // End scene tree.

  if ( self )
  {
    out << "\n}";
  }
}

//-----------------------------------------------------------------------------

void iterateInDepth(const std::vector<Handle(asiAsm_SceneTree_Object)>& allSceneObjects,
                    const Handle(asiAsm_SceneTree_Object)&              sceneObj,
                    gp_Trsf&                                            resultTrsf,
                    ActAPI_PlotterEntry                                 plotter)
{
  // in case of assemblies iterate all its children.
  if (sceneObj->DynamicType() == STANDARD_TYPE(asiAsm_SceneTree_Assembly))
  {
    Handle(asiAsm_SceneTree_Assembly) assemblyObj = Handle(asiAsm_SceneTree_Assembly)::DownCast(sceneObj);
    for (const int chId : assemblyObj->children)
    {
      auto comparator = [chId](const Handle(asiAsm_SceneTree_Object)& c)
      {
        return c->id == chId;
      };
      auto chIt = std::find_if( allSceneObjects.begin(), allSceneObjects.end(), comparator );
      gp_Trsf T = resultTrsf;
      iterateInDepth( allSceneObjects, *chIt, T, plotter );
    }
  }
  // in case of instance accumulate transformation and move to instance's reference (prototype)
  else if (sceneObj->DynamicType() == STANDARD_TYPE(asiAsm_SceneTree_Instance))
  {
    Handle(asiAsm_SceneTree_Instance) instanceObj = Handle(asiAsm_SceneTree_Instance)::DownCast(sceneObj);

    gp_Trsf T;
    T.SetRotation( gp_Quaternion( instanceObj->xyz, instanceObj->angle ) );
    T.SetTranslationPart( instanceObj->translation );
    resultTrsf.Multiply( T );

    int refId = instanceObj->prototype;
    auto comparator = [refId](const Handle(asiAsm_SceneTree_Object)& c)
    {
      return c->id == refId;
    };
    auto refIt = std::find_if( allSceneObjects.begin(), allSceneObjects.end(), comparator );

    iterateInDepth( allSceneObjects, *refIt, resultTrsf, plotter );
  }
  // in case of part apply the accumulated transformation and draw the shape
  else if ( sceneObj->DynamicType() == STANDARD_TYPE(asiAsm_SceneTree_Part) )
  {
    TopoDS_Shape shape;

    Handle(asiAsm_SceneTree_Part) partObj = Handle(asiAsm_SceneTree_Part)::DownCast( sceneObj );
    asiAlgo_ShapeSerializer::Deserialize( partObj->shape, shape );

    BRepBuilderAPI_Transform transformer( resultTrsf );
    transformer.Perform( shape );

    plotter.DRAW_SHAPE( transformer.Shape(), partObj->name.c_str() );
  }
}

//-----------------------------------------------------------------------------

void asiAsm_SceneTree::Display(ActAPI_PlotterEntry plotter)
{
  std::vector<Handle(asiAsm_SceneTree_Object)> sceneObjects;
  //
  std::copy(m_assemblies.begin(), m_assemblies.end(), back_inserter(sceneObjects));
  std::copy(m_instances.begin(),  m_instances.end(),  back_inserter(sceneObjects));
  std::copy(m_parts.begin(),      m_parts.end(),      back_inserter(sceneObjects));

  // iterate from top to bottom accumulating parent transformations for leaves
  for (const int& rootId : GetRoots())
  {
    auto comparator = [rootId](const Handle(asiAsm_SceneTree_Object)& c)
    {
      return c->id == rootId;
    };

    auto it = std::find_if(sceneObjects.begin(), sceneObjects.end(), comparator);
    Handle(asiAsm_SceneTree_Object) root = *it;

    // Iterate scene tree until parts, while iterating gather all parent's transformation
    // to apply them to parts and then draw the parts in the given plotter.
    gp_Trsf trsf;
    iterateInDepth(sceneObjects, root, trsf, plotter);
  }
}
