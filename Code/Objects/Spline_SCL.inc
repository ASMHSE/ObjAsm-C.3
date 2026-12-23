; ==================================================================================================
; Title:      Spline_SCL.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Spline object, scalar code (FPU).
; Notes:      Version C.1.0, December 2026
;               - Initial release, coefficients separated from Spline.inc.
;             See Spline.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

.const
r4Spl_Half    REAL4   0.5
r4Spl_3       REAL4   3.0
r4Spl_4       REAL4   4.0
r4Spl_5       REAL4   5.0
r4Spl_6       REAL4   6.0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  Spl_SCL_Coeff
; Purpose:    Calculate the coefficients of a segment.
; Arguments:  Arg1: -> SPL_COEFF array, one per axis.
;             Arg2: -> Array of 4 POINTERs to the points.
;             Arg3: Number of axes.
;             Arg4: Curve type, SPL_XXX.
; Return:     Nothing.

align ALIGN_CODE
Spl_SCL_Coeff proc uses xbx xdi pCoeffs:POINTER, pPoints:POINTER, dAxes:DWORD, dCurve:DWORD
  local dCount:DWORD, dType:DWORD, pResult:POINTER

  m2m dCount, dAxes, eax
  m2m dType, dCurve, eax
  m2m pResult, pCoeffs, xax
  mov xax, pPoints
  mov xbx, [xax + 0*sizeof(POINTER)]
  mov xcx, [xax + 1*sizeof(POINTER)]
  mov xdx, [xax + 2*sizeof(POINTER)]
  mov xdi, [xax + 3*sizeof(POINTER)]
  mov xax, pResult
  .while dCount != 0
    .if dType == SPL_BSPLINE
      ;c0 = (p1 + 4*p2 + p3)/6
      fld REAL4 ptr [xcx]
      fmul r4Spl_4
      fadd REAL4 ptr [xbx]
      fadd REAL4 ptr [xdx]
      fdiv r4Spl_6
      fstp [xax].SPL_COEFF.c0
      ;c1 = (-3*p1 + 3*p3)/6
      fld REAL4 ptr [xdx]
      fsub REAL4 ptr [xbx]
      fmul r4Spl_Half
      fstp [xax].SPL_COEFF.c1
      ;c2 = (3*p1 - 6*p2 + 3*p3)/6
      fld REAL4 ptr [xbx]
      fadd REAL4 ptr [xdx]
      fmul r4Spl_Half
      fsub REAL4 ptr [xcx]
      fstp [xax].SPL_COEFF.c2
      ;c3 = (-p1 + 3*p2 - 3*p3 + p4)/6
      fld REAL4 ptr [xcx]
      fsub REAL4 ptr [xdx]
      fmul r4Spl_3
      fsub REAL4 ptr [xbx]
      fadd REAL4 ptr [xdi]
      fdiv r4Spl_6
      fstp [xax].SPL_COEFF.c3
    .else
      ;c0 = p2
      fld REAL4 ptr [xcx]
      fstp [xax].SPL_COEFF.c0
      ;c1 = (-p1 + p3)/2
      fld REAL4 ptr [xdx]
      fsub REAL4 ptr [xbx]
      fmul r4Spl_Half
      fstp [xax].SPL_COEFF.c1
      ;c2 = (2*p1 - 5*p2 + 4*p3 - p4)/2
      fld REAL4 ptr [xbx]
      fadd st(0), st(0)
      fld REAL4 ptr [xcx]
      fmul r4Spl_5
      fsubp st(1), st(0)
      fld REAL4 ptr [xdx]
      fmul r4Spl_4
      faddp st(1), st(0)
      fsub REAL4 ptr [xdi]
      fmul r4Spl_Half
      fstp [xax].SPL_COEFF.c2
      ;c3 = (-p1 + 3*p2 - 3*p3 + p4)/2
      fld REAL4 ptr [xcx]
      fsub REAL4 ptr [xdx]
      fmul r4Spl_3
      fsub REAL4 ptr [xbx]
      fadd REAL4 ptr [xdi]
      fmul r4Spl_Half
      fstp [xax].SPL_COEFF.c3
    .endif
    add xbx, sizeof(REAL4)                              ;Next axis
    add xcx, sizeof(REAL4)
    add xdx, sizeof(REAL4)
    add xdi, sizeof(REAL4)
    add xax, sizeof(SPL_COEFF)
    dec dCount
  .endw
  ret
Spl_SCL_Coeff endp

; --------------------------------------------------------------------------------------------------
; Macro:      SPL_SCL_Axis
; Purpose:    Calculate and store a coordinate. st(0) = t, st(1) = 1/steps.

SPL_SCL_Axis macro Index:req
  fld [xdx + Index*sizeof(SPL_COEFF)].SPL_COEFF.c3      ;;c0 + t*(c1 + t*(c2 + t*c3))
  fmul st(0), st(1)
  fadd [xdx + Index*sizeof(SPL_COEFF)].SPL_COEFF.c2
  fmul st(0), st(1)
  fadd [xdx + Index*sizeof(SPL_COEFF)].SPL_COEFF.c1
  fmul st(0), st(1)
  fadd [xdx + Index*sizeof(SPL_COEFF)].SPL_COEFF.c0
  fstp REAL4 ptr [xcx + Index*sizeof(REAL4)]
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Spl_SCL_Points2, Spl_SCL_Points3
; Purpose:    Calculate the points 0, 1, 2, ... of a segment, t = index/steps.
; Arguments:  Arg1: -> Result, 2 or 3 REAL4 per point.
;             Arg2: -> SPL_COEFF array.
;             Arg3: Number of points, > 0.
;             Arg4: Steps per segment, > 0.
; Return:     Nothing.

for Axes, <2, 3>
align ALIGN_CODE
Spl_SCL_Points&Axes proc uses xbx pDst:POINTER, pCoeffs:POINTER, dPoints:DWORD, dSteps:DWORD
  local dIndex:DWORD, dDivisor:DWORD, pResult:POINTER

  m2m dDivisor, dSteps, eax
  m2m pResult, pDst, xax
  mov ebx, dPoints
  mov xdx, pCoeffs
  mov xcx, pResult
  mov dIndex, 0
  fld1
  fidiv dDivisor
  .repeat
    fild dIndex
    fmul st(0), st(1)
    SPL_SCL_Axis 0
    SPL_SCL_Axis 1
    if Axes eq 3
      SPL_SCL_Axis 2
    endif
    fstp st(0)
    add xcx, Axes*sizeof(REAL4)
    inc dIndex
    dec ebx
  .until ZERO?
  fstp st(0)
  ret
Spl_SCL_Points&Axes endp
endm

.const
align ALIGN_DATA
SPL_SCL_Kernel SPL_KERNEL {\
  offset Spl_SCL_Coeff, offset Spl_SCL_Points2, offset Spl_SCL_Points3 }

.code

endif


; ==================================================================================================
;    Object
; ==================================================================================================

SPL_THIS      textequ <Spline_SCL>

SPL_GetKernel macro Reg:req
  lea Reg, SPL_SCL_Kernel
endm

%include &ObjPath&Spline_Common.inc
