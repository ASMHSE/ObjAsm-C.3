; ==================================================================================================
; Title:      Pinball3D_View.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    The picture of the table and of the ball.
; Notes:      - Table, lamps and all moving things except the ball are pictures that were calculated
;               before with the real way of the light (Res\Pinball3D_Render.py). They are scaled once
;               for the size of the window. The lamps add their light to the picture of the table.
;             - Each pixel of the table has its distance to the camera. With it the ball is hidden by
;               the things in front of it and throws its shadow on everything.
;             - The ball is calculated anew in each picture: rays from the camera are reflected by a
;               chrome sphere. They hit the present picture of the table or Around.jpg.
;             - Only the changed parts of the picture are calculated.
;             - Camera: 19 above the table and 12.5 in front of it. Pictures of 2560 x 1440 pixels, the
;               columns 600 to 1959 show the table.
; ==================================================================================================

PinViewID           equ   900061                        ;Used only in this application

AROUND_SIZEX        equ   1024
AROUND_SIZEY        equ   512
SPACE_SIZEX         equ   2560
SPACE_SIZEY         equ   1080

VIEW_TAPS           equ   14                            ;Most source pixels per pixel and direction
VIEW_SAMPLES        equ   28                            ;Most rays per pixel of the ball
VIEW_FRAMES         equ   80                            ;Most pictures of moving parts

VIEWWEIGHT struc                                        ;Source pixels of one pixel
  dFirst        DWORD     ?
  dCount        DWORD     ?
  r4Part        REAL4     VIEW_TAPS dup(?)
VIEWWEIGHT ends

VIEWTILE struc                                          ;Scaled picture of a part of the table
  sdLeft        SDWORD    ?                             ;Place in the window
  sdTop         SDWORD    ?
  dWide         DWORD     ?
  dTall         DWORD     ?
  pPix          POINTER   ?                             ;Blue, green, red. Moving parts: 255 = different from the table
  pFar          POINTER   ?                             ;REAL4: distance to the camera, or NULL
VIEWTILE ends

Object PinView, PinViewID, Primer
  StaticMethod    ClipTile,         POINTER
  VirtualMethod   Compose,          SDWORD, SDWORD, SDWORD, SDWORD
  StaticMethod    ComposeFar
  RedefineMethod  Done
  VirtualMethod   Darken
  VirtualMethod   DrawBall,         POINTER
  VirtualMethod   DrawChanges
  RedefineMethod  Init,             POINTER
  StaticMethod    MakeTile,         POINTER, SDWORD, SDWORD, DWORD, DWORD
  StaticMethod    Release
  StaticMethod    ScaleFar,         POINTER, POINTER, DWORD, DWORD, DWORD, SDWORD, SDWORD
  VirtualMethod   SetLamp,          DWORD, DWORD
  VirtualMethod   SetPart,          DWORD, DWORD
  VirtualMethod   SetSize,          DWORD, DWORD
  StaticMethod    Shade
  StaticMethod    Shrink

  DefineVariable  bReady,           DWORD,        FALSE   ;All pictures are loaded
  DefineVariable  bAll,             DWORD,        TRUE    ;DrawChanges draws everything
  DefineVariable  dSizeX,           DWORD,        0       ;Window
  DefineVariable  dSizeY,           DWORD,        0
  DefineVariable  hDC,              HDC,          0       ;Contains the picture
  DefineVariable  hBmp,             HBITMAP,      0
  DefineVariable  hOldBmp,          HBITMAP,      0
  DefineVariable  pPixels,          POINTER,      NULL    ;First row on top
  DefineVariable  pBase,            POINTER,      NULL    ;Table without lamps, and the space around it
  DefineVariable  pTiles,           POINTER,      NULL    ;Memory of all tiles
  DefineVariable  pLess,            POINTER,      NULL    ;The picture with 1/4 of the size, for the reflections
  DefineVariable  dLessX,           DWORD,        0
  DefineVariable  dLessY,           DWORD,        0
  DefineVariable  r4Scale,          REAL4,        1.0     ;Window pixels per pixel of Table.png
  DefineVariable  r4OffX,           REAL4,        0.0     ;Place of Table.png in the window
  DefineVariable  r4OffY,           REAL4,        0.0
  DefineVariable  dLevel,           DWORD,        LAMP_COUNT dup(0)   ;Brightness 0..256
  DefineVariable  bLamp,            DWORD,        LAMP_COUNT dup(0)   ;Changed
  DefineVariable  dPart,            DWORD,        PART_COUNT dup(0)   ;Picture of each moving part, 0 = as in Table.png
  DefineVariable  bPart,            DWORD,        PART_COUNT dup(0)   ;Changed
  DefineVariable  Lamps,            VIEWTILE,     LAMP_COUNT dup({})
  DefineVariable  Parts,            VIEWTILE,     VIEW_FRAMES dup({})
  DefineVariable  dPartFirst,       DWORD,        PART_COUNT dup(0)   ;Index of the first tile
  DefineVariable  TableTile,        VIEWTILE,     {}      ;pFar: without the moving parts
  DefineVariable  pFarNow,          POINTER,      NULL    ;With the moving parts

  DefineVariable  pTable,           POINTER,      NULL    ;Pictures in their original size
  DefineVariable  pDepth,           POINTER,      NULL
  DefineVariable  pLampPix,         POINTER,      NULL
  DefineVariable  pPartPix,         POINTER,      NULL
  DefineVariable  pPartDepth,       POINTER,      NULL
  DefineVariable  pSpace,           POINTER,      NULL
  DefineVariable  pAround,          POINTER,      NULL

  DefineVariable  sdClipL,          SDWORD,       0       ;Rectangle that Compose draws
  DefineVariable  sdClipT,          SDWORD,       0
  DefineVariable  sdClipR,          SDWORD,       0
  DefineVariable  sdClipB,          SDWORD,       0
  DefineVariable  sdX0,             SDWORD,       0       ;Common part of it and of a tile
  DefineVariable  sdY0,             SDWORD,       0
  DefineVariable  sdX1,             SDWORD,       0
  DefineVariable  sdY1,             SDWORD,       0

  DefineVariable  bBallDrawn,       DWORD,        FALSE   ;The ball is in the picture, inside of this rectangle:
  DefineVariable  sdBallL,          SDWORD,       0
  DefineVariable  sdBallT,          SDWORD,       0
  DefineVariable  sdBallR,          SDWORD,       0
  DefineVariable  sdBallB,          SDWORD,       0
  DefineVariable  r4PathX,          REAL4,        VIEW_SAMPLES dup(0.0)   ;Places of the ball while the picture is exposed
  DefineVariable  r4PathY,          REAL4,        VIEW_SAMPLES dup(0.0)
  DefineVariable  r4PathZ,          REAL4,        VIEW_SAMPLES dup(0.0)
  DefineVariable  r4DotX,           REAL4,        VIEW_SAMPLES dup(0.0)   ;The same in the window
  DefineVariable  r4DotY,           REAL4,        VIEW_SAMPLES dup(0.0)

  DefineVariable  r4OX,             REAL4,        0.0     ;Shade: start of the ray
  DefineVariable  r4OY,             REAL4,        0.0
  DefineVariable  r4OZ,             REAL4,        0.0
  DefineVariable  r4DX,             REAL4,        0.0     ;Shade: direction, length 1
  DefineVariable  r4DY,             REAL4,        0.0
  DefineVariable  r4DZ,             REAL4,        0.0
  DefineVariable  r4BX,             REAL4,        0.0     ;Shade: ball
  DefineVariable  r4BY,             REAL4,        0.0
  DefineVariable  r4BZ,             REAL4,        0.0
  DefineVariable  r4Far,            REAL4,        0.0     ;Shade: result, distance to the camera
  DefineVariable  r4Blue,           REAL4,        0.0     ;Shade: result, 0..255
  DefineVariable  r4Green,          REAL4,        0.0
  DefineVariable  r4Red,            REAL4,        0.0
ObjectEnd

.const
r4VwCamX        REAL4     4.9                           ;Camera
r4VwCamY        REAL4     -12.5
r4VwCamZ        REAL4     19.0
r4VwFwdY        REAL4     0.755302                      ;Its direction, x = 0
r4VwFwdZ        REAL4     -0.655374
r4VwUpY         REAL4     0.655374
r4VwUpZ         REAL4     0.755302
r4VwFocus       REAL4     2560.0                        ;[pixel]
r4VwMidX        REAL4     680.0                         ;Middle of the camera in Table.png: 1280 - 600
r4VwMidY        REAL4     720.0
r4VwByte        REAL4     0.0039215686                  ;1/255
r4VwTurn        REAL4     0.1591549                     ;1/(2*pi)

;Places of the rays inside of a pixel. They are well distributed for any number of rays
VwJitterX       REAL4     0.0000, -0.2500, 0.2500, -0.3750, 0.1250, -0.1250, 0.3750, -0.4375, 0.0625, -0.1875, 0.3125, -0.3125, 0.1875, -0.0625
                REAL4     0.4375, -0.4688, 0.0312, -0.2188, 0.2812, -0.3438, 0.1562, -0.0938, 0.4062, -0.4062, 0.0938, -0.1562, 0.3438, -0.2812
VwJitterY       REAL4     -0.1667, 0.1667, -0.3889, -0.0556, 0.2778, -0.2778, 0.0556, 0.3889, -0.4630, -0.1296, 0.2037, -0.3519, -0.0185, 0.3148
                REAL4     -0.2407, 0.0926, 0.4259, -0.4259, -0.0926, 0.2407, -0.3148, 0.0185, 0.3519, -0.2037, 0.1296, 0.4630, -0.4877, -0.1543

CStr szTable,   "PIC_TABLE"
CStr szDepth,   "PIC_DEPTH"
CStr szLamps,   "PIC_LAMPS"
CStr szParts,   "PIC_PARTS"
CStr szPartsD,  "PIC_PARTSDEPTH"
CStr szSpace,   "PIC_SPACE"
CStr szAround,  "PIC_AROUND"

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  LoadPixels
; Purpose:    Load a picture from the resources.
; Arguments:  Arg1: -> Name.
;             Arg2: Width that it must have.
;             Arg3: Height.
; Return:     xax -> Pixels, 4 BYTEs each, first row on top, or NULL. Release it with VirtualFree.

LoadPixels proc uses xbx xdi, pName:POINTER, dWidth:DWORD, dHigh:DWORD
  local hPic:HBITMAP, Bmp:BITMAP, Bmi:BITMAPINFOHEADER, hScreen:HDC

  xor ebx, ebx
  invoke LoadPngFromResource, pName                     ;GDI+ reads JPG too
  .if xax != 0
    mov hPic, xax
    invoke GetObject, hPic, sizeof Bmp, addr Bmp
    mov eax, Bmp.bmWidth
    mov ecx, Bmp.bmHeight
    .if eax == dWidth && ecx == dHigh
      imul eax, ecx
      shl eax, 2
      invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
      mov xbx, xax
      .if xax != NULL
        invoke MemZero, addr Bmi, sizeof Bmi
        mov Bmi.biSize, sizeof Bmi
        m2m Bmi.biWidth, dWidth, eax
        mov eax, dHigh
        neg eax
        mov Bmi.biHeight, eax
        mov Bmi.biPlanes, 1
        mov Bmi.biBitCount, 32
        mov hScreen, $invoke(GetDC, 0)
        invoke GetDIBits, hScreen, hPic, 0, dHigh, xbx, addr Bmi, DIB_RGB_COLORS
        mov edi, eax
        invoke ReleaseDC, 0, hScreen
        .if edi != dHigh
          invoke VirtualFree, xbx, 0, MEM_RELEASE
          xor ebx, ebx
        .endif
      .endif
    .endif
    invoke DeleteObject, hPic
  .endif
  mov xax, xbx
  ret
LoadPixels endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScaleWeights
; Purpose:    Find the source pixels of a row or column of pixels.
; Arguments:  Arg1: -> VIEWWEIGHT array.
;             Arg2: Number of pixels.
;             Arg3: First pixel.
;             Arg4: Number of source pixels.
;             Arg5: Place of the first source pixel.
;             Arg6: Scale.
;             Arg7: Place of the scaled picture.
;             Arg8: TRUE: the border goes on outside. FALSE: there is nothing outside.
; Return:     Nothing.
; Note:       Source pixels count less with the distance, up to the size of a pixel of the larger grid.

ScaleWeights proc uses xbx xdi xsi, pWeights:POINTER, dPixels:DWORD, sdFirst:SDWORD, dSource:DWORD, r4Place:REAL4, r4Scale:REAL4, r4Off:REAL4, bBorder:DWORD
  local r4Mid:REAL4, r4Reach:REAL4, r4Sum:REAL4, r4Item:REAL4, sdLast:SDWORD, r4Pos:REAL4

  mov xdi, pWeights
  ;r4Reach = max(1/r4Scale, 1)
  movss xmm0, $CReal4(1.0)
  divss xmm0, r4Scale
  maxss xmm0, $CReal4(1.0)
  movss r4Reach, xmm0
  .while dPixels != 0
    invoke MemZero, xdi, sizeof VIEWWEIGHT
    cvtsi2ss xmm0, sdFirst
    movss r4Pos, xmm0
    ;r4Mid = (r4Pos + 0.5 - r4Off)/r4Scale - r4Place - 0.5
    movss xmm0, r4Pos
    addss xmm0, $CReal4(0.5)
    subss xmm0, r4Off
    divss xmm0, r4Scale
    subss xmm0, r4Place
    subss xmm0, $CReal4(0.5)
    movss r4Mid, xmm0
    ;r4Item = r4Mid - r4Reach + 4096  (positive: truncation = floor)
    movss xmm0, r4Mid
    subss xmm0, r4Reach
    addss xmm0, $CReal4(4096.0)
    movss r4Item, xmm0
    cvttss2si ebx, r4Item
    sub ebx, 4095
    ;r4Item = r4Mid + r4Reach + 4096
    movss xmm0, r4Mid
    addss xmm0, r4Reach
    addss xmm0, $CReal4(4096.0)
    movss r4Item, xmm0
    cvttss2si eax, r4Item
    sub eax, 4096
    mov sdLast, eax
    m2z r4Sum
    mov ecx, ebx
    mov edx, dSource
    dec edx
    .if SDWORD ptr ecx < 0
      xor ecx, ecx
    .elseif SDWORD ptr ecx > edx
      mov ecx, edx
    .endif
    mov [xdi].VIEWWEIGHT.dFirst, ecx
    .while SDWORD ptr ebx <= sdLast
      cvtsi2ss xmm0, ebx
      movss r4Item, xmm0
      ;r4Item = max(1 - abs(r4Item - r4Mid)/r4Reach, 0)
      movss xmm0, $CReal4(1.0)
      movss xmm1, r4Item
      subss xmm1, r4Mid
      andps xmm1, OWORD ptr Mt16Abs
      divss xmm1, r4Reach
      subss xmm0, xmm1
      maxss xmm0, $CReal4(0.0)
      movss r4Item, xmm0
      ;r4Sum = r4Sum + r4Item
      movss xmm0, r4Sum
      addss xmm0, r4Item
      movss r4Sum, xmm0
      mov ecx, ebx
      mov edx, dSource
      dec edx
      mov eax, TRUE
      .if SDWORD ptr ecx < 0
        xor ecx, ecx
        mov eax, bBorder
      .elseif SDWORD ptr ecx > edx
        mov ecx, edx
        mov eax, bBorder
      .endif
      sub ecx, [xdi].VIEWWEIGHT.dFirst
      .if eax != FALSE && ecx < VIEW_TAPS
        movss xmm0, [xdi + 4*xcx].VIEWWEIGHT.r4Part
        addss xmm0, r4Item
        movss [xdi + 4*xcx].VIEWWEIGHT.r4Part, xmm0
        inc ecx
        .if ecx > [xdi].VIEWWEIGHT.dCount
          mov [xdi].VIEWWEIGHT.dCount, ecx
        .endif
      .endif
      inc ebx
    .endw
    xor ebx, ebx
    .while ebx < VIEW_TAPS
      movss xmm0, [xdi + 4*xbx].VIEWWEIGHT.r4Part
      divss xmm0, r4Sum
      movss [xdi + 4*xbx].VIEWWEIGHT.r4Part, xmm0
      inc ebx
    .endw
    add xdi, sizeof VIEWWEIGHT
    inc sdFirst
    dec dPixels
  .endw
  ret
ScaleWeights endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScalePixels
; Purpose:    Scale a picture: first the rows, then the columns.
; Arguments:  Arg1: -> VIEWTILE with place, size and memory of the result.
;             Arg2: -> First source pixel.
;             Arg3: Source pixels from row to row.
;             Arg4: Source width.
;             Arg5: Source height.
;             Arg6: Place of the source: left.
;             Arg7: Top.
;             Arg8: Scale.
;             Arg9: Place of the scaled picture: left.
;             Arg10: Top.
;             Arg11: TRUE: the border goes on outside. FALSE: there is nothing outside.
; Return:     Nothing.

ScalePixels proc uses xbx xdi xsi, pTile:POINTER, pSource:POINTER, dPitch:DWORD, dFromX:DWORD, dFromY:DWORD, r4Left:REAL4, r4Top:REAL4, r4Scale:REAL4, r4OffX:REAL4, r4OffY:REAL4, bBorder:DWORD
  local pMem:POINTER, pCols:POINTER, pRows:POINTER, pRowsPix:POINTER, dRow:DWORD, dWide:DWORD, dTall:DWORD, dRowBytes:DWORD, dLeft:DWORD

  mov xbx, pTile
  m2m dWide, [xbx].VIEWTILE.dWide, eax
  m2m dTall, [xbx].VIEWTILE.dTall, eax
  mov eax, dWide
  shl eax, 4                                            ;4 REAL4 per pixel
  mov dRowBytes, eax
  imul eax, dFromY
  mov ecx, dWide
  add ecx, dTall
  imul ecx, ecx, sizeof VIEWWEIGHT
  add eax, ecx
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  .if xax != NULL
    mov pMem, xax
    mov pRowsPix, xax
    mov ecx, dRowBytes
    imul ecx, dFromY
    add xax, xcx
    mov pCols, xax
    mov ecx, dWide
    imul ecx, ecx, sizeof VIEWWEIGHT
    add xax, xcx
    mov pRows, xax
    invoke ScaleWeights, pCols, dWide, [xbx].VIEWTILE.sdLeft, dFromX, r4Left, r4Scale, r4OffX, bBorder
    invoke ScaleWeights, pRows, dTall, [xbx].VIEWTILE.sdTop, dFromY, r4Top, r4Scale, r4OffY, bBorder

    mov xdi, pRowsPix
    mov xsi, pSource
    mov dRow, 0
    pxor xmm5, xmm5
    .while TRUE
      mov eax, dRow
      .break .if eax >= dFromY
      mov xbx, pCols
      m2m dLeft, dWide, eax
      .while dLeft != 0
        xorps xmm4, xmm4
        mov eax, [xbx].VIEWWEIGHT.dFirst
        lea xdx, [xsi + 4*xax]
        xor ecx, ecx
        .while ecx < [xbx].VIEWWEIGHT.dCount
          movd xmm0, DWORD ptr [xdx + 4*xcx]
          punpcklbw xmm0, xmm5
          punpcklwd xmm0, xmm5
          cvtdq2ps xmm0, xmm0
          movss xmm1, [xbx + 4*xcx].VIEWWEIGHT.r4Part
          shufps xmm1, xmm1, 0
          mulps xmm0, xmm1
          addps xmm4, xmm0
          inc ecx
        .endw
        movups OWORD ptr [xdi], xmm4
        add xdi, 16
        add xbx, sizeof VIEWWEIGHT
        dec dLeft
      .endw
      mov eax, dPitch
      lea xsi, [xsi + 4*xax]
      inc dRow
    .endw

    mov xbx, pTile
    mov xdi, [xbx].VIEWTILE.pPix
    mov xbx, pRows
    .while dTall != 0
      mov eax, [xbx].VIEWWEIGHT.dFirst
      imul eax, dRowBytes
      mov xsi, pRowsPix
      add xsi, xax
      m2m dLeft, dWide, eax
      .while dLeft != 0
        xorps xmm4, xmm4
        mov xdx, xsi
        xor ecx, ecx
        .while ecx < [xbx].VIEWWEIGHT.dCount
          movups xmm0, OWORD ptr [xdx]
          movss xmm1, [xbx + 4*xcx].VIEWWEIGHT.r4Part
          shufps xmm1, xmm1, 0
          mulps xmm0, xmm1
          addps xmm4, xmm0
          mov eax, dRowBytes
          add xdx, xax
          inc ecx
        .endw
        cvtps2dq xmm4, xmm4
        packssdw xmm4, xmm4
        packuswb xmm4, xmm4
        movd DWORD ptr [xdi], xmm4
        add xdi, 4
        add xsi, 16
        dec dLeft
      .endw
      add xbx, sizeof VIEWWEIGHT
      dec dTall
    .endw
    invoke VirtualFree, pMem, 0, MEM_RELEASE
  .endif
  ret
ScalePixels endp

; ==================================================================================================
;    PinView implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method PinView.Done, uses xsi
  SetObject xsi
  OCall xsi.Release
  for Item, <pTable, pDepth, pLampPix, pPartPix, pPartDepth, pSpace, pAround>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Init
; Purpose:    Load the pictures.
; Arguments:  Arg1: -> Owner.
; Return:     Nothing. bReady is TRUE if everything was loaded.

LoadPicture macro Member:req, Name:req, Wide:req, Tall:req
  mov [xsi].Member, $invoke(LoadPixels, offset Name, Wide, Tall)
  .if xax == NULL
    ExitMethod
  .endif
endm

Method PinView.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  LoadPicture pTable, szTable, TABLE_SIZEX, TABLE_SIZEY
  LoadPicture pDepth, szDepth, TABLE_SIZEX, TABLE_SIZEY
  LoadPicture pLampPix, szLamps, 1360, LAMPS_SIZEY
  LoadPicture pPartPix, szParts, PARTS_SIZEX, PARTS_SIZEY
  LoadPicture pPartDepth, szPartsD, PARTS_SIZEX, PARTS_SIZEY
  LoadPicture pSpace, szSpace, SPACE_SIZEX, SPACE_SIZEY
  LoadPicture pAround, szAround, AROUND_SIZEX, AROUND_SIZEY

  ;The coverage of the table becomes the fourth byte of its picture
  mov xdi, [xsi].pTable
  mov xdx, [xsi].pDepth
  mov ebx, TABLE_SIZEX*TABLE_SIZEY
  .while ebx != 0
    mov al, [xdx]
    mov [xdi + 3], al
    add xdi, 4
    add xdx, 4
    dec ebx
  .endw
  mov [xsi].bReady, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Release
; Purpose:    Release everything that depends on the size of the window.
; Arguments:  None.
; Return:     Nothing.

Method PinView.Release, uses xsi
  SetObject xsi
  .if [xsi].hDC != 0
    invoke SelectObject, [xsi].hDC, [xsi].hOldBmp
    invoke DeleteObject, [xsi].hBmp
    invoke DeleteDC, [xsi].hDC
    m2z [xsi].hDC
  .endif
  m2z [xsi].pPixels
  .if [xsi].pTiles != NULL
    invoke VirtualFree, [xsi].pTiles, 0, MEM_RELEASE
    m2z [xsi].pTiles
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.MakeTile
; Purpose:    Calculate place and size of a scaled part of the table.
; Arguments:  Arg1: -> VIEWTILE.
;             Arg2: Place in Table.png: left.
;             Arg3: Top.
;             Arg4: Width.
;             Arg5: Height.
; Return:     eax = number of pixels.

Method PinView.MakeTile, uses xdi xsi, pTile:POINTER, sdLeft:SDWORD, sdTop:SDWORD, dWide:DWORD, dTall:DWORD
  local r4A:REAL4, r4B:REAL4

  SetObject xsi
  mov xdi, pTile
  cvtsi2ss xmm0, sdLeft
  movss r4A, xmm0
  cvtsi2ss xmm0, dWide
  movss r4B, xmm0
  ;r4B = (r4A + r4B)*r4Scale + r4OffX + 0.999  (rounded up)
  movss xmm0, r4A
  addss xmm0, r4B
  mulss xmm0, [xsi].r4Scale
  addss xmm0, [xsi].r4OffX
  addss xmm0, $CReal4(0.999)
  movss r4B, xmm0
  ;r4A = r4A*r4Scale + r4OffX
  movss xmm0, r4A
  mulss xmm0, [xsi].r4Scale
  addss xmm0, [xsi].r4OffX
  movss r4A, xmm0
  cvttss2si eax, r4A
  cvttss2si ecx, r4B
  sub ecx, eax
  mov [xdi].VIEWTILE.sdLeft, eax
  mov [xdi].VIEWTILE.dWide, ecx
  cvtsi2ss xmm0, sdTop
  movss r4A, xmm0
  cvtsi2ss xmm0, dTall
  movss r4B, xmm0
  ;r4B = (r4A + r4B)*r4Scale + r4OffY + 0.999  (rounded up)
  movss xmm0, r4A
  addss xmm0, r4B
  mulss xmm0, [xsi].r4Scale
  addss xmm0, [xsi].r4OffY
  addss xmm0, $CReal4(0.999)
  movss r4B, xmm0
  ;r4A = r4A*r4Scale + r4OffY
  movss xmm0, r4A
  mulss xmm0, [xsi].r4Scale
  addss xmm0, [xsi].r4OffY
  movss r4A, xmm0
  cvttss2si eax, r4A
  cvttss2si ecx, r4B
  sub ecx, eax
  mov [xdi].VIEWTILE.sdTop, eax
  mov [xdi].VIEWTILE.dTall, ecx
  mov eax, [xdi].VIEWTILE.dWide
  imul eax, [xdi].VIEWTILE.dTall
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.ScaleFar
; Purpose:    Read the distances of a tile. They are not mixed.
; Arguments:  Arg1: -> VIEWTILE.
;             Arg2: -> First source pixel: red, green = distance.
;             Arg3: Source pixels from row to row.
;             Arg4: Source width.
;             Arg5: Source height.
;             Arg6: Place in Table.png: left.
;             Arg7: Top.
; Return:     Nothing.

Method PinView.ScaleFar, uses xbx xdi xsi, pTile:POINTER, pSource:POINTER, dPitch:DWORD, dFromX:DWORD, dFromY:DWORD, sdLeft:SDWORD, sdTop:SDWORD
  local r4Pos:REAL4, r4From:REAL4, r4Inv:REAL4, dCol:DWORD, dRow:DWORD, pRow:POINTER

  SetObject xsi
  mov xbx, pTile
  mov xdi, [xbx].VIEWTILE.pFar
  ;r4Inv = 1/r4Scale
  movss xmm0, $CReal4(1.0)
  divss xmm0, [xsi].r4Scale
  movss r4Inv, xmm0
  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= [xbx].VIEWTILE.dTall
    add eax, [xbx].VIEWTILE.sdTop
    cvtsi2ss xmm0, eax
    movss r4Pos, xmm0
    cvtsi2ss xmm0, sdTop
    movss r4From, xmm0
    ;r4Pos = max((r4Pos + 0.5 - r4OffY)*r4Inv - r4From, 0)
    movss xmm0, r4Pos
    addss xmm0, $CReal4(0.5)
    subss xmm0, [xsi].r4OffY
    mulss xmm0, r4Inv
    subss xmm0, r4From
    maxss xmm0, $CReal4(0.0)
    movss r4Pos, xmm0
    cvttss2si eax, r4Pos
    .if eax >= dFromY
      mov eax, dFromY
      dec eax
    .endif
    imul eax, dPitch
    mov xcx, pSource
    lea xcx, [xcx + 4*xax]
    mov pRow, xcx
    cvtsi2ss xmm0, sdLeft
    movss r4From, xmm0
    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= [xbx].VIEWTILE.dWide
      add eax, [xbx].VIEWTILE.sdLeft
      cvtsi2ss xmm0, eax
      addss xmm0, r4MtHalf
      subss xmm0, [xsi].r4OffX
      mulss xmm0, r4Inv
      subss xmm0, r4From
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      cvttss2si eax, xmm0
      .if eax >= dFromX
        mov eax, dFromX
        dec eax
      .endif
      mov xcx, pRow
      mov eax, [xcx + 4*xax]
      shr eax, 8                                        ;Red, green = 16 bit value
      and eax, 0FFFFh
      cvtsi2ss xmm0, eax
      mulss xmm0, $CReal4(0.0005)                       ;See pack_depth in Pinball3D_Pack.py
      addss xmm0, $CReal4(10.0)
      movss REAL4 ptr [xdi], xmm0
      add xdi, 4
      inc dCol
    .endw
    inc dRow
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.SetSize
; Purpose:    Scale all pictures for the size of the window.
; Arguments:  Arg1: Width.
;             Arg2: Height.
; Return:     eax = TRUE if succeeded.

Method PinView.SetSize, uses xbx xdi xsi, dWide:DWORD, dTall:DWORD
  local r4W:REAL4, r4H:REAL4, r4SpaceScale:REAL4, r4SpaceX:REAL4, r4SpaceY:REAL4, Bmi:BITMAPINFOHEADER, Tile:VIEWTILE
  local dPixels:DWORD, dIndex:DWORD, dNumber:DWORD, pLayer:POINTER, pFrom:POINTER, pFromFar:POINTER, r4L:REAL4, r4T:REAL4, pSame:POINTER

  SetObject xsi
  OCall xsi.Release
  m2m [xsi].dSizeX, dWide, eax
  m2m [xsi].dSizeY, dTall, eax
  mov [xsi].bAll, TRUE
  mov [xsi].bBallDrawn, FALSE
  cvtsi2ss xmm0, dWide
  movss r4W, xmm0
  cvtsi2ss xmm0, dTall
  movss r4H, xmm0
  ;The whole height, but the texts need some space beside the table
  ;r4Scale = min(r4H/1440, r4W*0.66/1360)
  movss xmm0, r4H
  divss xmm0, $CReal4(1440.0)
  movss xmm1, r4W
  mulss xmm1, $CReal4(0.66)
  divss xmm1, $CReal4(1360.0)
  minss xmm0, xmm1
  movss [xsi].r4Scale, xmm0
  ;r4OffX = (r4W - 1360*r4Scale)*0.5
  movss xmm0, r4W
  movss xmm1, $CReal4(1360.0)
  mulss xmm1, [xsi].r4Scale
  subss xmm0, xmm1
  mulss xmm0, $CReal4(0.5)
  movss [xsi].r4OffX, xmm0
  ;r4OffY = (r4H - 1440*r4Scale)*0.5
  movss xmm0, r4H
  movss xmm1, $CReal4(1440.0)
  mulss xmm1, [xsi].r4Scale
  subss xmm0, xmm1
  mulss xmm0, $CReal4(0.5)
  movss [xsi].r4OffY, xmm0
  ;r4SpaceScale = max(r4W/2560, r4H/1080)
  movss xmm0, r4W
  divss xmm0, $CReal4(2560.0)
  movss xmm1, r4H
  divss xmm1, $CReal4(1080.0)
  maxss xmm0, xmm1
  movss r4SpaceScale, xmm0
  ;r4SpaceX = (r4W - 2560*r4SpaceScale)*0.5
  movss xmm0, r4W
  movss xmm1, $CReal4(2560.0)
  mulss xmm1, r4SpaceScale
  subss xmm0, xmm1
  mulss xmm0, $CReal4(0.5)
  movss r4SpaceX, xmm0
  ;r4SpaceY = (r4H - 1080*r4SpaceScale)*0.5
  movss xmm0, r4H
  movss xmm1, $CReal4(1080.0)
  mulss xmm1, r4SpaceScale
  subss xmm0, xmm1
  mulss xmm0, $CReal4(0.5)
  movss r4SpaceY, xmm0

  ;Picture for GDI
  invoke MemZero, addr Bmi, sizeof Bmi
  mov Bmi.biSize, sizeof Bmi
  m2m Bmi.biWidth, dWide, eax
  mov eax, dTall
  neg eax                                               ;First row on top
  mov Bmi.biHeight, eax
  mov Bmi.biPlanes, 1
  mov Bmi.biBitCount, 32
  mov [xsi].hDC, $invoke(CreateCompatibleDC, 0)
  mov [xsi].hBmp, $invoke(CreateDIBSection, [xsi].hDC, addr Bmi, DIB_RGB_COLORS, addr [xsi].pPixels, 0, 0)
  .if xax == 0
    invoke DeleteDC, [xsi].hDC
    m2z [xsi].hDC
    m2z [xsi].pPixels
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].hOldBmp, $invoke(SelectObject, [xsi].hDC, [xsi].hBmp)

  ;Places of all tiles
  OCall xsi.MakeTile, addr [xsi].TableTile, 0, 0, TABLE_SIZEX, TABLE_SIZEY
  lea ecx, [xax + 2*xax]                                ;Colors and two tables of distances
  mov eax, dWide
  imul eax, dTall
  add ecx, eax                                          ;Table with the space
  shr eax, 2
  add ecx, eax                                          ;Small picture. 1/16 would be enough
  mov dPixels, ecx
  mov dIndex, 0
  .while dIndex < LAMP_COUNT
    imul eax, dIndex, sizeof PINLAYER
    lea xbx, PinLamps
    add xbx, xax
    imul eax, dIndex, sizeof VIEWTILE
    lea xdi, [xsi + xax].$Obj(PinView).Lamps
    OCall xsi.MakeTile, xdi, [xbx].PINLAYER.dLeft, [xbx].PINLAYER.dTop, [xbx].PINLAYER.dWidth, [xbx].PINLAYER.dHigh
    add dPixels, eax
    inc dIndex
  .endw
  lea xdi, [xsi].Parts
  xor eax, eax
  mov dNumber, eax
  mov dIndex, eax
  .while dIndex < PART_COUNT
    mov eax, dIndex
    m2m [xsi + 4*xax].$Obj(PinView).dPartFirst, dNumber, ecx
    imul eax, eax, sizeof PINLAYER
    lea xbx, PinParts
    add xbx, xax
    m2m r4L, [xbx].PINLAYER.dFrames, eax                ;Counter
    .while r4L != 0
      OCall xsi.MakeTile, xdi, [xbx].PINLAYER.dLeft, [xbx].PINLAYER.dTop, [xbx].PINLAYER.dWidth, [xbx].PINLAYER.dHigh
      add eax, eax                                      ;Colors and distances
      add dPixels, eax
      add xdi, sizeof VIEWTILE
      inc dNumber
      dec r4L
    .endw
    inc dIndex
  .endw

  mov eax, dPixels
  shl eax, 2
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pTiles, xax
  .if xax == NULL
    OCall xsi.Release
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, xax                                          ;Next free memory

  ;Space
  mov [xsi].pBase, xdi
  m2z Tile.sdLeft
  m2z Tile.sdTop
  m2m Tile.dWide, dWide, eax
  m2m Tile.dTall, dTall, eax
  mov Tile.pPix, xdi
  mov eax, dWide
  imul eax, dTall
  lea xdi, [xdi + 4*xax]
  mov [xsi].pLess, xdi
  lea xdi, [xdi + xax]
  mov eax, dWide
  shr eax, 2
  mov [xsi].dLessX, eax
  mov eax, dTall
  shr eax, 2
  mov [xsi].dLessY, eax
  invoke ScalePixels, addr Tile, [xsi].pSpace, SPACE_SIZEX, SPACE_SIZEX, SPACE_SIZEY, $CReal4(0.0), $CReal4(0.0), r4SpaceScale, r4SpaceX, r4SpaceY, TRUE

  ;Table
  mov ebx, [xsi].TableTile.dWide
  imul ebx, [xsi].TableTile.dTall
  mov [xsi].TableTile.pPix, xdi
  lea xdi, [xdi + 4*xbx]
  mov [xsi].TableTile.pFar, xdi
  lea xdi, [xdi + 4*xbx]
  mov [xsi].pFarNow, xdi
  lea xdi, [xdi + 4*xbx]
  invoke ScalePixels, addr [xsi].TableTile, [xsi].pTable, TABLE_SIZEX, TABLE_SIZEX, TABLE_SIZEY, $CReal4(0.0), $CReal4(0.0), [xsi].r4Scale, [xsi].r4OffX, [xsi].r4OffY, TRUE
  OCall xsi.ScaleFar, addr [xsi].TableTile, [xsi].pDepth, TABLE_SIZEX, TABLE_SIZEX, TABLE_SIZEY, 0, 0

  ;Lay the table over the space
  m2z [xsi].sdClipL
  m2z [xsi].sdClipT
  m2m [xsi].sdClipR, dWide, eax
  m2m [xsi].sdClipB, dTall, eax
  .if $32($OCall(xsi.ClipTile, addr [xsi].TableTile)) != FALSE
    .while TRUE
      mov eax, [xsi].sdY0
      .break .if SDWORD ptr eax >= [xsi].sdY1
      mov ecx, eax
      imul eax, dWide
      add eax, [xsi].sdX0
      mov xdx, [xsi].pBase
      lea xdx, [xdx + 4*xax]
      sub ecx, [xsi].TableTile.sdTop
      imul ecx, [xsi].TableTile.dWide
      add ecx, [xsi].sdX0
      sub ecx, [xsi].TableTile.sdLeft
      mov xbx, [xsi].TableTile.pPix
      lea xbx, [xbx + 4*xcx]
      mov ecx, [xsi].sdX1
      sub ecx, [xsi].sdX0
      pxor xmm5, xmm5
      .while ecx != 0
        movzx eax, BYTE ptr [xbx + 3]
        xor eax, 0FFh                                   ;Free part of the pixel
        lea eax, [xax + 1]
        movd xmm1, eax
        pshuflw xmm1, xmm1, 0
        movd xmm0, DWORD ptr [xdx]
        punpcklbw xmm0, xmm5
        pmullw xmm0, xmm1
        psrlw xmm0, 8
        packuswb xmm0, xmm0
        movd xmm1, DWORD ptr [xbx]
        paddusb xmm0, xmm1
        movd DWORD ptr [xdx], xmm0
        add xbx, 4
        add xdx, 4
        dec ecx
      .endw
      inc [xsi].sdY0
    .endw
  .endif

  ;Lamps
  mov dIndex, 0
  .while dIndex < LAMP_COUNT
    imul eax, dIndex, sizeof VIEWTILE
    lea xcx, [xsi + xax].$Obj(PinView).Lamps
    mov pLayer, xcx
    mov [xcx].VIEWTILE.pPix, xdi
    m2z [xcx].VIEWTILE.pFar
    mov eax, [xcx].VIEWTILE.dWide
    imul eax, [xcx].VIEWTILE.dTall
    lea xdi, [xdi + 4*xax]
    imul eax, dIndex, sizeof PINLAYER
    lea xbx, PinLamps
    add xbx, xax
    cvtsi2ss xmm0, [xbx].PINLAYER.dLeft
    movss r4L, xmm0
    cvtsi2ss xmm0, [xbx].PINLAYER.dTop
    movss r4T, xmm0
    imul eax, [xbx].PINLAYER.dFromY, 1360
    add eax, [xbx].PINLAYER.dFromX
    mov xcx, [xsi].pLampPix
    lea xcx, [xcx + 4*xax]
    mov pFrom, xcx
    invoke ScalePixels, pLayer, pFrom, 1360, [xbx].PINLAYER.dWidth, [xbx].PINLAYER.dHigh, r4L, r4T, [xsi].r4Scale, [xsi].r4OffX, [xsi].r4OffY, FALSE
    inc dIndex
  .endw

  ;Moving parts
  lea xax, [xsi].Parts
  mov pLayer, xax
  mov dIndex, 0
  .while dIndex < PART_COUNT
    imul eax, dIndex, sizeof PINLAYER
    lea xbx, PinParts
    add xbx, xax
    cvtsi2ss xmm0, [xbx].PINLAYER.dLeft
    movss r4L, xmm0
    cvtsi2ss xmm0, [xbx].PINLAYER.dTop
    movss r4T, xmm0
    mov dNumber, 0
    .while TRUE
      mov eax, dNumber
      .break .if eax >= [xbx].PINLAYER.dFrames
      imul eax, [xbx].PINLAYER.dHigh
      add eax, [xbx].PINLAYER.dFromY
      imul eax, eax, PARTS_SIZEX
      add eax, [xbx].PINLAYER.dFromX
      mov xcx, [xsi].pPartPix
      lea xcx, [xcx + 4*xax]
      mov pFrom, xcx
      mov xcx, [xsi].pPartDepth
      lea xcx, [xcx + 4*xax]
      mov pFromFar, xcx
      mov xcx, pLayer
      mov eax, [xcx].VIEWTILE.dWide
      imul eax, [xcx].VIEWTILE.dTall
      mov [xcx].VIEWTILE.pPix, xdi
      lea xdi, [xdi + 4*xax]
      mov [xcx].VIEWTILE.pFar, xdi
      lea xdi, [xdi + 4*xax]
      invoke ScalePixels, pLayer, pFrom, PARTS_SIZEX, [xbx].PINLAYER.dWidth, [xbx].PINLAYER.dHigh, r4L, r4T, [xsi].r4Scale, [xsi].r4OffX, [xsi].r4OffY, TRUE
      OCall xsi.ScaleFar, pLayer, pFromFar, PARTS_SIZEX, [xbx].PINLAYER.dWidth, [xbx].PINLAYER.dHigh, [xbx].PINLAYER.dLeft, [xbx].PINLAYER.dTop

      ;Mark the pixels that differ from the table
      m2z [xsi].sdClipL
      m2z [xsi].sdClipT
      m2m [xsi].sdClipR, dWide, eax
      m2m [xsi].sdClipB, dTall, eax
      .if $32($OCall(xsi.ClipTile, pLayer)) != FALSE
        mov eax, [xsi].sdY0
        .while SDWORD ptr eax < [xsi].sdY1
          mov ecx, eax
          imul eax, dWide
          add eax, [xsi].sdX0
          mov xdx, [xsi].pBase
          lea xdx, [xdx + 4*xax]
          mov pSame, xdx
          mov xdx, pLayer
          sub ecx, [xdx].VIEWTILE.sdTop
          imul ecx, [xdx].VIEWTILE.dWide
          add ecx, [xsi].sdX0
          sub ecx, [xdx].VIEWTILE.sdLeft
          mov xdx, [xdx].VIEWTILE.pPix
          lea xdx, [xdx + 4*xcx]
          mov ecx, [xsi].sdX1
          sub ecx, [xsi].sdX0
          .while ecx != 0
            mov BYTE ptr [xdx + 3], 0
            mov xax, pSame
            movd xmm0, DWORD ptr [xax]
            mov eax, 00FFFFFFh                          ;Without the fourth byte
            movd xmm2, eax
            movd xmm1, DWORD ptr [xdx]
            pand xmm0, xmm2
            movdqa xmm2, xmm0
            psubusb xmm0, xmm1
            psubusb xmm1, xmm2
            por xmm0, xmm1                              ;Difference
            movd eax, xmm0
            .if eax & 00FCFCFCh                         ;More than 3 steps
              mov BYTE ptr [xdx + 3], 255
            .endif
            add xdx, 4
            add pSame, 4
            dec ecx
          .endw
          inc [xsi].sdY0
          mov eax, [xsi].sdY0
        .endw
      .endif
      add pLayer, sizeof VIEWTILE
      inc dNumber
    .endw
    inc dIndex
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.ClipTile
; Purpose:    Find the common part of a tile and of the rectangle that is drawn.
; Arguments:  Arg1: -> VIEWTILE.
; Return:     eax = TRUE if there is one, sdX0, sdY0, sdX1, sdY1.

Method PinView.ClipTile, uses xsi, pTile:POINTER
  SetObject xsi
  ?mov xdx, pTile
  mov eax, [xdx].VIEWTILE.sdLeft
  mov ecx, eax
  add ecx, [xdx].VIEWTILE.dWide
  .if SDWORD ptr eax < [xsi].sdClipL
    mov eax, [xsi].sdClipL
  .endif
  .if SDWORD ptr ecx > [xsi].sdClipR
    mov ecx, [xsi].sdClipR
  .endif
  mov [xsi].sdX0, eax
  mov [xsi].sdX1, ecx
  .if SDWORD ptr eax >= ecx
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xdx].VIEWTILE.sdTop
  mov ecx, eax
  add ecx, [xdx].VIEWTILE.dTall
  .if SDWORD ptr eax < [xsi].sdClipT
    mov eax, [xsi].sdClipT
  .endif
  .if SDWORD ptr ecx > [xsi].sdClipB
    mov ecx, [xsi].sdClipB
  .endif
  mov [xsi].sdY0, eax
  mov [xsi].sdY1, ecx
  .if SDWORD ptr eax >= ecx
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Compose
; Purpose:    Draw a rectangle: table, moving parts, light of the lamps.
; Arguments:  Arg1: Left.
;             Arg2: Top.
;             Arg3: Right, not included.
;             Arg4: Bottom, not included.
; Return:     Nothing.

TileRow macro                                           ;;xdi -> picture, xdx -> tile xbx, both at sdX0, sdY0. ecx = pixels
  mov eax, [xsi].sdY0
  mov ecx, eax
  imul eax, [xsi].dSizeX
  add eax, [xsi].sdX0
  mov xdi, [xsi].pPixels
  lea xdi, [xdi + 4*xax]
  sub ecx, [xbx].VIEWTILE.sdTop
  imul ecx, [xbx].VIEWTILE.dWide
  add ecx, [xsi].sdX0
  sub ecx, [xbx].VIEWTILE.sdLeft
  mov xdx, [xbx].VIEWTILE.pPix
  lea xdx, [xdx + 4*xcx]
  mov ecx, [xsi].sdX1
  sub ecx, [xsi].sdX0
endm

Method PinView.Compose, uses xbx xdi xsi, sdLeft:SDWORD, sdTop:SDWORD, sdRight:SDWORD, sdBottom:SDWORD
  local dIndex:DWORD, Whole:VIEWTILE

  SetObject xsi
  m2m [xsi].sdClipL, sdLeft, eax
  m2m [xsi].sdClipT, sdTop, eax
  m2m [xsi].sdClipR, sdRight, eax
  m2m [xsi].sdClipB, sdBottom, eax
  m2z Whole.sdLeft
  m2z Whole.sdTop
  m2m Whole.dWide, [xsi].dSizeX, eax
  m2m Whole.dTall, [xsi].dSizeY, eax
  m2m Whole.pPix, [xsi].pBase, xax
  .if $32($OCall(xsi.ClipTile, addr Whole)) == FALSE
    ExitMethod
  .endif
  m2m [xsi].sdClipL, [xsi].sdX0, eax
  m2m [xsi].sdClipT, [xsi].sdY0, eax
  m2m [xsi].sdClipR, [xsi].sdX1, eax
  m2m [xsi].sdClipB, [xsi].sdY1, eax
  lea xbx, Whole
  mov eax, [xsi].sdY0
  .while SDWORD ptr eax < [xsi].sdY1
    TileRow
    .while ecx >= 4
      movdqu xmm0, OWORD ptr [xdx]
      movdqu OWORD ptr [xdi], xmm0
      add xdx, 16
      add xdi, 16
      sub ecx, 4
    .endw
    .while ecx != 0
      mov eax, [xdx]
      mov [xdi], eax
      add xdx, 4
      add xdi, 4
      dec ecx
    .endw
    inc [xsi].sdY0
    mov eax, [xsi].sdY0
  .endw

  ;Moving parts
  mov dIndex, 0
  .while dIndex < PART_COUNT
    mov ecx, dIndex
    mov eax, [xsi + 4*xcx].$Obj(PinView).dPart
    .if eax != 0
      dec eax                                           ;Picture 0 is in the table
      add eax, [xsi + 4*xcx].$Obj(PinView).dPartFirst
      imul eax, eax, sizeof VIEWTILE
      lea xbx, [xsi + xax].$Obj(PinView).Parts
      .if $32($OCall(xsi.ClipTile, xbx)) != FALSE
        mov eax, [xsi].sdY0
        .while SDWORD ptr eax < [xsi].sdY1
          TileRow
          .while ecx != 0
            mov eax, [xdx]
            .if eax & 0FF000000h
              mov [xdi], eax
            .endif
            add xdx, 4
            add xdi, 4
            dec ecx
          .endw
          inc [xsi].sdY0
          mov eax, [xsi].sdY0
        .endw
      .endif
    .endif
    inc dIndex
  .endw

  ;Lamps
  mov dIndex, 0
  .while dIndex < LAMP_COUNT
    mov ecx, dIndex
    .if [xsi + 4*xcx].$Obj(PinView).dLevel != 0
      imul eax, ecx, sizeof VIEWTILE
      lea xbx, [xsi + xax].$Obj(PinView).Lamps
      .if $32($OCall(xsi.ClipTile, xbx)) != FALSE
        mov ecx, dIndex
        movd xmm4, [xsi + 4*xcx].$Obj(PinView).dLevel
        pshuflw xmm4, xmm4, 0
        punpcklqdq xmm4, xmm4
        pxor xmm5, xmm5
        mov eax, [xsi].sdY0
        .while SDWORD ptr eax < [xsi].sdY1
          TileRow
          .while ecx >= 4
            movdqu xmm0, OWORD ptr [xdx]
            movdqa xmm1, xmm0
            punpcklbw xmm0, xmm5
            punpckhbw xmm1, xmm5
            pmullw xmm0, xmm4
            pmullw xmm1, xmm4
            psrlw xmm0, 8
            psrlw xmm1, 8
            packuswb xmm0, xmm1
            movdqu xmm1, OWORD ptr [xdi]
            paddusb xmm0, xmm1
            movdqu OWORD ptr [xdi], xmm0
            add xdx, 16
            add xdi, 16
            sub ecx, 4
          .endw
          .while ecx != 0
            movd xmm0, DWORD ptr [xdx]
            punpcklbw xmm0, xmm5
            pmullw xmm0, xmm4
            psrlw xmm0, 8
            packuswb xmm0, xmm0
            movd xmm1, DWORD ptr [xdi]
            paddusb xmm0, xmm1
            movd DWORD ptr [xdi], xmm0
            add xdx, 4
            add xdi, 4
            dec ecx
          .endw
          inc [xsi].sdY0
          mov eax, [xsi].sdY0
        .endw
      .endif
    .endif
    inc dIndex
  .endw
  OCall xsi.Shrink
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Shrink
; Purpose:    Copy the drawn rectangle to the small picture: average of 4 x 4 pixels.
; Arguments:  None.
; Return:     Nothing.

Method PinView.Shrink, uses xbx xdi xsi
  local dRow:DWORD, dEndX:DWORD, dEndY:DWORD, dBegin:DWORD

  SetObject xsi
  mov eax, [xsi].sdClipT
  shr eax, 2
  mov dRow, eax
  mov eax, [xsi].sdClipL
  shr eax, 2
  mov dBegin, eax
  mov eax, [xsi].sdClipR
  add eax, 3
  shr eax, 2
  .if eax > [xsi].dLessX
    mov eax, [xsi].dLessX
  .endif
  mov dEndX, eax
  mov eax, [xsi].sdClipB
  add eax, 3
  shr eax, 2
  .if eax > [xsi].dLessY
    mov eax, [xsi].dLessY
  .endif
  mov dEndY, eax
  mov eax, dRow
  .while eax < dEndY
    mov ecx, eax
    imul ecx, [xsi].dLessX
    add ecx, dBegin
    mov xdi, [xsi].pLess
    lea xdi, [xdi + 4*xcx]
    shl eax, 2
    imul eax, [xsi].dSizeX
    mov ecx, dBegin
    lea eax, [xax + 4*xcx]
    mov xdx, [xsi].pPixels
    lea xdx, [xdx + 4*xax]
    mov eax, [xsi].dSizeX
    shl eax, 2                                          ;Bytes per row
    lea xbx, [xax + 2*xax]                              ;Three rows
    .while ecx < dEndX
      movdqu xmm0, OWORD ptr [xdx]
      movdqu xmm1, OWORD ptr [xdx + xax]
      pavgb xmm0, xmm1
      movdqu xmm1, OWORD ptr [xdx + 2*xax]
      movdqu xmm2, OWORD ptr [xdx + xbx]
      pavgb xmm1, xmm2
      pavgb xmm0, xmm1
      pshufd xmm1, xmm0, 01001110b
      pavgb xmm0, xmm1
      pshufd xmm1, xmm0, 01b
      pavgb xmm0, xmm1
      movd DWORD ptr [xdi], xmm0
      add xdi, 4
      add xdx, 16
      inc ecx
    .endw
    inc dRow
    mov eax, dRow
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.ComposeFar
; Purpose:    Calculate the distances of the whole table with its moving parts.
; Arguments:  None.
; Return:     Nothing.
; Note:       Only the places of the moving parts are changed.

Method PinView.ComposeFar, uses xbx xdi xsi
  local dIndex:DWORD, bCopy:DWORD

  SetObject xsi
  m2m [xsi].sdClipL, [xsi].TableTile.sdLeft, eax
  add eax, [xsi].TableTile.dWide
  mov [xsi].sdClipR, eax
  m2m [xsi].sdClipT, [xsi].TableTile.sdTop, eax
  add eax, [xsi].TableTile.dTall
  mov [xsi].sdClipB, eax
  mov bCopy, FALSE                                      ;First the table under all parts, then the parts
  .while bCopy < 2
    mov dIndex, 0
    .while dIndex < PART_COUNT
      mov ecx, dIndex
      mov eax, [xsi + 4*xcx].$Obj(PinView).dPart
      .if eax != 0 || bCopy == FALSE
        .if eax != 0
          dec eax
        .endif
        add eax, [xsi + 4*xcx].$Obj(PinView).dPartFirst
        imul eax, eax, sizeof VIEWTILE
        lea xbx, [xsi + xax].$Obj(PinView).Parts
        .if $32($OCall(xsi.ClipTile, xbx)) != FALSE
          .while TRUE
            mov eax, [xsi].sdY0
            .break .if SDWORD ptr eax >= [xsi].sdY1
            sub eax, [xsi].TableTile.sdTop
            imul eax, [xsi].TableTile.dWide
            add eax, [xsi].sdX0
            sub eax, [xsi].TableTile.sdLeft
            mov xdi, [xsi].pFarNow
            lea xdi, [xdi + 4*xax]
            .if bCopy == FALSE
              mov xdx, [xsi].TableTile.pFar
              lea xdx, [xdx + 4*xax]
              mov ecx, [xsi].sdX1
              sub ecx, [xsi].sdX0
              .while ecx != 0
                mov eax, [xdx]
                mov [xdi], eax
                add xdx, 4
                add xdi, 4
                dec ecx
              .endw
            .else
              mov ecx, [xsi].sdY0
              sub ecx, [xbx].VIEWTILE.sdTop
              imul ecx, [xbx].VIEWTILE.dWide
              add ecx, [xsi].sdX0
              sub ecx, [xbx].VIEWTILE.sdLeft
              mov eax, ecx
              mov ecx, [xsi].sdX1
              sub ecx, [xsi].sdX0
              .while ecx != 0
                mov xdx, [xbx].VIEWTILE.pPix
                .if BYTE ptr [xdx + 4*xax + 3] != 0
                  mov xdx, [xbx].VIEWTILE.pFar
                  movss xmm0, REAL4 ptr [xdx + 4*xax]
                  movss REAL4 ptr [xdi], xmm0
                .endif
                inc eax
                add xdi, 4
                dec ecx
              .endw
            .endif
            inc [xsi].sdY0
          .endw
        .endif
      .endif
      inc dIndex
    .endw
    inc bCopy
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Darken
; Purpose:    Make the whole picture darker. It is a background for texts.
; Arguments:  None.
; Return:     Nothing.

Method PinView.Darken, uses xsi
  SetObject xsi
  mov ecx, [xsi].dSizeX
  imul ecx, [xsi].dSizeY
  mov xdx, [xsi].pPixels
  mov eax, 3F3F3F3Fh
  movd xmm1, eax
  mov eax, 0003060Ch                                    ;A little blue is added
  movd xmm2, eax
  .while ecx != 0
    movd xmm0, DWORD ptr [xdx]
    psrlw xmm0, 2
    pand xmm0, xmm1
    paddusb xmm0, xmm2
    movd DWORD ptr [xdx], xmm0
    add xdx, 4
    dec ecx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.SetLamp
; Purpose:    Set the brightness of a lamp.
; Arguments:  Arg1: LAMP_xxx.
;             Arg2: 0..256.
; Return:     Nothing.

Method PinView.SetLamp, uses xsi, dLamp:DWORD, dValue:DWORD
  SetObject xsi
  mov ecx, dLamp
  mov eax, dValue
  .if eax != [xsi + 4*xcx].$Obj(PinView).dLevel
    mov [xsi + 4*xcx].$Obj(PinView).dLevel, eax
    mov [xsi + 4*xcx].$Obj(PinView).bLamp, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.SetPart
; Purpose:    Choose the picture of a moving part.
; Arguments:  Arg1: PART_xxx.
;             Arg2: Number of the picture, 0 = at rest.
; Return:     Nothing.

Method PinView.SetPart, uses xsi, dNumber:DWORD, dValue:DWORD
  SetObject xsi
  mov ecx, dNumber
  mov eax, dValue
  .if eax != [xsi + 4*xcx].$Obj(PinView).dPart
    mov [xsi + 4*xcx].$Obj(PinView).dPart, eax
    mov [xsi + 4*xcx].$Obj(PinView).bPart, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.DrawChanges
; Purpose:    Draw what has changed since the last picture, without the ball.
; Arguments:  None.
; Return:     Nothing.

DrawTile macro                                          ;;xdi -> tile
  mov eax, [xdi].VIEWTILE.sdLeft
  add eax, [xdi].VIEWTILE.dWide
  mov sdRight, eax
  mov ecx, [xdi].VIEWTILE.sdTop
  add ecx, [xdi].VIEWTILE.dTall
  mov sdBottom, ecx
  OCall xsi.Compose, [xdi].VIEWTILE.sdLeft, [xdi].VIEWTILE.sdTop, sdRight, sdBottom
endm

Method PinView.DrawChanges, uses xbx xdi xsi
  local sdRight:SDWORD, sdBottom:SDWORD, bFar:DWORD

  SetObject xsi
  .if [xsi].bAll != FALSE
    mov eax, [xsi].TableTile.dWide
    imul eax, [xsi].TableTile.dTall
    shl eax, 2
    invoke MemClone, [xsi].pFarNow, [xsi].TableTile.pFar, eax
  .endif
  mov eax, [xsi].bAll
  mov bFar, eax
  xor ebx, ebx
  .while ebx < PART_COUNT
    mov eax, [xsi + 4*xbx].$Obj(PinView).bPart
    or bFar, eax
    inc ebx
  .endw
  .if bFar != FALSE
    OCall xsi.ComposeFar
  .endif
  .if [xsi].bAll != FALSE
    OCall xsi.Compose, 0, 0, [xsi].dSizeX, [xsi].dSizeY
  .elseif [xsi].bBallDrawn != FALSE
    OCall xsi.Compose, [xsi].sdBallL, [xsi].sdBallT, [xsi].sdBallR, [xsi].sdBallB
  .endif
  mov [xsi].bBallDrawn, FALSE
  xor ebx, ebx
  .while ebx < PART_COUNT
    .if [xsi + 4*xbx].$Obj(PinView).bPart != FALSE && [xsi].bAll == FALSE
      imul eax, [xsi + 4*xbx].$Obj(PinView).dPartFirst, sizeof VIEWTILE
      lea xdi, [xsi + xax].$Obj(PinView).Parts
      DrawTile
    .endif
    mov [xsi + 4*xbx].$Obj(PinView).bPart, FALSE
    inc ebx
  .endw
  xor ebx, ebx
  .while ebx < LAMP_COUNT
    .if [xsi + 4*xbx].$Obj(PinView).bLamp != FALSE && [xsi].bAll == FALSE
      imul eax, ebx, sizeof VIEWTILE
      lea xdi, [xsi + xax].$Obj(PinView).Lamps
      DrawTile
    .endif
    mov [xsi + 4*xbx].$Obj(PinView).bLamp, FALSE
    inc ebx
  .endw
  mov [xsi].bAll, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.Shade
; Purpose:    Follow a ray to the ball and find the color that it shows.
; Arguments:  None. r4OX, r4OY, r4OZ, r4DX, r4DY, r4DZ describe the ray, r4BX, r4BY and r4BZ the ball.
; Return:     eax = TRUE if the ray hits the ball: r4Far, r4Blue, r4Green, r4Red.

Method PinView.Shade, uses xsi
  local r4PX:REAL4, r4PY:REAL4, r4PZ:REAL4, r4Along:REAL4, r4QX:REAL4, r4QY:REAL4, r4QZ:REAL4, r4Miss:REAL4
  local r4NX:REAL4, r4NY:REAL4, r4NZ:REAL4, r4RX:REAL4, r4RY:REAL4, r4RZ:REAL4, r4HX:REAL4, r4HY:REAL4, r4HZ:REAL4
  local r4Way:REAL4, r4Deep:REAL4, r4SX:REAL4, r4SY:REAL4, r4Dark:REAL4

  SetObject xsi
  ;Nearest place of the ray to the middle of the ball
  ;r4PX = r4BX - r4OX
  movss xmm0, [xsi].r4BX
  subss xmm0, [xsi].r4OX
  movss r4PX, xmm0
  ;r4PY = r4BY - r4OY
  movss xmm0, [xsi].r4BY
  subss xmm0, [xsi].r4OY
  movss r4PY, xmm0
  ;r4PZ = r4BZ - r4OZ
  movss xmm0, [xsi].r4BZ
  subss xmm0, [xsi].r4OZ
  movss r4PZ, xmm0
  ;r4Along = r4PX*r4DX + r4PY*r4DY + r4PZ*r4DZ
  movss xmm0, r4PX
  mulss xmm0, [xsi].r4DX
  movss xmm1, r4PY
  mulss xmm1, [xsi].r4DY
  addss xmm0, xmm1
  movss xmm1, r4PZ
  mulss xmm1, [xsi].r4DZ
  addss xmm0, xmm1
  movss r4Along, xmm0
  ;r4QX = r4Along*r4DX - r4PX
  movss xmm0, r4Along
  mulss xmm0, [xsi].r4DX
  subss xmm0, r4PX
  movss r4QX, xmm0
  ;r4QY = r4Along*r4DY - r4PY
  movss xmm0, r4Along
  mulss xmm0, [xsi].r4DY
  subss xmm0, r4PY
  movss r4QY, xmm0
  ;r4QZ = r4Along*r4DZ - r4PZ
  movss xmm0, r4Along
  mulss xmm0, [xsi].r4DZ
  subss xmm0, r4PZ
  movss r4QZ, xmm0
  ;r4Miss = r4BallR*r4BallR - (r4QX*r4QX + r4QY*r4QY + r4QZ*r4QZ)
  movss xmm0, r4BallR
  mulss xmm0, r4BallR
  movss xmm1, r4QX
  mulss xmm1, r4QX
  movss xmm2, r4QY
  mulss xmm2, r4QY
  addss xmm1, xmm2
  movss xmm2, r4QZ
  mulss xmm2, r4QZ
  addss xmm1, xmm2
  subss xmm0, xmm1
  movss r4Miss, xmm0
  ;If r4Miss <= 0
  movss xmm0, $CReal4(0.0)
  comiss xmm0, r4Miss
  .if !CARRY?
    xor eax, eax
    ExitMethod
  .endif
  ;r4Way = sqrt(r4Miss)
  movss xmm0, r4Miss
  sqrtss xmm0, xmm0
  movss r4Way, xmm0
  ;If r4Along < r4Way
  movss xmm0, r4Along
  comiss xmm0, r4Way
  .if CARRY?
    xor eax, eax                                        ;The ball is behind the start
    ExitMethod
  .endif
  ;Direction from the middle to the hit place
  ;r4NX = (r4QX - r4Way*r4DX)/r4BallR
  movss xmm0, r4QX
  movss xmm1, r4Way
  mulss xmm1, [xsi].r4DX
  subss xmm0, xmm1
  divss xmm0, r4BallR
  movss r4NX, xmm0
  ;r4NY = (r4QY - r4Way*r4DY)/r4BallR
  movss xmm0, r4QY
  movss xmm1, r4Way
  mulss xmm1, [xsi].r4DY
  subss xmm0, xmm1
  divss xmm0, r4BallR
  movss r4NY, xmm0
  ;r4NZ = (r4QZ - r4Way*r4DZ)/r4BallR
  movss xmm0, r4QZ
  movss xmm1, r4Way
  mulss xmm1, [xsi].r4DZ
  subss xmm0, xmm1
  divss xmm0, r4BallR
  movss r4NZ, xmm0
  ;r4HX = r4BX + r4NX*r4BallR
  movss xmm0, r4NX
  mulss xmm0, r4BallR
  addss xmm0, [xsi].r4BX
  movss r4HX, xmm0
  ;r4HY = r4BY + r4NY*r4BallR
  movss xmm0, r4NY
  mulss xmm0, r4BallR
  addss xmm0, [xsi].r4BY
  movss r4HY, xmm0
  ;r4HZ = r4BZ + r4NZ*r4BallR
  movss xmm0, r4NZ
  mulss xmm0, r4BallR
  addss xmm0, [xsi].r4BZ
  movss r4HZ, xmm0
  ;r4Far = (r4HY - r4VwCamY)*r4VwFwdY + (r4HZ - r4VwCamZ)*r4VwFwdZ
  movss xmm0, r4HY
  subss xmm0, r4VwCamY
  mulss xmm0, r4VwFwdY
  movss xmm1, r4HZ
  subss xmm1, r4VwCamZ
  mulss xmm1, r4VwFwdZ
  addss xmm0, xmm1
  movss [xsi].r4Far, xmm0
  ;Reflected ray
  ;r4Way = 2*(r4DX*r4NX + r4DY*r4NY + r4DZ*r4NZ)
  movss xmm0, [xsi].r4DX
  mulss xmm0, r4NX
  movss xmm1, [xsi].r4DY
  mulss xmm1, r4NY
  addss xmm0, xmm1
  movss xmm1, [xsi].r4DZ
  mulss xmm1, r4NZ
  addss xmm0, xmm1
  mulss xmm0, $CReal4(2.0)
  movss r4Way, xmm0
  ;r4RX = r4DX - r4Way*r4NX
  movss xmm0, [xsi].r4DX
  movss xmm1, r4Way
  mulss xmm1, r4NX
  subss xmm0, xmm1
  movss r4RX, xmm0
  ;r4RY = r4DY - r4Way*r4NY
  movss xmm0, [xsi].r4DY
  movss xmm1, r4Way
  mulss xmm1, r4NY
  subss xmm0, xmm1
  movss r4RY, xmm0
  ;r4RZ = r4DZ - r4Way*r4NZ
  movss xmm0, [xsi].r4DZ
  movss xmm1, r4Way
  mulss xmm1, r4NZ
  subss xmm0, xmm1
  movss r4RZ, xmm0
  m2m r4Dark, r4MtOne, eax
  ;If r4RZ < -0.02
  movss xmm0, r4RZ
  comiss xmm0, $CReal4(-0.02)
  .if CARRY?
    ;It goes down to the table
    ;r4Way = max(-r4HZ/r4RZ, 0)
    movss xmm0, r4HZ
    xorps xmm0, OWORD ptr Mt16Sign
    divss xmm0, r4RZ
    maxss xmm0, $CReal4(0.0)
    movss r4Way, xmm0
    ;r4HX = r4HX + r4Way*r4RX
    movss xmm0, r4Way
    mulss xmm0, r4RX
    addss xmm0, r4HX
    movss r4HX, xmm0
    ;r4HY = r4HY + r4Way*r4RY
    movss xmm0, r4Way
    mulss xmm0, r4RY
    addss xmm0, r4HY
    movss r4HY, xmm0
    ;The ball itself makes the table dark there: part of the sky that it covers
    ;r4PX = r4HX - r4BX
    movss xmm0, r4HX
    subss xmm0, [xsi].r4BX
    movss r4PX, xmm0
    ;r4PY = r4HY - r4BY
    movss xmm0, r4HY
    subss xmm0, [xsi].r4BY
    movss r4PY, xmm0
    ;r4Way = r4BallR/sqrt(r4PX*r4PX + r4PY*r4PY + max(r4BZ*r4BZ, r4BallR*r4BallR))
    movss xmm0, r4BallR
    movss xmm1, r4PX
    mulss xmm1, r4PX
    movss xmm2, r4PY
    mulss xmm2, r4PY
    addss xmm1, xmm2
    movss xmm2, [xsi].r4BZ
    mulss xmm2, [xsi].r4BZ
    movss xmm3, r4BallR
    mulss xmm3, r4BallR
    maxss xmm2, xmm3
    addss xmm1, xmm2
    sqrtss xmm1, xmm1
    divss xmm0, xmm1
    movss r4Way, xmm0
    ;r4Dark = 1 - 0.9*r4Way*r4Way*r4Way
    movss xmm0, $CReal4(1.0)
    movss xmm1, $CReal4(0.9)
    mulss xmm1, r4Way
    mulss xmm1, r4Way
    mulss xmm1, r4Way
    subss xmm0, xmm1
    movss r4Dark, xmm0
    ;If abs(r4HX - 5) < 5
    movss xmm0, r4HX
    subss xmm0, $CReal4(5.0)
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(5.0)
    .if CARRY?
      ;If abs(r4HY - 10) < 10
      movss xmm0, r4HY
      subss xmm0, $CReal4(10.0)
      andps xmm0, OWORD ptr Mt16Abs
      comiss xmm0, $CReal4(10.0)
      .if CARRY?
      ;Place in the picture
      ;r4Deep = (r4HY - r4VwCamY)*r4VwFwdY - r4VwCamZ*r4VwFwdZ
      movss xmm0, r4HY
      subss xmm0, r4VwCamY
      mulss xmm0, r4VwFwdY
      movss xmm1, r4VwCamZ
      mulss xmm1, r4VwFwdZ
      subss xmm0, xmm1
      movss r4Deep, xmm0
      ;r4SX = ((r4VwMidX + r4VwFocus*(r4HX - r4VwCamX)/r4Deep)*r4Scale + r4OffX)*0.25
      movss xmm0, r4HX
      subss xmm0, r4VwCamX
      mulss xmm0, r4VwFocus
      divss xmm0, r4Deep
      addss xmm0, r4VwMidX
      mulss xmm0, [xsi].r4Scale
      addss xmm0, [xsi].r4OffX
      mulss xmm0, $CReal4(0.25)
      movss r4SX, xmm0
      ;r4SY = ((r4VwMidY - r4VwFocus*((r4HY - r4VwCamY)*r4VwUpY - r4VwCamZ*r4VwUpZ)/r4Deep)*r4Scale + r4OffY)*0.25
      movss xmm0, r4VwMidY
      movss xmm1, r4HY
      subss xmm1, r4VwCamY
      mulss xmm1, r4VwUpY
      movss xmm2, r4VwCamZ
      mulss xmm2, r4VwUpZ
      subss xmm1, xmm2
      mulss xmm1, r4VwFocus
      divss xmm1, r4Deep
      subss xmm0, xmm1
      mulss xmm0, [xsi].r4Scale
      addss xmm0, [xsi].r4OffY
      mulss xmm0, $CReal4(0.25)
      movss r4SY, xmm0
      cvttss2si eax, r4SX
      cvttss2si ecx, r4SY
      .if eax < [xsi].dLessX && ecx < [xsi].dLessY
        imul ecx, [xsi].dLessX
        add ecx, eax
        mov xax, [xsi].pLess
        mov eax, [xax + 4*xcx]
        jmp @@Color
      .endif
      .endif
    .endif
    movss xmm0, $CReal4(0.0)
    movss r4RZ, xmm0
  .endif

  ;Surroundings
  fld r4RX
  fld r4RY
  fpatan                                                ;Angle around the vertical axis, 0 = away from the player
  fmul r4VwTurn
  fstp r4SX
  ;r4Way = sqrt(r4RX*r4RX + r4RY*r4RY)
  movss xmm0, r4RX
  mulss xmm0, r4RX
  movss xmm1, r4RY
  mulss xmm1, r4RY
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  movss r4Way, xmm0
  fld r4RZ
  fld r4Way
  fpatan
  fmul r4VwTurn
  fstp r4SY
  ;r4SX = (r4SX + 0.5)*1023.99
  movss xmm0, r4SX
  addss xmm0, $CReal4(0.5)
  mulss xmm0, $CReal4(1023.99)
  movss r4SX, xmm0
  ;r4SY = (0.25 - r4SY)*1023.99
  movss xmm0, $CReal4(0.25)
  subss xmm0, r4SY
  mulss xmm0, $CReal4(1023.99)
  movss r4SY, xmm0
  cvttss2si eax, r4SX
  cvttss2si ecx, r4SY
  and eax, AROUND_SIZEX - 1
  and ecx, AROUND_SIZEY - 1
  shl ecx, 10                                           ;AROUND_SIZEX pixels per row
  add ecx, eax
  mov xax, [xsi].pAround
  mov eax, [xax + 4*xcx]

@@Color:
  movd xmm3, eax
  pxor xmm5, xmm5
  punpcklbw xmm3, xmm5
  punpcklwd xmm3, xmm5
  cvtdq2ps xmm3, xmm3
  movss r4PX, xmm3
  shufps xmm3, xmm3, 00111001b
  movss r4PY, xmm3
  shufps xmm3, xmm3, 00111001b
  movss r4PZ, xmm3
  ;r4Dark = r4Dark*0.95  (chrome)
  movss xmm0, r4Dark
  mulss xmm0, $CReal4(0.95)
  movss r4Dark, xmm0
  ;r4Blue = r4PX*r4Dark
  movss xmm0, r4PX
  mulss xmm0, r4Dark
  movss [xsi].r4Blue, xmm0
  ;r4Green = r4PY*r4Dark
  movss xmm0, r4PY
  mulss xmm0, r4Dark
  movss [xsi].r4Green, xmm0
  ;r4Red = r4PZ*r4Dark
  movss xmm0, r4PZ
  mulss xmm0, r4Dark
  movss [xsi].r4Red, xmm0
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinView.DrawBall
; Purpose:    Draw the ball with its shadow and its reflection in the table.
; Arguments:  Arg1: -> PinTable.
; Return:     Nothing.

Method PinView.DrawBall, uses xbx xdi xsi, pBalls:POINTER
  local dFirst:DWORD, dCount:DWORD, dRays:DWORD, sdX:SDWORD, sdY:SDWORD, r4Deep:REAL4, r4Radius:REAL4, r4Radius2:REAL4
  local r4L:REAL4, r4T:REAL4, r4R:REAL4, r4B:REAL4, r4MidX:REAL4, r4MidY:REAL4, r4Inv:REAL4
  local r4SX:REAL4, r4SY:REAL4, r4A:REAL4, r4U:REAL4, r4VY:REAL4, r4VZ:REAL4, r4Z:REAL4, r4PX:REAL4, r4PY:REAL4, r4PZ:REAL4
  local r4GX:REAL4, r4GY:REAL4, r4GZ:REAL4, r4Dist:REAL4, r4Shadow:REAL4, r4Dot:REAL4, r4Len:REAL4
  local r4Hits:REAL4, r4SumB:REAL4, r4SumG:REAL4, r4SumR:REAL4, r4RayInv:REAL4, bChange:DWORD, pPix:POINTER, pFar:POINTER
  local r4OldB:REAL4, r4OldG:REAL4, r4OldR:REAL4, dRay:DWORD, r4MidZ:REAL4, r4High:REAL4

  SetObject xsi
  mov xdi, pBalls
  .if [xdi].$Obj(PinTable).bBall == FALSE || [xsi].pPixels == NULL
    ExitMethod
  .endif

  ;The picture is exposed during the second half of the time since the last picture
  mov eax, [xdi].$Obj(PinTable).dTrail
  .if eax == 0
    m2m [xdi].$Obj(PinTable).Trail.r4X, [xdi].$Obj(PinTable).r4X, ecx
    m2m [xdi].$Obj(PinTable).Trail.r4Y, [xdi].$Obj(PinTable).r4Y, ecx
    m2m [xdi].$Obj(PinTable).Trail.r4Z, [xdi].$Obj(PinTable).r4Z, ecx
    inc eax
  .endif
  mov ecx, eax
  shr eax, 1
  mov dFirst, eax
  sub ecx, eax
  dec ecx
  mov dCount, ecx                                       ;Ways between the places
  ;r4Inv = 1/r4Scale
  movss xmm0, $CReal4(1.0)
  divss xmm0, [xsi].r4Scale
  movss r4Inv, xmm0
  ;More rays for a fast ball
  imul eax, dFirst, sizeof PINPLACE
  lea xbx, [xdi + xax].$Obj(PinTable).Trail
  imul eax, dCount, sizeof PINPLACE
  ;r4PX = [xbx + xax].PINPLACE.r4X - [xbx].PINPLACE.r4X
  movss xmm0, [xbx + xax].PINPLACE.r4X
  subss xmm0, [xbx].PINPLACE.r4X
  movss r4PX, xmm0
  ;r4PY = [xbx + xax].PINPLACE.r4Y - [xbx].PINPLACE.r4Y
  movss xmm0, [xbx + xax].PINPLACE.r4Y
  subss xmm0, [xbx].PINPLACE.r4Y
  movss r4PY, xmm0
  ;r4Len = min(6 + sqrt(r4PX*r4PX + r4PY*r4PY)*r4Scale*40, 28)
  movss xmm0, r4PX
  mulss xmm0, r4PX
  movss xmm1, r4PY
  mulss xmm1, r4PY
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  mulss xmm0, [xsi].r4Scale
  mulss xmm0, $CReal4(40.0)
  addss xmm0, $CReal4(6.0)
  minss xmm0, $CReal4(28.0)
  movss r4Len, xmm0
  cvttss2si eax, r4Len
  mov dRays, eax
  cvtsi2ss xmm0, eax
  movss r4RayInv, xmm0
  ;r4RayInv = 1/r4RayInv
  movss xmm0, $CReal4(1.0)
  divss xmm0, r4RayInv
  movss r4RayInv, xmm0

  movss xmm0, $CReal4(1000000.0)
  movss r4L, xmm0
  movss xmm0, $CReal4(1000000.0)
  movss r4T, xmm0
  movss xmm0, $CReal4(-1000000.0)
  movss r4R, xmm0
  movss xmm0, $CReal4(-1000000.0)
  movss r4B, xmm0
  m2z r4MidX
  m2z r4MidY
  m2z r4MidZ
  xor ecx, ecx
  .while ecx < dRays
    mov eax, ecx
    imul eax, dCount
    xor edx, edx
    mov dRay, ecx
    mov ecx, dRays
    dec ecx
    div ecx
    mov ecx, dRay
    imul eax, eax, sizeof PINPLACE
    m2m [xsi + 4*xcx].$Obj(PinView).r4PathX, [xbx + xax].PINPLACE.r4X, edx
    m2m [xsi + 4*xcx].$Obj(PinView).r4PathY, [xbx + xax].PINPLACE.r4Y, edx
    m2m [xsi + 4*xcx].$Obj(PinView).r4PathZ, [xbx + xax].PINPLACE.r4Z, edx
    m2m r4High, [xsi + 4*xcx].$Obj(PinView).r4PathZ, eax
    m2m r4PX, [xsi + 4*xcx].$Obj(PinView).r4PathX, eax
    m2m r4PY, [xsi + 4*xcx].$Obj(PinView).r4PathY, eax
    ;r4MidX = r4MidX + r4PX*r4RayInv
    movss xmm0, r4PX
    mulss xmm0, r4RayInv
    addss xmm0, r4MidX
    movss r4MidX, xmm0
    ;r4MidY = r4MidY + r4PY*r4RayInv
    movss xmm0, r4PY
    mulss xmm0, r4RayInv
    addss xmm0, r4MidY
    movss r4MidY, xmm0
    ;r4MidZ = r4MidZ + r4High*r4RayInv
    movss xmm0, r4High
    mulss xmm0, r4RayInv
    addss xmm0, r4MidZ
    movss r4MidZ, xmm0
    ;Place in the window
    ;r4Deep = (r4PY - r4VwCamY)*r4VwFwdY + (r4High - r4VwCamZ)*r4VwFwdZ
    movss xmm0, r4PY
    subss xmm0, r4VwCamY
    mulss xmm0, r4VwFwdY
    movss xmm1, r4High
    subss xmm1, r4VwCamZ
    mulss xmm1, r4VwFwdZ
    addss xmm0, xmm1
    movss r4Deep, xmm0
    ;r4SX = (r4VwMidX + r4VwFocus*(r4PX - r4VwCamX)/r4Deep)*r4Scale + r4OffX
    movss xmm0, r4PX
    subss xmm0, r4VwCamX
    mulss xmm0, r4VwFocus
    divss xmm0, r4Deep
    addss xmm0, r4VwMidX
    mulss xmm0, [xsi].r4Scale
    addss xmm0, [xsi].r4OffX
    movss r4SX, xmm0
    ;r4SY = (r4VwMidY - r4VwFocus*((r4PY - r4VwCamY)*r4VwUpY + (r4High - r4VwCamZ)*r4VwUpZ)/r4Deep)*r4Scale + r4OffY
    movss xmm0, r4VwMidY
    movss xmm1, r4PY
    subss xmm1, r4VwCamY
    mulss xmm1, r4VwUpY
    movss xmm2, r4High
    subss xmm2, r4VwCamZ
    mulss xmm2, r4VwUpZ
    addss xmm1, xmm2
    mulss xmm1, r4VwFocus
    divss xmm1, r4Deep
    subss xmm0, xmm1
    mulss xmm0, [xsi].r4Scale
    addss xmm0, [xsi].r4OffY
    movss r4SY, xmm0
    ;r4Radius = r4VwFocus*r4BallR/r4Deep*r4Scale*1.08 + 1
    movss xmm0, r4VwFocus
    mulss xmm0, r4BallR
    divss xmm0, r4Deep
    mulss xmm0, [xsi].r4Scale
    mulss xmm0, $CReal4(1.08)
    addss xmm0, $CReal4(1.0)
    movss r4Radius, xmm0
    m2m [xsi + 4*xcx].$Obj(PinView).r4DotX, r4SX, eax
    m2m [xsi + 4*xcx].$Obj(PinView).r4DotY, r4SY, eax
    ;Together with the shadow
    ;r4L = min(r4L, r4SX - 3.2*r4Radius)
    movss xmm0, r4SX
    movss xmm1, $CReal4(3.2)
    mulss xmm1, r4Radius
    subss xmm0, xmm1
    minss xmm0, r4L
    movss r4L, xmm0
    ;r4R = max(r4R, r4SX + 3.2*r4Radius)
    movss xmm0, $CReal4(3.2)
    mulss xmm0, r4Radius
    addss xmm0, r4SX
    maxss xmm0, r4R
    movss r4R, xmm0
    ;r4T = min(r4T, r4SY - 2.4*r4Radius)
    movss xmm0, r4SY
    movss xmm1, $CReal4(2.4)
    mulss xmm1, r4Radius
    subss xmm0, xmm1
    minss xmm0, r4T
    movss r4T, xmm0
    ;r4B = max(r4B, r4SY + 3*r4Radius)
    movss xmm0, $CReal4(3.0)
    mulss xmm0, r4Radius
    addss xmm0, r4SY
    maxss xmm0, r4B
    movss r4B, xmm0
    inc ecx
  .endw
  ;r4Radius2 = r4Radius*r4Radius
  movss xmm0, r4Radius
  mulss xmm0, r4Radius
  movss r4Radius2, xmm0

  ;Only inside of the table
  ;r4L = max(r4L, 0)
  movss xmm0, r4L
  maxss xmm0, $CReal4(0.0)
  movss r4L, xmm0
  ;r4T = max(r4T, 0)
  movss xmm0, r4T
  maxss xmm0, $CReal4(0.0)
  movss r4T, xmm0
  cvttss2si eax, r4L
  mov [xsi].sdClipL, eax
  cvttss2si eax, r4T
  mov [xsi].sdClipT, eax
  cvttss2si eax, r4R
  mov ecx, [xsi].dSizeX
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  mov [xsi].sdClipR, eax
  cvttss2si eax, r4B
  mov ecx, [xsi].dSizeY
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  mov [xsi].sdClipB, eax
  .if $32($OCall(xsi.ClipTile, addr [xsi].TableTile)) == FALSE
    ExitMethod
  .endif
  mov [xsi].bBallDrawn, TRUE
  m2m [xsi].sdBallL, [xsi].sdX0, eax
  m2m [xsi].sdBallT, [xsi].sdY0, eax
  m2m [xsi].sdBallR, [xsi].sdX1, eax
  m2m [xsi].sdBallB, [xsi].sdY1, eax

  m2m sdY, [xsi].sdY0, eax
  .while TRUE
    mov eax, sdY
    .break .if SDWORD ptr eax >= [xsi].sdBallB
    imul eax, [xsi].dSizeX
    add eax, [xsi].sdBallL
    mov xcx, [xsi].pPixels
    lea xcx, [xcx + 4*xax]
    mov pPix, xcx
    mov eax, sdY
    sub eax, [xsi].TableTile.sdTop
    imul eax, [xsi].TableTile.dWide
    add eax, [xsi].sdBallL
    sub eax, [xsi].TableTile.sdLeft
    mov xcx, [xsi].pFarNow
    lea xcx, [xcx + 4*xax]
    mov pFar, xcx
    m2m sdX, [xsi].sdBallL, eax
    .while TRUE
      mov eax, sdX
      .break .if SDWORD ptr eax >= [xsi].sdBallR
      mov bChange, FALSE
      cvtsi2ss xmm0, sdX
      movss r4SX, xmm0
      cvtsi2ss xmm0, sdY
      movss r4SY, xmm0
      ;Place that the pixel shows
      mov xcx, pFar
      m2m r4Z, [xcx], eax
      ;r4A = ((r4SX + 0.5 - r4OffX)*r4Inv - r4VwMidX)/r4VwFocus
      movss xmm0, r4SX
      addss xmm0, $CReal4(0.5)
      subss xmm0, [xsi].r4OffX
      mulss xmm0, r4Inv
      subss xmm0, r4VwMidX
      divss xmm0, r4VwFocus
      movss r4A, xmm0
      ;r4U = (r4VwMidY - (r4SY + 0.5 - r4OffY)*r4Inv)/r4VwFocus
      movss xmm0, r4VwMidY
      movss xmm1, r4SY
      addss xmm1, $CReal4(0.5)
      subss xmm1, [xsi].r4OffY
      mulss xmm1, r4Inv
      subss xmm0, xmm1
      divss xmm0, r4VwFocus
      movss r4U, xmm0
      ;r4VY = r4VwFwdY + r4U*r4VwUpY
      movss xmm0, r4U
      mulss xmm0, r4VwUpY
      addss xmm0, r4VwFwdY
      movss r4VY, xmm0
      ;r4VZ = r4VwFwdZ + r4U*r4VwUpZ
      movss xmm0, r4U
      mulss xmm0, r4VwUpZ
      addss xmm0, r4VwFwdZ
      movss r4VZ, xmm0
      ;r4PX = r4VwCamX + r4A*r4Z
      movss xmm0, r4A
      mulss xmm0, r4Z
      addss xmm0, r4VwCamX
      movss r4PX, xmm0
      ;r4PY = r4VwCamY + r4VY*r4Z
      movss xmm0, r4VY
      mulss xmm0, r4Z
      addss xmm0, r4VwCamY
      movss r4PY, xmm0
      ;r4PZ = r4VwCamZ + r4VZ*r4Z
      movss xmm0, r4VZ
      mulss xmm0, r4Z
      addss xmm0, r4VwCamZ
      movss r4PZ, xmm0

      ;Shadow: part of the sky that the ball covers, and the two large lamps
      ;r4GX = r4MidX - r4PX
      movss xmm0, r4MidX
      subss xmm0, r4PX
      movss r4GX, xmm0
      ;r4GY = r4MidY - r4PY
      movss xmm0, r4MidY
      subss xmm0, r4PY
      movss r4GY, xmm0
      ;r4GZ = r4MidZ - r4PZ
      movss xmm0, r4MidZ
      subss xmm0, r4PZ
      movss r4GZ, xmm0
      ;r4Dist = max(r4GX*r4GX + r4GY*r4GY + r4GZ*r4GZ, 0.0001)
      movss xmm0, r4GX
      mulss xmm0, r4GX
      movss xmm1, r4GY
      mulss xmm1, r4GY
      addss xmm0, xmm1
      movss xmm1, r4GZ
      mulss xmm1, r4GZ
      addss xmm0, xmm1
      maxss xmm0, $CReal4(0.0001)
      movss r4Dist, xmm0
      m2z r4Shadow
      ;If r4Dist < 1.6
      movss xmm0, r4Dist
      comiss xmm0, $CReal4(1.6)
      .if CARRY?
        ;If r4GZ > -0.2
        movss xmm0, $CReal4(-0.2)
        comiss xmm0, r4GZ
        .if CARRY?
          ;r4Dot = r4BallR/sqrt(r4Dist)
          movss xmm0, r4BallR
          movss xmm1, r4Dist
          sqrtss xmm1, xmm1
          divss xmm0, xmm1
          movss r4Dot, xmm0
          ;r4Shadow = min(max(r4GZ + 0.1, 0)*2.7, 1)*r4Dot*r4Dot*r4Dot*0.62
          movss xmm0, r4GZ
          addss xmm0, $CReal4(0.1)
          maxss xmm0, $CReal4(0.0)
          mulss xmm0, $CReal4(2.7)
          minss xmm0, $CReal4(1.0)
          mulss xmm0, r4Dot
          mulss xmm0, r4Dot
          mulss xmm0, r4Dot
          mulss xmm0, $CReal4(0.62)
          movss r4Shadow, xmm0
          ;Distance of the ball from the way of the light
          ;r4Dot = r4GX*-0.571 + r4GY*0.457 + r4GZ*0.686
          movss xmm0, r4GX
          mulss xmm0, $CReal4(-0.571)
          movss xmm1, r4GY
          mulss xmm1, $CReal4(0.457)
          addss xmm0, xmm1
          movss xmm1, r4GZ
          mulss xmm1, $CReal4(0.686)
          addss xmm0, xmm1
          movss r4Dot, xmm0
          ;If r4Dot > 0
          movss xmm0, $CReal4(0.0)
          comiss xmm0, r4Dot
          .if CARRY?
            ;r4Dot = sqrt(max(r4Dist - r4Dot*r4Dot, 0))
            movss xmm0, r4Dist
            movss xmm1, r4Dot
            mulss xmm1, r4Dot
            subss xmm0, xmm1
            maxss xmm0, $CReal4(0.0)
            sqrtss xmm0, xmm0
            movss r4Dot, xmm0
            ;r4Shadow = r4Shadow + 0.3*min(max((0.42 - r4Dot)*3.6, 0), 1)*min((1.6 - r4Dist)*2, 1)
            movss xmm0, $CReal4(0.42)
            subss xmm0, r4Dot
            mulss xmm0, $CReal4(3.6)
            maxss xmm0, $CReal4(0.0)
            minss xmm0, $CReal4(1.0)
            mulss xmm0, $CReal4(0.3)
            movss xmm1, $CReal4(1.6)
            subss xmm1, r4Dist
            mulss xmm1, $CReal4(2.0)
            minss xmm1, $CReal4(1.0)
            mulss xmm0, xmm1
            addss xmm0, r4Shadow
            movss r4Shadow, xmm0
          .endif
          ;r4Dot = r4GX*0.597 + r4GY*-0.332 + r4GZ*0.73
          movss xmm0, r4GX
          mulss xmm0, $CReal4(0.597)
          movss xmm1, r4GY
          mulss xmm1, $CReal4(-0.332)
          addss xmm0, xmm1
          movss xmm1, r4GZ
          mulss xmm1, $CReal4(0.73)
          addss xmm0, xmm1
          movss r4Dot, xmm0
          ;If r4Dot > 0
          movss xmm0, $CReal4(0.0)
          comiss xmm0, r4Dot
          .if CARRY?
            ;r4Dot = sqrt(max(r4Dist - r4Dot*r4Dot, 0))
            movss xmm0, r4Dist
            movss xmm1, r4Dot
            mulss xmm1, r4Dot
            subss xmm0, xmm1
            maxss xmm0, $CReal4(0.0)
            sqrtss xmm0, xmm0
            movss r4Dot, xmm0
            ;r4Shadow = r4Shadow + 0.17*min(max((0.42 - r4Dot)*3.6, 0), 1)*min((1.6 - r4Dist)*2, 1)
            movss xmm0, $CReal4(0.42)
            subss xmm0, r4Dot
            mulss xmm0, $CReal4(3.6)
            maxss xmm0, $CReal4(0.0)
            minss xmm0, $CReal4(1.0)
            mulss xmm0, $CReal4(0.17)
            movss xmm1, $CReal4(1.6)
            subss xmm1, r4Dist
            mulss xmm1, $CReal4(2.0)
            minss xmm1, $CReal4(1.0)
            mulss xmm0, xmm1
            addss xmm0, r4Shadow
            movss r4Shadow, xmm0
          .endif
          mov bChange, TRUE
        .endif
      .endif

      mov xcx, pPix
      movd xmm3, DWORD ptr [xcx]
      pxor xmm5, xmm5
      punpcklbw xmm3, xmm5
      punpcklwd xmm3, xmm5
      cvtdq2ps xmm3, xmm3
      movss r4OldB, xmm3
      shufps xmm3, xmm3, 00111001b
      movss r4OldG, xmm3
      shufps xmm3, xmm3, 00111001b
      movss r4OldR, xmm3
      .if bChange != FALSE
        ;The picture is stored for the eye, light is not: root
        ;r4Dot = sqrt(max(1 - r4Shadow, 0.02))
        movss xmm0, $CReal4(1.0)
        subss xmm0, r4Shadow
        maxss xmm0, $CReal4(0.02)
        sqrtss xmm0, xmm0
        movss r4Dot, xmm0
        ;r4OldB = r4OldB*r4Dot
        movss xmm0, r4OldB
        mulss xmm0, r4Dot
        movss r4OldB, xmm0
        ;r4OldG = r4OldG*r4Dot
        movss xmm0, r4OldG
        mulss xmm0, r4Dot
        movss r4OldG, xmm0
        ;r4OldR = r4OldR*r4Dot
        movss xmm0, r4OldR
        mulss xmm0, r4Dot
        movss r4OldR, xmm0
        ;If abs(r4PZ) < 0.03
        movss xmm0, r4PZ
        andps xmm0, OWORD ptr Mt16Abs
        comiss xmm0, $CReal4(0.03)
        .if CARRY?
          ;If r4Dist < 1.0
          movss xmm0, r4Dist
          comiss xmm0, $CReal4(1.0)
          .if CARRY?
          ;The table is polished: weak mirror image of the ball
          ;r4Dot = 1/sqrt(r4A*r4A + r4VY*r4VY + r4VZ*r4VZ)
          movss xmm0, $CReal4(1.0)
          movss xmm1, r4A
          mulss xmm1, r4A
          movss xmm2, r4VY
          mulss xmm2, r4VY
          addss xmm1, xmm2
          movss xmm2, r4VZ
          mulss xmm2, r4VZ
          addss xmm1, xmm2
          sqrtss xmm1, xmm1
          divss xmm0, xmm1
          movss r4Dot, xmm0
          ;r4DX = r4A*r4Dot
          movss xmm0, r4A
          mulss xmm0, r4Dot
          movss [xsi].r4DX, xmm0
          ;r4DY = r4VY*r4Dot
          movss xmm0, r4VY
          mulss xmm0, r4Dot
          movss [xsi].r4DY, xmm0
          ;r4DZ = -r4VZ*r4Dot
          movss xmm0, r4VZ
          xorps xmm0, OWORD ptr Mt16Sign
          mulss xmm0, r4Dot
          movss [xsi].r4DZ, xmm0
          m2m [xsi].r4OX, r4PX, eax
          m2m [xsi].r4OY, r4PY, eax
          m2z [xsi].r4OZ
          m2m [xsi].r4BX, r4MidX, eax
          m2m [xsi].r4BY, r4MidY, eax
          m2m [xsi].r4BZ, r4MidZ, eax
          .if $32($OCall(xsi.Shade)) != FALSE
            ;r4OldB = r4OldB*0.86 + r4Blue*0.14
            movss xmm0, r4OldB
            mulss xmm0, $CReal4(0.86)
            movss xmm1, [xsi].r4Blue
            mulss xmm1, $CReal4(0.14)
            addss xmm0, xmm1
            movss r4OldB, xmm0
            ;r4OldG = r4OldG*0.86 + r4Green*0.14
            movss xmm0, r4OldG
            mulss xmm0, $CReal4(0.86)
            movss xmm1, [xsi].r4Green
            mulss xmm1, $CReal4(0.14)
            addss xmm0, xmm1
            movss r4OldG, xmm0
            ;r4OldR = r4OldR*0.86 + r4Red*0.14
            movss xmm0, r4OldR
            mulss xmm0, $CReal4(0.86)
            movss xmm1, [xsi].r4Red
            mulss xmm1, $CReal4(0.14)
            addss xmm0, xmm1
            movss r4OldR, xmm0
          .endif
          .endif
        .endif
      .endif

      ;Ball
      m2z r4Hits
      m2z r4SumB
      m2z r4SumG
      m2z r4SumR
      xor ebx, ebx
      .while ebx < dRays
        lea xcx, VwJitterX
        ;r4GX = r4SX + 0.5 + REAL4 ptr [xcx + 4*xbx]
        movss xmm0, r4SX
        addss xmm0, $CReal4(0.5)
        addss xmm0, REAL4 ptr [xcx + 4*xbx]
        movss r4GX, xmm0
        lea xcx, VwJitterY
        ;r4GY = r4SY + 0.5 + REAL4 ptr [xcx + 4*xbx]
        movss xmm0, r4SY
        addss xmm0, $CReal4(0.5)
        addss xmm0, REAL4 ptr [xcx + 4*xbx]
        movss r4GY, xmm0
        ;r4PX = r4GX - $Obj(PinView).r4DotX
        movss xmm0, r4GX
        subss xmm0, [xsi + 4*xbx].$Obj(PinView).r4DotX
        movss r4PX, xmm0
        ;r4PY = r4GY - $Obj(PinView).r4DotY
        movss xmm0, r4GY
        subss xmm0, [xsi + 4*xbx].$Obj(PinView).r4DotY
        movss r4PY, xmm0
        ;If r4PX*r4PX + r4PY*r4PY < r4Radius2
        movss xmm0, r4PX
        mulss xmm0, r4PX
        movss xmm1, r4PY
        mulss xmm1, r4PY
        addss xmm0, xmm1
        comiss xmm0, r4Radius2
        .if CARRY?
          ;r4DX = ((r4GX - r4OffX)*r4Inv - r4VwMidX)/r4VwFocus
          movss xmm0, r4GX
          subss xmm0, [xsi].r4OffX
          mulss xmm0, r4Inv
          subss xmm0, r4VwMidX
          divss xmm0, r4VwFocus
          movss [xsi].r4DX, xmm0
          ;r4U = (r4VwMidY - (r4GY - r4OffY)*r4Inv)/r4VwFocus
          movss xmm0, r4VwMidY
          movss xmm1, r4GY
          subss xmm1, [xsi].r4OffY
          mulss xmm1, r4Inv
          subss xmm0, xmm1
          divss xmm0, r4VwFocus
          movss r4U, xmm0
          ;r4DY = r4VwFwdY + r4U*r4VwUpY
          movss xmm0, r4U
          mulss xmm0, r4VwUpY
          addss xmm0, r4VwFwdY
          movss [xsi].r4DY, xmm0
          ;r4DZ = r4VwFwdZ + r4U*r4VwUpZ
          movss xmm0, r4U
          mulss xmm0, r4VwUpZ
          addss xmm0, r4VwFwdZ
          movss [xsi].r4DZ, xmm0
          ;r4Dot = 1/sqrt(r4DX*r4DX + r4DY*r4DY + r4DZ*r4DZ)
          movss xmm0, $CReal4(1.0)
          movss xmm1, [xsi].r4DX
          mulss xmm1, [xsi].r4DX
          movss xmm2, [xsi].r4DY
          mulss xmm2, [xsi].r4DY
          addss xmm1, xmm2
          movss xmm2, [xsi].r4DZ
          mulss xmm2, [xsi].r4DZ
          addss xmm1, xmm2
          sqrtss xmm1, xmm1
          divss xmm0, xmm1
          movss r4Dot, xmm0
          ;r4DX = r4DX*r4Dot
          movss xmm0, [xsi].r4DX
          mulss xmm0, r4Dot
          movss [xsi].r4DX, xmm0
          ;r4DY = r4DY*r4Dot
          movss xmm0, [xsi].r4DY
          mulss xmm0, r4Dot
          movss [xsi].r4DY, xmm0
          ;r4DZ = r4DZ*r4Dot
          movss xmm0, [xsi].r4DZ
          mulss xmm0, r4Dot
          movss [xsi].r4DZ, xmm0
          m2m [xsi].r4OX, r4VwCamX, eax
          m2m [xsi].r4OY, r4VwCamY, eax
          m2m [xsi].r4OZ, r4VwCamZ, eax
          m2m [xsi].r4BX, [xsi + 4*xbx].$Obj(PinView).r4PathX, eax
          m2m [xsi].r4BY, [xsi + 4*xbx].$Obj(PinView).r4PathY, eax
          m2m [xsi].r4BZ, [xsi + 4*xbx].$Obj(PinView).r4PathZ, eax
          .if $32($OCall(xsi.Shade)) != FALSE
            ;Is something in front of the ball? Half of the rays look at the next pixel: soft edges
            mov xcx, pFar
            .if ebx & 1
              movss xmm0, REAL4 ptr [xcx + 4]
            .else
              movss xmm0, REAL4 ptr [xcx]
            .endif
            addss xmm0, $CReal4(0.03)
            comiss xmm0, [xsi].r4Far
            .if !CARRY?
              ;r4Hits = r4Hits + r4RayInv
              movss xmm0, r4Hits
              addss xmm0, r4RayInv
              movss r4Hits, xmm0
              ;r4SumB = r4SumB + r4Blue*r4RayInv
              movss xmm0, [xsi].r4Blue
              mulss xmm0, r4RayInv
              addss xmm0, r4SumB
              movss r4SumB, xmm0
              ;r4SumG = r4SumG + r4Green*r4RayInv
              movss xmm0, [xsi].r4Green
              mulss xmm0, r4RayInv
              addss xmm0, r4SumG
              movss r4SumG, xmm0
              ;r4SumR = r4SumR + r4Red*r4RayInv
              movss xmm0, [xsi].r4Red
              mulss xmm0, r4RayInv
              addss xmm0, r4SumR
              movss r4SumR, xmm0
              mov bChange, TRUE
            .endif
          .endif
        .endif
        inc ebx
      .endw

      .if bChange != FALSE
        ;r4SumB = r4SumB + r4OldB*(1 - r4Hits)
        movss xmm0, $CReal4(1.0)
        subss xmm0, r4Hits
        mulss xmm0, r4OldB
        addss xmm0, r4SumB
        movss r4SumB, xmm0
        ;r4SumG = r4SumG + r4OldG*(1 - r4Hits)
        movss xmm0, $CReal4(1.0)
        subss xmm0, r4Hits
        mulss xmm0, r4OldG
        addss xmm0, r4SumG
        movss r4SumG, xmm0
        ;r4SumR = r4SumR + r4OldR*(1 - r4Hits)
        movss xmm0, $CReal4(1.0)
        subss xmm0, r4Hits
        mulss xmm0, r4OldR
        addss xmm0, r4SumR
        movss r4SumR, xmm0
        cvtss2si eax, r4SumR
        shl eax, 8
        cvtss2si ecx, r4SumG
        or eax, ecx
        shl eax, 8
        cvtss2si ecx, r4SumB
        or eax, ecx
        mov xcx, pPix
        mov [xcx], eax
      .endif
      add pPix, 4
      add pFar, 4
      inc sdX
    .endw
    inc sdY
  .endw
MethodEnd
