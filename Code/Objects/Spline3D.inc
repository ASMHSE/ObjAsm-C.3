; ==================================================================================================
; Title:      Spline3D.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support for B-spline and Catmull-Rom curves in 3D.
; Notes:      Version C.1.0, December 2026
;               - Initial release, separated from Spline.inc.
;             Version C.1.1, December 2026
;               - Versions Spline3D_SCL, Spline3D_SSE2 and Spline3D_AVX2, the object code moved to
;                 Spline3D_Common.inc. Spline3D is an alias of one of them, see Spline.inc.
; ==================================================================================================


SPL3_THIS      textequ <Spline3D_SCL>
SPL3_ANCESTOR  textequ <Spline_SCL>
%include &ObjPath&Spline3D_Common.inc

SPL3_THIS      textequ <Spline3D_SSE2>
SPL3_ANCESTOR  textequ <Spline_SSE2>
%include &ObjPath&Spline3D_Common.inc

SPL3_THIS      textequ <Spline3D_AVX2>
SPL3_ANCESTOR  textequ <Spline_AVX2>
%include &ObjPath&Spline3D_Common.inc

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  @CatStr(%??ObjPfx, <Spline3D>) textequ @CatStr(%??ObjPfx, <Spline3D_AVX2>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <Spline3D>) textequ @CatStr(%??ObjPfx, <Spline3D_SSE2>)
else
  @CatStr(%??ObjPfx, <Spline3D>) textequ @CatStr(%??ObjPfx, <Spline3D_SCL>)
endif
