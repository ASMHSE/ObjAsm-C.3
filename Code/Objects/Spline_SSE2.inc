; ==================================================================================================
; Title:      Spline_SSE2.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Spline object, SSE2 code.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code. Only xmm0-xmm5 are used.
;             See Spline.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

.const
align 16
SPL_x_Half    REAL8     2 dup(0.5)
SPL_x_Three   REAL8     2 dup(3.0)
SPL_x_Four    REAL8     2 dup(4.0)
SPL_x_Five    REAL8     2 dup(5.0)
SPL_x_Six     REAL8     2 dup(6.0)
SPL_x_Two     REAL8     2 dup(2.0)
SPL_x_Index   REAL8     0.0, 1.0
SPL_x_One     REAL8     1.0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  Spl_SSE2_Coeff
; Purpose:    Calculate the coefficients of a segment, 2 axes at once.
; Arguments:  Arg1: -> SPL_COEFF array, one per axis.
;             Arg2: -> Array of 4 POINTERs to the points.
;             Arg3: Number of axes.
;             Arg4: Curve type, SPL_XXX.
; Return:     Nothing.

align ALIGN_CODE
Spl_SSE2_Coeff proc uses xbx xdi xsi pCoeffs:POINTER, pPoints:POINTER, dAxes:DWORD, dCurve:DWORD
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
  xor esi, esi                                          ;Offset of the coordinates
  .while dCount != 0
    .if dCount >= 2
      cvtps2pd xmm0, QWORD ptr [xbx + xsi]              ;p1
      cvtps2pd xmm1, QWORD ptr [xcx + xsi]              ;p2
      cvtps2pd xmm2, QWORD ptr [xdx + xsi]              ;p3
      cvtps2pd xmm3, QWORD ptr [xdi + xsi]              ;p4
    .else                                               ;Don't read behind the points
      xorpd xmm0, xmm0
      xorpd xmm1, xmm1
      xorpd xmm2, xmm2
      xorpd xmm3, xmm3
      cvtss2sd xmm0, REAL4 ptr [xbx + xsi]
      cvtss2sd xmm1, REAL4 ptr [xcx + xsi]
      cvtss2sd xmm2, REAL4 ptr [xdx + xsi]
      cvtss2sd xmm3, REAL4 ptr [xdi + xsi]
    .endif

    ;xmm3 = -p1 + 3*p2 - 3*p3 + p4
    movapd xmm4, xmm1
    subpd xmm4, xmm2
    mulpd xmm4, XMMWORD ptr SPL_x_Three
    subpd xmm4, xmm0
    .if dType == SPL_BSPLINE
      addpd xmm3, xmm4
      divpd xmm3, XMMWORD ptr SPL_x_Six                 ;c3 = (-p1 + 3*p2 - 3*p3 + p4)/6
      movapd xmm5, xmm0
      addpd xmm5, xmm2                                  ;p1 + p3
      subpd xmm2, xmm0
      mulpd xmm2, XMMWORD ptr SPL_x_Half                ;c1 = (-p1 + p3)/2
      movapd xmm0, xmm1
      mulpd xmm0, XMMWORD ptr SPL_x_Four
      addpd xmm0, xmm5
      divpd xmm0, XMMWORD ptr SPL_x_Six                 ;c0 = (p1 + 4*p2 + p3)/6
      mulpd xmm5, XMMWORD ptr SPL_x_Half
      subpd xmm5, xmm1                                  ;c2 = (p1 + p3)/2 - p2
    .else
      movapd xmm5, xmm0
      addpd xmm5, xmm5
      subpd xmm5, xmm3                                  ;2*p1 - p4
      addpd xmm3, xmm4
      mulpd xmm3, XMMWORD ptr SPL_x_Half                ;c3 = (-p1 + 3*p2 - 3*p3 + p4)/2
      movapd xmm4, xmm2
      mulpd xmm4, XMMWORD ptr SPL_x_Four
      addpd xmm5, xmm4
      movapd xmm4, xmm1
      mulpd xmm4, XMMWORD ptr SPL_x_Five
      subpd xmm5, xmm4
      mulpd xmm5, XMMWORD ptr SPL_x_Half                ;c2 = (2*p1 - 5*p2 + 4*p3 - p4)/2
      subpd xmm2, xmm0
      mulpd xmm2, XMMWORD ptr SPL_x_Half                ;c1 = (-p1 + p3)/2
      movapd xmm0, xmm1                                 ;c0 = p2
    .endif

    movlpd [xax].SPL_COEFF.c0, xmm0
    movlpd [xax].SPL_COEFF.c1, xmm2
    movlpd [xax].SPL_COEFF.c2, xmm5
    movlpd [xax].SPL_COEFF.c3, xmm3
    .break .if dCount == 1
    movhpd [xax + sizeof(SPL_COEFF)].SPL_COEFF.c0, xmm0
    movhpd [xax + sizeof(SPL_COEFF)].SPL_COEFF.c1, xmm2
    movhpd [xax + sizeof(SPL_COEFF)].SPL_COEFF.c2, xmm5
    movhpd [xax + sizeof(SPL_COEFF)].SPL_COEFF.c3, xmm3
    add xax, 2*sizeof(SPL_COEFF)
    add xsi, 2*sizeof(REAL4)
    sub dCount, 2
  .endw
  ret
Spl_SSE2_Coeff endp

; --------------------------------------------------------------------------------------------------
; Macro:      SPL_SSE2_Axis
; Purpose:    Calculate a coordinate of 2 points. xmm0 = t of both points, xdx -> SPL_SPLAT.
; Return:     XReg = 2 REAL4 (low half).

SPL_SSE2_Axis macro XReg:req, Index:req
  movapd XReg, XMMWORD ptr [xdx + (4*Index + 3)*16]     ;;c0 + t*(c1 + t*(c2 + t*c3))
  mulpd XReg, xmm0
  addpd XReg, XMMWORD ptr [xdx + (4*Index + 2)*16]
  mulpd XReg, xmm0
  addpd XReg, XMMWORD ptr [xdx + (4*Index + 1)*16]
  mulpd XReg, xmm0
  addpd XReg, XMMWORD ptr [xdx + (4*Index + 0)*16]
  cvtpd2ps XReg, XReg
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Spl_SSE2_Points2, Spl_SSE2_Points3
; Purpose:    Calculate the points 0, 1, 2, ... of a segment, t = index/steps. 2 points at once.
; Arguments:  Arg1: -> Result, 2 or 3 REAL4 per point.
;             Arg2: -> SPL_COEFF array.
;             Arg3: Number of points, > 0.
;             Arg4: Steps per segment, > 0.
; Return:     Nothing.

for Axes, <2, 3>
align ALIGN_CODE
Spl_SSE2_Points&Axes proc uses xbx pDst:POINTER, pCoeffs:POINTER, dPoints:DWORD, dSteps:DWORD
  local bSplat[4*Axes*16 + 15]:BYTE, dDivisor:DWORD, pResult:POINTER

  m2m dDivisor, dSteps, eax
  m2m pResult, pDst, xax
  mov ebx, dPoints
  mov xax, pCoeffs
  lea xdx, bSplat                                       ;Each coefficient twice
  add xdx, 15
  and xdx, -16
  xor ecx, ecx
  .repeat
    movsd xmm0, REAL8 ptr [xax + sizeof(REAL8)*xcx]
    unpcklpd xmm0, xmm0
    movapd XMMWORD ptr [xdx], xmm0
    add xdx, 16
    inc ecx
  .until ecx == 4*Axes
  sub xdx, 4*Axes*16

  xorpd xmm0, xmm0
  cvtsi2sd xmm0, dDivisor
  movsd xmm5, SPL_x_One
  divsd xmm5, xmm0
  unpcklpd xmm5, xmm5                                   ;xmm5 = 1/steps
  movapd xmm4, XMMWORD ptr SPL_x_Index                  ;xmm4 = indices
  mov xcx, pResult
  .repeat
    movapd xmm0, xmm4
    mulpd xmm0, xmm5
    addpd xmm4, XMMWORD ptr SPL_x_Two
    SPL_SSE2_Axis xmm1, 0
    SPL_SSE2_Axis xmm2, 1
    unpcklps xmm1, xmm2                                 ;x0, y0, x1, y1
    if Axes eq 3
      SPL_SSE2_Axis xmm3, 2                             ;z0, z1
    endif
    movlps QWORD ptr [xcx], xmm1
    if Axes eq 3
      movss REAL4 ptr [xcx + 2*sizeof(REAL4)], xmm3
    endif
    .break .if ebx == 1
    movhps QWORD ptr [xcx + Axes*sizeof(REAL4)], xmm1
    if Axes eq 3
      shufps xmm3, xmm3, 1
      movss REAL4 ptr [xcx + 5*sizeof(REAL4)], xmm3
    endif
    add xcx, 2*Axes*sizeof(REAL4)
    sub ebx, 2
  .until ZERO?
  ret
Spl_SSE2_Points&Axes endp
endm

.const
align ALIGN_DATA
SPL_SSE2_Kernel SPL_KERNEL {\
  offset Spl_SSE2_Coeff, offset Spl_SSE2_Points2, offset Spl_SSE2_Points3 }

.code

endif


; ==================================================================================================
;    Object
; ==================================================================================================

SPL_THIS      textequ <Spline_SSE2>

SPL_GetKernel macro Reg:req
  lea Reg, SPL_SSE2_Kernel
endm

%include &ObjPath&Spline_Common.inc
