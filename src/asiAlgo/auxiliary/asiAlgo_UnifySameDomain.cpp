// Created on: 2012-06-09
// Created by: jgv@ROLEX
// Copyright (c) 2012-2014 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

// Own include
#include <asiAlgo_UnifySameDomain.h>

// OpenCascade includes
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepLib.hxx>
#include <BRepLib_MakeEdge.hxx>
#include <BRepLib_MakeFace.hxx>
#include <BRepTopAdaptor_TopolTool.hxx>
#include <GC_MakeCircle.hxx>
#include <Geom2d_Line.hxx>
#include <GCE2d_MakeLine.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom2dConvert.hxx>
#include <Geom2dConvert_CompCurveToBSplineCurve.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_ElementarySurface.hxx>
#include <Geom_Line.hxx>
#include <Geom_OffsetSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_Surface.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <Geom_SweptSurface.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomConvert.hxx>
#include <GeomConvert_CompCurveToBSplineCurve.hxx>
#include <GeomLib_IsPlanarSurface.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Dir.hxx>
#include <gp_Lin.hxx>
#include <IntPatch_ImpImpIntersection.hxx>
#include <ShapeAnalysis_Edge.hxx>
#include <ShapeAnalysis_WireOrder.hxx>
#include <ShapeBuild_Edge.hxx>
#include <ShapeBuild_ReShape.hxx>
#include <ShapeFix_Edge.hxx>
#include <ShapeFix_Face.hxx>
#include <ShapeFix_Shell.hxx>
#include <ShapeFix_Wire.hxx>
#include <Standard_Type.hxx>
#include <TColGeom2d_Array1OfBSplineCurve.hxx>
#include <TColGeom2d_HArray1OfBSplineCurve.hxx>
#include <TColGeom2d_SequenceOfBoundedCurve.hxx>
#include <TColGeom2d_SequenceOfCurve.hxx>
#include <TColGeom_Array1OfBSplineCurve.hxx>
#include <TColGeom_HArray1OfBSplineCurve.hxx>
#include <TColGeom_SequenceOfSurface.hxx>
#include <TColStd_Array1OfReal.hxx>
#include <TColStd_MapOfInteger.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopTools_ListIteratorOfListOfShape.hxx>
#include <TopTools_MapOfShape.hxx>
#include <TopTools_SequenceOfShape.hxx>
#include <gp_Circ.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Curve2d.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <gp_Vec2d.hxx>
#include <Extrema_ExtPS.hxx>
#include <BRepTools.hxx>
#include <BRepTopAdaptor_FClass2d.hxx>

#include <BRepBuilderAPI_MakeEdge.hxx>

// asiAlgo includes
#include <asiAlgo_CheckValidity.h>

#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

IMPLEMENT_STANDARD_RTTIEXT(asiAlgo_UnifySameDomain,Standard_Transient)

struct SubSequenceOfEdges
{
  TopTools_SequenceOfShape SeqsEdges;
  TopoDS_Edge UnionEdges;
};

static Standard_Real TrueValueOfOffset(const Standard_Real theValue,
                                       const Standard_Real thePeriod)
{
  if (theValue > 0.)
    return thePeriod;

  return (-thePeriod);
}

//=======================================================================
//function : UpdateBoundaries
//purpose  : auxilary
//=======================================================================
static void UpdateBoundaries(const Handle(Geom2d_Curve)& thePCurve,
                             const Standard_Real         theFirst,
                             const Standard_Real         theLast,
                             Standard_Real& theUfirst,
                             Standard_Real& theUlast)
{
  if ( thePCurve.IsNull() )
    return;

  const Standard_Integer NbSamples = 4;
  Standard_Real Delta = (theLast - theFirst)/NbSamples;

  for (Standard_Integer i = 0; i <= NbSamples; i++)
  {
    Standard_Real aParam = theFirst + i*Delta;
    gp_Pnt2d aPoint = thePCurve->Value(aParam);
    if (aPoint.X() < theUfirst)
      theUfirst = aPoint.X();
    if (aPoint.X() > theUlast)
      theUlast  = aPoint.X();
  }
}

static void RemoveEdgeFromMap(const TopoDS_Edge& theEdge,
                              TopTools_IndexedDataMapOfShapeListOfShape& theVEmap)
{
  TopoDS_Vertex VV [2];
  TopExp::Vertices(theEdge, VV[0], VV[1]);
  for (Standard_Integer i = 0; i < 2; i++)
  {
    TopTools_ListOfShape& Elist = theVEmap.ChangeFromKey(VV[i]);
    TopTools_ListIteratorOfListOfShape itl(Elist);
    while (itl.More())
    {
      const TopoDS_Shape& anEdge = itl.Value();
      if (anEdge.IsSame(theEdge))
        Elist.Remove(itl);
      else
        itl.Next();
    }
  }
}

static Standard_Real ComputeMinEdgeSize(const TopTools_SequenceOfShape& theEdges,
                                        const TopoDS_Face&              theRefFace,
                                        TopTools_MapOfShape&            theEdgesMap,
  bool isDraw)
{
  Standard_Real MinSize = RealLast();
  
  for (Standard_Integer ind = 1; ind <= theEdges.Length(); ind++)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(theEdges(ind));
    theEdgesMap.Add(anEdge);
    TopoDS_Vertex V1, V2;
    TopExp::Vertices(anEdge, V1, V2);

    Standard_Real pf,pl;
    const Handle(Geom2d_Curve) PC = BRep_Tool::CurveOnSurface(anEdge,theRefFace,pf,pl);
    //
    if ( PC.IsNull() )
      return false;

    BRepAdaptor_Curve2d BAcurve2d(anEdge, theRefFace);
    gp_Pnt2d FirstP2d = BAcurve2d.Value(BAcurve2d.FirstParameter());
    gp_Pnt2d LastP2d  = BAcurve2d.Value(BAcurve2d.LastParameter());
    Standard_Real aSqDist;
    if (V1.IsSame(V2) &&
        !BRep_Tool::Degenerated(anEdge))
    {
      gp_Pnt2d MidP2d = BAcurve2d.Value((BAcurve2d.FirstParameter()+BAcurve2d.LastParameter())/2);
      aSqDist = FirstP2d.SquareDistance(MidP2d);
    }
    else
      aSqDist = FirstP2d.SquareDistance(LastP2d);
    if (aSqDist < MinSize)
      MinSize = aSqDist;
  }
  MinSize = Sqrt(MinSize);
  std::cout << std::fixed << std::setprecision(8) << "ComputeMinEdgeSize::MinSize = " << std::to_string(MinSize) << std::endl;
  return MinSize;
}

static void FindFaceWithMaxUbound(const TopTools_SequenceOfShape& theFaces,
                                  const TopoDS_Face&              theRefFace,
                                  const TopTools_MapOfShape&      theEdgesMap,
                                  Standard_Real&                  theUmax,
                                  Standard_Integer&               theIndFaceMax)
{
  theUmax = RealFirst();
  theIndFaceMax = 0;
  for (Standard_Integer ii = 1; ii <= theFaces.Length(); ii++)
  {
    const TopoDS_Face& face_ii = TopoDS::Face(theFaces(ii));
    Standard_Real Ufirst = RealLast(), Ulast = RealFirst();
    TopExp_Explorer Explo(face_ii, TopAbs_EDGE);
    for (; Explo.More(); Explo.Next())
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(Explo.Current());
      if (!theEdgesMap.Contains(anEdge))
        continue;
      Standard_Real fpar, lpar;
      Handle(Geom2d_Curve) aPCurve = BRep_Tool::CurveOnSurface(anEdge, theRefFace, fpar, lpar);
      UpdateBoundaries(aPCurve, fpar, lpar, Ufirst, Ulast);
    }
    if (Ulast > theUmax)
    {
      theUmax = Ulast;
      theIndFaceMax = ii;
    }
  }
}

static void RelocatePCurvesToNewUorigin(const TopTools_SequenceOfShape& theEdges,
                                        const TopoDS_Shape&             theFirstFace,
                                        const TopoDS_Face&              theRefFace,
                                        const Standard_Real             theCoordTol,
                                        const Standard_Real             theUperiod,
                                        TopTools_IndexedDataMapOfShapeListOfShape& theVEmap,
                                        NCollection_DataMap<TopoDS_Shape, Handle(Geom2d_Curve)>& theEdgeNewPCurve,
                                        TopTools_MapOfShape&      theUsedEdges,
  bool isDraw)
{
  TopTools_MapOfShape EdgesOfFirstFace;
  TopExp::MapShapes(theFirstFace, EdgesOfFirstFace);
  
  for (;;) //walk by contours
  {
    //try to find the start edge that:
    //1. belongs to outer edges of first face;
    //2. has minimum U-coord of its start point
    TopoDS_Edge StartEdge;
    TopAbs_Orientation anOr = TopAbs_FORWARD;
    Standard_Real anUmin = RealLast();
    for (Standard_Integer ii = 1; ii <= theEdges.Length(); ii++)
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(theEdges(ii));
      if (theUsedEdges.Contains(anEdge))
        continue;
      if (EdgesOfFirstFace.Contains(anEdge))
      {
        if (StartEdge.IsNull())
        {
          StartEdge = anEdge;
          BRepAdaptor_Curve2d StartBAcurve(StartEdge, theRefFace);
          Standard_Real aFirstParam, aLastParam;
          if (StartEdge.Orientation() == TopAbs_FORWARD)
          {
            aFirstParam = StartBAcurve.FirstParameter();
            aLastParam  = StartBAcurve.LastParameter();
          }
          else
          {
            aFirstParam = StartBAcurve.LastParameter();
            aLastParam  = StartBAcurve.FirstParameter();
          }
          gp_Pnt2d aFirstPoint = StartBAcurve.Value(aFirstParam);
          gp_Pnt2d aLastPoint  = StartBAcurve.Value(aLastParam);
          if (aFirstPoint.X() < aLastPoint.X())
          {
            anUmin = aFirstPoint.X();
            anOr = TopAbs_FORWARD;
          }
          else
          {
            anUmin = aLastPoint.X();
            anOr = TopAbs_REVERSED;
          }
        }
        else
        {
          BRepAdaptor_Curve2d aBAcurve(anEdge, theRefFace);
          Standard_Real aFirstParam, aLastParam;
          if (anEdge.Orientation() == TopAbs_FORWARD)
          {
            aFirstParam = aBAcurve.FirstParameter();
            aLastParam  = aBAcurve.LastParameter();
          }
          else
          {
            aFirstParam = aBAcurve.LastParameter();
            aLastParam  = aBAcurve.FirstParameter();
          }
          gp_Pnt2d aFirstPoint = aBAcurve.Value(aFirstParam);
          gp_Pnt2d aLastPoint  = aBAcurve.Value(aLastParam);
          if (aFirstPoint.X() < anUmin)
          {
            StartEdge = anEdge;
            anUmin = aFirstPoint.X();
            anOr = TopAbs_FORWARD;
          }
          if (aLastPoint.X() < anUmin)
          {
            StartEdge = anEdge;
            anUmin = aLastPoint.X();
            anOr = TopAbs_REVERSED;
          }
        }
      } //if (EdgesOfFirstFace.Contains(anEdge))
    } //for (Standard_Integer ii = 1; ii <= edges.Length(); ii++)
    
    if (StartEdge.IsNull()) //all contours are passed
      break;

    if (isDraw)
    {
      //BRepTools::Write(StartEdge, "/smru/data/sheet-metal/avn/RelocatePCurvesToNewUorigin_StartEdge.brep");
      //BRepTools::Write(StartEdge, "C:/Users/Admin/Documents/work/model/cnc/local/RelocatePCurvesToNewUorigin_StartEdge.brep");
      //ShapeAnalysis_Edge edgeAnalysis;
      //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(StartEdge);
      //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(StartEdge);
      //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
      //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
      //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::StartEdge_FirstVertex_Tolerance = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
      //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::StartEdge_LastVertex_Tolerance = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
      //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::StartEdge_Tolerance = " << std::to_string(BRep_Tool::Tolerance(StartEdge)) << std::endl;
      //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::StartEdge_FirstVertex = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
      //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::StartEdge_LastVertex = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
    }
    
    TopoDS_Vertex StartVertex = (anOr == TopAbs_FORWARD)?
      TopExp::FirstVertex(StartEdge, Standard_True) : TopExp::LastVertex(StartEdge, Standard_True);
    TopoDS_Edge CurEdge = StartEdge;
    Standard_Real fpar, lpar;
    Handle(Geom2d_Curve) CurPCurve = BRep_Tool::CurveOnSurface(CurEdge, theRefFace, fpar, lpar);
    CurPCurve = new Geom2d_TrimmedCurve(CurPCurve, fpar, lpar);
    theEdgeNewPCurve.Bind(CurEdge, CurPCurve);
    if (CurEdge.Orientation() == TopAbs_REVERSED)
    { Standard_Real tmp = fpar; fpar = lpar; lpar = tmp; }
    //Standard_Real StartParam = (anOr == TopAbs_FORWARD)? fpar : lpar;
    Standard_Real CurParam = (anOr == TopAbs_FORWARD)? lpar : fpar;
    //gp_Pnt2d StartPoint = CurPCurve->Value(StartParam);
    gp_Pnt2d CurPoint = CurPCurve->Value(CurParam);
    int index = 0;
    for (;;) //collect pcurves of a contour
    {
      index++;
      if (isDraw)
      {
        //std::string name = "/smru/data/sheet-metal/avn/RelocatePCurvesToNewUorigin_CurEdge";
        ////std::string name = "C:/Users/Admin/Documents/work/model/cnc/local/RelocatePCurvesToNewUorigin_CurEdge";
        //name += std::to_string(index) + ".brep";
        ////BRepTools::Write(CurEdge, name.c_str());
        //ShapeAnalysis_Edge edgeAnalysis;
        //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(CurEdge);
        //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(CurEdge);
        //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
        //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
        ////std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::CurEdge_Tolerance = " << std::to_string(BRep_Tool::Tolerance(CurEdge)) << std::endl;
        ////std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::CurEdge_FirstVertex_Tolerance = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
        ////std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::CurEdge_LastVertex_Tolerance = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::CurEdge_FirstVertex = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "RelocatePCurvesToNewUorigin::CurEdge_LastVertex = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
      }

      RemoveEdgeFromMap(CurEdge, theVEmap);
      theUsedEdges.Add(CurEdge);
      TopoDS_Vertex CurVertex = (anOr == TopAbs_FORWARD)?
        TopExp::LastVertex(CurEdge, Standard_True) : TopExp::FirstVertex(CurEdge, Standard_True);
      
      const TopTools_ListOfShape& Elist = theVEmap.FindFromKey(CurVertex);
      if (Elist.IsEmpty())
        break; //end of contour in 3d
      
      TopTools_ListIteratorOfListOfShape itl(Elist);
      bool isOk = false;
      for (; itl.More(); itl.Next())
      {
        const TopoDS_Edge& anEdge = TopoDS::Edge(itl.Value());
        if (anEdge.IsSame(CurEdge))
          continue;
        TopoDS_Vertex aFirstVertex = (anOr == TopAbs_FORWARD)?
          TopExp::FirstVertex(anEdge, Standard_True) : TopExp::LastVertex(anEdge, Standard_True);
        if (!aFirstVertex.IsSame(CurVertex)) //may be if CurVertex is deg.vertex
          continue;
        
        Handle(Geom2d_Curve) aPCurve = BRep_Tool::CurveOnSurface(anEdge, theRefFace, fpar, lpar);
        //
        if ( aPCurve.IsNull() )
          return;

        aPCurve = new Geom2d_TrimmedCurve(aPCurve, fpar, lpar);
        if (anEdge.Orientation() == TopAbs_REVERSED)
        { Standard_Real tmp = fpar; fpar = lpar; lpar = tmp; }
        Standard_Real aParam = (anOr == TopAbs_FORWARD)? fpar : lpar;
        gp_Pnt2d aPoint = aPCurve->Value(aParam);
        Standard_Real anOffset = CurPoint.X() - aPoint.X();
        if (!(Abs(anOffset) < theCoordTol ||
              Abs(Abs(anOffset) - theUperiod) < theCoordTol))
          continue; //may be if CurVertex is deg.vertex
        
        isOk = true;
        if (Abs(anOffset) > theUperiod/2)
        {
          anOffset = TrueValueOfOffset(anOffset, theUperiod);
          gp_Vec2d aVec(anOffset, 0.);
          Handle(Geom2d_Curve) aNewPCurve = Handle(Geom2d_Curve)::DownCast(aPCurve->Copy());
          aNewPCurve->Translate(aVec);
          aPCurve = aNewPCurve;
        }
        theEdgeNewPCurve.Bind(anEdge, aPCurve);
        CurEdge = anEdge;
        TopAbs_Orientation CurOr = TopAbs::Compose(anOr, CurEdge.Orientation());
        CurParam = (CurOr == TopAbs_FORWARD)?
          aPCurve->LastParameter() : aPCurve->FirstParameter();
        CurPoint = aPCurve->Value(CurParam);
        break;
      }

      if ( !isOk )
        break;
    } //for (;;) (collect pcurves of a contour)
  } //for (;;) (walk by contours)
}

static void InsertWiresIntoFaces(const TopTools_SequenceOfShape& theWires,
                                 const TopTools_SequenceOfShape& theFaces,
                                 const TopoDS_Face&              theRefFace)
{
  BRep_Builder BB;
  for (Standard_Integer ii = 1; ii <= theWires.Length(); ii++)
  {
    const TopoDS_Wire& aWire = TopoDS::Wire(theWires(ii));
    TopoDS_Iterator iter(aWire);
    const TopoDS_Edge& anEdge = TopoDS::Edge(iter.Value());
    BRepAdaptor_Curve2d BAcurve2d(anEdge, theRefFace);
    gp_Pnt2d aPnt2d = BAcurve2d.Value((BAcurve2d.FirstParameter() + BAcurve2d.LastParameter())/2.);
    TopoDS_Shape RequiredFace;
    for (Standard_Integer jj = 1; jj <= theFaces.Length(); jj++)
    {
      const TopoDS_Face& aFace = TopoDS::Face(theFaces(jj));
      BRepTopAdaptor_FClass2d Classifier(aFace, Precision::Confusion());
      TopAbs_State aStatus = Classifier.Perform(aPnt2d);
      if (aStatus == TopAbs_IN)
      {
        RequiredFace = aFace.Oriented (TopAbs_FORWARD);
        break;
      }
    }
    if (!RequiredFace.IsNull())
    {
      BB.Add(RequiredFace, aWire);
    }
    else
    {
      Standard_ASSERT_INVOKE ("asiAlgo_UnifySameDomain: wire remains unclassified");
    }
  }
}

static TopoDS_Face FindCommonFace(const TopoDS_Edge&  theEdge1,
                                  const TopoDS_Edge&  theEdge2,
                                  const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
                                  TopAbs_Orientation& theOrOfE1OnFace,
                                  TopAbs_Orientation& theOrOfE2OnFace)
{
  TopoDS_Vertex aVertex;
  TopExp::CommonVertex(theEdge1, theEdge2, aVertex);
  const TopTools_ListOfShape& Flist = theVFmap.FindFromKey(aVertex);
  TopTools_ListIteratorOfListOfShape itl(Flist);
  for (; itl.More(); itl.Next())
  {
    TopoDS_Face aFace = TopoDS::Face(itl.Value());
    aFace.Orientation(TopAbs_FORWARD);
    Standard_Boolean e1found = Standard_False, e2found = Standard_False;
    TopExp_Explorer Explo(aFace, TopAbs_EDGE);
    for (; Explo.More(); Explo.Next())
    {
      const TopoDS_Shape& anEdge = Explo.Current();
      if (anEdge.IsSame(theEdge1))
      {
        e1found = Standard_True;
        theOrOfE1OnFace = anEdge.Orientation();
      }
      if (anEdge.IsSame(theEdge2))
      {
        e2found = Standard_True;
        theOrOfE2OnFace = anEdge.Orientation();
      }
      if (e1found && e2found)
        return aFace;
    }
  }

  TopoDS_Face NullFace;
  return NullFace;
}

static Standard_Boolean FindClosestPoints(const TopoDS_Edge& theEdge1,
                                          const TopoDS_Edge& theEdge2,
                                          const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
                                          TopoDS_Face& theCommonFace,
                                          Standard_Real& theMinSqDist,
                                          TopAbs_Orientation& OrOfE1OnFace,
                                          TopAbs_Orientation& OrOfE2OnFace,
                                          Standard_Integer& theIndOnE1,
                                          Standard_Integer& theIndOnE2,
                                          gp_Pnt2d* PointsOnEdge1,
                                          gp_Pnt2d* PointsOnEdge2)
                                
{
  theCommonFace = FindCommonFace(theEdge1, theEdge2, theVFmap, OrOfE1OnFace, OrOfE2OnFace);
  if (theCommonFace.IsNull())
    return Standard_False;
  
  Standard_Real fpar1, lpar1, fpar2, lpar2;
  Handle(Geom2d_Curve) PCurve1 = BRep_Tool::CurveOnSurface(theEdge1, theCommonFace, fpar1, lpar1);
  Handle(Geom2d_Curve) PCurve2 = BRep_Tool::CurveOnSurface(theEdge2, theCommonFace, fpar2, lpar2);
  PointsOnEdge1[0] = PCurve1->Value(fpar1);
  PointsOnEdge1[1] = PCurve1->Value(lpar1);
  PointsOnEdge2[0] = PCurve2->Value(fpar2);
  PointsOnEdge2[1] = PCurve2->Value(lpar2);
  theMinSqDist = RealLast();
  theIndOnE1 = -1;
  theIndOnE2 = -1;
  for (Standard_Integer ind1 = 0; ind1 < 2; ind1++)
    for (Standard_Integer ind2 = 0; ind2 < 2; ind2++)
    {
      Standard_Real aSqDist = PointsOnEdge1[ind1].SquareDistance(PointsOnEdge2[ind2]);
      if (aSqDist < theMinSqDist)
      {
        theMinSqDist = aSqDist;
        theIndOnE1 = ind1; theIndOnE2 = ind2;
      }
    }
  return Standard_True;
}

//=======================================================================
//function : ReconstructMissedSeam
//purpose  : auxilary
//=======================================================================
static void ReconstructMissedSeam(const TopTools_SequenceOfShape& theEdges,
                                  const TopTools_MapOfShape&      theUsedEdges,
                                  const TopoDS_Face&              theFrefFace,
                                  const TopoDS_Vertex&            theCurVertex,
                                  const gp_Pnt2d&                 theCurPoint,
                                  const Standard_Real             theUperiod,
                                  const Standard_Real             theFaceUmin,
                                  const Standard_Real             theCoordTol,
                                  TopoDS_Edge&                    theNextEdge,
                                  TopoDS_Wire&                    theNewWire,
                                  gp_Pnt2d&                       theNextPoint,
                                  gp_Pnt2d&                       theStartOfNextEdge,
                                  TopoDS_Vertex&                  theLastVertexOfSeam,
                                  TopTools_IndexedDataMapOfShapeListOfShape& theVEmap,
                                  Standard_Boolean&               isFailed,
  bool isDraw)
{
  Handle(Geom_Surface) RefSurf = BRep_Tool::Surface(theFrefFace);
  GeomAbs_Shape aContinuity = (RefSurf->IsUPeriodic())? GeomAbs_CN : GeomAbs_C0;
  
  Standard_Real Ydir = 1.; //up
  if (Abs(theCurPoint.X() - theFaceUmin) <= theCoordTol)
    Ydir = -1.; //down

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::Ydir = " << std::to_string(Ydir) << std::endl;
  }

  //Consider as the candidate to be next edge:
  //only the edge that has first point with X-coordinate close to X-coordinate of theCurPoint
  //Choose from candidates the edge that is closest to theCurPoint in the defined direction Ydir
  Standard_Real MinDeltaY = RealLast();
  for (Standard_Integer ind = 1; ind <= theEdges.Length(); ind++)
  {
    const TopoDS_Edge& aCandidate = TopoDS::Edge(theEdges(ind));
    if (theUsedEdges.Contains(aCandidate))
      continue;
    BRepAdaptor_Curve2d BAcurve2d(aCandidate, theFrefFace);
    Standard_Real CandParam = (aCandidate.Orientation() == TopAbs_FORWARD)?
      BAcurve2d.FirstParameter() : BAcurve2d.LastParameter();
    gp_Pnt2d CandPoint = BAcurve2d.Value(CandParam);
    Standard_Real DeltaX = Abs(CandPoint.X() - theCurPoint.X());
    if (DeltaX > theCoordTol)
      continue;
    
    Standard_Real DeltaY = CandPoint.Y() - theCurPoint.Y();
    DeltaY *= Ydir;
    if (DeltaY < 0.) //on the other side from CurPoint
      continue;
    if (DeltaY < MinDeltaY)
    {
      MinDeltaY = DeltaY;
      theNextEdge = aCandidate;
      theStartOfNextEdge = CandPoint;
    }
  }

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::MinDeltaY = " << std::to_string(MinDeltaY) << std::endl;
  }
  
  //Build missed seam edge
  theLastVertexOfSeam = TopExp::FirstVertex(theNextEdge, Standard_True); //with orientation

  if (isDraw)
  {
    std::string name = "/smru/data/sheet-metal/avn/ReconstructMissedSeam_theLastVertexOfSeam";
    //std::string name = "C:/Users/Admin/Documents/work/model/cnc/local/ReconstructMissedSeam_theLastVertexOfSeam";
    name += std::string(".brep");
    //BRepTools::Write(theLastVertexOfSeam, name.c_str());
    gp_Pnt fPnt = BRep_Tool::Pnt(theLastVertexOfSeam);
    //std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::theLastVertexOfSeam_Toler = " << std::to_string(BRep_Tool::Tolerance(theLastVertexOfSeam)) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::theLastVertexOfSeam = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
  }

  //
  if ( theLastVertexOfSeam.IsNull() )
  {
    isFailed = true;
    return;
  }

  Standard_Real CurTol  = BRep_Tool::Tolerance(theCurVertex);
  Standard_Real LastTol = BRep_Tool::Tolerance(theLastVertexOfSeam);
  Standard_Real anU = (CurTol < LastTol)? theCurPoint.X() : theStartOfNextEdge.X();
  Handle(Geom_Curve) Uiso = RefSurf->UIso(anU);
  TopoDS_Vertex V1, V2;
  Standard_Real Param1, Param2;
  if (Ydir > 0)
  {
    V1 = theCurVertex; V2 = theLastVertexOfSeam;
    Param1 = theCurPoint.Y(); Param2 = theStartOfNextEdge.Y();
  }
  else
  {
    V1 = theLastVertexOfSeam; V2 = theCurVertex;
    Param1 = theStartOfNextEdge.Y(); Param2 = theCurPoint.Y();
  }
  TopoDS_Edge MissedSeam = BRepLib_MakeEdge(Uiso, V1, V2, Param1, Param2);

  if (isDraw)
  {
    //BRepTools::Write(MissedSeam, "/smru/data/sheet-metal/avn/ReconstructMissedSeam_MissedSeam.brep");
    //BRepTools::Write(MissedSeam, "C:/Users/Admin/Documents/work/model/cnc/local/ReconstructMissedSeam_MissedSeam.brep");

    //std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::MissedSeam_Toler = " << std::to_string(BRep_Tool::Tolerance(MissedSeam)) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::CurTol = " << std::to_string(CurTol) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::LastTol = " << std::to_string(LastTol) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::Param1 = " << std::to_string(Param1) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::Param2 = " << std::to_string(Param2) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::anU = " << std::to_string(anU) << std::endl;
  }

  Standard_Real Vorigin = 0.;
  //Correct Param1 and Param2 if needed:
  //when Uiso-curve is periodic and Param1 and Param2 do not fit into V-range of surface,
  //BRepLib_MakeEdge may shift Param1 and Param2
  Standard_Real InitialParam1 = Param1, InitialParam2 = Param2;
  Handle(Geom_Curve) MissedCurve = BRep_Tool::Curve(MissedSeam, Param1, Param2);
  if ((Param1 != InitialParam1 || Param2 != InitialParam2) &&
      MissedCurve->IsPeriodic())
  {
    //Vorigin = -(MissedCurve->Period());
    Vorigin = -(Param1 - InitialParam1);
  }

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::Vorigin = " << std::to_string(Vorigin) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::InitialParam1 = " << std::to_string(InitialParam1) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::InitialParam2 = " << std::to_string(InitialParam2) << std::endl;
  }
  /////////////////////////////////////
  Handle(Geom2d_Line) PC1 = new Geom2d_Line(gp_Pnt2d(anU, Vorigin), gp_Dir2d(0., 1.));
  gp_Vec2d Offset(theUperiod, 0.);
  if (Ydir > 0)
    Offset *= -1;
  Handle(Geom2d_Curve) PC2 = Handle(Geom2d_Curve)::DownCast(PC1->Copy());
  PC2->Translate(Offset);

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::Offset = " << std::to_string(Offset.X()) << " " << std::to_string(Offset.Y()) << std::endl;
  }
  
  BRep_Builder BB;
  if (Ydir > 0)
    BB.UpdateEdge(MissedSeam, PC1, PC2, theFrefFace, 0.);
  else
    BB.UpdateEdge(MissedSeam, PC2, PC1, theFrefFace, 0.);
  BB.Continuity(MissedSeam, theFrefFace, theFrefFace, aContinuity);
  if (Ydir < 0)
    MissedSeam.Reverse();

  BB.Add(theNewWire, MissedSeam);
  //add newly created edge into VEmap
  MissedSeam.Reverse();
  TopExp::MapShapesAndUniqueAncestors(MissedSeam, TopAbs_VERTEX, TopAbs_EDGE, theVEmap);
                  
  BRepAdaptor_Curve2d BAcurve2d(theNextEdge, theFrefFace);
  Standard_Real ParamOfNextPoint = (theNextEdge.Orientation() == TopAbs_FORWARD)?
    BAcurve2d.LastParameter() : BAcurve2d.FirstParameter();
  theNextPoint = BAcurve2d.Value(ParamOfNextPoint);

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::ParamOfNextPoint = " << std::to_string(ParamOfNextPoint) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "ReconstructMissedSeam::theNextPoint = " << std::to_string(theNextPoint.X()) << " " << std::to_string(theNextPoint.Y()) << std::endl;
  }
}

//=======================================================================
//function : TransformPCurves
//purpose  : auxilary
//=======================================================================
static void TransformPCurves(const TopoDS_Face& theRefFace,
                             const TopoDS_Face& theFace,
                             bool isDraw,
                             TopTools_MapOfShape& theMapEdgesWithTemporaryPCurves)
{
  BRepAdaptor_Surface BAsurf(theFace, Standard_False);

  if (isDraw)
  {
    //BRepTools::Write(theRefFace, "/smru/data/sheet-metal/avn/TransformPCurves_theRefFace.brep");
    //BRepTools::Write(theFace, "/smru/data/sheet-metal/avn/TransformPCurves_theFace.brep");
    //BRepTools::Write(theRefFace, "C:/Users/Admin/Documents/work/model/cnc/local/TransformPCurves_theRefFace.brep");
    //BRepTools::Write(theFace, "C:/Users/Admin/Documents/work/model/cnc/local/TransformPCurves_theFace.brep");
  }

  Standard_Real Uperiod = 0., Vperiod = 0.;
  Handle(Geom_Surface) RefSurf = BRep_Tool::Surface(theRefFace);
  if (RefSurf->IsKind(STANDARD_TYPE(Geom_RectangularTrimmedSurface)))
    RefSurf = (Handle(Geom_RectangularTrimmedSurface)::DownCast(RefSurf))->BasisSurface();
  if (RefSurf->IsUPeriodic())
    Uperiod = RefSurf->UPeriod();
  if (RefSurf->IsVPeriodic())
    Vperiod = RefSurf->VPeriod();

  GeomAdaptor_Surface RefGAsurf(RefSurf);

  Standard_Real Ufirst = BAsurf.FirstUParameter(),
    Ulast = BAsurf.LastUParameter(),
    Vfirst = BAsurf.FirstVParameter(),
    Vlast = BAsurf.LastVParameter();

  Standard_Real u_mid = (Ufirst + Ulast)/2, v_mid = (Vfirst + Vlast)/2;
  gp_Pnt MidPoint = BAsurf.Value(u_mid, v_mid);
  Extrema_ExtPS ProjPS(MidPoint, RefGAsurf,
                       Precision::PConfusion(), Precision::PConfusion());
  Standard_Integer indmin = 1;
  for (Standard_Integer iext = 2; iext <= ProjPS.NbExt(); iext++)
    if (ProjPS.SquareDistance(iext) < ProjPS.SquareDistance(indmin))
      indmin = iext;
  
  Standard_Real uu, vv;
  ProjPS.Point(indmin).Parameter(uu,vv);
  //Check uu and vv
  if (Abs(u_mid + Uperiod - uu) <= Precision::PConfusion())
    uu = u_mid;
  if (Abs(u_mid - uu) <= Precision::PConfusion())
    uu = u_mid;
  if (Abs(v_mid + Vperiod - vv) <= Precision::PConfusion())
    vv = v_mid;
  if (Abs(v_mid - vv) <= Precision::PConfusion())
    vv = v_mid;
  gp_Vec2d Translation(uu - u_mid, vv - v_mid);

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::Ufirst = " << std::to_string(Ufirst) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::Ulast = " << std::to_string(Ulast) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::Vfirst = " << std::to_string(Vfirst) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::Vlast = " << std::to_string(Vlast) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::uu = " << std::to_string(uu) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::vv = " << std::to_string(uu) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::v_mid = " << std::to_string(v_mid) << std::endl;
  }

  Standard_Boolean X_Reverse = Standard_False, Y_Reverse = Standard_False;
  Standard_Real u_dx, v_dx, u_dy, v_dy;

  Standard_Real Delta = (Precision::IsInfinite(Ufirst) || Precision::IsInfinite(Ulast))?
    1. : (Ulast - Ufirst)/4;
  Standard_Real Offset = (Uperiod == 0.)? Delta : Min(Uperiod/8, Delta);
  Standard_Real u1 = u_mid + Offset, v1 = v_mid;
  gp_Pnt DX = BAsurf.Value(u1, v1);
  ProjPS.Perform(DX);
  indmin = 1;
  for (Standard_Integer iext = 2; iext <= ProjPS.NbExt(); iext++)
    if (ProjPS.SquareDistance(iext) < ProjPS.SquareDistance(indmin))
      indmin = iext;

  ProjPS.Point(indmin).Parameter(u_dx, v_dx);
  if (Uperiod != 0. &&
      Abs(uu - u_dx) > Uperiod/2)
  {
    if (uu   < Uperiod/2 &&
        u_dx > Uperiod/2)
      X_Reverse = Standard_True;
  }
  else if (u_dx < uu)
    X_Reverse = Standard_True;

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::X_Reverse = " << std::to_string(X_Reverse) << std::endl;
  }

  Delta = (Precision::IsInfinite(Vfirst) || Precision::IsInfinite(Vlast))?
    1. : (Vlast - Vfirst)/4;
  Offset = (Vperiod == 0.)? Delta : Min(Vperiod/8, Delta);
  Standard_Real u2 = u_mid, v2 = v_mid + Offset;
  gp_Pnt DY = BAsurf.Value(u2, v2);
  ProjPS.Perform(DY);
  indmin = 1;
  for (Standard_Integer iext = 2; iext <= ProjPS.NbExt(); iext++)
    if (ProjPS.SquareDistance(iext) < ProjPS.SquareDistance(indmin))
      indmin = iext;
  
  ProjPS.Point(indmin).Parameter(u_dy, v_dy);
  if (Vperiod != 0. &&
      Abs(vv - v_dy) > Vperiod/2)
  {
    if (vv   < Vperiod/2 &&
        v_dy > Vperiod/2)
      Y_Reverse = Standard_True;
  }
  else if (v_dy < vv)
    Y_Reverse = Standard_True;

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::Y_Reverse = " << std::to_string(Y_Reverse) << std::endl;
  }
    
  gp_Trsf2d aTrsf;
  if (X_Reverse && Y_Reverse)
    aTrsf.SetMirror(gp::Origin2d());
  else if (X_Reverse)
    aTrsf.SetMirror(gp::OY2d());
  else if (Y_Reverse)
    aTrsf.SetMirror(gp::OX2d());

  aTrsf.SetTranslationPart(Translation);

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::aTrsf = " << std::to_string(aTrsf.Value(1, 1)) << " " << std::to_string(aTrsf.Value(1, 2)) << " " << std::to_string(aTrsf.Value(1, 3)) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::aTrsf = " << std::to_string(aTrsf.Value(2, 1)) << " " << std::to_string(aTrsf.Value(2, 2)) << " " << std::to_string(aTrsf.Value(2, 3)) << std::endl;
  }

  BRep_Builder BB;
  TopExp_Explorer Explo(theFace, TopAbs_EDGE);
  int index = 0;
  for (; Explo.More(); Explo.Next())
  {
    ++index;
    const TopoDS_Edge& anEdge = TopoDS::Edge(Explo.Current());
    if (BRep_Tool::Degenerated(anEdge) &&
        aTrsf.Form() != gp_Identity)
      continue;
    if (BRepTools::IsReallyClosed(anEdge, theFace))
      continue;

    Standard_Real fpar, lpar;
    Handle(Geom2d_Curve) PCurveOnRef = BRep_Tool::CurveOnSurface(anEdge, theRefFace, fpar, lpar);
    if (!PCurveOnRef.IsNull())
      continue;

    Handle(Geom2d_Curve) aPCurve = BRep_Tool::CurveOnSurface(anEdge, theFace, fpar, lpar);

    if (isDraw)
    {
      gp_Pnt2d pnt2d = aPCurve->Value(fpar);
      std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::pnt2d_fpar = " << std::to_string(pnt2d.X()) << std::to_string(pnt2d.Y()) << std::endl;
      gp_Pnt fPnt(pnt2d.X(), pnt2d.Y(), 0.0);
      pnt2d = aPCurve->Value(lpar);
      std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::pnt2d_lpar = " << std::to_string(pnt2d.X()) << std::to_string(pnt2d.Y()) << std::endl;
      gp_Pnt lPnt(pnt2d.X(), pnt2d.Y(), 0.0);
      if (fPnt.Distance(lPnt) > 10.0 * Precision::Confusion())
      {
        TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(fPnt, lPnt);
        std::string filename = "/smru/data/sheet-metal/avn/edge_origin_";
        //std::string filename = "C:/Users/Admin/Documents/work/model/cnc/local/edge_origin_";
        filename += std::to_string(index) + ".brep";
        //BRepTools::Write(edge, filename.c_str());
      }
    }


    Handle(Geom2d_Curve) aNewPCurve = Handle(Geom2d_Curve)::DownCast(aPCurve->Copy());
    if (aTrsf.Form() != gp_Identity)
      aNewPCurve->Transform(aTrsf);

    Standard_Real tmp_first, tmp_last;
    Handle(Geom2d_Curve) aPCurveOnRefFace = BRep_Tool::CurveOnSurface(anEdge, theRefFace,
                                                                      tmp_first, tmp_last);
    if (aPCurveOnRefFace.IsNull())
      theMapEdgesWithTemporaryPCurves.Add(anEdge);

    if (isDraw)
    {
      gp_Pnt2d pnt2d = aNewPCurve->Value(fpar);
      std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::pnt2d_fpar_image = " << std::to_string(pnt2d.X()) << " " << std::to_string(pnt2d.Y()) << std::endl;
      gp_Pnt fPnt(pnt2d.X(), pnt2d.Y(), 0.0);
      pnt2d = aNewPCurve->Value(lpar);
      std::cout << std::fixed << std::setprecision(8) << "TransformPCurves::pnt2d_lpar_image = " << std::to_string(pnt2d.X()) << " " << std::to_string(pnt2d.Y()) << std::endl;
      gp_Pnt lPnt(pnt2d.X(), pnt2d.Y(), 0.0);
      if (fPnt.Distance(lPnt) > 10.0 * Precision::Confusion())
      {
        TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(fPnt, lPnt);
        std::string filename = "/smru/data/sheet-metal/avn/edge_image_";
        //std::string filename = "C:/Users/Admin/Documents/work/model/cnc/local/edge_image_";
        filename += std::to_string(index) + ".brep";
        //BRepTools::Write(edge, filename.c_str());
      }
    }
    
    BB.UpdateEdge(anEdge, aNewPCurve, theRefFace, 0.);
    BB.Range(anEdge, fpar, lpar);
  }
}
                             
//=======================================================================
//function : AddPCurves
//purpose  : auxilary
//=======================================================================
static void AddPCurves(const TopTools_SequenceOfShape& theFaces,
                       const TopoDS_Face&              theRefFace,
                       const bool isDraw,
                       TopTools_MapOfShape& theMapEdgesWithTemporaryPCurves)
{
  BRepAdaptor_Surface RefBAsurf(theRefFace, Standard_False);

  GeomAbs_SurfaceType aType = RefBAsurf.GetType();
  if (aType == GeomAbs_Plane)
    return;

  for (Standard_Integer i = 1; i <= theFaces.Length(); i++)
  {
    const TopoDS_Face& aFace = TopoDS::Face(theFaces(i));
    if (aFace.IsSame(theRefFace))
      continue;

    TransformPCurves(theRefFace, aFace, isDraw, theMapEdgesWithTemporaryPCurves);
  }
}

//=======================================================================
//function : AddOrdinaryEdges
//purpose  : auxilary
//=======================================================================
// adds edges from the shape to the sequence
// seams and equal edges are dropped
// Returns true if one of original edges dropped
static Standard_Boolean AddOrdinaryEdges(TopTools_SequenceOfShape& edges,
                                         const TopoDS_Shape aShape,
                                         Standard_Integer& anIndex)
{
  //map of edges
  TopTools_IndexedMapOfShape aNewEdges;
  //add edges without seams
  for(TopExp_Explorer exp(aShape,TopAbs_EDGE); exp.More(); exp.Next()) {
    TopoDS_Shape edge = exp.Current();
    if(aNewEdges.Contains(edge))
      aNewEdges.RemoveKey(edge);
    else
      aNewEdges.Add(edge);
  }

  Standard_Boolean isDropped = Standard_False;
  //merge edges and drop seams
  Standard_Integer i;
  for (i = 1; i <= edges.Length(); i++) {
    TopoDS_Shape current = edges(i);
    if(aNewEdges.Contains(current)) {

      aNewEdges.RemoveKey(current);
      edges.Remove(i);
      i--;

      if(!isDropped) {
        isDropped = Standard_True;
        anIndex = i;
      }
    }
  }

  //add edges to the sequence
  for (i = 1; i <= aNewEdges.Extent(); i++)
    edges.Append(aNewEdges(i));

  return isDropped;
}

//=======================================================================
//function : getCylinder
//purpose  : auxilary
//=======================================================================
static Standard_Boolean getCylinder(Handle(Geom_Surface)& theInSurface,
                                    gp_Cylinder& theOutCylinder,
  bool isDraw)
{
  Standard_Boolean isCylinder = Standard_False;

  if (theInSurface->IsKind(STANDARD_TYPE(Geom_CylindricalSurface))) {
    Handle(Geom_CylindricalSurface) aGC = Handle(Geom_CylindricalSurface)::DownCast(theInSurface);

    theOutCylinder = aGC->Cylinder();
    isCylinder = Standard_True;
  }
  else if (theInSurface->IsKind(STANDARD_TYPE(Geom_SurfaceOfRevolution))) {
    Handle(Geom_SurfaceOfRevolution) aRS =
      Handle(Geom_SurfaceOfRevolution)::DownCast(theInSurface);
    Handle(Geom_Curve) aBasis = aRS->BasisCurve();
    if (aBasis->IsKind(STANDARD_TYPE(Geom_Line))) {
      Handle(Geom_Line) aBasisLine = Handle(Geom_Line)::DownCast(aBasis);
      gp_Dir aDir = aRS->Direction();
      gp_Dir aBasisDir = aBasisLine->Position().Direction();
      if (aBasisDir.IsParallel(aDir, Precision::Angular())) {
        // basis line is parallel to the revolution axis: it is a cylinder
        gp_Pnt aLoc = aRS->Location();
        Standard_Real aR = aBasisLine->Lin().Distance(aLoc);
        gp_Ax3 aCylAx (aLoc, aDir);

        theOutCylinder = gp_Cylinder(aCylAx, aR);
        isCylinder = Standard_True;
      }
    }
  }
  else if (theInSurface->IsKind(STANDARD_TYPE(Geom_SurfaceOfLinearExtrusion))) {
    Handle(Geom_SurfaceOfLinearExtrusion) aLES =
      Handle(Geom_SurfaceOfLinearExtrusion)::DownCast(theInSurface);
    Handle(Geom_Curve) aBasis = aLES->BasisCurve();
    if (aBasis->IsKind(STANDARD_TYPE(Geom_Circle))) {
      Handle(Geom_Circle) aBasisCircle = Handle(Geom_Circle)::DownCast(aBasis);
      gp_Dir aDir = aLES->Direction();
      gp_Dir aBasisDir = aBasisCircle->Position().Direction();
      if (aBasisDir.IsParallel(aDir, Precision::Angular())) {
        // basis circle is normal to the extrusion axis: it is a cylinder
        gp_Pnt aLoc = aBasisCircle->Location();
        Standard_Real aR = aBasisCircle->Radius();
        gp_Ax3 aCylAx (aLoc, aDir);

        theOutCylinder = gp_Cylinder(aCylAx, aR);
        isCylinder = Standard_True;
      }
    }
  }
  else {
  }

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "getCylinder::radius = " << std::to_string(theOutCylinder.Radius()) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "getCylinder::zAxis = " << std::to_string(theOutCylinder.Axis().Direction().X()) << " " << std::to_string(theOutCylinder.Axis().Direction().Y()) << " " << std::to_string(theOutCylinder.Axis().Direction().Z()) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "getCylinder::Location = " << std::to_string(theOutCylinder.Axis().Location().X()) << " " << std::to_string(theOutCylinder.Axis().Location().Y()) << " " << std::to_string(theOutCylinder.Axis().Location().Z()) << std::endl;
  }

  return isCylinder;
}

//=======================================================================
//function : ClearRts
//purpose  : auxilary
//=======================================================================
static Handle(Geom_Surface) ClearRts(const Handle(Geom_Surface)& aSurface)
{
  if(aSurface->IsKind(STANDARD_TYPE(Geom_RectangularTrimmedSurface))) {
    Handle(Geom_RectangularTrimmedSurface) rts =
      Handle(Geom_RectangularTrimmedSurface)::DownCast(aSurface);
    return rts->BasisSurface();
  }
  return aSurface;
}

//=======================================================================
//function : GetNormalToSurface
//purpose  : Gets the normal to surface by the given parameter on edge.
//           Returns True if normal was computed.
//=======================================================================
static Standard_Boolean GetNormalToSurface(const TopoDS_Face& theFace,
                                           const TopoDS_Edge& theEdge,
                                           const Standard_Real theP,
                                           gp_Dir& theNormal,
  bool isDraw)
{
  Standard_Real f, l;
  // get 2d curve to get point in 2d
  const Handle(Geom2d_Curve)& aC2d = BRep_Tool::CurveOnSurface(theEdge, theFace, f, l);
  if (aC2d.IsNull()) {
    return Standard_False;
  }
  //
  // 2d point
  gp_Pnt2d aP2d;
  aC2d->D0(theP, aP2d);
  //
  // get D1
  gp_Vec aDU, aDV;
  gp_Pnt aP3d;
  TopLoc_Location aLoc;
  const Handle(Geom_Surface)& aS = BRep_Tool::Surface(theFace, aLoc);
  aS->D1(aP2d.X(), aP2d.Y(), aP3d, aDU, aDV);
  //
  // compute normal
  gp_Vec aVNormal = aDU.Crossed(aDV);
  if (aVNormal.Magnitude() < Precision::Confusion()) {
    return Standard_False;
  }
  //
  if (theFace.Orientation() == TopAbs_REVERSED) {
    aVNormal.Reverse();
  }
  //
  aVNormal.Transform(aLoc.Transformation());
  theNormal = gp_Dir(aVNormal);

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "GetNormalToSurface::theNormal = " << std::to_string(theNormal.X()) << " " << std::to_string(theNormal.Y()) << " " << std::to_string(theNormal.Z()) << std::endl;
  }

  return Standard_True;
}

//=======================================================================
//function : IsSameDomain
//purpose  : 
//=======================================================================
static Standard_Boolean IsSameDomain(const TopoDS_Face& aFace,
                                     const TopoDS_Face& aCheckedFace,
                                     const Standard_Real theLinTol,
                                     const Standard_Real theAngTol,
  bool isDraw)
{
  //checking the same handles
  TopLoc_Location L1, L2;
  Handle(Geom_Surface) S1, S2;

  S1 = BRep_Tool::Surface(aFace,L1);
  S2 = BRep_Tool::Surface(aCheckedFace,L2);

  if (S1 == S2 && L1 == L2)
    return Standard_True;

  S1 = BRep_Tool::Surface(aFace);
  S2 = BRep_Tool::Surface(aCheckedFace);

  S1 = ClearRts(S1);
  S2 = ClearRts(S2);

  //Handle(Geom_OffsetSurface) aGOFS1, aGOFS2;
  //aGOFS1 = Handle(Geom_OffsetSurface)::DownCast(S1);
  //aGOFS2 = Handle(Geom_OffsetSurface)::DownCast(S2);
  //if (!aGOFS1.IsNull()) S1 = aGOFS1->BasisSurface();
  //if (!aGOFS2.IsNull()) S2 = aGOFS2->BasisSurface();

  // case of two planar surfaces:
  // all kinds of surfaces checked, including b-spline and bezier
  GeomLib_IsPlanarSurface aPlanarityChecker1(S1, theLinTol);
  if (aPlanarityChecker1.IsPlanar()) {
    GeomLib_IsPlanarSurface aPlanarityChecker2(S2, theLinTol);
    if (aPlanarityChecker2.IsPlanar()) {
      gp_Pln aPln1 = aPlanarityChecker1.Plan();
      gp_Pln aPln2 = aPlanarityChecker2.Plan();

      if (aPln1.Position().Direction().IsParallel(aPln2.Position().Direction(), theAngTol) &&
        aPln1.Distance(aPln2) < theLinTol) {
        return Standard_True;
      }
    }
  }

  // case of two elementary surfaces: use OCCT tool
  // elementary surfaces: ConicalSurface, CylindricalSurface,
  //                      Plane, SphericalSurface and ToroidalSurface
  if (S1->IsKind(STANDARD_TYPE(Geom_ElementarySurface)) &&
      S2->IsKind(STANDARD_TYPE(Geom_ElementarySurface)))
  {
    Handle(GeomAdaptor_Surface) aGA1 = new GeomAdaptor_Surface(S1);
    Handle(GeomAdaptor_Surface) aGA2 = new GeomAdaptor_Surface(S2);

    Handle(BRepTopAdaptor_TopolTool) aTT1 = new BRepTopAdaptor_TopolTool();
    Handle(BRepTopAdaptor_TopolTool) aTT2 = new BRepTopAdaptor_TopolTool();

    try {
      IntPatch_ImpImpIntersection anIIInt(aGA1, aTT1, aGA2, aTT2, theLinTol, theLinTol);
      if (!anIIInt.IsDone() || anIIInt.IsEmpty())
        return Standard_False;

      return anIIInt.TangentFaces();
    }
    catch (Standard_Failure const&) {
      return Standard_False;
    }
  }

  // case of two cylindrical surfaces, at least one of which is a swept surface
  // swept surfaces: SurfaceOfLinearExtrusion, SurfaceOfRevolution
  if ((S1->IsKind(STANDARD_TYPE(Geom_CylindricalSurface)) ||
       S1->IsKind(STANDARD_TYPE(Geom_SweptSurface))) &&
      (S2->IsKind(STANDARD_TYPE(Geom_CylindricalSurface)) ||
       S2->IsKind(STANDARD_TYPE(Geom_SweptSurface))))
  {
    gp_Cylinder aCyl1, aCyl2;
    if (getCylinder(S1, aCyl1, isDraw) && getCylinder(S2, aCyl2, isDraw)) {
      if (fabs(aCyl1.Radius() - aCyl2.Radius()) < theLinTol) {
        gp_Dir aDir1 = aCyl1.Position().Direction();
        gp_Dir aDir2 = aCyl2.Position().Direction();
        if (aDir1.IsParallel(aDir2, Precision::Angular())) {
          gp_Pnt aLoc1 = aCyl1.Location();
          gp_Pnt aLoc2 = aCyl2.Location();
          gp_Vec aVec12 (aLoc1, aLoc2);
          if (aVec12.SquareMagnitude() < theLinTol*theLinTol ||
              aVec12.IsParallel(aDir1, Precision::Angular())) {
            return Standard_True;
          }
        }
      }
    }
    else if (S1->IsKind(STANDARD_TYPE(Geom_SurfaceOfRevolution)) &&
             S2->IsKind(STANDARD_TYPE(Geom_SurfaceOfRevolution)))
    {
      Handle(Geom_SurfaceOfRevolution) sRevol1 = Handle(Geom_SurfaceOfRevolution)::DownCast(S1);
      Handle(Geom_SurfaceOfRevolution) sRevol2 = Handle(Geom_SurfaceOfRevolution)::DownCast(S2);

      if (sRevol1->Location().IsEqual(sRevol2->Location(), theLinTol) &&
          sRevol1->Direction().IsEqual(sRevol2->Direction(), theAngTol))
      {
        Handle(Geom_BSplineCurve) curve1 = Handle(Geom_BSplineCurve)::DownCast(sRevol1->BasisCurve());
        Handle(Geom_BSplineCurve) curve2 = Handle(Geom_BSplineCurve)::DownCast(sRevol2->BasisCurve());
        if (!curve1.IsNull() && !curve2.IsNull())
        {
          bool isRational1 = curve1->IsRational();
          bool isPeriodic1 = curve1->IsPeriodic();
          GeomAbs_BSplKnotDistribution knotSet1 = curve1->KnotDistribution();
          int deg1 = curve1->Degree();
          TColgp_Array1OfPnt poles1 = curve1->Poles();
          TColStd_Array1OfReal weights1(1, poles1.Length()); curve1->Weights(weights1);
          TColStd_Array1OfReal knots1 = curve1->Knots();
          TColStd_Array1OfInteger multiplicity1 = curve1->Multiplicities();

          bool isRational2 = curve2->IsRational();
          bool isPeriodic2 = curve2->IsPeriodic();
          GeomAbs_BSplKnotDistribution knotSet2 = curve2->KnotDistribution();
          int deg2 = curve2->Degree();
          TColgp_Array1OfPnt poles2 = curve2->Poles();
          TColStd_Array1OfReal weights2(1, poles2.Length()); curve2->Weights(weights2);
          TColStd_Array1OfReal knots2 = curve2->Knots();
          TColStd_Array1OfInteger multiplicity2 = curve2->Multiplicities();

          bool isOk = true;
          TColgp_Array1OfPnt::Iterator itP1(poles1);
          TColgp_Array1OfPnt::Iterator itP2(poles2);
          for (; itP1.More() && itP2.More(); itP1.Next(), itP2.Next())
          {
            if (!itP1.Value().IsEqual(itP2.Value(), theLinTol))
            {
              isOk = false;
              break;
            }
          }

          TColStd_Array1OfReal::Iterator itW1(weights1);
          TColStd_Array1OfReal::Iterator itW2(weights2);
          for (; isOk && itW1.More() && itW2.More(); itW1.Next(), itW2.Next())
          {
            if (std::abs(itW1.Value() - itW2.Value()) > theLinTol)
            {
              isOk = false;
              break;
            }
          }

          TColStd_Array1OfReal::Iterator itK1(knots1);
          TColStd_Array1OfReal::Iterator itK2(knots2);
          for (; isOk && itK1.More() && itK2.More(); itK1.Next(), itK2.Next())
          {
            if (std::abs(itK1.Value() - itK2.Value()) > theLinTol)
            {
              isOk = false;
              break;
            }
          }

          TColStd_Array1OfInteger::Iterator itM1(multiplicity1);
          TColStd_Array1OfInteger::Iterator itM2(multiplicity1);
          for (; isOk && itM1.More() && itM2.More(); itM1.Next(), itM2.Next())
          {
            if (itM1.Value() != itM2.Value())
            {
              isOk = false;
              break;
            }
          }

          if (isRational1 == isRational2 && isPeriodic1 == isPeriodic2 &&
              knotSet1 == knotSet2 && deg1 == deg2 &&
              poles1.Size() == poles2.Size() && weights1.Size() == weights2.Size() &&
              knots1.Size() == knots2.Size() && multiplicity1.Size() == multiplicity2.Size() &&
              isOk)
          {
            return Standard_True;
          }

        }

      }
    }
  }

  return Standard_False;
}

//=======================================================================
//function : UpdateMapOfShapes
//purpose  :
//=======================================================================
static void UpdateMapOfShapes(TopTools_MapOfShape& theMapOfShapes,
                              Handle(ShapeBuild_ReShape)& theContext)
{
  for (TopTools_MapIteratorOfMapOfShape it(theMapOfShapes); it.More(); it.Next()) {
    const TopoDS_Shape& aShape = it.Value();
    TopoDS_Shape aContextShape = theContext->Apply(aShape);
    if (!aContextShape.IsSame(aShape))
      theMapOfShapes.Add(aContextShape);
  }
}

//=======================================================================
//function : GlueEdgesWithPCurves
//purpose  : Glues the pcurves of the sequence of edges
//           and glues their 3d curves
//=======================================================================
static TopoDS_Edge GlueEdgesWithPCurves(const TopTools_SequenceOfShape& aChain,
                                        const TopoDS_Vertex& FirstVertex,
                                        const TopoDS_Vertex& LastVertex)
{
  Standard_Integer i, j;

  TopoDS_Edge FirstEdge = TopoDS::Edge(aChain(1));
  TColGeom_SequenceOfSurface SurfSeq;
  NCollection_Sequence<TopLoc_Location> LocSeq;
  
  for (int aCurveIndex = 0;; aCurveIndex++)
  {
    Handle(Geom2d_Curve) aCurve;
    Handle(Geom_Surface) aSurface;
    TopLoc_Location aLocation;
    Standard_Real aFirst, aLast;
    BRep_Tool::CurveOnSurface (FirstEdge, aCurve, aSurface, aLocation, aFirst, aLast, aCurveIndex);
    if (aCurve.IsNull())
      break;

    SurfSeq.Append(aSurface);
    LocSeq.Append(aLocation);
  }

  Standard_Real fpar, lpar;
  BRep_Tool::Range(FirstEdge, fpar, lpar);
  TopoDS_Edge PrevEdge = FirstEdge;
  TopoDS_Vertex CV;
  Standard_Real MaxTol = 0.;
  
  TopoDS_Edge ResEdge;
  BRep_Builder BB;

  Standard_Integer nb_curve = aChain.Length();   //number of curves
  TColGeom_Array1OfBSplineCurve tab_c3d(0,nb_curve-1);                    //array of the curves
  TColStd_Array1OfReal tabtolvertex(0,nb_curve-1); //(0,nb_curve-2);  //array of the tolerances
    
  TopoDS_Vertex PrevVertex = FirstVertex;
  for (i = 1; i <= nb_curve; i++)
  {
    TopoDS_Edge anEdge = TopoDS::Edge(aChain(i));
    TopoDS_Vertex VF, VL;
    TopExp::Vertices(anEdge, VF, VL);
    Standard_Boolean ToReverse = (!VF.IsSame(PrevVertex));
    
    Standard_Real Tol1 = BRep_Tool::Tolerance(VF);
    Standard_Real Tol2 = BRep_Tool::Tolerance(VL);
    if (Tol1 > MaxTol)
      MaxTol = Tol1;
    if (Tol2 > MaxTol)
      MaxTol = Tol2;
    
    if (i > 1)
    {
      TopExp::CommonVertex(PrevEdge, anEdge, CV);
      Standard_Real Tol = BRep_Tool::Tolerance(CV);
      tabtolvertex(i-2) = Tol;
    }
    
    Handle(Geom_Curve) aCurve = BRep_Tool::Curve(anEdge, fpar, lpar);
    Handle(Geom_TrimmedCurve) aTrCurve = new Geom_TrimmedCurve(aCurve, fpar, lpar);
    tab_c3d(i-1) = GeomConvert::CurveToBSplineCurve(aTrCurve);
    GeomConvert::C0BSplineToC1BSplineCurve(tab_c3d(i-1), Precision::Confusion());
    if (ToReverse)
      tab_c3d(i-1)->Reverse();
    PrevVertex = (ToReverse)? VF : VL;
    PrevEdge = anEdge;
  }
  Handle(TColGeom_HArray1OfBSplineCurve)  concatcurve;     //array of the concatenated curves
  Handle(TColStd_HArray1OfInteger)        ArrayOfIndices;  //array of the remining Vertex
  Standard_Boolean closed_flag = Standard_False;
  GeomConvert::ConcatC1(tab_c3d,
                        tabtolvertex,
                        ArrayOfIndices,
                        concatcurve,
                        closed_flag,
                        Precision::Confusion());   //C1 concatenation
  
  if (concatcurve->Length() > 1)
  {
    GeomConvert_CompCurveToBSplineCurve Concat(concatcurve->Value(concatcurve->Lower()));
    
    for (i = concatcurve->Lower()+1; i <= concatcurve->Upper(); i++)
      Concat.Add( concatcurve->Value(i), MaxTol, Standard_True );
    
    concatcurve->SetValue(concatcurve->Lower(), Concat.BSplineCurve());
  }
  Handle(Geom_BSplineCurve) ResCurve = concatcurve->Value(concatcurve->Lower());
  
  TColGeom2d_SequenceOfBoundedCurve ResPCurves;
  for (j = 1; j <= SurfSeq.Length(); j++)
  {
    TColGeom2d_Array1OfBSplineCurve tab_c2d(0,nb_curve-1); //array of the pcurves
    
    PrevVertex = FirstVertex;
    PrevEdge = FirstEdge;
    for (i = 1; i <= nb_curve; i++)
    {
      TopoDS_Edge anEdge = TopoDS::Edge(aChain(i));
      TopoDS_Vertex VF, VL;
      TopExp::Vertices(anEdge, VF, VL);
      Standard_Boolean ToReverse = (!VF.IsSame(PrevVertex));

      Handle(Geom2d_Curve) aPCurve =
        BRep_Tool::CurveOnSurface(anEdge, SurfSeq(j), LocSeq(j), fpar, lpar);
      if (aPCurve.IsNull())
        continue;
      Handle(Geom2d_TrimmedCurve) aTrPCurve = new Geom2d_TrimmedCurve(aPCurve, fpar, lpar);
      tab_c2d(i-1) = Geom2dConvert::CurveToBSplineCurve(aTrPCurve);
      Geom2dConvert::C0BSplineToC1BSplineCurve(tab_c2d(i-1), Precision::Confusion());
      if (ToReverse)
        tab_c2d(i-1)->Reverse();
      PrevVertex = (ToReverse)? VF : VL;
      PrevEdge = anEdge;
    }
    Handle(TColGeom2d_HArray1OfBSplineCurve)  concatc2d;     //array of the concatenated curves
    Handle(TColStd_HArray1OfInteger)        ArrayOfInd2d;  //array of the remining Vertex
    closed_flag = Standard_False;
    Geom2dConvert::ConcatC1(tab_c2d,
                            tabtolvertex,
                            ArrayOfInd2d,
                            concatc2d,
                            closed_flag,
                            Precision::Confusion());   //C1 concatenation
    
    if (concatc2d->Length() > 1)
    {
      Geom2dConvert_CompCurveToBSplineCurve Concat2d(concatc2d->Value(concatc2d->Lower()));
      
      for (i = concatc2d->Lower()+1; i <= concatc2d->Upper(); i++)
        Concat2d.Add( concatc2d->Value(i), MaxTol, Standard_True );
      
      concatc2d->SetValue(concatc2d->Lower(), Concat2d.BSplineCurve());
    }
    Handle(Geom2d_BSplineCurve) aResPCurve = concatc2d->Value(concatc2d->Lower());
    ResPCurves.Append(aResPCurve);
  }
  
  ResEdge = BRepLib_MakeEdge(ResCurve,
                             FirstVertex, LastVertex,
                             ResCurve->FirstParameter(), ResCurve->LastParameter());
  BB.SameRange(ResEdge, Standard_False);
  BB.SameParameter(ResEdge, Standard_False);
  for (j = 1; j <= ResPCurves.Length(); j++)
  {
    BB.UpdateEdge(ResEdge, ResPCurves(j), SurfSeq(j), LocSeq(j), MaxTol);
    BB.Range(ResEdge, SurfSeq(j), LocSeq(j), ResPCurves(j)->FirstParameter(), ResPCurves(j)->LastParameter());
  }

  BRepLib::SameParameter(ResEdge, MaxTol, Standard_True);
  
  return ResEdge;
}

//=======================================================================
//function : MergeSubSeq
//purpose  : Merges a sequence of edges into one edge if possible
//=======================================================================

static Standard_Boolean MergeSubSeq(const TopTools_SequenceOfShape& theChain,
                                    const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
                                    TopoDS_Edge& OutEdge, 
                                    double theAngTol, 
                                    Standard_Boolean ConcatBSplines,
                                    Standard_Boolean isSafeInputMode,
                                    Handle(ShapeBuild_ReShape)& theContext,
  bool isDraw)
{
  ShapeAnalysis_Edge sae;
  BRep_Builder B;
  // union edges in chain
  int j;
  Standard_Real fp1,lp1,fp2,lp2;
  Standard_Boolean IsUnionOfLinesPossible = Standard_True;
  Standard_Boolean IsUnionOfCirclesPossible = Standard_True;
  Handle(Geom_Curve) c3d1, c3d2;
  for(j = 1; j < theChain.Length(); j++) 
  {
    TopoDS_Edge edge1 = TopoDS::Edge(theChain.Value(j));
    TopoDS_Edge edge2 = TopoDS::Edge(theChain.Value(j+1));

    if (isDraw)
    {
      {
        //ShapeAnalysis_Edge edgeAnalysis;
        //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(edge1);
        //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(edge1);
        //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
        //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
        ////std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge1_firstvertex_Toler = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
        ////std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge1_lastvertex_Toler = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
        ////std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge1_Toler = " << std::to_string(BRep_Tool::Tolerance(edge1)) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge1_firstvertex = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge1_lastvertex = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
      }
      {
        //ShapeAnalysis_Edge edgeAnalysis;
        //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(edge2);
        //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(edge2);
        //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
        //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
        ////std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge2_firstvertex_Toler = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
        ////std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge2_lastvertex_Toler = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
        ////std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge2_Toler = " << std::to_string(BRep_Tool::Tolerance(edge2)) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge2_firstvertex = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartEdge_edge2_lastvertex = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
      }
    }

    if (BRep_Tool::Degenerated(edge1) &&
        BRep_Tool::Degenerated(edge2))
    {
      //Find the closest points in 2d
      TopoDS_Edge edgeFirst = TopoDS::Edge(theChain.First());
      TopoDS_Edge edgeLast  = TopoDS::Edge(theChain.Last());
      TopoDS_Face CommonFace;
      Standard_Real MinSqDist;
      TopAbs_Orientation OrOfE1OnFace, OrOfE2OnFace;
      Standard_Integer IndOnE1, IndOnE2;
      gp_Pnt2d PointsOnEdge1 [2], PointsOnEdge2 [2];
      if (!FindClosestPoints(edgeFirst, edgeLast, theVFmap, CommonFace,
                             MinSqDist, OrOfE1OnFace, OrOfE2OnFace,
                             IndOnE1, IndOnE2, PointsOnEdge1, PointsOnEdge2))
        return Standard_False;

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PointsOnEdge1_0 = " << std::to_string(PointsOnEdge1[0].X()) << " " << std::to_string(PointsOnEdge1[0].Y()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PointsOnEdge1_1 = " << std::to_string(PointsOnEdge1[1].X()) << " " << std::to_string(PointsOnEdge1[1].Y()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PointsOnEdge2_0 = " << std::to_string(PointsOnEdge2[0].X()) << " " << std::to_string(PointsOnEdge2[0].Y()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PointsOnEdge2_1 = " << std::to_string(PointsOnEdge2[1].X()) << " " << std::to_string(PointsOnEdge2[1].Y()) << std::endl;
      }
      
      //Define indices corresponding to extremities of future edge
      IndOnE1 = 1 - IndOnE1;
      IndOnE2 = 1 - IndOnE2;

      //Construct new degenerated edge
      gp_Pnt2d StartPoint = PointsOnEdge1[IndOnE1];
      gp_Pnt2d EndPoint   = PointsOnEdge2[IndOnE2];
      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartPoint = " << std::to_string(StartPoint.X()) << " " << std::to_string(StartPoint.Y()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::EndPoint = " << std::to_string(EndPoint.X()) << " " << std::to_string(EndPoint.Y()) << std::endl;
      }
      if ((OrOfE1OnFace == TopAbs_FORWARD  && IndOnE1 == 1) ||
          (OrOfE1OnFace == TopAbs_REVERSED && IndOnE1 == 0))
      { gp_Pnt2d Tmp = StartPoint; StartPoint = EndPoint; EndPoint = Tmp; }

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::StartPoint = " << std::to_string(StartPoint.X()) << " " << std::to_string(StartPoint.Y()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::EndPoint = " << std::to_string(EndPoint.X()) << " " << std::to_string(EndPoint.Y()) << std::endl;
      }

      Handle(Geom2d_Line) aLine = GCE2d_MakeLine(StartPoint, EndPoint);

      TopoDS_Vertex aVertex = TopExp::FirstVertex(edgeFirst);
      TopoDS_Vertex StartVertex = aVertex, EndVertex = aVertex;
      StartVertex.Orientation(TopAbs_FORWARD);
      EndVertex.Orientation(TopAbs_REVERSED);
      
      TopoDS_Edge NewEdge;
      B.MakeEdge(NewEdge);
      B.UpdateEdge(NewEdge, aLine, CommonFace, Precision::Confusion());
      B.Range(NewEdge, 0., StartPoint.Distance(EndPoint));
      B.Add (NewEdge, StartVertex);
      B.Add (NewEdge, EndVertex);
      B.Degenerated(NewEdge, Standard_True);
      OutEdge = NewEdge;
      return Standard_True;
    }
    
    c3d1 = BRep_Tool::Curve(edge1,fp1,lp1);
    c3d2 = BRep_Tool::Curve(edge2,fp2,lp2);

    if (isDraw)
    {
      std::cout << std::fixed << std::setprecision(8) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::fp1 = " << std::to_string(fp1) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::lp1 = " << std::to_string(lp1) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::fp2 = " << std::to_string(fp2) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::lp2 = " << std::to_string(lp2) << std::endl;
    }

    if(c3d1.IsNull() || c3d2.IsNull()) 
      return Standard_False;

    while(c3d1->IsKind(STANDARD_TYPE(Geom_TrimmedCurve))) {
      Handle(Geom_TrimmedCurve) tc =
        Handle(Geom_TrimmedCurve)::DownCast(c3d1);
      c3d1 = tc->BasisCurve();
    }
    while(c3d2->IsKind(STANDARD_TYPE(Geom_TrimmedCurve))) {
      Handle(Geom_TrimmedCurve) tc =
        Handle(Geom_TrimmedCurve)::DownCast(c3d2);
      c3d2 = tc->BasisCurve();
    }
    if( c3d1->IsKind(STANDARD_TYPE(Geom_Line)) && c3d2->IsKind(STANDARD_TYPE(Geom_Line)) ) {
      Handle(Geom_Line) L1 = Handle(Geom_Line)::DownCast(c3d1);
      Handle(Geom_Line) L2 = Handle(Geom_Line)::DownCast(c3d2);
      gp_Dir Dir1 = L1->Position().Direction();
      gp_Dir Dir2 = L2->Position().Direction();
      if(!Dir1.IsParallel(Dir2,theAngTol))  
        IsUnionOfLinesPossible = Standard_False;
    }
    else
      IsUnionOfLinesPossible = Standard_False;
    if( c3d1->IsKind(STANDARD_TYPE(Geom_Circle)) && c3d2->IsKind(STANDARD_TYPE(Geom_Circle)) ) {
      Handle(Geom_Circle) C1 = Handle(Geom_Circle)::DownCast(c3d1);
      Handle(Geom_Circle) C2 = Handle(Geom_Circle)::DownCast(c3d2);
      gp_Pnt P01 = C1->Location();
      gp_Pnt P02 = C2->Location();
      if (P01.Distance(P02) > Precision::Confusion())
        IsUnionOfCirclesPossible = Standard_False;

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::P01 = " << std::to_string(P01.X()) << " " << std::to_string(P01.Y()) << " " << std::to_string(P01.Z()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::P02 = " << std::to_string(P02.X()) << " " << std::to_string(P02.Y()) << " " << std::to_string(P02.Z()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::IsUnionOfCirclesPossible = " << std::to_string(IsUnionOfCirclesPossible);
      }
    }
    else
      IsUnionOfCirclesPossible = Standard_False;
  }
  if (IsUnionOfLinesPossible && IsUnionOfCirclesPossible)
    return Standard_False;

  //union of lines is possible
  if (IsUnionOfLinesPossible)
  {
    TopoDS_Vertex V[2];
    V[0] = sae.FirstVertex(TopoDS::Edge(theChain.First()));
    gp_Pnt PV1 = BRep_Tool::Pnt(V[0]);
    V[1] = sae.LastVertex(TopoDS::Edge(theChain.Last()));
    gp_Pnt PV2 = BRep_Tool::Pnt(V[1]);

    if (isDraw)
    {
      //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV1_toler = " << std::to_string(BRep_Tool::Tolerance(V[0])) << std::endl;
      //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV2_toler = " << std::to_string(BRep_Tool::Tolerance(V[1])) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV1 = " << std::to_string(PV1.X()) << " " << std::to_string(PV1.Y()) << " " << std::to_string(PV1.Z()) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV2 = " << std::to_string(PV2.X()) << " " << std::to_string(PV2.Y()) << " " << std::to_string(PV2.Z()) << std::endl;
    }

    gp_Vec Vec(PV1, PV2);
    if (isSafeInputMode) {
      for (int k = 0; k < 2; k++) {
        if (!theContext->IsRecorded(V[k])) {
          TopoDS_Vertex Vcopy = TopoDS::Vertex(V[k].EmptyCopied());
          theContext->Replace(V[k], Vcopy);
          V[k] = Vcopy;
        }
        else
          V[k] = TopoDS::Vertex(theContext->Apply(V[k]));
      }
    }
    Handle(Geom_Line) L = new Geom_Line(gp_Ax1(PV1,Vec));
    Standard_Real dist = PV1.Distance(PV2);
    Handle(Geom_TrimmedCurve) tc = new Geom_TrimmedCurve(L,0.0,dist);
    TopoDS_Edge E;
    B.MakeEdge (E, tc ,Precision::Confusion());
    B.Add (E,V[0]);  B.Add (E,V[1]);
    B.UpdateVertex(V[0], 0., E, 0.);
    B.UpdateVertex(V[1], dist, E, 0.);
    OutEdge = E;
    return Standard_True;
  }

  if (IsUnionOfCirclesPossible)
  {
    double f,l;
    TopoDS_Edge FE = TopoDS::Edge(theChain.First());
    Handle(Geom_Curve) c3d = BRep_Tool::Curve(FE,f,l);

    while(c3d->IsKind(STANDARD_TYPE(Geom_TrimmedCurve))) {
      Handle(Geom_TrimmedCurve) tc =
        Handle(Geom_TrimmedCurve)::DownCast(c3d);
      c3d = tc->BasisCurve();
    }
    Handle(Geom_Circle) Cir = Handle(Geom_Circle)::DownCast(c3d);

    TopoDS_Vertex V[2];
    V[0] = sae.FirstVertex(FE);
    V[1] = sae.LastVertex(TopoDS::Edge(theChain.Last()));

    if (isDraw)
    {
      gp_Pnt PV1 = BRep_Tool::Pnt(V[0]);
      gp_Pnt PV2 = BRep_Tool::Pnt(V[1]);

      //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV1_toler = " << std::to_string(BRep_Tool::Tolerance(V[0])) << std::endl;
      //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV2_toler = " << std::to_string(BRep_Tool::Tolerance(V[1])) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV1 = " << std::to_string(PV1.X()) << " " << std::to_string(PV1.Y()) << " " << std::to_string(PV1.Z()) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV2 = " << std::to_string(PV2.X()) << " " << std::to_string(PV2.Y()) << " " << std::to_string(PV2.Z()) << std::endl;
    }

    TopoDS_Edge E;
    if (V[0].IsSame(V[1])) {
      // closed chain
      BRepAdaptor_Curve adef(FE);
      Handle(Geom_Circle) Cir1;
      double FP, LP;
      if ( FE.Orientation() == TopAbs_FORWARD)
      {
        FP = adef.FirstParameter();
        LP = adef.LastParameter();
      }
      else
      {
        FP = adef.LastParameter();
        LP = adef.FirstParameter();
      }

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::FP = " << std::to_string(FP) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::LP = " << std::to_string(LP) << std::endl;
      }

      if (Abs(FP) < Precision::PConfusion())
      {
        B.MakeEdge (E,Cir, Precision::Confusion());
        B.Add(E,V[0]);
        B.Add(E,V[1]);
        E.Orientation(FE.Orientation());
      }
      else
      {
        GC_MakeCircle MC1 (adef.Value(FP), adef.Value((FP + LP) * 0.5), adef.Value(LP));
        if (MC1.IsDone())
          Cir1 = MC1.Value();
        else
          return Standard_False;
        B.MakeEdge (E, Cir1, Precision::Confusion());
        B.Add(E,V[0]);
        B.Add(E,V[1]);
      }
    }
    else {
      if (isSafeInputMode) {
        for (int k = 0; k < 2; k++) {
          if (!theContext->IsRecorded(V[k])) {
            TopoDS_Vertex Vcopy = TopoDS::Vertex(V[k].EmptyCopied());
            theContext->Replace(V[k], Vcopy);
            V[k] = Vcopy;
          }
          else
            V[k] = TopoDS::Vertex(theContext->Apply(V[k]));
        }
      }
      gp_Pnt PV1 = BRep_Tool::Pnt(V[0]);
      gp_Pnt PV2 = BRep_Tool::Pnt(V[1]);

      TopoDS_Vertex VM = sae.LastVertex(FE);
      gp_Pnt PVM = BRep_Tool::Pnt(VM);
      GC_MakeCircle MC (PV1,PVM,PV2);
      Handle(Geom_Circle) C = MC.Value();
      gp_Pnt P0 = C->Location();

      if (isDraw)
      {
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV1_toler = " << std::to_string(BRep_Tool::Tolerance(V[0])) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV2_toler = " << std::to_string(BRep_Tool::Tolerance(V[1])) << std::endl;
        //std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PVM_toler = " << std::to_string(BRep_Tool::Tolerance(VM)) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV1 = " << std::to_string(PV1.X()) << " " << std::to_string(PV1.Y()) << " " << std::to_string(PV1.Z()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PV2 = " << std::to_string(PV2.X()) << " " << std::to_string(PV2.Y()) << " " << std::to_string(PV2.Z()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::P0 = " << std::to_string(P0.X()) << " " << std::to_string(P0.Y()) << " " << std::to_string(P0.Z()) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::PVM = " << std::to_string(PVM.X()) << " " << std::to_string(PVM.Y()) << " " << std::to_string(PVM.Z()) << std::endl;
      }

      gp_Dir D1(gp_Vec(P0,PV1));
      gp_Dir D2(gp_Vec(P0,PV2));
      Standard_Real fpar = C->XAxis().Direction().Angle(D1);
      if(fabs(fpar)>Precision::Confusion()) {
        // check orientation
        gp_Dir ND =  C->XAxis().Direction().Crossed(D1);
        if(ND.IsOpposite(C->Axis().Direction(),Precision::Confusion())) {
          fpar = -fpar;
        }
      }
      Standard_Real lpar = C->XAxis().Direction().Angle(D2);

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::lpar = " << std::to_string(lpar) << std::endl;
      }

      if(fabs(lpar)>Precision::Confusion()) {

        // check orientation
        gp_Dir C_XAxis = C->XAxis().Direction();
        const double ang = C_XAxis.Angle(D2);
        //
        if ( Abs(ang) > Precision::Angular() && Abs(ang - M_PI) > Precision::Angular() )
        {
          gp_Dir ND = C_XAxis.Crossed(D2);
          if ( ND.IsOpposite( C->Axis().Direction(), Precision::Confusion() ) )
          {
            lpar = -lpar;
          }
        }
        else
        {
          return false;
        }
      }

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::lpar = " << std::to_string(lpar) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::fpar = " << std::to_string(fpar) << std::endl;
      }

      if (lpar < fpar) lpar += 2*M_PI;

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::lpar = " << std::to_string(lpar) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "MergeSubSeq::fpar = " << std::to_string(fpar) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << std::endl;
      }

      Handle(Geom_TrimmedCurve) tc = new Geom_TrimmedCurve(C,fpar,lpar);
      B.MakeEdge (E,tc,Precision::Confusion());
      B.Add(E,V[0]);
      B.Add(E,V[1]);
      B.UpdateVertex(V[0], fpar, E, 0.);
      B.UpdateVertex(V[1], lpar, E, 0.);
    }
    OutEdge = E;
    return Standard_True;
  }
  if (theChain.Length() > 1 && ConcatBSplines) {
    // second step: union edges with various curves
    // skl for bug 0020052 from Mantis: perform such unions
    // only if curves are bspline or bezier

    TopoDS_Vertex VF = sae.FirstVertex(TopoDS::Edge(theChain.First()));
    TopoDS_Vertex VL = sae.LastVertex(TopoDS::Edge(theChain.Last()));
    Standard_Boolean NeedUnion = Standard_True;
    for(j = 1; j <= theChain.Length(); j++) {
      TopoDS_Edge edge = TopoDS::Edge(theChain.Value(j));
      TopLoc_Location Loc;
      Handle(Geom_Curve) c3d = BRep_Tool::Curve(edge,Loc,fp1,lp1);
      if(c3d.IsNull()) continue;
      while(c3d->IsKind(STANDARD_TYPE(Geom_TrimmedCurve))) {
        Handle(Geom_TrimmedCurve) tc =
          Handle(Geom_TrimmedCurve)::DownCast(c3d);
        c3d = tc->BasisCurve();
      }
      if( ( c3d->IsKind(STANDARD_TYPE(Geom_BSplineCurve)) ||
            c3d->IsKind(STANDARD_TYPE(Geom_BezierCurve)) ) ) continue;
      NeedUnion = Standard_False;
      break;
    }
    if(NeedUnion) {
#ifdef OCCT_DEBUG
      std::cout << std::fixed << std::setprecision(8)<<"can not make analitical union => make approximation"<<std::endl;
#endif
      TopoDS_Edge E = GlueEdgesWithPCurves(theChain, VF, VL);
      OutEdge = E;
      return Standard_True;
    }
    else {
#ifdef OCCT_DEBUG
      std::cout << std::fixed << std::setprecision(8)<<"can not make approximation for such types of curves"<<std::endl;
#endif
      return Standard_False;
    }
  }

  return Standard_False;
}

//=======================================================================
//function : IsMergingPossible
//purpose  : Checks if merging of two edges is possible
//=======================================================================

static Standard_Boolean IsMergingPossible(const TopoDS_Edge& edge1, const TopoDS_Edge& edge2, 
                                          double theAngTol, double theLinTol, 
                                          const TopTools_MapOfShape& AvoidEdgeVrt, const bool theLineDirectionOk,
                                          const gp_Pnt& theFirstPoint, const gp_Vec& theDirectionVec,
                                          const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
  bool isDraw)
{
  Standard_Boolean IsDegE1 = BRep_Tool::Degenerated(edge1);
  Standard_Boolean IsDegE2 = BRep_Tool::Degenerated(edge2);

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::IsDegE1 = " << std::to_string(IsDegE1) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::IsDegE2 = " << std::to_string(IsDegE2) << std::endl;
  }
  
  if (IsDegE1 && IsDegE2)
  {
    //Find connstion point in 2d
    TopoDS_Face CommonFace;
    Standard_Real MinSqDist;
    TopAbs_Orientation OrOfE1OnFace, OrOfE2OnFace;
    Standard_Integer IndOnE1, IndOnE2;
    gp_Pnt2d PointsOnEdge1 [2], PointsOnEdge2 [2];
    if (!FindClosestPoints(edge1, edge2, theVFmap, CommonFace,
                           MinSqDist, OrOfE1OnFace, OrOfE2OnFace,
                           IndOnE1, IndOnE2, PointsOnEdge1, PointsOnEdge2))
      return Standard_False;

    if (isDraw)
    {
      std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::PointsOnEdge1_0 = " << std::to_string(PointsOnEdge1[0].X()) << " " << std::to_string(PointsOnEdge1[0].Y()) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::PointsOnEdge1_1 = " << std::to_string(PointsOnEdge1[1].X()) << " " << std::to_string(PointsOnEdge1[1].Y()) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::PointsOnEdge2_0 = " << std::to_string(PointsOnEdge2[0].X()) << " " << std::to_string(PointsOnEdge2[0].Y()) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::PointsOnEdge2_1 = " << std::to_string(PointsOnEdge2[1].X()) << " " << std::to_string(PointsOnEdge2[1].Y()) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::MinSqDist = " << std::to_string(MinSqDist) << std::endl;
    }
    
    if (MinSqDist <= Precision::SquareConfusion())
      return Standard_True;
    
    return Standard_False;
  }
  else if (IsDegE1 || IsDegE2)
    return Standard_False;
  
  TopoDS_Vertex CV = TopExp::LastVertex(edge1, Standard_True);
  if (CV.IsNull() || AvoidEdgeVrt.Contains(CV))
    return Standard_False;

  BRepAdaptor_Curve ade1(edge1);
  BRepAdaptor_Curve ade2(edge2);

  GeomAbs_CurveType t1 = ade1.GetType();
  GeomAbs_CurveType t2 = ade2.GetType();

  if( t1 == GeomAbs_Circle && t2 == GeomAbs_Circle)
  {
    if (ade1.Circle().Location().Distance(ade2.Circle().Location()) > Precision::Confusion())
      return Standard_False;
  }

  if( ( (t1 != GeomAbs_BezierCurve && t1 != GeomAbs_BSplineCurve) ||
      (t2 != GeomAbs_BezierCurve && t2 != GeomAbs_BSplineCurve)) && t1 != t2)
    return Standard_False;

  gp_Vec Diff1, Diff2;
  gp_Pnt P1, P2;
  if (edge1.Orientation() == TopAbs_FORWARD)
    ade1.D1(ade1.LastParameter(), P1, Diff1);
  else
  {
    ade1.D1(ade1.FirstParameter(), P1, Diff1);
    Diff1 = -Diff1;
  }

  if (edge2.Orientation() == TopAbs_FORWARD)
    ade2.D1(ade2.FirstParameter(), P2, Diff2);
  else
  {
    ade2.D1(ade2.LastParameter(), P2, Diff2);
    Diff2 = -Diff2;
  }

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::Diff1 = " << std::to_string(Diff1.X()) << " " << std::to_string(Diff1.Y()) << " " << std::to_string(Diff1.Z()) << std::endl;
    std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::Diff2 = " << std::to_string(Diff2.X()) << " " << std::to_string(Diff2.Y()) << " " << std::to_string(Diff2.Z()) << std::endl;
  }

  if (Diff1.Angle(Diff2) > theAngTol)
    return Standard_False;

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "IsMergingPossible::Angle = " << std::to_string(Diff1.Angle(Diff2)) << std::endl;
  }

  if (theLineDirectionOk && t2 == GeomAbs_Line)
  {
    // Check that the accumulated deflection does not exceed the linear tolerance
    Standard_Real aLast = (edge2.Orientation() == TopAbs_FORWARD) ?
      ade2.LastParameter() : ade2.FirstParameter();
    gp_Vec aCurV(theFirstPoint, ade2.Value(aLast));
    Standard_Real aDD = theDirectionVec.CrossSquareMagnitude(aCurV);
    if (aDD > theLinTol*theLinTol)
      return Standard_False;

    // Check that the accumulated angle does not exceed the angular tolerance.
    // For symmetry, check the angle between vectors of:
    // - first edge and resulting curve, and
    // - the last edge and resulting curve.
    if (theDirectionVec.Angle(aCurV) > theAngTol || Diff2.Angle(aCurV) > theAngTol)
      return Standard_False;
  }

  return Standard_True;
}

//=======================================================================
//function : GetLineEdgePoints
//purpose  : 
//=======================================================================
static Standard_Boolean GetLineEdgePoints(const TopoDS_Edge& theInpEdge, gp_Pnt& theFirstPoint, gp_Vec& theDirectionVec)
{
  double f, l;
  Handle(Geom_Curve) aCur = BRep_Tool::Curve(theInpEdge, f, l);
  if(aCur.IsNull()) 
    return Standard_False;

  Handle(Geom_TrimmedCurve) aTC = Handle(Geom_TrimmedCurve)::DownCast(aCur);
  if (!aTC.IsNull())
    aCur = aTC->BasisCurve();

  if (aCur->DynamicType() != STANDARD_TYPE(Geom_Line))
    return Standard_False;

  if (theInpEdge.Orientation() == TopAbs_REVERSED) {
    Standard_Real tmp = f;
    f = l;
    l = tmp;
  }
  theFirstPoint = aCur->Value(f);
  gp_Pnt aLP = aCur->Value(l);
  theDirectionVec = aLP.XYZ().Subtracted(theFirstPoint.XYZ());
  theDirectionVec.Normalize();
  return Standard_True;
}

//=======================================================================
//function : GenerateSubSeq
//purpose  : Generates sub-sequences of edges from sequence of edges
//Edges from each subsequences can be merged into the one edge  
//=======================================================================

static void GenerateSubSeq (const TopTools_SequenceOfShape& anInpEdgeSeq,
                            NCollection_Sequence<SubSequenceOfEdges>& SeqOfSubSeqOfEdges,
                            Standard_Boolean IsClosed, double theAngTol, double theLinTol, 
                            const TopTools_MapOfShape& AvoidEdgeVrt,
                            const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
  bool isDraw)
{
  Standard_Boolean isOk = Standard_False;
  TopoDS_Edge edge1, edge2;

  SubSequenceOfEdges SubSeq;
  TopoDS_Edge RefEdge = TopoDS::Edge(anInpEdgeSeq(1));
  SubSeq.SeqsEdges.Append(RefEdge);
  SeqOfSubSeqOfEdges.Append(SubSeq);

  gp_Pnt aFirstPoint;
  gp_Vec aDirectionVec;
  Standard_Boolean isLineDirectionOk = GetLineEdgePoints(RefEdge, aFirstPoint, aDirectionVec);  
  
  for (int i = 1; i < anInpEdgeSeq.Length(); i++)
  {
    edge1 = TopoDS::Edge(anInpEdgeSeq(i));
    edge2 = TopoDS::Edge(anInpEdgeSeq(i+1));
    isOk = IsMergingPossible(edge1, edge2, theAngTol, theLinTol,
                             AvoidEdgeVrt, isLineDirectionOk, aFirstPoint, aDirectionVec, theVFmap, isDraw);
    if (!isOk)
    {
      SubSequenceOfEdges aSubSeq;
      aSubSeq.SeqsEdges.Append(edge2);
      SeqOfSubSeqOfEdges.Append(aSubSeq);
      isLineDirectionOk = GetLineEdgePoints(edge2, aFirstPoint, aDirectionVec);
    }
    else
      SeqOfSubSeqOfEdges.ChangeLast().SeqsEdges.Append(edge2);
  }
  /// check first and last chain segments
  if (IsClosed && SeqOfSubSeqOfEdges.Length() > 1)
  {
    edge1 = TopoDS::Edge(anInpEdgeSeq.Last());
    edge2 = TopoDS::Edge(anInpEdgeSeq.First());
    if (IsMergingPossible(edge1, edge2, theAngTol, theLinTol,
                          AvoidEdgeVrt, Standard_False, aFirstPoint, aDirectionVec, theVFmap, isDraw))
    {
      SeqOfSubSeqOfEdges.ChangeLast().SeqsEdges.Append(SeqOfSubSeqOfEdges.ChangeFirst().SeqsEdges);
      SeqOfSubSeqOfEdges.Remove(1);
    }
  }
}

//=======================================================================
//function : MergeEdges
//purpose  : auxilary
//=======================================================================
static Standard_Boolean MergeEdges(TopTools_SequenceOfShape& SeqEdges,
                                   const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
                                   const Standard_Real theAngTol,
                                   const Standard_Real theLinTol,
                                   const Standard_Boolean ConcatBSplines,
                                   const Standard_Boolean isSafeInputMode,
                                   Handle(ShapeBuild_ReShape)& theContext,
                                   NCollection_Sequence<SubSequenceOfEdges>& SeqOfSubSeqOfEdges,
                                   const TopTools_MapOfShape& NonMergVrt,
  bool isDraw)
{
  TopTools_IndexedDataMapOfShapeListOfShape aMapVE;
  Standard_Integer j;
  TopTools_MapOfShape VerticesToAvoid;
  const Standard_Integer aNbE = SeqEdges.Length();
  for (j = 1; j <= aNbE; j++)
  {
    TopoDS_Edge anEdge = TopoDS::Edge(SeqEdges(j));
    // fill in the map V-E
    for (TopoDS_Iterator it(anEdge.Oriented(TopAbs_FORWARD)); it.More(); it.Next())
    {
      TopoDS_Shape aV = it.Value();
      if (aV.Orientation() == TopAbs_FORWARD || aV.Orientation() == TopAbs_REVERSED)
      {
        if (!aMapVE.Contains(aV))
          aMapVE.Add(aV, TopTools_ListOfShape());
        aMapVE.ChangeFromKey(aV).Append(anEdge);
      }
    }
  }
  VerticesToAvoid.Unite(NonMergVrt);

  // do loop while there are unused edges
  TopTools_MapOfShape aUsedEdges;

  for (Standard_Integer iE = 1; iE <= aNbE; ++iE)
  {
    TopoDS_Edge edge = TopoDS::Edge (SeqEdges (iE));
    if (!aUsedEdges.Add (edge))
      continue;

    // make chain for unite
    TopTools_SequenceOfShape aChain;
    aChain.Append(edge);
    TopoDS_Vertex V[2];
    TopExp::Vertices(edge, V[0], V[1], Standard_True);

    // connect more edges to the chain in both directions
    for (j = 0; j < 2; j++)
    {
      Standard_Boolean isAdded = Standard_True;
      while (isAdded)
      {
        if (isDraw)
        {
          gp_Pnt v0Pnt = BRep_Tool::Pnt(V[0]);
          gp_Pnt v1Pnt = BRep_Tool::Pnt(V[1]);
          //std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v0Pnt_toler = " << std::to_string(BRep_Tool::Tolerance(V[0])) << std::endl;
          //std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v1Pnt_toler = " << std::to_string(BRep_Tool::Tolerance(V[1])) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v0Pnt = " << std::to_string(v0Pnt.X()) << " " << std::to_string(v0Pnt.Y()) << " " << std::to_string(v0Pnt.Z()) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v1Pnt = " << std::to_string(v1Pnt.X()) << " " << std::to_string(v1Pnt.Y()) << " " << std::to_string(v1Pnt.Z()) << std::endl;
        }

        isAdded = Standard_False;
        if (V[j].IsNull())
          break;
        const TopTools_ListOfShape& aLE = aMapVE.FindFromKey(V[j]);
        for (TopTools_ListIteratorOfListOfShape itL(aLE); itL.More(); itL.Next())
        {
          edge = TopoDS::Edge(itL.Value());
          if (!aUsedEdges.Contains(edge))
          {
            TopoDS_Vertex V2[2];
            TopExp::Vertices(edge, V2[0], V2[1], Standard_True);
            if (isDraw)
            {
              gp_Pnt v0Pnt = BRep_Tool::Pnt(V2[0]);
              gp_Pnt v1Pnt = BRep_Tool::Pnt(V2[1]);
              //std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v2_0Pnt_toler = " << std::to_string(BRep_Tool::Tolerance(V2[0])) << std::endl;
              //std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v2_1Pnt_toler = " << std::to_string(BRep_Tool::Tolerance(V2[1])) << std::endl;
              std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v2_0Pnt = " << std::to_string(v0Pnt.X()) << " " << std::to_string(v0Pnt.Y()) << " " << std::to_string(v0Pnt.Z()) << std::endl;
              std::cout << std::fixed << std::setprecision(8) << "MergeEdges::v2_1Pnt = " << std::to_string(v1Pnt.X()) << " " << std::to_string(v1Pnt.Y()) << " " << std::to_string(v1Pnt.Z()) << std::endl;
            }

            // the neighboring edge must have V[j] reversed and located on the opposite end
            if (V2[1 - j].IsEqual(V[j].Reversed()))
            {
              if (j == 0)
                aChain.Prepend(edge);
              else
                aChain.Append(edge);
              aUsedEdges.Add(edge);
              V[j] = V2[j];
              isAdded = Standard_True;
              break;
            }
          }
        }
      }
    }

    if (aChain.Length() < 2)
      continue;

    Standard_Boolean IsClosed = Standard_False;
    if (V[0].IsSame ( V[1] ))
      IsClosed = Standard_True;

    if (isDraw)
    {
      std::cout << std::fixed << std::setprecision(8) << "MergeEdges::IsClosed = " << std::to_string(IsClosed) << std::endl;
    }

    // split chain by vertices at which merging is not possible
    NCollection_Sequence<SubSequenceOfEdges> aOneSeq;
    GenerateSubSeq(aChain, aOneSeq, IsClosed, theAngTol, theLinTol, VerticesToAvoid, theVFmap, isDraw);

    // put sub-chains in the result
    SeqOfSubSeqOfEdges.Append(aOneSeq);
  }

  for (int i = 1; i <= SeqOfSubSeqOfEdges.Length(); i++)
  {
    TopoDS_Edge UE;
    if (SeqOfSubSeqOfEdges(i).SeqsEdges.Length() < 2)
      continue;
    if (MergeSubSeq(SeqOfSubSeqOfEdges(i).SeqsEdges, theVFmap,
                    UE, theAngTol, 
                    ConcatBSplines, isSafeInputMode, theContext, isDraw))
      SeqOfSubSeqOfEdges(i).UnionEdges = UE;
    else
    {
      return false;
    }
  }
  return Standard_True;
}

//=======================================================================
//function : MergeSeq
//purpose  : Tries to unify the sequence of edges with the set of
//           another edges which lies on the same geometry
//=======================================================================
static Standard_Boolean MergeSeq (TopTools_SequenceOfShape& SeqEdges,
                                  const TopTools_IndexedDataMapOfShapeListOfShape& theVFmap,
                                  const Standard_Real theAngTol,
                                  const Standard_Real theLinTol,
                                  const Standard_Boolean ConcatBSplines,
                                  const Standard_Boolean isSafeInputMode,
                                  Handle(ShapeBuild_ReShape)& theContext,
                                  const TopTools_MapOfShape& nonMergVert,
  bool isDraw)
{
  NCollection_Sequence<SubSequenceOfEdges> SeqOfSubsSeqOfEdges;
  if (MergeEdges(SeqEdges, theVFmap, theAngTol, theLinTol, ConcatBSplines, isSafeInputMode,
                 theContext, SeqOfSubsSeqOfEdges, nonMergVert, isDraw))
  {
    TopoDS_Compound comp;
    BRep_Builder().MakeCompound(comp);
    for (Standard_Integer i = 1; i <= SeqOfSubsSeqOfEdges.Length(); i++ )
    {
      if (SeqOfSubsSeqOfEdges(i).UnionEdges.IsNull())
        continue;

      theContext->Merge(SeqOfSubsSeqOfEdges(i).SeqsEdges,
        SeqOfSubsSeqOfEdges(i).UnionEdges);

      BRep_Builder().Add(comp, SeqOfSubsSeqOfEdges(i).UnionEdges);
    }

    //BRepTools::Write(comp, "/smru/data/sheet-metal/avn/MergeSeq_SeqOfSubsSeqOfEdges_UnionEdges.brep");
    //BRepTools::Write(comp, "C:/Users/Admin/Documents/work/model/cnc/local/MergeSeq_SeqOfSubsSeqOfEdges_UnionEdges.brep");
    return Standard_True;
  }
  return Standard_False;
}

//=======================================================================
//function : CheckSharedVertices
//purpose  : Checks the sequence of edges on the presence of shared vertex 
//=======================================================================

static void CheckSharedVertices(const TopTools_SequenceOfShape& theSeqEdges, 
                                const TopTools_IndexedDataMapOfShapeListOfShape& theMapEdgesVertex,
                                const TopTools_MapOfShape& theMapKeepShape,
                                TopTools_MapOfShape& theShareVertMap)
{
  ShapeAnalysis_Edge sae;
  TopTools_SequenceOfShape SeqVertexes;
  TopTools_MapOfShape MapVertexes;
  for (Standard_Integer k = 1; k <= theSeqEdges.Length(); k++ )
  {
    TopoDS_Vertex aV1 = sae.FirstVertex(TopoDS::Edge(theSeqEdges(k)));
    TopoDS_Vertex aV2 = sae.LastVertex(TopoDS::Edge(theSeqEdges(k)));
    if (!MapVertexes.Add(aV1))
      SeqVertexes.Append(aV1);
    if (!MapVertexes.Add(aV2))
      SeqVertexes.Append(aV2);
  }

  for (Standard_Integer k = 1; k <= SeqVertexes.Length()/* && !IsSharedVertexPresent*/; k++ )
  {
    const TopTools_ListOfShape& ListEdgesV1 = theMapEdgesVertex.FindFromKey(SeqVertexes(k));
    if (ListEdgesV1.Extent() > 2 || theMapKeepShape.Contains(SeqVertexes(k)))
      theShareVertMap.Add(SeqVertexes(k));
  }
  //return theShareVertMap.IsEmpty() ? false : true;
}

//=======================================================================
//function : CheckClosedContours
//purpose  : Checks if all faces of the passed shape have closed contours.
//=======================================================================

static bool CheckClosedContours(const TopoDS_Shape& shape,
  bool isDraw)
{
  asiAlgo_CheckValidity checker;

  // Check each face individually.
  bool isOk = true;
  //
  for ( TopExp_Explorer exp(shape, TopAbs_FACE); exp.More(); exp.Next() )
  {
    const TopoDS_Face& face = TopoDS::Face( exp.Current() );

    // Set default tolerance.
    double locTolerance = checker.MaxTolerance(face)*5.0;

    if (isDraw)
    {
      std::cout << std::fixed << std::setprecision(8) << "CheckClosedContours::locTolerance = " << std::to_string(locTolerance) << std::endl;
    }

    // Check closeness.
    if ( !checker.HasAllClosedWires(face, locTolerance) )
    {
      isOk = false;
      break;
    }
  }

  if (isDraw)
  {
    std::cout << std::fixed << std::setprecision(8) << "CheckClosedContours::isOk = " << std::to_string(isOk) << std::endl;
  }

  return isOk;
}

//=======================================================================
//function : asiAlgo_UnifySameDomain
//purpose  : Constructor
//=======================================================================

asiAlgo_UnifySameDomain::asiAlgo_UnifySameDomain(ActAPI_ProgressEntry progress,
                                                             ActAPI_PlotterEntry  plotter)
  : ActAPI_IAlgorithm(progress, plotter),
    myLinTol(Precision::Confusion()),
    myAngTol(Precision::Angular()),
    myUnifyFaces(Standard_True),
    myUnifyEdges (Standard_True),
    myConcatBSplines (Standard_False),
    myAllowInternal (Standard_False),
    mySafeInputMode(Standard_True),
    myProtectionMode(Standard_False),
    myFailed (Standard_False),
    myHistory(new BRepTools_History)
{
  myContext = new ShapeBuild_ReShape;
}

//=======================================================================
//function : asiAlgo_UnifySameDomain
//purpose  : Constructor
//=======================================================================

asiAlgo_UnifySameDomain::asiAlgo_UnifySameDomain(const TopoDS_Shape&    aShape,
                                                             const Standard_Boolean UnifyEdges,
                                                             const Standard_Boolean UnifyFaces,
                                                             const Standard_Boolean ConcatBSplines,
                                                             ActAPI_ProgressEntry   progress,
                                                             ActAPI_PlotterEntry    plotter)
  : ActAPI_IAlgorithm(progress, plotter),
    myInitShape (aShape),
    myLinTol(Precision::Confusion()),
    myAngTol(Precision::Angular()),
    myUnifyFaces(UnifyFaces),
    myUnifyEdges (UnifyEdges),
    myConcatBSplines (ConcatBSplines),
    myAllowInternal (Standard_False),
    mySafeInputMode (Standard_True),
    myProtectionMode(Standard_False),
    myShape (aShape),
    myFailed (Standard_False),
    myHistory(new BRepTools_History)
{
  myContext = new ShapeBuild_ReShape;
}

//=======================================================================
//function : Initialize
//purpose  : 
//=======================================================================

void asiAlgo_UnifySameDomain::Initialize(const TopoDS_Shape& aShape,
                                              const Standard_Boolean UnifyEdges,
                                              const Standard_Boolean UnifyFaces,
                                              const Standard_Boolean ConcatBSplines)
{
  myInitShape = aShape;
  myShape = aShape;
  myUnifyEdges = UnifyEdges;
  myUnifyFaces = UnifyFaces;
  myConcatBSplines = ConcatBSplines;

  myContext->Clear();
  myKeepShapes.Clear();
  myHistory->Clear();
}

//=======================================================================
//function : AllowInternalEdges
//purpose  : 
//=======================================================================

void asiAlgo_UnifySameDomain::AllowInternalEdges (const Standard_Boolean theValue)
{
  myAllowInternal = theValue;
}

//=======================================================================
//function : SetSafeInputMode
//purpose  : 
//=======================================================================

void asiAlgo_UnifySameDomain::SetSafeInputMode(Standard_Boolean theValue)
{
  mySafeInputMode = theValue;
}

//=======================================================================
//function : KeepShape
//purpose  : 
//=======================================================================

void asiAlgo_UnifySameDomain::KeepShape(const TopoDS_Shape& theShape)
{
  if (theShape.ShapeType() == TopAbs_EDGE || theShape.ShapeType() == TopAbs_VERTEX)
    myKeepShapes.Add(theShape);
}

//=======================================================================
//function : KeepShapes
//purpose  : 
//=======================================================================

void asiAlgo_UnifySameDomain::KeepShapes(const TopTools_MapOfShape& theShapes)
{
  for (TopTools_MapIteratorOfMapOfShape it(theShapes); it.More(); it.Next()) {
    if (it.Value().ShapeType() == TopAbs_EDGE || it.Value().ShapeType() == TopAbs_VERTEX)
      myKeepShapes.Add(it.Value());
  }
}

//=======================================================================
//function : UnifyFaces
//purpose  : 
//=======================================================================

void asiAlgo_UnifySameDomain::UnifyFaces()
{
  // creating map of edge faces for the whole shape
  TopTools_IndexedDataMapOfShapeListOfShape aGMapEdgeFaces;
  TopExp::MapShapesAndAncestors(myShape, TopAbs_EDGE, TopAbs_FACE, aGMapEdgeFaces);
  
  // unify faces in each shell separately
  TopExp_Explorer exps;
  for (exps.Init(myShape, TopAbs_SHELL); exps.More(); exps.Next())
  {
    IntUnifyFaces(exps.Current(), aGMapEdgeFaces);

    if ( myFailed )
      return;
  }

  // gather all faces out of shells in one compound and unify them at once
  BRep_Builder aBB;
  TopoDS_Compound aCmp;
  aBB.MakeCompound(aCmp);
  Standard_Integer nbf = 0;
  for (exps.Init(myShape, TopAbs_FACE, TopAbs_SHELL); exps.More(); exps.Next(), nbf++)
    aBB.Add(aCmp, exps.Current());

  if (nbf > 0)
    IntUnifyFaces(aCmp, aGMapEdgeFaces);
  
  myShape = myContext->Apply(myShape);
}

//=======================================================================
//function : SetFixWireModes
//purpose  : 
//=======================================================================

static void SetFixWireModes(ShapeFix_Face& theSff)
{
  Handle(ShapeFix_Wire) aFixWire = theSff.FixWireTool();
  aFixWire->FixSelfIntersectionMode() = 0;
  aFixWire->FixNonAdjacentIntersectingEdgesMode() = 0;
  aFixWire->FixLackingMode() = 0;
  aFixWire->FixNotchedEdgesMode() = 0;
  aFixWire->ModifyTopologyMode() = Standard_False;
  aFixWire->ModifyRemoveLoopMode() = 0;
  aFixWire->FixGapsByRangesMode() = Standard_False;
  aFixWire->FixSmallMode() = 0;
}

//=======================================================================
//function : IntUnifyFaces
//purpose  : 
//=======================================================================

bool asiAlgo_UnifySameDomain::IntUnifyFaces(const TopoDS_Shape&                        theInpShape,
                                                  TopTools_IndexedDataMapOfShapeListOfShape& theGMapEdgeFaces)
{
  // creating map of edge faces for the shape
  TopTools_IndexedDataMapOfShapeListOfShape aMapEdgeFaces;
  TopExp::MapShapesAndAncestors(theInpShape, TopAbs_EDGE, TopAbs_FACE, aMapEdgeFaces);

  // map of processed shapes
  TopTools_MapOfShape aProcessed;

  // processing each face
  int index = 0;
  TopExp_Explorer exp;
  for (exp.Init(theInpShape, TopAbs_FACE); exp.More(); exp.Next()) {

    ++index;

    TopoDS_Face aFace = TopoDS::Face(exp.Current());

    bool isDraw = false;
    if (index == 8 || index == 55)
    {
      isDraw = true;
    }

    if (aProcessed.Contains(aFace))
      continue;

    if (index == 8 || index == 55)
    {
      std::cout << std::fixed << std::setprecision(8) << std::endl;
      std::cout << std::fixed << std::setprecision(8) << "asiAlgo_UnifySameDomain::INDEX = " << std::to_string(index) << std::endl;
    }

    // Boundary edges for the new face
    TopTools_SequenceOfShape edges;

    Standard_Integer dummy;
    AddOrdinaryEdges(edges, aFace, dummy);

    // Faces to get unified with the current faces
    TopTools_SequenceOfShape faces;

    // Add the current face for unification
    faces.Append(aFace);

    // surface and location to construct result
    TopLoc_Location aBaseLocation;
    Handle(Geom_Surface) aBaseSurface = BRep_Tool::Surface(aFace,aBaseLocation);
    aBaseSurface = ClearRts(aBaseSurface);
    TopAbs_Orientation RefFaceOrientation = aFace.Orientation();

    //Take original surface
    TopoDS_Face RefFace;
    BRep_Builder BB;
    BB.MakeFace(RefFace, aBaseSurface, aBaseLocation, 0.);
    RefFace.Orientation(RefFaceOrientation);
    TopTools_MapOfShape MapEdgesWithTemporaryPCurves; //map of edges not lying on RefFace
    //these edges may be updated by temporary pcurves
    
    Standard_Real Uperiod = (aBaseSurface->IsUPeriodic())? aBaseSurface->UPeriod() : 0.;

    if (isDraw)
    {
      std::cout << std::fixed << std::setprecision(8) << "asiAlgo_UnifySameDomain::Uperiod = " << std::to_string(Uperiod) << std::endl;
    }

    // find adjacent faces to union
    Standard_Integer i;
    for (i = 1; i <= edges.Length(); i++) {
      TopoDS_Edge edge = TopoDS::Edge(edges(i));
      if (BRep_Tool::Degenerated(edge))
        continue;

      // get connectivity of the edge in the global shape
      const TopTools_ListOfShape& aGList = theGMapEdgeFaces.FindFromKey(edge);
      if (!myAllowInternal && (aGList.Extent() != 2 || myKeepShapes.Contains(edge))) {
        // non manifold case is not processed unless myAllowInternal
        continue;
      }
      //
      // Get the faces connected through the edge in the current shape
      const TopTools_ListOfShape& aList = aMapEdgeFaces.FindFromKey(edge);
      if (aList.Extent() < 2) {
        continue;
      }

      // for a planar face create and store pcurve of edge on face
      // to speed up all operations
      if (!mySafeInputMode && aBaseSurface->IsKind(STANDARD_TYPE(Geom_Plane)))
        BRepLib::BuildPCurveForEdgeOnPlane(edge, aFace);

      // get normal of the face to compare it with normals of other faces
      gp_Dir aDN1;
      //
      // take intermediate point on edge to compute the normal
      Standard_Real f, l;
      BRep_Tool::Range(edge, f, l);
      Standard_Real aTMid = (f + l) * .5;
      //
      Standard_Boolean bCheckNormals = GetNormalToSurface(aFace, edge, aTMid, aDN1, isDraw);
      //
      // Process the faces
      TopTools_ListIteratorOfListOfShape anIter(aList);
      for (; anIter.More(); anIter.Next()) {
        
        TopoDS_Face aCheckedFace = TopoDS::Face(anIter.Value());
        if (aCheckedFace.IsSame(aFace))
          continue;

        if (aProcessed.Contains(aCheckedFace))
          continue;

        if (bCheckNormals) {
          // get normal of checked face using the same parameter on edge
          gp_Dir aDN2;
          if (GetNormalToSurface(aCheckedFace, edge, aTMid, aDN2, isDraw)) {
            // and check if the adjacent faces are having approximately same normals
            Standard_Real anAngle = aDN1.Angle(aDN2);
            if (anAngle > myAngTol) {
              continue;
            }
          }
        }
        //
        if (IsSameDomain(aFace,aCheckedFace, myLinTol, myAngTol, isDraw)) {

          if (AddOrdinaryEdges(edges,aCheckedFace,dummy)) {
            // sequence edges is modified
            i = dummy;
          }

          faces.Append(aCheckedFace);
          aProcessed.Add(aCheckedFace);
          break;
        }
      }
    }

    if (faces.Length() > 1) {
      //Add correct pcurves for the reference surface to the edges of other faces

      AddPCurves(faces, RefFace, isDraw, MapEdgesWithTemporaryPCurves );
      
      // fill in the connectivity map for selected faces
      TopTools_IndexedDataMapOfShapeListOfShape aMapEF;
      for (i = 1; i <= faces.Length(); i++) {
        TopExp::MapShapesAndAncestors(faces(i), TopAbs_EDGE, TopAbs_FACE, aMapEF);
      }
      // Collect keep edges and multi-connected edges, i.e. edges that are internal to
      // the set of selected faces and have connections to other faces.
      TopTools_ListOfShape aKeepEdges;
      for (i = 1; i <= aMapEF.Extent(); i++) {
        const TopTools_ListOfShape& aLF = aMapEF(i);
        if (aLF.Extent() == 2) {
          const TopoDS_Shape& aE = aMapEF.FindKey(i);
          const TopTools_ListOfShape& aGLF = theGMapEdgeFaces.FindFromKey(aE);
          if (aGLF.Extent() > 2 || myKeepShapes.Contains(aE)) {
            aKeepEdges.Append(aE);
          }
        }
      } 
      if (!aKeepEdges.IsEmpty()) {
        if  (!myAllowInternal) {
          // Remove from the selection the faces which have no other connect edges 
          // and contain multi-connected edges and/or keep edges.
          TopTools_MapOfShape anAvoidFaces;
          TopTools_ListIteratorOfListOfShape it(aKeepEdges);
          for (; it.More(); it.Next()) {
            const TopoDS_Shape& aE = it.Value();
            const TopTools_ListOfShape& aLF = aMapEF.FindFromKey(aE);
            anAvoidFaces.Add(aLF.First());
            anAvoidFaces.Add(aLF.Last());
          }
          for (i = 1; i <= faces.Length(); i++) {
            if (anAvoidFaces.Contains(faces(i))) {
              // update the boundaries of merged area, for that
              // remove from 'edges' the edges of this face and add to 'edges' 
              // the edges of this face that were not present in 'edges' before
              Standard_Boolean hasConnectAnotherFaces = Standard_False;
              TopExp_Explorer ex(faces(i), TopAbs_EDGE);
              for (; ex.More() && !hasConnectAnotherFaces; ex.Next()) {
                TopoDS_Shape aE = ex.Current();
                const TopTools_ListOfShape& aLF = aMapEF.FindFromKey(aE);
                if (aLF.Extent() > 1) {
                  for (it.Init(aLF); it.More() && !hasConnectAnotherFaces; it.Next()) {
                    if (!anAvoidFaces.Contains(it.Value()))
                      hasConnectAnotherFaces = Standard_True;
                  }
                }
              }
              if (!hasConnectAnotherFaces) {
                AddOrdinaryEdges(edges, faces(i), dummy);
                faces.Remove(i);
                i--;
              }
            }
          }
          // check if the faces with keep edges contained in 
          // already updated the boundaries of merged area
          if (!faces.IsEmpty()) {
            TopTools_MapOfShape aMapFaces;
            for (i = 1; i <= faces.Length(); i++) {
              aMapFaces.Add(faces(i));
            }
            for (it.Init(aKeepEdges); it.More(); it.Next()) {
              const TopoDS_Shape& aE = it.Value();
              const TopTools_ListOfShape& aLF = aMapEF.FindFromKey(aE);
              if (aLF.Extent() < 2)
                continue;
              if (aMapFaces.Contains(aLF.First()) && 
                  aMapFaces.Contains(aLF.Last())) {
                for (i = 1; i <= faces.Length(); i++) {
                  if (faces(i).IsEqual(aLF.First()) ||
                      faces(i).IsEqual(aLF.Last())) {
                    AddOrdinaryEdges(edges, faces(i), dummy);
                    faces.Remove(i);
                    i--;
                  }
                }
              }
            }
          }
        } //if (!myAllowInternal)
        else { //internal edges are allowed
          // add multi-connected and keep edges as internal in new face
          TopTools_ListIteratorOfListOfShape it(aKeepEdges);
          for (; it.More(); it.Next()) {
            const TopoDS_Shape& aE = it.Value();
            edges.Append(aE.Oriented(TopAbs_INTERNAL));
          }
        }
      } //if (!aKeepEdges.IsEmpty())
    } //if (faces.Length() > 1)

    TopTools_IndexedDataMapOfShapeListOfShape aMapEF;
    for (i = 1; i <= faces.Length(); i++)
      TopExp::MapShapesAndUniqueAncestors(faces(i), TopAbs_EDGE, TopAbs_FACE, aMapEF);
    
    //Correct orientation of edges
    for (Standard_Integer ii = 1; ii <= edges.Length(); ii++)
    {
      const TopoDS_Shape& anEdge = edges (ii);
      Standard_Integer indE = aMapEF.FindIndex (anEdge);
      const TopTools_ListOfShape& aLF = aMapEF (indE);
      if (myAllowInternal &&
          myKeepShapes.Contains(anEdge) &&
          aLF.Extent() == 2)
        edges(ii).Orientation(TopAbs_INTERNAL);
      
      if (anEdge.Orientation() != TopAbs_INTERNAL)
        edges (ii) = aMapEF.FindKey (indE);
    }

    //Exclude internal edges
    TopTools_IndexedMapOfShape InternalEdges;
    Standard_Integer ind_e = 1;
    while (ind_e <= edges.Length())
    {
      const TopoDS_Shape& anEdge = edges(ind_e);
      if (anEdge.Orientation() == TopAbs_INTERNAL)
      {
        InternalEdges.Add(anEdge);
        edges.Remove(ind_e);
      }
      else
        ind_e++;
    }    

    if (RefFaceOrientation == TopAbs_REVERSED)
      for (Standard_Integer ii = 1; ii <= edges.Length(); ii++)
        edges(ii).Reverse();
    TopoDS_Face F_RefFace = RefFace;
    F_RefFace.Orientation(TopAbs_FORWARD);
    
    // all faces collected in the sequence. Perform union of faces
    if (faces.Length() > 1)
    {
      Standard_Real CoordTol = Precision::Confusion();

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CoordTol = " << std::to_string(CoordTol) << std::endl;
      }

      TopTools_IndexedDataMapOfShapeListOfShape VEmap;
      for (Standard_Integer ind = 1; ind <= edges.Length(); ind++)
        TopExp::MapShapesAndUniqueAncestors(edges(ind), TopAbs_VERTEX, TopAbs_EDGE, VEmap);
      
      //Perform relocating to new U-origin
      //Define boundaries in 2d space of RefFace
      if (Uperiod != 0.)
      {
        TopTools_MapOfShape edgesMap;
        CoordTol = ComputeMinEdgeSize(edges, F_RefFace, edgesMap, isDraw);
        if (isDraw)
        {
          std::cout << std::fixed << std::setprecision(8) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CoordTol = " << std::to_string(CoordTol) << std::endl;
        }
        CoordTol /= 10.;
        CoordTol = Max(CoordTol, Precision::Confusion());
        if (isDraw)
        {
          std::cout << std::fixed << std::setprecision(8) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CoordTol = " << std::to_string(CoordTol) << std::endl;
        }

        //try to find a real seam edge - if it exists, do nothing
        Standard_Boolean SeamFound = Standard_False;
        for (Standard_Integer ii = 1; ii <= faces.Length(); ii++)
        {
          const TopoDS_Face& face_ii = TopoDS::Face(faces(ii));
          TopoDS_Wire anOuterWire = BRepTools::OuterWire(face_ii);
          TopoDS_Iterator itw(anOuterWire);
          for (; itw.More(); itw.Next())
          {
            const TopoDS_Edge& anEdge = TopoDS::Edge(itw.Value());
            if (BRepTools::IsReallyClosed(anEdge, face_ii))
            {
              SeamFound = Standard_True;
              break;
            }
          }
        }

        if (isDraw)
        {
          std::cout << std::fixed << std::setprecision(8) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::SeamFound = " << std::to_string(SeamFound) << std::endl;
        }
        
        if (!SeamFound)
        {
          //try to find the origin of U in 2d space
          //so that all the faces are in [origin, origin + Uperiod]
          Standard_Real Umax;
          Standard_Integer i_face_max;
          FindFaceWithMaxUbound(faces, F_RefFace, edgesMap, Umax, i_face_max);
          
          TopTools_MapOfShape UsedEdges;
          NCollection_DataMap<TopoDS_Shape, Handle(Geom2d_Curve)> EdgeNewPCurve;


          //Relocate pcurves to new U-origin
          RelocatePCurvesToNewUorigin(edges, faces(i_face_max), F_RefFace, CoordTol, Uperiod,
                                      VEmap, EdgeNewPCurve, UsedEdges, isDraw);

          //PCurves from unused edges (may be degenerated edges)
          for (Standard_Integer ind = 1; ind <= edges.Length(); ind++)
          {
            const TopoDS_Edge& anEdge = TopoDS::Edge(edges(ind));
            if (!UsedEdges.Contains(anEdge))
            {
              Standard_Real fpar, lpar;
              Handle(Geom2d_Curve) aPCurve = BRep_Tool::CurveOnSurface(anEdge, F_RefFace, fpar, lpar);

              if ( !aPCurve.IsNull() )
              {
                aPCurve = new Geom2d_TrimmedCurve(aPCurve, fpar, lpar);
                EdgeNewPCurve.Bind(anEdge, aPCurve);

                if (isDraw)
                {
                  std::cout << std::fixed << std::setprecision(8) << std::endl;
                  std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(may be degenerated edges)::fpar = " << std::to_string(fpar) << std::endl;
                  std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(may be degenerated edges)::lpar = " << std::to_string(lpar) << std::endl;
                }
              }
            }
          }
          
          //Restore VEmap
          VEmap.Clear();
          for (Standard_Integer ind = 1; ind <= edges.Length(); ind++)
            TopExp::MapShapesAndUniqueAncestors(edges(ind), TopAbs_VERTEX, TopAbs_EDGE, VEmap);

          //Find NewUmin and NewUmax
          Standard_Real NewUmin = RealLast(), NewUmax = RealFirst();
          for (Standard_Integer ii = 1; ii <= edges.Length(); ii++)
          {
            const Handle(Geom2d_Curve)* aPCurvePtr = EdgeNewPCurve.Seek(edges(ii));
            //
            if ( aPCurvePtr == nullptr )
            {
              myFailed = true;
              return Standard_False;
            }

            const Handle(Geom2d_Curve)& aPCurve = *aPCurvePtr;
            UpdateBoundaries(aPCurve, aPCurve->FirstParameter(), aPCurve->LastParameter(),
                             NewUmin, NewUmax);

            if (isDraw)
            {
              std::cout << std::fixed << std::setprecision(8) << std::endl;
              std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::NewUmin = " << std::to_string(NewUmin) << std::endl;
              std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::NewUmax = " << std::to_string(NewUmax) << std::endl;
            }
          }

          if (isDraw)
          {
            std::cout << std::fixed << std::setprecision(8) << std::endl;
            std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::NewUmin = " << std::to_string(NewUmin) << std::endl;
            std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::NewUmax = " << std::to_string(NewUmax) << std::endl;
          }
          
          if (NewUmax - NewUmin < Uperiod - CoordTol &&
              !(-Precision::Confusion() < NewUmin && NewUmin < Uperiod+Precision::Confusion() &&
                -Precision::Confusion() < NewUmax && NewUmax < Uperiod+Precision::Confusion()))
          {
            if (isDraw)
            {
              std::cout << std::fixed << std::setprecision(8) << std::endl;
              std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::Uperiod = " << std::to_string(Uperiod) << std::endl;
            }

            //we can build a face without seam edge:
            //update the edges with earlier computed relocated pcurves
            //fitting into (NewUorigin, NewUorigin + Uperiod)
            Standard_Real umin, umax, vmin, vmax;
            aBaseSurface->Bounds(umin, umax, vmin, vmax);
            Standard_Real RestSpaceInU = Uperiod - (NewUmax - NewUmin);
            Standard_Real NewUorigin = NewUmin - RestSpaceInU/2;
            if (NewUorigin < umin)
              NewUorigin = umin;
            Handle(Geom_Surface) NewSurf;
            if (NewUorigin == umin)
              NewSurf = aBaseSurface;
            else
              NewSurf = new Geom_RectangularTrimmedSurface(aBaseSurface,
                                                           NewUorigin, NewUorigin + Uperiod,
                                                           Standard_True); //trim U

            if (isDraw)
            {
              std::cout << std::fixed << std::setprecision(8) << std::endl;
              std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::NewUorigin = " << std::to_string(NewUorigin) << std::endl;
            }
            TopoDS_Face OldRefFace = RefFace;
            Handle(Geom2d_Curve) NullPCurve;
            RefFace.Nullify();
            BB.MakeFace(RefFace, NewSurf, aBaseLocation, 0.);
            for (Standard_Integer ii = 1; ii <= edges.Length(); ii++)
            {
              TopoDS_Edge anEdge = TopoDS::Edge(edges(ii));
              if (MapEdgesWithTemporaryPCurves.Contains(anEdge))
                BB.UpdateEdge(anEdge, NullPCurve, OldRefFace, 0.);
              const Handle(Geom2d_Curve)& aPCurve = EdgeNewPCurve(anEdge);
              BB.UpdateEdge(anEdge, aPCurve, RefFace, 0.);
            }
          }
        } //if (!SeamFound)
      } //if (Uperiod != 0.)
      ////////////////////////////////////
      F_RefFace = RefFace;
      F_RefFace.Orientation(TopAbs_FORWARD);
      
      TopTools_SequenceOfShape NewFaces, NewWires;
      
      if (Uperiod == 0)
      {
        //Set the "period" for closed non-periodic surface
        TopLoc_Location aLoc;
        Handle(Geom_Surface) aSurf = BRep_Tool::Surface(RefFace, aLoc);
        if (aSurf->IsKind(STANDARD_TYPE(Geom_RectangularTrimmedSurface)))
          aSurf = (Handle(Geom_RectangularTrimmedSurface)::DownCast(aSurf))->BasisSurface();
        Standard_Real Ufirst, Ulast, Vfirst, Vlast;
        aSurf->Bounds(Ufirst, Ulast, Vfirst, Vlast);
        if (aSurf->IsUClosed())
          Uperiod = Ulast - Ufirst;
      }

      TopTools_MapOfShape UsedEdges;

      Standard_Real FaceUmin = RealLast();
      for (Standard_Integer ii = 1; ii <= edges.Length(); ii++)
      {
        const TopoDS_Edge& anEdge = TopoDS::Edge(edges(ii));

        Standard_Real pf,pl;
        const Handle(Geom2d_Curve) PC = BRep_Tool::CurveOnSurface(anEdge,F_RefFace,pf,pl);
        //
        if ( PC.IsNull() )
          return false;

        BRepAdaptor_Curve2d aBAcurve(anEdge, F_RefFace);
        gp_Pnt2d aFirstPoint = aBAcurve.Value(aBAcurve.FirstParameter());
        gp_Pnt2d aLastPoint  = aBAcurve.Value(aBAcurve.LastParameter());
        if (aFirstPoint.X() < FaceUmin)
          FaceUmin = aFirstPoint.X();
        if (aLastPoint.X() < FaceUmin)
          FaceUmin = aLastPoint.X();
      }

      if (isDraw)
      {
        std::cout << std::fixed << std::setprecision(8) << std::endl;
        std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::FaceUmin = " << std::to_string(FaceUmin) << std::endl;
      }

      //Building new wires from <edges>
      //and build faces
      while (!edges.IsEmpty())
      {
        //try to find non-degenerated edge
        TopoDS_Edge StartEdge = TopoDS::Edge(edges(1));
        Standard_Integer istart = 1;
        while (BRep_Tool::Degenerated(StartEdge) &&
               istart < edges.Length())
        {
          istart++;
          StartEdge = TopoDS::Edge(edges(istart));
        }

        if (isDraw)
        {
          ////BRepTools::Write(StartEdge, "/smru/data/sheet-metal/avn/IntUnifyFaces_StartEdge.brep");
          ////BRepTools::Write(StartEdge, "C:/Users/Admin/Documents/work/model/cnc/local/IntUnifyFaces_StartEdge.brep");
          //ShapeAnalysis_Edge edgeAnalysis;
          //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(StartEdge);
          //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(StartEdge);
          //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
          //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
		  //
          ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::StartEdge_firstvertex_toler = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
          ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::StartEdge_lastvertex_toler = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
          ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::StartEdge_toler = " << std::to_string(BRep_Tool::Tolerance(StartEdge)) << std::endl;
		  //
          //std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::StartEdge_firstvertex = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
          //std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::StartEdge_lastvertex = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
        }

        TopoDS_Wire aNewWire;
        BB.MakeWire(aNewWire);
        BB.Add(aNewWire, StartEdge);
        RemoveEdgeFromMap(StartEdge, VEmap);
        
        Standard_Real fpar, lpar;
        Handle(Geom2d_Curve) StartPCurve = BRep_Tool::CurveOnSurface(StartEdge, F_RefFace, fpar, lpar);
        TopoDS_Vertex StartVertex, CurVertex;
        TopExp::Vertices(StartEdge, StartVertex, CurVertex, Standard_True); //with orientation
        Standard_Real StartParam, CurParam;
        if (StartEdge.Orientation() == TopAbs_FORWARD)
        {
          StartParam = fpar; CurParam = lpar;
        }
        else
        {
          StartParam = lpar; CurParam = fpar;
        }
        if (isDraw)
        {
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(Building new wires from <edges>)::StartParam = " << std::to_string(StartParam) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(Building new wires from <edges>)::CurParam = " << std::to_string(CurParam) << std::endl;
        }

        gp_Pnt2d StartPoint = StartPCurve->Value(StartParam);
        gp_Pnt2d CurPoint   = StartPCurve->Value(CurParam);

        if (isDraw)
        {
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::StartPoint = " << std::to_string(StartPoint.X()) << " " << std::to_string(StartPoint.Y()) << std::endl;
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CurPoint = " << std::to_string(CurPoint.X()) << " " << std::to_string(CurPoint.Y()) << std::endl;
        }
        
        int index1 = 0;
        TopoDS_Edge CurEdge = StartEdge;
        for (;;) //loop till the end of current new wire
        {
          index1++;
          if (isDraw)
          {
            //std::string filename = "/smru/data/sheet-metal/avn/IntUnifyFaces_CurEdge";
            ////std::string filename = "C:/Users/Admin/Documents/work/model/cnc/local/IntUnifyFaces_CurEdge";
            //filename += std::to_string(index1) + ".brep";
            ////BRepTools::Write(CurEdge, filename.c_str());
			//
            //ShapeAnalysis_Edge edgeAnalysis;
            //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(CurEdge);
            //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(CurEdge);
            //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
            //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
			//
            ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CurEdge_firstvertex_toler = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
            ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CurEdge_lastvertex_toler = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
            ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CurEdge_toler = " << std::to_string(BRep_Tool::Tolerance(CurEdge)) << std::endl;
            //std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CurEdge_firstvertex = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
            //std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::CurEdge_lastvertex = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
          }

          TopoDS_Edge NextEdge;
          gp_Pnt2d NextPoint;
          
          const TopTools_ListOfShape& Elist = VEmap.FindFromKey(CurVertex);
          TopTools_ListIteratorOfListOfShape itl(Elist);
          if (Elist.IsEmpty())
          {
            if (CurVertex.IsSame(StartVertex))
            {
              //Points of two vertices coincide in 3d but may be not in 2d
              if (Uperiod != 0. &&
                  Abs(StartPoint.X() - CurPoint.X()) > Uperiod/2) //end of parametric space
              {
                //<edges> do not contain seams => we must reconstruct the seam up to <NextEdge>
                gp_Pnt2d StartOfNextEdge;
                TopoDS_Vertex LastVertexOfSeam;
                ReconstructMissedSeam(edges, UsedEdges, F_RefFace, CurVertex,
                                      CurPoint, Uperiod, FaceUmin, CoordTol,
                                      NextEdge, aNewWire, NextPoint,
                                      StartOfNextEdge, LastVertexOfSeam, VEmap, myFailed, isDraw);
              }
              else
              {
                break; //end of wire
              }
            }
          }
          
          if (NextEdge.IsNull())
          {
            Standard_Boolean EndOfWire = Standard_False;
            
            TopTools_ListOfShape TmpElist, TrueElist;
            //<TrueElist> will be the list of candidates to become <NextEdge>
            for (itl.Initialize(Elist); itl.More(); itl.Next())
            {
              const TopoDS_Edge& anEdge = TopoDS::Edge(itl.Value());
              if (UsedEdges.Contains(anEdge))
                continue;
              TopoDS_Vertex aFirstVertex = TopExp::FirstVertex(anEdge, Standard_True);
              if (!aFirstVertex.IsSame(CurVertex))
                continue;
              TmpElist.Append(anEdge);
            }
            if (TmpElist.Extent() <= 1 ||
                Uperiod != 0.)
              TrueElist.Assign(TmpElist);
            else
            {
              //we must choose the closest direction - the biggest angle
              Standard_Real MaxAngle = RealFirst();
              TopoDS_Edge TrueEdge;
              Handle(Geom2d_Curve) CurPCurve = BRep_Tool::CurveOnSurface(CurEdge, F_RefFace, fpar, lpar);
              CurParam = (CurEdge.Orientation() == TopAbs_FORWARD)? lpar : fpar;
              gp_Vec2d CurDir;
              CurPCurve->D1(CurParam, CurPoint, CurDir);
              CurDir.Normalize();
              if (CurEdge.Orientation() == TopAbs_REVERSED)
                CurDir.Reverse();
              for (itl.Initialize(TmpElist); itl.More(); itl.Next())
              {
                const TopoDS_Edge& anEdge = TopoDS::Edge(itl.Value());
                Handle(Geom2d_Curve) aPCurve = BRep_Tool::CurveOnSurface(anEdge, F_RefFace, fpar, lpar);
                Standard_Real aParam = (anEdge.Orientation() == TopAbs_FORWARD)? fpar : lpar;
                gp_Pnt2d aPoint;
                gp_Vec2d aDir;
                aPCurve->D1(aParam, aPoint, aDir);
                aDir.Normalize();
                if (anEdge.Orientation() == TopAbs_REVERSED)
                  aDir.Reverse();
                Standard_Real anAngle = CurDir.Angle(aDir);
                if (anAngle > MaxAngle)
                {
                  MaxAngle = anAngle;
                  TrueEdge = anEdge;
                }
              }
              TrueElist.Append(TrueEdge);
            }

            //Find next edge in TrueElist
            for (itl.Initialize(TrueElist); itl.More(); itl.Next())
            {
              const TopoDS_Edge& anEdge = TopoDS::Edge(itl.Value());

              if (isDraw)
              {
                //ShapeAnalysis_Edge edgeAnalysis;
                //const TopoDS_Vertex& firstVertex = edgeAnalysis.FirstVertex(anEdge);
                //const TopoDS_Vertex& lastVertex = edgeAnalysis.LastVertex(anEdge);
                //gp_Pnt fPnt = BRep_Tool::Pnt(firstVertex);
                //gp_Pnt lPnt = BRep_Tool::Pnt(lastVertex);
				//
                ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::anEdge_firstvertex_toler = " << std::to_string(BRep_Tool::Tolerance(firstVertex)) << std::endl;
                ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::anEdge_lastvertex_toler = " << std::to_string(BRep_Tool::Tolerance(lastVertex)) << std::endl;
                ////std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::anEdge_toler = " << std::to_string(BRep_Tool::Tolerance(anEdge)) << std::endl;
				//
                //std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::anEdge = " << std::to_string(fPnt.X()) << " " << std::to_string(fPnt.Y()) << " " << std::to_string(fPnt.Z()) << std::endl;
                //std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::anEdge = " << std::to_string(lPnt.X()) << " " << std::to_string(lPnt.Y()) << " " << std::to_string(lPnt.Z()) << std::endl;
              }
              
              Handle(Geom2d_Curve) aPCurve = BRep_Tool::CurveOnSurface(anEdge, F_RefFace, fpar, lpar);
              Standard_Real aParam = (anEdge.Orientation() == TopAbs_FORWARD)? fpar : lpar;
              gp_Pnt2d aPoint = aPCurve->Value(aParam);
              Standard_Real Diff = Abs(aPoint.X() - CurPoint.X());
              if (Uperiod != 0. &&
                  Diff > CoordTol &&
                  Abs(Diff - Uperiod) > CoordTol) //may be is is a deg.vertex
                continue;
              
              if (isDraw)
              {
                std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::aPoint = " << std::to_string(aPoint.X()) << " " << std::to_string(aPoint.Y()) << std::endl;
                std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::Diff = " << std::to_string(Diff) << std::endl;
                std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::aParam = " << std::to_string(aParam) << std::endl;
                std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::CoordTol = " << std::to_string(CoordTol) << std::endl;
              }

              //Check: may be <CurPoint> and <aPoint> are on Period from each other
              if (Uperiod != 0. && Diff > Uperiod/2) //end of parametric space
              {
                //<edges> do not contain seams => we must reconstruct the seam up to <NextEdge>
                gp_Pnt2d StartOfNextEdge;
                TopoDS_Vertex LastVertexOfSeam;
                ReconstructMissedSeam(edges, UsedEdges, F_RefFace, CurVertex,
                                      CurPoint, Uperiod, FaceUmin, CoordTol,
                                      NextEdge, aNewWire, NextPoint,
                                      StartOfNextEdge, LastVertexOfSeam, VEmap, myFailed, isDraw);
                
                //Check: may be it is the end
                if (LastVertexOfSeam.IsSame(StartVertex) &&
                    Abs(StartPoint.X() - StartOfNextEdge.X()) < Uperiod/2)
                  EndOfWire = Standard_True;

                if (isDraw)
                {
                  std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::EndOfWire = " << std::to_string(EndOfWire) << std::endl;
                }
                
                break;
              } //if (Uperiod != 0. && Abs(aPoint.X() - CurPoint.X()) > Uperiod/2)
              else
              {
                NextEdge = anEdge;
                Standard_Real LastParam = (NextEdge.Orientation() == TopAbs_FORWARD)? lpar : fpar;
                NextPoint = aPCurve->Value(LastParam);

                if (isDraw)
                {
                  std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::NextPoint = " << std::to_string(NextPoint.X()) << " " << std::to_string(NextPoint.Y()) << std::endl;
                  std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces(TrueElist)::LastParam = " << std::to_string(LastParam) << std::endl;
                }

                break;
              }
            } //for (itl.Initialize(TrueElist); itl.More(); itl.Next())
            
            if (EndOfWire)
              break;
          }
          
          if (NextEdge.IsNull())
          {
            //throw Standard_ConstructionError("Construction of unified wire failed: no proper edge found");
            return false;
          }
          else
          {
            CurPoint = NextPoint;
            CurEdge = NextEdge;
            CurVertex = TopExp::LastVertex(CurEdge, Standard_True); //with orientation
            BB.Add(aNewWire, CurEdge);
            UsedEdges.Add(CurEdge);
            RemoveEdgeFromMap(CurEdge, VEmap);
          }
        } //for (;;)
        aNewWire.Closed(Standard_True);
        UsedEdges.Add(StartEdge);
        
        //Remove used edges from sequence
        Standard_Integer ind = 1;
        while (ind <= edges.Length())
        {
          if (UsedEdges.Contains(edges(ind)))
            edges.Remove(ind);
          else
            ind++;
        }
        
        //add just built wire to current face or save it in the sequence of wires
        Standard_Boolean EdgeOnBoundOfSurfFound = Standard_False;
        TopoDS_Iterator itw(aNewWire);
        for (; itw.More(); itw.Next())
        {
          const TopoDS_Edge& anEdge = TopoDS::Edge(itw.Value());
          if (BRep_Tool::IsClosed(anEdge, RefFace))
          {
            EdgeOnBoundOfSurfFound = Standard_True;
            break;
          }
        }

        if (isDraw)
        {
          std::cout << std::fixed << std::setprecision(8) << "IntUnifyFaces::EdgeOnBoundOfSurfFound = " << std::to_string(EdgeOnBoundOfSurfFound) << std::endl;
        }

        if (EdgeOnBoundOfSurfFound) //this wire can not be a hole
        {
          TopLoc_Location aLoc;
          Handle(Geom_Surface) aSurf = BRep_Tool::Surface(RefFace, aLoc);
          TopoDS_Face aResult;
          BB.MakeFace(aResult,aSurf,aLoc,0);
          BB.Add(aResult, aNewWire);
          aResult.Orientation(RefFaceOrientation);
          NewFaces.Append(aResult);
        }
        else //may be this wire is a hole
        {
          NewWires.Append(aNewWire);
        }
      } //while (!edges.IsEmpty())

      //Build wires from internal edges
      TopTools_IndexedDataMapOfShapeListOfShape IntVEmap;
      for (Standard_Integer ii = 1; ii <= InternalEdges.Extent(); ii++)
        TopExp::MapShapesAndAncestors(InternalEdges(ii), TopAbs_VERTEX, TopAbs_EDGE, IntVEmap);
      TopTools_SequenceOfShape InternalWires;
      while (!InternalEdges.IsEmpty())
      {
        TopoDS_Edge aFirstEdge = TopoDS::Edge(InternalEdges(1));
        InternalEdges.RemoveFromIndex(1);
        TopoDS_Wire anInternalWire;
        BB.MakeWire(anInternalWire);
        BB.Add(anInternalWire, aFirstEdge);
        TopoDS_Edge EndEdges [2];
        EndEdges[0] = EndEdges[1] = aFirstEdge;
        TopoDS_Vertex VV [2];
        TopExp::Vertices(aFirstEdge, VV[0], VV[1]);
        for (;;)
        {
          if (VV[0].IsSame(VV[1])) //closed wire
            break;
          Standard_Boolean found = Standard_False;
          for (Standard_Integer ii = 0; ii < 2; ii++)
          {
            const TopTools_ListOfShape& Elist = IntVEmap.FindFromKey(VV[ii]);
            TopTools_ListIteratorOfListOfShape itl(Elist);
            for (; itl.More(); itl.Next())
            {
              TopoDS_Edge anEdge = TopoDS::Edge(itl.Value());
              if (anEdge.IsSame(EndEdges[ii]))
                continue;
              found = Standard_True;
              InternalEdges.RemoveKey(anEdge);
              BB.Add(anInternalWire, anEdge);
              TopoDS_Vertex V1, V2;
              TopExp::Vertices(anEdge, V1, V2);
              VV[ii] = (V1.IsSame(VV[ii]))? V2 : V1;
              EndEdges[ii] = anEdge;
              break;
            }
          }
          if (!found) //end of open wire
            break;
        }
        InternalWires.Append(anInternalWire);
      }

      // For cylindrical surfaces, compute the combined UV extent of the
      // original faces to validate the merge result post factum.
      // Face maximization must not shrink geometry; a degenerate V range
      // has been observed sporadically on Linux for cylinder pairs.
      const Standard_Boolean isCylProtected = myProtectionMode &&
        aBaseSurface->IsKind(STANDARD_TYPE(Geom_CylindricalSurface));
      //
      Standard_Real refVspan = 0.;
      Standard_Real refVspanMagic = 0.9;
      //
      if (isCylProtected)
      {
        for (Standard_Integer ii = 1; ii <= faces.Length(); ii++)
        {
          Standard_Real u1, u2, v1, v2;
          BRepTools::UVBounds(TopoDS::Face(faces(ii)), u1, u2, v1, v2);
          //
          Standard_Real vSpan = v2 - v1;

          if (vSpan > refVspan) refVspan = vSpan;
        }
      }

      //Insert new faces instead of old ones
      if (NewFaces.IsEmpty())
      {
        //one face without seam
        TopLoc_Location aLoc;
        Handle(Geom_Surface) aSurf = BRep_Tool::Surface(RefFace, aLoc);
        TopoDS_Face aResult;
        BB.MakeFace(aResult,aSurf,aLoc,0.);
        for (Standard_Integer ii = 1; ii <= NewWires.Length(); ii++)
          BB.Add(aResult, NewWires(ii));
        for (Standard_Integer ii = 1; ii <= InternalWires.Length(); ii++)
          BB.Add(aResult, InternalWires(ii));
        aResult.Orientation(RefFaceOrientation);

        // Validate cylindrical merges: the result must not shrink in UV.
        if (isCylProtected)
        {
          Standard_Real ru1, ru2, rv1, rv2;
          BRepTools::UVBounds(aResult, ru1, ru2, rv1, rv2);
          if ( refVspan > Precision::PConfusion() && (rv2 - rv1) < refVspan*refVspanMagic )
          {
            std::cout << std::fixed << std::setprecision(8) << "Skipping degenerate cylindrical face merge (UV extent shrank)." << std::endl;

            m_progress.SendLogMessage(LogWarn(Normal) << "Skipping degenerate cylindrical face merge (UV extent shrank).");
            for (Standard_Integer ii = 1; ii <= faces.Length(); ii++)
              m_plotter.DRAW_SHAPE(faces(ii), Color_Red, "blockedFace");
            //
            m_plotter.DRAW_SHAPE(NewFaces(1), Color_Blue, "blockedFace_Image");

            continue; // skip this merge, keep original faces
          }
        }

        myContext->Merge(faces, aResult);
      }
      else if (NewFaces.Length() == 1)
      {
        TopoDS_Shape aNewFace = NewFaces(1).Oriented (TopAbs_FORWARD);
        for (Standard_Integer ii = 1; ii <= NewWires.Length(); ii++)
          BB.Add(aNewFace, NewWires(ii));
        for (Standard_Integer ii = 1; ii <= InternalWires.Length(); ii++)
          BB.Add(aNewFace, InternalWires(ii));

        // Validate cylindrical merges: the result must not shrink in UV.
        if (isCylProtected)
        {
          Standard_Real ru1, ru2, rv1, rv2;
          BRepTools::UVBounds(TopoDS::Face(NewFaces(1)), ru1, ru2, rv1, rv2);
          if ( refVspan > Precision::PConfusion() && (rv2 - rv1) < refVspan*refVspanMagic )
          {
            std::cout << std::fixed << std::setprecision(8) << "Skipping degenerate cylindrical face merge (UV extent shrank)." << std::endl;

            m_progress.SendLogMessage(LogWarn(Normal) << "Skipping degenerate cylindrical face merge (UV extent shrank).");
            for (Standard_Integer ii = 1; ii <= faces.Length(); ii++)
              m_plotter.DRAW_SHAPE(faces(ii), Color_Red, "blockedFace");
            //
            m_plotter.DRAW_SHAPE(NewFaces(1), Color_Blue, "blockedFace_Image");

            continue; // skip this merge, keep original faces
          }
        }

        myContext->Merge(faces, NewFaces(1));
      }
      else
      {
        //Insert new wires and internal wires into correspondent faces
        InsertWiresIntoFaces(NewWires, NewFaces, RefFace);
        InsertWiresIntoFaces(InternalWires, NewFaces, RefFace);

        NCollection_Sequence<TopTools_MapOfShape> Emaps;
        for (Standard_Integer ii = 1; ii <= faces.Length(); ii++)
        {
          TopTools_MapOfShape aEmap;
          TopExp::MapShapes(faces(ii), aEmap);
          Emaps.Append(aEmap);
        }
        for (Standard_Integer ii = 1; ii <= NewFaces.Length(); ii++)
        {
          TopTools_SequenceOfShape facesForThisFace;
          TopTools_MapOfShape UsedFaces;
          TopExp_Explorer Explo(NewFaces(ii), TopAbs_EDGE);
          for (; Explo.More(); Explo.Next())
          {
            const TopoDS_Edge& anEdge = TopoDS::Edge(Explo.Current());
            if (BRep_Tool::Degenerated(anEdge) ||
                BRep_Tool::IsClosed(anEdge, RefFace))
              continue;
            Standard_Integer jj;
            for (jj = 1; jj <= Emaps.Length(); jj++)
              if (Emaps(jj).Contains(anEdge))
                break;
            if (UsedFaces.Add(faces(jj)))
              facesForThisFace.Append(faces(jj));
          }
          myContext->Merge(facesForThisFace, NewFaces(ii));
        }
      }
    } //if (faces.Length() > 1)
  } // end processing each face

  return true;
}

//=======================================================================
//function : UnifyEdges
//purpose  : 
//=======================================================================
void asiAlgo_UnifySameDomain::UnifyEdges()
{
  TopoDS_Shape aRes = myContext->Apply(myShape);
  // creating map of edge faces
  TopTools_IndexedDataMapOfShapeListOfShape aMapEdgeFaces;
  TopExp::MapShapesAndAncestors(aRes, TopAbs_EDGE, TopAbs_FACE, aMapEdgeFaces);
  // creating map of vertex edges
  TopTools_IndexedDataMapOfShapeListOfShape aMapEdgesVertex;
  TopExp::MapShapesAndUniqueAncestors(aRes, TopAbs_VERTEX, TopAbs_EDGE, aMapEdgesVertex);
  // creating map of vertex faces
  TopTools_IndexedDataMapOfShapeListOfShape aVFmap;
  TopExp::MapShapesAndUniqueAncestors(aRes, TopAbs_VERTEX, TopAbs_FACE, aVFmap);

  if (mySafeInputMode)
    UpdateMapOfShapes(myKeepShapes, myContext);

  // Sequence of the edges of the shape
  TopTools_SequenceOfShape aSeqEdges;
  const Standard_Integer aNbE = aMapEdgeFaces.Extent();
  for (Standard_Integer i = 1; i <= aNbE; ++i)
    aSeqEdges.Append(aMapEdgeFaces.FindKey(i));

  // Prepare map of shared vertices (with the number of connected edges greater then 2)
  TopTools_MapOfShape aSharedVert;
  CheckSharedVertices(aSeqEdges, aMapEdgesVertex, myKeepShapes, aSharedVert);
  // Merge the edges avoiding removal of the shared vertices
  Standard_Boolean isMerged = MergeSeq(aSeqEdges, aVFmap, myAngTol, myLinTol, myConcatBSplines,
                                       mySafeInputMode, myContext, aSharedVert, false);

  // Collect faces to rebuild
  TopTools_IndexedMapOfShape aChangedFaces;
  if (isMerged)
  {
    TopoDS_Compound comp;
    BRep_Builder().MakeCompound(comp);

    for (Standard_Integer i = 1; i <= aNbE; ++i)
    {
      const TopoDS_Shape& aE = aMapEdgeFaces.FindKey(i);
      if (myContext->IsRecorded(aE))
      {
        TopTools_ListIteratorOfListOfShape it(aMapEdgeFaces(i));
        for (; it.More(); it.Next())
        {
          aChangedFaces.Add(it.Value());
          BRep_Builder().Add(comp, it.Value());
        }
      }
    }

    //BRepTools::Write(comp, "/smru/data/sheet-metal/avn/UnifyEdges_aChangedFaces.brep");
    //BRepTools::Write(comp, "C:/Users/Admin/Documents/work/model/cnc/local/UnifyEdges_aChangedFaces.brep");
  }

  // fix changed faces and replace them in the local context
  int index1 = 0;
  Standard_Real aPrec = Precision::Confusion();
  for (Standard_Integer i = 1; i <= aChangedFaces.Extent(); i++) {
    TopoDS_Face aFace = TopoDS::Face(myContext->Apply(aChangedFaces.FindKey(i)));
    if (aFace.IsNull())
      continue;
  
  index1++;

    // for a planar face create and store pcurve of edge on face
    // to speed up all operations; but this is allowed only when non-safe mode in force
    if (!mySafeInputMode)
    {
      TopLoc_Location aLoc;
      Handle(Geom_Surface) aSurface = BRep_Tool::Surface(aFace, aLoc);
      aSurface = ClearRts(aSurface);
      if (aSurface->IsKind(STANDARD_TYPE(Geom_Plane)))
      {
        TopTools_ListOfShape aLE;
        for (TopExp_Explorer anEx(aFace, TopAbs_EDGE); anEx.More(); anEx.Next())
          aLE.Append(anEx.Current());
        BRepLib::BuildPCurveForEdgesOnPlane(aLE, aFace);
      }
    }

    std::string str = "/smru/data/sheet-metal/avn/UnifyEdges__aFace_";
    str += std::to_string(index1) + ".brep";
    BRepTools::Write(aFace, str.c_str());

    ShapeFix_Face sff(aFace);
    if (mySafeInputMode)
      sff.SetContext(myContext);
    sff.SetPrecision(aPrec);
    sff.SetMinTolerance(aPrec);
    sff.SetMaxTolerance(Max(1., aPrec*1000.));
    sff.FixOrientationMode() = 0;
    sff.FixAddNaturalBoundMode() = 0;
    sff.FixIntersectingWiresMode() = 0;
    sff.FixLoopWiresMode() = 0;
    sff.FixSplitFaceMode() = 0;
    sff.FixPeriodicDegeneratedMode() = 0;
    SetFixWireModes(sff);
    sff.Perform();
    TopoDS_Shape aNewFace = sff.Face();
    myContext->Replace(aFace,aNewFace);

    str = "/smru/data/sheet-metal/avn/UnifyEdges__aNewFace_";
    str += std::to_string(index1) + ".brep";
    BRepTools::Write(aNewFace, str.c_str());
  }

  if (aChangedFaces.Extent() > 0) {
    // fix changed shell and replace it in the local context
    TopoDS_Shape aRes1 = myContext->Apply(aRes);
    Standard_Boolean isChanged = Standard_False;
    TopExp_Explorer expsh;
    for (expsh.Init(aRes1, TopAbs_SHELL); expsh.More(); expsh.Next()) {
      TopoDS_Shell aShell = TopoDS::Shell(expsh.Current());
      Handle(ShapeFix_Shell) sfsh = new ShapeFix_Shell;
      sfsh->FixFaceOrientation(aShell);
      TopoDS_Shape aNewShell = sfsh->Shell();
      if (!aNewShell.IsSame(aShell)) {
        myContext->Replace(aShell, aNewShell);
        isChanged = Standard_True;
      }
    }
    if (isChanged)
      aRes1 = myContext->Apply(aRes1);
    myContext->Replace(myShape, aRes1);
  }

  myShape = myContext->Apply(myShape);
}

//=======================================================================
//function : Build
//purpose  : builds the resulting shape
//=======================================================================
bool asiAlgo_UnifySameDomain::Build() 
{
#if defined DRAW_DEBUG
  bool wasValid = false;
  {
    asiAlgo_CheckValidity checker(m_progress, m_plotter);
    //
    wasValid = checker.CheckBasic(myShape);
  }
#endif

  if (myUnifyFaces)
    UnifyFaces();
  if (!myFailed && myUnifyEdges)
    UnifyEdges();

  // Fill the history of modifications during the operation
  FillHistory();

  // All faces should be closed in UV space as a result of maximization.
  const bool isOk = !myFailed
                  && CheckClosedContours(myShape, true)
                  /*&& CheckInvalidImbricationOfWires()*/; // see #412 for why it's commented out.

#if defined DRAW_DEBUG
  static int numInvalid = 0;

  if ( wasValid )
  {
    asiAlgo_CheckValidity checker(m_progress, m_plotter);
    //
    if ( !checker.CheckBasic(myShape) )
    {
      m_progress.SendLogMessage(LogErr(Normal) << "Invalid shape after face maximization.");
      numInvalid++;
      std::cout << std::fixed << std::setprecision(8) << "numInvalid: " << numInvalid << std::endl;
    }
  }
#endif

  return isOk;
}

//=======================================================================
//function : IsInside
//purpose  :
//=======================================================================

static Standard_Boolean IsInside(const TopoDS_Wire&             theWire,
                                 const Standard_Boolean         WireBienOriente,
                                 const BRepTopAdaptor_FClass2d& FClass2d,
                                 const TopoDS_Face&             theFace)
{
  Standard_Real aParameter, aFirst, aLast;

  TopExp_Explorer anExplorer(theWire, TopAbs_EDGE);
  for (; anExplorer.More(); anExplorer.Next())
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge( anExplorer.Current() );
    Handle(Geom2d_Curve) aCurve2D = BRep_Tool::CurveOnSurface( anEdge, theFace, aFirst, aLast );

    // Selects the parameter of point on the curve
    if (!Precision::IsNegativeInfinite(aFirst) &&
        !Precision::IsPositiveInfinite(aLast))
    {
      aParameter = (aFirst + aLast) * 0.5;

      // Edge is skipped if its parametric range is too small
      if (Abs(aParameter - aFirst) < Precision::PConfusion())
      {
        continue;
      }

      //Edge is skipped if its length is too small
      Standard_Real aFirst3D, aLast3D;
      Handle(Geom_Curve) aCurve = BRep_Tool::Curve( anEdge, aFirst3D, aLast3D );
      if (aCurve.IsNull())
      {
        continue;
      }

      gp_Pnt aPoints[2];
      // Compute start point of edge
      aCurve->D0( aFirst, aPoints[0] );
      // Compute middle point of edge
      aCurve->D0( (aFirst3D+aLast3D)/2., aPoints[1] );
      if (aPoints[0].Distance(aPoints[1]) < Precision::Confusion())
      {
        continue;
      }
    }
    else
    {
      if (Precision::IsNegativeInfinite(aFirst) &&
          Precision::IsPositiveInfinite(aLast))
      {
        aParameter = 0.;
      }
      else if (Precision::IsNegativeInfinite(aFirst))
      {
        aParameter = aLast - 1.;
      }
      else
      {
        aParameter = aFirst + 1.;
      }
    }

    // Find point on curve (edge)
    gp_Pnt2d aPoint2D(aCurve2D->Value(aParameter));
    // Compute the topological position of a point relative to face
    TopAbs_State aState = FClass2d.Perform(aPoint2D, Standard_False);

    if (WireBienOriente)
    {
      return aState == TopAbs_OUT;
    }
    else
    {
      return aState == TopAbs_IN;
    }
  }
  return Standard_False;
}

//=======================================================================
//function : checkInvalidImbricationOfWires
//purpose  : checks InvalidImbricationOfWires status.
//=======================================================================
bool asiAlgo_UnifySameDomain::CheckInvalidImbricationOfWires()
{
  for (TopExp_Explorer exp(myShape, TopAbs_FACE); exp.More(); exp.Next())
  {
    const TopoDS_Face& face = TopoDS::Face(exp.Value());

    if (!myContext->IsNewShape(face))
    {
      continue;
    }

    TopTools_DataMapOfShapeListOfShape mapImb;
    TopTools_ListOfShape listOfShape;
    TopExp_Explorer expW;
    expW.Init(face.Oriented(TopAbs_FORWARD), TopAbs_WIRE);
    while (expW.More())
    {
      if (!mapImb.IsBound(expW.Current()))
      {
        mapImb.Bind(expW.Current(), listOfShape);
      }
      else
      {
        return false;
      }
      expW.Next();
    }

    Standard_Integer Nbwire = mapImb.Extent();
    if (Nbwire < 1)
    {
      return false;
    }

    BRep_Builder B;
    TopExp_Explorer exp1, exp2;
    TopTools_ListOfShape theListOfShape;
    for (exp1.Init(face.Oriented(TopAbs_FORWARD), TopAbs_WIRE); exp1.More(); exp1.Next())
    {

      const TopoDS_Wire& wir1 = TopoDS::Wire(exp1.Current());
      TopoDS_Shape aLocalShape = face.EmptyCopied();
      TopoDS_Face newFace = TopoDS::Face(aLocalShape);

      newFace.Orientation(TopAbs_FORWARD);
      B.Add(newFace, wir1);

      BRepTopAdaptor_FClass2d FClass2d(newFace, Precision::PConfusion());
      Standard_Boolean WireBienOriente = Standard_False;
      if (FClass2d.PerformInfinitePoint() != TopAbs_OUT)
      {
        WireBienOriente = Standard_True;
        // the given wire defines a hole
        mapImb.UnBind(wir1);
        mapImb.Bind(wir1.Reversed(), theListOfShape);
      }

      for (exp2.Init(face.Oriented(TopAbs_FORWARD), TopAbs_WIRE); exp2.More(); exp2.Next())
      {
        const TopoDS_Wire& wir2 = TopoDS::Wire(exp2.Current());
        if (!wir2.IsSame(wir1))
        {
          if (IsInside(wir2, WireBienOriente, FClass2d, newFace))
          {
            mapImb(wir1).Append(wir2);
          }
        }
      }
    }

    // It is required to have 1 wire that contains all others, and the others should not
    // contain anything (case solid ended) or
    // the wires do not contain anything : in this case the wires should be
    // holes in an infinite face.
    TopoDS_Wire Wext;
    for (TopTools_DataMapIteratorOfDataMapOfShapeListOfShape itm(mapImb); itm.More(); itm.Next())
    {
      if (!itm.Value().IsEmpty())
      {
        if (Wext.IsNull())
        {
          Wext = TopoDS::Wire(itm.Key());
        }
        else
        {
          return false;
        }
      }
    }

    if (!Wext.IsNull())
    {
      // verifies that the list contains nbwire-1 elements
      if (mapImb(Wext).Extent() != Nbwire-1)
      {
        return false;
      }
    }

  }

  return true;
}

//=======================================================================
//function : FillHistory
//purpose  : Fill the history of modifications during the operation
//=======================================================================
void asiAlgo_UnifySameDomain::FillHistory()
{
  if (myHistory.IsNull())
    // History is not requested
    return;

  // Only Vertices, Edges and Faces can be modified during unification.
  // Thus, only these kind of shapes should be checked.

  // Get history from the context.
  // It contains all modifications of the operation. Some of these
  // modifications become not relevant and should be filtered.
  Handle(BRepTools_History) aCtxHistory = myContext->History();

  // Explore the history of the context and fill
  // the history of UnifySameDomain algorithm
  Handle(BRepTools_History) aUSDHistory = new BRepTools_History();

  // Map all Vertices, Edges, Faces and Solids in the input shape
  TopTools_IndexedMapOfShape aMapInputShape;
  TopExp::MapShapes(myInitShape, TopAbs_VERTEX, aMapInputShape);
  TopExp::MapShapes(myInitShape, TopAbs_EDGE  , aMapInputShape);
  TopExp::MapShapes(myInitShape, TopAbs_FACE  , aMapInputShape);
  TopExp::MapShapes(myInitShape, TopAbs_SOLID , aMapInputShape);

  // Map all Vertices, Edges, Faces and Solids in the result shape
  TopTools_IndexedMapOfShape aMapResultShapes;
  TopExp::MapShapes(myShape, TopAbs_VERTEX, aMapResultShapes);
  TopExp::MapShapes(myShape, TopAbs_EDGE  , aMapResultShapes);
  TopExp::MapShapes(myShape, TopAbs_FACE  , aMapResultShapes);
  TopExp::MapShapes(myShape, TopAbs_SOLID , aMapResultShapes);

  // Iterate on all input shapes and get their modifications
  Standard_Integer i, aNb = aMapInputShape.Extent();
  for (i = 1; i <= aNb; ++i)
  {
    const TopoDS_Shape& aS = aMapInputShape(i);

    // Check the shape itself to be present in the result
    if (aMapResultShapes.Contains(aS))
    {
      // The shape is present in the result as is, thus has not been modified
      continue;
    }

    // Check if the shape has been modified during the operation
    const TopTools_ListOfShape& aLSImages = aCtxHistory->Modified(aS);
    if (aLSImages.IsEmpty())
    {
      // The shape has not been modified and not present in the result,
      // thus it has been removed
      aUSDHistory->Remove(aS);
      continue;
    }

    // Check the images of the shape to be present in the result
    Standard_Boolean bRemoved = Standard_True;
    TopTools_ListIteratorOfListOfShape aItLSIm(aLSImages);
    for (; aItLSIm.More(); aItLSIm.Next())
    {
      const TopoDS_Shape& aSIm = aItLSIm.Value();
      if (aMapResultShapes.Contains(aSIm))
      {
        if (!aSIm.IsSame(aS))
          // Image is found in the result, thus the shape has been modified
          aUSDHistory->AddModified(aS, aSIm);
        bRemoved = Standard_False;
      }
    }

    if (bRemoved)
    {
      // No images are found in the result, thus the shape has been removed
      aUSDHistory->Remove(aS);
    }
  }

  // Merge the history of the operation into global history
  myHistory->Merge(aUSDHistory);
}
