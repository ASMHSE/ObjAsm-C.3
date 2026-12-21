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
    mov ebx, dFirst
    shl xbx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xbx, [xsi].pData
    mov ecx, [xsi].dDataCount
    xor edx, edx
    fld [xdi].ScaleX.fScaleMin                          ;Min
    fld [xdi].ScaleX.fScaleMax                          ;Max | Min
    .while ecx != 0
      fld CHT_FLOAT ptr [xbx]                           ;X | Max | Min
      fcomi st(0), st(2)
      .if !CARRY?                                       ;X >= Min
        fcomi st(0), st(1)
        .if CARRY? || ZERO?                             ;X <= Max
          inc edx
        .endif
      .endif
      fUnload
      add xbx, 2*sizeof(CHT_FLOAT)
      dec ecx
    .endw
    fUnload 2
    mov dVisible, edx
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
; Method:     ChartSeries.DecInvalidate
; Purpose:    Force a rebuild of the decimation cache on the next Draw. Call it after changing the
;             data of the series without calling Scan.
; Arguments:  None.
; Return:     Nothing.

Method ChartSeries.DecInvalidate
  SetObject xcx
  mov [xcx].dDecState, CHT_DEC_INVALID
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
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    ChartSeries.Scan
; Purpose:   Scan the X & Y data to find the min and max values => Min & Max indices are set.
; Arguments: Arg1: First element index, starting from 0 to dCapacity - 1.
;            Arg2: Element count.
; Return:    Nothing.

Method ChartSeries.Scan, uses xbx xdi xsi, dFrom:DWORD, dCount:DWORD
  local dMaxX:DWORD, dMinX:DWORD, dMaxY:DWORD, dMinY:DWORD      ;They are all indices
  local dSorted:DWORD

;  DbgText "ChartSeries.Scan"
  SetObject xsi
  mov [xsi].dDecState, CHT_DEC_INVALID                  ;Data may have changed
  mov dSorted, TRUE
  .if dCount != 0
    mov edi, dFrom
    mov dMaxX, edi
    mov dMinX, edi
    mov dMaxY, edi
    mov dMinY, edi

    mov xbx, $OCall(xsi.ItemAt, 0, edi)
    fld CHT_FLOAT ptr [xbx]                               ;Load first X data
    fld st(0)                                             ;Copy it
    fld CHT_FLOAT ptr [xbx + sizeof(CHT_FLOAT)]           ;Load first Y data
    fld st(0)                                             ;Copy it

    mov edi, 1                                            ;First values are just loaded
    .while edi < dCount                                   ;MaxY | MinY | MaxX | MinX
      add xbx, 2*sizeof(CHT_FLOAT)
      fld CHT_FLOAT ptr [xbx]                             ;  X  | MaxY | MinY | MaxX | MinX
      fcomi st(0), st(3)                                  ;Compare with maximum
      .if !CARRY?                                         ;st(0) > st(1)
        mov dMaxX, edi                                    ;Store relative index
        fst st(3)                                         ;Store new max
      .else
        mov dSorted, FALSE                                ;X is below a previous X
      .endif
      fcomi st(0), st(4)                                  ;Compare with minimum
      .if CARRY?                                          ;st(0) < st(1)
        mov dMinX, edi                                    ;Store relative index
        fst st(4)                                         ;Store new min
      .endif
      fUnload 1                                           ;MaxY | MinY | MaxX | MinX

      fld CHT_FLOAT ptr [xbx + sizeof(CHT_FLOAT)]         ;  Y  | MaxY | MinY | MaxX | MinX
      fcomi st(0), st(1)                                  ;Compare with maximum
      .if !CARRY?                                         ;st(0) > st(1)
        mov dMaxY, edi                                    ;Store relative index
        fst st(1)                                         ;Store new max
      .endif
      fcomi st(0), st(2)                                  ;Compare with minimum
      .if CARRY?                                          ;st(0) < st(1)
        mov dMinY, edi                                    ;Store relative index
        fst st(2)                                         ;Store new min
      .endif
      fUnload 1                                           ;MaxY | MinY | MaxX | MinX

      inc edi
    .endw
    fUnload 4                                             ;Unload FPU stack

    mov ecx, dFrom

    mov eax, dMaxX                                        ;Calculate index of max data X
    add eax, ecx
    mov [xsi].dDataMaxXIndex, eax
    mov eax, dMinX                                        ;Calculate index of min data X
    add eax, ecx
    mov [xsi].dDataMinXIndex, eax

    mov eax, dMaxY                                        ;Calculate index of max data Y
    add eax, ecx
    mov [xsi].dDataMaxYIndex, eax
    add ecx, dMinY                                        ;Calculate index of min data Y
    mov [xsi].dDataMinYIndex, ecx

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
