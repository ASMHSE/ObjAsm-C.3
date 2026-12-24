; ==================================================================================================
; Title:      Spline_AVX2.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Spline object for programs with CPU(AVX2) or better.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             This version uses the SSE2 code. Own code that calculated 4 points at once was measured on
;             an i7-4770K: compared with SSE2 it was up to 8 % slower with 4 steps per segment, about
;             5 % faster with 16, 10 to 20 % with 64 and 20 to 50 % with 1024 steps.
;             Curves are usually drawn with few steps per segment, where the gain is too small to justify
;             a third kernel. It would only pay off for curves with hundreds of steps per segment.
;             The measured code is not part of ObjAsm. It is kept in the local folder
;             Projects\Experimental\SplineDemo\_Trial AVX2 code 2026-12-23. It can replace this file
;             if its last line is changed to the include line used here.
;             See Spline.inc for the selection of the code.
; ==================================================================================================


; ==================================================================================================
;    Object
; ==================================================================================================

SPL_THIS      textequ <Spline_AVX2>

SPL_GetKernel macro Reg:req
  lea Reg, SPL_SSE2_Kernel
endm

%include &ObjPath&Spline_Common.inc
