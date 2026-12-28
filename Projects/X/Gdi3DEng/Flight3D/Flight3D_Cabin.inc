; ==================================================================================================
; Title:      Flight3D_Cabin.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    The cockpit around the pilot.
; Notes:      - The eye of the pilot does not move, only the head turns. So the cockpit consists of 6
;               pictures, the sides of a cube around the eye. Res\Flight3D_Cockpit.c calculates them
;               with the real way of the light.
;             - The pictures are drawn over the finished landscape. The threads of FlightLight do it,
;               see CabinRows. The coverage of the pictures makes the borders of the windows smooth.
;             - The light of the sun is calculated for 36 directions. Prepare mixes the 4 pictures
;               around the real direction.
;             - DrawCover hides the landscape behind the cockpit, so that no time is needed for it.
;             - System of the plane: x = right, y = up, z = ahead. The eye is the point 0.
; ==================================================================================================


FlightCabinID       equ   900050                        ;Used only in this application

CABIN_FACES         equ   6                             ;Ahead, right, behind, left, up, down
CABIN_BLOCK         equ   16                            ;Size of a block in the table of the windows [texel]
CABIN_COVER         equ   64                            ;Size of a block in the shape of DrawCover
CABIN_VERTS         equ   4096                          ;Limit of D3RasterCamera
CABIN_DIRS          equ   12                            ;Directions of the sun
CABIN_HIGHS         equ   3                             ;Heights of the sun: 10, 40, 70 degrees
CABIN_PART_X        equ   512                           ;Size of one part of CockpitS.jpg, see PLACE in Flight3D_Cockpit.c
CABIN_PART_Y        equ   832
CABIN_SUN_X         equ   CABIN_PART_X*CABIN_DIRS
CABIN_SUN_Y         equ   CABIN_PART_Y*CABIN_HIGHS
CABIN_PART          equ   CABIN_PART_X*CABIN_PART_Y     ;BYTEs

CABINFACE struc
  pTex          POINTER   2 dup(?)                      ;Texels 0AARRGGBBh, colors multiplied by the coverage: full size, half size
  pBlocks       POINTER   ?                             ;BYTE per block of texels, 0 = window
  dSize         DWORD     ?                             ;Texels
  dSunPlace     DWORD     ?                             ;In the picture of the sun light
  dSunSize      DWORD     ?
  dLevel        DWORD     ?                             ;Used size: 0 = full, 1 = half
  ;Distance ahead of the side, distances to the right and down in it, for the pixel 0, 0
  r4W           REAL4     ?
  r4U           REAL4     ?
  r4V           REAL4     ?
  r4WX          REAL4     ?                             ;Change per column
  r4UX          REAL4     ?
  r4VX          REAL4     ?
  r4WY          REAL4     ?                             ;Change per row
  r4UY          REAL4     ?
  r4VY          REAL4     ?
CABINFACE ends

CABINSIDE struc                                         ;Fixed data of a side
  pPicture      POINTER   ?                             ;Names of the resources
  pMask         POINTER   ?
  dSize         DWORD     ?
  dSunX         DWORD     ?                             ;Place in a part of the sun light
  dSunY         DWORD     ?
  dSunSize      DWORD     ?
  dAxisW        DWORD     ?                             ;Axis of the plane: 0 = x, 4 = y, 8 = z
  r4SignW       REAL4     ?
  dAxisU        DWORD     ?
  r4SignU       REAL4     ?
  dAxisV        DWORD     ?
  r4SignV       REAL4     ?
CABINSIDE ends

CABINCTX struc                                          ;Work memory of a thread, 16 byte aligned
  r4X           REAL4     4 dup(?)                      ;Columns of the 4 pixels
  r4First       REAL4     4 dup(?)                      ;First and last column of the side in this row
  r4Last        REAL4     4 dup(?)
  r4W           REAL4     4 dup(?)                      ;Values at column 0
  r4U           REAL4     4 dup(?)
  r4V           REAL4     4 dup(?)
  r4WX          REAL4     4 dup(?)                      ;Change per column
  r4UX          REAL4     4 dup(?)
  r4VX          REAL4     4 dup(?)
  r4One         REAL4     4 dup(?)
  r4Four        REAL4     4 dup(?)
  r4Zero        REAL4     4 dup(?)
  r4Scale       REAL4     4 dup(?)                      ;From -1..1 to texels*128
  r4Mid         REAL4     4 dup(?)
  r4Max         REAL4     4 dup(?)
  r4SunScale    REAL4     4 dup(?)
  r4SunMid      REAL4     4 dup(?)
  r4SunMax      REAL4     4 dup(?)
  r4SU          REAL4     4 dup(?)
  r4SV          REAL4     4 dup(?)
  dMask7F       DWORD     4 dup(?)
  d128          DWORD     4 dup(?)
  w256          WORD      8 dup(?)
  w160          WORD      8 dup(?)                      ;Brightness from which the light of the sun counts half
  wColor        WORD      8 dup(?)                      ;0FFFFh for the colors, 0 for the coverage
  xShift        QWORD     2 dup(?)                      ;Bits from a texel to its block
  wBlockStep    WORD      8 dup(?)                      ;1, blocks per row
  wTexStep      WORD      8 dup(?)                      ;1, texels per row
  wSunStep      WORD      8 dup(?)
  dFX           DWORD     4 dup(?)                      ;Place between two texels, 0..127
  dFY           DWORD     4 dup(?)
  dPlace        DWORD     4 dup(?)                      ;Offset of the texels
  dSunAt        DWORD     4 dup(?)
  dGain         DWORD     4 dup(?)                      ;Light of the sun
  wPix          WORD      16 dup(?)                     ;4 pixels
  pBlocks       POINTER   ?
  pSun          POINTER   ?
  xPitch        XWORD     ?
  dGroups       DWORD     ?
CABINCTX ends

Object FlightCabin, FlightCabinID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(FlightLight)
  VirtualMethod   DrawCover,        $ObjPtr(D3RasterCamera), POINTER, POINTER
  RedefineMethod  Init,             POINTER
  StaticMethod    LoadFace,         DWORD
  StaticMethod    LoadSun
  StaticMethod    MakeCover,        DWORD
  VirtualMethod   Prepare,          $ObjPtr(D3RasterCamera), POINTER
  StaticMethod    PrepareSun,       POINTER

  DefineVariable  bReady,           DWORD,        FALSE
  DefineVariable  pPixels,          POINTER,      NULL    ;Picture
  DefineVariable  dSizeX,           DWORD,        0
  DefineVariable  dSizeY,           DWORD,        0
  DefineVariable  dRowPixels,       DWORD,        0
  DefineVariable  pSunParts,        POINTER,      NULL    ;Light of the sun, CABIN_PART BYTEs per direction
  DefineVariable  pSun,             POINTER,      NULL    ;Light of the sun for the present direction
  DefineVariable  dSunFrom,         DWORD,        4 dup(0) ;Used parts, offsets
  DefineVariable  dSunPart,         DWORD,        4 dup(0FFFFFFFFh) ;Their weights, 0..256
  DefineVariable  pVerts,           POINTER,      NULL    ;Shape of DrawCover: D3Vector
  DefineVariable  pIndices,         POINTER,      NULL    ;WORDs
  DefineVariable  pCorners,         POINTER,      NULL    ;Work memory, D3TEXVERTEX
  DefineVariable  dVerts,           DWORD,        0
  DefineVariable  Faces,            CABINFACE,    CABIN_FACES dup({})
ObjectEnd

.const
CStr szCabin0,  "PIC_COCKPIT0"
CStr szCabin1,  "PIC_COCKPIT1"
CStr szCabin2,  "PIC_COCKPIT2"
CStr szCabin3,  "PIC_COCKPIT3"
CStr szCabin4,  "PIC_COCKPIT4"
CStr szCabin5,  "PIC_COCKPIT5"
CStr szMask0,   "PIC_COCKPITA0"
CStr szMask1,   "PIC_COCKPITA1"
CStr szMask2,   "PIC_COCKPITA2"
CStr szMask3,   "PIC_COCKPITA3"
CStr szMask4,   "PIC_COCKPITA4"
CStr szMask5,   "PIC_COCKPITA5"
CStr szSunPic,  "PIC_COCKPITS"
align @WordSize
CabinSides      CABINSIDE {offset szCabin0, offset szMask0, 2048, 0, 0, 512, 8, 1.0, 0, 1.0, 4, -1.0}
                CABINSIDE {offset szCabin1, offset szMask1, 1536, 0, 512, 192, 0, 1.0, 8, -1.0, 4, -1.0}
                CABINSIDE {offset szCabin2, offset szMask2, 1024, 384, 512, 128, 8, -1.0, 0, -1.0, 4, -1.0}
                CABINSIDE {offset szCabin3, offset szMask3, 1536, 192, 512, 192, 0, -1.0, 8, 1.0, 4, -1.0}
                CABINSIDE {offset szCabin4, offset szMask4, 1024, 0, 704, 128, 4, 1.0, 0, 1.0, 8, 1.0}
                CABINSIDE {offset szCabin5, offset szMask5, 1024, 128, 704, 128, 4, -1.0, 0, 1.0, 8, -1.0}
r4CbColumn      REAL4     32000.0                       ;More than any column

.code
; --------------------------------------------------------------------------------------------------
; Macro:      FaceAt
; Purpose:    Get the address of a side.
; Arguments:  Arg1: Register, result.
;             Arg2: Number of the side.
; Note:       xsi -> FlightCabin. Changes eax.

FaceAt macro Reg:req, Number:req
  imul eax, Number, sizeof CABINFACE
  lea Reg, [xsi].$Obj(FlightCabin).Faces
  add Reg, xax
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SideAt
; Purpose:    Get the address of the fixed data of a side.
; Arguments:  Arg1: Register, result.
;             Arg2: Number of the side.
; Note:       Changes eax.

SideAt macro Reg:req, Number:req
  imul eax, Number, sizeof CABINSIDE
  lea Reg, CabinSides
  add Reg, xax
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SideLimit
; Purpose:    Limit the columns to the part where a + b*column >= 0.
; Arguments:  Arg1: Distance ahead, value and change.
;             Arg3: Other distance, value and change.
;             Arg5: addss or subss.
; Note:       xmm6 = first column, xmm7 = last column. Changes xmm0, xmm1 and eax.
;             Two neighbors use the same border: one of them ends before it, the other one begins there.

SideLimit macro Ahead:req, AheadX:req, Other:req, OtherX:req, Op:req
  local @@Up, @@Flat, @@End, @@Whole
  movss xmm0, Ahead
  Op xmm0, Other
  movss xmm1, AheadX
  Op xmm1, OtherX
  xorps xmm2, xmm2
  comiss xmm1, xmm2
  je @@Flat
  xorps xmm0, OWORD ptr Mt16Sign
  divss xmm0, xmm1                                      ;;Border
  maxss xmm0, r4MtMinusOne
  minss xmm0, r4CbColumn
  comiss xmm1, xmm2
  movss xmm1, xmm0
  addss xmm1, r4MtOne
  cvttss2si eax, xmm1
  lea eax, [xax - 1]                                    ;;Largest integer that is not above the border
  cvtsi2ss xmm1, eax
  ja @@Up                                               ;;The flags are still those of the comparison
  minss xmm7, xmm1
  jmp @@End
@@Up:
  comiss xmm1, xmm0
  jae @@Whole
  addss xmm1, r4MtOne
@@Whole:
  maxss xmm6, xmm1
  jmp @@End
@@Flat:
  comiss xmm0, xmm2
  jae @@End
  movss xmm7, r4MtMinusOne                              ;;Nothing of the side is in this row
@@End:
endm

; --------------------------------------------------------------------------------------------------
; Macro:      CabinPixel
; Purpose:    Read one texel between its neighbors and add the light of the sun.
; Arguments:  Arg1: Number of the pixel in the group, 0..3.
; Note:       xsi -> texels, xcx = bytes per row, xmm7 = 0. Changes eax and xmm0-xmm3.

CabinPixel macro Index:req
  mov eax, [xbx].CABINCTX.dPlace[4*Index]
  movq xmm0, QWORD ptr [xsi + xax]
  add xax, xcx
  movq xmm1, QWORD ptr [xsi + xax]
  punpcklbw xmm0, xmm7
  punpcklbw xmm1, xmm7
  psubw xmm1, xmm0
  movd xmm2, [xbx].CABINCTX.dFY[4*Index]
  pshuflw xmm2, xmm2, 0
  punpcklqdq xmm2, xmm2
  pmullw xmm1, xmm2
  psraw xmm1, 7
  paddw xmm0, xmm1                                      ;;Left and right texel
  pshufd xmm1, xmm0, 11101110b
  psubw xmm1, xmm0
  movd xmm2, [xbx].CABINCTX.dFX[4*Index]
  pshuflw xmm2, xmm2, 0
  pmullw xmm1, xmm2
  psraw xmm1, 7
  paddw xmm0, xmm1
  movd xmm2, [xbx].CABINCTX.dGain[4*Index]
  pshuflw xmm2, xmm2, 0
  movdqa xmm3, xmm0
  psllw xmm3, 8
  pmulhuw xmm3, xmm2
  pand xmm3, OWORD ptr [xbx].CABINCTX.wColor            ;;Not the coverage
  movdqa xmm1, xmm0                                     ;;Bright colors get less light: no white areas
  paddw xmm1, xmm3
  psubusw xmm1, OWORD ptr [xbx].CABINCTX.w160
  psrlw xmm1, 1
  psubusw xmm3, xmm1
  paddw xmm0, xmm3
  movq QWORD ptr [xbx].CABINCTX.wPix[8*Index], xmm0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      CabinMix
; Purpose:    Mix 2 pixels of the cockpit with the picture.
; Arguments:  Arg1: Result, xmm register.
;             Arg2: First pixel, 0 or 2.
;             Arg3: punpcklbw or punpckhbw.
; Note:       xmm7 = 0. Changes xmm1-xmm3.

CabinMix macro Reg:req, First:req, Unpack:req
  movdqa Reg, OWORD ptr [xbx].CABINCTX.wPix[8*First]
  pshuflw xmm1, Reg, 11111111b                          ;;Coverage
  pshufhw xmm1, xmm1, 11111111b
  movdqa xmm2, xmm1
  psrlw xmm2, 7
  paddw xmm1, xmm2                                      ;;0..256
  movdqa xmm2, OWORD ptr [xbx].CABINCTX.w256
  psubw xmm2, xmm1
  movdqa xmm3, OWORD ptr [xdi]
  Unpack xmm3, xmm7
  pmullw xmm3, xmm2
  psrlw xmm3, 8
  paddw Reg, xmm3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SplatTo
; Purpose:    Store the same REAL4 4 times.
; Arguments:  Arg1: Name in CABINCTX.
;             Arg2: Source.
; Note:       Changes xmm0.

SplatTo macro Name:req, Source:req
  movss xmm0, Source
  shufps xmm0, xmm0, 0
  movaps OWORD ptr [xbx].CABINCTX.Name, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  CabinSpan
; Purpose:    Draw a side of the cockpit in one row of the picture.
; Arguments:  Arg1: -> CABINCTX.
;             Arg2: -> First group of 4 pixels, 16 byte aligned.
;             Arg3: -> Texels.
; Return:     Nothing.
; Note:       Changes all xmm.

CabinSpan proc uses xbx xdi xsi, pCtx:POINTER, pFirst:POINTER, pTexels:POINTER
  mov xbx, pCtx
  mov xdi, pFirst
  mov xsi, pTexels
  align 16
@@Next:
  movaps xmm0, OWORD ptr [xbx].CABINCTX.r4X
  movaps xmm1, OWORD ptr [xbx].CABINCTX.r4WX
  mulps xmm1, xmm0
  addps xmm1, OWORD ptr [xbx].CABINCTX.r4W
  movaps xmm2, OWORD ptr [xbx].CABINCTX.r4UX
  mulps xmm2, xmm0
  addps xmm2, OWORD ptr [xbx].CABINCTX.r4U
  movaps xmm3, OWORD ptr [xbx].CABINCTX.r4VX
  mulps xmm3, xmm0
  addps xmm3, OWORD ptr [xbx].CABINCTX.r4V
  movaps xmm4, OWORD ptr [xbx].CABINCTX.r4One
  divps xmm4, xmm1
  mulps xmm2, xmm4                                      ;-1..1
  mulps xmm3, xmm4
  movaps OWORD ptr [xbx].CABINCTX.r4SU, xmm2
  movaps OWORD ptr [xbx].CABINCTX.r4SV, xmm3
  for Reg, <xmm2, xmm3>
    mulps Reg, OWORD ptr [xbx].CABINCTX.r4Scale
    addps Reg, OWORD ptr [xbx].CABINCTX.r4Mid
    maxps Reg, OWORD ptr [xbx].CABINCTX.r4Zero          ;;0 for pixels that do not belong to the side too
    minps Reg, OWORD ptr [xbx].CABINCTX.r4Max
    cvtps2dq Reg, Reg
  endm
  movdqa xmm4, xmm2
  pand xmm4, OWORD ptr [xbx].CABINCTX.dMask7F
  movdqa OWORD ptr [xbx].CABINCTX.dFX, xmm4
  movdqa xmm4, xmm3
  pand xmm4, OWORD ptr [xbx].CABINCTX.dMask7F
  movdqa OWORD ptr [xbx].CABINCTX.dFY, xmm4
  psrld xmm2, 7
  psrld xmm3, 7
  pslld xmm3, 16
  por xmm3, xmm2                                        ;Column and row as WORDs
  movdqa xmm5, xmm3
  psrlw xmm5, OWORD ptr [xbx].CABINCTX.xShift
  pmaddwd xmm5, OWORD ptr [xbx].CABINCTX.wBlockStep
  movd eax, xmm5
  pshufd xmm5, xmm5, 11111111b
  movd ecx, xmm5
  mov xdx, [xbx].CABINCTX.pBlocks
  movzx eax, BYTE ptr [xdx + xax]
  or al, [xdx + xcx]
  je @@Skip                                             ;Window
  pmaddwd xmm3, OWORD ptr [xbx].CABINCTX.wTexStep
  pslld xmm3, 2                                         ;4 = bytes of a texel
  movdqa OWORD ptr [xbx].CABINCTX.dPlace, xmm3

  ;Light of the sun
  movaps xmm5, OWORD ptr [xbx].CABINCTX.r4SU
  movaps xmm6, OWORD ptr [xbx].CABINCTX.r4SV
  for Reg, <xmm5, xmm6>
    mulps Reg, OWORD ptr [xbx].CABINCTX.r4SunScale
    addps Reg, OWORD ptr [xbx].CABINCTX.r4SunMid
    maxps Reg, OWORD ptr [xbx].CABINCTX.r4Zero
    minps Reg, OWORD ptr [xbx].CABINCTX.r4SunMax
    cvtps2dq Reg, Reg
  endm
  movdqa xmm2, xmm5
  psrld xmm2, 7
  movdqa xmm3, xmm6
  psrld xmm3, 7
  pslld xmm3, 16
  por xmm3, xmm2
  pmaddwd xmm3, OWORD ptr [xbx].CABINCTX.wSunStep
  movdqa OWORD ptr [xbx].CABINCTX.dSunAt, xmm3
  mov xdx, [xbx].CABINCTX.pSun
  pxor xmm7, xmm7
  for Index, <0, 1, 2, 3>
    mov eax, [xbx].CABINCTX.dSunAt[4*Index]
    pinsrw xmm0, WORD ptr [xdx + xax], Index
    pinsrw xmm1, WORD ptr [xdx + xax + CABIN_PART_X], Index
  endm
  punpcklbw xmm0, xmm7
  punpcklbw xmm1, xmm7
  for Reg, <xmm5, xmm6>                                 ;;Weights 128 - part, part
    pand Reg, OWORD ptr [xbx].CABINCTX.dMask7F
    movdqa xmm2, OWORD ptr [xbx].CABINCTX.d128
    psubd xmm2, Reg
    pslld Reg, 16
    por Reg, xmm2
  endm
  pmaddwd xmm0, xmm5
  pmaddwd xmm1, xmm5
  pslld xmm1, 16
  por xmm0, xmm1
  pmaddwd xmm0, xmm6
  psrld xmm0, 13                                        ;128*128 = 2^14, but 128 = as bright as the light of the sky
  movdqa OWORD ptr [xbx].CABINCTX.dGain, xmm0

  mov xcx, [xbx].CABINCTX.xPitch
  CabinPixel 0
  CabinPixel 1
  CabinPixel 2
  CabinPixel 3
  CabinMix xmm0, 0, punpcklbw
  CabinMix xmm4, 2, punpckhbw
  packuswb xmm0, xmm4
  movaps xmm1, OWORD ptr [xbx].CABINCTX.r4First         ;Only the pixels of this side
  cmpleps xmm1, OWORD ptr [xbx].CABINCTX.r4X
  movaps xmm2, OWORD ptr [xbx].CABINCTX.r4X
  cmpleps xmm2, OWORD ptr [xbx].CABINCTX.r4Last
  andps xmm1, xmm2
  andps xmm0, xmm1
  andnps xmm1, OWORD ptr [xdi]
  orps xmm0, xmm1
  movaps OWORD ptr [xdi], xmm0
@@Skip:
  movaps xmm0, OWORD ptr [xbx].CABINCTX.r4X
  addps xmm0, OWORD ptr [xbx].CABINCTX.r4Four
  movaps OWORD ptr [xbx].CABINCTX.r4X, xmm0
  add xdi, 16
  dec [xbx].CABINCTX.dGroups
  jne @@Next
  ret
CabinSpan endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CabinRows
; Purpose:    Draw the cockpit in some rows of the picture. The threads of FlightLight call it.
; Arguments:  Arg1: -> FlightCabin.
;             Arg2: First row.
;             Arg3: First row below.
; Return:     Nothing.
; Note:       Changes all xmm.

CabinRows proc uses xbx xdi xsi, pCabin:POINTER, sdFrom:SDWORD, sdTo:SDWORD
  local bWork[sizeof(CABINCTX) + 16]:BYTE, dFace:DWORD, r4Row:REAL4, r4W:REAL4, r4U:REAL4, r4V:REAL4, pRow:POINTER, pTexels:POINTER

  lea xbx, bWork
  add xbx, 15
  and xbx, -16
  SplatTo r4One, r4MtOne
  SplatTo r4Four, $CReal4(4.0)
  xorps xmm0, xmm0
  movaps OWORD ptr [xbx].CABINCTX.r4Zero, xmm0
  xor ecx, ecx
  .while ecx < 4
    mov [xbx + 4*xcx].CABINCTX.dMask7F, 127             ;7 bits between two texels
    mov [xbx + 4*xcx].CABINCTX.d128, 128
    mov DWORD ptr [xbx + 4*xcx].CABINCTX.w256, 01000100h
    mov DWORD ptr [xbx + 4*xcx].CABINCTX.w160, 00A000A0h
    inc ecx
  .endw
  mov DWORD ptr [xbx].CABINCTX.wColor[0], 0FFFFFFFFh
  mov DWORD ptr [xbx].CABINCTX.wColor[4], 0000FFFFh
  mov DWORD ptr [xbx].CABINCTX.wColor[8], 0
  mov DWORD ptr [xbx].CABINCTX.wColor[12], 0

  mov dFace, 0
  .while dFace < CABIN_FACES
    mov xsi, pCabin
    FaceAt xdi, dFace
    ;Values of the side
    mov ecx, [xdi].CABINFACE.dLevel
    mov eax, 4                                          ;CABIN_BLOCK = 2^4
    sub eax, ecx
    mov DWORD ptr [xbx].CABINCTX.xShift[0], eax
    mov DWORD ptr [xbx].CABINCTX.xShift[4], 0
    mov DWORD ptr [xbx].CABINCTX.xShift[8], 0
    mov DWORD ptr [xbx].CABINCTX.xShift[12], 0
    mov eax, [xdi].CABINFACE.dSize
    shr eax, 4
    shl eax, 16
    or eax, 1
    movd xmm0, eax
    pshufd xmm0, xmm0, 0
    movdqa OWORD ptr [xbx].CABINCTX.wBlockStep, xmm0
    mov eax, [xdi].CABINFACE.dSize
    shr eax, cl
    mov edx, eax
    shl edx, 16
    or edx, 1
    movd xmm0, edx
    pshufd xmm0, xmm0, 0
    movdqa OWORD ptr [xbx].CABINCTX.wTexStep, xmm0
    lea edx, [4*xax]                                    ;4 = bytes of a texel
    mov [xbx].CABINCTX.xPitch, xdx
    shl eax, 6                                          ;Texels*128/2
    cvtsi2ss xmm1, eax
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].CABINCTX.r4Scale, xmm0
    subss xmm1, $CReal4(64.0)                           ;Half a texel
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].CABINCTX.r4Mid, xmm0
    lea eax, [2*xax - 129]                              ;Before the last texel
    cvtsi2ss xmm0, eax
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].CABINCTX.r4Max, xmm0
    mov eax, [xdi].CABINFACE.dSunSize
    shl eax, 6
    cvtsi2ss xmm1, eax
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].CABINCTX.r4SunScale, xmm0
    subss xmm1, $CReal4(64.0)
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].CABINCTX.r4SunMid, xmm0
    lea eax, [2*xax - 129]
    cvtsi2ss xmm0, eax
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].CABINCTX.r4SunMax, xmm0
    mov eax, CABIN_PART_X*65536 + 1
    movd xmm0, eax
    pshufd xmm0, xmm0, 0
    movdqa OWORD ptr [xbx].CABINCTX.wSunStep, xmm0
    m2m [xbx].CABINCTX.pBlocks, [xdi].CABINFACE.pBlocks, xax
    mov eax, [xdi].CABINFACE.dSunPlace
    add xax, [xsi].$Obj(FlightCabin).pSun
    mov [xbx].CABINCTX.pSun, xax
    SplatTo r4WX, [xdi].CABINFACE.r4WX
    SplatTo r4UX, [xdi].CABINFACE.r4UX
    SplatTo r4VX, [xdi].CABINFACE.r4VX

    mov esi, sdFrom
    .while SDWORD ptr esi < sdTo
      cvtsi2ss xmm3, esi
      for Item, <W, U, V>
        movss xmm0, [xdi].CABINFACE.r4&Item&Y
        mulss xmm0, xmm3
        addss xmm0, [xdi].CABINFACE.r4&Item
        movss r4&Item, xmm0
      endm
      ;First and last column
      mov xcx, pCabin
      mov eax, [xcx].$Obj(FlightCabin).dSizeX
      dec eax
      cvtsi2ss xmm7, eax
      xorps xmm6, xmm6
      SideLimit r4W, [xdi].CABINFACE.r4WX, r4U, [xdi].CABINFACE.r4UX, subss
      SideLimit r4W, [xdi].CABINFACE.r4WX, r4U, [xdi].CABINFACE.r4UX, addss
      SideLimit r4W, [xdi].CABINFACE.r4WX, r4V, [xdi].CABINFACE.r4VX, subss
      SideLimit r4W, [xdi].CABINFACE.r4WX, r4V, [xdi].CABINFACE.r4VX, addss
      comiss xmm7, xmm6
      .if !CARRY?
        SplatTo r4W, r4W
        SplatTo r4U, r4U
        SplatTo r4V, r4V
        cvttss2si eax, xmm6
        cvttss2si ecx, xmm7
        shufps xmm6, xmm6, 0
        movaps OWORD ptr [xbx].CABINCTX.r4First, xmm6
        shufps xmm7, xmm7, 0
        movaps OWORD ptr [xbx].CABINCTX.r4Last, xmm7
        and eax, -4
        sub ecx, eax
        shr ecx, 2
        inc ecx
        mov [xbx].CABINCTX.dGroups, ecx
        cvtsi2ss xmm0, eax
        movss [xbx].CABINCTX.r4X[0], xmm0
        for Index, <4, 8, 12>
          addss xmm0, r4MtOne
          movss [xbx].CABINCTX.r4X[Index], xmm0
        endm
        mov xcx, pCabin
        mov edx, [xcx].$Obj(FlightCabin).dRowPixels
        imul edx, esi
        add edx, eax
        shl xdx, 2                                      ;4 = bytes of a pixel
        add xdx, [xcx].$Obj(FlightCabin).pPixels
        mov pRow, xdx
        mov eax, [xdi].CABINFACE.dLevel
        m2m pTexels, [xdi + sizeof(POINTER)*xax].CABINFACE.pTex, xcx
        invoke CabinSpan, xbx, pRow, pTexels
      .endif
      inc esi
    .endw
    inc dFace
  .endw
  ret
CabinRows endp

; ==================================================================================================
;    FlightCabin implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method FlightCabin.Done, uses xbx xdi xsi
  SetObject xsi
  lea xdi, [xsi].Faces
  mov ebx, CABIN_FACES
  .repeat
    for Item, <pTex[0], pTex[sizeof(POINTER)], pBlocks>
      .if [xdi].CABINFACE.Item != NULL
        invoke VirtualFree, [xdi].CABINFACE.Item, 0, MEM_RELEASE
        m2z [xdi].CABINFACE.Item
      .endif
    endm
    add xdi, sizeof CABINFACE
    dec ebx
  .until ZERO?
  for Item, <pSunParts, pSun, pVerts, pIndices, pCorners>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.Draw
; Purpose:    Draw the cockpit over the picture. Prepare must be called before.
; Arguments:  Arg1: -> FlightLight, its threads do the work.
; Return:     Nothing.

Method FlightCabin.Draw, uses xdi xsi, pWorker:$ObjPtr(FlightLight)
  SetObject xsi
  .if [xsi].bReady != FALSE && [xsi].pPixels != NULL
    invoke GdiFlush
    mov xdi, pWorker
    mov [xdi].$Obj(FlightLight).pCabin, xsi
    m2m [xdi].$Obj(FlightLight).dBandRows, [xsi].dSizeY, eax
    OCall xdi::FlightLight.RunStage, STAGE_CABIN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.DrawCover
; Purpose:    Draw simple black shapes behind the closed parts of the cockpit. The landscape needs no
;             time there. The place of the camera must be 0.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> MODELPOSE, only the axes are used.
;             Arg3: -> D3TEXTURE, any.
; Return:     Nothing.

Method FlightCabin.DrawCover, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pPose:POINTER, pTexture:POINTER
  local dLeft:DWORD, dTris:DWORD

  SetObject xsi
  .if [xsi].dVerts == 0
    ExitMethod
  .endif
  mov xbx, [xsi].pVerts
  mov xdi, [xsi].pCorners
  mov xdx, pPose
  m2m dLeft, [xsi].dVerts, eax
  .repeat
    for Axis_, <r4X, r4Y, r4Z>
      movss xmm0, [xdx].MODELPOSE.AxisX.Axis_
      mulss xmm0, [xbx].D3Vector.r4X
      movss xmm1, [xdx].MODELPOSE.AxisY.Axis_
      mulss xmm1, [xbx].D3Vector.r4Y
      addss xmm0, xmm1
      movss xmm1, [xdx].MODELPOSE.AxisZ.Axis_
      mulss xmm1, [xbx].D3Vector.r4Z
      addss xmm0, xmm1
      movss [xdi].D3TEXVERTEX.Axis_, xmm0
    endm
    SetMaterial xdi, $CReal4(0.0)                       ;MAT_NONE. Colors and place in the texture are 0
    add xbx, sizeof D3Vector
    add xdi, sizeof D3TEXVERTEX
    dec dLeft
  .until ZERO?
  mov eax, [xsi].dVerts
  shr eax, 1                                            ;4 corners, 2 triangles
  mov dTris, eax
  mov xdi, pCam
  OCall xdi::D3RasterCamera.DrawMesh, [xsi].pCorners, [xsi].dVerts, [xsi].pIndices, dTris, pTexture
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. bReady = FALSE if it failed.

Method FlightCabin.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].bReady, FALSE
  invoke VirtualAlloc, NULL, CABIN_VERTS*sizeof(D3Vector), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pVerts, xax
  invoke VirtualAlloc, NULL, CABIN_VERTS*sizeof(D3TEXVERTEX), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;Filled with 0
  mov [xsi].pCorners, xax
  invoke VirtualAlloc, NULL, CABIN_VERTS*3, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;6 WORDs per 4 corners
  mov [xsi].pIndices, xax
  invoke VirtualAlloc, NULL, CABIN_PART, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pSun, xax
  .if xax == NULL || [xsi].pVerts == NULL || [xsi].pCorners == NULL || [xsi].pIndices == NULL
    ExitMethod
  .endif

  ;Corners of the squares: 0 1 2, 0 2 3
  mov xdi, [xsi].pIndices
  xor eax, eax
  .while eax < CABIN_VERTS
    mov [xdi], ax
    lea ecx, [xax + 1]
    mov [xdi + 2], cx
    inc ecx
    mov [xdi + 4], cx
    mov [xdi + 6], ax
    mov [xdi + 8], cx
    inc ecx
    mov [xdi + 10], cx
    add xdi, 12
    add eax, 4
  .endw

  xor ebx, ebx
  .while ebx < CABIN_FACES
    OCall xsi.LoadFace, ebx
    .if eax == FALSE
      ExitMethod
    .endif
    OCall xsi.MakeCover, ebx
    inc ebx
  .endw
  OCall xsi.LoadSun
  mov [xsi].bReady, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.LoadFace
; Purpose:    Load the picture of a side.
; Arguments:  Arg1: Number of the side.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FlightCabin.LoadFace, uses xbx xdi xsi, dFace:DWORD
  local pFace:POINTER, pSide:POINTER, pMask:POINTER, dSize:DWORD, dBlocks:DWORD, dCount:DWORD, dColumn:DWORD, dLine:DWORD, dRowBytes:DWORD

  SetObject xsi
  FaceAt xdi, dFace
  mov pFace, xdi
  SideAt xbx, dFace
  mov pSide, xbx
  m2m dSize, [xbx].CABINSIDE.dSize, eax
  mov [xdi].CABINFACE.dSize, eax
  m2m [xdi].CABINFACE.dSunSize, [xbx].CABINSIDE.dSunSize, eax
  mov eax, [xbx].CABINSIDE.dSunY
  imul eax, eax, CABIN_PART_X
  add eax, [xbx].CABINSIDE.dSunX
  mov [xdi].CABINFACE.dSunPlace, eax
  invoke LoadPixels, [xbx].CABINSIDE.pPicture, dSize, dSize
  mov [xdi].CABINFACE.pTex[0], xax
  .if xax == NULL
    ExitMethod                                          ;eax = FALSE
  .endif
  mov eax, dSize
  shr eax, 4                                            ;CABIN_BLOCK = 2^4
  mov dBlocks, eax
  imul eax, eax
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov xdi, pFace
  mov [xdi].CABINFACE.pBlocks, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov eax, dSize
  imul eax, eax                                         ;A quarter of the texels, 4 bytes each
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov xdi, pFace
  mov [xdi].CABINFACE.pTex[sizeof(POINTER)], xax
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, pSide
  invoke LoadPixels, [xbx].CABINSIDE.pMask, dSize, dSize
  mov pMask, xax
  .if xax == NULL
    ExitMethod
  .endif

  ;Colors multiplied by the coverage
  mov xdi, pFace
  mov xdi, [xdi].CABINFACE.pTex[0]
  mov xsi, pMask
  mov eax, dSize
  imul eax, eax
  mov dCount, eax
  pxor xmm7, xmm7
  .repeat
    movzx ecx, BYTE ptr [xsi]
    .if ecx == 0
      mov DWORD ptr [xdi], 0
    .elseif ecx == 255
      or DWORD ptr [xdi], 0FF000000h
    .else
      movd xmm0, DWORD ptr [xdi]
      punpcklbw xmm0, xmm7
      mov eax, ecx
      shr eax, 7
      add eax, ecx                                      ;1..256
      movd xmm1, eax
      pshuflw xmm1, xmm1, 0
      pmullw xmm0, xmm1
      psrlw xmm0, 8
      packuswb xmm0, xmm0
      movd eax, xmm0
      and eax, 00FFFFFFh
      shl ecx, 24
      or eax, ecx
      mov [xdi], eax
    .endif
    add xsi, 4
    add xdi, 4
    dec dCount
  .until ZERO?
  invoke VirtualFree, pMask, 0, MEM_RELEASE

  ;Half size
  mov xdx, pFace
  mov xsi, [xdx].CABINFACE.pTex[0]
  mov xdi, [xdx].CABINFACE.pTex[sizeof(POINTER)]
  pxor xmm7, xmm7
  mov ecx, dSize
  shl ecx, 2                                            ;4 = bytes of a texel
  mov dRowBytes, ecx
  mov eax, dSize
  shr eax, 1
  mov dLine, eax
  mov eax, 00020002h
  movd xmm6, eax
  pshufd xmm6, xmm6, 0
  .repeat
    mov eax, dSize
    shr eax, 1
    mov dColumn, eax
    mov ecx, dRowBytes
    .repeat
      movq xmm0, QWORD ptr [xsi]
      movq xmm1, QWORD ptr [xsi + xcx]
      punpcklbw xmm0, xmm7
      punpcklbw xmm1, xmm7
      paddw xmm0, xmm1
      pshufd xmm1, xmm0, 11101110b
      paddw xmm0, xmm1
      paddw xmm0, xmm6                                  ;Rounded
      psrlw xmm0, 2
      packuswb xmm0, xmm0
      movd DWORD ptr [xdi], xmm0
      add xsi, 8
      add xdi, 4
      dec dColumn
    .until ZERO?
    add xsi, xcx                                        ;The row below is done too
    dec dLine
  .until ZERO?

  ;Blocks with parts of the cockpit in them or next to them
  mov xdx, pFace
  mov xsi, [xdx].CABINFACE.pTex[sizeof(POINTER)]
  mov xdi, [xdx].CABINFACE.pBlocks
  mov dLine, 0
  .while TRUE
    mov eax, dSize
    shr eax, 1
    .break .if dLine >= eax
    mov dColumn, 0
    .while TRUE
      mov eax, dSize
      shr eax, 1
      .break .if dColumn >= eax
      .if BYTE ptr [xsi + 3] != 0
        ;The texels 2 before and 2 behind it, with half size
        for DY_, <-2, 2>
          for DX_, <-2, 2>
            mov eax, dColumn
            add eax, DX_
            mov ecx, dLine
            add ecx, DY_
            sar eax, 3                                  ;;Half of CABIN_BLOCK = 2^3
            sar ecx, 3
            .if eax < dBlocks && ecx < dBlocks          ;;Unsigned: not below 0
              imul ecx, dBlocks
              add ecx, eax
              mov BYTE ptr [xdi + xcx], 1
            .endif
          endm
        endm
      .endif
      add xsi, 4
      inc dColumn
    .endw
    inc dLine
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.LoadSun
; Purpose:    Load the light of the sun. The parts are stored one behind the other.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FlightCabin.LoadSun, uses xbx xdi xsi
  local pPic:POINTER, dPart:DWORD, dRow:DWORD

  SetObject xsi
  invoke VirtualAlloc, NULL, CABIN_PART*CABIN_DIRS*CABIN_HIGHS, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pSunParts, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov xdi, xax
  invoke LoadPixels, offset szSunPic, CABIN_SUN_X, CABIN_SUN_Y
  mov pPic, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov dPart, 0
  .while dPart < CABIN_DIRS*CABIN_HIGHS
    mov dRow, 0
    .while dRow < CABIN_PART_Y
      mov eax, dPart
      xor edx, edx
      mov ecx, CABIN_DIRS
      div ecx                                           ;eax = height, edx = direction
      imul eax, eax, CABIN_PART_Y
      add eax, dRow
      imul eax, eax, CABIN_SUN_X
      imul edx, edx, CABIN_PART_X
      add eax, edx
      shl xax, 2                                        ;4 = bytes of a pixel
      add xax, pPic
      mov ecx, CABIN_PART_X
      .repeat
        mov dl, [xax]
        mov [xdi], dl
        add xax, 4
        inc xdi
        dec ecx
      .until ZERO?
      inc dRow
    .endw
    inc dPart
  .endw
  invoke VirtualFree, pPic, 0, MEM_RELEASE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.MakeCover
; Purpose:    Add the closed parts of a side to the shape of DrawCover: squares that become as wide as
;             possible.
; Arguments:  Arg1: Number of the side.
; Return:     Nothing.

Method FlightCabin.MakeCover, uses xbx xdi xsi, dFace:DWORD
  local pFace:POINTER, dSize:DWORD, dCells:DWORD, dColumn:DWORD, dLine:DWORD, dFirst:DWORD, bClosed:DWORD, sdU:SDWORD, sdV:SDWORD
  local Vec[3]:REAL4, r4Half:REAL4, dRowBytes:DWORD

  SetObject xsi
  FaceAt xdi, dFace
  mov pFace, xdi
  mov eax, [xdi].CABINFACE.dSize
  mov dSize, eax
  mov ecx, eax
  shl ecx, 2                                            ;4 = bytes of a texel
  mov dRowBytes, ecx
  shr eax, 6                                            ;CABIN_COVER = 2^6
  mov dCells, eax
  mov eax, dSize
  shr eax, 1
  cvtsi2ss xmm0, eax
  movss r4Half, xmm0
  mov dLine, 0
  .while TRUE
    mov eax, dLine
    .break .if eax >= dCells
    mov dColumn, 0
    mov dFirst, 0                                       ;First closed cell
    .while TRUE
      ;Is the cell closed, together with 6 texels around it?
      mov bClosed, FALSE
      mov eax, dColumn
      .if eax < dCells
        mov bClosed, TRUE
        mov xdi, pFace
        mov xdi, [xdi].CABINFACE.pTex[0]
        mov eax, dLine
        shl eax, 6
        sub eax, 6
        mov sdV, eax
        .while TRUE
          mov eax, dLine
          shl eax, 6
          add eax, CABIN_COVER + 6
          .break .if sdV >= eax
          mov eax, sdV
          .if eax < dSize                               ;Unsigned: not below 0
            imul eax, dRowBytes
            lea xbx, [xdi + xax]
            mov eax, dColumn
            shl eax, 6
            sub eax, 6
            mov ecx, CABIN_COVER + 12
            .repeat
              .if eax < dSize && BYTE ptr [xbx + 4*xax + 3] != 255
                mov bClosed, FALSE
              .endif
              inc eax
              dec ecx
            .until ZERO?
          .endif
          .break .if bClosed == FALSE
          inc sdV
        .endw
      .endif

      .if bClosed == FALSE
        mov eax, dColumn
        mov ecx, [xsi].dVerts
        .if eax != dFirst && ecx < CABIN_VERTS
          ;Corners: left above, right above, right below, left below
          imul ecx, ecx, sizeof D3Vector
          mov xbx, [xsi].pVerts
          add xbx, xcx
          SideAt xdi, dFace
          for Pair, <0, 1, 3, 2>
            mov eax, dFirst
            if Pair and 1
              mov eax, dColumn
            endif
            shl eax, 6
            cvtsi2ss xmm0, eax
            divss xmm0, r4Half
            subss xmm0, r4MtOne
            mulss xmm0, $CReal4(0.3)                    ;;Distance [m]: nearer than all other bodies
            mov eax, dLine
            if Pair and 2
              inc eax
            endif
            shl eax, 6
            cvtsi2ss xmm1, eax
            divss xmm1, r4Half
            subss xmm1, r4MtOne
            mulss xmm1, $CReal4(0.3)
            movss xmm2, $CReal4(0.3)
            mulss xmm0, [xdi].CABINSIDE.r4SignU
            mulss xmm1, [xdi].CABINSIDE.r4SignV
            mulss xmm2, [xdi].CABINSIDE.r4SignW
            mov eax, [xdi].CABINSIDE.dAxisU
            movss REAL4 ptr [xbx + xax], xmm0
            mov eax, [xdi].CABINSIDE.dAxisV
            movss REAL4 ptr [xbx + xax], xmm1
            mov eax, [xdi].CABINSIDE.dAxisW
            movss REAL4 ptr [xbx + xax], xmm2
            add xbx, sizeof D3Vector
          endm
          add [xsi].dVerts, 4
        .endif
        mov eax, dColumn
        inc eax
        mov dFirst, eax
      .endif
      inc dColumn
      mov eax, dColumn
      .break .if eax > dCells
    .endw
    inc dLine
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.Prepare
; Purpose:    Calculate the place of the pictures for the next Draw.
; Arguments:  Arg1: -> D3RasterCamera, large picture.
;             Arg2: -> MODELPOSE of the plane.
; Return:     Nothing.

Method FlightCabin.Prepare, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pPose:POINTER
  local Base:D3Vector, Right:D3Vector, Down:D3Vector, r4Focal:REAL4, dFace:DWORD, pSide:POINTER
  local BaseP:D3Vector, RightP:D3Vector, DownP:D3Vector ;The same in the system of the plane

  SetObject xsi
  .if [xsi].bReady == FALSE
    ExitMethod
  .endif
  mov xdi, pCam
  m2m [xsi].pPixels, [xdi].$Obj(D3RasterCamera).pPixels, xax
  m2m [xsi].dSizeX, [xdi].$Obj(D3RasterCamera).dSizeX, eax
  m2m [xsi].dSizeY, [xdi].$Obj(D3RasterCamera).dSizeY, eax
  m2m [xsi].dRowPixels, [xdi].$Obj(D3RasterCamera).dRowPixels, eax

  ;Direction of the pixel 0, 0 and its change, z of the camera = 1
  cvtsi2ss xmm3, [xsi].dSizeY
  mulss xmm3, r4MtHalf
  movss xmm0, xmm3
  divss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Focal, xmm0
  subss xmm3, r4MtHalf
  divss xmm3, xmm0                                      ;Up
  cvtsi2ss xmm2, [xsi].dSizeX
  mulss xmm2, r4MtHalf
  subss xmm2, r4MtHalf
  divss xmm2, xmm0                                      ;To the left
  for Axis_, <r4X, r4Y, r4Z>
    movss xmm0, [xdi].$Obj(D3RasterCamera).VectronX.Vt.Axis_
    movss xmm1, xmm0
    divss xmm1, r4Focal
    movss Right.Axis_, xmm1
    mulss xmm0, xmm2
    movss xmm1, [xdi].$Obj(D3RasterCamera).VectronZ.Vt.Axis_
    subss xmm1, xmm0
    movss xmm0, [xdi].$Obj(D3RasterCamera).VectronY.Vt.Axis_
    movss xmm4, xmm0
    mulss xmm0, xmm3
    addss xmm1, xmm0
    movss Base.Axis_, xmm1
    divss xmm4, r4Focal
    xorps xmm4, OWORD ptr Mt16Sign
    movss Down.Axis_, xmm4
  endm
  mov xbx, pPose
  for Item, <Base, Right, Down>
    VDot Item, [xbx].MODELPOSE.AxisX
    movss Item&P.r4X, xmm0
    VDot Item, [xbx].MODELPOSE.AxisY
    movss Item&P.r4Y, xmm0
    VDot Item, [xbx].MODELPOSE.AxisZ
    movss Item&P.r4Z, xmm0
  endm

  mov dFace, 0
  .while dFace < CABIN_FACES
    FaceAt xdi, dFace
    SideAt xbx, dFace
    for Item, <W, U, V>
      mov eax, [xbx].CABINSIDE.dAxis&Item
      movss xmm0, REAL4 ptr BaseP[xax]
      mulss xmm0, [xbx].CABINSIDE.r4Sign&Item
      movss [xdi].CABINFACE.r4&Item, xmm0
      movss xmm0, REAL4 ptr RightP[xax]
      mulss xmm0, [xbx].CABINSIDE.r4Sign&Item
      movss [xdi].CABINFACE.r4&Item&X, xmm0
      movss xmm0, REAL4 ptr DownP[xax]
      mulss xmm0, [xbx].CABINSIDE.r4Sign&Item
      movss [xdi].CABINFACE.r4&Item&Y, xmm0
    endm
    ;The half size is better if it is not smaller than 0.7 texels per pixel
    cvtsi2ss xmm0, [xdi].CABINFACE.dSize
    mulss xmm0, r4MtHalf
    divss xmm0, r4Focal
    mov [xdi].CABINFACE.dLevel, 0
    comiss xmm0, $CReal4(1.4)
    .if !CARRY?
      mov [xdi].CABINFACE.dLevel, 1
    .endif
    inc dFace
  .endw
  OCall xsi.PrepareSun, pPose
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCabin.PrepareSun
; Purpose:    Mix the light of the sun for the present direction.
; Arguments:  Arg1: -> MODELPOSE of the plane.
; Return:     Nothing.

Method FlightCabin.PrepareSun, uses xbx xdi xsi, pPose:POINTER
  local Dir:D3Vector, r4Turn:REAL4, r4High:REAL4, r4Power:REAL4, dTurn:DWORD, dHigh:DWORD, dNext:DWORD
  local dFrom[4]:DWORD, dPart[4]:DWORD, wPart[32]:WORD, pMixed:POINTER

  SetObject xsi
  mov xbx, pPose
  lea xdi, LandTheme
  for Item, <X, Y, Z>
    VDot [xdi].LANDTHEME.Sun, [xbx].MODELPOSE.Axis&Item
    movss Dir.r4&Item, xmm0
  endm
  ;Direction, 0..12: from ahead to the right
  fld Dir.r4X
  fld Dir.r4Z
  fpatan
  fmul $CReal4(1.9098593)                               ;CABIN_DIRS/(2*pi)
  fstp r4Turn
  movss xmm0, r4Turn
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if CARRY?
    addss xmm0, $CReal4(12.0)                           ;CABIN_DIRS
  .endif
  cvttss2si eax, xmm0
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  movss r4Turn, xmm0                                    ;Between two directions
  .if eax >= CABIN_DIRS
    xor eax, eax
  .endif
  mov dTurn, eax
  inc eax
  .if eax >= CABIN_DIRS
    xor eax, eax
  .endif
  mov dNext, eax
  ;Height in degrees
  fld Dir.r4Y
  fld Dir.r4X
  fmul st(0), st(0)
  fld Dir.r4Z
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fpatan
  fmul $CReal4(57.29578)                                ;180/pi
  fst r4High
  fmul $CReal4(0.125)                                   ;Full light above 8 degrees
  fstp r4Power
  movss xmm0, r4Power
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, r4MtOne
  mulss xmm0, $CReal4(256.0)
  movss r4Power, xmm0
  movss xmm0, r4High
  subss xmm0, $CReal4(10.0)                             ;Lowest picture
  divss xmm0, $CReal4(30.0)                             ;Difference of the pictures
  maxss xmm0, xmm1
  minss xmm0, $CReal4(1.9999)                           ;CABIN_HIGHS - 1
  cvttss2si eax, xmm0
  mov dHigh, eax
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  movss r4High, xmm0

  ;Offsets and weights of 4 parts
  for Index, <0, 1, 2, 3>
    mov eax, dHigh
    movss xmm0, r4High
    if Index lt 2
      movss xmm1, r4MtOne
      subss xmm1, xmm0
      movss xmm0, xmm1
    else
      inc eax
    endif
    imul eax, eax, CABIN_DIRS
    movss xmm2, r4Turn
    if Index and 1
      add eax, dNext
    else
      add eax, dTurn
      movss xmm1, r4MtOne
      subss xmm1, xmm2
      movss xmm2, xmm1
    endif
    imul eax, eax, CABIN_PART
    mov dFrom[4*Index], eax
    mulss xmm0, xmm2
    mulss xmm0, r4Power
    cvttss2si eax, xmm0                                 ;;The sum is never larger than 256
    mov dPart[4*Index], eax
  endm
  xor ecx, ecx
  xor edx, edx
  .while ecx < 4
    mov eax, dFrom[4*xcx]
    .if eax != [xsi + 4*xcx].$Obj(FlightCabin).dSunFrom
      inc edx
      mov [xsi + 4*xcx].$Obj(FlightCabin).dSunFrom, eax
    .endif
    mov eax, dPart[4*xcx]
    .if eax != [xsi + 4*xcx].$Obj(FlightCabin).dSunPart
      inc edx
      mov [xsi + 4*xcx].$Obj(FlightCabin).dSunPart, eax
    .endif
    inc ecx
  .endw
  .if edx != 0
    xor ecx, ecx
    .while ecx < 32
      mov eax, ecx
      shr eax, 3
      mov eax, dPart[4*xax]
      mov wPart[2*xcx], ax
      inc ecx
    .endw
    m2m pMixed, [xsi].pSun, xax
    mov xbx, [xsi].pSunParts
    mov eax, dFrom[0]
    lea xdi, [xbx + xax]
    mov eax, dFrom[4]
    lea xcx, [xbx + xax]
    mov eax, dFrom[8]
    lea xdx, [xbx + xax]
    mov eax, dFrom[12]
    lea xsi, [xbx + xax]
    mov xbx, pMixed
    pxor xmm5, xmm5
    xor eax, eax
    .while eax < CABIN_PART
      movq xmm0, QWORD ptr [xdi + xax]
      punpcklbw xmm0, xmm5
      movups xmm4, OWORD ptr wPart[0]
      pmullw xmm0, xmm4
      movq xmm1, QWORD ptr [xcx + xax]
      punpcklbw xmm1, xmm5
      movups xmm4, OWORD ptr wPart[16]
      pmullw xmm1, xmm4
      movq xmm2, QWORD ptr [xdx + xax]
      punpcklbw xmm2, xmm5
      movups xmm4, OWORD ptr wPart[32]
      pmullw xmm2, xmm4
      movq xmm3, QWORD ptr [xsi + xax]
      punpcklbw xmm3, xmm5
      movups xmm4, OWORD ptr wPart[48]
      pmullw xmm3, xmm4
      paddw xmm0, xmm1
      paddw xmm2, xmm3
      paddw xmm0, xmm2
      psrlw xmm0, 8
      packuswb xmm0, xmm0
      movq QWORD ptr [xbx + xax], xmm0
      add eax, 8
    .endw
  .endif
MethodEnd
