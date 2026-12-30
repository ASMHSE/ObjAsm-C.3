; ==================================================================================================
; Title:      PixelCanvas_Common.inc
; Author:     G. Friedrich
; Version:    C.2.5
; Purpose:    PixelCanvas object: declaration and all methods. The procedures that depend on the
;             instruction set are called through a table (PXC_KERNEL).
; Notes:      Version C.2.5, December 2026
;               - New methods BlitTransform, BlitRotated, FillRadial, MakeRadialTable, DrawSmoothArc,
;                 FillSmoothPie and DrawSmoothDashes. The ideas come from the Pixelmap2 object of
;                 Hector S. Enrique (HSE), the code is new.
;               - DrawSmoothPolyline and DrawSmoothBezier are faster with many segments, same pixels.
;             Version C.2.4, December 2026
;                 - Blit and BlitTint are faster, special procedures for the frequent combinations of flags.
;                 - BlitTile builds a complete row only once and uses it for all equal rows.
;                 - Same pixels as before.
;             Version C.2.3, December 2026
;               - FillSmoothPolygon and FillSmoothPolyPolygon are faster, same pixels.
;             Version C.2.2, December 2026
;               - New methods FillSmoothPolygon and FillSmoothPolyPolygon.
;             Version C.2.1, December 2026
;               - The memory of the clip stack is allocated by the first PushClip and released by
;                 Reset. Each object is 24*PXC_CLIP_LEVELS bytes smaller.
;             Version C.2.0, December 2026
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
  StaticMethod    FillSmoothPolygon,    PPXC_POINT, DWORD, DWORD, DWORD
  StaticMethod    FillSmoothPolyPolygon, PPXC_POINT, POINTER, DWORD, DWORD, DWORD
  StaticMethod    GetClip,              PRECT
  StaticMethod    PopClip
  StaticMethod    PushClip,             PRECT
  StaticMethod    ResetClip

  Private
  StaticMethod    BlitRows,             POINTER, PRECT, POINT, POINTER, POINTER
  PrivateEnd

  StaticMethod    BlitRotated,          POINTER, PRECT, REAL4, REAL4, REAL4, REAL4, DWORD, DWORD, DWORD
  StaticMethod    BlitTransform,        POINTER, PRECT, POINTER, DWORD, DWORD, DWORD
  StaticMethod    DrawSmoothArc,        REAL4, REAL4, REAL4, REAL4, REAL4, REAL4, DWORD
  StaticMethod    DrawSmoothDashes,     PPXC_POINT, DWORD, REAL4, DWORD, POINTER, DWORD, REAL4
  StaticMethod    FillRadial,           REAL4, REAL4, REAL4, POINTER, DWORD, DWORD
  StaticMethod    FillSmoothPie,        REAL4, REAL4, REAL4, REAL4, REAL4, REAL4, DWORD
  StaticMethod    MakeRadialTable,      POINTER, DWORD, DWORD, DWORD, REAL4, REAL4

  Private
  StaticMethod    DrawSegments,         PPXC_POINT, DWORD, DWORD, REAL4, DWORD
  PrivateEnd

  DefineVariable  Clip,                 PXC_CLIP,     {}      ;Current clip state
  DefineVariable  dClipLevel,           DWORD,        0       ;Number of saved clip states
  DefineVariable  pClipStack,           POINTER,      NULL    ;-> Saved clip states, see PushClip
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
; Purpose:    Release the bitmap and the clip stack. After that, all drawing methods of this object
;             have no effect.
; Arguments:  None.
; Return:     Nothing.

%Method &PXC_THIS&.Reset, uses xsi
  SetObject xsi
  ACall xsi.Reset
  .if [xsi].pClipStack != NULL
    MemFree [xsi].pClipStack
    m2z [xsi].pClipStack
  .endif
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
;             already PXC_CLIP_LEVELS saved states, the RECT is missing or there is no memory. In
;             this case nothing is changed and PopClip must not be called.

%Method &PXC_THIS&.PushClip, uses xdi xsi, pRect:PRECT
  SetObject xsi
  .if pRect == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    xor eax, eax
  .elseif [xsi].dClipLevel >= PXC_CLIP_LEVELS
    DbgWarning "PixelCanvas.PushClip: too many nested areas"
    xor eax, eax
  .else
    .if [xsi].pClipStack == NULL
      MemAlloc PXC_CLIP_LEVELS*sizeof(PXC_CLIP)
      .if xax == NULL
        OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
        xor eax, eax
        ExitMethod
      .endif
      mov [xsi].pClipStack, xax
    .endif
    ;Save the current state
    mov eax, sizeof(PXC_CLIP)
    mul [xsi].dClipLevel
    mov xdi, [xsi].pClipStack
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
    mov xdi, [xsi].pClipStack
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
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Src:PXC_SOURCE, SavedClip:PXC_CLIP, pRow:POINTER
  local Tile:RECT, Area:RECT, sdWidth:SDWORD, sdHeight:SDWORD, dOfsX:DWORD, dOfsY:DWORD
  local pBuffer:POINTER, dIndex:DWORD, dCols:DWORD, dRows:DWORD, dDone:DWORD, pLine:POINTER
  local pFirst:POINTER, pSrcRow:POINTER, xDstStep:XWORD, xTileStep:XWORD, pRowProc:PPXC_RowProc
  local pTileRow:POINTER, xSrcStep:XWORD, dUpToEnd:DWORD
  local pLineMem:POINTER, dSplit:DWORD, bLine[PXC_TILE_PIXELS*4]:BYTE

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
  mov pRowProc, xax
  mov pRow, xbx

  ;Enter the area without using the clip stack
  invoke MemClone, addr SavedClip, addr [xsi].Clip, sizeof(PXC_CLIP)
  invoke Pxc_NestClip, addr [xsi].Clip, pDstRct
  mov pBuffer, NULL
  mov pLine, NULL
  mov pLineMem, NULL
  m2z dSplit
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

    ;Visible area
    mov eax, Area.right
    sub eax, Area.left
    mov dCols, eax
    mov eax, Area.bottom
    sub eax, Area.top
    mov dRows, eax

    ;Position inside of the tile at the left top corner: (Offset + Area.left) mod width
    mov eax, Offset_.x
    PXC_LimitReg eax
    add eax, Area.left
    cdq
    idiv sdWidth
    .if SDWORD ptr edx < 0
      add edx, sdWidth
    .endif
    mov dOfsX, edx
    mov eax, Offset_.y
    PXC_LimitReg eax
    add eax, Area.top
    cdq
    idiv sdHeight
    .if SDWORD ptr edx < 0
      add edx, sdHeight
    .endif
    mov dOfsY, edx

    ;If the area contains parts of more than one tile side by side, complete rows are put together
    ;first. Each one is used for all rows of the area that show the same row of the tile
    mov eax, dOfsX
    add eax, dCols
    mov ecx, sdWidth
    mov edx, dRows
    .if eax > ecx
      add ecx, ecx
      .if eax <= ecx && edx <= sdHeight                 ;2 parts, drawn only once
        mov eax, sdWidth
        sub eax, dOfsX
        mov dSplit, eax
        jmp @@Ready
      .endif
      lea xax, bLine
      mov ecx, dCols
      .if ecx > PXC_TILE_PIXELS
        mov eax, ecx
        shl xax, PXC_LOG2_PIXEL
        mov pLineMem, $MemAlloc(xax)
        .if xax == NULL
          OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
          jmp @@Restore
        .endif
      .endif
      mov pLine, xax
    .endif
@@Ready:

    mov eax, [xsi].dWidth
    shl xax, PXC_LOG2_PIXEL
    mov xDstStep, xax
    mov ecx, sdHeight
    mul xcx
    mov xTileStep, xax
    mov eax, Area.top
    add eax, [xsi].Clip.Origin.y
    mul [xsi].dWidth
    add eax, Area.left
    add eax, [xsi].Clip.Origin.x
    shl xax, PXC_LOG2_PIXEL
    add xax, [xsi].pPixels
    mov pFirst, xax

    mov eax, dOfsY                                      ;First row of the tile
    add eax, Tile.top
    mul Src.dWidth
    add eax, Tile.left
    shl xax, PXC_LOG2_PIXEL
    add xax, Src.pPixels
    mov pTileRow, xax
    mov eax, Src.dWidth
    shl xax, PXC_LOG2_PIXEL
    mov xSrcStep, xax
    mov eax, sdHeight
    sub eax, dOfsY
    mov dUpToEnd, eax                                   ;Rows up to the end of the tile

    .if eax >= dRows && pLine == NULL && dSplit == 0    ;The area shows one tile only
      mov eax, dOfsX
      shl xax, PXC_LOG2_PIXEL
      add xax, pTileRow
      mov xbx, xax
      mov xdi, pFirst
      .repeat
        invoke pRowProc, xdi, xbx, dCols, pRow
        add xbx, xSrcStep
        add xdi, xDstStep
        dec dRows
      .until ZERO?
      jmp @@Restore
    .endif

    m2z dIndex
    .repeat
      mov xdi, pTileRow                                 ;xdi -> First pixel of the row
      mov eax, dOfsX
      shl xax, PXC_LOG2_PIXEL
      add xax, xdi                                      ;xax -> First pixel to draw
      .if pLine != NULL
        mov ebx, sdWidth
        sub ebx, dOfsX                                  ;Pixels up to the end of the tile, < dCols
        mov xdx, xax
        mov eax, ebx
        shl eax, PXC_LOG2_PIXEL
        invoke MemClone, pLine, xdx, eax
        mov eax, sdWidth
        .if eax > dCols
          mov eax, dCols
        .endif
        mov dDone, eax
        sub eax, ebx
        .if !ZERO?
          shl eax, PXC_LOG2_PIXEL
          shl xbx, PXC_LOG2_PIXEL
          add xbx, pLine
          invoke MemClone, xbx, xdi, eax
        .endif
        mov ebx, dDone
        .while ebx < dCols                              ;Double the finished part
          mov eax, dCols
          sub eax, ebx
          .if eax > ebx
            mov eax, ebx
          .endif
          add dDone, eax
          shl eax, PXC_LOG2_PIXEL
          shl xbx, PXC_LOG2_PIXEL
          add xbx, pLine
          invoke MemClone, xbx, pLine, eax
          mov ebx, dDone
        .endw
        mov xax, pLine
      .endif
      mov pSrcRow, xax

      .if dSplit != 0
        mov xbx, xdi
        mov xdi, pFirst
        invoke pRowProc, xdi, pSrcRow, dSplit, pRow
        mov eax, dSplit
        mov ecx, dCols
        sub ecx, eax
        mov dDone, ecx
        shl xax, PXC_LOG2_PIXEL
        add xdi, xax
        invoke pRowProc, xdi, xbx, dDone, pRow
        jmp @@NextRow
      .endif

      mov xdi, pFirst
      mov ebx, dIndex
      .repeat
        invoke pRowProc, xdi, pSrcRow, dCols, pRow
        add xdi, xTileStep
        add ebx, sdHeight
      .until ebx >= dRows
    @@NextRow:
      mov xax, xDstStep
      add pFirst, xax
      mov xax, xSrcStep
      add pTileRow, xax
      dec dUpToEnd
      .if ZERO?                                         ;Continue with the first row of the tile
        mov ecx, sdHeight
        mul xcx
        sub pTileRow, xax
      .endif
      inc dIndex
      mov eax, dIndex
    .until eax >= dRows || eax >= sdHeight
  .endif
@@Restore:
  invoke MemClone, addr [xsi].Clip, addr SavedClip, sizeof(PXC_CLIP)
  .if pLineMem != NULL
    MemFree pLineMem
  .endif
  .if pBuffer != NULL
    MemFree pBuffer
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.BlitTransform
; Purpose:    Draw a part of a Pixelmap rotated, scaled, mirrored or sheared.
; Arguments:  Arg1: -> Source Pixelmap (or derived object). It may be this canvas.
;             Arg2: -> Source RECT. NULL = whole source. Parts outside of the source are not drawn.
;             Arg3: -> XFORM, same meaning as in GDI:
;                        x = x'*eM11 + y'*eM21 + eDx
;                        y = x'*eM12 + y'*eM22 + eDy
;                      (x', y') is relative to the left top corner of the source RECT, (x, y) to the
;                      current origin.
;             Arg4: Overall alpha, see Blit.
;             Arg5: PXC_BLT_xxx flags, see Blit. PXC_BLT_SMOOTH mixes 4 source pixels and draws the
;                   borders antialiased. It has no effect together with PXC_BLT_COLORKEY.
;             Arg6: Color key, see Blit.
; Return:     Nothing.
; Notes:      - Idea: Hector S. Enrique (HSE), Pixelmap2.BitBltRotate, based on the rotation code of
;               qWord (MASM32 forum, 31 March 2014).
;             - Whole-numbered coordinates are the corners of the pixels, as in RECTs. The identity
;               matrix gives the same result as Blit.
;             - The source is limited to 32767 x 32767 pixels, nothing is drawn if it is bigger.
;             - Nothing is drawn if the matrix can't be inverted or contains NaN or infinite values.
;             - PXC_BLT_SMOOTH is made for scales of 1/2 and more. If the image is smaller, some
;               source pixels have no influence on the result.
;             - Clipping doesn't change the visible pixels.

%Method &PXC_THIS&.BlitTransform, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, pXForm:POINTER, \
                                                    dAlpha:DWORD, dFlags:DWORD, dColorKey:DWORD
  local bTrans[sizeof(PXC_TRANS) + 32]:BYTE, bRow[sizeof(PXC_ROW) + 32]:BYTE
  local bEdgeRow[sizeof(PXC_ROW) + 32]:BYTE, bBuffer[4*(PXC_CHUNK + 8) + 32]:BYTE
  local Rct:RECT, Position:POINT, pCopy:POINTER, pKernel:POINTER, dRowFlags:DWORD
  local pSrcRow:POINTER

  SetObject xsi
  mov xdi, pSrcPxm
  .if xdi == NULL || pXForm == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if [xdi].$Obj(Pixelmap).hDIBSection == 0 || [xdi].$Obj(Pixelmap).pPixels == NULL
    ExitMethod
  .endif
  mov eax, [xsi].Clip.Rct.right
  cmp eax, [xsi].Clip.Rct.left
  jle @@EOM                                             ;Nothing visible
  invoke Pxc_IsFinite, pXForm, 6
  .if eax == FALSE
    ExitMethod
  .endif
  invoke Pxc_IsMoveOnly, pXForm, addr Position
  .if eax != FALSE
    mov ebx, dFlags
    and ebx, not PXC_BLT_SMOOTH
    OCall xsi.Blit, xdi, pSrcRct, Position, dAlpha, ebx, dColorKey
    ExitMethod
  .endif

  PXC_AlignRow xbx, bTrans
  assume xbx:ptr PXC_TRANS

  ;Visible part of the source
  .if pSrcRct == NULL
    m2z Rct.left
    m2z Rct.top
    m2m Rct.right, [xdi].$Obj(Pixelmap).dWidth, eax
    m2m Rct.bottom, [xdi].$Obj(Pixelmap).dHeight, eax
  .else
    invoke Pxc_NormRect, addr Rct, pSrcRct
  .endif
  xor edx, edx
  mov eax, Rct.left
  PXC_MaxReg eax, edx
  mov ecx, eax
  sub ecx, Rct.left
  mov [xbx].SrcPos.x, ecx
  mov Rct.left, eax
  mov ecx, Rct.right
  PXC_MinReg ecx, [xdi].$Obj(Pixelmap).dWidth
  sub ecx, eax
  jle @@EOM
  mov [xbx].dSrcCols, ecx
  mov eax, Rct.top
  PXC_MaxReg eax, edx
  mov ecx, eax
  sub ecx, Rct.top
  mov [xbx].SrcPos.y, ecx
  mov Rct.top, eax
  mov ecx, Rct.bottom
  PXC_MinReg ecx, [xdi].$Obj(Pixelmap).dHeight
  sub ecx, eax
  jle @@EOM
  mov [xbx].dSrcRows, ecx
  .if [xbx].dSrcCols > PXC_TRANS_LIMIT || [xbx].dSrcRows > PXC_TRANS_LIMIT
    DbgWarning "PixelCanvas.BlitTransform: the source is too big"
    ExitMethod
  .endif

  ;Rows and row procedures
  mov eax, dFlags
  .if eax & PXC_BLT_COLORKEY
    and eax, not PXC_BLT_SMOOTH
  .endif
  mov dRowFlags, eax
  and eax, PXC_BLT_SMOOTH
  mov [xbx].dSmooth, eax
  invoke CopyRect, addr [xbx].Vis, addr [xsi].Clip.Rct
  m2m [xbx].Origin.x, [xsi].Clip.Origin.x, eax
  m2m [xbx].Origin.y, [xsi].Clip.Origin.y, eax
  invoke Pxc_TransSetup, xbx, pXForm
  .if eax == FALSE
    ExitMethod
  .endif
  PXC_GetKernel xax
  mov pKernel, xax
  PXC_AlignRow xax, bRow
  mov [xbx].pRow, xax
  PXC_AlignRow xax, bEdgeRow
  mov [xbx].pEdgeRow, xax
  PXC_AlignRow xax, bBuffer
  mov [xbx].pBuffer, xax
  mov xdx, pKernel
  m2m [xbx].pSample, [xdx].PXC_KERNEL.pSampleNear, xax
  .if [xbx].dSmooth
    m2m [xbx].pSample, [xdx].PXC_KERNEL.pSampleLin, xax
    m2z [xbx].dOpaque
    m2z [xbx].dPremul
    mov eax, dRowFlags
    .if !(eax & (PXC_BLT_SRCALPHA or PXC_BLT_PREMUL))
      mov [xbx].dOpaque, PXC_MASK_ALPHA
    .elseif !(eax & PXC_BLT_PREMUL)
      mov [xbx].dPremul, TRUE
      m2m [xbx].pSample, [xdx].PXC_KERNEL.pSampleLinA, xax
    .endif
    ;The pixels are premultiplied now
    mov eax, dRowFlags
    mov ecx, PXC_BLT_PREMUL                             ;Border
    .if eax & PXC_BLT_ADD
      mov ecx, PXC_BLT_ADD
      mov eax, ecx
    .elseif eax & PXC_BLT_SUB
      mov ecx, PXC_BLT_SUB
      mov eax, ecx
    .elseif eax & (PXC_BLT_SRCALPHA or PXC_BLT_PREMUL)
      mov eax, ecx
    .else
      mov eax, PXC_BLT_COPY
    .endif
    mov dRowFlags, eax
    mov eax, ecx
    invoke Pxc_SetBlit, pKernel, [xbx].pEdgeRow, dAlpha, eax, 0
    mov [xbx].pEdgeProc, xax
  .endif
  invoke Pxc_SetBlit, pKernel, [xbx].pRow, dAlpha, dRowFlags, dColorKey
  .if xax == NULL
    ExitMethod
  .endif
  mov [xbx].pProc, xax
  m2z [xbx].dDirect
  mov xcx, pKernel
  .if xax == [xcx].PXC_KERNEL.pRowCopy
    inc [xbx].dDirect
  .endif

  ;Source pixels. A copy is needed if the source is this canvas or if the rows are too long
  mov eax, Rct.top
  mul [xdi].$Obj(Pixelmap).dWidth
  add eax, Rct.left
  shl xax, PXC_LOG2_PIXEL
  add xax, [xdi].$Obj(Pixelmap).pPixels
  mov [xbx].Smp.pPixels, xax
  m2m [xbx].Smp.dPitch, [xdi].$Obj(Pixelmap).dWidth, eax
  mov pCopy, NULL
  mov xax, [xdi].$Obj(Pixelmap).pPixels
  .if xax == [xsi].pPixels || [xbx].Smp.dPitch > PXC_TRANS_LIMIT
    m2m pSrcRow, [xbx].Smp.pPixels, xax
    mov eax, [xbx].dSrcCols
    mov [xbx].Smp.dPitch, eax
    mul [xbx].dSrcRows
    shl xax, PXC_LOG2_PIXEL
    mov pCopy, $MemAlloc(xax)
    .if xax == NULL
      OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
      ExitMethod
    .endif
    mov [xbx].Smp.pPixels, xax
    mov eax, [xdi].$Obj(Pixelmap).dWidth
    shl xax, PXC_LOG2_PIXEL
    mov xdi, xax
    invoke Pxc_CopyRows, pCopy, pSrcRow, xdi, [xbx].dSrcCols, [xbx].dSrcRows
  .endif

  m2m [xbx].dDstCols, [xsi].dWidth, eax
  invoke Pxc_TransDraw, xbx, [xsi].pPixels
  assume xbx:nothing
  .if pCopy != NULL
    MemFree pCopy
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.BlitRotated
; Purpose:    Draw a part of a Pixelmap rotated around its center and scaled.
; Arguments:  Arg1: -> Source Pixelmap (or derived object). It may be this canvas.
;             Arg2: -> Source RECT. NULL = whole source.
;             Arg3: Center X of the drawn image.
;             Arg4: Center Y of the drawn image.
;             Arg5: Angle in radians. Positive values turn the image clockwise.
;             Arg6: Scale, 1 = original size.
;             Arg7: Overall alpha, see Blit.
;             Arg8: PXC_BLT_xxx flags, see BlitTransform.
;             Arg9: Color key, see Blit.
; Return:     Nothing.
; Notes:      - Idea: Hector S. Enrique (HSE), Pixelmap2.BitBltRotate, based on the rotation code of
;               qWord (MASM32 forum, 31 March 2014).
;             - See BlitTransform.

%Method &PXC_THIS&.BlitRotated, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, r4X:REAL4, r4Y:REAL4, \
                                                  r4Angle:REAL4, r4Scale:REAL4, dAlpha:DWORD, \
                                                  dFlags:DWORD, dColorKey:DWORD
  local XForm:XFORM, Values[4]:REAL4, Rct:RECT

  SetObject xsi
  mov xdi, pSrcPxm
  .if xdi == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  m2m Values[0], r4X, eax
  m2m Values[4], r4Y, eax
  m2m Values[8], r4Angle, eax
  m2m Values[12], r4Scale, eax
  invoke Pxc_IsFinite, addr Values, 4
  .if eax == FALSE
    ExitMethod
  .endif
  mov eax, [xdi].$Obj(Pixelmap).dWidth
  mov ecx, [xdi].$Obj(Pixelmap).dHeight
  .if pSrcRct != NULL
    invoke Pxc_NormRect, addr Rct, pSrcRct
    mov eax, Rct.right
    sub eax, Rct.left
    mov ecx, Rct.bottom
    sub ecx, Rct.top
  .endif
  mov edi, eax
  mov ebx, ecx
  invoke Pxc_MakeRotation, addr XForm, edi, ebx, addr Values
  OCall xsi.BlitTransform, pSrcPxm, pSrcRct, addr XForm, dAlpha, dFlags, dColorKey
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

  mov ebx, dCount
  mov edi, sizeof(PXC_POINT)
  dec ebx
  .if ZERO?
    inc ebx
    xor edi, edi                                        ;Dot
  .endif
  OCall xsi.DrawSegments, pPoints, ebx, edi, r4Width, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.DrawSmoothDashes
; Purpose:    Draw antialiased connected lines with a pattern of dashes, dots and gaps.
; Arguments:  Arg1: -> PXC_POINT array.
;             Arg2: Number of points, at least 2.
;             Arg3: Line width in pixels, see DrawSmoothPolyline.
;             Arg4: Color, blended with its alpha value.
;             Arg5: -> REAL4 array, lengths in pixels: dash, gap, dash, gap ...
;             Arg6: Number of lengths. If it is odd, dashes and gaps change with each repetition.
;             Arg7: Start position in the pattern. Any value is allowed, also negative ones. Change it
;                   to move the pattern along the line.
; Return:     Nothing.
; Notes:      - Idea: Hector S. Enrique (HSE), smooth dashed lines of Pixelmap2.
;             - The pattern continues at the joints.
;             - The lengths are the ones of the center lines. The round ends make each dash longer and
;               each gap shorter by the line width. A dash with the length 0 is a dot.
;             - Negative lengths or a pattern with the length 0: nothing is drawn. Up to 80000h dashes
;               can be visible.
;             - See DrawSmoothPolyline. Each pixel is blended once.
;             - Clipping can change the coverage of a pixel by 1/255 because of rounding errors.

%Method &PXC_THIS&.DrawSmoothDashes, uses xbx xdi xsi, pPoints:PPXC_POINT, dCount:DWORD, r4Width:REAL4, \
                                                       dColor:DWORD, pDashes:POINTER, dDashes:DWORD, \
                                                       r4Offset:REAL4
  local Dash:PXC_DASH, pBuffer:POINTER

  SetObject xsi
  .if pPoints == NULL || pDashes == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if dCount < 2 || dDashes == 0
    ExitMethod
  .endif
  .if dCount > 100000h || dDashes > 100000h
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov eax, r4Width                                      ;Works also for the bits of a REAL4
  cmp eax, 0
  jle @@EOM
  mov eax, [xsi].Clip.Rct.right
  cmp eax, [xsi].Clip.Rct.left
  jle @@EOM                                             ;Nothing visible
  mov ebx, dCount
  shl ebx, 1
  invoke Pxc_IsFinite, pPoints, ebx
  .if eax != FALSE
    invoke Pxc_IsFinite, pDashes, dDashes
    .if eax != FALSE
      invoke Pxc_IsFinite, addr r4Width, 1
      .if eax != FALSE
        invoke Pxc_IsFinite, addr r4Offset, 1
      .endif
    .endif
  .endif
  .if eax == FALSE
    ExitMethod
  .endif
  m2m Dash.pPoints, pPoints, xax
  m2m Dash.dPoints, dCount, eax
  m2m Dash.pDashes, pDashes, xax
  m2m Dash.dDashes, dDashes, eax
  invoke Pxc_DashSetup, addr Dash, r4Offset, r4Width, addr [xsi].Clip
  .if eax == FALSE
    ExitMethod
  .endif

  invoke Pxc_DashPoints, addr Dash, NULL                ;Count the visible dashes
  .if eax == 0
    ExitMethod
  .endif
  .if eax > PXC_DASH_LIMIT
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov ebx, eax
  shl eax, $Log2(sizeof(PXC_POINT)) + 1
  mov pBuffer, $MemAlloc(xax)
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  invoke Pxc_DashPoints, addr Dash, pBuffer
  OCall xsi.DrawSegments, pBuffer, ebx, 2*sizeof(PXC_POINT), r4Width, dColor
  MemFree pBuffer
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.DrawSegments (private)
; Purpose:    Draw antialiased line segments with round ends.
; Arguments:  Arg1: -> PXC_POINT array, finite values.
;             Arg2: Number of segments, 1 to 100000h.
;             Arg3: BYTEs from the start point of a segment to the start point of the next one:
;                     sizeof(PXC_POINT): connected lines, 2*sizeof(PXC_POINT): separate lines,
;                     0: a dot, there is only one point.
;             Arg4: Line width in pixels.
;             Arg5: Color.
; Return:     Nothing.
; Note:       See DrawSmoothPolyline.

%Method &PXC_THIS&.DrawSegments, uses xbx xdi xsi, pPoints:PPXC_POINT, dSegs:DWORD, dStep:DWORD, \
                                                   r4Width:REAL4, dColor:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, pRow:POINTER, Line:PXC_LINE, sdY:SDWORD, dCols:DWORD
  local pInitProc:PPXC_LineInitProc, pLineProc:PPXC_LineRowProc, pCoverProc:PPXC_RowProc
  local pMemory:POINTER, pSorted:POINTER

  SetObject xsi
  mov eax, [xsi].Clip.Rct.right
  sub eax, [xsi].Clip.Rct.left
  mov dCols, eax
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

  m2m Line.dStep, dStep, eax
  mov Line.pEnds, NULL
  mov pSorted, NULL
  mov eax, dSegs
  mov Line.dSegs, eax
  mov ecx, sizeof(PXC_SEGMENT)
  mul ecx
  mov ebx, eax
  add eax, dCols                                        ;Coverage BYTEs behind the segments
  add eax, PXC_COVER_SLACK
  mov pMemory, $MemAlloc(xax)
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov Line.pSegments, xax
  add xax, xbx
  mov Line.pCover, xax

  invoke CopyRect, addr Line.Vis, addr [xsi].Clip.Rct
  PXC_GetKernel xdi
  m2m pInitProc, [xdi].PXC_KERNEL.pLineInit, xax
  m2m pLineProc, [xdi].PXC_KERNEL.pLineRow, xax
  m2m pCoverProc, [xdi].PXC_KERNEL.pRowCover, xax
  m2m Line.sdMin, [xsi].Clip.Origin.x, eax              ;Used as arguments of the init procedure
  m2m Line.sdMax, [xsi].Clip.Origin.y, eax
  invoke pInitProc, addr Line, pPoints
  .if eax != FALSE
    .if dSegs > PXC_SORT_LIMIT                          ;Don't check all segments in each row
      mov eax, Line.sdLast
      sub eax, Line.sdFirst
      lea eax, [ebx + 4*eax + 4]
      mov pSorted, $MemAlloc(xax)
      .if xax != NULL                                   ;It works also without this memory, but slower
        add xax, xbx
        mov xdi, xax
        invoke Pxc_LineSort, addr Line, pSorted, xdi
      .endif
    .endif
    mov xdi, Line.pCover                                ;Clear the coverage
    mov ecx, dCols
    xor eax, eax
    rep stosb

    m2m sdY, Line.sdFirst, eax
    .while SDWORD ptr eax <= Line.sdLast
      invoke Pxc_LineStep, addr Line, sdY
      .if eax != 0
        mov Line.sdMin, 7FFFFFFFh
        mov Line.sdMax, -1
        invoke pLineProc, addr Line, sdY

        ;Draw the touched part of the row
        mov ebx, Line.sdMax
        sub ebx, Line.sdMin
        .if SDWORD ptr ebx >= 0
          inc ebx                                       ;Pixel count
          mov eax, sdY
          mul [xsi].dWidth
          add eax, Line.sdMin
          shl xax, PXC_LOG2_PIXEL
          add xax, [xsi].pPixels
          mov xdx, xax
          mov eax, Line.sdMin
          sub eax, Line.Vis.left
          add xax, Line.pCover
          mov xdi, xax
          invoke pCoverProc, xdx, xdi, ebx, pRow
          mov ecx, ebx                                  ;Clear the coverage for the next row
          xor eax, eax
          rep stosb
        .endif
      .endif
      inc sdY
      mov eax, sdY
    .endw
  .endif
  .if pSorted != NULL
    MemFree pSorted
  .endif
  MemFree pMemory
MethodEnd


; ==================================================================================================
;    Smooth shapes
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.FillSmoothPolygon
; Purpose:    Fill an antialiased polygon.
; Arguments:  Arg1: -> PXC_POINT array. The last point is connected with the first one.
;             Arg2: Number of points.
;             Arg3: Color, blended with its alpha value.
;             Arg4: PXC_FILL_WINDING or PXC_FILL_ALTERNATE.
; Return:     Nothing.
; Note:       See FillSmoothPolyPolygon.

%Method &PXC_THIS&.FillSmoothPolygon, uses xbx xsi, pPoints:PPXC_POINT, dCount:DWORD, dColor:DWORD, \
                                                dFillMode:DWORD
  local dPoints:DWORD

  SetObject xsi
  m2m dPoints, dCount, eax
  lea xbx, dPoints
  OCall xsi.FillSmoothPolyPolygon, pPoints, xbx, 1, dColor, dFillMode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.FillSmoothPolyPolygon
; Purpose:    Fill an antialiased shape that consists of several polygons, for example with holes.
; Arguments:  Arg1: -> PXC_POINT array, the points of all polygons one after the other. The last point of
;                   each polygon is connected with its first one.
;             Arg2: -> DWORD array, number of points of each polygon.
;             Arg3: Number of polygons.
;             Arg4: Color, blended with its alpha value.
;             Arg5: Fill mode, like the ones of GDI:
;                     PXC_FILL_WINDING: a hole needs the opposite direction of its surroundings.
;                     PXC_FILL_ALTERNATE: areas that are covered an even number of times are holes.
; Return:     Nothing.
; Notes:      - Whole-numbered coordinates are pixel centers, as for the smooth lines. The corners of
;               a shape that fills the pixels 3 to 7 completely are at 2.5 and 7.5. NaN or infinite
;               values: nothing is drawn. Coordinates are limited to +/- 4194303 and rounded to
;               1/256 pixel.
;             - The coverage of a pixel is the exact area of the shape in this pixel. Each pixel is
;               blended once.
;             - Where edges cross each other inside of a pixel, or several edges share one, the
;               coverage of this pixel is an approximation.
;             - Clipping doesn't change the visible pixels.
;             - Up to 100000h points.

%Method &PXC_THIS&.FillSmoothPolyPolygon, uses xbx xdi xsi, pPoints:PPXC_POINT, pCounts:POINTER, \
                                          dPolygons:DWORD, dColor:DWORD, dFillMode:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Poly:PXC_POLY, dTotal:DWORD, dLeft:DWORD, dZero:DWORD
  local pMemory:POINTER, bMemory[PXC_POLY_STACK]:BYTE

  SetObject xsi
  .if dPolygons == 0
    ExitMethod
  .endif
  .if pPoints == NULL || pCounts == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  .if dFillMode > PXC_FILL_ALTERNATE
    DbgWarning "PixelCanvas.FillSmoothPolyPolygon: unknown fill mode"
    ExitMethod
  .endif

  ;Visible area relative to the origin
  mov eax, [xsi].Clip.Rct.left
  sub eax, [xsi].Clip.Origin.x
  .if SDWORD ptr eax > PXC_POLY_RANGE
    ExitMethod                                          ;The origin is too far away
  .elseif SDWORD ptr eax < -PXC_POLY_RANGE
    mov eax, -PXC_POLY_RANGE
  .endif
  mov Poly.Vis.left, eax
  mov ecx, [xsi].Clip.Rct.right
  sub ecx, [xsi].Clip.Origin.x
  mov Poly.Vis.right, ecx
  mov eax, [xsi].Clip.Rct.top
  sub eax, [xsi].Clip.Origin.y
  mov Poly.Vis.top, eax
  mov ecx, [xsi].Clip.Rct.bottom
  sub ecx, [xsi].Clip.Origin.y
  mov Poly.Vis.bottom, ecx

  ;Number of points
  xor eax, eax
  mov xdx, pCounts
  mov ecx, dPolygons
  .repeat
    .if DWORD ptr [xdx] > 100000h
      mov eax, 100001h
      .break
    .endif
    add eax, [xdx]
    .break .if eax > 100000h
    add xdx, sizeof(DWORD)
    dec ecx
  .until ZERO?
  .if eax > 100000h
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov dTotal, eax
  .if eax == 0
    ExitMethod
  .endif
  invoke Pxc_PolyBounds, addr Poly, pPoints, eax
  .if eax == FALSE
    ExitMethod
  .endif

  PXC_AlignRow xax, bRow
  mov Poly.pRow, xax
  invoke Pxc_SetTint, Poly.pRow, dColor
  .if eax == 0
    ExitMethod
  .endif
  mov ebx, eax                                          ;Alpha
  PXC_GetKernel xdi
  m2m Poly.pCoverProc, [xdi].PXC_KERNEL.pRowCover, xax
  .if ebx == 255
    mov eax, dColor
    RGB2BGR eax
    and eax, PXC_MASK_RGB
    mov xcx, Poly.pRow
    PXC_Splat8 [xcx].PXC_ROW.Value, eax
    m2m Poly.pSolidProc, [xdi].PXC_KERNEL.pFillColor, xax
  .else
    invoke Pxc_SetFill, xdi, Poly.pRow, dColor, PXC_OP_BLEND
    mov Poly.pSolidProc, xax
  .endif

  ;Memory: edge lists, changes and marks of a row (these begin with 0), edges and coverage of a row
  mov ecx, Poly.Vis.bottom
  sub ecx, Poly.Vis.top
  shl ecx, $Log2(sizeof(POINTER)) - 2                   ;DWORDs
  mov edi, ecx
  mov edx, Poly.dCols
  lea ecx, [ecx + edx + 2]
  shr edx, 5
  lea ecx, [ecx + edx + 3]
  inc ecx
  and ecx, -2                                           ;Multiple of 8 BYTEs
  mov dZero, ecx
  mov eax, dTotal
  mov ecx, sizeof(PXC_EDGE)
  mul ecx
  mov ebx, eax
  mov ecx, dZero
  lea eax, [ebx + 4*ecx + PXC_COVER_SLACK]
  add eax, Poly.dCols
  .if eax <= PXC_POLY_STACK - 8
    m2z pMemory
    lea xax, bMemory
    add xax, 7
    and xax, -8
  .else
    mov pMemory, $MemAlloc(xax)
    .if xax == NULL
      OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
      ExitMethod
    .endif
  .endif
  mov Poly.pHeads, xax
  lea xcx, [xax + 4*xdi]
  mov Poly.pSums, xcx
  mov edx, Poly.dCols
  lea xcx, [xcx + 4*xdx + 8]
  mov Poly.pBits, xcx
  mov xdi, xax
  mov ecx, dZero
  xor eax, eax
  mov Poly.pActive, xax
  rep stosd
  mov Poly.pEdges, xdi
  add xdi, xbx
  mov Poly.pCover, xdi
  m2m Poly.dFillMode, dFillMode, eax

  mov xdi, pPoints
  mov xbx, pCounts
  m2m dLeft, dPolygons, eax
  .repeat
    .if DWORD ptr [xbx] != 0
      invoke Pxc_PolyEdges, addr Poly, xdi, DWORD ptr [xbx]
      mov ecx, [xbx]
      shl ecx, $Log2(sizeof(PXC_POINT))
      add xdi, xcx
    .endif
    add xbx, sizeof(DWORD)
    dec dLeft
  .until ZERO?

  mov eax, Poly.Vis.top
  add eax, [xsi].Clip.Origin.y
  mul [xsi].dWidth
  add eax, Poly.Vis.left
  add eax, [xsi].Clip.Origin.x
  shl xax, PXC_LOG2_PIXEL
  add xax, [xsi].pPixels
  mov xbx, xax
  mov edi, [xsi].dWidth
  shl xdi, PXC_LOG2_PIXEL
  invoke Pxc_PolyDraw, addr Poly, xbx, xdi
  .if pMemory != NULL
    MemFree pMemory
  .endif
MethodEnd



; ==================================================================================================
;    Smooth circles
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.MakeRadialTable
; Purpose:    Calculate a color table for FillRadial.
; Arguments:  Arg1: -> Table, receives 256 DWORDs (pixels). The first one is the center.
;             Arg2: Color where the intensity is 1.
;             Arg3: Color where the intensity is 0. Use a transparent color for a glow.
;             Arg4: Course of the intensity from the center (r = 0) to the edge (r = 1):
;                     PXC_RADIAL_FALL: (1 - r)^exponent
;                     PXC_RADIAL_RISE: r^exponent
;                     PXC_RADIAL_RING: (1 - |r - position|/(1 - position))^exponent
;             Arg5: Exponent, > 0. 1 = linear.
;             Arg6: Position of the ring, 0 <= position < 1. Only used by PXC_RADIAL_RING.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Notes:      - Idea: Hector S. Enrique (HSE), light and lens effects of Pixelmap2. For example,
;               FALL with exponent 2 is similar to Flare, FALL 0.75 to Lens1, RISE 6 to Lens2,
;               RISE 1 to Lens3 and RING 3 at the position 0.9 to Lens4.
;             - All 4 channels are mixed. For a glow, use the same color with alpha = 0 as Arg3.

%Method &PXC_THIS&.MakeRadialTable, uses xsi, pTable:POINTER, dColor1:DWORD, dColor0:DWORD, \
                                              dCurve:DWORD, r4Exponent:REAL4, r4Pos:REAL4
  SetObject xsi
  .if pTable == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    xor eax, eax
    ExitMethod
  .endif
  .if dCurve != PXC_RADIAL_RING
    m2z r4Pos
  .endif
  invoke Pxc_IsFinite, addr r4Exponent, 1
  .if eax != FALSE
    mov eax, r4Pos
    .if eax == 80000000h                                ;-0
      xor eax, eax
      mov r4Pos, eax
    .endif
    ;These comparisons work also for the bits of a REAL4
    .if dCurve > PXC_RADIAL_RING || SDWORD ptr r4Exponent <= 0 || eax >= 3F800000h
      DbgWarning "PixelCanvas.MakeRadialTable: invalid argument"
      xor eax, eax
      ExitMethod
    .endif
    invoke Pxc_RadialTable, pTable, dColor1, dColor0, dCurve, r4Exponent, r4Pos
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.FillRadial
; Purpose:    Fill an antialiased circle with a radial gradient, for example a glow or a light.
; Arguments:  Arg1: Center X.
;             Arg2: Center Y.
;             Arg3: Radius in pixels.
;             Arg4: -> 256 pixels from the center to the edge, see MakeRadialTable. Their alpha
;                   channels are used.
;             Arg5: Overall alpha, 0..255. Bigger values are treated as 255.
;             Arg6: 0 = blend, PXC_BLT_ADD = add, PXC_BLT_SUB = subtract. Other flags are ignored.
; Return:     Nothing.
; Notes:      - Idea: Hector S. Enrique (HSE), light and lens effects of Pixelmap2.
;             - Whole-numbered coordinates are pixel centers. NaN, infinite values or values that are
;               not in the range of +/- 4194303: nothing is drawn.
;             - Clipping doesn't change the visible pixels.

%Method &PXC_THIS&.FillRadial, uses xbx xdi xsi, r4X:REAL4, r4Y:REAL4, r4Radius:REAL4, pTable:POINTER, \
                                                 dAlpha:DWORD, dFlags:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, Values[3]:REAL4, pRowProc:POINTER

  SetObject xsi
  .if pTable == NULL
    OCall xsi.ErrorReport, NULL, PXM_INVALID_POINTER
    ExitMethod
  .endif
  mov eax, [xsi].Clip.Rct.right
  cmp eax, [xsi].Clip.Rct.left
  jle @@EOM                                             ;Nothing visible
  m2m Values[0], r4X, eax
  m2m Values[4], r4Y, eax
  m2m Values[8], r4Radius, eax
  cmp eax, 0                                            ;Works also for the bits of a REAL4
  jle @@EOM
  invoke Pxc_CirclePos, addr Values, 3, [xsi].Clip.Origin.x, [xsi].Clip.Origin.y
  .if eax == FALSE
    ExitMethod
  .endif

  PXC_AlignRow xbx, bRow
  PXC_GetKernel xdi
  mov ecx, dFlags
  and ecx, PXC_BLT_ADD or PXC_BLT_SUB
  or ecx, PXC_BLT_SRCALPHA
  mov eax, ecx
  invoke Pxc_SetBlit, xdi, xbx, dAlpha, eax, 0
  .if xax != NULL
    mov pRowProc, xax
    invoke Pxc_RadialDraw, pRowProc, xbx, [xdi].PXC_KERNEL.pRadialRow, pTable, addr Values, \
                           addr [xsi].Clip.Rct, [xsi].pPixels, [xsi].dWidth
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.DrawSmoothArc
; Purpose:    Draw an antialiased arc with round ends or a circle line.
; Arguments:  Arg1: Center X.
;             Arg2: Center Y.
;             Arg3: Radius of the middle of the line.
;             Arg4: Start angle in radians. 0 = right side, pi/2 = lower side.
;             Arg5: Sweep angle in radians, positive values are drawn clockwise. +/- 2*pi and more give
;                   a complete circle, 0 a dot.
;             Arg6: Line width in pixels, see DrawSmoothPolyline.
;             Arg7: Color, blended with its alpha value.
; Return:     Nothing.
; Notes:      - Idea: Hector S. Enrique (HSE), smooth arcs of Pixelmap2.
;             - The coverage of a pixel follows from its exact distance to the arc. There are no line
;               segments and each pixel is blended once.
;             - Whole-numbered coordinates are pixel centers. NaN, infinite values or values that are
;               not in the range of +/- 4194303: nothing is drawn.
;             - Clipping doesn't change the visible pixels.

%Method &PXC_THIS&.DrawSmoothArc, uses xbx xdi xsi, r4X:REAL4, r4Y:REAL4, r4Radius:REAL4, r4Start:REAL4, \
                                                    r4Sweep:REAL4, r4Width:REAL4, dColor:DWORD
  local bRow[sizeof(PXC_ROW) + 32]:BYTE, bArc[sizeof(PXC_ARC) + 32]:BYTE, Values[6]:REAL4
  local pKernel:POINTER

  SetObject xsi
  mov eax, [xsi].Clip.Rct.right
  cmp eax, [xsi].Clip.Rct.left
  jle @@EOM                                             ;Nothing visible
  m2m Values[0], r4X, eax
  m2m Values[4], r4Y, eax
  m2m Values[12], r4Start, eax
  m2m Values[16], r4Sweep, eax
  m2m Values[20], r4Width, eax
  cmp eax, 0                                            ;Works also for the bits of a REAL4
  jle @@EOM
  mov eax, r4Radius
  .if eax == 80000000h                                  ;-0
    xor eax, eax
  .endif
  mov Values[8], eax
  cmp eax, 0
  jl @@EOM
  invoke Pxc_CirclePos, addr Values, 6, [xsi].Clip.Origin.x, [xsi].Clip.Origin.y
  .if eax == FALSE
    ExitMethod
  .endif
  PXC_AlignRow xbx, bRow
  invoke Pxc_SetTint, xbx, dColor
  .if eax != 0
    PXC_AlignRow xdi, bArc
    invoke Pxc_ArcSetup, xdi, addr Values
    PXC_GetKernel xcx
    mov pKernel, xcx
    invoke Pxc_ArcDraw, pKernel, xbx, xdi, addr [xsi].Clip.Rct, [xsi].pPixels, [xsi].dWidth
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelCanvas.FillSmoothPie
; Purpose:    Fill an antialiased circle, ring, pie slice or a part of a ring.
; Arguments:  Arg1: Center X.
;             Arg2: Center Y.
;             Arg3: Outer radius.
;             Arg4: Inner radius. 0 = no hole.
;             Arg5: Start angle in radians. 0 = right side, pi/2 = lower side.
;             Arg6: Sweep angle in radians, positive values are clockwise. +/- 2*pi and more fill the
;                   complete circle or ring.
;             Arg7: Color, blended with its alpha value.
; Return:     Nothing.
; Notes:      - Idea: Hector S. Enrique (HSE), rings and pie slices of Pixelmap2.
;             - The outline is a polygon, its distance to the circle is less than 1/64 pixel (radius
;               up to 50000). See FillSmoothPolyPolygon for the coordinates and limits.

%Method &PXC_THIS&.FillSmoothPie, uses xbx xdi xsi, r4X:REAL4, r4Y:REAL4, r4Radius:REAL4, r4Inner:REAL4, \
                                                    r4Start:REAL4, r4Sweep:REAL4, dColor:DWORD
  local Values[5]:REAL4, dCounts[2]:DWORD, dPolygons:DWORD, pPoints:POINTER, dInner:DWORD, dFull:DWORD
  local bPoints[PXC_PIE_STACK*sizeof(PXC_POINT)]:BYTE, pMemory:POINTER

  SetObject xsi
  m2m Values[0], r4X, eax
  m2m Values[4], r4Y, eax
  m2m Values[12], r4Start, eax
  m2m Values[8], r4Inner, eax
  .if eax == 80000000h                                  ;-0
    xor eax, eax
    mov r4Inner, eax
  .endif
  cmp eax, 0                                            ;Works also for the bits of a REAL4
  jl @@EOM
  cmp eax, r4Radius                                     ;Also if the radius is <= 0
  jge @@EOM
  mov eax, r4Sweep
  mov Values[16], eax
  and eax, 7FFFFFFFh
  jz @@EOM
  mov dFull, FALSE
  .if eax >= 40C90FDBh && eax < 7F800000h               ;2*pi, REAL4
    mov Values[16], 40C90FDBh
    mov dFull, TRUE
  .endif
  invoke Pxc_IsFinite, addr Values, 5
  .if eax != FALSE
    invoke Pxc_IsFinite, addr r4Radius, 1
  .endif
  .if eax == FALSE
    ExitMethod
  .endif

  ;Number of points
  mov dPolygons, 1
  m2z dInner
  m2m Values[8], r4Radius, eax
  invoke Pxc_PiePoints, NULL, addr Values, FALSE
  inc eax
  mov dCounts[0], eax
  mov ebx, eax
  .if r4Inner != 0
    m2m Values[8], r4Inner, eax
    invoke Pxc_PiePoints, NULL, addr Values, TRUE
    inc eax
    mov dInner, eax
    add ebx, eax
    .if dFull
      mov dCounts[4], eax
      inc dPolygons
    .else
      mov dCounts[0], ebx
    .endif
  .elseif !dFull                                        ;The center
    inc ebx
    inc dCounts[0]
  .endif

  mov pMemory, NULL
  lea xax, bPoints
  .if ebx > PXC_PIE_STACK
    mov eax, ebx
    shl eax, $Log2(sizeof(PXC_POINT))
    mov pMemory, $MemAlloc(xax)
    .if xax == NULL
      OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
      ExitMethod
    .endif
  .endif
  mov pPoints, xax
  m2m Values[8], r4Radius, eax
  invoke Pxc_PiePoints, pPoints, addr Values, FALSE
  inc eax
  lea xdi, [sizeof(PXC_POINT)*xax]
  add xdi, pPoints
  .if dInner != 0
    m2m Values[8], r4Inner, eax
    invoke Pxc_PiePoints, xdi, addr Values, TRUE
  .elseif !dFull
    m2m [xdi].PXC_POINT.x, r4X, eax
    m2m [xdi].PXC_POINT.y, r4Y, eax
  .endif
  lea xbx, dCounts
  OCall xsi.FillSmoothPolyPolygon, pPoints, xbx, dPolygons, dColor, PXC_FILL_WINDING
  .if pMemory != NULL
    MemFree pMemory
  .endif
MethodEnd

endif
