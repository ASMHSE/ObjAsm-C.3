; ==================================================================================================
; Title:      PixelCanvas.inc
; Author:     G. Friedrich
; Version:    C.2.5
; Purpose:    Select the code of the PixelCanvas object: drawing surface, derived from Pixelmap,
;             with a clip/origin stack, blits, fills, raster operations and smooth lines.
; Notes:      Version C.2.5, December 2026
;               - New methods BlitTransform, BlitRotated, FillRadial, MakeRadialTable, DrawSmoothArc,
;                 FillSmoothPie and DrawSmoothDashes, see PixelCanvas_Common.inc.
;             Version C.2.4, December 2026
;                 - Blits and tiles are faster.
;             Version C.2.3, December 2026
;               - Filled smooth polygons are faster.
;             Version C.2.2, December 2026
;               - Filled smooth polygons, see FillSmoothPolygon and FillSmoothPolyPolygon.
;             Version C.2.1, December 2026
;               - Option PIXELMAP_AVX2.
;             Version C.2.0, December 2026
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
;             All objects are available and can also be used with their own names. A program that does not need
;               the AVX2 objects gets smaller with this line before MakeObjects Pixelmap:
;                 PIXELMAP_AVX2 equ FALSE
;               It applies to Pixelmap and PixelCanvas and has no effect with CPU(AVX2) or better.
;             The methods and the resulting pixels of all objects are the same.
;             The selected object always gets PixelCanvasID. A stream can be loaded by all programs,
;               no matter which code they use.
;             This works with MakeObjects and LoadObjects, PixelCanvas.lib contains all objects.
; ==================================================================================================


ifndef PIXELMAP_AVX2
  PIXELMAP_AVX2     equ   TRUE                          ;See Notes
endif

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
PXC_BLT_SMOOTH        equ   20h                         ;BlitTransform, BlitRotated: mix 4 source pixels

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

;Fill modes of the smooth polygons (dFillMode)
PXC_FILL_WINDING      equ   0                           ;Everything inside of the outline
PXC_FILL_ALTERNATE    equ   1                           ;Areas covered twice, 4 times ... are holes

;Radial gradients (dCurve), see MakeRadialTable
PXC_RADIAL_FALL       equ   0                           ;Full intensity in the center
PXC_RADIAL_RISE       equ   1                           ;Full intensity at the edge
PXC_RADIAL_RING       equ   2                           ;Full intensity between them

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
  Color     DWORD     8 dup(?)                          ;Same as pixels
  SrcWeight WORD      16 dup(?)                         ;src*SrcWeight + dst*Weight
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
  dStep     DWORD     ?                                 ;BYTEs from segment to segment in the point array
  pEnds     POINTER   ?                                 ;NULL or -> end indexes of the rows, see Pxc_LineSort
PXC_LINE ends

;Position and steps of the sampling procedures and their working memory. Must be aligned to 32 bytes
PXC_SAMPLER struct
  LaneU     DWORD     8 dup(?)                          ;Positions of the next pixels
  LaneV     DWORD     8 dup(?)
  LaneStepU DWORD     8 dup(?)
  LaneStepV DWORD     8 dup(?)
  LanePitch WORD      16 dup(?)                         ;1, dPitch ..
  Index     DWORD     8 dup(?)                          ;Texel numbers
  WeightA   DWORD     8 dup(?)                          ;Weights of the upper texels
  WeightB   DWORD     8 dup(?)                          ;Weights of the lower texels
  sdU       SDWORD    ?                                 ;Position in the source, 16.16 bits
  sdV       SDWORD    ?
  sdStepU   SDWORD    ?                                 ;Movement from pixel to pixel
  sdStepV   SDWORD    ?
  dPitch    DWORD     ?                                 ;Pixels per source row, max. PXC_TRANS_LIMIT
  pPixels   POINTER   ?                                 ;-> First source pixel
PXC_SAMPLER ends

;Data of a transformed blit. Must be aligned to 32 bytes
PXC_TRANS struct
  Smp       PXC_SAMPLER {}                              ;Must be the first member
  UX        REAL8     ?                                 ;Position in the source: U = UX*x + UY*y + U0
  UY        REAL8     ?
  U0        REAL8     ?
  VX        REAL8     ?                                 ;                        V = VX*x + VY*y + V0
  VY        REAL8     ?
  V0        REAL8     ?
  InvU      REAL8     ?                                 ;1/UX, 1/VX
  InvV      REAL8     ?
  RowU      REAL8     ?                                 ;U and V of the current row at x = 0
  RowV      REAL8     ?
  VisL      REAL8     ?                                 ;First and last visible pixel
  VisR      REAL8     ?
  OuterU    REAL8     2 dup(?)                          ;Limits of U and V: first, last
  OuterV    REAL8     2 dup(?)
  InnerU    REAL8     2 dup(?)
  InnerV    REAL8     2 dup(?)
  dConstU   DWORD     ?                                 ;TRUE: U is the same in the whole row
  dConstV   DWORD     ?
  sdStepU   SDWORD    ?
  sdStepV   SDWORD    ?
  InvLenU   REAL8     ?                                 ;Smooth borders: destination pixels per texel,
  InvLenV   REAL8     ?
  EndU      REAL8     ?                                 ;end of the source,
  EndV      REAL8     ?
  LimU      REAL8     ?                                 ;last texel, 16.16 bits
  LimV      REAL8     ?
  sdMaxU    SDWORD    ?                                 ;Limits of the positions, 16.16 bits
  sdMaxV    SDWORD    ?
  dSrcCols  DWORD     ?
  dSrcRows  DWORD     ?
  dSmooth   DWORD     ?
  dInner    DWORD     ?                                 ;TRUE: there are pixels without a border
  dOpaque   DWORD     ?                                 ;0FF000000h: ignore the source alpha
  dDirect   DWORD     ?                                 ;TRUE: write the sampled pixels to the destination
  dPremul   DWORD     ?                                 ;TRUE: the source pixels must be premultiplied
  sdBegin   SDWORD    ?                                 ;Result of Pxc_TransSpan
  sdEnd     SDWORD    ?
  sdFirst   SDWORD    ?                                 ;Rows to draw
  sdLast    SDWORD    ?
  Vis       RECT      {}                                ;Visible area in bitmap coordinates
  Origin    POINT     {}
  SrcPos    POINT     {}                                ;Visible part of the source RECT
  dDstCols  DWORD     ?                                 ;Width of the destination bitmap
  pDstRow   POINTER   ?                                 ;-> First pixel of the current row
  pBuffer   POINTER   ?                                 ;-> Sampled pixels
  pSample   POINTER   ?                                 ;Procedures and constants: pixels inside of the
  pProc     POINTER   ?                                 ;source
  pRow      POINTER   ?
  pEdgeProc POINTER   ?                                 ;Pixels on its border, always premultiplied
  pEdgeRow  POINTER   ?
PXC_TRANS ends

;Data of a radial gradient. Must be aligned to 32 bytes
PXC_RADIAL struct
  CenterX   REAL4     8 dup(?)
  PosY2     REAL4     8 dup(?)                          ;Squared vertical distance of the row
  Scale     REAL4     8 dup(?)                          ;255/radius
  Edge      REAL4     8 dup(?)                          ;Radius + 0.5
  pTable    POINTER   ?                                 ;-> 256 pixels
PXC_RADIAL ends

;Data of an arc. Must be aligned to 32 bytes. Points and directions are relative to the center
PXC_ARC struct
  CenterX   REAL4     8 dup(?)
  Radius    REAL4     8 dup(?)
  Limit     REAL4     8 dup(?)                          ;Coverage = 0 at this distance
  Scale     REAL4     8 dup(?)                          ;255*min(line width, 1)
  DirSY     REAL4     8 dup(?)                          ;Direction of the start point
  DirEY     REAL4     8 dup(?)                          ;Direction of the end point
  StartX    REAL4     8 dup(?)                          ;Start and end point
  EndX      REAL4     8 dup(?)
  PosY2     REAL4     8 dup(?)                          ;Current row: y^2
  CrossS    REAL4     8 dup(?)                          ;DirSX*y
  CrossE    REAL4     8 dup(?)                          ;DirEX*y
  StartY2   REAL4     8 dup(?)                          ;(y - StartY)^2
  EndY2     REAL4     8 dup(?)
  dMode     DWORD     ?                                 ;PXC_ARC_xxx
  r4DirSX   REAL4     ?
  r4DirEX   REAL4     ?
  r4StartY  REAL4     ?
  r4EndY    REAL4     ?
  r4CenterY REAL4     ?
  Left      REAL8     ?                                 ;Bounds, relative to the center
  Right     REAL8     ?
  Top       REAL8     ?
  Bottom    REAL8     ?
PXC_ARC ends

PXC_ARC_FULL          equ   0                           ;Complete circle
PXC_ARC_AND           equ   1                           ;Up to 180 degrees
PXC_ARC_OR            equ   2

;Data of a dashed line
PXC_DASH struct
  pPoints   POINTER   ?                                 ;-> PXC_POINTs
  pDashes   POINTER   ?                                 ;-> REAL4 lengths: line, gap, line ...
  dPoints   DWORD     ?
  dDashes   DWORD     ?
  Period    REAL8     ?                                 ;Length of the pattern
  Phase     REAL8     ?                                 ;Position in the pattern, 0..Period
  Left      REAL8     ?                                 ;Lines outside of this area are not visible
  Top       REAL8     ?
  Right     REAL8     ?
  Bottom    REAL8     ?
PXC_DASH ends

PXC_CHUNK             equ   256                         ;Pixels processed together
PXC_TRANS_LIMIT       equ   32767                       ;Max. source size
PXC_PIE_POINTS        equ   4096                        ;Max. points of a circle
PXC_DASH_LIMIT        equ   80000h                      ;Max. number of visible dashes

;Edge of a filled polygon. Coordinates: 1/256 pixels, pixel 0 = 0..255
PXC_EDGE struct
  pNext     POINTER   ?                                 ;-> Next edge of a list. Must be the first member
  sdPosY    SDWORD    ?                                 ;Upper end
  sdEndX    SDWORD    ?                                 ;Lower end
  sdEndY    SDWORD    ?
  sdDir     SDWORD    ?                                 ;1 = downwards, -1 = upwards
  sdCurX    SDWORD    ?                                 ;Position at the upper side of the current row
  sdNextX   SDWORD    ?                                 ;Position at its lower side
  sdStepX   SDWORD    ?                                 ;Movement of sdNextX from row to row
  sdSign    SDWORD    ?                                 ;Additional movement at an overflow of dRem
  dRem      DWORD     ?                                 ;Remainder of sdNextX, 0..dDeltaY-1
  dRemStep  DWORD     ?
  dDeltaY   DWORD     ?                                 ;Always > 0
PXC_EDGE ends

;Data of a filled polygon. The visible area is limited to the bounds of the shape
PXC_POLY struct
  pHeads    POINTER   ?                                 ;-> Edge lists, one for each visible row
  pEdges    POINTER   ?                                 ;-> Next free PXC_EDGE
  pSums     POINTER   ?                                 ;-> Coverage changes of a row, dCols + 2 SDWORDs
  pBits     POINTER   ?                                 ;-> Changed columns of a row, 1 bit for each one
  pCover    POINTER   ?                                 ;-> Coverage BYTEs of a row
  pActive   POINTER   ?                                 ;-> First edge of the current row
  pRow      POINTER   ?                                 ;-> PXC_ROW
  pCoverProc POINTER  ?                                 ;Row procedure for partly covered pixels
  pSolidProc POINTER  ?                                 ;Row procedure for completely covered pixels
  Vis       RECT      {}                                ;Visible area, relative to the origin
  sdOrgX    SDWORD    ?                                 ;Left side of the visible area, 1/256 pixels
  dCols     DWORD     ?                                 ;Width of the visible area
  dFillMode DWORD     ?                                 ;PXC_FILL_xxx
PXC_POLY ends

PXC_POLY_LIMIT        equ   4A7FFFFCh                   ;REAL4 4194303.0, limit of polygon coordinates
PXC_POLY_RANGE        equ   4194305                     ;No polygon reaches the columns +/- this value
PXC_POLY_FULL         equ   20000h                      ;Sum of a completely covered pixel: 256*256*2
PXC_POLY_RUN          equ   8                           ;Shorter runs of equal pixels are not filled. 4..8
PXC_POLY_STACK        equ   2560                        ;BYTEs, small shapes need no heap memory

PXC_TILE_PIXELS       equ   64                          ;BlitTile: longer rows need an allocated buffer
PXC_COVER_SLACK       equ   16                          ;Unused BYTEs behind the coverage of a row
PXC_SORT_LIMIT        equ   8                           ;Lines with more segments are sorted
PXC_PIE_STACK         equ   256                         ;Pies with more points need heap memory

;Row procedure: -> Destination pixels, -> source, pixel count (> 0), -> PXC_ROW
PXC_RowProc   typedef proto :POINTER, :POINTER, :DWORD, :POINTER
PPXC_RowProc  typedef ptr PXC_RowProc

;Smooth lines
PXC_BezierCountProc   typedef proto :POINTER                    ;-> 4 points. eax = Segments
PPXC_BezierCountProc  typedef ptr PXC_BezierCountProc
PXC_BezierPointsProc  typedef proto :POINTER, :POINTER, :DWORD  ;-> Result, -> 4 points, segments
PPXC_BezierPointsProc typedef ptr PXC_BezierPointsProc
PXC_LineInitProc      typedef proto :POINTER, :POINTER          ;-> PXC_LINE, -> points
PPXC_LineInitProc     typedef ptr PXC_LineInitProc
PXC_LineRowProc       typedef proto :POINTER, :SDWORD           ;-> PXC_LINE, row
PPXC_LineRowProc      typedef ptr PXC_LineRowProc

;Sampling: -> pixels (there is space for 8 more), -> PXC_SAMPLER, pixel count (> 0)
PXC_SampleProc        typedef proto :POINTER, :POINTER, :DWORD
PPXC_SampleProc       typedef ptr PXC_SampleProc
;Shapes: -> pixels or coverage (there is space for 8 more), -> data, first column, pixel count (> 0)
PXC_ShapeProc         typedef proto :POINTER, :POINTER, :SDWORD, :DWORD
PPXC_ShapeProc        typedef ptr PXC_ShapeProc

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
  pFillColor    POINTER   ?                             ;Smooth shapes: color channels only, no source
  pRowConst     POINTER   ?                             ;Blits with one option: overall alpha,
  pRowAlpha     POINTER   ?                             ;source alpha,
  pRowKey       POINTER   ?                             ;color key,
  pRowPremul1   POINTER   ?                             ;premultiplied, no overall alpha,
  pRowAdd1      POINTER   ?                             ;add or subtract without alpha
  pRowSub1      POINTER   ?
  pSampleNear   POINTER   ?                             ;Transformed blits: nearest pixel,
  pSampleLin    POINTER   ?                             ;mix of 4 pixels,
  pSampleLinA   POINTER   ?                             ;mix of 4 pixels, result is premultiplied
  pRadialRow    POINTER   ?                             ;Pixels of a radial gradient
  pArcRow       POINTER   ?                             ;Coverage of an arc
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
; Macro:      PXC_SCL_Div255
; Purpose:    Calculate round(x/255) of 2 WORDs in a register. 128 must already be added to both.
; Return:     Reg = 00XX00XXh.

PXC_SCL_Div255 macro Reg:req, Tmp:req
  mov Tmp, Reg
  shr Tmp, 8
  and Tmp, 00FF00FFh
  add Reg, Tmp
  shr Reg, 8
  and Reg, 00FF00FFh
endm

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_FpuOpen, PXC_FpuClose
; Purpose:    Set the FPU to a precision of 53 bits and rounding to nearest / restore the settings.

PXC_FpuOpen macro
  fnstcw wOldCW
  movzx eax, wOldCW
  and eax, 0F0FFh
  or eax, 0200h
  mov wNewCW, ax
  fldcw wNewCW
endm

PXC_FpuClose macro
  fldcw wOldCW
endm

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_FpuMax, PXC_FpuMin
; Purpose:    st(0) = max/min(st(0), Operand).

PXC_FpuMax macro Operand:req
  fld Operand
  fcomi st(0), st(1)
  .if !CARRY? && !ZERO?                                 ;Operand > st(1)
    fstp st(1)
  .else
    fstp st(0)
  .endif
endm

PXC_FpuMin macro Operand:req
  fld Operand
  fcomi st(0), st(1)
  .if CARRY?                                            ;Operand < st(1)
    fstp st(1)
  .else
    fstp st(0)
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_FpuTrunc
; Purpose:    Integer part of st(0), which must be >= 0. st(0) is removed.

PXC_FpuTrunc macro Reg32:req, sdTmp:req
  fist sdTmp                                            ;Rounded to nearest
  fild sdTmp
  fcomip st(0), st(1)
  fstp st(0)
  mov Reg32, sdTmp
  .if !CARRY? && !ZERO?
    dec Reg32                                           ;It was rounded up
  .endif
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
  PXC_Splat8 [xbx].PXC_ROW.Color, eax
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

  mov edx, dFlags
  and edx, PXC_BLT_SRCALPHA or PXC_BLT_COLORKEY or PXC_BLT_ADD or PXC_BLT_SUB or PXC_BLT_PREMUL
  .if eax == 255                                        ;Simple cases have faster procedures
    .if dFlags == PXC_BLT_COPY
      mov xax, [xdi].PXC_KERNEL.pRowCopy
      ret
    .elseif edx == PXC_BLT_SRCALPHA
      mov xdi, [xdi].PXC_KERNEL.pRowAlpha
    .elseif edx == PXC_BLT_COLORKEY
      mov xdi, [xdi].PXC_KERNEL.pRowKey
    .elseif edx == PXC_BLT_PREMUL || edx == (PXC_BLT_PREMUL or PXC_BLT_SRCALPHA)
      mov xdi, [xdi].PXC_KERNEL.pRowPremul1
    .elseif edx == PXC_BLT_ADD
      mov xdi, [xdi].PXC_KERNEL.pRowAdd1
    .elseif edx == PXC_BLT_SUB
      mov xdi, [xdi].PXC_KERNEL.pRowSub1
    .else
      jmp @@General
    .endif
  .elseif edx == 0
    mov ecx, eax                                        ;The alpha channels of the destination are kept
    imul edx, eax, 10001h
    PXC_SplatQ [xbx].PXC_ROW.SrcWeight, edx, ecx
    xor edx, 00FF00FFh
    xor ecx, 00FF00FFh
    PXC_SplatQ [xbx].PXC_ROW.Weight, edx, ecx
    mov xdi, [xdi].PXC_KERNEL.pRowConst
  .else
@@General:
    .if edx & PXC_BLT_ADD
      mov xdi, [xdi].PXC_KERNEL.pRowAdd
    .elseif edx & PXC_BLT_SUB
      mov xdi, [xdi].PXC_KERNEL.pRowSub
    .elseif edx & PXC_BLT_PREMUL
      mov xdi, [xdi].PXC_KERNEL.pRowPremul
    .else
      mov xdi, [xdi].PXC_KERNEL.pRowBlend
    .endif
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
  mov xax, xdi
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
; Macro:      PXC_FixCoord
; Purpose:    Convert a coordinate of a polygon. Integer code: the result doesn't depend on the CPU
;             option or on the rounding mode of the caller.
; Arguments:  Arg1: REAL4 operand, no NaN. The value is limited to +/- 4194303.
; Return:     eax = floor(value*256 + 0.5). ecx, edx and edi are destroyed.

PXC_FixCoord macro Value:req
  local @@Left, @@Tiny, @@Sign
  mov eax, DWORD ptr Value
  mov edx, eax
  sar eax, 31                                           ;-1 if negative, otherwise 0
  and edx, 7FFFFFFFh
  cmp edx, PXC_POLY_LIMIT
  mov ecx, PXC_POLY_LIMIT
  cmova edx, ecx
  mov edi, edx
  and edx, 7FFFFFh
  shr edi, 23
  or edx, 800000h
  mov ecx, 127 + 23 - 8
  sub ecx, edi                                          ;Value*256 = edx/2^ecx
  jle @@Left
  cmp ecx, 25
  ja @@Tiny                                             ;Smaller than 1/2 unit
  dec ecx
  shr edx, cl                                           ;The last bit is the first digit after the point
  .if eax != 0                                          ;Half units are always rounded up
    mov edx, DWORD ptr Value
    and edx, 7FFFFFh
    or edx, 800000h
    mov edi, 1
    shl edi, cl
    lea edx, [edx + edi - 1]
    shr edx, cl
    shr edx, 1
  .else
    inc edx
    shr edx, 1
  .endif
  jmp @@Sign
@@Tiny:
  xor edx, edx
  jmp @@Sign
@@Left:
  neg ecx
  shl edx, cl
@@Sign:
  xor edx, eax
  sub edx, eax
  mov eax, edx
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_PolyLimits
; Purpose:    Update the limits of a coordinate, the bits of a REAL4 in the order of its values.
; Arguments:  Arg1: REAL4 operand. NaN and infinite values jump to @@Nothing.
;             Arg2: Minimum.
;             Arg3: Maximum.
; Note:       eax, ecx and edx are destroyed.

PXC_PolyLimits macro Value:req, Minimum:req, Maximum:req
  mov eax, DWORD ptr Value
  mov ecx, eax
  and ecx, 7F800000h
  cmp ecx, 7F800000h
  je @@Nothing
  cdq
  shr edx, 1
  xor eax, edx
  mov ecx, Minimum
  cmp eax, ecx
  cmovl ecx, eax
  mov Minimum, ecx
  mov ecx, Maximum
  cmp eax, ecx
  cmovg ecx, eax
  mov Maximum, ecx
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_PolyBounds
; Purpose:    Check the points of a shape and limit the visible area to its bounds.
; Arguments:  Arg1: -> PXC_POLY. Vis must be set.
;             Arg2: -> PXC_POINTs.
;             Arg3: Number of points (> 0).
; Return:     eax = TRUE if there is something to draw, FALSE if there is a NaN, an infinite value or
;             nothing visible.

align ALIGN_CODE
Pxc_PolyBounds proc uses xbx xdi xsi pPoly:POINTER, pPoints:POINTER, dCount:DWORD
  local sdMinX:SDWORD, sdMinY:SDWORD, sdMaxX:SDWORD, sdMaxY:SDWORD

  mov xsi, pPoints
  mov sdMinX, 7FFFFFFFh
  mov sdMinY, 7FFFFFFFh
  mov sdMaxX, 80000000h
  mov sdMaxY, 80000000h
  mov ebx, dCount
  .repeat
    PXC_PolyLimits [xsi].PXC_POINT.x, sdMinX, sdMaxX
    PXC_PolyLimits [xsi].PXC_POINT.y, sdMinY, sdMaxY
    add xsi, sizeof(PXC_POINT)
    dec ebx
  .until ZERO?

  mov xsi, pPoly
  assume xsi:ptr PXC_POLY
  for Coord, <MinX, MinY, MaxX, MaxY>
    mov eax, sd&Coord
    cdq
    shr edx, 1
    xor sd&Coord, edx
    PXC_FixCoord sd&Coord
    add eax, 128
    mov sd&Coord, eax
  endm
  mov eax, sdMinX
  sar eax, 8
  PXC_MaxReg eax, [xsi].Vis.left
  mov [xsi].Vis.left, eax
  mov ecx, sdMaxX
  add ecx, 255
  sar ecx, 8
  PXC_MinReg ecx, [xsi].Vis.right
  mov [xsi].Vis.right, ecx
  sub ecx, eax
  jle @@Nothing
  mov [xsi].dCols, ecx
  shl eax, 8
  mov [xsi].sdOrgX, eax
  mov eax, sdMinY
  sar eax, 8
  PXC_MaxReg eax, [xsi].Vis.top
  mov [xsi].Vis.top, eax
  mov ecx, sdMaxY
  add ecx, 255
  sar ecx, 8
  PXC_MinReg ecx, [xsi].Vis.bottom
  mov [xsi].Vis.bottom, ecx
  cmp eax, ecx
  jge @@Nothing
  assume xsi:nothing
  mov eax, TRUE
  ret
@@Nothing:
  xor eax, eax
  ret
Pxc_PolyBounds endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_PolyEdges
; Purpose:    Add the visible edges of a closed polygon to the edge lists.
; Arguments:  Arg1: -> PXC_POLY.
;             Arg2: -> PXC_POINTs.
;             Arg3: Number of points (> 0).
; Return:     Nothing.
; Note:       The position of an edge at the lower side of a row is X +/- floor(height*width/DeltaY).
;             It is moved from row to row with the remainder of this division, so it is always exact.

align ALIGN_CODE
Pxc_PolyEdges proc uses xbx xdi xsi pPoly:POINTER, pPoints:POINTER, dCount:DWORD
  local sdOldX:SDWORD, sdOldY:SDWORD, sdNewX:SDWORD, sdNewY:SDWORD, pPoint:POINTER
  local sdUpperX:SDWORD, sdUpperY:SDWORD, dWidth:DWORD, sdRow:SDWORD, sdBottom:SDWORD

  mov xsi, pPoly
  assume xsi:ptr PXC_POLY
  mov eax, dCount                                       ;The first edge begins at the last point
  dec eax
  shl eax, $Log2(sizeof(PXC_POINT))
  mov xbx, pPoints
  mov pPoint, xbx
  add xbx, xax
  PXC_FixCoord [xbx].PXC_POINT.x
  add eax, 128                                          ;Whole numbers are pixel centers
  mov sdOldX, eax
  PXC_FixCoord [xbx].PXC_POINT.y
  add eax, 128
  mov sdOldY, eax

  .repeat
    mov xbx, pPoint
    PXC_FixCoord [xbx].PXC_POINT.x
    add eax, 128
    mov sdNewX, eax
    PXC_FixCoord [xbx].PXC_POINT.y
    add eax, 128
    mov sdNewY, eax
    add xbx, sizeof(PXC_POINT)
    mov pPoint, xbx

    cmp eax, sdOldY
    je @@Next                                           ;Horizontal edges are not needed
    ;Edges always go downwards. So 2 polygons get the same pixels at a common edge
    mov xdi, [xsi].pEdges
    assume xdi:ptr PXC_EDGE
    mov ecx, sdOldX
    mov edx, sdOldY
    mov ebx, sdNewX
    mov [xdi].sdDir, 1
    .if SDWORD ptr eax < edx
      xchg eax, edx
      xchg ebx, ecx
      mov [xdi].sdDir, -1
    .endif
    mov sdUpperX, ecx
    mov sdUpperY, edx
    mov [xdi].sdPosY, edx
    mov [xdi].sdEndY, eax
    mov [xdi].sdEndX, ebx
    mov [xdi].sdCurX, ecx

    ;Visible?
    cmp ebx, ecx
    cmovg ebx, ecx
    sar ebx, 8
    cmp ebx, [xsi].Vis.right
    jge @@Next
    dec eax
    sar eax, 8                                          ;Last row
    sar edx, 8                                          ;First row
    cmp eax, [xsi].Vis.top
    jl @@Next
    cmp edx, [xsi].Vis.bottom
    jge @@Next
    PXC_MaxReg edx, [xsi].Vis.top
    mov sdRow, edx

    ;Position at the lower side of the first row, step from row to row
    lea eax, [edx + 1]
    shl eax, 8
    mov sdBottom, eax
    mov ecx, [xdi].sdEndY
    mov ebx, ecx
    sub ebx, sdUpperY                                   ;ebx = DeltaY
    mov [xdi].dDeltaY, ebx
    mov eax, [xdi].sdEndX
    sub eax, sdUpperX
    cdq
    mov [xdi].sdSign, edx                               ;-1 or 0
    xor eax, edx
    sub eax, edx
    mov dWidth, eax
    xor ecx, ecx
    mov [xdi].sdStepX, ecx
    mov [xdi].dRem, ecx
    mov [xdi].dRemStep, ecx
    mov eax, sdUpperX
    mov [xdi].sdNextX, eax
    .if dWidth != ecx
      mov ecx, sdBottom
      mov eax, ecx
      sub eax, 256
      .if SDWORD ptr eax > sdUpperY                     ;The upper part is not visible
        sub eax, sdUpperY
        mul dWidth
        div ebx
        mov [xdi].dRem, edx
        xor eax, [xdi].sdSign
        sub eax, [xdi].sdSign
        add eax, sdUpperX
        mov [xdi].sdCurX, eax
        mov [xdi].sdNextX, eax
        .if SDWORD ptr ecx < [xdi].sdEndY
          mov eax, 256
          mul dWidth
          div ebx
          mov [xdi].dRemStep, edx
          mov ecx, [xdi].sdSign
          xor eax, ecx
          sub eax, ecx
          mov [xdi].sdStepX, eax
          add [xdi].sdNextX, eax
          add edx, [xdi].dRem
          .if edx >= ebx
            sub edx, ebx
            or ecx, 1                                   ;-1 or 1
            add [xdi].sdNextX, ecx
          .endif
          mov [xdi].dRem, edx
        .endif
      .elseif SDWORD ptr ecx < [xdi].sdEndY
        mov eax, ecx
        sub eax, sdUpperY
        mul dWidth
        div ebx
        mov [xdi].dRem, edx
        xor eax, [xdi].sdSign
        sub eax, [xdi].sdSign
        add [xdi].sdNextX, eax
        add ecx, 256
        .if SDWORD ptr ecx < [xdi].sdEndY               ;So DeltaY is greater than 256
          mov eax, 256
          mul dWidth
          div ebx
          mov [xdi].dRemStep, edx
          xor eax, [xdi].sdSign
          sub eax, [xdi].sdSign
          mov [xdi].sdStepX, eax
        .endif
      .endif
    .endif
    or [xdi].sdSign, 1                                  ;-1 or 1

    mov edx, sdRow
    sub edx, [xsi].Vis.top                              ;Insert it in the list of the first row
    mov xcx, [xsi].pHeads
    lea xcx, [xcx + sizeof(POINTER)*xdx]
    mov xax, [xcx]
    mov [xdi].pNext, xax
    mov [xcx], xdi
    add [xsi].pEdges, sizeof(PXC_EDGE)
    assume xdi:nothing
@@Next:
    m2m sdOldX, sdNewX, eax
    m2m sdOldY, sdNewY, eax
    dec dCount
  .until ZERO?
  assume xsi:nothing
  ret
Pxc_PolyEdges endp

.const
align 4
PXC_PolyInverse label DWORD                             ;Ceil(2^32/index), index = 2..512
  DWORD 0, 0
  $$PxcIndex = 2
  repeat 511
    DWORD 0FFFFFFFFh / $$PxcIndex + 1
    $$PxcIndex = $$PxcIndex + 1
  endm
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_PolyDraw
; Purpose:    Draw the visible rows of a shape.
; Arguments:  Arg1: -> PXC_POLY.
;             Arg2: -> Pixel at the upper left corner of the visible area.
;             Arg3: Bytes from a row to the next one.
; Return:     Nothing.
; Notes:      - The area at the right side of an edge gets the height of the edge, the pixels under the
;               edge the exact part of their area. pSums contains the changes from a pixel to the next
;               one, so the values of all edges can be added.
;             - pBits contains a bit for each changed column. All pixels between 2 changed columns have
;               the same coverage: completely covered ones are filled, the empty ones are skipped.
;             - Neither the clipping nor a movement by whole pixels changes the result.

if TARGET_BITNESS eq 64
  PXC_Height       textequ <r8d>                        ;These values are used very often
  PXC_SignedHeight textequ <r9d>
  PXC_Column       textequ <r10d>
  PXC_Part         textequ <r11d>
  PXC_Cur          textequ <r12d>                       ;These ones are kept by the row procedures
  PXC_Sum          textequ <r13d>
  PXC_Cov          textequ <r14d>
  PXC_Base         textequ <r15d>
  PXC_PolyRegs     textequ <xbx xdi xsi r12 r13 r14 r15>
else
  PXC_Height       textequ <dHeight>
  PXC_SignedHeight textequ <sdHeight>
  PXC_Column       textequ <dColumn>
  PXC_Part         textequ <dPart>
  PXC_Cur          textequ <dCur>
  PXC_Sum          textequ <sdSum>
  PXC_Cov          textequ <dCov>
  PXC_Base         textequ <dBase>
  PXC_PolyRegs     textequ <xbx xdi xsi>
endif

align ALIGN_CODE
%Pxc_PolyDraw proc uses PXC_PolyRegs pPoly:POINTER, pFirst:POINTER, xStride:XWORD
  local pCoverProc:PPXC_RowProc, pSolidProc:PPXC_RowProc, pRow:POINTER, pPixels:POINTER
  local pLink:POINTER, pWord:POINTER, pSaved:POINTER
  local dRowIndex:DWORD, dRows:DWORD, sdTop:SDWORD, sdBottom:SDWORD
  local dWidth:DWORD, sdPos2:SDWORD, dTaken:DWORD, dLast:DWORD, dStep:DWORD, dStepRem:DWORD, sdMask:SDWORD
  local dCols:DWORD, dPiece:DWORD, dTouched:DWORD
  local dFillMode:DWORD
if TARGET_BITNESS eq 32
  local dHeight:DWORD, sdHeight:SDWORD, dColumn:DWORD, dPart:DWORD
  local dCur:DWORD, sdSum:SDWORD, dCov:DWORD, dBase:DWORD
endif

  mov xsi, pPoly
  assume xsi:ptr PXC_POLY
  m2m pCoverProc, [xsi].pCoverProc, xax
  m2m pSolidProc, [xsi].pSolidProc, xax
  m2m pRow, [xsi].pRow, xax
  m2m pPixels, pFirst, xax
  m2m dCols, [xsi].dCols, eax
  m2m dFillMode, [xsi].dFillMode, eax
  m2z dRowIndex
  mov eax, [xsi].Vis.top
  mov ecx, [xsi].Vis.bottom
  sub ecx, eax
  mov dRows, ecx
  shl eax, 8
  mov sdTop, eax

@@NextRow:
  mov eax, sdTop
  add eax, 256
  mov sdBottom, eax

  ;Add the edges that begin in this row
  mov ecx, dRowIndex
  mov xdx, [xsi].pHeads
  mov xbx, [xdx + sizeof(POINTER)*xcx]
  mov xax, [xsi].pActive
  .while xbx != NULL
    mov xdx, [xbx].PXC_EDGE.pNext
    mov [xbx].PXC_EDGE.pNext, xax
    mov xax, xbx
    mov xbx, xdx
  .endw
  mov [xsi].pActive, xax
  test xax, xax
  jz @@RowDone
  lea xcx, [xsi].pActive
  mov pLink, xcx
  mov xbx, xax

  ;Part of the edge in this row: ecx, eax = position at its upper and lower end, edi = height
  assume xbx:ptr PXC_EDGE
@@Edge:
  mov eax, [xbx].sdEndY
  cmp eax, sdBottom
  jle @@LastPart
  mov edx, [xbx].dRem                                   ;Next position
  add edx, [xbx].dRemStep
  mov edi, edx
  mov eax, [xbx].sdNextX
  mov ecx, eax
  add ecx, [xbx].sdStepX
  sub edi, [xbx].dDeltaY
  cmovnc edx, edi
  mov [xbx].dRem, edx
  sbb edi, edi
  not edi
  and edi, [xbx].sdSign
  add ecx, edi
  mov [xbx].sdNextX, ecx
  mov ecx, [xbx].sdCurX
  mov [xbx].sdCurX, eax
  mov edx, [xbx].sdPosY
  PXC_MaxReg edx, sdTop
  mov edi, sdBottom
  sub edi, edx
  mov pLink, xbx                                        ;pNext is the first member
  jmp @@Part
@@LastPart:
  mov edx, [xbx].sdPosY
  PXC_MaxReg edx, sdTop
  mov edi, eax
  sub edi, edx
  mov xcx, pLink                                        ;The edge ends here, remove it
  mov xax, [xbx].pNext
  mov [xcx], xax
  mov ecx, [xbx].sdCurX
  mov eax, [xbx].sdEndX
@@Part:
  mov edx, eax                                          ;From left to right
  cmp eax, ecx
  cmovl eax, ecx
  cmovl ecx, edx
  mov PXC_Height, edi
  imul edi, [xbx].sdDir
  sub eax, [xsi].sdOrgX
  sub ecx, [xsi].sdOrgX
  js @@LeftSide
  mov edx, ecx
  shr edx, 8                                            ;edx = Column
  cmp edx, dCols
  jae @@EdgeDone
  lea ebx, [eax - 1]
  sar ebx, 8                                            ;ebx = Last column
  sub ebx, edx
  cmp ebx, 1
  jg @@Many

  ;One or 2 pixels, without a jump that can't be predicted. With U and V = width in the first and in the
  ;second pixel, the height in the first one is floor(U*height/(U + V))
@@Near:
  mov PXC_Column, edx
  mov PXC_SignedHeight, edi
  lea ebx, [edx + 1]
  shl ebx, 8
  cmp ebx, eax
  cmovg ebx, eax                                        ;Position at the end of the first pixel
  mov edx, eax
  sub edx, ebx
  mov PXC_Part, edx                                        ;V
  sub eax, ecx                                          ;U + V
  sub ebx, ecx                                          ;U
  lea ecx, [2*ecx + ebx]
  lea xdx, PXC_PolyInverse
  mov eax, [xdx + sizeof(DWORD)*xax]
  imul ebx, PXC_Height
  mul ebx
  cmp PXC_Part, 0
  cmove edx, PXC_Height                                    ;edx = Height in the first pixel
  mov eax, edi
  sar eax, 31
  xor edx, eax
  sub edx, eax
  sub edi, edx                                          ;edi = Height in the second pixel
  imul edi, PXC_Part
  mov ebx, PXC_Column
  mov eax, ebx
  shl eax, 9
  sub ecx, eax                                          ;2*average distance to the left side
  imul ecx, edx
  shl edx, 9
  sub edx, ecx
  mov ecx, PXC_SignedHeight                                     ;The sum of all changes is 512*height
  shl ecx, 9
  sub ecx, edx
  sub ecx, edi
  mov xax, [xsi].pSums
  add [xax + sizeof(DWORD)*xbx], edx
  add [xax + sizeof(DWORD)*xbx + sizeof(DWORD)], ecx
  add [xax + sizeof(DWORD)*xbx + 2*sizeof(DWORD)], edi
  mov ecx, ebx
  shr ebx, 5
  and ecx, 31
  mov eax, 7
  shl eax, cl
  mov xdx, [xsi].pBits
  or [xdx + sizeof(DWORD)*xbx], eax
  cmp ecx, 30
  jb @@EdgeDone
  sub ecx, 32
  neg ecx                                               ;1 or 2 bits are in this DWORD
  mov eax, 7
  shr eax, cl
  or [xdx + sizeof(DWORD)*xbx + sizeof(DWORD)], eax

@@EdgeDone:
  mov xax, pLink
  mov xbx, [xax]
  test xbx, xbx
  jnz @@Edge
  jmp @@Cover

  ;More pixels. The height at the right side of a pixel is floor(distance*PXC_Height/dWidth)
@@Many:
  mov PXC_Column, edx
  add ebx, edx
  mov dLast, ebx
  mov sdPos2, eax
  sub eax, ecx
  mov dWidth, eax
  m2z dTaken
  lea eax, [edx + 1]
  shl eax, 8
  sub eax, ecx
  mov PXC_Part, eax                                        ;Width in the first pixel
@@ManyFrom:                                             ;eax = Distance to the first right side
  mul PXC_Height
  div dWidth
  mov ebx, edx                                          ;ebx = Remainder
  mov ecx, eax                                          ;ecx = Height up to this side
  mov eax, PXC_Height
  shl eax, 8
  xor edx, edx
  div dWidth
  mov dStep, eax
  mov dStepRem, edx
  mov eax, edi
  sar eax, 31
  mov sdMask, eax
  mov edx, ecx
  sub edx, dTaken
  mov dTaken, ecx
  xor edx, eax
  sub edx, eax                                          ;Height in the first pixel
  mov eax, edx
  imul eax, PXC_Part
  shl edx, 9
  sub edx, eax
  mov xdi, [xsi].pSums
  mov ecx, PXC_Column
  lea xdi, [xdi + sizeof(DWORD)*xcx]
  add [xdi], eax
  add xdi, sizeof(DWORD)
  mov eax, dLast                                        ;Completely crossed pixels
  PXC_MinReg eax, dCols
  sub eax, ecx
  dec eax
  mov ecx, eax
  mov pSaved, xsi
  mov esi, edx                                          ;esi = Change of the next column
  .if ecx != 0
    .repeat
      mov eax, dStep
      add ebx, dStepRem
      mov edx, ebx
      sub edx, dWidth
      cmovnc ebx, edx
      cmc
      adc eax, 0
      add dTaken, eax
      xor eax, sdMask
      sub eax, sdMask
      shl eax, 8
      add esi, eax
      add [xdi], esi
      mov esi, eax
      add xdi, sizeof(DWORD)
      dec ecx
    .until ZERO?
  .endif
  mov ecx, dLast
  .if ecx < dCols                                       ;Last pixel
    mov eax, PXC_Height
    sub eax, dTaken
    xor eax, sdMask
    sub eax, sdMask
    mov edx, ecx
    shl edx, 8
    sub edx, sdPos2
    neg edx
    imul edx, eax
    shl eax, 9
    sub eax, edx
    add esi, eax
    add [xdi], esi
    add [xdi + sizeof(DWORD)], edx
    inc ecx
  .else
    mov ecx, dCols
    add [xdi], esi
  .endif
  mov xsi, pSaved

  ;Mark the columns PXC_Column..ecx
  mov ebx, ecx
  shr ebx, 5
  not ecx
  and ecx, 31
  mov eax, -1
  shr eax, cl                                           ;Bits of the last DWORD
  mov ecx, PXC_Column
  mov edx, -1
  shl edx, cl                                           ;Bits of the first DWORD
  shr ecx, 5
  mov xdi, [xsi].pBits
  .if ecx == ebx
    and eax, edx
    or [xdi + sizeof(DWORD)*xcx], eax
  .else
    or [xdi + sizeof(DWORD)*xcx], edx
    inc ecx
    .while ecx != ebx
      mov DWORD ptr [xdi + sizeof(DWORD)*xcx], -1
      inc ecx
    .endw
    or [xdi + sizeof(DWORD)*xcx], eax
  .endif
  jmp @@EdgeDone

  ;The edge begins at the left side of the visible area
@@LeftSide:
  mov xbx, [xsi].pBits
  or DWORD ptr [xbx], 1
  mov xbx, [xsi].pSums
  cmp eax, 0
  jg @@LeftCross
  shl edi, 9
  add [xbx], edi
  jmp @@EdgeDone
@@LeftCross:
  mov sdPos2, eax
  sub eax, ecx
  mov dWidth, eax
  neg ecx
  mov eax, ecx
  mul PXC_Height
  div dWidth
  mov dTaken, eax                                       ;Height of the invisible part
  mov edx, edi
  sar edx, 31
  xor eax, edx
  sub eax, edx
  sub edi, eax
  shl eax, 9
  add [xbx], eax
  mov eax, sdPos2
  .if eax <= 256
    mov ecx, dTaken
    sub PXC_Height, ecx
    xor ecx, ecx
    xor edx, edx
    jmp @@Near
  .endif
  dec eax
  shr eax, 8
  mov dLast, eax
  mov PXC_Column, 0
  mov PXC_Part, 256
  mov eax, edx                                          ;Keep the sign
  or eax, 1
  mov edi, eax
  lea eax, [ecx + 256]
  jmp @@ManyFrom
  assume xbx:nothing

  ;Add the changes, convert the sums to 0..255 and draw the row
@@Cover:
  mov xdi, [xsi].pCover
  mov xdx, [xsi].pBits
  mov ecx, dCols                                        ;Mark the end of the row
  mov eax, 1
  shl eax, cl
  shr ecx, 5
  or [xdx + sizeof(DWORD)*xcx], eax
  mov pWord, xdx
  xor eax, eax
  mov ebx, [xdx]
  mov [xdx], eax
  mov PXC_Base, eax
  mov PXC_Sum, eax
  mov PXC_Cur, eax
  mov PXC_Cov, eax
  mov dPiece, eax
  mov pSaved, xsi
  mov xsi, [xsi].pSums
  assume xsi:nothing

@@Touched:
  test ebx, ebx
  jz @@NextWord
@@InWord:
  bsf ecx, ebx
  lea eax, [ebx - 1]
  and ebx, eax
  add ecx, PXC_Base
  mov eax, ecx
  sub eax, PXC_Cur
  jnz @@Run
@@Change:
  cmp ecx, dCols
  jae @@RowEnd
  mov eax, PXC_Sum
  add eax, [xsi + sizeof(DWORD)*xcx]
  mov DWORD ptr [xsi + sizeof(DWORD)*xcx], 0            ;Zero for the next row
  mov PXC_Sum, eax
  .if dFillMode == PXC_FILL_ALTERNATE
    and eax, 2*PXC_POLY_FULL - 1
    mov edx, 2*PXC_POLY_FULL
    sub edx, eax
    cmp eax, PXC_POLY_FULL
    cmova eax, edx
  .else
    cdq
    xor eax, edx
    sub eax, edx
    mov edx, PXC_POLY_FULL
    cmp eax, edx
    cmova eax, edx
  .endif
  mov edx, eax                                          ;Round(255*sum/PXC_POLY_FULL)
  shl eax, 8
  sub eax, edx
  add eax, PXC_POLY_FULL/2
  shr eax, 17
  mov PXC_Cov, eax
  mov [xdi + xcx], al
  inc ecx
  mov PXC_Cur, ecx
  test ebx, ebx
  jnz @@InWord
@@NextWord:
  mov xdx, pWord
  .repeat
    add xdx, sizeof(DWORD)
    add PXC_Base, 32
    mov ebx, [xdx]
  .until ebx != 0
  mov DWORD ptr [xdx], 0
  mov pWord, xdx
  jmp @@InWord

  ;Pixels PXC_Cur..ecx-1 have the same coverage
@@Run:
  mov edx, PXC_Cur
  cmp PXC_Cov, 0
  jne @@Covered
  cmp edx, dPiece
  jne @@Gap
  mov dPiece, ecx                                       ;Nothing to draw before this column
  jmp @@Change
@@Gap:
  cmp ecx, dCols
  jae @@LastPiece
@@Covered:
  cmp eax, PXC_POLY_RUN
  jae @@LongRun
  imul eax, PXC_Cov, 01010101h
  mov [xdi + xdx], eax
  mov [xdi + xdx + 4], eax
  jmp @@Change

@@LongRun:
  mov dTouched, ecx
  imul eax, PXC_Cov, 01010101h
  .if PXC_Cov != 0 && PXC_Cov != 255
    .repeat
      mov [xdi + xdx], eax
      add edx, 4
    .until edx >= ecx
    jmp @@Change
  .endif
  mov ecx, edx
  sub ecx, dPiece
  .if !ZERO?                                            ;Draw the previous pixels, a multiple of 4
    mov [xdi + xdx], eax
    neg ecx
    and ecx, 3
    add edx, ecx
    mov PXC_Cur, edx
    mov ecx, dPiece
    sub edx, ecx
    mov xax, pPixels
    lea xax, [xax + 4*xcx]
    add xcx, xdi
    xchg xax, xcx
    xchg xax, xdx
    invoke pCoverProc, xcx, xdx, eax, pRow
  .endif
  mov ecx, dTouched
  mov dPiece, ecx
  .if PXC_Cov != 0
    mov edx, PXC_Cur
    mov eax, ecx
    sub eax, edx
    mov xcx, pPixels
    lea xcx, [xcx + 4*xdx]
    invoke pSolidProc, xcx, NULL, eax, pRow
    mov ecx, dTouched
  .endif
  jmp @@Change

@@LastPiece:
  mov ecx, edx                                          ;Skip the empty pixels at the right side
@@RowEnd:
  mov edx, ecx
  mov ecx, dPiece
  sub edx, ecx
  .if !ZERO?
    test edx, 3
    jz @@Multiple
    lea eax, [ecx + edx + 3]                            ;Draw a multiple of 4 pixels. The additional
    cmp eax, dCols                                      ;  ones have no coverage, they don't change
    ja @@ToLeft
    lea eax, [ecx + edx]
    mov DWORD ptr [xdi + xax], 0
    add edx, 3
    and edx, -4
    jmp @@Multiple
@@ToLeft:
    cmp ecx, 4
    jb @@Multiple
    mov DWORD ptr [xdi + xcx - 4], 0
    mov eax, edx
    neg eax
    and eax, 3
    sub ecx, eax
    add edx, eax
@@Multiple:
    mov xax, pPixels
    lea xax, [xax + 4*xcx]
    add xcx, xdi
    xchg xax, xcx
    xchg xax, xdx
    invoke pCoverProc, xcx, xdx, eax, pRow
  .endif
  mov ecx, dCols                                        ;Changes behind the last column
  xor eax, eax
  mov [xsi + sizeof(DWORD)*xcx], eax
  mov [xsi + sizeof(DWORD)*xcx + sizeof(DWORD)], eax
  mov xdx, pWord
  mov [xdx + sizeof(DWORD)], eax
  mov xsi, pSaved
  assume xsi:ptr PXC_POLY

@@RowDone:
  mov xax, xStride
  add pPixels, xax
  add sdTop, 256
  inc dRowIndex
  mov eax, dRowIndex
  cmp eax, dRows
  jb @@NextRow
  assume xsi:nothing
  ret
Pxc_PolyDraw endp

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


%include &ObjPath&PixelCanvas_Shapes.inc


; ==================================================================================================
;    Objects
; ==================================================================================================

%include &ObjPath&PixelCanvas_SCL.inc
%include &ObjPath&PixelCanvas_SSE2.inc
if PIXELMAP_AVX2 or (TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2)
  %include &ObjPath&PixelCanvas_AVX2.inc
endif

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  @CatStr(%??ObjPfx, <PixelCanvas>) textequ @CatStr(%??ObjPfx, <PixelCanvas_AVX2>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <PixelCanvas>) textequ @CatStr(%??ObjPfx, <PixelCanvas_SSE2>)
else
  @CatStr(%??ObjPfx, <PixelCanvas>) textequ @CatStr(%??ObjPfx, <PixelCanvas_SCL>)
endif
