; ==================================================================================================
; Title:      Spline3D_Common.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    Spline3D object: declaration and methods.
; Notes:      Version C.1.1, December 2026
;               - Separated from Spline3D.inc.
;             This file is included once for each version of the object by Spline3D.inc, which defines
;             before:
;               SPL3_THIS:            Name of the object.
;               SPL3_ANCESTOR:        Name of the ancestor, one of the Spline objects.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     Spline3D
; Purpose:    List of 3D points with B-spline and Catmull-Rom interpolation. See Spline.inc.
; Notes:      - The capacity arguments of Init count REAL4 values, 3 per point.
;             - Point pointers passed to Init_Segment refer to 3 REAL4 values.

%Object &SPL3_THIS&, &SPL3_THIS&_ID, &SPL3_ANCESTOR&
  StaticMethod      AddPoint,   REAL4, REAL4, REAL4
  StaticMethod      PutPoint,   DWORD, REAL4, REAL4, REAL4

  RedefineVariable  dAxes,      3
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     Spline3D.AddPoint
; Purpose:    Insert a point at the end of the list. WalkPoints_First or Init_TimeSpline must be
;             called afterwards.
; Arguments:  Arg1: X coordinate.
;             Arg2: Y coordinate.
;             Arg3: Z coordinate.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

%Method &SPL3_THIS&.AddPoint, uses xsi, r4X:REAL4, r4Y:REAL4, r4Z:REAL4
  local Pnt[3]:REAL4

  SetObject xsi
  m2m Pnt[0*sizeof(REAL4)], r4X, eax
  m2m Pnt[1*sizeof(REAL4)], r4Y, eax
  m2m Pnt[2*sizeof(REAL4)], r4Z, eax
  OCall xsi.AppendPoint, addr Pnt
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline3D.PutPoint
; Purpose:    Change a point. It can be used at any time.
; Arguments:  Arg1: Index of the point.
;             Arg2: X coordinate.
;             Arg3: Y coordinate.
;             Arg4: Z coordinate.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

%Method &SPL3_THIS&.PutPoint, uses xsi, dIndex:DWORD, r4X:REAL4, r4Y:REAL4, r4Z:REAL4
  local Pnt[3]:REAL4

  SetObject xsi
  m2m Pnt[0*sizeof(REAL4)], r4X, eax
  m2m Pnt[1*sizeof(REAL4)], r4Y, eax
  m2m Pnt[2*sizeof(REAL4)], r4Z, eax
  OCall xsi.ReplacePoint, dIndex, addr Pnt
MethodEnd

endif
