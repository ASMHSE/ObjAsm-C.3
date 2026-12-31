; ==================================================================================================
; Title:      ChartSeries.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartSeries objects.
; Notes:      Version 1.0.0, August 2021
;               - Initial release.
;               - OCall ChartSeries.ItemAt, Element(X, Y), Index(0..DATACOUNT-1)
;             Version 1.1.0, November 2026
;               - Drawing decimation cache support (DecCheck, DecFindRange, DecGrow,
;                 DecInvalidate). Scan detects ascending X data and invalidates the cache.
;             Version 1.2.0, December 2026
;               - Scan uses the calculation kernels, creates the data summary and ignores NaN values.
;               - Fixed: Scan returned wrong indices if dFrom was not 0 and the first point was the min or
;                 max value.
;               - New methods DecColumnEnd, DecValueEnd, DecMinMax, DecWiden and InfoReserve.
; ==================================================================================================



; ==================================================================================================
;    ChartSeries implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecCheck
; Purpose:    Build the decimation cache key from the current chart state and compare it with the
;             key the cache was built for. If they differ, the new key is stored and the cache is
;             invalidated.
; Arguments:  Arg1: -> Y scale used by the series (ScaleY1 or ScaleY2).
;             Arg2: Series specific value that changes the cache content (marker size, offset).
; Return:     eax = TRUE if the cache is valid, otherwise FALSE.

Method ChartSeries.DecCheck, uses xbx xdi xsi, pScaleY:PCHT_SCALE_DATA, sdExtra:SDWORD
  local Key:CHT_DEC_KEY

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)
  mov xbx, pScaleY

  mov xax, [xsi].pData
  mov Key.pData, xax
  m2m Key.PlotRect.left,   [xdi].PlotRect.left,   eax
  m2m Key.PlotRect.top,    [xdi].PlotRect.top,    eax
  m2m Key.PlotRect.right,  [xdi].PlotRect.right,  eax
  m2m Key.PlotRect.bottom, [xdi].PlotRect.bottom, eax
  s2s Key.fXMin, [xdi].ScaleX.fScaleMin, xax, xcx
  s2s Key.fXMax, [xdi].ScaleX.fScaleMax, xax, xcx
  s2s Key.fYMin, [xbx].CHT_SCALE_DATA.fScaleMin, xax, xcx
  s2s Key.fYMax, [xbx].CHT_SCALE_DATA.fScaleMax, xax, xcx
  m2m Key.dDataFrom, [xsi].dDataFrom, eax
  m2m Key.dDataCount, [xsi].dDataCount, eax
  m2m Key.sdExtra, sdExtra, eax
  mov eax, [xsi].dFlags
  and eax, CHT_DEC_KEY_FLAGS
  mov Key.dFlags, eax

  assume xdi:NOTHING

  ;Compare DWORD by DWORD
  lea xcx, Key
  lea xdx, [xsi].DecKey
  xor ebx, ebx
  .if [xsi].dDecState != CHT_DEC_INVALID
    mov ebx, TRUE
    xor edi, edi
    .while edi < sizeof(CHT_DEC_KEY)
      mov eax, [xcx + xdi]
      .if eax != [xdx + xdi]
        xor ebx, ebx
        .break
      .endif
      add edi, sizeof(DWORD)
    .endw
  .endif

  .if ebx == FALSE
    ;Store the new key and invalidate the cache
    xor edi, edi
    .while edi < sizeof(CHT_DEC_KEY)
      mov eax, [xcx + xdi]
      mov [xdx + xdi], eax
      add edi, sizeof(DWORD)
    .endw
    mov [xsi].dDecState, CHT_DEC_INVALID
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      ChtDecSearch
; Purpose:    Find the first data point that is outside of a group, beginning with a point of the group.
;             Uses ebx and the locals dStep, dNext and dHi. Expects xsi -> series.
; Arguments:  Arg1: Index of a point of the group.
;             Arg2: End data index (last index + 1).
;             Arg3: Macro that checks the point at xcx. It returns eax <> 0 if the point is outside.
; Return:     eax = Data index or Arg2 if there is no such point.

ChtDecSearch macro dIndex:req, dEnd:req, CheckMacro:req
  mov ebx, dIndex                                       ;;ebx = last known point of the group
  m2m dHi, dEnd, eax
  ;;Double the step until a point is outside
  mov dStep, 1
  .while TRUE
    mov eax, ebx
    add eax, dStep
    .break .if eax >= dEnd
    mov dNext, eax
    mov ecx, eax
    shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xcx, [xsi].pData
    CheckMacro
    .if eax != 0
      m2m dHi, dNext, eax
      .break
    .endif
    mov ebx, dNext
    shl dStep, 1
  .endw
  ;;Binary search between ebx and dHi
  .while TRUE
    mov eax, dHi
    sub eax, ebx
    .break .if eax <= 1
    shr eax, 1
    add eax, ebx
    mov dNext, eax
    mov ecx, eax
    shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xcx, [xsi].pData
    CheckMacro
    .if eax != 0
      m2m dHi, dNext, eax
    .else
      mov ebx, dNext
    .endif
  .endw
  mov eax, dHi
endm

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecColumnEnd
; Purpose:    Find the first data point to the right of a pixel column. The X data must be ascending.
; Arguments:  Arg1: Data index of a point in this column.
;             Arg2: End data index (last index + 1).
;             Arg3: Device coordinate of the column.
; Return:     eax = Data index or Arg2 if there is no such point.

ChtCheckColumn macro
  ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
  xor eax, eax
  mov ecx, sdPx
  cmp ecx, sdColumn
  setg al
endm

Method ChartSeries.DecColumnEnd, uses xbx xdi xsi, dIndex:DWORD, dEnd:DWORD, sdColumn:SDWORD
  local dStep:DWORD, dNext:DWORD, dHi:DWORD, sdPx:SDWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  ChtDecSearch dIndex, dEnd, ChtCheckColumn
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecValueEnd
; Purpose:    Find the first data point whose X value is greater than a limit. The X data must be
;             ascending.
; Arguments:  Arg1: Data index of a point that is not greater.
;             Arg2: End data index (last index + 1).
;             Arg3: -> REAL8 limit.
; Return:     eax = Data index or Arg2 if there is no such point.

ChtCheckValue macro
  mov xdx, pLimit
  fld REAL8 ptr [xdx]
  fld CHT_FLOAT ptr [xcx]
  xor eax, eax
  fcomip st(0), st(1)                                   ;;X - Limit
  seta al
  fUnload
endm

Method ChartSeries.DecValueEnd, uses xbx xsi, dIndex:DWORD, dEnd:DWORD, pLimit:POINTER
  local dStep:DWORD, dNext:DWORD, dHi:DWORD

  SetObject xsi
  ChtDecSearch dIndex, dEnd, ChtCheckValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecFindRange
; Purpose:    Find the index range that has to be processed to draw the visible X range.
;             If the X data is ascending (CHT_SERIES_X_SORTED), a binary search is used and one
;             point outside the visible range is added on each side, so that lines reach the plot
;             edges. Otherwise the whole data range is returned.
; Arguments:  Arg1: -> DWORD receiving the first index.
;             Arg2: -> DWORD receiving the end index (last index + 1).
; Return:     eax = Number of data points whose X value is within the visible X range.

Method ChartSeries.DecFindRange, uses xbx xdi xsi, pFirst:POINTER, pEnd:POINTER
  local dLo:DWORD, dHi:DWORD, dFirst:DWORD, dEnd:DWORD, dVisible:DWORD
  local Visible:CHT_RANGE

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  mov eax, [xsi].dDataFrom
  mov dFirst, eax
  add eax, [xsi].dDataCount
  mov dEnd, eax
  mov dVisible, 0

  .ifBitSet [xsi].dFlags, CHT_SERIES_X_SORTED
    ;Lower bound: first index with X >= fScaleMin
    m2m dLo, dFirst, eax
    m2m dHi, dEnd, eax
    mov eax, dLo
    .while eax < dHi
      add eax, dHi
      shr eax, 1                                        ;eax = mid
      mov ebx, eax
      shl xbx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xbx, [xsi].pData
      fld [xdi].ScaleX.fScaleMin                        ;Min
      fld CHT_FLOAT ptr [xbx]                           ;X | Min
      fcomip st(0), st(1)                               ;Min
      fUnload
      .if CARRY?                                        ;X < Min
        inc eax
        mov dLo, eax
      .else
        mov dHi, eax
      .endif
      mov eax, dLo
    .endw
    mov ebx, dLo                                        ;ebx = first visible index

    ;Upper bound: first index with X > fScaleMax
    mov dLo, ebx
    m2m dHi, dEnd, eax
    mov eax, dLo
    .while eax < dHi
      add eax, dHi
      shr eax, 1                                        ;eax = mid
      mov ecx, eax
      shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xcx, [xsi].pData
      fld [xdi].ScaleX.fScaleMax                        ;Max
      fld CHT_FLOAT ptr [xcx]                           ;X | Max
      fcomip st(0), st(1)                               ;Max
      fUnload
      .if !CARRY? && !ZERO?                             ;X > Max
        mov dHi, eax
      .else
        inc eax
        mov dLo, eax
      .endif
      mov eax, dLo
    .endw
    mov eax, dLo                                        ;eax = end of visible indices
    mov ecx, eax
    sub ecx, ebx
    mov dVisible, ecx

    ;Add one point on each side
    .if ebx > dFirst
      dec ebx
    .endif
    .if eax < dEnd
      inc eax
    .endif
    mov dFirst, ebx
    mov dEnd, eax

  .else
    ;Unsorted data: count the points within the visible X range
    s2s Visible.fLow, [xdi].ScaleX.fScaleMin, eax
    s2s Visible.fTop, [xdi].ScaleX.fScaleMax, eax
    mov ebx, dFirst
    shl xbx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xbx, [xsi].pData
    invoke ChtProcs.pCountX, xbx, [xsi].dDataCount, addr Visible
    mov dVisible, eax
  .endif

  mov xcx, pFirst
  m2m DWORD ptr [xcx], dFirst, eax
  mov xcx, pEnd
  m2m DWORD ptr [xcx], dEnd, eax
  mov eax, dVisible
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecGrow
; Purpose:    Grow a decimation buffer. The content is preserved.
; Arguments:  Arg1: -> POINTER to the buffer.
;             Arg2: -> DWORD holding the buffer capacity in BYTEs.
;             Arg3: Needed capacity in BYTEs.
; Return:     xax -> Buffer or NULL if failed. On failure the old buffer is left untouched.

Method ChartSeries.DecGrow, uses xbx, ppBuffer:POINTER, pdCapacity:POINTER, dNeeded:DWORD
  local pOld:POINTER, xNewSize:XWORD

  mov xbx, pdCapacity
  mov eax, DWORD ptr [xbx]
  .if eax >= dNeeded
    mov xax, ppBuffer
    mov xax, POINTER ptr [xax]
  .else
    shl eax, 1                                          ;Double the capacity
    .if eax < dNeeded
      mov eax, dNeeded
    .endif
    .if eax < CHT_DEC_MIN_ALLOC
      mov eax, CHT_DEC_MIN_ALLOC
    .endif
    mov xNewSize, xax                                   ;Upper half was zeroed by mov eax
    mov xcx, ppBuffer
    mov xcx, POINTER ptr [xcx]
    mov pOld, xcx
    .if xcx == NULL
      MemAlloc xNewSize
    .else
      MemReAlloc pOld, xNewSize
    .endif
    .if xax != NULL
      mov xcx, ppBuffer
      mov POINTER ptr [xcx], xax
      mov ecx, DWORD ptr xNewSize
      mov DWORD ptr [xbx], ecx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecWiden
; Purpose:    Extend a range returned by DecFindRange. It contains only one point outside of the
;             plot area on each side, but markers and bars of other points can reach into it.
; Arguments:  Arg1: -> DWORD with the first index.
;             Arg2: -> DWORD with the end index (last index + 1).
;             Arg3: Pixels that an element reaches to the right of its data point.
;             Arg4: Pixels that an element reaches to the left of its data point.
; Return:     Nothing.

Method ChartSeries.DecWiden, uses xbx xdi xsi, pFirst:POINTER, pEnd:POINTER, sdToRight:SDWORD, sdToLeft:SDWORD
  local sdPx:SDWORD, dLast:DWORD

  SetObject xsi
  .ifBitSet [xsi].dFlags, CHT_SERIES_X_SORTED           ;Otherwise the range contains all points
    mov xcx, [xsi].pOwner
    mov xdi, [xcx].$Obj(Collection).pOwner              ;xdi -> ChartWnd
    assume xdi:$ObjPtr(ChartWnd)
    mov xcx, pFirst
    mov ebx, DWORD ptr [xcx]
    .while ebx > [xsi].dDataFrom
      lea ecx, [ebx - 1]
      shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xcx, [xsi].pData
      ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
      mov eax, sdPx
      add eax, sdToRight
      .break .if SDWORD ptr eax < [xdi].PlotRect.left
      dec ebx
    .endw
    mov xcx, pFirst
    mov DWORD ptr [xcx], ebx

    mov eax, [xsi].dDataFrom
    add eax, [xsi].dDataCount
    mov dLast, eax
    mov xcx, pEnd
    mov ebx, DWORD ptr [xcx]
    .while ebx < dLast
      mov ecx, ebx
      shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xcx, [xsi].pData
      ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
      mov eax, sdPx
      sub eax, sdToLeft
      .break .if SDWORD ptr eax > [xdi].PlotRect.right
      inc ebx
    .endw
    mov xcx, pEnd
    mov DWORD ptr [xcx], ebx
    assume xdi:NOTHING
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecInvalidate
; Purpose:    Force a rebuild of the decimation cache on the next Draw. Call it after changing the
;             data of the series without calling Scan.
; Arguments:  None.
; Return:     Nothing.

Method ChartSeries.DecInvalidate
  SetObject xcx
  mov [xcx].dDecState, CHT_DEC_INVALID
  m2z [xcx].dSumCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.DecMinMax
; Purpose:    Find the smallest and the biggest Y value of an index range. The summary created by
;             Scan is used for long ranges, so that most data points are not read.
; Arguments:  Arg1: First data index.
;             Arg2: End data index (last index + 1).
;             Arg3: -> CHT_MINMAX. The indices are data indices or -1 if there is no value.
; Return:     Nothing.

ChtMergeMinMax macro ValueField:req, IndexField:req, ExitCond:req
  ;;Merge Part into the result. Expects xbx -> result, edi = first index of Part
  mov eax, Part.IndexField
  .if eax != -1
    add eax, edi
    fld [xbx].CHT_MINMAX.ValueField                     ;;Old
    fld Part.ValueField                                 ;;New | Old
    fcomi st(0), st(1)
    .if ExitCond                                        ;;Better
      fst [xbx].CHT_MINMAX.ValueField
      mov [xbx].CHT_MINMAX.IndexField, eax
    .elseif [xbx].CHT_MINMAX.IndexField == -1
      fst [xbx].CHT_MINMAX.ValueField
      mov [xbx].CHT_MINMAX.IndexField, eax
    .endif
    fUnload 2
  .endif
endm

Method ChartSeries.DecMinMax, uses xbx xdi xsi, dFirst:DWORD, dEnd:DWORD, pResult:POINTER
  local Part:CHT_MINMAX, Blocks:CHT_MINMAX, dBlock0:DWORD, dBlock1:DWORD, dStop:DWORD, dPart:DWORD
  local pSource:POINTER, dItems:DWORD

  SetObject xsi
  mov xbx, pResult

  ;Complete blocks of the summary within the range
  mov dBlock0, 0
  mov dBlock1, 0
  mov eax, dEnd
  sub eax, dFirst
  .if (eax >= 4*CHT_SUM_POINTS) && ([xsi].dSumCount != 0)
    mov xcx, [xsi].pData
    mov edx, [xsi].dSumFrom
    mov eax, edx
    add eax, [xsi].dSumCount
    .if (xcx == [xsi].pSumData) && (dFirst >= edx) && (dEnd <= eax)
      mov eax, dFirst
      sub eax, edx
      add eax, CHT_SUM_POINTS - 1
      shr eax, $Log2(CHT_SUM_POINTS)
      mov dBlock0, eax
      mov eax, dEnd
      sub eax, edx
      shr eax, $Log2(CHT_SUM_POINTS)
      mov dBlock1, eax
    .endif
  .endif

  ;Points before the first block, or all points
  mov edi, dFirst
  mov eax, dEnd
  .if dBlock1 != 0
    mov eax, dBlock0
    shl eax, $Log2(CHT_SUM_POINTS)
    add eax, [xsi].dSumFrom
  .endif
  mov dStop, eax
  sub eax, edi
  mov dItems, eax
  mov eax, edi
  shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
  add xax, [xsi].pData
  mov pSource, xax
  invoke ChtProcs.pMinMaxY, pSource, dItems, xbx
  .if [xbx].CHT_MINMAX.dMinIndex != -1
    add [xbx].CHT_MINMAX.dMinIndex, edi
  .endif
  .if [xbx].CHT_MINMAX.dMaxIndex != -1
    add [xbx].CHT_MINMAX.dMaxIndex, edi
  .endif

  .if dBlock1 != 0
    ;Find the blocks with the extremes, then search the points of these blocks
    mov eax, dBlock0
    shl xax, $Log2(sizeof(CHT_RANGE))
    add xax, [xsi].pSummary
    mov pSource, xax
    mov eax, dBlock1
    sub eax, dBlock0
    mov dItems, eax
    invoke ChtProcs.pMergeRanges, pSource, dItems, addr Blocks

    m2z dPart
    .repeat
      mov eax, Blocks.dMinIndex
      .if dPart != 0
        mov eax, Blocks.dMaxIndex
      .endif
      .if eax != -1
        add eax, dBlock0
        shl eax, $Log2(CHT_SUM_POINTS)
        add eax, [xsi].dSumFrom
        mov edi, eax
        shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
        add xax, [xsi].pData
        mov pSource, xax
        invoke ChtProcs.pMinMaxY, pSource, CHT_SUM_POINTS, addr Part
        .if dPart == 0
          ChtMergeMinMax fLow, dMinIndex, CARRY?
        .else
          ChtMergeMinMax fTop, dMaxIndex, <!!CARRY? && !!ZERO?>
        .endif
      .endif
      inc dPart
    .until dPart == 2

    ;Points after the last block
    mov edi, dBlock1
    shl edi, $Log2(CHT_SUM_POINTS)
    add edi, [xsi].dSumFrom
    mov eax, dEnd
    sub eax, edi
    .if !ZERO?
      mov dItems, eax
      mov eax, edi
      shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
      add xax, [xsi].pData
      mov pSource, xax
      invoke ChtProcs.pMinMaxY, pSource, dItems, addr Part
      ChtMergeMinMax fLow, dMinIndex, CARRY?
      ChtMergeMinMax fTop, dMaxIndex, <!!CARRY? && !!ZERO?>
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.Done
; Purpose:    Finalize the ChartSeries object.
; Arguments:  None.
; Return:     Nothing.

Method ChartSeries.Done, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].pName
  invoke StrDispose, [xsi].pDescription
  MemFree [xsi].pDecBuffer, MEM_SAFE_FREE
  MemFree [xsi].pDecMarkers, MEM_SAFE_FREE
  MemFree [xsi].pSummary, MEM_SAFE_FREE
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.GetToolTipText
; Purpose:    Return a string inforation about data.
; Arguments:  Arg1: -> Destination buffer. Max 1024 chars.
;             Arg2: Data index into ChartSeries.
; Return:     Nothing.

Method ChartSeries.GetToolTipText, uses xbx xdi xsi, pBuffer:PSTRING, dDataIndex:DWORD
  local cStrBufferX[20]:CHR, cStrBufferY[20]:CHR

  SetObject xsi
  OCall xsi.ItemAt, 0, dDataIndex
  fld CHT_FLOAT ptr [xax]
  fld CHT_FLOAT ptr [xax + sizeof(CHT_FLOAT)]
  invoke St0ToStr, addr cStrBufferY, 0, 7, f_NOR or f_TRIM
  fUnload
  invoke St0ToStr, addr cStrBufferX, 0, 7, f_NOR or f_TRIM
  fUnload

  mov xcx, [xsi].pOwner
  mov xdx, [xcx].$Obj(Collection).pOwner
  mov xbx, [xdx].$Obj(ChartWnd).ScaleX.pUnit
  .ifBitClr [xsi].dFlags, CHT_SERIES_USE_Y2
    mov xdi, [xdx].$Obj(ChartWnd).ScaleY1.pUnit
  .else
    mov xdi, [xdx].$Obj(ChartWnd).ScaleY2.pUnit
  .endif

  invoke wsprintf, pBuffer, $OfsCStr("Series Name: %s", CRLF, "Description: %s", CRLF, \
                                     "  X = %s %s", CRLF, "  Y = %s %s"), \
                   [xsi].pName, [xsi].pDescription, \
                   addr cStrBufferX, xbx, addr cStrBufferY, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.InfoReserve
; Purpose:    Reserve room for new InfoAreas, so that the collection doesn't have to grow repeatedly.
; Arguments:  Arg1: Number of new InfoAreas.
; Return:     Nothing.

Method ChartSeries.InfoReserve, uses xdi xsi, dCount:DWORD
  local dLimit:DWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)
  mov eax, dCount
  add eax, [xdi].InfoAreas.dCount
  .if eax > [xdi].InfoAreas.dLimit
    add eax, [xdi].InfoAreas.dDelta
    mov dLimit, eax
    OCall [xdi].InfoAreas::DataCollection.SetLimit, dLimit
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.Init
; Purpose:    Initialize the ChartSeries object.
; Arguments:  Arg1: -> Owner object = ChartWnd.Data
;             Arg2: Capacity in data points.
; Return:     Nothing.

Method ChartSeries.Init, uses xsi, pOwner:POINTER, dCapacity:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner, sizeof(CHT_FLOAT)
  OCall xsi.DimAppend, 2, ARR_MEM_ZERO                  ;Dimension index: X:0, Y:1
  OCall xsi.DimAppend, dCapacity, ARR_MEM_ZERO          ;Data set to zero
  OCall pOwner::Collection.Insert, xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.Load
; Purpose:    Load buffer data from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method ChartSeries.Load, uses xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  mov [xsi].pName, $OCall(pStream::Stream.StrRead)
  mov [xsi].pDescription, $OCall(pStream::Stream.StrRead)
  mov [xsi].dDataMaxXIndex, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dDataMinXIndex, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dDataMaxYIndex, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dDataMinYIndex, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dDataFrom, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dDataCount, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dFlags, $32($OCall(pStream::Stream.BinRead32))
  BitClr [xsi].dFlags, CHT_SERIES_X_SORTED              ;Unknown until the next Scan
  mov [xsi].dDecState, CHT_DEC_INVALID
  m2z [xsi].dSumCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    ChartSeries.Scan
; Purpose:   Scan the X & Y data to find the min and max values => Min & Max indices are set.
; Arguments: Arg1: First element index, starting from 0 to dCapacity - 1.
;            Arg2: Element count.
; Return:    Nothing.
; Note:      - NaNs are ignored.
;            - The summary of the Y data (pSummary) is created at the same time.

Method ChartSeries.Scan, uses xbx xdi xsi, dFrom:DWORD, dCount:DWORD
  local MinMax:CHT_MINMAX, dSorted:DWORD, dBlocks:DWORD, dBytes:DWORD, pSource:POINTER, dItems:DWORD

;  DbgText "ChartSeries.Scan"
  SetObject xsi
  mov [xsi].dDecState, CHT_DEC_INVALID                  ;Data may have changed
  m2z [xsi].dSumCount
  mov dSorted, TRUE
  .if dCount != 0
    mov ebx, dFrom
    shl xbx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xbx, [xsi].pData                                ;xbx -> first point
    mov eax, dFrom
    mov [xsi].dDataMaxXIndex, eax
    mov [xsi].dDataMinXIndex, eax
    mov [xsi].dDataMaxYIndex, eax
    mov [xsi].dDataMinYIndex, eax

    ;Summary
    mov eax, dCount
    dec eax
    shr eax, $Log2(CHT_SUM_POINTS)
    inc eax
    mov dBlocks, eax
    shl eax, $Log2(sizeof(CHT_RANGE))
    mov dBytes, eax
    OCall xsi.DecGrow, addr [xsi].pSummary, addr [xsi].dSumCapacity, dBytes
    .if xax != NULL
      invoke ChtProcs.pSummary, xbx, dCount, [xsi].pSummary
      mov dSorted, eax
      mov xax, [xsi].pData
      mov [xsi].pSumData, xax
      m2m [xsi].dSumFrom, dFrom, eax
      m2m [xsi].dSumCount, dCount, eax
    .else
      mov dSorted, FALSE                                ;Out of memory
    .endif

    ;Y values
    mov eax, dFrom
    add eax, dCount
    mov dItems, eax
    OCall xsi.DecMinMax, dFrom, dItems, addr MinMax
    mov eax, MinMax.dMinIndex
    .if eax != -1
      mov [xsi].dDataMinYIndex, eax
    .endif
    mov eax, MinMax.dMaxIndex
    .if eax != -1
      mov [xsi].dDataMaxYIndex, eax
    .endif

    ;X values
    .if dSorted != FALSE
      mov eax, dItems
      dec eax
      mov [xsi].dDataMaxXIndex, eax
    .else
      invoke ChtProcs.pMinMaxX, xbx, dCount, addr MinMax
      mov eax, MinMax.dMinIndex
      .if eax != -1
        add eax, dFrom
        mov [xsi].dDataMinXIndex, eax
      .endif
      mov eax, MinMax.dMaxIndex
      .if eax != -1
        add eax, dFrom
        mov [xsi].dDataMaxXIndex, eax
      .endif
    .endif

  .else
    mov ecx, -1
    mov [xsi].dDataMaxXIndex, ecx
    mov [xsi].dDataMinXIndex, ecx
    mov [xsi].dDataMaxYIndex, ecx
    mov [xsi].dDataMinYIndex, ecx
  .endif

  .if dSorted != FALSE
    BitSet [xsi].dFlags, CHT_SERIES_X_SORTED
  .else
    BitClr [xsi].dFlags, CHT_SERIES_X_SORTED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSeries.Store
; Purpose:    Store buffer data to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ChartSeries.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.StrWrite, [xsi].pName
  OCall pStream::Stream.StrWrite, [xsi].pDescription
  OCall pStream::Stream.BinWrite32, [xsi].dDataMaxXIndex
  OCall pStream::Stream.BinWrite32, [xsi].dDataMinXIndex
  OCall pStream::Stream.BinWrite32, [xsi].dDataMaxYIndex
  OCall pStream::Stream.BinWrite32, [xsi].dDataMinYIndex
  OCall pStream::Stream.BinWrite32, [xsi].dDataFrom
  OCall pStream::Stream.BinWrite32, [xsi].dDataCount
  OCall pStream::Stream.BinWrite32, [xsi].dFlags
MethodEnd
