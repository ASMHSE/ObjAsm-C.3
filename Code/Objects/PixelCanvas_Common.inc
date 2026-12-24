; ==================================================================================================
; Title:      PixelCanvas_Common.inc
; Author:     G. Friedrich
; Version:    C.2.0
; Purpose:    PixelCanvas object: declaration and all methods. The procedures that depend on the
;             instruction set are called through a table (PXC_KERNEL).
; Notes:      Version C.2.0, December 2026
;               - Clone: returns a PixelCanvas. The inherited method created a smaller Pixelmap, so
;                 the drawing methods accessed memory behind the object.
;               - BlitTile: wrong pattern when the tile and the destination overlap in the same
;                 canvas.
;               - BlitTile: works also when all levels of the clip stack are in use.
;               - PushClip, BlitTile: NULL RECTs are reported, they no longer crash.
;               - BlitTile is faster with small tiles, blits inside of one canvas need no copy of
;                 the row if source and destination are in different rows.
;             Version C.1.0, December 2026
;               - Initial release (PixelCanvas.inc).
;
;             This file is included once for each version of the object by PixelCanvas_XXX.inc.
;             These files define before:
;               PXC_THIS:            Name of the object.
;               PXC_ANCESTOR:        Name of the ancestor, one of the Pixelmap objects.
;               PXC_GetKernel Reg:   Macro that loads the address of the PXC_KERNEL table. All
;                                    volatile registers can be destroyed.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     PixelCanvas
; Purpose:    Pixelmap with a clip/origin stack and fast drawing methods.
; Notes:      Pixels and colors:
;               Same as Pixelmap. Pixels are 32 bit BGRA in memory, top-down. Colors are passed as
;               $RGB(r, g, b, a), i.e. 0AABBGGRRh. All operations are done directly on the stored
;               values, there is no gamma correction.
;             Alpha channel:
;               Blit with PXC_BLT_COPY and dAlpha = 255 and FillArea with PXC_OP_COPY write complete
;               pixels. All other methods leave the alpha channel of this canvas unchanged.
;             Coordinates:
;               Relative to the current origin. RECTs exclude right and bottom; RECTs with swapped
;               sides are put in order. The visible area never exceeds the bitmap, so drawing
;               outside is always allowed and has no effect. Values are limited to +/- PXC_LIMIT.
;             Inherited methods:
;               The methods of Pixelmap (SetPixel, DrawStr, FillRect, ...) know nothing about the
;               clip state. They use bitmap coordinates and draw on the whole bitmap.
;             Ownership:
;               Source Pixelmaps and all pointers passed belong to the caller and are only used
;               during the call.
;             GDI:
;               Call GdiFlush between GDI output to hDC and the use of these methods.
;             Threads:
;               One canvas must not be used by several threads at the same time.

%Object &PXC_THIS&, &PXC_THIS&_ID, &PXC_ANCESTOR&
  RedefineMethod  Clone
  RedefineMethod  Init,                 POINTER, DWORD, DWORD
  RedefineMethod  Load,                 $ObjPtr(Stream), PDESER_INFO
  RedefineMethod  Reset

  StaticMethod    Blit,                 POINTER, PRECT, POINT, DWORD, DWORD, DWORD
  StaticMethod    BlitTile,             POINTER, PRECT, PRECT, POINT, DWORD, DWORD, DWORD
  StaticMethod    BlitTint,             POINTER, PRECT, POINT, DWORD
  StaticMethod    DrawSmoothBezier,     PPXC_POINT, REAL4, DWORD, DWORD
  StaticMethod    DrawSmoothLine,       REAL4, REAL4, REAL4, REAL4, REAL4, DWORD
  StaticMethod    DrawSmoothPolyline,   PPXC_POINT, DWORD, REAL4, DWORD
  StaticMethod    FillArea,             PRECT, DWORD, DWORD
  StaticMethod    GetClip,              PRECT
  StaticMethod    PopClip
  StaticMethod    PushClip,             PRECT
  StaticMethod    ResetClip

  Private
  StaticMethod    BlitRows,             POINTER, PRECT, POINT, POINTER, POINTER
  PrivateEnd

  DefineVariable  Clip,                 PXC_CLIP,     {}      ;Current clip state
  DefineVariable  dClipLevel,           DWORD,        0       ;Number of saved clip states
  DefineVariable  ClipStack,            PXC_CLIP,     PXC_CLIP_LEVELS dup({})
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; ==================================================================================================
;    Bitmap
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.Init
; Purpose:    Initialize the PixelCanvas object. A previous bitmap is released.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Width in pixels.
;             Arg3: Height in pixels.
; Return:     Nothing. dErrorCode is set if the bitmap could not be created.

%Method &PXC_THIS&.Init, uses xsi, pOwner:POINTER, dWidth:DWORD, dHeight:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner, dWidth, dHeight
  OCall xsi.ResetClip
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.Clone
; Purpose:    Duplicate the PixelCanvas object. The clip state is not copied.
; Arguments:  None.
; Return:     xax -> New PixelCanvas object or NULL if failed.

%Method &PXC_THIS&.Clone, uses xbx xsi
  SetObject xsi
  .if [xsi].hDIBSection == 0 || [xsi].pPixels == NULL
    xor eax, eax
    ExitMethod
  .endif
  %New &PXC_THIS&
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    xor eax, eax
    ExitMethod
  .endif
  mov xbx, xax
  %OCall xbx::&PXC_THIS&.Init, [xsi].pOwner, [xsi].dWidth, [xsi].dHeight
  .if [xbx].$Obj(%PXC_THIS).hDIBSection != 0
    invoke MemClone, [xbx].$Obj(%PXC_THIS).pPixels, [xsi].pPixels, \
                     [xbx].$Obj(%PXC_THIS).BmpInfo.BITMAPINFO.bmiHeader.biSizeImage
    mov xax, xbx
  .else
    Destroy xbx
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.Load
; Purpose:    Load the PixelCanvas from a stream object. The clip state is not stored, it is reset.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

%Method &PXC_THIS&.Load, uses xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  .if [xsi].hDC != 0
    OCall xsi.Reset
  .endif
  ACall xsi.Load, pStream, pDeserInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.Reset
; Purpose:    Release the bitmap. After that, all drawing methods of this object have no effect.
; Arguments:  None.
; Return:     Nothing.

%Method &PXC_THIS&.Reset, uses xsi
  SetObject xsi
  ACall xsi.Reset
  OCall xsi.ResetClip
MethodEnd


; ==================================================================================================
;    Clip state
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.ResetClip
; Purpose:    Discard all saved clip states. The visible area is the whole bitmap, the origin its
;             left top corner.
; Arguments:  None.
; Return:     Nothing.

%Method &PXC_THIS&.ResetClip, uses xsi
  SetObject xsi
  xor eax, eax
  xor ecx, ecx
  .if [xsi].hDIBSection != 0 && [xsi].pPixels != NULL
    mov eax, [xsi].dWidth
    mov ecx, [xsi].dHeight
  .endif
  mov [xsi].Clip.Rct.right, eax
  mov [xsi].Clip.Rct.bottom, ecx
  xor eax, eax
  mov [xsi].Clip.Rct.left, eax
  mov [xsi].Clip.Rct.top, eax
  mov [xsi].Clip.Origin.x, eax
  mov [xsi].Clip.Origin.y, eax
  mov [xsi].dClipLevel, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.PushClip
; Purpose:    Save the clip state and enter a nested area. Its left top corner becomes the new
;             origin; the visible area is the intersection of the area and the current visible area.
; Arguments:  Arg1: -> RECT of the area.
; Return:     eax = TRUE if succeeded (also if nothing of the area is visible), FALSE if there are
;             already PXC_CLIP_LEVELS saved states or the RECT is missing. In this case nothing is
;             changed and PopClip must not be called.

%Method &PXC_THIS&.PushClip, uses xdi xsi, pRect:PRECT
  SetObject xsi
  .if pRect == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    xor eax, eax
  .elseif [xsi].dClipLevel >= PXC_CLIP_LEVELS
    DbgWarning "PixelCanvas.PushClip: too many nested areas"
    xor eax, eax
  .else
    ;Save the current state
    mov eax, sizeof(PXC_CLIP)
    mul [xsi].dClipLevel
    lea xdi, [xsi].ClipStack
    add xdi, xax
    m2m [xdi].PXC_CLIP.Rct.left, [xsi].Clip.Rct.left, eax
    m2m [xdi].PXC_CLIP.Rct.top, [xsi].Clip.Rct.top, eax
    m2m [xdi].PXC_CLIP.Rct.right, [xsi].Clip.Rct.right, eax
    m2m [xdi].PXC_CLIP.Rct.bottom, [xsi].Clip.Rct.bottom, eax
    m2m [xdi].PXC_CLIP.Origin.x, [xsi].Clip.Origin.x, eax
    m2m [xdi].PXC_CLIP.Origin.y, [xsi].Clip.Origin.y, eax
    inc [xsi].dClipLevel

    invoke Pxc_NestClip, addr [xsi].Clip, pRect
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.PopClip
; Purpose:    Restore the clip state saved by the last PushClip.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, FALSE if there is no saved state.

%Method &PXC_THIS&.PopClip, uses xdi xsi
  SetObject xsi
  .if [xsi].dClipLevel == 0
    DbgWarning "PixelCanvas.PopClip: no saved clip state"
    xor eax, eax
  .else
    dec [xsi].dClipLevel
    mov eax, sizeof(PXC_CLIP)
    mul [xsi].dClipLevel
    lea xdi, [xsi].ClipStack
    add xdi, xax
    m2m [xsi].Clip.Rct.left, [xdi].PXC_CLIP.Rct.left, eax
    m2m [xsi].Clip.Rct.top, [xdi].PXC_CLIP.Rct.top, eax
    m2m [xsi].Clip.Rct.right, [xdi].PXC_CLIP.Rct.right, eax
    m2m [xsi].Clip.Rct.bottom, [xdi].PXC_CLIP.Rct.bottom, eax
    m2m [xsi].Clip.Origin.x, [xdi].PXC_CLIP.Origin.x, eax
    m2m [xsi].Clip.Origin.y, [xdi].PXC_CLIP.Origin.y, eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.GetClip
; Purpose:    Get the visible area, relative to the current origin.
; Arguments:  Arg1: -> RECT that receives the visible area.
; Return:     eax = TRUE if something is visible, FALSE if not (the RECT is set to zero).

%Method &PXC_THIS&.GetClip, uses xsi, pRect:PRECT
  SetObject xsi
  mov xdx, pRect
  mov eax, [xsi].Clip.Rct.right
  mov ecx, [xsi].Clip.Rct.bottom
  .if eax == [xsi].Clip.Rct.left || ecx == [xsi].Clip.Rct.top
    xor eax, eax
    mov [xdx].RECT.left, eax
    mov [xdx].RECT.top, eax
    mov [xdx].RECT.right, eax
    mov [xdx].RECT.bottom, eax
  .else
    sub eax, [xsi].Clip.Origin.x
    sub ecx, [xsi].Clip.Origin.y
    mov [xdx].RECT.right, eax
    mov [xdx].RECT.bottom, ecx
    mov eax, [xsi].Clip.Rct.left
    mov ecx, [xsi].Clip.Rct.top
    sub eax, [xsi].Clip.Origin.x
    sub ecx, [xsi].Clip.Origin.y
    mov [xdx].RECT.left, eax
    mov [xdx].RECT.top, ecx
    mov eax, TRUE
  .endif
MethodEnd


; ==================================================================================================
;    Blits
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.BlitRows (private)
; Purpose:    Clip a blit against the source bitmap and the visible area and call a row procedure
;             for each row.
; Arguments:  Arg1: -> PXC_SOURCE. The pixels may be the ones of this canvas, even with overlapping
;                      areas.
;             Arg2: -> Source RECT. NULL = whole source.
;             Arg3: Destination POINT of the left top corner of the source RECT.
;             Arg4: -> Row procedure.
;             Arg5: -> PXC_ROW.
; Return:     Nothing.

%Method &PXC_THIS&.BlitRows, uses xbx xdi xsi, pSrc:POINTER, pSrcRct:PRECT, DstPnt:POINT, \
                                              pProc:POINTER, pRow:POINTER
  local Rct:RECT, sdOfsX:SDWORD, sdOfsY:SDWORD, dCols:DWORD, dRows:DWORD
  local xSrcStep:XWORD, xDstStep:XWORD, pBuffer:POINTER, pRowProc:PPXC_RowProc

  SetObject xsi
  mov xdi, pSrc
  .if pSrcRct == NULL
    m2z Rct.left
    m2z Rct.top
    m2m Rct.right, [xdi].PXC_SOURCE.dWidth, eax
    m2m Rct.bottom, [xdi].PXC_SOURCE.dHeight, eax
  .else
    invoke Pxc_NormRect, addr Rct, pSrcRct
  .endif

  ;Offset = destination - source, in bitmap coordinates
  mov eax, DstPnt.x
  PXC_LimitReg eax
  add eax, [xsi].Clip.Origin.x
  sub eax, Rct.left
  mov sdOfsX, eax
  mov eax, DstPnt.y
  PXC_LimitReg eax
  add eax, [xsi].Clip.Origin.y
  sub eax, Rct.top
  mov sdOfsY, eax

  ;Clip the source RECT against the source bitmap and the visible area
  xor edx, edx
  mov eax, Rct.left
  PXC_MaxReg eax, edx
  mov ecx, [xsi].Clip.Rct.left
  sub ecx, sdOfsX
  PXC_MaxReg eax, ecx
  mov Rct.left, eax
  mov eax, Rct.top
  PXC_MaxReg eax, edx
  mov ecx, [xsi].Clip.Rct.top
  sub ecx, sdOfsY
  PXC_MaxReg eax, ecx
  mov Rct.top, eax

  mov eax, Rct.right
  PXC_MinReg eax, [xdi].PXC_SOURCE.dWidth
  mov ecx, [xsi].Clip.Rct.right
  sub ecx, sdOfsX
  PXC_MinReg eax, ecx
  sub eax, Rct.left
  jle @@EOM                                             ;Nothing to draw
  mov dCols, eax
  mov eax, Rct.bottom
  PXC_MinReg eax, [xdi].PXC_SOURCE.dHeight
  mov ecx, [xsi].Clip.Rct.bottom
  sub ecx, sdOfsY
  PXC_MinReg eax, ecx
  sub eax, Rct.top
  jle @@EOM                                             ;Nothing to draw
  mov dRows, eax

  mov eax, [xdi].PXC_SOURCE.dWidth
  shl xax, PXC_LOG2_PIXEL
  mov xSrcStep, xax
  mov eax, [xsi].dWidth
  shl xax, PXC_LOG2_PIXEL
  mov xDstStep, xax

  ;Blit inside of one bitmap: choose the row order, so that each source row is read before it is
  ;changed. If source and destination are in the same rows, the source pixels are copied before.
  mov pBuffer, NULL
  mov ebx, Rct.top                                      ;First source row
  mov xax, [xsi].pPixels
  .if xax == [xdi].PXC_SOURCE.pPixels
    .if sdOfsY == 0
      mov eax, dCols
      shl xax, PXC_LOG2_PIXEL
      mov pBuffer, $MemAlloc(xax)
      .if xax == NULL
        OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
        ExitMethod
      .endif
    .elseif sdOfsY > 0
      add ebx, dRows                                    ;Start with the last row
      dec ebx
      neg xSrcStep
      neg xDstStep
    .endif
  .endif

  ;Address of the first source pixel
  mov eax, ebx
  mul [xdi].PXC_SOURCE.dWidth
  add eax, Rct.left
  shl xax, PXC_LOG2_PIXEL
  add xax, [xdi].PXC_SOURCE.pPixels
  mov xdi, xax

  ;Address of the first destination pixel
  mov eax, ebx
  add eax, sdOfsY
  mul [xsi].dWidth
  add eax, Rct.left
  add eax, sdOfsX
  shl xax, PXC_LOG2_PIXEL
  add xax, [xsi].pPixels
  mov xbx, xax

  m2m pRowProc, pProc, xax
  .repeat
    .if pBuffer != NULL
      mov eax, dCols
      shl eax, PXC_LOG2_PIXEL
      invoke MemClone, pBuffer, xdi, eax
      invoke pRowProc, xbx, pBuffer, dCols, pRow
    .else
      invoke pRowProc, xbx, xdi, dCols, pRow
    .endif
    add xdi, xSrcStep
    add xbx, xDstStep
    dec dRows
  .until ZERO?

  .if pBuffer != NULL
    MemFree pBuffer
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.Blit
; Purpose:    Draw a part of a Pixelmap.
; Arguments:  Arg1: -> Source Pixelmap (or derived object). It may be this canvas.
;             Arg2: -> Source RECT. NULL = whole source. Parts outside of the source are not drawn.
;             Arg3: Destination POINT of the left top corner of the source RECT.
;             Arg4: Overall alpha, 0..255. Bigger values are treated as 255.
;             Arg5: PXC_BLT_xxx flags.
;                     PXC_BLT_ADD and PXC_BLT_SUB add or subtract the source, weighted with the
;                     alpha values. ADD has priority over SUB.
;                     PXC_BLT_PREMUL has priority over PXC_BLT_SRCALPHA.
;             Arg6: Color key, used if PXC_BLT_COLORKEY is set. Its alpha value is ignored.
; Return:     Nothing.

%Method &PXC_THIS&.Blit, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT, \
                                          dAlpha:DWORD, dFlags:DWORD, dColorKey:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Src:PXC_SOURCE

  SetObject xsi
  mov xdi, pSrcPxm
  .if xdi == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if [xdi].$Obj(Pixelmap).hDIBSection == 0 || [xdi].$Obj(Pixelmap).pPixels == NULL
    ExitMethod
  .endif
  m2m Src.pPixels, [xdi].$Obj(Pixelmap).pPixels, xax
  m2m Src.dWidth, [xdi].$Obj(Pixelmap).dWidth, eax
  m2m Src.dHeight, [xdi].$Obj(Pixelmap).dHeight, eax
  PXC_AlignRow xbx, bRow
  PXC_GetKernel xdi
  invoke Pxc_SetBlit, xdi, xbx, dAlpha, dFlags, dColorKey
  .if xax != NULL
    mov xdi, xax
    OCall xsi.BlitRows, addr Src, pSrcRct, DstPnt, xdi, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.BlitTint
; Purpose:    Draw a color through the alpha channel of a Pixelmap. The source colors are not used.
; Arguments:  Arg1: -> Source Pixelmap.
;             Arg2: -> Source RECT. NULL = whole source.
;             Arg3: Destination POINT of the left top corner of the source RECT.
;             Arg4: Color. Its alpha value is the overall alpha.
; Return:     Nothing.

%Method &PXC_THIS&.BlitTint, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT, dColor:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Src:PXC_SOURCE

  SetObject xsi
  mov xdi, pSrcPxm
  .if xdi == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if [xdi].$Obj(Pixelmap).hDIBSection == 0 || [xdi].$Obj(Pixelmap).pPixels == NULL
    ExitMethod
  .endif
  m2m Src.pPixels, [xdi].$Obj(Pixelmap).pPixels, xax
  m2m Src.dWidth, [xdi].$Obj(Pixelmap).dWidth, eax
  m2m Src.dHeight, [xdi].$Obj(Pixelmap).dHeight, eax
  PXC_AlignRow xbx, bRow
  invoke Pxc_SetTint, xbx, dColor
  .if eax != 0
    PXC_GetKernel xdi
    mov xdi, [xdi].PXC_KERNEL.pRowTint
    OCall xsi.BlitRows, addr Src, pSrcRct, DstPnt, xdi, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.BlitTile
; Purpose:    Fill an area with copies of a part of a Pixelmap.
; Arguments:  Arg1: -> Source Pixelmap. It may be this canvas.
;             Arg2: -> Source RECT (the tile). NULL = whole source.
;             Arg3: -> Destination RECT.
;             Arg4: POINT inside the tile that is drawn at the left top corner of the destination.
;                   Any value is allowed, also negative ones.
;             Arg5: Overall alpha, see Blit.
;             Arg6: PXC_BLT_xxx flags, see Blit.
;             Arg7: Color key, see Blit.
; Return:     Nothing.

%Method &PXC_THIS&.BlitTile, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, pDstRct:PRECT, \
                                              Offset_:POINT, dAlpha:DWORD, dFlags:DWORD, \
                                              dColorKey:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Src:PXC_SOURCE, SavedClip:PXC_CLIP, pProc:POINTER
  local Tile:RECT, Area:RECT, Pnt:POINT, sdWidth:SDWORD, sdHeight:SDWORD, sdStartX:SDWORD
  local pBuffer:POINTER, dIndex:DWORD

  SetObject xsi
  .if pDstRct == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  mov xdi, pSrcPxm
  .if xdi == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if [xdi].$Obj(Pixelmap).hDIBSection == 0 || [xdi].$Obj(Pixelmap).pPixels == NULL
    ExitMethod
  .endif
  m2m Src.pPixels, [xdi].$Obj(Pixelmap).pPixels, xax
  m2m Src.dWidth, [xdi].$Obj(Pixelmap).dWidth, eax
  m2m Src.dHeight, [xdi].$Obj(Pixelmap).dHeight, eax

  ;Limit the tile to the source bitmap
  xor eax, eax
  mov Tile.left, eax
  mov Tile.top, eax
  m2m Tile.right, [xdi].$Obj(Pixelmap).dWidth, eax
  m2m Tile.bottom, [xdi].$Obj(Pixelmap).dHeight, eax
  .if pSrcRct != NULL
    invoke Pxc_NormRect, addr Area, pSrcRct
    mov eax, Area.left
    PXC_MaxReg eax, Tile.left
    mov Tile.left, eax
    mov eax, Area.top
    PXC_MaxReg eax, Tile.top
    mov Tile.top, eax
    mov eax, Area.right
    PXC_MinReg eax, Tile.right
    mov Tile.right, eax
    mov eax, Area.bottom
    PXC_MinReg eax, Tile.bottom
    mov Tile.bottom, eax
  .endif
  mov eax, Tile.right
  sub eax, Tile.left
  jle @@EOM
  mov sdWidth, eax
  mov eax, Tile.bottom
  sub eax, Tile.top
  jle @@EOM
  mov sdHeight, eax

  PXC_AlignRow xbx, bRow
  PXC_GetKernel xdi
  invoke Pxc_SetBlit, xdi, xbx, dAlpha, dFlags, dColorKey
  .if xax == NULL
    ExitMethod
  .endif
  mov pProc, xax

  ;Enter the area without using the clip stack
  invoke MemClone, addr SavedClip, addr [xsi].Clip, sizeof(PXC_CLIP)
  invoke Pxc_NestClip, addr [xsi].Clip, pDstRct
  mov pBuffer, NULL
  OCall xsi.GetClip, addr Area
  .if eax != FALSE
    ;A tile of this canvas can be overwritten before it is completely used: work with a copy
    mov xax, [xsi].pPixels
    .if xax == Src.pPixels
      mov eax, sdWidth
      mul sdHeight
      shl xax, PXC_LOG2_PIXEL
      mov pBuffer, $MemAlloc(xax)
      .if xax == NULL
        OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
        jmp @@Restore
      .endif
      mov xdi, xax
      m2z dIndex
      .repeat
        mov eax, Tile.top
        add eax, dIndex
        mul Src.dWidth
        add eax, Tile.left
        shl xax, PXC_LOG2_PIXEL
        add xax, Src.pPixels
        mov xdx, xax
        mov eax, sdWidth
        shl eax, PXC_LOG2_PIXEL
        invoke MemClone, xdi, xdx, eax
        mov eax, sdWidth
        shl xax, PXC_LOG2_PIXEL
        add xdi, xax
        inc dIndex
        mov eax, dIndex
      .until eax == sdHeight
      m2m Src.pPixels, pBuffer, xax
      mov eax, sdWidth
      mov ecx, sdHeight
      mov Src.dWidth, eax
      mov Src.dHeight, ecx
      m2z Tile.left
      m2z Tile.top
      mov Tile.right, eax
      mov Tile.bottom, ecx
    .endif

    ;Position of the first visible tile: Area.left - ((Offset + Area.left) mod width)
    mov eax, Offset_.x
    PXC_LimitReg eax
    add eax, Area.left
    cdq
    idiv sdWidth
    .if SDWORD ptr edx < 0
      add edx, sdWidth
    .endif
    mov eax, Area.left
    sub eax, edx
    mov sdStartX, eax
    mov eax, Offset_.y
    PXC_LimitReg eax
    add eax, Area.top
    cdq
    idiv sdHeight
    .if SDWORD ptr edx < 0
      add edx, sdHeight
    .endif
    mov eax, Area.top
    sub eax, edx
    mov Pnt.y, eax

    .repeat
      m2m Pnt.x, sdStartX, eax
      .repeat
        OCall xsi.BlitRows, addr Src, addr Tile, Pnt, pProc, xbx
        mov eax, sdWidth
        add Pnt.x, eax
        mov eax, Pnt.x
      .until SDWORD ptr eax >= Area.right
      mov eax, sdHeight
      add Pnt.y, eax
      mov eax, Pnt.y
    .until SDWORD ptr eax >= Area.bottom
  .endif
@@Restore:
  invoke MemClone, addr [xsi].Clip, addr SavedClip, sizeof(PXC_CLIP)
  .if pBuffer != NULL
    MemFree pBuffer
  .endif
MethodEnd


; ==================================================================================================
;    Fills
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.FillArea
; Purpose:    Combine an area with a color.
; Arguments:  Arg1: -> RECT to fill. NULL = whole visible area.
;             Arg2: Color.
;             Arg3: Raster operation PXC_OP_xxx.
; Return:     Nothing.

%Method &PXC_THIS&.FillArea, uses xbx xdi xsi, pRect:PRECT, dColor:DWORD, dOp:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Rct:RECT, dCols:DWORD, dRows:DWORD
  local pRowProc:PPXC_RowProc

  SetObject xsi

  ;Clip
  mov eax, [xsi].Clip.Rct.left
  mov ecx, [xsi].Clip.Rct.top
  mov edx, [xsi].Clip.Rct.right
  mov edi, [xsi].Clip.Rct.bottom
  mov Rct.left, eax
  mov Rct.top, ecx
  mov Rct.right, edx
  mov Rct.bottom, edi
  .if pRect != NULL
    invoke Pxc_NormRect, addr Rct, pRect
    mov ecx, [xsi].Clip.Origin.x
    mov edx, [xsi].Clip.Origin.y
    mov eax, Rct.left
    add eax, ecx
    PXC_MaxReg eax, [xsi].Clip.Rct.left
    mov Rct.left, eax
    mov eax, Rct.right
    add eax, ecx
    PXC_MinReg eax, [xsi].Clip.Rct.right
    mov Rct.right, eax
    mov eax, Rct.top
    add eax, edx
    PXC_MaxReg eax, [xsi].Clip.Rct.top
    mov Rct.top, eax
    mov eax, Rct.bottom
    add eax, edx
    PXC_MinReg eax, [xsi].Clip.Rct.bottom
    mov Rct.bottom, eax
  .endif
  mov eax, Rct.right
  sub eax, Rct.left
  jle @@EOM                                             ;Nothing to draw
  mov dCols, eax
  mov eax, Rct.bottom
  sub eax, Rct.top
  jle @@EOM                                             ;Nothing to draw
  mov dRows, eax

  PXC_AlignRow xbx, bRow
  PXC_GetKernel xdi
  invoke Pxc_SetFill, xdi, xbx, dColor, dOp
  .if xax == NULL
    DbgWarning "PixelCanvas.FillArea: unknown raster operation"
    ExitMethod
  .endif
  mov pRowProc, xax

  ;Address of the first pixel
  mov eax, Rct.top
  mul [xsi].dWidth
  add eax, Rct.left
  shl xax, PXC_LOG2_PIXEL
  add xax, [xsi].pPixels
  mov xdi, xax
  .repeat
    invoke pRowProc, xdi, NULL, dCols, xbx
    mov eax, [xsi].dWidth
    shl xax, PXC_LOG2_PIXEL
    add xdi, xax                                        ;Next row
    dec dRows
  .until ZERO?
MethodEnd


; ==================================================================================================
;    Smooth lines
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.DrawSmoothLine
; Purpose:    Draw an antialiased line with round ends.
; Arguments:  Arg1: Start point X.
;             Arg2: Start point Y.
;             Arg3: End point X.
;             Arg4: End point Y.
;             Arg5: Line width in pixels.
;             Arg6: Color, blended with its alpha value.
; Return:     Nothing.
; Note:       See DrawSmoothPolyline.

%Method &PXC_THIS&.DrawSmoothLine, uses xsi, r4X0:REAL4, r4Y0:REAL4, r4X1:REAL4, r4Y1:REAL4, \
                                             r4Width:REAL4, dColor:DWORD
  local Points[2]:PXC_POINT

  SetObject xsi
  m2m Points[0*sizeof(PXC_POINT)].x, r4X0, eax
  m2m Points[0*sizeof(PXC_POINT)].y, r4Y0, eax
  m2m Points[1*sizeof(PXC_POINT)].x, r4X1, eax
  m2m Points[1*sizeof(PXC_POINT)].y, r4Y1, eax
  OCall xsi.DrawSmoothPolyline, addr Points, 2, r4Width, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.DrawSmoothBezier
; Purpose:    Draw an antialiased cubic Bezier spline.
; Arguments:  Arg1: -> 4 PXC_POINTs: start point, 2 control points, end point.
;             Arg2: Line width in pixels.
;             Arg3: Color, blended with its alpha value.
;             Arg4: Number of line segments, max. 1024. 0 = automatic: the error is below 0.1 pixel
;                   as long as 1024 segments are sufficient.
; Return:     Nothing.
; Note:       See DrawSmoothPolyline.

%Method &PXC_THIS&.DrawSmoothBezier, uses xbx xdi xsi, pPoints:PPXC_POINT, r4Width:REAL4, \
                                                       dColor:DWORD, dSegments:DWORD
  local pBuffer:POINTER, pCountProc:PPXC_BezierCountProc, pPointsProc:PPXC_BezierPointsProc

  SetObject xsi
  mov xbx, pPoints
  .if xbx == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  invoke Pxc_IsFinite, xbx, 8
  .if eax == FALSE
    ExitMethod
  .endif

  PXC_GetKernel xdi
  .if dSegments == 0
    m2m pCountProc, [xdi].PXC_KERNEL.pBezierCount, xax
    invoke pCountProc, xbx
    mov dSegments, eax
  .endif
  .if dSegments > 1024
    mov dSegments, 1024
  .endif

  mov eax, dSegments
  inc eax
  shl eax, $Log2(sizeof(PXC_POINT))
  mov pBuffer, $MemAlloc(xax)
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  m2m pPointsProc, [xdi].PXC_KERNEL.pBezierPoints, xax
  invoke pPointsProc, pBuffer, xbx, dSegments
  mov ebx, dSegments
  inc ebx
  OCall xsi.DrawSmoothPolyline, pBuffer, ebx, r4Width, dColor
  MemFree pBuffer
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.DrawSmoothPolyline
; Purpose:    Draw antialiased connected lines with round ends and joints.
; Arguments:  Arg1: -> PXC_POINT array.
;             Arg2: Number of points. One point draws a dot.
;             Arg3: Line width in pixels. Values below 1 give a paler line, 0 and below nothing.
;             Arg4: Color, blended with its alpha value.
; Return:     Nothing.
; Notes:      - Whole-numbered coordinates are pixel centers, both end points are drawn. NaN or
;               infinite values: nothing is drawn.
;             - The coverage of a pixel follows from its distance to the nearest line. Each pixel is
;               blended once, so joints and crossings of translucent lines have no darker spots.
;             - Clipping doesn't change the visible pixels.

%Method &PXC_THIS&.DrawSmoothPolyline, uses xbx xdi xsi, pPoints:PPXC_POINT, dCount:DWORD, \
                                                         r4Width:REAL4, dColor:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, pRow:POINTER, Line:PXC_LINE, sdY:SDWORD, dCols:DWORD
  local pInitProc:PPXC_LineInitProc, pLineProc:PPXC_LineRowProc, pCoverProc:PPXC_RowProc

  SetObject xsi
  .if pPoints == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if dCount == 0
    ExitMethod
  .endif
  mov eax, [xsi].Clip.Rct.right
  sub eax, [xsi].Clip.Rct.left
  jle @@EOM                                             ;Nothing visible
  mov dCols, eax
  .if dCount > 100000h
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif

  mov ebx, dCount
  shl ebx, 1
  invoke Pxc_IsFinite, pPoints, ebx
  .if eax != FALSE
    invoke Pxc_IsFinite, addr r4Width, 1
  .endif
  .if eax == FALSE
    ExitMethod
  .endif
  mov eax, r4Width                                      ;Works also for the bits of a REAL4
  cmp eax, 0
  jle @@EOM
  mov Line.r4Width, eax

  PXC_AlignRow xax, bRow
  mov pRow, xax
  invoke Pxc_SetTint, pRow, dColor
  .if eax == 0
    ExitMethod
  .endif

  mov eax, dCount
  .if eax > 1
    dec eax
  .endif
  mov Line.dSegs, eax
  mov ecx, sizeof(PXC_SEGMENT)
  mul ecx
  mov ebx, eax
  add eax, dCols                                        ;Coverage BYTEs behind the segments
  add eax, PXC_COVER_SLACK
  mov Line.pSegments, $MemAlloc(xax)
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  add xax, xbx
  mov Line.pCover, xax

  invoke CopyRect, addr Line.Vis, addr [xsi].Clip.Rct
  PXC_GetKernel xdi
  m2m pInitProc, [xdi].PXC_KERNEL.pLineInit, xax
  m2m pLineProc, [xdi].PXC_KERNEL.pLineRow, xax
  m2m pCoverProc, [xdi].PXC_KERNEL.pRowCover, xax
  m2m Line.sdMin, [xsi].Clip.Origin.x, eax              ;Used as arguments of the init procedure
  m2m Line.sdMax, [xsi].Clip.Origin.y, eax
  invoke pInitProc, addr Line, pPoints, dCount
  .if eax != FALSE
    m2m sdY, Line.sdFirst, eax
    .while SDWORD ptr eax <= Line.sdLast
      mov xdi, Line.pCover                              ;Clear the coverage of this row
      mov ecx, dCols
      xor eax, eax
      rep stosb
      mov Line.sdMin, 7FFFFFFFh
      mov Line.sdMax, -1
      invoke pLineProc, addr Line, sdY

      ;Draw the touched part of the row
      mov ebx, Line.sdMax
      sub ebx, Line.sdMin
      .if SDWORD ptr ebx >= 0
        inc ebx                                         ;Pixel count
        mov eax, sdY
        mul [xsi].dWidth
        add eax, Line.sdMin
        shl xax, PXC_LOG2_PIXEL
        add xax, [xsi].pPixels
        mov xdi, xax
        mov eax, Line.sdMin
        sub eax, Line.Vis.left
        add xax, Line.pCover
        mov xdx, xax
        invoke pCoverProc, xdi, xdx, ebx, pRow
      .endif
      inc sdY
      mov eax, sdY
    .endw
  .endif
  MemFree Line.pSegments
MethodEnd

endif
