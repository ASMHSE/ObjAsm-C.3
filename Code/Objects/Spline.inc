; ==================================================================================================
; Title:      Spline.inc
; Author:     Leith Ketchell (July 2010), port and corrections G. Friedrich (December 2026)
; Version:    C.4.0
; Purpose:    ObjAsm support for B-spline and Catmull-Rom interpolation: common ancestor of Spline2D
;             and Spline3D.
; Notes:      Version C.1.0, July 2010
;               - Initial release (Splines.inc, 32 bit).
;             Version C.2.0, December 2026
;               - 32 and 64 bit. Ancestor Real4Vector instead of DwordCollection.
;               - Wrong coefficients of both curve types corrected.
;               - WalkPoints methods: pointers, coefficients of each segment and end of the list
;                 corrected. bLooping implemented.
;               - Init_TimeSpline: no value remains on the FPU stack.
;               - Advance: keeps the elapsed part of the next segment, skips several segments if
;                 necessary and stays at the end.
;             Version C.3.0, December 2026
;               - Split into Spline, Spline2D and Spline3D. The method names have no suffixes _2D and
;                 _3D any more. The variable dCurve selects the curve type, it replaces the separate
;                 BSpline_XXX and Catmull_XXX methods.
;               - New methods AddPoint and PutPoint in Spline2D and Spline3D.
;             Version C.4.0, December 2026
;               - The object code moved to Spline_Common.inc, Spline_SCL.inc, Spline_SSE2.inc and
;                 Spline_AVX2.inc. Same layout as PixelCanvas.
;               - New methods CalcCurve and LerpPoints, they calculate many points at once.
;
;             Spline_SCL:   scalar code (FPU).
;             Spline_SSE2:  SSE2 code.
;             Spline_AVX2:  uses the SSE2 code, see Spline_AVX2.inc.
;             Spline:       alias of one of them, depending on the CPU(...) option of SysSetup:
;                             - CPU(AVX2) or better selects Spline_AVX2.
;                             - CPU(SSE2) up to CPU(AVX) selects Spline_SSE2.
;                             - 64-bit targets always have SSE2 and select at least Spline_SSE2.
;             The same applies to Spline2D and Spline3D. All objects are always available and can
;             also be used with their own names, e.g. Spline2D_SCL. The methods are the same. Only
;             CalcCurve, LerpPoints and the coefficients use the SIMD code, all calculations are done
;             with REAL8 precision.
;             The selected objects always get SplineID, Spline2DID and Spline3DID. A stream can be
;             loaded by all programs, no matter which code they use.
; ==================================================================================================


; Use Spline2D or Spline3D. This object contains everything that doesn't depend on the number of
; coordinates per point. Descendants set dAxes and add the methods that receive points.
;
; Point list:   Insert the points with AddPoint and call WalkPoints_First. Then call WalkPoints_Next
;               in a loop, passing increasing values from 0.0 to 1.0. It returns
;                 eax = TRUE:           the point is on the FPU stack.
;                 eax = FALSE, edx = 0: t was above 1.0, moved to the next segment. Restart with 0.0.
;                 eax = FALSE, edx = 1: t was above 1.0 in the last segment, moved back to the first
;                                       one. Also returned if there are less than 4 points or if
;                                       WalkPoints_First was not called after AddPoint.
;
; Time:         Insert the points and call Init_TimeSpline. Then call Advance with the current time.
;
; Whole curve:  Insert the points and call CalcCurve. It writes the points to a buffer. This is the
;               fastest way to draw a curve.
;
; Direct use:   Call Init_Segment, passing 4 adjacent points. Then call Lerp, passing values from 0.0
;               to 1.0, or LerpPoints to get several points at once.
;
;              - - -
;        B- - /      \ - -C              A segment is the curve between the middle points B and C.
; A                                 D    Catmull-Rom splines pass through B and C, B-splines only
;                                        come near them but have a continuous curvature.
;
; Segments:     N points have N - 3 segments, or N segments if bLooping is TRUE (closed curve).
; Results:      2D: st(1) = x, st(0) = y.  3D: st(2) = x, st(1) = y, st(0) = z.
;               CalcCurve and LerpPoints write REAL4 values: x, y or x, y, z.
;               The methods need up to 3 free FPU registers in addition to the results.
; Changes:      dCurve and points (PutPoint) can be changed at any time. Call WalkPoints_First or
;               Init_TimeSpline again after inserting or deleting points or changing bLooping.
; Streams:      Load and Store (Real4Vector) process only the points, not dCurve and bLooping.


SPL_CATMULL_ROM       equ   0                           ;Values of dCurve
SPL_BSPLINE           equ   1
SPL_NONE              equ   -1                          ;dValid: coefficients must be calculated

SPL_MAX_AXES          equ   3

SPL_COEFF struct                                        ;c0 + c1*t + c2*t^2 + c3*t^3
  c0  REAL8   ?
  c1  REAL8   ?
  c2  REAL8   ?
  c3  REAL8   ?
SPL_COEFF ends

;Object IDs, see ObjIDs.inc. The selected objects get the main IDs
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  for Name, <Spline, Spline2D, Spline3D>
    Name&_SCL_ID      equ   Name&AltID
    Name&_SSE2_ID     equ   Name&Alt2ID
    Name&_AVX2_ID     equ   Name&ID
  endm
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  for Name, <Spline, Spline2D, Spline3D>
    Name&_SCL_ID      equ   Name&AltID
    Name&_SSE2_ID     equ   Name&ID
    Name&_AVX2_ID     equ   Name&Alt2ID
  endm
else
  for Name, <Spline, Spline2D, Spline3D>
    Name&_SCL_ID      equ   Name&ID
    Name&_SSE2_ID     equ   Name&AltID
    Name&_AVX2_ID     equ   Name&Alt2ID
  endm
endif

;Procedures that depend on the instruction set
SPL_CoeffProc   typedef proto :POINTER, :POINTER, :DWORD, :DWORD  ;-> SPL_COEFFs, -> 4 POINTERs,
PSPL_CoeffProc  typedef ptr SPL_CoeffProc                         ;axes, curve type
SPL_PointsProc  typedef proto :POINTER, :POINTER, :DWORD, :DWORD  ;-> Result, -> SPL_COEFFs,
PSPL_PointsProc typedef ptr SPL_PointsProc                        ;points, steps

SPL_KERNEL struct
  pCoeff      POINTER   ?                               ;Coefficients of a segment
  pPoints2    POINTER   ?                               ;Points of a segment, 2 axes
  pPoints3    POINTER   ?                               ;Points of a segment, 3 axes
SPL_KERNEL ends


; ==================================================================================================
;    Objects
; ==================================================================================================

%include &ObjPath&Spline_SCL.inc
%include &ObjPath&Spline_SSE2.inc
%include &ObjPath&Spline_AVX2.inc

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  @CatStr(%??ObjPfx, <Spline>) textequ @CatStr(%??ObjPfx, <Spline_AVX2>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <Spline>) textequ @CatStr(%??ObjPfx, <Spline_SSE2>)
else
  @CatStr(%??ObjPfx, <Spline>) textequ @CatStr(%??ObjPfx, <Spline_SCL>)
endif
