; ==================================================================================================
; Title:      ChartHeatSeries.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of ChartHeatSeries_SCL objects.
; Notes:      Version C.1.1, December 2026
;               - Renamed to ChartHeatSeries_SCL. BuildImage and FindRange are separate methods.
;             Version C.1.0, December 2026
;               - Initial release.
;                 The visible part of the grid is rendered into a 32 bit DIB, that is cached and
;                 rebuilt only when the data range, the scales, the plot area, the palette or the
;                 series flags change. The effort depends on the plot size and the number of visible
;                 cells, but not on the size of the cells.
; ==================================================================================================



; ==================================================================================================
;    Color palettes
; ==================================================================================================

CHT_HEAT_STOPS    equ   9                               ;Equidistant colors of each palette

.const
;Colors in DIB notation: 00RRGGBBh. Same order as the CHTHEAT_PALETTE_xxx enumeration.
dChtHeatStops     DWORD   0440154h, 0472D7Bh, 03B528Bh, 02C728Eh, 021918Ch  ;Viridis
                  DWORD   028AE80h, 05EC962h, 0ADDC30h, 0FDE725h
                  DWORD   0000004h, 0210C4Ah, 057106Eh, 08A226Ah, 0BC3754h  ;Inferno
                  DWORD   0E45A31h, 0F98E09h, 0F9CB35h, 0FCFFA4h
                  DWORD   0F7FBFFh, 0DEEBF7h, 0C6DBEFh, 09ECAE1h, 06BAED6h  ;Blues
                  DWORD   04292C6h, 02171B5h, 008519Ch, 008306Bh
                  DWORD   02166ACh, 04393C3h, 092C5DEh, 0D1E5F0h, 0F7F7F7h  ;Blue - White - Red
                  DWORD   0FDDBC7h, 0F4A582h, 0D6604Dh, 0B2182Bh
                  DWORD   000007Fh, 00000FFh, 0007FFFh, 000FFFFh, 07FFF7Fh  ;Rainbow
                  DWORD   0FFFF00h, 0FF7F00h, 0FF0000h, 07F0000h
                  DWORD   0000000h, 0202020h, 0404040h, 0606060h, 0808080h  ;Gray
                  DWORD   09F9F9Fh, 0BFBFBFh, 0DFDFDFh, 0FFFFFFh

cChtHeatMaxIndex  REAL4   255.0                         ;Last index of the color table
.code

; --------------------------------------------------------------------------------------------------
; Macro:      ChtHeatIndex
; Purpose:    Convert a value to an index of the color table.
; Arguments:  Arg1: Destination DWORD variable.
;             Arg2: REAL8 factor = 255/(ZMax - ZMin).
;             st(0) = Value. It is removed from the FPU stack.
;             Expects xsi -> ChartHeatSeries.
; Return:     Arg1 = Index or -1 if the value is a NaN.
;             Changes only the CPU flags.

ChtHeatIndex macro Dst:req, Factor:req
  fsub [xsi].ScaleZ.fScaleMin
  fmul Factor
  fcomi st(0), st(0)
  .if PARITY?                                           ;;NaN
    fUnload
    mov Dst, -1
  .else
    fldz                                                ;;0 | v
    fcomi st(0), st(1)
    .if !CARRY?                                         ;;0 >= v
      fxch
    .endif
    fUnload                                             ;;Max(0, v)
    fld cChtHeatMaxIndex                                ;;255 | v
    fcomi st(0), st(1)
    .if CARRY?                                          ;;255 < v
      fxch
    .endif
    fUnload                                             ;;Min(255, v)
    fistp Dst
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      ChtHeatToCol / ChtHeatToRow
; Purpose:    Convert a device coordinate to a column or row position (not yet rounded down).
; Arguments:  Arg1: Device coordinate (SDWORD variable). It is modified.
;             Expects xsi -> ChartHeatSeries, xdi -> ChartWnd, xbx -> Y scale and
;             [xsi].pData -> (XMin, YMin, XMax, YMax).
; Return:     st(0) = Position. Changes eax, xcx.

ChtHeatToCol macro Pos:req
  mov eax, [xdi].PlotRect.left
  sub Pos, eax
  mov xcx, [xsi].pData
  fild Pos
  fdiv [xdi].ScaleX.fScaleFactor
  fadd [xdi].ScaleX.fScaleMin
  fsub CHT_FLOAT ptr [xcx]                              ;;Distance from XMin
  fimul [xsi].dCols
  fld CHT_FLOAT ptr [xcx + 2*sizeof(CHT_FLOAT)]
  fsub CHT_FLOAT ptr [xcx]
  fdivp st(1), st(0)
endm

ChtHeatToRow macro Pos:req
  mov eax, [xdi].PlotRect.bottom
  sub eax, Pos
  mov Pos, eax
  mov xcx, [xsi].pData
  fild Pos
  fdiv [xbx].CHT_SCALE_DATA.fScaleFactor
  fadd [xbx].CHT_SCALE_DATA.fScaleMin
  fsub CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]          ;;Distance from YMin
  fimul [xsi].dRows
  fld CHT_FLOAT ptr [xcx + 3*sizeof(CHT_FLOAT)]
  fsub CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]
  fdivp st(1), st(0)
endm

;Load xdi -> ChartWnd and xbx -> Y scale of the series
ChtHeatGetScales macro
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)
  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif
endm



; ==================================================================================================
;    ChartHeatSeries_SCL implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.BuildImage
; Purpose:    Calculate the pixels of the image. A pixel that covers several cells gets the color of
;             their mean value. Cells without value are ignored.
; Arguments:  Arg1: -> CHT_HEAT_IMAGE.
; Return:     Nothing.

Method ChartHeatSeries_SCL.BuildImage, uses xbx xdi xsi, pImage:POINTER
  local r8Factor:REAL8, dIndex:DWORD, dImageW:DWORD, dImageH:DWORD, dPosX:DWORD, dPosY:DWORD
  local dColFrom:DWORD, dColTo:DWORD, dRowFrom:DWORD, dRowTo:DWORD, dValueCount:DWORD
  local dLastCol:DWORD, dPrevFrom:DWORD, dPrevTo:DWORD, dRowSize:DWORD, NoDataColor:DWORD
  local pColIndices:POINTER, pRowIndices:POINTER, pRowData:POINTER

  SetObject xsi
  mov xcx, pImage
  fld [xcx].CHT_HEAT_IMAGE.r8Factor
  fstp r8Factor
  m2m pColIndices, [xcx].CHT_HEAT_IMAGE.pColIndices, xax
  m2m pRowIndices, [xcx].CHT_HEAT_IMAGE.pRowIndices, xax
  m2m dImageW, [xcx].CHT_HEAT_IMAGE.dImageW, eax
  m2m dImageH, [xcx].CHT_HEAT_IMAGE.dImageH, eax
  m2m NoDataColor, [xcx].CHT_HEAT_IMAGE.NoDataColor, eax

  mov eax, [xsi].dCols
  imul eax, eax, sizeof(CHT_FLOAT)
  mov dRowSize, eax

  mov xdi, [xcx].CHT_HEAT_IMAGE.pPixels                 ;xdi -> Pixel
  mov dPrevFrom, -1
  mov dPrevTo, -1
  m2z dPosY
  mov eax, dPosY
  .while eax < dImageH
    ;Get the rows covered by this pixel row
    mov xcx, pRowIndices
    mov edx, [xcx + 4*xax]
    mov dRowTo, edx
    mov eax, [xcx + 4*xax + sizeof(DWORD)]
    inc eax
    .if (SDWORD ptr eax > edx) || ([xsi].dFlags & CHT_SERIES_NO_DECIMATION)
      mov eax, edx
    .endif
    mov dRowFrom, eax

    .if (eax == dPrevFrom) && (edx == dPrevTo)
      ;Same cells as the line above => copy it
      mov ecx, dImageW
      shl xcx, 2
      mov xdx, xdi
      sub xdx, xcx                                      ;xdx -> Line above
      mov ecx, dImageW
      .while ecx != 0
        mov eax, [xdx]
        mov [xdi], eax
        add xdx, sizeof(DWORD)
        add xdi, sizeof(DWORD)
        dec ecx
      .endw
    .else
      mov dPrevFrom, eax
      mov dPrevTo, edx

      ;pRowData -> First value of row dRowFrom
      mov ecx, dRowSize
      mul xcx
      add xax, [xsi].pValues
      mov pRowData, xax

      mov dLastCol, -1
      m2z dPosX
      mov eax, dPosX
      .while eax < dImageW
        ;Get the columns covered by this pixel
        mov xcx, pColIndices
        mov edx, [xcx + 4*xax]
        mov dColFrom, edx
        mov eax, [xcx + 4*xax + sizeof(DWORD)]
        dec eax
        .if (SDWORD ptr eax < edx) || ([xsi].dFlags & CHT_SERIES_NO_DECIMATION)
          mov eax, edx
        .endif
        mov dColTo, eax

        mov ecx, dRowFrom
        .if (eax == edx) && (ecx == dRowTo)
          .if edx == dLastCol
            mov eax, [xdi - sizeof(DWORD)]              ;Same cell as the previous pixel
            jmp @@SetPixel
          .endif
          mov dLastCol, edx
          mov xcx, pRowData
          fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)*xdx]
        .else
          ;Mean value of all cells with data
          mov dLastCol, -1
          m2z dValueCount
          fldz                                          ;Sum
          mov xcx, pRowData
          mov ebx, dRowFrom
          .while ebx <= dRowTo
            mov edx, dColFrom
            .while edx <= dColTo
              fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)*xdx]
              fcomi st(0), st(0)
              .if PARITY?                               ;NaN
                fUnload
              .else
                faddp st(1), st(0)
                inc dValueCount
              .endif
              inc edx
            .endw
            mov eax, dRowSize
            add xcx, xax
            inc ebx
          .endw
          fidiv dValueCount                             ;0/0 = NaN if there is no data
        .endif

        ChtHeatIndex dIndex, r8Factor
        mov eax, dIndex
        .if eax == -1
          mov eax, NoDataColor
        .else
          mov eax, DWORD ptr [xsi + 4*xax].dColorTable
        .endif
      @@SetPixel:
        mov [xdi], eax
        add xdi, sizeof(DWORD)
        inc dPosX
        mov eax, dPosX
      .endw
    .endif

    inc dPosY
    mov eax, dPosY
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.CalcScaleZ
; Purpose:    Compute the range and the title of the color scale.
; Arguments:  None.
; Return:     Nothing.

Method ChartHeatSeries_SCL.CalcScaleZ, uses xsi
  local cBuffer[512]:CHR, fTemp:CHT_FLOAT

  SetObject xsi

  ;In auto mode, the setup values follow the data => the setup dialog shows the current range
  .ifBitSet [xsi].ScaleZ.dFlags, CHT_SCALE_AUTO_MIN
    s2s [xsi].ScaleZ.fSetupMin, [xsi].ScaleZ.fDataMin, xax, xcx
  .endif
  .ifBitSet [xsi].ScaleZ.dFlags, CHT_SCALE_AUTO_MAX
    s2s [xsi].ScaleZ.fSetupMax, [xsi].ScaleZ.fDataMax, xax, xcx
  .endif

  fld [xsi].ScaleZ.fSetupMax
  fld [xsi].ScaleZ.fSetupMin                            ;Min | Max
  fcomi st(0), st(1)
  .if ZERO?                                             ;Min = Max. Widen it like ChartWnd.Calc
    fld st(0)
    fabs
    fmul cChtRelBump                                    ;d | Min | Max
    fld1                                                ;1 | d | Min | Max
    fcomi st(0), st(1)
    .if !CARRY?                                         ;1 >= d
      fxch
    .endif
    fUnload                                             ;Max(1, d) | Min | Max
    faddp st(2), st(0)                                  ;Min | Max
  .elseif !CARRY?                                       ;Min > Max
    fxch
  .endif
  fstp [xsi].ScaleZ.fScaleMin
  fstp [xsi].ScaleZ.fScaleMax

  ;Title = Description [Unit]
  invoke StrDispose, [xsi].ScaleZ.pTitle
  m2z [xsi].ScaleZ.pTitle
  m2z CHR ptr cBuffer[0]
  .if [xsi].ScaleZ.pDescription != NULL
    invoke StrCCopy, addr cBuffer, [xsi].ScaleZ.pDescription, lengthof cBuffer - 1
  .endif
  .if [xsi].ScaleZ.pUnit != NULL
    .if CHR ptr cBuffer[0] != 0
      invoke StrCCat, addr cBuffer, $OfsCStr(" "), lengthof cBuffer - 1
    .endif
    invoke StrCCat, addr cBuffer, $OfsCStr("["), lengthof cBuffer - 1
    invoke StrCCat, addr cBuffer, [xsi].ScaleZ.pUnit, lengthof cBuffer - 1
    invoke StrCCat, addr cBuffer, $OfsCStr("]"), lengthof cBuffer - 1
  .endif
  .if CHR ptr cBuffer[0] != 0
    mov [xsi].ScaleZ.pTitle, $invoke(StrNew, addr cBuffer)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.CellAt
; Purpose:    Find the cell at a position.
; Arguments:  Arg1: X device coordinate.
;             Arg2: Y device coordinate.
;             Arg3: -> DWORD receiving the column, -1 if there is no cell.
;             Arg4: -> DWORD receiving the row, -1 if there is no cell.
; Return:     eax = TRUE if there is a cell, otherwise FALSE.

Method ChartHeatSeries_SCL.CellAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, pCol:POINTER, pRow:POINTER
  local dCol:DWORD, dRow:DWORD, dFound:DWORD

  SetObject xsi
  mov dCol, -1
  mov dRow, -1
  mov dFound, FALSE
  mov eax, sdX
  mov ecx, sdY
  .if (SDWORD ptr eax >= [xsi].ImageRect.left) && (SDWORD ptr eax < [xsi].ImageRect.right) && \
      (SDWORD ptr ecx >= [xsi].ImageRect.top) && (SDWORD ptr ecx < [xsi].ImageRect.bottom)
    ChtHeatGetScales
    ChtHeatToCol sdX
    fRndDn
    fistp dCol
    ChtHeatToRow sdY
    fRndDn
    fistp dRow
    assume xdi:NOTHING

    ;Rounding at the edges
    .if SDWORD ptr dCol < 0
      m2z dCol
    .endif
    .if SDWORD ptr dRow < 0
      m2z dRow
    .endif
    mov eax, [xsi].dCols
    .if dCol >= eax
      dec eax
      mov dCol, eax
    .endif
    mov eax, [xsi].dRows
    .if dRow >= eax
      dec eax
      mov dRow, eax
    .endif
    mov dFound, TRUE
  .endif
  mov xcx, pCol
  m2m DWORD ptr [xcx], dCol, eax
  mov xcx, pRow
  m2m DWORD ptr [xcx], dRow, eax
  mov eax, dFound
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.DecBuild
; Purpose:    Build the image of the visible cells if something changed since the last build.
;             For each pixel column and row, the index of the cell at that position is calculated
;             first. If a pixel covers several cells, it gets the color of their mean value.
; Arguments:  None.
; Return:     eax = TRUE if there is an image to draw, otherwise FALSE.

Method ChartHeatSeries_SCL.DecBuild, uses xbx xdi xsi
  local Key:CHT_HEAT_KEY, Image:CHT_HEAT_IMAGE, dIndex:DWORD, sdPos:SDWORD
  local dImageW:DWORD, dImageH:DWORD, dPosX:DWORD, dPosY:DWORD, dNeeded:DWORD
  local NoDataColor:DWORD, pColIndices:POINTER, pRowIndices:POINTER

  SetObject xsi
  OCall xsi.CalcScaleZ
  ChtHeatGetScales

  ;Check the values that are not part of CHT_DEC_KEY
  s2s Key.Setup, [xsi].Setup, xax, xcx
  s2s Key.fZMin, [xsi].ScaleZ.fScaleMin, xax, xcx
  s2s Key.fZMax, [xsi].ScaleZ.fScaleMax, xax, xcx
  m2m Key.PlotArea, [xdi].Colors.PlotArea, eax
  mov eax, [xdi].dFlags
  and eax, CHT_WND_COLOR
  mov Key.dColorMode, eax
  xor edx, edx
  lea xcx, Key
  .while edx < sizeof(CHT_HEAT_KEY)
    mov eax, [xcx + xdx]
    .if eax != DWORD ptr [xsi + xdx].HeatKey
      mov DWORD ptr [xsi + xdx].HeatKey, eax
      mov [xsi].dDecState, CHT_DEC_INVALID
    .endif
    add edx, sizeof(DWORD)
  .endw

  OCall xsi.DecCheck, xbx, 0
  .if eax == FALSE
    mov [xsi].dDecState, CHT_DEC_DIRECT                 ;Nothing to draw
    invoke SetRectEmpty, addr [xsi].ImageRect

    ;Visible part of the grid. The left and top plot border lines are kept
    mov xcx, [xsi].pData
    ChtDecToPixX sdPos, <CHT_FLOAT ptr [xcx]>, xdi
    mov eax, sdPos
    mov edx, [xdi].PlotRect.left
    inc edx
    .if SDWORD ptr eax < edx
      mov eax, edx
    .endif
    mov [xsi].ImageRect.left, eax
    ChtDecToPixX sdPos, <CHT_FLOAT ptr [xcx + 2*sizeof(CHT_FLOAT)]>, xdi
    mov eax, sdPos
    .if SDWORD ptr eax > [xdi].PlotRect.right
      mov eax, [xdi].PlotRect.right
    .endif
    mov [xsi].ImageRect.right, eax
    sub eax, [xsi].ImageRect.left
    mov dImageW, eax

    ChtDecToPixY sdPos, <CHT_FLOAT ptr [xcx + 3*sizeof(CHT_FLOAT)]>, xdi, xbx
    mov eax, sdPos
    mov edx, [xdi].PlotRect.top
    inc edx
    .if SDWORD ptr eax < edx
      mov eax, edx
    .endif
    mov [xsi].ImageRect.top, eax
    ChtDecToPixY sdPos, <CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]>, xdi, xbx
    mov eax, sdPos
    .if SDWORD ptr eax > [xdi].PlotRect.bottom
      mov eax, [xdi].PlotRect.bottom
    .endif
    mov [xsi].ImageRect.bottom, eax
    sub eax, [xsi].ImageRect.top
    mov dImageH, eax

    .if (SDWORD ptr dImageW > 0) && (SDWORD ptr dImageH > 0) && ([xsi].pValues != NULL)
      ;Get the buffers: 1 DWORD per pixel, 1 cell index per pixel column and row, plus the end
      mov eax, dImageW
      imul eax, dImageH
      shl eax, 2
      mov dNeeded, eax
      OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dNeeded
      .if xax != NULL
        mov eax, dImageW
        add eax, dImageH
        lea eax, [4*eax + 2*sizeof(DWORD)]
        mov dNeeded, eax
        OCall xsi.DecGrow, addr [xsi].pDecMarkers, addr [xsi].dDecMarkerCapacity, dNeeded
      .endif
      .if xax == NULL
        invoke SetRectEmpty, addr [xsi].ImageRect
      .else
        mov [xsi].dDecState, CHT_DEC_DECIMATED
        mov pColIndices, xax
        mov ecx, dImageW
        lea xax, [xax + 4*xcx + sizeof(DWORD)]
        mov pRowIndices, xax

        ;Column of each pixel column
        m2z dPosX
        mov eax, dPosX
        .while eax <= dImageW
          add eax, [xsi].ImageRect.left
          mov sdPos, eax
          ChtHeatToCol sdPos
          fRndDn
          fistp dIndex
          mov eax, dIndex
          mov ecx, [xsi].dCols                          ;The end index can be dCols
          mov edx, dPosX
          .if edx < dImageW
            dec ecx
          .endif
          .if SDWORD ptr eax < 0
            xor eax, eax
          .elseif SDWORD ptr eax > ecx
            mov eax, ecx
          .endif
          mov xcx, pColIndices
          mov [xcx + 4*xdx], eax
          inc dPosX
          mov eax, dPosX
        .endw

        ;Row of each pixel row. The rows are descending
        m2z dPosY
        mov eax, dPosY
        .while eax <= dImageH
          add eax, [xsi].ImageRect.top
          mov sdPos, eax
          ChtHeatToRow sdPos
          fRndDn
          fistp dIndex
          mov eax, dIndex
          mov ecx, [xsi].dRows
          dec ecx
          .if SDWORD ptr eax > ecx
            mov eax, ecx
          .endif
          xor ecx, ecx
          mov edx, dPosY
          .if edx == dImageH
            dec ecx                                     ;The end index can be -1
          .endif
          .if SDWORD ptr eax < ecx
            mov eax, ecx
          .endif
          mov xcx, pRowIndices
          mov [xcx + 4*xdx], eax
          inc dPosY
          mov eax, dPosY
        .endw

        ;Color of the cells without value: COLORREF => DIB color
        mov eax, $RGB(255,255,255)
        .if Key.dColorMode != 0
          mov eax, Key.PlotArea
        .endif
        bswap eax
        shr eax, 8
        mov NoDataColor, eax

        OCall xsi.PaletteBuild

        ;Image.r8Factor = 255/(Max - Min)
        fld cChtHeatMaxIndex
        fld [xsi].ScaleZ.fScaleMax
        fsub [xsi].ScaleZ.fScaleMin
        fdivp st(1), st(0)
        fstp Image.r8Factor

        m2m Image.pPixels, [xsi].pDecBuffer, xax
        m2m Image.pColIndices, pColIndices, xax
        m2m Image.pRowIndices, pRowIndices, xax
        m2m Image.dImageW, dImageW, eax
        m2m Image.dImageH, dImageH, eax
        m2m Image.NoDataColor, NoDataColor, eax
        OCall xsi.BuildImage, addr Image
      .endif
    .else
      invoke SetRectEmpty, addr [xsi].ImageRect
    .endif
  .endif

  xor eax, eax
  .if [xsi].dDecState == CHT_DEC_DECIMATED
    inc eax
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.Done
; Purpose:    Finalize the ChartHeatSeries object.
; Arguments:  None.
; Return:     Nothing.

Method ChartHeatSeries_SCL.Done, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].ScaleZ.pTitle
  invoke StrDispose, [xsi].ScaleZ.pDescription
  invoke StrDispose, [xsi].ScaleZ.pUnit
  MemFree [xsi].pValues, MEM_SAFE_FREE
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.Draw
; Purpose:    Draw the cells.
; Arguments:  Arg1: hDC.
; Return:     Nothing.

Method ChartHeatSeries_SCL.Draw, uses xdi xsi, hDC:HDC
  local BmpInfo:BITMAPINFO, dImageW:DWORD, dImageH:DWORD

  SetObject xsi
  OCall xsi.DecBuild
  .if eax != FALSE
    .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
      mov eax, [xsi].ImageRect.right
      sub eax, [xsi].ImageRect.left
      mov dImageW, eax
      mov eax, [xsi].ImageRect.bottom
      sub eax, [xsi].ImageRect.top
      mov dImageH, eax

      invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
      mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
      m2m BmpInfo.bmiHeader.biWidth, dImageW, eax
      mov eax, dImageH
      neg eax                                           ;Top-down DIB
      mov BmpInfo.bmiHeader.biHeight, eax
      mov BmpInfo.bmiHeader.biPlanes, 1
      mov BmpInfo.bmiHeader.biBitCount, 32
      mov BmpInfo.bmiHeader.biCompression, BI_RGB
      invoke SetDIBitsToDevice, hDC, [xsi].ImageRect.left, [xsi].ImageRect.top, dImageW, dImageH, \
                                0, 0, 0, dImageH, [xsi].pDecBuffer, addr BmpInfo, DIB_RGB_COLORS
    .endif

    .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_MARKER
      OCall xsi.DrawValues, hDC
    .endif

    ;A single ChartInfoArea for all cells. The cell is found with the mouse position.
    .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION or CHT_SERIES_SHOW_MARKER
      mov xcx, [xsi].pOwner
      mov xdi, [xcx].$Obj(Collection).pOwner            ;xdi -> ChartWnd
      MemAlloc sizeof(ChartInfoArea)
      .if xax != NULL
        OCall [xdi].$Obj(ChartWnd).InfoAreas::DataCollection.Insert, xax
        s2s [xax].ChartInfoArea.Rect, [xsi].ImageRect, xcx, xdx, xmm0, xmm1
        mov [xax].ChartInfoArea.pSeries, xsi
        m2z [xax].ChartInfoArea.dDataIndex
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.DrawValues
; Purpose:    Write the value into each visible cell, if the cells are big enough. The text is black
;             on bright colors and white on dark colors.
; Arguments:  Arg1: hDC.
; Return:     Nothing.
; Note:       DecBuild must have been called before.

;Get the position of the cell center: Dst = Origin +- (Index + 0.5)*CellSize
ChtHeatCellCenter macro Dst:req, Index:req, r8CellSize:req, r8CellOrg:req
  fild Index
  fadd cChtDecHalf
  fmul r8CellSize
  fadd r8CellOrg
  fistp Dst
endm

Method ChartHeatSeries_SCL.DrawValues, uses xbx xdi xsi, hDC:HDC
  local r8CellW:REAL8, r8CellH:REAL8, r8OrgX:REAL8, r8OrgY:REAL8, r8Factor:REAL8
  local dColFirst:DWORD, dColLast:DWORD, dRowFirst:DWORD, dRowLast:DWORD
  local dCol:DWORD, dRow:DWORD, dIndex:DWORD, sdPosX:SDWORD, sdPosY:SDWORD, sdSpace:SDWORD
  local cBuffer[256]:CHR, dChars:DWORD, dMaxWidth:DWORD, TextExtent:POINT, dHalfH:DWORD
  local hPrevRgn:HRGN, hRgn:HRGN, dHadClipRgn:DWORD
  local hPrevFont:HFONT, dPrevAlign:DWORD, dPrevBkMode:DWORD, PrevColor:COLORREF

  SetObject xsi
  ChtHeatGetScales
  mov xcx, [xsi].pData

  ;Cell size and grid origin in pixels
  fld CHT_FLOAT ptr [xcx + 2*sizeof(CHT_FLOAT)]
  fsub CHT_FLOAT ptr [xcx]
  fmul [xdi].ScaleX.fScaleFactor
  fidiv [xsi].dCols
  fstp r8CellW
  fld CHT_FLOAT ptr [xcx]
  fsub [xdi].ScaleX.fScaleMin
  fmul [xdi].ScaleX.fScaleFactor
  fiadd [xdi].PlotRect.left
  fstp r8OrgX
  fld CHT_FLOAT ptr [xcx + 3*sizeof(CHT_FLOAT)]
  fsub CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]
  fmul [xbx].CHT_SCALE_DATA.fScaleFactor
  fidiv [xsi].dRows
  fchs                                                  ;Rows grow upwards
  fstp r8CellH
  fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]
  fsub [xbx].CHT_SCALE_DATA.fScaleMin
  fmul [xbx].CHT_SCALE_DATA.fScaleFactor
  fchs
  fiadd [xdi].PlotRect.bottom
  fstp r8OrgY

  mov hPrevFont, $invoke(SelectObject, hDC, [xdi].hFontHorz)

  ;Widest text. The end values of the color scale are used as reference
  m2z dMaxWidth
  xor ebx, ebx
  .while ebx < 2
    .if ebx == 0
      fld [xsi].ScaleZ.fScaleMin
    .else
      fld [xsi].ScaleZ.fScaleMax
    .endif
    invoke St0ToStr, addr cBuffer, 0, [xsi].Setup.dDecimals, f_NOR
    fUnload
    invoke StrLRTrim, addr cBuffer, addr cBuffer
    invoke StrLength, addr cBuffer
    mov dChars, eax
    invoke GetTextExtentPoint32, hDC, addr cBuffer, dChars, addr TextExtent
    mov eax, TextExtent.x
    .if eax > dMaxWidth
      mov dMaxWidth, eax
    .endif
    inc ebx
  .endw
  ChtDpiScale 4, xdi
  add dMaxWidth, eax

  ;Check if the text fits
  xor ebx, ebx
  fld r8CellW
  ChtDecClampSt0
  fistp sdSpace
  mov eax, sdSpace
  .if SDWORD ptr eax >= dMaxWidth
    fld r8CellH
    fchs
    ChtDecClampSt0
    fistp sdSpace
    mov eax, sdSpace
    .if SDWORD ptr eax >= [xdi].TextMetricHorz.tmHeight
      inc ebx
    .endif
  .endif

  .if ebx != 0
    mov hPrevRgn, $invoke(CreateRectRgn, 0, 0, 0, 0)    ;GetClipRgn needs an existing region
    mov dHadClipRgn, $32($invoke(GetClipRgn, hDC, hPrevRgn))
    mov hRgn, $invoke(CreateRectRgn, [xsi].ImageRect.left,  [xsi].ImageRect.top, \
                                     [xsi].ImageRect.right, [xsi].ImageRect.bottom)
    invoke SelectClipRgn, hDC, hRgn
    mov dPrevAlign, $32($invoke(SetTextAlign, hDC, TA_TOP or TA_CENTER))
    mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
    mov PrevColor, $32($invoke(GetTextColor, hDC))

    ;Visible cells
    mov eax, [xsi].ImageRect.right
    dec eax
    mov sdPosX, eax
    mov eax, [xsi].ImageRect.bottom
    dec eax
    mov sdPosY, eax
    OCall xsi.CellAt, [xsi].ImageRect.left, [xsi].ImageRect.top, addr dColFirst, addr dRowLast
    OCall xsi.CellAt, sdPosX, sdPosY, addr dColLast, addr dRowFirst

    fld cChtHeatMaxIndex
    fld [xsi].ScaleZ.fScaleMax
    fsub [xsi].ScaleZ.fScaleMin
    fdivp st(1), st(0)
    fstp r8Factor
    mov eax, [xdi].TextMetricHorz.tmHeight
    shr eax, 1
    mov dHalfH, eax

    m2m dRow, dRowFirst, eax
    .while SDWORD ptr eax <= dRowLast
      ChtHeatCellCenter sdPosY, dRow, r8CellH, r8OrgY
      mov eax, dHalfH
      sub sdPosY, eax

      m2m dCol, dColFirst, eax
      .while SDWORD ptr eax <= dColLast
        mov xbx, $OCall(xsi.ValueAt, dCol, dRow)
        fld CHT_FLOAT ptr [xbx]
        ChtHeatIndex dIndex, r8Factor
        .if dIndex != -1
          ;Brightness = (299*R + 587*G + 114*B)/1000
          mov ecx, $RGB(000,000,000)
          .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
            mov eax, dIndex
            mov edx, DWORD ptr [xsi + 4*xax].dColorTable
            movzx eax, dl
            imul eax, eax, 114
            movzx ecx, dh
            imul ecx, ecx, 587
            add eax, ecx
            shr edx, 16
            imul edx, edx, 299
            add eax, edx
            mov ecx, $RGB(000,000,000)
            .if eax < 128*1000
              mov ecx, $RGB(255,255,255)
            .endif
          .endif
          mov eax, ecx
          invoke SetTextColor, hDC, eax

          fld CHT_FLOAT ptr [xbx]
          invoke St0ToStr, addr cBuffer, 0, [xsi].Setup.dDecimals, f_NOR
          fUnload
          invoke StrLRTrim, addr cBuffer, addr cBuffer
          invoke StrLength, addr cBuffer
          mov dChars, eax
          ChtHeatCellCenter sdPosX, dCol, r8CellW, r8OrgX
          invoke TextOut, hDC, sdPosX, sdPosY, addr cBuffer, dChars
        .endif
        inc dCol
        mov eax, dCol
      .endw
      inc dRow
      mov eax, dRow
    .endw

    invoke SetTextColor, hDC, PrevColor
    invoke SetBkMode, hDC, dPrevBkMode
    invoke SetTextAlign, hDC, dPrevAlign
    .if dHadClipRgn == 1
      invoke SelectClipRgn, hDC, hPrevRgn
    .else
      invoke SelectClipRgn, hDC, NULL                   ;There was no clipping region before
    .endif
    invoke DeleteObject, hPrevRgn
    invoke DeleteObject, hRgn
  .endif

  invoke SelectObject, hDC, hPrevFont
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.FindRange
; Purpose:    Find the min and max values and store them in ScaleZ. NaN and infinite values are
;             ignored. pValues must not be NULL.
; Arguments:  None.
; Return:     eax = TRUE if there is at least one finite value, otherwise the range is not valid.

Method ChartHeatSeries_SCL.FindRange, uses xbx xdi xsi
  SetObject xsi
  xor edi, edi                                          ;Number of valid values
  mov eax, [xsi].dCols
  mov ecx, [xsi].dRows
  mul xcx                                               ;xax = number of values
  mov xbx, [xsi].pValues
  fldz                                                  ;Min
  fldz                                                  ;Max | Min
  .while xax != 0
    fld CHT_FLOAT ptr [xbx]                             ;Z | Max | Min
    fld st(0)
    fsub st(0), st(1)                                   ;Z - Z is only zero if Z is finite
    fcomip st(0), st(0)
    .if !PARITY?
      .if edi == 0
        fst st(1)
        fst st(2)
        inc edi
      .else
        fcomi st(0), st(1)
        .if !CARRY?                                     ;Z >= Max
          fst st(1)
        .endif
        fcomi st(0), st(2)
        .if CARRY?                                      ;Z < Min
          fst st(2)
        .endif
      .endif
    .endif
    fUnload
    add xbx, sizeof(CHT_FLOAT)
    dec xax
  .endw
  fstp [xsi].ScaleZ.fDataMax
  fstp [xsi].ScaleZ.fDataMin
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.GetSetupDialogTab
; Purpose:    Creates a new Tab dialog for this series.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> MaskedImageList.
; Return:     xax -> ChartHeatTabSeries.

ifdef INCLUDE_CHART_SETUP_DIALOG
Method ChartHeatSeries_SCL.GetSetupDialogTab, uses xbx, hParent:HWND, pImageList:$ObjPtr(MaskedImageList)
  ;Create a new modeless dialog
  ;It is destroyed when it is disposed from the parent collection.
  mov xbx, $New(ChartHeatTabSeries)
  OCall xbx::ChartHeatTabSeries.Init, pSelf, hParent, pImageList
  mov xax, xbx
MethodEnd
endif

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.GetToolTipText
; Purpose:    Return the information about the cell at the mouse position.
; Arguments:  Arg1: -> Destination buffer. Max 1024 chars.
;             Arg2: Not used.
; Return:     Nothing.

;Load the center of a cell in data units: Min + (Index + 0.5)*(Max - Min)/Count
ChtHeatLoadCenter macro Index:req, Count:req, Offset:req
  fild Index
  fadd cChtDecHalf
  fidiv Count
  fld CHT_FLOAT ptr [xcx + 2*sizeof(CHT_FLOAT) + Offset]
  fsub CHT_FLOAT ptr [xcx + Offset]
  fmulp st(1), st(0)
  fadd CHT_FLOAT ptr [xcx + Offset]
endm

;Return an empty string instead of NULL
ChtHeatSafeStr macro Reg:req, pString:req
  mov Reg, pString
  .if Reg == NULL
    mov Reg, $OfsCStr(0)
  .endif
endm

Method ChartHeatSeries_SCL.GetToolTipText, uses xbx xdi xsi, pBuffer:PSTRING, dDataIndex:DWORD
  local MousePos:POINT, dCol:DWORD, dRow:DWORD, pUnitX:PSTRING, pUnitY:PSTRING, pUnitZ:PSTRING
  local cStrBufferX[32]:CHR, cStrBufferY[32]:CHR, cStrBufferZ[32]:CHR

  SetObject xsi
  mov xcx, pBuffer
  m2z CHR ptr [xcx]
  ChtHeatGetScales
  invoke GetCursorPos, addr MousePos
  invoke ScreenToClient, [xdi].hWnd, addr MousePos
  OCall xsi.CellAt, MousePos.x, MousePos.y, addr dCol, addr dRow
  .if eax != FALSE
    mov xcx, [xsi].pData
    ChtHeatLoadCenter dCol, [xsi].dCols, 0
    invoke St0ToStr, addr cStrBufferX, 0, 7, f_NOR or f_TRIM
    fUnload
    mov xcx, [xsi].pData
    ChtHeatLoadCenter dRow, [xsi].dRows, sizeof(CHT_FLOAT)
    invoke St0ToStr, addr cStrBufferY, 0, 7, f_NOR or f_TRIM
    fUnload

    ChtHeatSafeStr xax, [xdi].ScaleX.pUnit
    mov pUnitX, xax
    ChtHeatSafeStr xax, [xbx].CHT_SCALE_DATA.pUnit
    mov pUnitY, xax
    ChtHeatSafeStr xax, [xsi].ScaleZ.pUnit
    mov pUnitZ, xax

    mov xbx, $OCall(xsi.ValueAt, dCol, dRow)
    fld CHT_FLOAT ptr [xbx]
    fcomi st(0), st(0)
    .if PARITY?                                         ;NaN
      FillString cStrBufferZ, <no data>
      mov xax, $OfsCStr(0)
      mov pUnitZ, xax
    .else
      invoke St0ToStr, addr cStrBufferZ, 0, 7, f_NOR or f_TRIM
    .endif
    fUnload

    ChtHeatSafeStr xbx, [xsi].pName
    ChtHeatSafeStr xdi, [xsi].pDescription
    invoke wsprintf, pBuffer, $OfsCStr("Series Name: %s", CRLF, "Description: %s", CRLF, \
                                       "  X = %s %s", CRLF, "  Y = %s %s", CRLF, "  Z = %s %s"), \
                     xbx, xdi, addr cStrBufferX, pUnitX, addr cStrBufferY, pUnitY, \
                     addr cStrBufferZ, pUnitZ
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.Init
; Purpose:    Initialize the ChartHeatSeries object. All cells are empty (NaN). The grid covers
;             the range 0..Columns, 0..Rows. Use SetExtent to change it.
; Arguments:  Arg1: -> Owner object = ChartWnd.Data
;             Arg2: Number of columns.
;             Arg3: Number of rows.
; Return:     Nothing.

Method ChartHeatSeries_SCL.Init, uses xsi, pOwner:POINTER, dColCount:DWORD, dRowCount:DWORD
  local xSize:XWORD

  SetObject xsi
  ACall xsi.Init, pOwner, 2                             ;2 corner points
  mov [xsi].dDataFrom, 0
  mov [xsi].dDataCount, 2
  mov [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION or CHT_SERIES_SHOW_TAB

  mov eax, dColCount
  mov ecx, dRowCount
  .if (eax != 0) && (ecx != 0)
    mov [xsi].dCols, eax
    mov [xsi].dRows, ecx
    mul xcx
    shl xax, $Log2(sizeof(CHT_FLOAT))
    mov xSize, xax
    MemAlloc xSize
    mov [xsi].pValues, xax
    .if xax == NULL
      m2z [xsi].dCols
      m2z [xsi].dRows
    .else
      mov xdx, xSize
      invoke MemFillB, [xsi].pValues, edx, 0FFh       ;All bits set = NaN (REAL4 and REAL8)
    .endif
  .endif

  mov xcx, [xsi].pData                                  ;-> (XMin, YMin, XMax, YMax)
  fild [xsi].dCols
  fstp CHT_FLOAT ptr [xcx + 2*sizeof(CHT_FLOAT)]
  fild [xsi].dRows
  fstp CHT_FLOAT ptr [xcx + 3*sizeof(CHT_FLOAT)]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.Load
; Purpose:    Load the series from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method ChartHeatSeries_SCL.Load, uses xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  local dSize:DWORD

  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  OCall pStream::Stream.BinRead, addr [xsi].Setup, sizeof(SeriesSetupHeat)

  ;The binary read overwrites the string pointers => release the old strings first
  invoke StrDispose, [xsi].ScaleZ.pDescription
  invoke StrDispose, [xsi].ScaleZ.pUnit
  invoke StrDispose, [xsi].ScaleZ.pTitle
  OCall pStream::Stream.BinRead, addr [xsi].ScaleZ, sizeof(CHT_SCALE_DATA)
  mov [xsi].ScaleZ.pDescription, $OCall(pStream::Stream.StrRead)
  mov [xsi].ScaleZ.pUnit, $OCall(pStream::Stream.StrRead)
  mov [xsi].ScaleZ.pTitle, NULL                         ;Rebuilt by CalcScaleZ

  MemFree [xsi].pValues, MEM_SAFE_FREE
  m2z [xsi].pValues
  mov [xsi].dCols, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dRows, $32($OCall(pStream::Stream.BinRead32))
  mov eax, [xsi].dCols
  imul eax, [xsi].dRows
  shl eax, $Log2(sizeof(CHT_FLOAT))
  mov dSize, eax
  .if eax != 0
    MemAlloc xax
    mov [xsi].pValues, xax
    .if xax != NULL
      OCall pStream::Stream.BinRead, [xsi].pValues, dSize
    .else
      m2z [xsi].dCols
      m2z [xsi].dRows
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.PaletteBuild
; Purpose:    Fill the color table by interpolating the colors of the selected palette.
; Arguments:  None.
; Return:     Nothing.

Method ChartHeatSeries_SCL.PaletteBuild, uses xbx xdi xsi
  local dIndex:DWORD, dWeight:DWORD, ColorLo:DWORD, ColorHi:DWORD, dShift:DWORD, dColor:DWORD
  local dPaletteID:DWORD

  SetObject xsi
  ;B&W output or an invalid palette => gray
  m2m dPaletteID, [xsi].Setup.dPalette, eax
  mov xcx, [xsi].pOwner
  mov xdx, [xcx].$Obj(Collection).pOwner
  .ifBitClr [xdx].$Obj(ChartWnd).dFlags, CHT_WND_COLOR
    mov dPaletteID, CHTHEAT_PALETTE_GRAY
  .endif
  .if dPaletteID > CHTHEAT_PALETTE_LAST
    mov dPaletteID, CHTHEAT_PALETTE_GRAY
  .endif
  mov eax, dPaletteID
  imul eax, eax, CHT_HEAT_STOPS*sizeof(DWORD)
  lea xdi, dChtHeatStops
  add xdi, xax                                          ;xdi -> First color of the palette

  m2z dIndex
  mov eax, dIndex
  .while eax < 256
    ;Position between 2 colors: Index*8/255 = Color, remainder = weight of the next color
    imul eax, eax, CHT_HEAT_STOPS - 1
    xor edx, edx
    mov ecx, 255
    div ecx
    .if eax == CHT_HEAT_STOPS - 1                       ;Last color
      dec eax
      mov edx, ecx
    .endif
    mov dWeight, edx
    m2m ColorLo, DWORD ptr [xdi + 4*xax], ecx
    m2m ColorHi, DWORD ptr [xdi + 4*xax + sizeof(DWORD)], ecx

    ;Interpolate blue, green and red
    m2z dColor
    m2z dShift
    .while dShift < 24
      mov ecx, dShift
      mov eax, ColorLo
      shr eax, cl
      and eax, 0FFh
      mov edx, 255
      sub edx, dWeight
      imul eax, edx
      mov ebx, eax
      mov eax, ColorHi
      shr eax, cl
      and eax, 0FFh
      imul eax, dWeight
      add eax, ebx
      add eax, 127                                      ;Round
      xor edx, edx
      mov ebx, 255
      div ebx
      shl eax, cl
      or dColor, eax
      add dShift, 8
    .endw

    mov eax, dIndex
    .if [xsi].Setup.dReverse != FALSE
      neg eax
      add eax, 255
    .endif
    mov ecx, dColor
    mov DWORD ptr [xsi + 4*xax].dColorTable, ecx
    inc dIndex
    mov eax, dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.Scan
; Purpose:    Find the min and max values => range of the color scale. NaN and infinite values are
;             ignored.
; Arguments:  Arg1: First corner point (dDataFrom).
;             Arg2: Number of corner points (dDataCount).
; Return:     Nothing.

Method ChartHeatSeries_SCL.Scan, uses xsi, dFrom:DWORD, dCount:DWORD
  SetObject xsi
  ACall xsi.Scan, dFrom, dCount                         ;X and Y range, invalidates the image

  xor eax, eax
  .if [xsi].pValues != NULL
    OCall xsi.FindRange
  .endif
  .if eax == FALSE                                      ;No data
    fldz
    fstp [xsi].ScaleZ.fDataMin
    fld1
    fstp [xsi].ScaleZ.fDataMax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.SetExtent
; Purpose:    Set the position of the grid. The values are the outer edges of the border cells.
;             To get cells centered on whole numbers 1..n, use 0.5 and n + 0.5.
; Arguments:  Arg1: X min value.
;             Arg2: X max value (> X min).
;             Arg3: Y min value.
;             Arg4: Y max value (> Y min).
; Return:     Nothing.

Method ChartHeatSeries_SCL.SetExtent, uses xsi, fXMin:CHT_FLOAT, fXMax:CHT_FLOAT, fYMin:CHT_FLOAT, fYMax:CHT_FLOAT
  SetObject xsi
  mov xcx, [xsi].pData
  fld fXMin
  fstp CHT_FLOAT ptr [xcx]
  fld fYMin
  fstp CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]
  fld fXMax
  fstp CHT_FLOAT ptr [xcx + 2*sizeof(CHT_FLOAT)]
  fld fYMax
  fstp CHT_FLOAT ptr [xcx + 3*sizeof(CHT_FLOAT)]
  mov [xsi].dDecState, CHT_DEC_INVALID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.Store
; Purpose:    Store the series to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ChartHeatSeries_SCL.Store, uses xsi, pStream:$ObjPtr(Stream)
  local dSize:DWORD

  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite, addr [xsi].Setup, sizeof(SeriesSetupHeat)
  OCall pStream::Stream.BinWrite, addr [xsi].ScaleZ, sizeof(CHT_SCALE_DATA)
  OCall pStream::Stream.StrWrite, [xsi].ScaleZ.pDescription
  OCall pStream::Stream.StrWrite, [xsi].ScaleZ.pUnit
  OCall pStream::Stream.BinWrite32, [xsi].dCols
  OCall pStream::Stream.BinWrite32, [xsi].dRows
  mov eax, [xsi].dCols
  imul eax, [xsi].dRows
  shl eax, $Log2(sizeof(CHT_FLOAT))
  mov dSize, eax
  .if eax != 0
    OCall pStream::Stream.BinWrite, [xsi].pValues, dSize
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SCL.ValueAt
; Purpose:    Return a pointer to the value of a cell.
; Arguments:  Arg1: Column, 0 = left.
;             Arg2: Row, 0 = bottom.
; Return:     xax -> CHT_FLOAT or NULL if there is no such cell.

Method ChartHeatSeries_SCL.ValueAt, uses xsi, dCol:DWORD, dRow:DWORD
  SetObject xsi
  mov eax, dCol
  mov ecx, dRow
  .if (eax < [xsi].dCols) && (ecx < [xsi].dRows)
    mov eax, [xsi].dCols
    mul xcx
    mov ecx, dCol
    add xax, xcx
    shl xax, $Log2(sizeof(CHT_FLOAT))
    add xax, [xsi].pValues
  .else
    xor eax, eax
  .endif
MethodEnd
