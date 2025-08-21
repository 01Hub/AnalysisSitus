//-----------------------------------------------------------------------------
// Created on: 07 March 2022
//-----------------------------------------------------------------------------
// Copyright (c) 2022-present, Sergey Kiselev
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
#include <asiAlgo_WriteSVG.h>

// asiAlgo includes
#include <asiAlgo_BuildHLR.h>
#include <asiAlgo_Timer.h>
#include <asiAlgo_Utils.h>

// OpenCascade includes
#include <Approx_Curve3d.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepLib.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <GCPnts_TangentialDeflection.hxx>
#include <GeomConvert_BSplineCurveToBezierCurve.hxx>
#include <gp_Circ.hxx>
#include <Poly_Polygon3D.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>

// Standard includes
#include <algorithm>

//-----------------------------------------------------------------------------

namespace svg
{
  void printCircle(const BRepAdaptor_Curve& c,
                   const double             scale,
                   std::ostream&            out,
                   ActAPI_PlotterEntry      plotter = nullptr)
  {
    // Note: we'll flip Y-direction down the code as
    //       Y direction of image goes from top to down what is opposite for geometry,
    //       so by flipping makes the coordinate systemes coplanar.

    gp_Circ circ = c.Circle();
    gp_Pnt  p    = circ.Location().XYZ() * scale;

    const double r = scale * circ.Radius();
    const double f = c.FirstParameter();
    const double l = c.LastParameter();

    gp_Pnt s = c.Value( f ).XYZ()             * scale;
    gp_Pnt m = c.Value( (l + f) * 0.5 ).XYZ() * scale;
    gp_Pnt e = c.Value( l ).XYZ()             * scale;

    gp_Vec v1( m, s );
    gp_Vec v2( m, e );
    v2.Reverse();
    gp_Vec v3( 0, 0, 1 );

    double a = v3.DotCross( v1, v2 );

    // Full circle.
    if ( fabs( l - f ) > 1.0 && s.SquareDistance( e ) < 0.001 )
    {
      out << "  <circle cx =\""
          << p.X()  << "\" cy =\""
          << -p.Y() << "\" r =\""
          << r      << "\" />" << std::endl;
    }
    // Arc of circle.
    else
    {
      out << "  <path d=\"M"
          << s.X() << " "
          << -s.Y()
          << " A"
          << r << " "
          << r << " "
          << "0 " // X-axis-rotation.
          << ( ( l - f > M_PI ) ? '1' : '0' ) << " " // Large-arc-flag.
          << ( ( a < 0 ) ? '1' : '0' ) << " " // Sweep-flag, i.e. clockwise (0) or counter-clockwise (1).
          << e.X() << " "
          << -e.Y() << "\" />" << std::endl;
    }
  }

  //-----------------------------------------------------------------------------

  void printGeneric(const BRepAdaptor_Curve& bac,
                    int                      id,
                    const double             angDef,
                    const double             linDef,
                    const double             scale,
                    std::ostream&            out,
                    ActAPI_PlotterEntry      plotter = nullptr)
  {
    TopLoc_Location location;
    Handle(Poly_Polygon3D) polygon =
      BRep_Tool::Polygon3D( bac.Edge(), location );

    // Note: we'll flip Y-direction down the code as
    //       Y direction of image goes from top to down what is opposite for geometry,
    //       so by flipping makes the coordinate systemes coplanar.

    if ( !polygon.IsNull() )
    {
      const TColgp_Array1OfPnt& nodes = polygon->Nodes();
      char c = 'M';

      out << "  <path id= \"" /*<< ViewName*/ << id << "\" d=\" ";

      for ( int i = nodes.Lower(); i <= nodes.Upper(); i++ )
      {
        gp_XYZ placedNode = nodes(i).Transformed(location).XYZ();
        //
        placedNode *= scale;

        out << c << " " << placedNode.X() << " " << -placedNode.Y() << " ";
        c = 'L';
      }

      out << "\" />" << std::endl;

    }
    else if ( bac.GetType() == GeomAbs_Line )
    {
      // BRep_Tool::Polygon3D assumes the edge has polygon representation,
      // i.e. has already been "tessellated", and this is not true for all edges,
      // especially dangling ones.
      double f = bac.FirstParameter();
      double l = bac.LastParameter();

      gp_Pnt s = bac.Value( f ).XYZ() * scale;
      gp_Pnt e = bac.Value( l ).XYZ() * scale;

      char c = 'M';

      out << "  <path id= \"" /*<< ViewName*/ << id << "\" d=\" ";

      out << c << " "
          << s.X() << " "
          << -s.Y()<< " ";

      c = 'L';

      out << c << " "
          << e.X() << " "
          << -e.Y()<< " ";

      out << "\" />" << std::endl;
    }
    else
    {
      GCPnts_TangentialDeflection pntGen(bac, angDef, linDef);

      const int nbPnt = pntGen.NbPoints();

      if ( nbPnt > 1 )
      {
        char c = 'M';

        out << "  <path id= \"" /*<< ViewName*/ << id << "\" d=\" ";

        for ( int index = 1; index <= nbPnt; ++index )
        {
          gp_XYZ pnt = bac.Value( pntGen.Parameter(index) ).XYZ();
          pnt *= scale;

          out << c << " " << pnt.X() << " " << -pnt.Y() << " ";
          c = 'L';
        }

        out << "\" />" << std::endl;
      }
    }
  }

  //-----------------------------------------------------------------------------

  TopoDS_Edge asBSpline(const BRepAdaptor_Curve& c,
                        int                      maxDegree)
  {
    double tol3D = 0.001;
    int maxSegment = 50;

    Handle(BRepAdaptor_Curve) hCurve = new BRepAdaptor_Curve(c);

    // Approximate the curve using a tolerance.
    Approx_Curve3d approx( hCurve, tol3D, GeomAbs_C0, maxSegment, maxDegree );

    if ( approx.IsDone() && approx.HasResult() )
    {
        Handle(Geom_BSplineCurve) spline = approx.Curve();

        BRepBuilderAPI_MakeEdge mkEdge( spline, spline->FirstParameter(), spline->LastParameter() );

        return mkEdge.Edge();
    }

    return TopoDS_Edge();
  }

  //-----------------------------------------------------------------------------

  void printBSpline(const BRepAdaptor_Curve& c,
                    int                      id,
                    const double             angDef,
                    const double             linDef,
                    const double             scale,
                    std::ostream&            out,
                    ActAPI_PlotterEntry      plotter = nullptr)
  {
    try
    {
      std::stringstream str;

      Handle(Geom_BSplineCurve) spline;

      double tol3D = 0.001;
      int maxDegree = 3, maxSegment = 100;

      Handle(BRepAdaptor_Curve) Curve = new BRepAdaptor_Curve(c);

      // Approximate.
      Approx_Curve3d approx( Curve, tol3D, GeomAbs_C0, maxSegment, maxDegree );

      if ( approx.IsDone() && approx.HasResult() )
      {
        spline = approx.Curve();
      }
      else
      {
        printGeneric( c, id, angDef, linDef, scale, out, plotter );

        return;
      }

      GeomConvert_BSplineCurveToBezierCurve crt( spline );

      int arcs = crt.NbArcs();

      str << "<path d=\"M";

      for ( int i = 1; i <= arcs; i++ )
      {
        Handle(Geom_BezierCurve) bezier = crt.Arc(i);

        int poles = bezier->NbPoles();

        if ( i == 1 )
        {
          gp_Pnt p1 = bezier->Pole(1);

          str << p1.X() << ", " << -p1.Y();
        }
        if ( bezier->Degree() == 3 )
        {
          if ( poles != 4 )
          {
            Standard_Failure::Raise( "Failed to export BSpline curve to SVG. Will be done in generic way." );
          }

          gp_Pnt p2 = bezier->Pole(2);
          gp_Pnt p3 = bezier->Pole(3);
          gp_Pnt p4 = bezier->Pole(4);

          str << " C"
              << p2.X() << ", " << -p2.Y() << " "
              << p3.X() << ", " << -p3.Y() << " "
              << p4.X() << ", " << -p4.Y() << " ";
        }
        else if ( bezier->Degree() == 2 )
        {
          if ( poles != 3 )
          {
            Standard_Failure::Raise( "Failed to export BSpline curve to SVG. Will be done in generic way." );
          }

          gp_Pnt p2 = bezier->Pole(2);
          gp_Pnt p3 = bezier->Pole(3);

          str << " Q"
              << p2.X() << ", " << -p2.Y() << " "
              << p3.X() << ", " << -p3.Y() << " ";
        }
        else if ( bezier->Degree() == 1 )
        {
          if ( poles != 2 )
          {
            Standard_Failure::Raise( "Failed to export BSpline curve to SVG. Will be done in generic way." );
          }

          gp_Pnt p2 = bezier->Pole(2);

          str << " L" << p2.X() << ", " << -p2.Y() << " ";
        }
        else
        {
          Standard_Failure::Raise( "Failed to export BSpline curve to SVG. Will be done in generic way." );
        }
      }

      str << "\" />";

      out << str.str();
    }
    catch ( Standard_Failure& )
    {
      printGeneric( c, id, angDef, linDef, scale, out, plotter );
    }
  }

  //-----------------------------------------------------------------------------

  void printBezier(const BRepAdaptor_Curve& c,
                   int                      id,
                   const double             angDef,
                   const double             linDef,
                   const double             scale,
                   std::ostream&            out,
                   ActAPI_PlotterEntry      plotter = nullptr)
  {
    try
    {
      std::stringstream str;

      str << "<path d=\"M";

      Handle(Geom_BezierCurve) bezier = c.Bezier();

      int poles = bezier->NbPoles();

      // If its a bezier with degree higher than 3 convert it into a B-spline.
      if ( bezier->Degree() > 3 || bezier->IsRational() )
      {
        TopoDS_Edge edge = asBSpline( c, 3 );

        if ( !edge.IsNull() )
        {
          BRepAdaptor_Curve spline( edge );

          printBSpline( spline, id, angDef, linDef, scale, out, plotter );
        }
        else
        {
          Standard_Failure::Raise( "Failed to export Bezier curve to SVG. Will be done in generic way." );
        }

        return;
      }

      gp_Pnt p1 = bezier->Pole(1);

      str << p1.X() << ", " << -p1.Y();

      if ( bezier->Degree() == 3 )
      {
        if ( poles != 4 )
        {
          Standard_Failure::Raise( "Failed to export Bezier curve to SVG. Will be done in generic way." );
        }

        gp_Pnt p2 = bezier->Pole(2);
        gp_Pnt p3 = bezier->Pole(3);
        gp_Pnt p4 = bezier->Pole(4);

        str << " C"
            << p2.X() << ", " << -p2.Y() << " "
            << p3.X() << ", " << -p3.Y() << " "
            << p4.X() << ", " << -p4.Y() << " ";
      }
      else if ( bezier->Degree() == 2 )
      {
        if ( poles != 3 )
        {
          Standard_Failure::Raise( "Failed to export Bezier curve to SVG. Will be done in generic way." );
        }

        gp_Pnt p2 = bezier->Pole(2);
        gp_Pnt p3 = bezier->Pole(3);

        str << " Q"
            << p2.X() << ", " << -p2.Y() << " "
            << p3.X() << ", " << -p3.Y() << " ";
      }
      else if ( bezier->Degree() == 1 )
      {
        if ( poles != 2 )
        {
          Standard_Failure::Raise( "Failed to export Bezier curve to SVG. Will be done in generic way." );
        }

        gp_Pnt p2 = bezier->Pole(2);

        str << " L" << p2.X() << ", " << -p2.Y() << " ";
      }
      else
      {
        Standard_Failure::Raise( "Failed to export Bezier curve to SVG. Will be done in generic way." );
      }

      str << "\" />";

      out << str.str();
    }
    catch (Standard_Failure&)
    {
      printGeneric( c, id, angDef, linDef, scale, out, plotter );
    }
  }

  //-----------------------------------------------------------------------------

  void printEllipse(const BRepAdaptor_Curve& c,
                    int                      id,
                    const double             angDef,
                    const double             linDef,
                    const double             scale,
                    std::ostream&            out,
                    ActAPI_PlotterEntry      plotter = nullptr)
  {
    gp_Elips ellp = c.Ellipse().Mirrored( gp::OX() ); // Flip Y-direction of ellipse.

    double r1 = ellp.MajorRadius();
    double r2 = ellp.MinorRadius();

    // If the minor radius is very small compared to the major radius
    // the geometry actually degenerates to a line.
    double ratio = std::min(r1, r2)/std::max(r1, r2);

    if ( ratio < 0.001 )
    {
      printGeneric( c, id, angDef, linDef, scale, out, plotter );

      return;
    }

    gp_Pnt p = ellp.Location();

    double f = c.FirstParameter();
    double l = c.LastParameter();

    gp_Pnt s = c.Value(f);
    gp_Pnt m = c.Value((l+f)/2.0);
    gp_Pnt e = c.Value(l);

    // Flip Y-direction of curve's points.
    s.SetY( -s.Y() );
    m.SetY( -m.Y() );
    e.SetY( -e.Y() );

    gp_Vec v1(m, s);
    gp_Vec v2(m, e);
    gp_Vec v3(0, 0, 1);

    double a = v3.DotCross(v1, v2);

    // A full ellipse.
    // See also https://developer.mozilla.org/en/SVG/Tutorial/Paths
    gp_Dir xaxis = ellp.XAxis().Direction();

    double angle = xaxis.AngleWithRef( gp_Dir(1, 0, 0), gp_Dir(0, 0, -1) );

    // To degrees.
    angle = ( angle / M_PI ) * 180.0;

    if ( fabs( l-f ) > 1.0 && s.SquareDistance(e) < 0.001 )
    {
      out << "<g transform = \"rotate(" << angle << ", " << p.X() << ", " << p.Y() << ")\">" << std::endl;
      out << "<ellipse cx =\"" << p.X() << "\" cy =\""
          << p.Y() << "\" rx =\"" << r1 << "\"  ry =\"" << r2 << "\"/>" << std::endl;
      out << "</g>" << std::endl;
    }
    else // Arc of ellipse.
    {
      char las = (l-f > M_PI) ? '1' : '0'; // Large-arc-flag.

      char swp = (a < 0) ? '1' : '0'; // Sweep-flag, i.e. clockwise (0) or counter-clockwise (1).

      out << "<path d=\"M" << s.X() <<  " " << s.Y()
          << " A" << r1 << " " << r2 << " "
          << angle << " " << las << " " << swp << " "
          << e.X() << " " << e.Y() << "\" />" << std::endl;
    }
  }

  //-----------------------------------------------------------------------------

  const TopoDS_Shape& build3dCurves(const TopoDS_Shape &shape)
  {
    TopExp_Explorer it;
    for ( it.Init( shape, TopAbs_EDGE ); it.More(); it.Next() )
    {
      BRepLib::BuildCurve3d( TopoDS::Edge( it.Current() ) );
    }

    return shape;
  }

}

//-----------------------------------------------------------------------------

asiAlgo_WriteSVG::asiAlgo_WriteSVG(ActAPI_ProgressEntry progress,
                                   ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{
}

//-----------------------------------------------------------------------------

bool asiAlgo_WriteSVG::WriteWithHLR(const TopoDS_Shape&   shape,
                                    const gp_Dir&         dir,
                                    const t_asciiString&  path,
                                    const double          tol,
                                    const t_drawingStyle& style)
{
  TIMER_NEW
  TIMER_GO

  // Build HLR.
  asiAlgo_BuildHLR buildHLR(shape);
  //
  if ( !buildHLR.Perform(dir, asiAlgo_BuildHLR::Mode_Precise) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot build HLR presentation.");
    return false;
  }

  TIMER_FINISH
  TIMER_COUT_RESULT_MSG("HLR discrete projection")

  TopoDS_Shape hlrResult = buildHLR.GetResult();

  /* Relocate the projection to XOY plane */
  {
    gp_Ax3 toCS  ( gp::XOY() );
    gp_Ax3 fromCS( gp::Origin(), dir );

    // Relocation transformation.
    gp_Trsf T = asiAlgo_Utils::GetAlignmentTrsf( toCS, fromCS );

    // Transform.
    hlrResult = BRepBuilderAPI_Transform( hlrResult, T, true );
  }

  TopoDS_Shape V = svg::build3dCurves(hlrResult);

  return Write(V, path, tol, style);
}

//-----------------------------------------------------------------------------

bool asiAlgo_WriteSVG::Write(const TopoDS_Shape&   shape,
                             const t_asciiString&  path,
                             const double          tol,
                             const t_drawingStyle& style)
{
  double xMin, yMin, zMin, xMax, yMax, zMax;
  asiAlgo_Utils::Bounds(shape, xMin, yMin, zMin, xMax, yMax, zMax, tol, false);

  // Compute scaling (if any).
  double scaleCoeff = 1.;
  //
  if ( style.CanvasMaxDim.has_value() )
  {
    if ( Abs(xMax - xMin) > Abs(yMax - yMin) )
    {
      scaleCoeff = *(style.CanvasMaxDim) / Abs(xMax - xMin);
    }
    else
    {
      scaleCoeff = *(style.CanvasMaxDim) / Abs(yMax - yMin);
    }
  }
  //
  xMin *= scaleCoeff;
  yMin *= scaleCoeff;
  zMin *= scaleCoeff;
  xMax *= scaleCoeff;
  yMax *= scaleCoeff;
  zMax *= scaleCoeff;

  // Working vars.
  const double width              = Abs(xMax - xMin);
  const double height             = Abs(yMax - yMin);
  const double maxDimension       = Max(width, height);
  const double scaledPadding      = maxDimension * style.CanvasPadding * style.PaddingScaleCoeff;
  const int    canvasWidth        = (int)std::round(width  + scaledPadding * 2);
  const int    canvasHeight       = (int)std::round(height + scaledPadding * 2);
  const double maxDimensionCanvas = Max(canvasWidth, canvasHeight);
  const double scaledLineWidth    = maxDimension / maxDimensionCanvas * style.LineWidthScaleCoeff;

  // Get results.
  std::stringstream result;
  //
  try
  {
    this->serialize(shape,
                    scaledLineWidth,
                    style.DiscrCurveAngDefl,
                    style.DiscrCurveLinDefl,
                    scaleCoeff,
                    result);
  }
  catch ( ... )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot print edges to SVG.");
    return false;
  }

  // Save results to file.
  std::ofstream FILE;
  FILE.open( path.ToCString(), std::ios::out | std::ios::trunc );
  //
  if ( !FILE.is_open() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot open file for SVG export.");
    return false;
  }

  TCollection_AsciiString head = "<svg width=\"";
  head += width;
  head += "\" height=\"";
  head += height;
  head += "\" saveAspectRatio=\"";
  head += "xMinYMin meet";
  head += "\" viewBox=\"";
  head += xMin - scaledPadding;
  head += " ";
  head += -yMax - scaledPadding;
  head += " ";
  head += canvasWidth;
  head += " ";
  head += canvasHeight;
  head += "\" xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\">\n\n";

  FILE << head
       << result.rdbuf()
       << "\n\n</svg>\n";

  return true;
}

//-----------------------------------------------------------------------------

void asiAlgo_WriteSVG::serialize(const TopoDS_Shape& shape,
                                 const double        lineWidth,
                                 const double        angDef,
                                 const double        linDef,
                                 const double        scale,
                                 std::stringstream&  out)
{
  if ( shape.IsNull() )
  {
    return;
  }

  std::string style =
    "<g fill=\"none\""
    " stroke=\"rgb(0, 0, 0)\""
    " stroke-linecap=\"round\""
    " stroke-linejoin=\"round\""
    " stroke-width=\"" + std::to_string(lineWidth) + "\">\n";

  out << style.c_str()
      << this->exportEdges(shape, angDef, linDef, scale)
      << "</g>"
      << std::endl;
}

//-----------------------------------------------------------------------------

std::string
  asiAlgo_WriteSVG::exportEdges(const TopoDS_Shape& input,
                                const double        angDef,
                                const double        linDef,
                                const double        scale)
{
  std::stringstream result;

  TopExp_Explorer edges( input, TopAbs_EDGE );

  for ( int i = 1; edges.More(); edges.Next(), ++i )
  {
    const TopoDS_Edge& edge = TopoDS::Edge( edges.Current() );

    BRepAdaptor_Curve adapt( edge );

    if ( adapt.GetType() == GeomAbs_Circle )
    {
      svg::printCircle( adapt, scale, result, m_plotter );
    }
    else if ( adapt.GetType() == GeomAbs_Ellipse )
    {
      svg::printEllipse( adapt, i, angDef, linDef, scale, result, m_plotter );
    }
    else if ( adapt.GetType() == GeomAbs_BSplineCurve )
    {
      svg::printBSpline( adapt, i, angDef, linDef, scale, result, m_plotter );
    }
    else if ( adapt.GetType() == GeomAbs_BezierCurve )
    {
      svg::printBezier( adapt, i, angDef, linDef, scale, result, m_plotter );
    }
    else
    {
      svg::printGeneric( adapt, i, angDef, linDef, scale, result, m_plotter );
    }
  }

  return result.str();
}
