; ==================================================================================================
; Title:      Spline2D.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support for B-spline and Catmull-Rom curves in 2D.
; Notes:      Version C.1.0, December 2026
;               - Initial release, separated from Spline.inc.
;             Version C.1.1, December 2026
;               - Versions Spline2D_SCL, Spline2D_SSE2 and Spline2D_AVX2, the object code moved to
;                 Spline2D_Common.inc. Spline2D is an alias of one of them, see Spline.inc.
; ==================================================================================================


SPL2_THIS      textequ <Spline2D_SCL>
SPL2_ANCESTOR  textequ <Spline_SCL>
%include &ObjPath&Spline2D_Common.inc

SPL2_THIS      textequ <Spline2D_SSE2>
SPL2_ANCESTOR  textequ <Spline_SSE2>
%include &ObjPath&Spline2D_Common.inc

SPL2_THIS      textequ <Spline2D_AVX2>
SPL2_ANCESTOR  textequ <Spline_AVX2>
%include &ObjPath&Spline2D_Common.inc

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  @CatStr(%??ObjPfx, <Spline2D>) textequ @CatStr(%??ObjPfx, <Spline2D_AVX2>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <Spline2D>) textequ @CatStr(%??ObjPfx, <Spline2D_SSE2>)
else
  @CatStr(%??ObjPfx, <Spline2D>) textequ @CatStr(%??ObjPfx, <Spline2D_SCL>)
endif
