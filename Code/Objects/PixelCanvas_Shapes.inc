; ==================================================================================================
; Title:      PixelCanvas_Shapes.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    PixelCanvas object: common procedures of the transformed blits, radial gradients, arcs,
;             pies and dashed lines. They don't depend on the instruction set. The pixels are
;             calculated by the procedures of the PXC_KERNEL tables.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - The ideas for these methods come from the Pixelmap2 object of Hector S. Enrique
;                 (HSE). The code is new.
;             This file is included by PixelCanvas.inc.
; ==================================================================================================


if IMPLEMENT

.const
align 16
PXC_r8Two     REAL8     2.0
PXC_r8Fix     REAL8     65536.0
PXC_r8FixMax  REAL8     1.0e18
PXC_r8FixMin  REAL8     -1.0e18
PXC_r8Margin  REAL8     0.00390625                      ;More than the rounding errors of a part
PXC_r8Tiny    REAL8     7.62939453125e-6                ;1/131072
PXC_r8Radius  REAL8     0.00390625                      ;Smallest radius of a gradient
PXC_r8TwoPi   REAL8     6.283185307179586477
PXC_r8HalfPi  REAL8     1.570796326794896619
PXC_r8PieStep REAL8     0.35355339059327376             ;2*sqrt(2/64): error of a circle < 1/64 pixel
PXC_r8PieMax  REAL8     0.5                             ;Max. angle between two points

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_FpuOpen24
; Purpose:    Set the FPU to the precision of REAL4 values. The results are the same as the ones of the
;             SSE instructions for REAL4 values. Use PXC_FpuClose to restore the settings.

PXC_FpuOpen24 macro
  fnstcw wOldCW
  movzx eax, wOldCW
  and eax, 0F0FFh
  mov wNewCW, ax
  fldcw wNewCW
endm


; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_Split
; Purpose:    Split a pixel: eax => eax = 00RR00BBh, edx = 00AA00GGh.
; Arguments:  Arg1: 0 = Don't change the color, 1 = multiply it with alpha/255. Everything else is an
;                   operand that contains one of these values.
; Uses:       ecx

PXC_SCL_Split macro Premul:req
  mov edx, eax
  and eax, 00FF00FFh
  shr edx, 8
  and edx, 00FF00FFh
  ifidn <Premul>, <1>
    PXC_SCL_Premul
  else
    ifdif <Premul>, <0>
      .if Premul != 0
        PXC_SCL_Premul
      .endif
    endif
  endif
endm

PXC_SCL_Premul macro
  mov ecx, edx
  shr ecx, 16
  .if ecx != 255
    or edx, 00FF0000h                                   ;The alpha channel is not changed
    imul eax, ecx
    imul edx, ecx
    add eax, 00800080h
    add edx, 00800080h
    PXC_SCL_Div255 eax, ecx
    PXC_SCL_Div255 edx, ecx
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_Join
; Purpose:    Pixel in eax = (eax, edx)/255, see PXC_SCL_Split. Uses ecx.

PXC_SCL_Join macro
  add eax, 00800080h
  add edx, 00800080h
  PXC_SCL_Div255 eax, ecx
  PXC_SCL_Div255 edx, ecx
  shl edx, 8
  or eax, edx
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_Weights
; Purpose:    Calculate the weights of 4 texels: dW00, dW10 (right), dW01 (below), dW11. The sum is
;             always 255.
; Arguments:  ecx, edx = Position between the texels, 0..255.

PXC_SCL_Weights macro
  mov eax, ecx
  imul eax, edx
  add eax, 128
  imul eax, eax, 257
  shr eax, 16
  mov dW11, eax
  sub ecx, eax
  mov dW10, ecx
  sub edx, eax
  mov dW01, edx
  add eax, ecx
  add eax, edx
  xor eax, 255
  mov dW00, eax
endm


; ==================================================================================================
;    Transformed blits
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_TransSetup
; Purpose:    Calculate the way back from the destination to the source and the rows to draw.
; Arguments:  Arg1: -> PXC_TRANS. The source, Vis, Origin, SrcPos and dSmooth are set.
;             Arg2: -> XFORM, finite values.
; Return:     eax = TRUE if there are rows to draw, otherwise FALSE.

align ALIGN_CODE
Pxc_TransSetup proc uses xbx xsi pTrans:POINTER, pXForm:POINTER
  local wOldCW:WORD, wNewCW:WORD, sdTemp:SDWORD, dResult:DWORD
  local r8Det:REAL8, r8X:REAL8, r8Y:REAL8
  local qStep:QWORD, r8Center:REAL8, r8BorderU:REAL8, r8BorderV:REAL8

  mov dResult, FALSE
  mov xbx, pTrans
  assume xbx:ptr PXC_TRANS
  mov xsi, pXForm
  assume xsi:ptr XFORM
  PXC_FpuOpen
  fld [xsi].eM11
  fmul [xsi].eM22
  fld [xsi].eM12
  fmul [xsi].eM21
  fsubp st(1), st(0)
  fst r8Det
  fldz
  fcomip st(0), st(1)
  fstp st(0)
  jz @@Exit                                             ;All pixels are on one line

  fld [xsi].eM22
  fdiv r8Det
  fstp [xbx].UX
  fld [xsi].eM21
  fdiv r8Det
  fchs
  fstp [xbx].UY
  fld [xsi].eM12
  fdiv r8Det
  fchs
  fstp [xbx].VX
  fld [xsi].eM11
  fdiv r8Det
  fstp [xbx].VY

  ;Center of the bitmap pixel (0, 0), relative to the translation
  fld PXC_r8Half
  fisub [xbx].Origin.x
  fsub [xsi].eDx_
  fstp r8X
  fld PXC_r8Half
  fisub [xbx].Origin.y
  fsub [xsi].eDy
  fstp r8Y
  fldz                                                  ;Smooth: distance from the first texel center
  .if [xbx].dSmooth
    fadd PXC_r8Half
  .endif
  fstp r8Center
  for Axis, <U, V>
    fld r8X
    fmul [xbx].&Axis&X
    fld r8Y
    fmul [xbx].&Axis&Y
    faddp st(1), st(0)
    ifidn <Axis>, <U>
      fisub [xbx].SrcPos.x
    else
      fisub [xbx].SrcPos.y
    endif
    fsub r8Center
    fstp [xbx].&Axis&0

    fld [xbx].&Axis&X                                   ;Steps
    fldz
    fcomip st(0), st(1)
    .if ZERO?
      mov [xbx].dConst&Axis, TRUE
      fst [xbx].Inv&Axis
    .else
      mov [xbx].dConst&Axis, FALSE
      fld PXC_r8One
      fdiv st(0), st(1)
      fstp [xbx].Inv&Axis
    .endif
    fmul PXC_r8Fix
    PXC_FpuMin PXC_r8FixMax
    PXC_FpuMax PXC_r8FixMin
    fistp qStep                                         ;The lower part is sufficient, see Pxc_TransRun
    m2m [xbx].sdStep&Axis, DWORD ptr qStep, eax
  endm

  ;The smooth borders are one destination pixel wide
  for Axis, <U, V>
    fldz
    .if [xbx].dSmooth
      fld [xbx].&Axis&X
      fmul st(0), st(0)
      fld [xbx].&Axis&Y
      fmul st(0), st(0)
      faddp st(1), st(0)
      fsqrt                                             ;Texels per destination pixel
      fld PXC_r8One
      fdiv st(0), st(1)
      fstp [xbx].InvLen&Axis
      fmul PXC_r8Half
      fstp st(1)
    .endif
    fstp r8Border&Axis
  endm

  ;Rows: upper and lower end of the transformed source
  fild [xbx].SrcPos.x
  fsub r8BorderU
  fmul [xsi].eM12
  fild [xbx].SrcPos.y
  fsub r8BorderV
  fmul [xsi].eM22
  faddp st(1), st(0)
  fadd [xsi].eDy
  fiadd [xbx].Origin.y
  fsub PXC_r8Half
  fld st(0)                                             ;Minimum, maximum
  fild [xbx].dSrcCols
  fadd r8BorderU
  fadd r8BorderU
  fmul [xsi].eM12
  fldz
  fcomip st(0), st(1)
  .if CARRY?
    faddp st(2), st(0)
  .else
    faddp st(1), st(0)
  .endif
  fild [xbx].dSrcRows
  fadd r8BorderV
  fadd r8BorderV
  fmul [xsi].eM22
  fldz
  fcomip st(0), st(1)
  .if CARRY?
    faddp st(2), st(0)
  .else
    faddp st(1), st(0)
  .endif
  fild [xbx].Vis.top
  fstp r8X
  mov eax, [xbx].Vis.bottom
  dec eax
  mov sdTemp, eax
  fild sdTemp
  fstp r8Y
  PXC_FpuMax r8X
  PXC_FpuMin r8Y
  fistp [xbx].sdFirst                                   ;Pxc_TransSpan finds the exact limits
  PXC_FpuMax r8X
  PXC_FpuMin r8Y
  fistp [xbx].sdLast
  .if SDWORD ptr eax >= [xbx].Vis.top
    mov dResult, TRUE
  .endif

  fild [xbx].Vis.left
  fstp [xbx].VisL
  mov eax, [xbx].Vis.right
  dec eax
  mov sdTemp, eax
  fild sdTemp
  fstp [xbx].VisR

  mov [xbx].dInner, TRUE
  .if [xbx].dSmooth
    ;Inner = all 4 texels are inside of the source and the pixel is not on the border,
    ;Outer = the pixel touches the source
    for Axis, <U, V>
      ifidn <Axis>, <U>
        $$Size textequ <dSrcCols>
      else
        $$Size textequ <dSrcRows>
      endif
      fild [xbx].$$Size
      fsub PXC_r8Half
      fst [xbx].End&Axis
      fadd r8Border&Axis
      fstp [xbx].Outer&Axis[8]
      fld PXC_r8Half
      fadd r8Border&Axis
      fchs
      fstp [xbx].Outer&Axis[0]
      fld r8Border&Axis
      fsub PXC_r8Half
      PXC_FpuMax PXC_r8Zero
      .if ![xbx].dConst&Axis
        fadd PXC_r8Margin
      .endif
      fst [xbx].Inner&Axis[0]
      fisubr [xbx].$$Size
      fsub PXC_r8One
      fst [xbx].Inner&Axis[8]
      fld [xbx].Inner&Axis[0]
      fcomip st(0), st(1)
      fstp st(0)
      .if !CARRY? || [xbx].$$Size == 1                  ;First >= last
        mov [xbx].dInner, FALSE
      .endif
      fild [xbx].$$Size
      fsub PXC_r8One
      fmul PXC_r8Fix
      fstp [xbx].Lim&Axis
    endm
  .else
    ;Rounding errors must not have an effect if a position is exactly between two texels
    for Axis, <U, V>
      ifidn <Axis>, <U>
        fild [xbx].dSrcCols
      else
        fild [xbx].dSrcRows
      endif
      fsub PXC_r8Tiny
      fst [xbx].Outer&Axis[8]
      fsub PXC_r8Margin
      fstp [xbx].Inner&Axis[8]
      fld PXC_r8Tiny
      fchs
      fst [xbx].Outer&Axis[0]
      fadd PXC_r8Margin
      fstp [xbx].Inner&Axis[0]
    endm
  .endif
  mov eax, [xbx].dSrcCols
  mov ecx, [xbx].dSrcRows
  .if [xbx].dSmooth
    dec eax
    dec ecx
  .endif
  shl eax, 16
  shl ecx, 16
  dec eax
  dec ecx
  mov [xbx].sdMaxU, eax
  mov [xbx].sdMaxV, ecx
@@Exit:
  PXC_FpuClose
  assume xsi:nothing
  assume xbx:nothing
  mov eax, dResult
  ret
Pxc_TransSetup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_TransSpan
; Purpose:    Find the pixels of the current row that are inside of the limits.
; Arguments:  Arg1: -> PXC_TRANS.
;             Arg2: -> Limits.
; Return:     eax = TRUE if there are pixels (sdBegin..sdEnd), otherwise FALSE.
; Note:       The FPU must be set to 53 bits.

align ALIGN_CODE
Pxc_TransSpan proc uses xbx pTrans:POINTER, pLimits:POINTER
  local r8Begin:REAL8, r8End:REAL8

  mov xbx, pTrans
  assume xbx:ptr PXC_TRANS
  mov xcx, pLimits
  fld [xbx].VisL
  fstp r8Begin
  fld [xbx].VisR
  fstp r8End
  for Axis, <U, V>
    ifidn <Axis>, <U>
      $$Ofs = 0
    else
      $$Ofs = 16
    endif
    .if [xbx].dConst&Axis
      fld [xbx].Row&Axis
      fld REAL8 ptr [xcx + $$Ofs]
      fcomip st(0), st(1)
      ja @@None1
      fld REAL8 ptr [xcx + $$Ofs + 8]
      fcomip st(0), st(1)
      jb @@None1
      fstp st(0)
    .else
      fld REAL8 ptr [xcx + $$Ofs]
      fsub [xbx].Row&Axis
      fmul [xbx].Inv&Axis
      fld REAL8 ptr [xcx + $$Ofs + 8]
      fsub [xbx].Row&Axis
      fmul [xbx].Inv&Axis
      fcomi st(0), st(1)
      .if CARRY?
        fxch st(1)
      .endif                                            ;Bigger, smaller value
      PXC_FpuMin r8End
      fstp r8End
      PXC_FpuMax r8Begin
      fstp r8Begin
    .endif
  endm
  fld r8End
  fld r8Begin
  fcomi st(0), st(1)
  ja @@None2
  fist [xbx].sdBegin                                    ;Rounded up
  fild [xbx].sdBegin
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    inc [xbx].sdBegin
  .endif
  fist [xbx].sdEnd                                      ;Rounded down
  fild [xbx].sdEnd
  fcomip st(0), st(1)
  fstp st(0)
  .if !CARRY? && !ZERO?
    dec [xbx].sdEnd
  .endif
  mov ecx, [xbx].sdBegin
  xor eax, eax
  .if SDWORD ptr ecx <= [xbx].sdEnd
    inc eax
  .endif
  ret
@@None2:
  fstp st(0)
@@None1:
  fstp st(0)
  xor eax, eax
  assume xbx:nothing
  ret
Pxc_TransSpan endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_TransFit
; Purpose:    Rounding errors can move the first or last position of some pixels a bit outside of the
;             source. Move them back.
; Arguments:  Arg1: -> sdU or sdV of a PXC_SAMPLER.
;             Arg2: Number of steps.
;             Arg3: Biggest allowed position. The smallest one is 0.
; Return:     Nothing.

align ALIGN_CODE
Pxc_TransFit proc pPos:POINTER, dSteps:DWORD, sdMax:SDWORD
  mov xcx, pPos
@@Again:
  mov eax, [xcx]
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif SDWORD ptr eax > sdMax
    mov eax, sdMax
  .endif
  mov edx, [xcx + sizeof(POINT)]
  imul edx, dSteps
  add edx, eax                                          ;Last position
  .if SDWORD ptr edx < 0
    sub eax, edx
    .if SDWORD ptr eax > sdMax
      inc SDWORD ptr [xcx + sizeof(POINT)]              ;Too many pixels: smaller steps
      jmp @@Again
    .endif
  .elseif SDWORD ptr edx > sdMax
    sub edx, sdMax
    sub eax, edx
    .if SDWORD ptr eax < 0
      dec SDWORD ptr [xcx + sizeof(POINT)]
      jmp @@Again
    .endif
  .endif
  mov [xcx], eax
  ret
Pxc_TransFit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_TransEdge
; Purpose:    Calculate smooth pixels on the border of the source. The texels on the border are also
;             used outside of it, the alpha value follows from the covered part of the pixel. The
;             result are premultiplied pixels.
; Arguments:  Arg1: -> PXC_TRANS.
;             Arg2: First column.
;             Arg3: Pixel count, 1..PXC_CHUNK.
; Return:     Nothing.
; Note:       The FPU must be set to 53 bits.

;Covered part and position of one axis. st(0) = position, it is removed
PXC_EdgeAxis macro Axis:req
  fld st(0)                                             ;Distance from the begin of the source
  fadd PXC_r8Half
  fmul [xbx].InvLen&Axis
  fadd PXC_r8Half
  PXC_FpuMax PXC_r8Zero
  PXC_FpuMin PXC_r8One
  fld [xbx].End&Axis                                    ;Distance from its end
  fsub st(0), st(2)
  fmul [xbx].InvLen&Axis
  fadd PXC_r8Half
  PXC_FpuMax PXC_r8Zero
  PXC_FpuMin PXC_r8One
  faddp st(1), st(0)
  fsub PXC_r8One
  PXC_FpuMax PXC_r8Zero
  fmul r8Cover
  fstp r8Cover
  fmul PXC_r8Fix
  PXC_FpuMax PXC_r8Zero
  PXC_FpuMin [xbx].Lim&Axis
  fistp sd&Axis
endm

;Add a weighted texel
PXC_EdgeTexel macro Column:req, Row:req, Weight:req
  mov eax, Column
  mov edx, Row
  imul edx, [xbx].Smp.dPitch
  add eax, edx
  mov xdx, [xbx].Smp.pPixels
  mov eax, [xdx + 4*xax]
  or eax, [xbx].dOpaque
  PXC_SCL_Split <[xbx].dPremul>
  imul eax, Weight
  imul edx, Weight
  add dSumBR, eax
  add dSumGA, edx
endm

align ALIGN_CODE
Pxc_TransEdge proc uses xbx xdi pTrans:POINTER, sdX:SDWORD, dCount:DWORD
  local sdU:SDWORD, sdV:SDWORD, dCol0:DWORD, dCol1:DWORD, dRow0:DWORD, dRow1:DWORD
  local dSumBR:DWORD, dSumGA:DWORD, r8Cover:REAL8, dCover:DWORD
  local dW00:DWORD, dW10:DWORD, dW01:DWORD, dW11:DWORD

  mov xbx, pTrans
  assume xbx:ptr PXC_TRANS
  mov xdi, [xbx].pBuffer
  .repeat
    fld PXC_r8255
    fstp r8Cover
    fild sdX
    fld st(0)
    fmul [xbx].UX
    fadd [xbx].RowU
    PXC_EdgeAxis U
    fmul [xbx].VX
    fadd [xbx].RowV
    PXC_EdgeAxis V
    fld r8Cover
    fistp dCover
    xor eax, eax
    .if dCover != 0
      mov eax, sdU
      movzx ecx, ah
      shr eax, 16
      mov dCol0, eax
      inc eax
      .if eax == [xbx].dSrcCols
        dec eax
      .endif
      mov dCol1, eax
      mov eax, sdV
      movzx edx, ah
      shr eax, 16
      mov dRow0, eax
      inc eax
      .if eax == [xbx].dSrcRows
        dec eax
      .endif
      mov dRow1, eax
      PXC_SCL_Weights
      mov dSumBR, 0
      mov dSumGA, 0
      PXC_EdgeTexel dCol0, dRow0, dW00
      PXC_EdgeTexel dCol1, dRow0, dW10
      PXC_EdgeTexel dCol0, dRow1, dW01
      PXC_EdgeTexel dCol1, dRow1, dW11
      mov eax, dSumBR
      mov edx, dSumGA
      add eax, 00800080h
      add edx, 00800080h
      PXC_SCL_Div255 eax, ecx
      PXC_SCL_Div255 edx, ecx
      imul eax, dCover
      imul edx, dCover
      PXC_SCL_Join
    .endif
    mov [xdi], eax
    add xdi, sizeof(DWORD)
    inc sdX
    dec dCount
  .until ZERO?
  assume xbx:nothing
  ret
Pxc_TransEdge endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_TransRun
; Purpose:    Draw consecutive pixels of the current row.
; Arguments:  Arg1: -> PXC_TRANS.
;             Arg2: First column.
;             Arg3: Last column. If it is smaller than the first one, nothing is drawn.
;             Arg4: TRUE = pixels on the border of the source.
; Return:     Nothing.
; Note:       The FPU must be set to 53 bits. The pixels are processed in parts. They begin at multiples
;             of PXC_CHUNK, so the visible area has no influence on the rounding errors.

align ALIGN_CODE
Pxc_TransRun proc uses xbx xdi xsi pTrans:POINTER, sdX:SDWORD, sdLastX:SDWORD, dEdge:DWORD
  local pSampleProc:PPXC_SampleProc, pRowProc:PPXC_RowProc, sdBase:SDWORD, dSteps:DWORD
  local qPosU:QWORD, qPosV:QWORD, sdLeft:SDWORD

  mov xbx, pTrans
  assume xbx:ptr PXC_TRANS
  mov eax, sdLastX
  sub eax, sdX
  jl @@Exit
  inc eax
  mov sdLeft, eax                                       ;Remaining pixels
  m2m pSampleProc, [xbx].pSample, xax
  .repeat
    .if dEdge && [xbx].dSmooth
      mov esi, sdLeft
      .if esi > PXC_CHUNK
        mov esi, PXC_CHUNK
      .endif
      invoke Pxc_TransEdge, xbx, sdX, esi
      m2m pRowProc, [xbx].pEdgeProc, xax
      mov xdi, [xbx].pEdgeRow
    .else
      .if dEdge                                         ;Exact position of each pixel
        mov esi, 1
        mov ecx, sdX
      .else
        mov ecx, sdX
        sub ecx, [xbx].Origin.x
        and ecx, -PXC_CHUNK
        add ecx, [xbx].Origin.x
        lea esi, [ecx + PXC_CHUNK]
        sub esi, sdX
        .if esi > sdLeft
          mov esi, sdLeft
        .endif
      .endif
      mov sdBase, ecx
      mov edi, sdX
      sub edi, ecx
      fild sdBase
      fld st(0)
      fmul [xbx].UX
      fadd [xbx].RowU
      fmul PXC_r8Fix
      fistp qPosU
      fmul [xbx].VX
      fadd [xbx].RowV
      fmul PXC_r8Fix
      fistp qPosV
      mov ecx, [xbx].sdStepU                            ;An overflow has no influence on the result
      mov [xbx].Smp.sdStepU, ecx
      imul ecx, edi
      add ecx, DWORD ptr qPosU
      mov [xbx].Smp.sdU, ecx
      mov ecx, [xbx].sdStepV
      mov [xbx].Smp.sdStepV, ecx
      imul ecx, edi
      add ecx, DWORD ptr qPosV
      mov [xbx].Smp.sdV, ecx
      lea eax, [esi - 1]
      mov dSteps, eax
      invoke Pxc_TransFit, addr [xbx].Smp.sdU, dSteps, [xbx].sdMaxU
      invoke Pxc_TransFit, addr [xbx].Smp.sdV, dSteps, [xbx].sdMaxV
      .if [xbx].dDirect
        mov eax, sdX
        shl xax, PXC_LOG2_PIXEL
        add xax, [xbx].pDstRow
        mov xcx, xax
        invoke pSampleProc, xcx, xbx, esi
        jmp @@Next
      .endif
      invoke pSampleProc, [xbx].pBuffer, xbx, esi
      m2m pRowProc, [xbx].pProc, xax
      mov xdi, [xbx].pRow
    .endif
    mov eax, sdX                                        ;>= 0
    shl xax, PXC_LOG2_PIXEL
    add xax, [xbx].pDstRow
    mov xcx, xax
    invoke pRowProc, xcx, [xbx].pBuffer, esi, xdi
@@Next:
    add sdX, esi
    sub sdLeft, esi
  .until ZERO?
@@Exit:
  assume xbx:nothing
  ret
Pxc_TransRun endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_TransDraw
; Purpose:    Draw all rows of a transformed blit.
; Arguments:  Arg1: -> PXC_TRANS.
;             Arg2: -> Pixels of the destination bitmap.
; Return:     Nothing.

align ALIGN_CODE
Pxc_TransDraw proc uses xbx xdi xsi pTrans:POINTER, pDst:POINTER
  local wOldCW:WORD, wNewCW:WORD, sdY:SDWORD, sdOuterEnd:SDWORD, sdFrom:SDWORD, sdTo:SDWORD

  mov xbx, pTrans
  assume xbx:ptr PXC_TRANS
  PXC_FpuOpen
  mov eax, [xbx].sdFirst
  mov sdY, eax
  mul [xbx].dDstCols
  shl xax, PXC_LOG2_PIXEL
  add xax, pDst
  mov [xbx].pDstRow, xax
  mov eax, sdY
  .while SDWORD ptr eax <= [xbx].sdLast
    fild sdY
    fld st(0)
    fmul [xbx].UY
    fadd [xbx].U0
    fstp [xbx].RowU
    fmul [xbx].VY
    fadd [xbx].V0
    fstp [xbx].RowV
    invoke Pxc_TransSpan, xbx, addr [xbx].OuterU
    .if eax != FALSE
      mov edi, [xbx].sdBegin
      mov esi, [xbx].sdEnd
      mov sdOuterEnd, esi
      xor eax, eax
      .if [xbx].dInner
        invoke Pxc_TransSpan, xbx, addr [xbx].InnerU
      .endif
      .if eax != FALSE
        mov eax, [xbx].sdBegin                      ;Inner pixels
        mov ecx, [xbx].sdEnd
        PXC_MaxReg eax, edi
        PXC_MinReg ecx, esi
        .if SDWORD ptr eax <= ecx
          mov sdFrom, eax
          mov sdTo, ecx
          dec eax
          invoke Pxc_TransRun, xbx, edi, eax, TRUE
          invoke Pxc_TransRun, xbx, sdFrom, sdTo, FALSE
          mov edi, sdTo
          inc edi
        .endif
      .endif
      invoke Pxc_TransRun, xbx, edi, sdOuterEnd, TRUE
    .endif
    mov eax, [xbx].dDstCols
    shl xax, PXC_LOG2_PIXEL
    add [xbx].pDstRow, xax
    inc sdY
    mov eax, sdY
  .endw
  PXC_FpuClose
  assume xbx:nothing
  ret
Pxc_TransDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_CopyRows
; Purpose:    Copy pixel rows to a buffer, one after the other.
; Arguments:  Arg1: -> Buffer.
;             Arg2: -> First source pixel.
;             Arg3: BYTEs from row to row of the source.
;             Arg4: Pixels per row (> 0).
;             Arg5: Rows (> 0).
; Return:     Nothing.

align ALIGN_CODE
Pxc_CopyRows proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, xSrcStep:XWORD, dCols:DWORD, dRows:DWORD
  mov xdi, pDst
  mov xbx, pSrc
  .repeat
    mov xsi, xbx
    mov ecx, dCols
    rep movsd
    add xbx, xSrcStep
    dec dRows
  .until ZERO?
  ret
Pxc_CopyRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_IsMoveOnly
; Purpose:    Check if a transformation only moves an image by whole pixels.
; Arguments:  Arg1: -> XFORM, finite values.
;             Arg2: -> POINT, receives the distance.
; Return:     eax = TRUE or FALSE.

align ALIGN_CODE
Pxc_IsMoveOnly proc uses xbx xsi pXForm:POINTER, pPoint:POINTER
  mov xsi, pXForm
  assume xsi:ptr XFORM
  mov xbx, pPoint
  mov eax, DWORD ptr [xsi].eM12
  or eax, DWORD ptr [xsi].eM21
  add eax, eax                                          ;Ignore the sign of 0
  .if ZERO? && DWORD ptr [xsi].eM11 == 3F800000h && DWORD ptr [xsi].eM22 == 3F800000h
    mov eax, DWORD ptr [xsi].eDx_
    mov ecx, DWORD ptr [xsi].eDy
    and eax, 7FFFFFFFh
    and ecx, 7FFFFFFFh
    .if eax < 4B000000h && ecx < 4B000000h              ;Below 2^23
      fld [xsi].eDx_
      fist [xbx].POINT.x
      fild [xbx].POINT.x
      fcomip st(0), st(1)
      fstp st(0)
      .if ZERO?
        fld [xsi].eDy
        fist [xbx].POINT.y
        fild [xbx].POINT.y
        fcomip st(0), st(1)
        fstp st(0)
        .if ZERO?
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  assume xsi:nothing
  ret
Pxc_IsMoveOnly endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_MakeRotation
; Purpose:    Calculate the transformation of BlitRotated.
; Arguments:  Arg1: -> XFORM.
;             Arg2: Source width.
;             Arg3: Source height.
;             Arg4: -> 4 REAL4 values: center x, center y, angle, scale.
; Return:     Nothing.

align ALIGN_CODE
Pxc_MakeRotation proc uses xbx xsi pXForm:POINTER, dCols:DWORD, dRows:DWORD, pValues:POINTER
  local wOldCW:WORD, wNewCW:WORD, r8Cos:REAL8, r8Sin:REAL8

  PXC_FpuOpen
  mov xsi, pXForm
  assume xsi:ptr XFORM
  mov xbx, pValues
  fld REAL4 ptr [xbx + 8]
  fsincos
  fmul REAL4 ptr [xbx + 12]
  fst r8Cos
  fst [xsi].eM11
  fstp [xsi].eM22
  fmul REAL4 ptr [xbx + 12]
  fst r8Sin
  fst [xsi].eM12
  fchs
  fstp [xsi].eM21
  fld REAL4 ptr [xbx]                                   ;x - (cos*w - sin*h)/2
  fild dCols
  fmul r8Cos
  fild dRows
  fmul r8Sin
  fsubp st(1), st(0)
  fmul PXC_r8Half
  fsubp st(1), st(0)
  fstp [xsi].eDx_
  fld REAL4 ptr [xbx + 4]                               ;y - (sin*w + cos*h)/2
  fild dCols
  fmul r8Sin
  fild dRows
  fmul r8Cos
  faddp st(1), st(0)
  fmul PXC_r8Half
  fsubp st(1), st(0)
  fstp [xsi].eDy
  assume xsi:nothing
  PXC_FpuClose
  ret
Pxc_MakeRotation endp


; ==================================================================================================
;    Circles
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_FpuColumn
; Purpose:    Convert st(0) to a column or row, limited to two integers. st(0) is removed.
; Arguments:  Arg1: Register that receives the result.
;             Arg2: Lower limit (SDWORD in memory).
;             Arg3: Upper limit (SDWORD in memory).
;             Arg4: SDWORD in memory.
; Note:       A limit that is reached must not be used as a sign that there are pixels.

PXC_FpuColumn macro Reg32:req, Minimum:req, Maximum:req, sdTmp:req
  fild Minimum
  fcomi st(0), st(1)
  .if !CARRY?
    fstp st(1)
  .else
    fstp st(0)
  .endif
  fild Maximum
  fcomi st(0), st(1)
  .if CARRY?
    fstp st(1)
  .else
    fstp st(0)
  .endif
  fistp sdTmp
  mov Reg32, sdTmp
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_CirclePos
; Purpose:    Check the arguments of a circle and convert its center to bitmap coordinates.
; Arguments:  Arg1: -> REAL4 values: center x, center y, radius ...
;             Arg2: Number of values, at least 3.
;             Arg3: Origin x.
;             Arg4: Origin y.
; Return:     eax = TRUE if the circle can be drawn. FALSE: NaN, infinite or too big values.

align ALIGN_CODE
Pxc_CirclePos proc uses xbx pValues:POINTER, dCount:DWORD, sdOrgX:SDWORD, sdOrgY:SDWORD
  invoke Pxc_IsFinite, pValues, dCount
  .if eax != FALSE
    mov xbx, pValues
    xor ecx, ecx
    .repeat
      mov eax, [xbx + 4*xcx]
      and eax, 7FFFFFFFh
      .if eax > PXC_POLY_LIMIT
        xor eax, eax
        ret
      .endif
      inc ecx
    .until ecx == 3
    fld REAL4 ptr [xbx]
    fiadd sdOrgX
    fstp REAL4 ptr [xbx]
    fld REAL4 ptr [xbx + 4]
    fiadd sdOrgY
    fstp REAL4 ptr [xbx + 4]
    mov eax, TRUE
  .endif
  ret
Pxc_CirclePos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_RadialDraw
; Purpose:    Draw the rows of a radial gradient.
; Arguments:  Arg1: -> Row procedure of the blits.
;             Arg2: -> Its PXC_ROW.
;             Arg3: -> Procedure of the kernel that calculates the pixels.
;             Arg4: -> Table with 256 pixels.
;             Arg5: -> 3 REAL4 values: center x, center y (bitmap coordinates), radius (> 0).
;             Arg6: -> Visible RECT.
;             Arg7: -> Pixels of the destination bitmap.
;             Arg8: Width of the destination bitmap.
; Return:     Nothing.

align ALIGN_CODE
Pxc_RadialDraw proc uses xbx xdi xsi pProc:POINTER, pRow:POINTER, pShape:POINTER, pTable:POINTER, \
                                     pValues:POINTER, pVis:POINTER, pDst:POINTER, dDstCols:DWORD
  local bRadial[sizeof(PXC_RADIAL) + 32]:BYTE, bBuffer[4*(PXC_CHUNK + 8) + 32]:BYTE
  local pBuffer:POINTER, pRowProc:PPXC_RowProc, pShapeProc:PPXC_ShapeProc
  local wOldCW:WORD, wNewCW:WORD, Vis:RECT, sdY:SDWORD, sdLastY:SDWORD, sdX:SDWORD, sdTemp:SDWORD
  local r4Temp:REAL4, r8Edge2:REAL8, dCount:DWORD

  m2m pRowProc, pProc, xax
  m2m pShapeProc, pShape, xax
  PXC_AlignRow xax, bBuffer
  mov pBuffer, xax
  mov xax, pVis
  m2m Vis.left, [xax].RECT.left, ecx
  m2m Vis.top, [xax].RECT.top, ecx
  mov ecx, [xax].RECT.right
  dec ecx
  mov Vis.right, ecx                                    ;Last column and row
  mov ecx, [xax].RECT.bottom
  dec ecx
  mov Vis.bottom, ecx
  PXC_AlignRow xbx, bRadial
  assume xbx:ptr PXC_RADIAL
  m2m [xbx].pTable, pTable, xax
  mov xsi, pValues

  PXC_FpuOpen
  mov eax, [xsi]
  PXC_Splat8 [xbx].CenterX, eax
  fld REAL4 ptr [xsi + 8]
  PXC_FpuMax PXC_r8Radius
  fdivr PXC_r8255
  fstp r4Temp
  mov eax, r4Temp
  PXC_Splat8 [xbx].Scale, eax
  fld REAL4 ptr [xsi + 8]
  fadd PXC_r8Half
  fstp r4Temp
  mov eax, r4Temp
  PXC_Splat8 [xbx].Edge, eax
  fld r4Temp
  fmul st(0), st(0)
  fstp r8Edge2

  fld REAL4 ptr [xsi + 4]
  fsub r4Temp
  PXC_FpuColumn eax, Vis.top, Vis.bottom, sdTemp
  mov sdY, eax
  fld REAL4 ptr [xsi + 4]
  fadd r4Temp
  PXC_FpuColumn ecx, Vis.top, Vis.bottom, sdTemp
  mov sdLastY, ecx
  mov eax, sdY
  mul dDstCols
  shl xax, PXC_LOG2_PIXEL
  add xax, pDst
  mov xdi, xax                                          ;xdi -> first pixel of the row
  mov eax, sdY
  .while SDWORD ptr eax <= sdLastY
    fild sdY
    fsub REAL4 ptr [xsi + 4]
    fmul st(0), st(0)
    fst r4Temp
    fsubr r8Edge2
    fldz
    fcomip st(0), st(1)
    .if CARRY?                                          ;The row touches the circle
      mov eax, r4Temp
      PXC_Splat8 [xbx].PosY2, eax
      fsqrt
      fld REAL4 ptr [xsi]
      fsub st(0), st(1)
      fld REAL4 ptr [xsi]
      faddp st(2), st(0)                                ;Left, right end
      fild Vis.right
      fcomip st(0), st(1)
      jc @@Outside
      fild Vis.left
      fcomip st(0), st(2)
      ja @@Outside
      PXC_FpuColumn eax, Vis.left, Vis.right, sdTemp
      mov sdX, eax
      PXC_FpuColumn ecx, Vis.left, Vis.right, sdTemp
      sub ecx, sdX
      inc ecx                                           ;Pixel count, > 0
      mov dCount, ecx
      .repeat
        mov esi, dCount
        .if esi > PXC_CHUNK
          mov esi, PXC_CHUNK
        .endif
        invoke pShapeProc, pBuffer, xbx, sdX, esi
        mov eax, sdX
        lea xdx, [xdi + 4*xax]
        invoke pRowProc, xdx, pBuffer, esi, pRow
        add sdX, esi
        sub dCount, esi
      .until ZERO?
      mov xsi, pValues
    .else
      fstp st(0)
    .endif
@@NextRow:
    mov eax, dDstCols
    lea xdi, [xdi + 4*xax]
    inc sdY
    mov eax, sdY
  .endw
  PXC_FpuClose
  assume xbx:nothing
  ret
@@Outside:
  fstp st(0)
  fstp st(0)
  jmp @@NextRow
Pxc_RadialDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_RadialTable
; Purpose:    Calculate the pixels of a radial gradient, see PixelCanvas.MakeRadialTable.
; Arguments:  Arg1: -> Table with 256 DWORDs.
;             Arg2: Color where the intensity is 1.
;             Arg3: Color where the intensity is 0.
;             Arg4: PXC_RADIAL_xxx.
;             Arg5: Exponent, > 0.
;             Arg6: Position of PXC_RADIAL_RING, 0..1.
; Return:     Nothing.

align ALIGN_CODE
Pxc_RadialTable proc uses xbx xdi pTable:POINTER, dColor1:DWORD, dColor0:DWORD, dCurve:DWORD, \
                                  r4Exponent:REAL4, r4Pos:REAL4
  local wOldCW:WORD, wNewCW:WORD, dIndex:DWORD, sdTemp:SDWORD, dPixel:DWORD

  PXC_FpuOpen
  mov eax, dColor1
  RGB2BGR eax
  mov dColor1, eax
  mov eax, dColor0
  RGB2BGR eax
  mov dColor0, eax
  mov xdi, pTable
  mov dIndex, 0
  .repeat
    fild dIndex
    fdiv PXC_r8255                                      ;r = 0..1
    .if dCurve == PXC_RADIAL_FALL
      fsubr PXC_r8One
    .elseif dCurve == PXC_RADIAL_RING                   ;1 - |r - pos|/(1 - pos)
      fsub r4Pos
      fabs
      fld PXC_r8One
      fsub r4Pos
      fldz
      fcomip st(0), st(1)
      .if ZERO?
        fstp st(0)
        fldz
        fcomip st(0), st(1)
        fstp st(0)
        .if ZERO?
          fld1
        .else
          fldz
        .endif
      .else
        fdivp st(1), st(0)
        fsubr PXC_r8One
      .endif
    .endif
    fldz
    fcomip st(0), st(1)
    .if !CARRY?                                         ;<= 0
      fstp st(0)
      fldz
    .else
      fld r4Exponent                                    ;2^(exponent*log2(value))
      fxch st(1)
      fyl2x
      fld st(0)
      frndint
      fsub st(1), st(0)
      fxch st(1)
      f2xm1
      fadd PXC_r8One
      fscale
      fstp st(1)
    .endif
    mov ecx, 24
    .repeat
      mov eax, dColor0
      shr eax, cl
      and eax, 0FFh
      mov ebx, dColor1
      shr ebx, cl
      and ebx, 0FFh
      sub ebx, eax
      mov sdTemp, ebx
      fild sdTemp
      fmul st(0), st(1)
      mov sdTemp, eax
      fiadd sdTemp
      fistp sdTemp
      shl dPixel, 8
      mov eax, sdTemp
      or dPixel, eax
      sub ecx, 8
    .until CARRY?
    fstp st(0)
    m2m DWORD ptr [xdi], dPixel, eax
    add xdi, sizeof(DWORD)
    inc dIndex
  .until dIndex == 256
  PXC_FpuClose
  ret
Pxc_RadialTable endp

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_FpuWrap
; Purpose:    st(0) = st(0) modulo st(1), 0 <= result < st(1).

PXC_FpuWrap macro
  local @@Again
@@Again:
  fprem
  fnstsw ax
  test ah, 4
  jnz @@Again
  fldz
  fcomip st(0), st(1)
  .if !CARRY? && !ZERO?
    fadd st(0), st(1)
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_ArcSetup
; Purpose:    Calculate the constants of an arc.
; Arguments:  Arg1: -> PXC_ARC.
;             Arg2: -> 6 REAL4 values: center x, center y (bitmap coordinates), radius (>= 0), start
;                      angle, sweep angle, line width (> 0).
; Return:     Nothing.

align ALIGN_CODE
Pxc_ArcSetup proc uses xbx xsi pArc:POINTER, pValues:POINTER
  local wOldCW:WORD, wNewCW:WORD, r4Temp:REAL4, r8Start:REAL8, r8End:REAL8, dIndex:DWORD
  local r8Limit:REAL8, r8Radius:REAL8

  PXC_FpuOpen
  mov xbx, pArc
  assume xbx:ptr PXC_ARC
  mov xsi, pValues
  mov eax, [xsi]
  PXC_Splat8 [xbx].CenterX, eax
  mov eax, [xsi + 4]
  mov [xbx].r4CenterY, eax
  mov eax, [xsi + 8]
  PXC_Splat8 [xbx].Radius, eax
  fld REAL4 ptr [xsi + 8]
  fstp r8Radius

  ;Lines thinner than 1 pixel are drawn with 1 pixel and less coverage
  fld REAL4 ptr [xsi + 20]
  PXC_FpuMin PXC_r8One
  fmul PXC_r8255
  fstp r4Temp
  mov eax, r4Temp
  PXC_Splat8 [xbx].Scale, eax
  fld REAL4 ptr [xsi + 20]
  PXC_FpuMax PXC_r8One
  fmul PXC_r8Half
  fadd PXC_r8Half
  fst r4Temp
  fstp r8Limit
  mov eax, r4Temp
  PXC_Splat8 [xbx].Limit, eax

  ;Start angle 0..2*pi, end angle >= start angle
  fld REAL4 ptr [xsi + 16]
  fabs
  PXC_FpuMin PXC_r8TwoPi
  fld PXC_r8TwoPi
  fcomip st(0), st(1)
  .if ZERO?
    fstp st(0)
    mov [xbx].dMode, PXC_ARC_FULL
    fld r8Radius
    fadd r8Limit
    fst [xbx].Right
    fst [xbx].Bottom
    fchs
    fst [xbx].Left
    fstp [xbx].Top
  .else
    mov [xbx].dMode, PXC_ARC_AND
    fldpi
    fcomip st(0), st(1)
    .if CARRY?
      mov [xbx].dMode, PXC_ARC_OR
    .endif
    fstp r8End
    fld PXC_r8TwoPi
    fld REAL4 ptr [xsi + 12]
    PXC_FpuWrap
    .if DWORD ptr [xsi + 16] & 80000000h                ;Negative: exchange start and end
      fsub r8End
      PXC_FpuWrap
    .endif
    fst r8Start
    fadd r8End
    fstp r8End
    fstp st(0)

    fldz
    fst [xbx].Left                                      ;Bounds: start and end point first
    fst [xbx].Top
    fst [xbx].Right
    fstp [xbx].Bottom
    fld r8Start
    fsincos
    fst [xbx].r4DirSX
    fmul r8Radius
    fst r4Temp
    fst [xbx].Left
    fstp [xbx].Right
    mov eax, r4Temp
    PXC_Splat8 [xbx].StartX, eax
    fst r4Temp
    mov eax, r4Temp
    PXC_Splat8 [xbx].DirSY, eax
    fmul r8Radius
    fst [xbx].r4StartY
    fst [xbx].Top
    fstp [xbx].Bottom
    fld r8End
    fsincos
    fst [xbx].r4DirEX
    fmul r8Radius
    fst r4Temp
    PXC_FpuMin [xbx].Left
    fstp [xbx].Left
    fld r4Temp
    PXC_FpuMax [xbx].Right
    fstp [xbx].Right
    mov eax, r4Temp
    PXC_Splat8 [xbx].EndX, eax
    fst r4Temp
    mov eax, r4Temp
    PXC_Splat8 [xbx].DirEY, eax
    fmul r8Radius
    fst [xbx].r4EndY
    PXC_FpuMin [xbx].Top
    fstp [xbx].Top
    fld [xbx].r4EndY
    PXC_FpuMax [xbx].Bottom
    fstp [xbx].Bottom

    mov dIndex, 1                                       ;The arc can cross the axes
    .repeat
      fild dIndex
      fmul PXC_r8HalfPi
      fld r8Start
      fcomip st(0), st(1)
      .if CARRY?
        fld r8End
        fcomip st(0), st(1)
        .if !CARRY?
          fld r8Radius
          mov eax, dIndex
          and eax, 3
          .if eax == 0
            fstp [xbx].Right
          .elseif eax == 1
            fstp [xbx].Bottom
          .elseif eax == 2
            fchs
            fstp [xbx].Left
          .else
            fchs
            fstp [xbx].Top
          .endif
        .endif
      .endif
      fstp st(0)
      inc dIndex
    .until dIndex > 8
    fld [xbx].Left
    fsub r8Limit
    fstp [xbx].Left
    fld [xbx].Top
    fsub r8Limit
    fstp [xbx].Top
    fld [xbx].Right
    fadd r8Limit
    fstp [xbx].Right
    fld [xbx].Bottom
    fadd r8Limit
    fstp [xbx].Bottom
  .endif
  PXC_FpuClose
  assume xbx:nothing
  ret
Pxc_ArcSetup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_ArcDraw
; Purpose:    Draw the rows of an arc.
; Arguments:  Arg1: -> PXC_KERNEL.
;             Arg2: -> PXC_ROW, see Pxc_SetTint.
;             Arg3: -> PXC_ARC.
;             Arg4: -> Visible RECT.
;             Arg5: -> Pixels of the destination bitmap.
;             Arg6: Width of the destination bitmap.
; Return:     Nothing.

align ALIGN_CODE
Pxc_ArcDraw proc uses xbx xdi xsi pKernel:POINTER, pRow:POINTER, pArc:POINTER, pVis:POINTER, \
                                  pDst:POINTER, dDstCols:DWORD
  local bBuffer[PXC_CHUNK + 64]:BYTE
  local pRowProc:PPXC_RowProc, pShapeProc:PPXC_ShapeProc, wOldCW:WORD, wNewCW:WORD
  local Vis:RECT, sdY:SDWORD, sdLastY:SDWORD, sdX:SDWORD, sdEndX:SDWORD, sdTemp:SDWORD
  local sdNextX:SDWORD, sdLastX:SDWORD, r4Temp:REAL4, r8Y2:REAL8, r8Outer2:REAL8, r8Inner2:REAL8
  local r8CenterX:REAL8, r8Half:REAL8

  mov xax, pKernel
  m2m pRowProc, [xax].PXC_KERNEL.pRowCover, xcx
  m2m pShapeProc, [xax].PXC_KERNEL.pArcRow, xcx
  mov xbx, pArc
  assume xbx:ptr PXC_ARC
  mov xsi, pVis
  m2m Vis.left, [xsi].RECT.left, eax
  m2m Vis.top, [xsi].RECT.top, eax
  mov eax, [xsi].RECT.right
  dec eax
  mov Vis.right, eax                                    ;Last column and row
  mov eax, [xsi].RECT.bottom
  dec eax
  mov Vis.bottom, eax

  PXC_FpuOpen
  ;Limit the visible area to the bounds of the arc
  fld [xbx].CenterX
  fst r8CenterX
  fadd [xbx].Left
  fild Vis.right
  fcomip st(0), st(1)
  jc @@Nothing1
  PXC_FpuColumn eax, Vis.left, Vis.right, sdTemp
  mov sdNextX, eax
  fld r8CenterX
  fadd [xbx].Right
  fild Vis.left
  fcomip st(0), st(1)
  ja @@Nothing1
  PXC_FpuColumn eax, Vis.left, Vis.right, sdTemp
  mov Vis.right, eax
  m2m Vis.left, sdNextX, eax
  fld [xbx].r4CenterY
  fadd [xbx].Top
  fild Vis.bottom
  fcomip st(0), st(1)
  jc @@Nothing1
  PXC_FpuColumn eax, Vis.top, Vis.bottom, sdTemp
  mov sdY, eax
  fld [xbx].r4CenterY
  fadd [xbx].Bottom
  fild Vis.top
  fcomip st(0), st(1)
  ja @@Nothing1
  PXC_FpuColumn eax, Vis.top, Vis.bottom, sdTemp
  mov sdLastY, eax

  fld [xbx].Radius
  fadd [xbx].Limit
  fmul st(0), st(0)
  fstp r8Outer2
  fld [xbx].Radius
  fsub [xbx].Limit
  PXC_FpuMax PXC_r8Zero
  fmul st(0), st(0)
  fstp r8Inner2                                         ;Pixels nearer to the center have no coverage

  mov eax, sdY
  mul dDstCols
  shl xax, PXC_LOG2_PIXEL
  add xax, pDst
  mov xdi, xax                                          ;xdi -> first pixel of the row
  mov eax, sdY
  .while SDWORD ptr eax <= sdLastY
    ;Constants of the row
    fild sdY
    fsub [xbx].r4CenterY
    .if [xbx].dMode != PXC_ARC_FULL
      fld st(0)
      fmul [xbx].r4DirSX
      fstp r4Temp
      mov eax, r4Temp
      PXC_Splat8 [xbx].CrossS, eax
      fld st(0)
      fmul [xbx].r4DirEX
      fstp r4Temp
      mov eax, r4Temp
      PXC_Splat8 [xbx].CrossE, eax
      fld st(0)
      fsub [xbx].r4StartY
      fmul st(0), st(0)
      fstp r4Temp
      mov eax, r4Temp
      PXC_Splat8 [xbx].StartY2, eax
      fld st(0)
      fsub [xbx].r4EndY
      fmul st(0), st(0)
      fstp r4Temp
      mov eax, r4Temp
      PXC_Splat8 [xbx].EndY2, eax
    .endif
    fmul st(0), st(0)
    fst r4Temp
    fst r8Y2
    mov eax, r4Temp
    PXC_Splat8 [xbx].PosY2, eax

    fsubr r8Outer2
    PXC_FpuMax PXC_r8Zero
    fsqrt
    fst r8Half
    fsubr r8CenterX
    PXC_FpuColumn eax, Vis.left, Vis.right, sdTemp
    mov sdX, eax
    fld r8CenterX
    fadd r8Half
    PXC_FpuColumn eax, Vis.left, Vis.right, sdTemp
    mov sdLastX, eax
    mov sdEndX, eax
    inc eax
    mov sdNextX, eax

    ;Skip the pixels inside of the ring
    fld r8Inner2
    fsub r8Y2
    fldz
    fcomip st(0), st(1)
    .if CARRY?
      fsqrt
      fst r8Half
      fsubr r8CenterX
      PXC_FpuColumn eax, Vis.left, Vis.right, sdTemp
      fld r8CenterX
      fadd r8Half
      PXC_FpuColumn ecx, Vis.left, Vis.right, sdTemp
      lea edx, [eax + 1]
      .if SDWORD ptr edx < ecx
        mov sdEndX, eax
        mov sdNextX, ecx
      .endif
    .else
      fstp st(0)
    .endif

@@Part:
    mov esi, sdEndX
    sub esi, sdX
    .if SDWORD ptr esi >= 0
      inc esi
      .if esi > PXC_CHUNK
        mov esi, PXC_CHUNK
      .endif
      PXC_AlignRow xdx, bBuffer
      invoke pShapeProc, xdx, xbx, sdX, esi
      mov eax, sdX
      lea xcx, [xdi + 4*xax]
      mov xax, xcx
      PXC_AlignRow xdx, bBuffer
      invoke pRowProc, xax, xdx, esi, pRow
      add sdX, esi
      jmp @@Part
    .endif
    mov eax, sdNextX                                    ;Right side of the ring
    .if SDWORD ptr eax <= sdLastX
      mov sdX, eax
      m2m sdEndX, sdLastX, ecx
      inc ecx
      mov sdNextX, ecx
      jmp @@Part
    .endif

    mov eax, dDstCols
    lea xdi, [xdi + 4*xax]
    inc sdY
    mov eax, sdY
  .endw
  PXC_FpuClose
  assume xbx:nothing
  ret
@@Nothing1:
  fstp st(0)
  PXC_FpuClose
  ret
Pxc_ArcDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_PiePoints
; Purpose:    Calculate points on a circle.
; Arguments:  Arg1: -> PXC_POINTs, receives the result, or NULL.
;             Arg2: -> 5 REAL4 values: center x, center y, radius (> 0), start angle, sweep angle. The
;                      sweep angle must be in the range of +/- 2*pi.
;             Arg3: TRUE = opposite direction, starting at the end.
; Return:     eax = Number of points - 1. A complete circle has the same first and last point.

align ALIGN_CODE
Pxc_PiePoints proc uses xbx xdi pPoints:POINTER, pValues:POINTER, dReverse:DWORD
  local wOldCW:WORD, wNewCW:WORD, dSteps:DWORD, dLeft:DWORD
  local r8Step:REAL8, r8Radius:REAL8, r8Cos:REAL8, r8Sin:REAL8, r8X:REAL8, r8Y:REAL8

  PXC_FpuOpen
  mov xbx, pValues
  fld REAL4 ptr [xbx + 8]
  fsqrt
  fdivr PXC_r8PieStep
  PXC_FpuMin PXC_r8PieMax
  fld REAL4 ptr [xbx + 16]
  fabs
  fdivrp st(1), st(0)
  fistp dSteps
  inc dSteps
  .if dSteps > PXC_PIE_POINTS
    mov dSteps, PXC_PIE_POINTS
  .endif

  mov xdi, pPoints
  .if xdi != NULL
    fld REAL4 ptr [xbx + 16]
    fidiv dSteps
    fst r8Step
    ;The polygon gets the same area as the circle: radius*sqrt(step/sin(step))
    fsin
    fdivr r8Step
    fsqrt
    fmul REAL4 ptr [xbx + 8]
    fstp r8Radius
    fld REAL4 ptr [xbx + 12]
    .if dReverse
      fadd REAL4 ptr [xbx + 16]
    .endif
    fsincos
    fmul r8Radius
    fstp r8X
    fmul r8Radius
    fstp r8Y
    fld r8Step
    .if dReverse
      fchs
    .endif
    fsincos
    fstp r8Cos
    fstp r8Sin

    mov eax, dSteps
    mov dLeft, eax
    fld r8Y
    fld r8X
    align 16
    .while TRUE                                         ;x, y
      fld REAL4 ptr [xbx]
      fadd st(0), st(1)
      fstp [xdi].PXC_POINT.x
      fld REAL4 ptr [xbx + 4]
      fadd st(0), st(2)
      fstp [xdi].PXC_POINT.y
      add xdi, sizeof(PXC_POINT)
      dec dLeft
      .break .if SIGN?
      fld st(0)                                         ;Turn the vector
      fmul r8Cos
      fld st(2)
      fmul r8Sin
      fsubp st(1), st(0)                                ;New x, x, y
      fxch st(2)                                        ;y, x, new x
      fmul r8Cos
      fxch st(1)
      fmul r8Sin
      faddp st(1), st(0)                                ;New y, new x
      fxch st(1)
    .endw
    fstp st(0)
    fstp st(0)
  .endif
  PXC_FpuClose
  mov eax, dSteps
  ret
Pxc_PiePoints endp


; ==================================================================================================
;    Dashed lines
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_DashSetup
; Purpose:    Check the pattern, calculate its length, the start position and the visible area.
; Arguments:  Arg1: -> PXC_DASH. pDashes and dDashes are set, the values are finite.
;             Arg2: Offset.
;             Arg3: Line width.
;             Arg4: -> PXC_CLIP.
; Return:     eax = TRUE if the pattern can be used. FALSE: negative values or all values are 0.

align ALIGN_CODE
Pxc_DashSetup proc uses xbx xdi pDash:POINTER, r4Offset:REAL4, r4Width:REAL4, pClip:POINTER
  local wOldCW:WORD, wNewCW:WORD, dResult:DWORD

  PXC_FpuOpen
  mov dResult, FALSE
  mov xbx, pDash
  assume xbx:ptr PXC_DASH
  mov xdx, [xbx].pDashes
  mov ecx, [xbx].dDashes
  fldz
  .repeat
    mov eax, [xdx]
    .if SDWORD ptr eax < 0 && eax != 80000000h
      fstp st(0)
      jmp @@Exit
    .endif
    fadd REAL4 ptr [xdx]
    add xdx, sizeof(REAL4)
    dec ecx
  .until ZERO?
  .if [xbx].dDashes & 1                                 ;Lines and gaps change at each repetition
    fadd st(0), st(0)
  .endif
  fst [xbx].Period
  fldz
  fcomip st(0), st(1)
  .if CARRY?
    fld r4Offset
    PXC_FpuWrap
    fstp [xbx].Phase
    mov xdi, pClip
    fld r4Width
    PXC_FpuMax PXC_r8One
    fmul PXC_r8Half
    fadd PXC_r8One
    fild [xdi].PXC_CLIP.Rct.left
    fisub [xdi].PXC_CLIP.Origin.x
    fsub st(0), st(1)
    fstp [xbx].Left
    fild [xdi].PXC_CLIP.Rct.top
    fisub [xdi].PXC_CLIP.Origin.y
    fsub st(0), st(1)
    fstp [xbx].Top
    fild [xdi].PXC_CLIP.Rct.right
    fisub [xdi].PXC_CLIP.Origin.x
    fadd st(0), st(1)
    fstp [xbx].Right
    fild [xdi].PXC_CLIP.Rct.bottom
    fisub [xdi].PXC_CLIP.Origin.y
    fadd st(0), st(1)
    fstp [xbx].Bottom
    fstp st(0)
    mov dResult, TRUE
  .endif
  fstp st(0)
@@Exit:
  assume xbx:nothing
  PXC_FpuClose
  mov eax, dResult
  ret
Pxc_DashSetup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_DashPoints
; Purpose:    Calculate the start and end points of all visible dashes.
; Arguments:  Arg1: -> PXC_DASH.
;             Arg2: -> PXC_POINTs, receives the result, or NULL to count the dashes.
; Return:     eax = Number of dashes. More than PXC_DASH_LIMIT: too many.

align ALIGN_CODE
Pxc_DashPoints proc uses xbx xdi xsi pDash:POINTER, pResult:POINTER
  local wOldCW:WORD, wNewCW:WORD, dCount:DWORD, dSegs:DWORD, dGap:DWORD, dIndex:DWORD
  local r8Phase:REAL8, r8DirX:REAL8, r8DirY:REAL8, r8Length:REAL8, r8Begin:REAL8, r8End:REAL8
  local r8Rest:REAL8

  PXC_FpuOpen
  mov xbx, pDash
  assume xbx:ptr PXC_DASH
  mov xsi, [xbx].pPoints
  assume xsi:ptr PXC_POINT
  mov xdi, pResult
  mov dCount, 0
  fld [xbx].Phase
  fstp r8Phase
  mov eax, [xbx].dPoints
  dec eax
  mov dSegs, eax

@@NextSegment:
  cmp dSegs, 0
  je @@Exit
  dec dSegs
  fld [xsi + sizeof(PXC_POINT)].x
  fsub [xsi].x
  fst r8DirX
  fmul st(0), st(0)
  fld [xsi + sizeof(PXC_POINT)].y
  fsub [xsi].y
  fst r8DirY
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fst r8Length
  fldz
  fcomip st(0), st(1)
  fstp st(0)
  jz @@SegmentDone
  fld r8DirX
  fdiv r8Length
  fstp r8DirX
  fld r8DirY
  fdiv r8Length
  fstp r8DirY

  ;Visible part of the line: Begin..End
  fldz
  fstp r8Begin
  fld r8Length
  fstp r8End
  for Axis, <X, Y>
    ifidn <Axis>, <X>
      $$Coor textequ <x>
      $$Low textequ <Left>
      $$High textequ <Right>
    else
      $$Coor textequ <y>
      $$Low textequ <Top>
      $$High textequ <Bottom>
    endif
    fldz
    fld r8Dir&Axis
    fcomip st(0), st(1)
    fstp st(0)
    .if ZERO?
      fld [xsi].$$Coor
      fld [xbx].$$Low
      fcomip st(0), st(1)
      ja @@Invisible1
      fld [xbx].$$High
      fcomip st(0), st(1)
      jc @@Invisible1
      fstp st(0)
    .else
      fld [xbx].$$Low
      fsub [xsi].$$Coor
      fdiv r8Dir&Axis
      fld [xbx].$$High
      fsub [xsi].$$Coor
      fdiv r8Dir&Axis
      fcomi st(0), st(1)
      .if CARRY?
        fxch st(1)
      .endif                                            ;Bigger, smaller value
      PXC_FpuMin r8End
      fstp r8End
      PXC_FpuMax r8Begin
      fstp r8Begin
    .endif
  endm
  fld r8End
  fld r8Begin
  fcomip st(0), st(1)
  ja @@Invisible1
  fstp st(0)

  ;Position in the pattern
  fld [xbx].Period
  fld r8Phase
  fadd r8Begin
  PXC_FpuWrap
  fstp st(1)
  mov dIndex, 0
  mov dGap, 0
  mov xcx, [xbx].pDashes
@@:
  mov eax, dIndex
  fld REAL4 ptr [xcx + 4*xax]
  fcomi st(0), st(1)
  .if CARRY? || ZERO?                                   ;The position is behind this part
    .if ZERO?
      ;A part with the length 0 at this position is used
      mov eax, [xcx + 4*xax]
      add eax, eax
      .if ZERO?
        jmp @F
      .endif
    .endif
    fsubp st(1), st(0)
    xor dGap, 1
    inc dIndex
    mov eax, dIndex
    .if eax == [xbx].dDashes
      mov dIndex, 0
    .endif
    jmp @B
  .endif
@@:
  fsubrp st(1), st(0)
  fstp r8Rest                                           ;Remaining length of this part

  fld r8Begin                                           ;st(0) = current position
@@NextDash:
  fld r8End
  fcomip st(0), st(1)
  jc @@LineDone
  .if ZERO?
    fld r8Rest                                          ;At the end, only dots are drawn
    fldz
    fcomip st(0), st(1)
    fstp st(0)
    jnz @@LineDone
  .endif
  .if dGap == 0
    inc dCount
    cmp dCount, PXC_DASH_LIMIT
    ja @@LineDone
    .if xdi != NULL
      fld st(0)
      fmul r8DirX
      fadd [xsi].x
      fstp [xdi].PXC_POINT.x
      fld st(0)
      fmul r8DirY
      fadd [xsi].y
      fstp [xdi].PXC_POINT.y
      fld st(0)
      fadd r8Rest
      PXC_FpuMin r8End
      fld st(0)
      fmul r8DirX
      fadd [xsi].x
      fstp [xdi + sizeof(PXC_POINT)].PXC_POINT.x
      fmul r8DirY
      fadd [xsi].y
      fstp [xdi + sizeof(PXC_POINT)].PXC_POINT.y
      add xdi, 2*sizeof(PXC_POINT)
    .endif
  .endif
  fadd r8Rest
  xor dGap, 1
  mov eax, dIndex
  inc eax
  .if eax == [xbx].dDashes
    xor eax, eax
  .endif
  mov dIndex, eax
  mov xcx, [xbx].pDashes
  fld REAL4 ptr [xcx + 4*xax]
  fstp r8Rest
  jmp @@NextDash
@@Invisible1:
@@LineDone:
  fstp st(0)

  fld [xbx].Period                                      ;Phase of the next line
  fld r8Phase
  fadd r8Length
  PXC_FpuWrap
  fstp r8Phase
  fstp st(0)
  cmp dCount, PXC_DASH_LIMIT
  ja @@Exit
@@SegmentDone:
  add xsi, sizeof(PXC_POINT)
  jmp @@NextSegment
@@Exit:
  assume xsi:nothing
  assume xbx:nothing
  PXC_FpuClose
  mov eax, dCount
  ret
Pxc_DashPoints endp

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_LineTest
; Purpose:    Skip a segment that is outside of the visible area.

PXC_LineTest macro Limit:req, Bound:req, Jump:req
  ifidn <Limit>, <sdFirst>
    fild [xsi].Limit
  elseifidn <Limit>, <sdLast>
    fild [xsi].Limit
  else
    fld [xsi].Limit
  endif
  fld [xbx].Bound
  fcomip st(0), st(1)
  fstp st(0)
  Jump @@Skip
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_LineSort
; Purpose:    Copy the visible segments of a line and sort them by the first row they can touch.
; Arguments:  Arg1: -> PXC_LINE, initialized by pLineInit.
;             Arg2: -> Buffer for the PXC_SEGMENTs.
;             Arg3: -> DWORDs for all rows sdFirst..sdLast.
; Return:     Nothing. pSegments and pEnds are set, dSegs = 0. See Pxc_LineStep.
; Notes:      - The order has no influence on the pixels.
;             - The first row is not exact, it can be one row too early.

align ALIGN_CODE
Pxc_LineSort proc uses xbx xdi xsi pLine:POINTER, pBuffer:POINTER, pEnds:POINTER
  local wOldCW:WORD, wNewCW:WORD, dSeg:DWORD, dRows:DWORD, dPass:DWORD, sdRow:SDWORD

  PXC_FpuOpen
  mov xsi, pLine
  assume xsi:ptr PXC_LINE
  mov ecx, [xsi].sdLast
  sub ecx, [xsi].sdFirst
  inc ecx
  mov dRows, ecx
  mov xdi, pEnds
  xor eax, eax
  rep stosd
  mov dPass, eax
  .repeat                                               ;Pass 0: count, pass 1: copy
    mov xbx, [xsi].pSegments
    assume xbx:ptr PXC_SEGMENT
    m2m dSeg, [xsi].dSegs, eax
    .repeat
      PXC_LineTest sdFirst, YMax, jb
      PXC_LineTest sdLast, YMin, ja
      PXC_LineTest Left, XMax, jb
      PXC_LineTest Right, XMin, ja
      fld [xbx].YMin                                    ;First row, rounding errors are not a problem
      fsub PXC_r8Half
      fild [xsi].sdFirst
      fcomi st(0), st(1)
      .if CARRY?
        fstp st(0)
      .else
        fstp st(1)
      .endif
      fistp sdRow
      mov eax, sdRow
      sub eax, [xsi].sdFirst
      mov xdx, pEnds
      lea xdx, [xdx + 4*xax]
      mov eax, [xdx]
      inc DWORD ptr [xdx]
      .if dPass != 0
        mov ecx, sizeof(PXC_SEGMENT)
        mul xcx
        add xax, pBuffer
        mov xdi, xax
        xor ecx, ecx
        .repeat
          fld REAL8 ptr [xbx + xcx]
          fstp REAL8 ptr [xdi + xcx]
          add ecx, sizeof(REAL8)
        .until ecx == sizeof(PXC_SEGMENT)
      .endif
@@Skip:
      add xbx, sizeof(PXC_SEGMENT)
      dec dSeg
    .until ZERO?

    .if dPass == 0                                      ;Counts => index of the first segment
      mov xdx, pEnds
      mov ecx, dRows
      xor eax, eax
      .repeat
        mov edi, [xdx]
        mov [xdx], eax
        add eax, edi
        add xdx, sizeof(DWORD)
        dec ecx
      .until ZERO?
    .endif
    inc dPass
  .until dPass == 2                                     ;Now the indexes are the ends of the rows
  assume xbx:nothing
  m2m [xsi].pSegments, pBuffer, xax
  m2m [xsi].pEnds, pEnds, xax
  m2z [xsi].dSegs
  assume xsi:nothing
  PXC_FpuClose
  ret
Pxc_LineSort endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_LineStep
; Purpose:    Select the segments of the next row. The rows must be processed one after the other.
; Arguments:  Arg1: -> PXC_LINE.
;             Arg2: Row.
; Return:     eax = Number of segments that must be checked.

align ALIGN_CODE
Pxc_LineStep proc uses xbx pLine:POINTER, sdRow:SDWORD
  mov xbx, pLine
  assume xbx:ptr PXC_LINE
  mov xdx, [xbx].pEnds
  .if xdx != NULL
    mov ecx, sdRow
    sub ecx, [xbx].sdFirst
    mov eax, [xdx + 4*xcx]
    .if ecx != 0
      sub eax, [xdx + 4*xcx - 4]
    .endif
    add [xbx].dSegs, eax                                ;Segments that begin here
    fild sdRow
    mov xdx, [xbx].pSegments
    .while [xbx].dSegs != 0                             ;Segments at the start that are finished
      fld [xdx].PXC_SEGMENT.YMax
      fcomip st(0), st(1)
      .break .if !CARRY?
      add xdx, sizeof(PXC_SEGMENT)
      dec [xbx].dSegs
    .endw
    mov [xbx].pSegments, xdx
    fstp st(0)
  .endif
  mov eax, [xbx].dSegs
  assume xbx:nothing
  ret
Pxc_LineStep endp

endif
