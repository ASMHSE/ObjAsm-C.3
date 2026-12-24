; ==================================================================================================
; Title:      PixelCanvas.inc
; Author:     G. Friedrich
; Version:    C.2.0
; Purpose:    Select the code of the PixelCanvas object: drawing surface, derived from Pixelmap,
;             with a clip/origin stack, blits, fills, raster operations and smooth lines.
; Notes:      Version C.2.0, December 2026
;               - The object code moved to PixelCanvas_SCL.inc, PixelCanvas_SSE2.inc and
;                 PixelCanvas_AVX2.inc, the common part to PixelCanvas_Common.inc.
;               - Corrections and changes: see PixelCanvas_Common.inc.
;             Version C.1.0, December 2026
;               - Initial release.
;
;             PixelCanvas_SCL:   scalar code (FPU), derived from Pixelmap_SCL.
;             PixelCanvas_SSE2:  SSE2 code, derived from Pixelmap_SSE2.
;             PixelCanvas_AVX2:  AVX2 code, derived from Pixelmap_AVX2.
;             PixelCanvas:       alias of one of them, depending on the CPU(...) option of SysSetup:
;                                  - CPU(AVX2) or better selects PixelCanvas_AVX2. The program does
;                                    not check the CPU and crashes on PCs without AVX2.
;                                  - CPU(SSE2) up to CPU(AVX) selects PixelCanvas_SSE2.
;                                  - 64-bit targets always have SSE2 and select at least
;                                    PixelCanvas_SSE2.
;             All objects are always available and can also be used with their own names. The
;             methods and the resulting pixels are the same.
;             The selected object always gets PixelCanvasID. A stream can be loaded by all programs,
;               no matter which code they use.
;             This works with MakeObjects and LoadObjects, PixelCanvas.lib contains all objects.
; ==================================================================================================


if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  PixelCanvas_SCL_ID  equ   PixelCanvasAltID
  PixelCanvas_SSE2_ID equ   PixelCanvasAlt2ID
  PixelCanvas_AVX2_ID equ   PixelCanvasID
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  PixelCanvas_SCL_ID  equ   PixelCanvasAltID
  PixelCanvas_SSE2_ID equ   PixelCanvasID
  PixelCanvas_AVX2_ID equ   PixelCanvasAlt2ID
else
  PixelCanvas_SCL_ID  equ   PixelCanvasID
  PixelCanvas_SSE2_ID equ   PixelCanvasAltID
  PixelCanvas_AVX2_ID equ   PixelCanvasAlt2ID
endif

PXC_CLIP_LEVELS       equ   32                          ;Max. nesting level of PushClip
PXC_LIMIT             equ   10000000h                   ;Coordinates are limited to +/- this value
PXC_MASK_RGB          equ   00FFFFFFh                   ;Color channels of a pixel in a register
PXC_MASK_ALPHA        equ   0FF000000h
PXC_LOG2_PIXEL        equ   2                           ;Shift count: pixels -> BYTEs

;Blit flags (dFlags)
PXC_BLT_COPY          equ   0                           ;Source pixels are opaque
PXC_BLT_SRCALPHA      equ   1                           ;Use the alpha channel of the source pixels
PXC_BLT_PREMUL        equ   2                           ;Like SRCALPHA, source color is premultiplied
PXC_BLT_COLORKEY      equ   4                           ;Skip source pixels with the color dColorKey
PXC_BLT_ADD           equ   8                           ;dst + src, saturated
PXC_BLT_SUB           equ   10h                         ;dst - src, saturated

;Raster operations of FillArea (dOp)
PXC_OP_COPY           equ   0                           ;Store the color, including its alpha value
PXC_OP_BLEND          equ   1                           ;Blend, weighted with the alpha of the color
PXC_OP_ADD            equ   2                           ;Add, saturated, weighted with alpha
PXC_OP_SUB            equ   3                           ;Subtract, saturated, weighted with alpha
PXC_OP_MUL            equ   4                           ;dst*color/255, alpha of the color not used
PXC_OP_AND            equ   5                           ;Bitwise, alpha of the color not used
PXC_OP_OR             equ   6
PXC_OP_XOR            equ   7
PXC_OP_INVERT         equ   8                           ;Color not used

PXC_POINT struct                                        ;Point of a smooth line, same layout as PointF
  x         REAL4     ?
  y         REAL4     ?
PXC_POINT ends
PPXC_POINT typedef ptr PXC_POINT

PXC_CLIP struct                                         ;Clip state
  Rct       RECT      {}                                ;Visible area in bitmap coordinates
  Origin    POINT     {}                                ;Bitmap coordinates of the point (0, 0)
PXC_CLIP ends


; ==================================================================================================
;    Common internal definitions
; ==================================================================================================

if IMPLEMENT

;Constants of a row procedure. The structure must be aligned to 32 bytes.
PXC_ROW struct
  AlphaOr   DWORD     8 dup(?)                          ;0FF000000h: ignore the source alpha
  Key       DWORD     8 dup(?)                          ;Color key (BGR)
  KeyMask   DWORD     8 dup(?)                          ;-1: color key active
  Overall   WORD      16 dup(?)                         ;Overall alpha
  ColorW    WORD      16 dup(?)                         ;Color channels
  Weight    WORD      16 dup(?)                         ;dst*Weight + Bias
  Bias      WORD      16 dup(?)
  Value     DWORD     8 dup(?)                          ;Operand of bitwise and saturated operations
PXC_ROW ends

;Source of a blit
PXC_SOURCE struct
  pPixels   POINTER   ?
  dWidth    DWORD     ?
  dHeight   DWORD     ?
PXC_SOURCE ends

;Line segment in bitmap coordinates
PXC_SEGMENT struct
  X0        REAL8     ?                                 ;Start point
  Y0        REAL8     ?
  DeltaX    REAL8     ?                                 ;End point - start point
  DeltaY    REAL8     ?
  InvLen2   REAL8     ?                                 ;1/length^2 or 0
  Slope     REAL8     ?                                 ;DeltaX/DeltaY or 0
  HalfRow   REAL8     ?                                 ;Half extent of the line in a pixel row
  XMin      REAL8     ?                                 ;Bounds
  XMax      REAL8     ?
  YMin      REAL8     ?
  YMax      REAL8     ?
PXC_SEGMENT ends

;Data of a polyline
PXC_LINE struct
  Radius    REAL8     ?                                 ;Coverage = 0 at this distance
  Scale     REAL8     ?                                 ;255*min(line width, 1)
  Left      REAL8     ?                                 ;First and last visible pixel of a row
  Right     REAL8     ?
  OrgX      REAL8     ?                                 ;Origin
  OrgY      REAL8     ?
  YMin      REAL8     ?                                 ;Bounds of all segments
  YMax      REAL8     ?
  r4Width   REAL4     ?                                 ;Line width
  dSegs     DWORD     ?                                 ;Number of segments
  pSegments POINTER   ?                                 ;-> PXC_SEGMENTs
  pCover    POINTER   ?                                 ;-> Coverage BYTEs of a row
  Vis       RECT      {}                                ;Visible area in bitmap coordinates
  sdFirst   SDWORD    ?                                 ;Rows to draw
  sdLast    SDWORD    ?
  sdMin     SDWORD    ?                                 ;Touched pixels of the current row
  sdMax     SDWORD    ?
PXC_LINE ends

PXC_COVER_SLACK       equ   16                          ;Unused BYTEs behind the coverage of a row

;Row procedure: -> Destination pixels, -> source, pixel count (> 0), -> PXC_ROW
PXC_RowProc   typedef proto :POINTER, :POINTER, :DWORD, :POINTER
PPXC_RowProc  typedef ptr PXC_RowProc

;Smooth lines
PXC_BezierCountProc   typedef proto :POINTER                    ;-> 4 points. eax = Segments
PPXC_BezierCountProc  typedef ptr PXC_BezierCountProc
PXC_BezierPointsProc  typedef proto :POINTER, :POINTER, :DWORD  ;-> Result, -> 4 points, segments
PPXC_BezierPointsProc typedef ptr PXC_BezierPointsProc
PXC_LineInitProc      typedef proto :POINTER, :POINTER, :DWORD  ;-> PXC_LINE, -> points, point count
PPXC_LineInitProc     typedef ptr PXC_LineInitProc
PXC_LineRowProc       typedef proto :POINTER, :SDWORD           ;-> PXC_LINE, row
PPXC_LineRowProc      typedef ptr PXC_LineRowProc

;Table of the procedures that depend on the instruction set
PXC_KERNEL struct
  pRowCopy      POINTER   ?                             ;Blits
  pRowBlend     POINTER   ?
  pRowPremul    POINTER   ?
  pRowAdd       POINTER   ?
  pRowSub       POINTER   ?
  pRowTint      POINTER   ?
  pRowCover     POINTER   ?                             ;Smooth lines, the source are coverage BYTEs
  pFillCopy     POINTER   ?                             ;FillArea, no source
  pFillMix      POINTER   ?
  pFillAdd      POINTER   ?
  pFillSub      POINTER   ?
  pFillAnd      POINTER   ?
  pFillOr       POINTER   ?
  pFillXor      POINTER   ?
  pBezierCount  POINTER   ?
  pBezierPoints POINTER   ?
  pLineInit     POINTER   ?
  pLineRow      POINTER   ?
PXC_KERNEL ends

.const
align 16
PXC_r8Zero    REAL8     0.0
PXC_r8Half    REAL8     0.5
PXC_r8One     REAL8     1.0
PXC_r8Three   REAL8     3.0
PXC_r8255     REAL8     255.0
PXC_r8Flat    REAL8     7.5                             ;0.75/tolerance, tolerance = 0.1 pixel
PXC_r8Huge    REAL8     1.0e300
PXC_r8MaxSeg  REAL8     1024.0

.code

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_Splat8, PXC_SplatQ
; Purpose:    Fill a 32 byte field of PXC_ROW with a DWORD or a pair of DWORDs.

PXC_Splat8 macro Dst:req, Reg32:req
  PXC_SplatQ Dst, Reg32, Reg32
endm

PXC_SplatQ macro Dst:req, RegLo:req, RegHi:req
  mov DWORD ptr Dst, RegLo
  mov DWORD ptr Dst[4], RegHi
  mov DWORD ptr Dst[8], RegLo
  mov DWORD ptr Dst[12], RegHi
  mov DWORD ptr Dst[16], RegLo
  mov DWORD ptr Dst[20], RegHi
  mov DWORD ptr Dst[24], RegLo
  mov DWORD ptr Dst[28], RegHi
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_LimitReg
; Purpose:    Limit a coordinate, so that sums of some of them can't overflow.

PXC_LimitReg macro Reg32:req
  .if SDWORD ptr Reg32 > PXC_LIMIT
    mov Reg32, PXC_LIMIT
  .elseif SDWORD ptr Reg32 < -PXC_LIMIT
    mov Reg32, -PXC_LIMIT
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_MaxReg, PXC_MinReg
; Purpose:    Signed maximum / minimum of a register and a memory operand.

PXC_MaxReg macro Reg32:req, Operand:req
  cmp Reg32, Operand
  cmovl Reg32, Operand
endm

PXC_MinReg macro Reg32:req, Operand:req
  cmp Reg32, Operand
  cmovg Reg32, Operand
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_AlignRow
; Purpose:    Get the aligned address of a structure in a local buffer.

PXC_AlignRow macro Reg:req, Buffer:req
  lea Reg, Buffer
  add Reg, 31
  and Reg, -32
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_Scale255
; Purpose:    Reg = round(Reg/255), Reg = 0..255*255. Tmp is destroyed.

PXC_Scale255 macro Reg:req, Tmp:req
  add Reg, 128
  mov Tmp, Reg
  shr Tmp, 8
  add Reg, Tmp
  shr Reg, 8
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SetTint
; Purpose:    Prepare a PXC_ROW for the tint and coverage row procedures.
; Arguments:  Arg1: -> PXC_ROW.
;             Arg2: Color.
; Return:     eax = Alpha value of the color.

align ALIGN_CODE
Pxc_SetTint proc uses xbx pRow:POINTER, dColor:DWORD
  mov xbx, pRow
  mov eax, dColor
  RGB2BGR eax
  mov ecx, eax                                          ;Expand the channels to WORDs
  mov edx, eax
  and ecx, 0FFh
  and edx, 0FF00h
  shl edx, 8
  or ecx, edx                                           ;Blue, green
  mov edx, eax
  shr edx, 16                                           ;Red
  and edx, 0FFh
  PXC_SplatQ [xbx].PXC_ROW.ColorW, ecx, edx
  shr eax, 24
  imul ecx, eax, 10001h
  PXC_Splat8 [xbx].PXC_ROW.Overall, ecx
  ret
Pxc_SetTint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SetBlit
; Purpose:    Prepare a PXC_ROW for a blit and select the row procedure.
; Arguments:  Arg1: -> PXC_KERNEL.
;             Arg2: -> PXC_ROW.
;             Arg3: Overall alpha.
;             Arg4: PXC_BLT_xxx flags.
;             Arg5: Color key.
; Return:     xax -> Row procedure or NULL if there is nothing to draw.

align ALIGN_CODE
Pxc_SetBlit proc uses xbx xdi pKernel:POINTER, pRow:POINTER, dAlpha:DWORD, dFlags:DWORD, dColorKey:DWORD
  mov xdi, pKernel
  mov xbx, pRow
  mov eax, dAlpha
  .if eax == 0
    ret
  .endif
  .if eax > 255
    mov eax, 255
  .endif
  .if eax == 255 && dFlags == PXC_BLT_COPY
    mov xax, [xdi].PXC_KERNEL.pRowCopy
    ret
  .endif

  imul eax, eax, 10001h
  PXC_Splat8 [xbx].PXC_ROW.Overall, eax

  xor edx, edx                                          ;Color key
  mov ecx, dColorKey
  .if dFlags & PXC_BLT_COLORKEY
    dec edx
  .endif
  PXC_Splat8 [xbx].PXC_ROW.KeyMask, edx
  RGB2BGR ecx
  and ecx, PXC_MASK_RGB
  PXC_Splat8 [xbx].PXC_ROW.Key, ecx

  mov eax, PXC_MASK_ALPHA                               ;Source alpha
  mov ecx, dFlags
  and ecx, PXC_BLT_SRCALPHA or PXC_BLT_PREMUL
  .if ecx == PXC_BLT_SRCALPHA
    xor eax, eax
  .endif
  PXC_Splat8 [xbx].PXC_ROW.AlphaOr, eax

  .if dFlags & PXC_BLT_ADD
    mov xax, [xdi].PXC_KERNEL.pRowAdd
  .elseif dFlags & PXC_BLT_SUB
    mov xax, [xdi].PXC_KERNEL.pRowSub
  .elseif dFlags & PXC_BLT_PREMUL
    mov xax, [xdi].PXC_KERNEL.pRowPremul
  .else
    mov xax, [xdi].PXC_KERNEL.pRowBlend
  .endif
  ret
Pxc_SetBlit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SetFill
; Purpose:    Prepare a PXC_ROW for a fill and select the row procedure.
; Arguments:  Arg1: -> PXC_KERNEL.
;             Arg2: -> PXC_ROW.
;             Arg3: Color.
;             Arg4: Raster operation PXC_OP_xxx.
; Return:     xax -> Row procedure or NULL if the raster operation is unknown.

align ALIGN_CODE
Pxc_SetFill proc uses xbx xdi xsi pKernel:POINTER, pRow:POINTER, dColor:DWORD, dOp:DWORD
  local dAlpha:DWORD

  mov xdi, pKernel
  mov xbx, pRow
  mov ecx, dColor
  RGB2BGR ecx
  mov eax, ecx
  shr eax, 24
  mov dAlpha, eax

  .if dOp == PXC_OP_COPY
    mov xsi, [xdi].PXC_KERNEL.pFillCopy

  .elseif dOp == PXC_OP_BLEND
    movzx eax, cl                                       ;Bias = color*alpha + 128
    imul eax, dAlpha
    add eax, 128
    movzx edx, ch
    imul edx, dAlpha
    add edx, 128
    shl edx, 16
    or eax, edx
    shr ecx, 16
    and ecx, 0FFh
    imul ecx, dAlpha
    add ecx, 128
    or ecx, 128 shl 16
    PXC_SplatQ [xbx].PXC_ROW.Bias, eax, ecx
    mov eax, 255                                        ;Weight = 255 - alpha, 255 for the alpha channel
    sub eax, dAlpha
    mov ecx, eax
    or ecx, 255 shl 16
    imul eax, eax, 10001h
    PXC_SplatQ [xbx].PXC_ROW.Weight, eax, ecx
    mov xsi, [xdi].PXC_KERNEL.pFillMix

  .elseif dOp == PXC_OP_MUL
    movzx eax, cl                                       ;Weight = color, 255 for the alpha channel
    movzx edx, ch
    shl edx, 16
    or eax, edx
    shr ecx, 16
    and ecx, 0FFh
    or ecx, 255 shl 16
    PXC_SplatQ [xbx].PXC_ROW.Weight, eax, ecx
    mov eax, 800080h
    PXC_Splat8 [xbx].PXC_ROW.Bias, eax
    mov xsi, [xdi].PXC_KERNEL.pFillMix

  .elseif dOp == PXC_OP_ADD || dOp == PXC_OP_SUB
    mov esi, ecx                                        ;Color weighted with alpha
    shr esi, 16
    and esi, 0FFh
    imul esi, dAlpha
    PXC_Scale255 esi, edx
    shl esi, 8
    movzx eax, ch
    imul eax, dAlpha
    PXC_Scale255 eax, edx
    or esi, eax
    shl esi, 8
    movzx eax, cl
    imul eax, dAlpha
    PXC_Scale255 eax, edx
    or esi, eax
    mov ecx, esi
    mov xsi, [xdi].PXC_KERNEL.pFillAdd
    .if dOp == PXC_OP_SUB
      mov xsi, [xdi].PXC_KERNEL.pFillSub
    .endif

  .elseif dOp == PXC_OP_AND
    or ecx, PXC_MASK_ALPHA
    mov xsi, [xdi].PXC_KERNEL.pFillAnd

  .elseif dOp == PXC_OP_OR
    and ecx, PXC_MASK_RGB
    mov xsi, [xdi].PXC_KERNEL.pFillOr

  .elseif dOp == PXC_OP_XOR
    and ecx, PXC_MASK_RGB
    mov xsi, [xdi].PXC_KERNEL.pFillXor

  .elseif dOp == PXC_OP_INVERT
    mov ecx, PXC_MASK_RGB
    mov xsi, [xdi].PXC_KERNEL.pFillXor

  .else
    xor xsi, xsi
  .endif
  PXC_Splat8 [xbx].PXC_ROW.Value, ecx
  mov xax, xsi
  ret
Pxc_SetFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_NormRect
; Purpose:    Copy a RECT, put its sides in order and limit the coordinates.
; Arguments:  Arg1: -> Destination RECT.
;             Arg2: -> Source RECT.
; Return:     Nothing.

align ALIGN_CODE
Pxc_NormRect proc uses xdi xsi pDstRct:PRECT, pSrcRct:PRECT
  mov xdi, pDstRct
  mov xsi, pSrcRct
  mov eax, [xsi].RECT.left
  mov ecx, [xsi].RECT.right
  .if SDWORD ptr eax > ecx
    xchg eax, ecx
  .endif
  PXC_LimitReg eax
  PXC_LimitReg ecx
  mov [xdi].RECT.left, eax
  mov [xdi].RECT.right, ecx
  mov eax, [xsi].RECT.top
  mov ecx, [xsi].RECT.bottom
  .if SDWORD ptr eax > ecx
    xchg eax, ecx
  .endif
  PXC_LimitReg eax
  PXC_LimitReg ecx
  mov [xdi].RECT.top, eax
  mov [xdi].RECT.bottom, ecx
  ret
Pxc_NormRect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_IsFinite
; Purpose:    Check REAL4 values.
; Arguments:  Arg1: -> REAL4 array.
;             Arg2: Number of values.
; Return:     eax = TRUE if there is no NaN and no infinite value, otherwise FALSE.

align ALIGN_CODE
Pxc_IsFinite proc pValues:POINTER, dCount:DWORD
  mov xdx, pValues
  mov ecx, dCount
  .while ecx != 0
    mov eax, DWORD ptr [xdx]
    and eax, 7F800000h
    .if eax == 7F800000h
      xor eax, eax
      ret
    .endif
    add xdx, sizeof(REAL4)
    dec ecx
  .endw
  mov eax, TRUE
  ret
Pxc_IsFinite endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_NestClip
; Purpose:    Enter a nested area: its left top corner becomes the new origin, the visible area is the
;             intersection of the area and the current visible area.
; Arguments:  Arg1: -> PXC_CLIP, is changed.
;             Arg2: -> RECT of the area.
; Return:     Nothing.

align ALIGN_CODE
Pxc_NestClip proc uses xdi xsi pClip:POINTER, pRect:PRECT
  local Rct:RECT

  invoke Pxc_NormRect, addr Rct, pRect
  mov xsi, pClip
  assume xsi:ptr PXC_CLIP

  ;Bitmap coordinates of the area
  mov eax, [xsi].Origin.x
  add Rct.left, eax
  add Rct.right, eax
  mov eax, [xsi].Origin.y
  add Rct.top, eax
  add Rct.bottom, eax

  mov eax, Rct.left
  PXC_LimitReg eax
  mov [xsi].Origin.x, eax
  mov eax, Rct.top
  PXC_LimitReg eax
  mov [xsi].Origin.y, eax

  ;Intersection
  mov eax, Rct.left
  PXC_MaxReg eax, [xsi].Rct.left
  mov ecx, Rct.right
  PXC_MinReg ecx, [xsi].Rct.right
  mov edx, Rct.top
  PXC_MaxReg edx, [xsi].Rct.top
  mov edi, Rct.bottom
  PXC_MinReg edi, [xsi].Rct.bottom
  .if SDWORD ptr eax >= ecx || SDWORD ptr edx >= edi
    xor eax, eax                                        ;Nothing visible
    xor ecx, ecx
    xor edx, edx
    xor edi, edi
  .endif
  mov [xsi].Rct.left, eax
  mov [xsi].Rct.right, ecx
  mov [xsi].Rct.top, edx
  mov [xsi].Rct.bottom, edi
  assume xsi:nothing
  ret
Pxc_NestClip endp

endif


; ==================================================================================================
;    Objects
; ==================================================================================================

%include &ObjPath&PixelCanvas_SCL.inc
%include &ObjPath&PixelCanvas_SSE2.inc
%include &ObjPath&PixelCanvas_AVX2.inc

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  @CatStr(%??ObjPfx, <PixelCanvas>) textequ @CatStr(%??ObjPfx, <PixelCanvas_AVX2>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <PixelCanvas>) textequ @CatStr(%??ObjPfx, <PixelCanvas_SSE2>)
else
  @CatStr(%??ObjPfx, <PixelCanvas>) textequ @CatStr(%??ObjPfx, <PixelCanvas_SCL>)
endif
