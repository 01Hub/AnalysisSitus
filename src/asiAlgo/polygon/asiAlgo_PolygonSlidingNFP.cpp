//-----------------------------------------------------------------------------
// Created on: 27 December 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Quaoar Studio
// All rights reserved.
//
// This file is part of commercial software by Quaoar Studio LLC. It is
// furnished in accordance with the terms and conditions of the contract
// and with the inclusion of this copyright notice. This file or any part
// thereof may not be provided or otherwise made available to any third party.
//
// No ownership title to the software is transferred hereby.
//
// Quaoar Studio LLC makes no representation or warranties with respect to the
// performance of this software, and specifically disclaims any responsibility
// for any damages, special or consequential, connected with its use.
//-----------------------------------------------------------------------------

// Own include
#include "asiAlgo_PolygonSlidingNFP.h"

// Mobius includes
#include <mobius/cascade.h>

// floating point comparison tolerance
#define DEFAULT_TOL 1.e-9
#define SIGNALED 1

using namespace asiAlgo::polygon;
using namespace mobius;

namespace
{
  //! Evaluates the passed two-dimensional point in the XOY plane.
  gp_XYZ p3d(const std::optional<t_uv>& uv)
  {
    return gp_XYZ( uv->U(), uv->V(), 0. );
  }

  //! Evaluates the passed two-dimensional point in the XOY plane.
  gp_XYZ p3d(const t_uv& uv)
  {
    return gp_XYZ( uv.U(), uv.V(), 0. );
  }

  void DrawTouch(const SlidingNFP::t_touch& touch,
                 const t_ptr<geom_Polygon>& A,
                 const t_ptr<geom_Polygon>& B,
                 ActAPI_PlotterEntry        plotter)
  {
    //if ( touch.type == 0 )
    //{
    //  plotter.DRAW_POINT( ::p3d( (*A)[touch.A] ), Color_Red, "touch0" );
    //}
    //else if ( touch.type == 1 ) // {1, nexti, j}
    //{
    //  plotter.DRAW_LINK( ::p3d( (*A)[touch.A - 1] ),
    //                     ::p3d( (*A)[touch.A] ),
    //                     Color_Red,
    //                    "touch1" );

    //  t_uv B( (*B)[touch.B].U() + B->ChangeShift().U(),
    //          (*B)[touch.B].V() + B->ChangeShift().V() );

    //  plotter.DRAW_POINT( ::p3d(B), Color_Red, "touch1" );
    //}
    //else if ( touch.type == 2 ) // {2, i, nextj}
    //{
    //  t_uv B1( (*B)[touch.B - 1].U() + B->ChangeShift().U(),
    //           (*B)[touch.B - 1].V() + B->ChangeShift().V() );
    //  t_uv B2( (*B)[touch.B].U() + B->ChangeShift().U(),
    //           (*B)[touch.B].V() + B->ChangeShift().V() );

    //  plotter.DRAW_LINK( ::p3d(B1),
    //                     ::p3d(B2),
    //                     Color_Red,
    //                    "touch2" );

    //  plotter.DRAW_POINT( ::p3d( (*A)[touch.A] ), Color_Red, "touch2" );
    //}
  }

  bool _almostEqual(const double a,
                    const double b,
                    const double tolerance = 0)
  {
    double tol;

    if ( !tolerance )
    {
      tol = DEFAULT_TOL;
    }
    return Abs(a - b) < tol;
  }

  // Returns true if the passed point `p` lies on the line segment defined by
  // the vertices `A` and `B`, but not at any endpoints.
  bool _onSegment(const t_uv& A,
                  const t_uv& B,
                  const t_uv& p)
  {
    // vertical line
    if ( _almostEqual( A.U(), B.U() ) &&
         _almostEqual( p.U(), A.U() ) ) // X coordinate of three points is the same.
    {
      if ( !_almostEqual( p.V(), B.V() ) && // Y coordinate is different
           !_almostEqual( p.V(), A.V() ) &&
           ( p.V() < Max( B.V(), A.V() ) && p.V() > Min( B.V(), A.V() ) ) )
      {
        // Y coordinate of `P` is between `A` and `B`, no matter the order.
        return true;
      }
      else
      {
        return false;
      }
    }

    // horizontal line
    if ( _almostEqual( A.V(), B.V() ) &&
         _almostEqual( p.V(), A.V() ) ) // Y coordinate of three points is the same.
    {
      if ( !_almostEqual( p.U(), B.U() ) && // X coordinate is different
           !_almostEqual( p.U(), A.U() ) &&
           ( p.U() < Max( B.U(), A.U() ) && p.U() > Min( B.U(), A.U() ) ) )
      {
        // X coordinate of `P` is between `A` and `B`, no matter the order.
        return true;
      }
      else
      {
        return false;
      }
    }

    // range check
    if ( ( p.U() < A.U() && p.U() < B.U() ) ||
         ( p.U() > A.U() && p.U() > B.U() ) ||
         ( p.V() < A.V() && p.V() < B.V() ) ||
         ( p.V() > A.V() && p.V() > B.V() ) )
    {
      return false;
    }

    // exclude end points
    if( ( _almostEqual( p.U(), A.U() ) && _almostEqual( p.V(), A.V() ) ) ||
        ( _almostEqual( p.U(), B.U() ) && _almostEqual( p.V(), B.V() ) ) )
    {
      return false;
    }

    double cross = ( p.V() - A.V() )*( B.U() - A.U() )
                 - ( p.U() - A.U() )*( B.V() - A.V() );

    if ( Abs(cross) > DEFAULT_TOL )
    {
      return false;
    }

    double dot = ( p.U() - A.U() )*( B.U() - A.U() )
               + ( p.V() - A.V() )*( B.V() - A.V() );

    if ( dot < 0 || _almostEqual(dot, 0) )
    {
      return false;
    }

    double len2 = ( B.U() - A.U() )*( B.U() - A.U() )
                + ( B.V() - A.V() )*( B.V() - A.V() );

    if ( dot > len2 || _almostEqual(dot, len2) )
    {
      return false;
    }

    return true;
  }
}

//-----------------------------------------------------------------------------

// Given a static polygon `A` and a movable polygon `B`, computes a
// no-fit polygon by orbiting `B` about `A`.
//
// If the `inside` flag is set, `B` is orbited inside of
// `A` rather than outside. If the `searchEdges` flag is set, all edges of `A` are
// explored for NFPs - multiple.
bool SlidingNFP::operator()(const t_ptr<geom_Polygon>& A,
                            const t_ptr<geom_Polygon>& B,
                            t_ptr<geom_Polygon>&       res,
                            const bool                 animate,
                            const int                  state) const
{
  //int currentState = -1;

  //if ( A->NbPoles() < 3 || B->NbPoles() < 3 )
  //  return false;

  //A->ChangeShift() = t_uv(); // reset to origin

  //m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace(A), Color_White, 1., true, "A" );

  //int i, j;

  //double    minA      = (*A)[0].V();
  //int       minAindex = 0;
  //const int nbPoles_A = A->NbPoles();

  //double    maxB      = (*B)[0].V();
  //int       maxBindex = 0;
  //const int nbPoles_B = B->NbPoles();

  //for ( i = 1; i < nbPoles_A; ++i )
  //{
  //  (*A)[i].ChangeFlags() = 0;

  //  if ( (*A)[i].V() < minA )
  //  {
  //    minA = (*A)[i].V();
  //    minAindex = i;
  //  }
  //}

  //for ( i = 1; i < nbPoles_B; ++i )
  //{
  //  (*B)[i].ChangeFlags() = 0;

  //  if ( (*B)[i].V() > maxB )
  //  {
  //    maxB = (*B)[i].V();
  //    maxBindex = i;
  //  }
  //}

  //std::optional<t_uv> startpoint;

  ///*if(!inside)*/
  //{
  //  m_plotter.DRAW_POINT( ::p3d( (*A)[minAindex] ), Color_White, "minA" );
  //  m_plotter.DRAW_POINT( ::p3d( (*B)[maxBindex] ), Color_Violet, "maxB" );

  //  // shift B such that the bottom-most point of B is at the top-most point of A. This guarantees an initial placement with no intersections
  //  startpoint = (*A)[minAindex] - (*B)[maxBindex];
  //}
		//	//else{
		//	//	// no reliable heuristic for inside
		//	//	var startpoint = this.searchStartPoint(A,B,true);
		//	//}

  //std::vector<t_uv> NFPlist;

  //while ( startpoint.has_value() )
  //{
  //  // Check if the diagnostics is enabled.
  //  currentState++;
  //  //
  //  if ( currentState == state )
  //  {
  //    m_progress.SendLogMessage(LogWarn(Normal) << "Execution stopped by request at the state %1."
  //                                              << state);
  //    return true;
  //  }

  //  // Move `B`.
  //  //B->Move(*startpoint);
  //  B->ChangeShift() = *startpoint;

  //  m_plotter.DRAW_VECTOR_AT( ::p3d( (*A)[minAindex] ), ::p3d(startpoint), Color_Yellow, "startpoint" );
  //  m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace(B), Color_Violet, 1., true, "B" );

  //  // maintain a list of touching points/edges
  //  std::vector<t_touch> touching;

  //  std::optional<t_vec> prevvector; // keep track of previous vector
  //  t_uv NFP = t_uv(
  //    (*B)[0].U() + B->ChangeShift().U(),
  //    (*B)[0].V() + B->ChangeShift().V()
  //  );

  //  double referencex = (*B)[0].U() + B->ChangeShift().U();
  //  double referencey = (*B)[0].V() + B->ChangeShift().V();
  //  double startx = referencex;
  //  double starty = referencey;
  //  int    counter = 0;

  //  while ( counter < 10*(nbPoles_A + nbPoles_B) )
  //  {
  //    touching.clear();

  //    // Find touching vertices/edges.
  //    for ( i = 0; i < nbPoles_A; i++ )
  //    {
  //      int nexti = (i == nbPoles_A - 1) ? 0 : i + 1;

  //      for ( j = 0; j < nbPoles_B; j++ )
  //      {
  //        int nextj = (j == nbPoles_B - 1) ? 0 : j + 1;

  //        if ( ::_almostEqual( (*A)[i].U(), (*B)[j].U() + B->ChangeShift().U() ) &&
  //             ::_almostEqual( (*A)[i].V(), (*B)[j].V() + B->ChangeShift().V() ) )
  //        {
  //          // `B` touches `A` at a vertex.
  //          touching.push_back( {0, i, j} );

  //          //::DrawTouch(touching[touching.size() - 1], A, B, m_plotter);
  //        }
  //        else if ( _onSegment( (*A)[i],
  //                              (*A)[nexti],
  //                              t_uv( (*B)[j].U() + B->ChangeShift().U(),
  //                                    (*B)[j].V() + B->ChangeShift().V() ) ) )
  //        {
  //          // j-th vertex of `B` is on a segment of `A`.
  //          touching.push_back( {1, nexti, j} );

  //          //::DrawTouch(touching[touching.size() - 1], A, B, m_plotter);
  //        }
  //        else if ( _onSegment( t_uv( (*B)[j].U() + B->ChangeShift().U(),
  //                                    (*B)[j].V() + B->ChangeShift().V() ),
  //                              t_uv( (*B)[nextj].U() + B->ChangeShift().U(),
  //                                    (*B)[nextj].V() + B->ChangeShift().V() ),
  //                              (*A)[i]) )
  //        {
  //          // i-th vertex of `A` is on a segment of `B`.
  //          touching.push_back( {2, i, nextj} );

  //          //::DrawTouch(touching[touching.size() - 1], A, B, m_plotter);
  //        }
  //      }
  //    } // [end] find touches

  //    // generate translation vectors from touching vertices/edges
  //    std::vector<t_vec> vectors;
  //    //
  //    for ( i = 0; i < (int) ( touching.size() ); i++ )
  //    {
  //      t_uv& vertexA = (*A)[touching[i].A];
  //      vertexA.ChangeFlags() = SIGNALED;

  //      // adjacent A vertices
  //      int prevAindex = touching[i].A - 1;
  //      int nextAindex = touching[i].A + 1;

  //      prevAindex = (prevAindex < 0) ? nbPoles_A - 1 : prevAindex; // loop
  //      nextAindex = (nextAindex >= nbPoles_A) ? 0 : nextAindex; // loop

  //      t_uv& prevA = (*A)[prevAindex];
  //      t_uv& nextA = (*A)[nextAindex];

  //      // adjacent B vertices
  //      t_uv& vertexB = (*B)[touching[i].B];

  //      int prevBindex = touching[i].B - 1;
  //      int nextBindex = touching[i].B + 1;

  //      prevBindex = (prevBindex < 0) ? nbPoles_B - 1 : prevBindex; // loop
  //      nextBindex = (nextBindex >= nbPoles_B) ? 0 : nextBindex; // loop

  //      t_uv& prevB = (*B)[prevBindex];
  //      t_uv& nextB = (*B)[nextBindex];

  //      if ( touching[i].type == 0 )
  //      {
  //        t_vec vA1 = {
  //          prevA.U() - vertexA.U(),
  //          prevA.V() - vertexA.V(),
  //          vertexA,
  //          prevA
  //        };

  //        t_vec vA2 = {
  //          nextA.U() - vertexA.U(),
  //          nextA.V() - vertexA.V(),
  //          vertexA,
  //          nextA
  //        };

  //        // B vectors need to be inverted
  //        t_vec vB1 = {
  //          vertexB.U() - prevB.U(),
  //          vertexB.V() - prevB.V(),
  //          prevB,
  //          vertexB
  //        };

  //        t_vec vB2 = {
  //          vertexB.U() - nextB.U(),
  //          vertexB.V() - nextB.V(),
  //          nextB,
  //          vertexB
  //        };

  //        vectors.push_back(vA1);
  //        vectors.push_back(vA2);
  //        vectors.push_back(vB1);
  //        vectors.push_back(vB2);
  //      }
  //      else if ( touching[i].type == 1 )
  //      {
  //        vectors.push_back({
  //          vertexA.U() - ( vertexB.U() + B->ChangeShift().U() ),
  //          vertexA.V() - ( vertexB.V() + B->ChangeShift().V() ),
  //          prevA,
  //          vertexA
  //        });

  //        vectors.push_back({
  //          prevA.U() - ( vertexB.U() + B->ChangeShift().U() ),
  //          prevA.V() - ( vertexB.V() + B->ChangeShift().V() ),
  //          vertexA,
  //          prevA
  //        });
  //      }
  //      else if ( touching[i].type == 2 )
  //      {
  //        vectors.push_back({
  //          vertexA.U() - ( vertexB.U() + B->ChangeShift().U() ),
  //          vertexA.V() - ( vertexB.V() + B->ChangeShift().V() ),
  //          prevB,
  //          vertexB
  //        });

  //        vectors.push_back({
  //          vertexA.U() - ( prevB.U() + B->ChangeShift().U() ),
  //          vertexA.V() - ( prevB.V() + B->ChangeShift().V() ),
  //          vertexB,
  //          prevB
  //        });
  //      }
  //    }

  //    // todo: there should be a faster way to reject vectors that will
  //    //       cause immediate intersection. For now just check them all
  // //   std::optional<t_uv> translate;
  // //   var maxd = 0;
  // //   //
  // //   for ( i = 0; i < (int) ( vectors.size() ); ++i )
  // //   {
  // //     if ( vectors[i].u == 0 && vectors[i].v == 0 )
  // //     {
  // //       continue;
  // //     }

  // //     // if this vector points us back to where we came from, ignore it.
  // //     // ie cross product = 0, dot product < 0
  // //     if ( prevvector.has_value() && vectors[i].v*prevvector->v + vectors[i].u*prevvector->u < 0)
  // //     {
  // //       // compare magnitude with unit vectors
  // //       double vectorlength = Sqrt(vectors[i].u*vectors[i].u + vectors[i].v*vectors[i].v);
  // //       t_uv unitv = {vectors[i].u/vectorlength, vectors[i].v/vectorlength};

  // //       double prevlength = Sqrt(prevvector->u*prevvector->u + prevvector->v*prevvector->v);
  // //       t_uv prevunit = {prevvector->u/prevlength, prevvector->v/prevlength};

  // //       // we need to scale down to unit vectors to normalize vector length. Could also just do a tan here
  // //       if( Abs( unitv.V()*prevunit.U() - unitv.U()*prevunit.V() ) < 0.0001)
  // //       {
  // //         continue;
  // //       }
  // //     }

  // //     const double d = this.polygonSlideDistance(A, B, vectors[i], true);
		//	//	var vecd2 = vectors[i].x*vectors[i].x + vectors[i].y*vectors[i].y;
		//	//			
		//	//	if(d === null || d*d > vecd2){
		//	//		var vecd = Math.sqrt(vectors[i].x*vectors[i].x + vectors[i].y*vectors[i].y);
		//	//		d = vecd;
		//	//	}
		//	//			
		//	//	if(d !== null && d > maxd){
		//	//		maxd = d;
		//	//		translate = vectors[i];
		//	//	}
		//	//}
		//	//		
		//	//		
		//	//if(translate === null || _almostEqual(maxd, 0)){
		//	//	// didn't close the loop, something went wrong here
		//	//	NFP = null;
		//	//	break;
		//	//}
		//	//		
		//	//translate.start.marked = true;
		//	//translate.end.marked = true;
		//	//		
		//	//prevvector = translate;
		//	//		
		//	//// trim
		//	//var vlength2 = translate.x*translate.x + translate.y*translate.y;
		//	//if(maxd*maxd < vlength2 && !_almostEqual(maxd*maxd, vlength2)){
		//	//	var scale = Math.sqrt((maxd*maxd)/vlength2);
		//	//	translate.x *= scale;
		//	//	translate.y *= scale;
		//	//}
		//	//							
		//	//referencex += translate.x;
		//	//referencey += translate.y;
		//	//		
		//	//if(_almostEqual(referencex, startx) && _almostEqual(referencey, starty)){
		//	//	// we've made a full loop
		//	//	break;
		//	//}
		//	//		
		//	//// if A and B start on a touching horizontal line, the end point may not be the start point
		//	//var looped = false;
		//	//if(NFP.length > 0){
		//	//	for(i=0; i<NFP.length-1; i++){
		//	//		if(_almostEqual(referencex, NFP[i].x) && _almostEqual(referencey, NFP[i].y)){
		//	//			looped = true;
		//	//		}
		//	//	}
		//	//}
		//	//		
		//	//if(looped){
		//	//	// we've made a full loop
		//	//	break;
		//	//}
		//	//		
		//	//NFP.push({
		//	//	x: referencex,
		//	//	y: referencey
		//	//});
		//	//		
		//	//B.offsetx += translate.x;
		//	//B.offsety += translate.y;
		//			
		//	counter++;
  //  }

  ////  if(NFP && NFP.length > 0)
  ////  {
  ////    NFPlist.push(NFP);
  ////  }

		////if(!searchEdges){
		////	// only get outer NFP or first inner NFP
		////	break;
		////}

  //  startpoint = this->searchStartPoint(A,B,false,NFPlist);
  //}

  //res = NFPlist;
  return true;
}

// searches for an arrangement of A and B such that they do not overlap
// if an NFP is given, only search for startpoints that have not already been traversed in the given NFP
std::optional<mobius::t_uv>
  SlidingNFP::searchStartPoint(const mobius::t_ptr<mobius::geom_Polygon>& A,
                               const mobius::t_ptr<mobius::geom_Polygon>& B,
                               const bool                                 inside,
                               const std::vector<mobius::t_uv>&           NFP) const
{
	//// clone arrays
	//A = A.slice(0);
	//B = B.slice(0);
	//		
	//// close the loop for polygons
	//if(A[0] != A[A.length-1]){
	//	A.push(A[0]);
	//}
	//		
	//if(B[0] != B[B.length-1]){
	//	B.push(B[0]);
	//}
	//					
	//for(var i=0; i<A.length-1; i++){
	//	if(!A[i].marked){
	//		A[i].marked = true;
	//		for(var j=0; j<B.length; j++){
	//			B.offsetx = A[i].x - B[j].x;
	//			B.offsety = A[i].y - B[j].y;
	//					
	//			var Binside = null;
	//			for(var k=0; k<B.length; k++){
	//				var inpoly = this.pointInPolygon({x: B[k].x + B.offsetx, y: B[k].y + B.offsety}, A);
	//				if(inpoly !== null){
	//					Binside = inpoly;
	//					break;
	//				}
	//			}
	//					
	//			if(Binside === null){ // A and B are the same
	//				return null;
	//			}
	//										
	//			var startPoint = {x: B.offsetx, y: B.offsety};	
	//			if(((Binside && inside) || (!Binside && !inside)) && !this.intersect(A,B) && !inNfp(startPoint, NFP)){
	//				return startPoint;
	//			}
	//					
	//			// slide B along vector
	//			var vx = A[i+1].x - A[i].x;
	//			var vy = A[i+1].y - A[i].y;
	//											
	//			var d1 = this.polygonProjectionDistance(A,B,{x: vx, y: vy});
	//			var d2 = this.polygonProjectionDistance(B,A,{x: -vx, y: -vy});
	//					
	//			var d = null;
	//					
	//			// todo: clean this up
	//			if(d1 === null && d2 === null){
	//				// nothin
	//			}
	//			else if(d1 === null){
	//				d = d2;
	//			}
	//			else if(d2 === null){
	//				d = d1;
	//			}
	//			else{
	//				d = Math.min(d1,d2);
	//			}
	//											
	//			// only slide until no longer negative
	//			// todo: clean this up
	//			if(d !== null && !_almostEqual(d,0) && d > 0){
	//						
	//			}
	//			else{
	//				continue;
	//			}
	//					
	//			var vd2 = vx*vx + vy*vy;
	//					
	//			if(d*d < vd2 && !_almostEqual(d*d, vd2)){
	//				var vd = Math.sqrt(vx*vx + vy*vy);
	//				vx *= d/vd;
	//				vy *= d/vd;
	//			}
	//					
	//			B.offsetx += vx;
	//			B.offsety += vy;
	//						
	//			for(k=0; k<B.length; k++){
	//				var inpoly = this.pointInPolygon({x: B[k].x + B.offsetx, y: B[k].y + B.offsety}, A);
	//				if(inpoly !== null){
	//					Binside = inpoly;
	//					break;
	//				}
	//			}
	//			startPoint = {x: B.offsetx, y: B.offsety};
	//			if(((Binside && inside) || (!Binside && !inside)) && !this.intersect(A,B) && !inNfp(startPoint, NFP)){
	//				return startPoint;
	//			}
	//		}
	//	}
	//}
  return std::nullopt;
}

//double SlidingNFP::polygonSlideDistance(const t_ptr<geom_Polygon>& A,
//                                        const t_ptr<geom_Polygon>& B,
//                                        const t_vec&               direction,
//                                        const bool                 ignoreNegative) const
//{
//			
//			var A1, A2, B1, B2, Aoffsetx, Aoffsety, Boffsetx, Boffsety;
//			
//			Aoffsetx = A.offsetx || 0;
//			Aoffsety = A.offsety || 0;
//			
//			Boffsetx = B.offsetx || 0;
//			Boffsety = B.offsety || 0;
//			
//			A = A.slice(0);
//			B = B.slice(0);
//			
//			// close the loop for polygons
//			if(A[0] != A[A.length-1]){
//				A.push(A[0]);
//			}
//			
//			if(B[0] != B[B.length-1]){
//				B.push(B[0]);
//			}
//			
//			var edgeA = A;
//			var edgeB = B;
//
//			var distance = null;
//			var p, s1, s2, d;
//			
//			
//			var dir = _normalizeVector(direction);
//			
//			var normal = {
//				x: dir.y,
//				y: -dir.x
//			};
//			
//			var reverse = {
//				x: -dir.x,
//				y: -dir.y,
//			};
//			
//			for(var i=0; i<edgeB.length-1; i++){
//				var mind = null;
//				for(var j=0; j<edgeA.length-1; j++){
//					A1 = {x: edgeA[j].x + Aoffsetx, y: edgeA[j].y + Aoffsety};
//					A2 = {x: edgeA[j+1].x + Aoffsetx, y: edgeA[j+1].y + Aoffsety};
//					B1 = {x: edgeB[i].x + Boffsetx, y: edgeB[i].y + Boffsety};
//					B2 = {x: edgeB[i+1].x + Boffsetx, y: edgeB[i+1].y + Boffsety};
//										
//					if((_almostEqual(A1.x, A2.x) && _almostEqual(A1.y, A2.y)) || (_almostEqual(B1.x, B2.x) && _almostEqual(B1.y, B2.y))){
//						continue; // ignore extremely small lines
//					}
//					
//					d = this.segmentDistance(A1, A2, B1, B2, dir);
//					
//					if(d !== null && (distance === null || d < distance)){
//						if(!ignoreNegative || d > 0 || _almostEqual(d, 0)){
//							distance = d;
//						}
//					}
//				}	
//			}
//			return distance;
//		},
