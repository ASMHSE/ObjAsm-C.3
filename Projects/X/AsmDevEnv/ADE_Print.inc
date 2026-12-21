; ==================================================================================================
; Title:      ADE_Print.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - printing.
; Notes:      - Print engine (PrnJobInit, PrnJobDrawPage, PrnJobDone): all drawing is done in the
;               physical page coordinates of the printer (printer pixels, origin at the paper
;               corner). The printer DC moves its origin by the physical offset, the preview maps
;               the page to the window with MM_ANISOTROPIC. Both use the same code.
;             - Page layout: margins of Page Setup (Application.PrintMargin, 1/100 mm), header with
;               file name and "page / pages", line numbers, the editor font at PrintFontSize pt
;               ([Application] of ADE.ini, Setup > General, default 10 pt), TABs with
;               the editor TAB width. Long lines are clipped at the right margin.
;             - Print: the print dialog offers "Selection" when lines are selected (preselected)
;               and a page range. Selected lines keep their line numbers.
;             - Printer setup: PrintDlg with PD_PRINTSETUP. Preview: modal window with Print,
;               Previous, Next and Close (keys: PgUp/PgDn, arrows, Home/End, Esc, mouse wheel).
; ==================================================================================================


PRN_FONT_POINTS     equ   10                            ;Default font size on paper (PrintFontSize)
PRV_TOOLBAR_HEIGHT  equ   38                            ;Preview: button bar height [px]
PRV_BORDER          equ   12                            ;Preview: space around the page [px]

PRV_ID_PRINT        equ   100                           ;Preview button IDs
PRV_ID_PREV         equ   101
PRV_ID_NEXT         equ   102
PRV_ID_CLOSE        equ   103

PRN_STR_PREVIEW     equ   178                           ;String IDs (+ language)
PRN_STR_PRINT       equ   179
PRN_STR_PREV        equ   180
PRN_STR_NEXT        equ   181
PRN_STR_CLOSE       equ   182
PRN_STR_SELECTION   equ   183

;PRINTJOB is defined in ADE_Main.inc (used by Editor.Print).

PREVIEWINFO struct
  Job               PRINTJOB  <>
  hOwner            HWND      ?                         ;Disabled while the preview is open
  hWnd              HWND      ?
  dPage             DWORD     ?                         ;Current page (0-based)
  dPrint            DWORD     ?                         ;TRUE: print after closing
  hBtnPrint         HWND      ?
  hBtnPrev          HWND      ?
  hBtnNext          HWND      ?
  hBtnClose         HWND      ?
  dZoom             DWORD     ?                         ;Zoom by touch [%], <= 100 = whole page
  Scroll            POINT     <>                        ;Zoomed: page offset [px], -1 = centered
PREVIEWINFO ends
PPREVIEWINFO typedef ptr PREVIEWINFO

.data
dPrvClassReady      DWORD     FALSE

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnSelLines
; Purpose:    Get the lines covered by the selection of an Editor. A selection that ends at the
;             beginning of a line does not include that line.
; Arguments:  Arg1: -> Editor.
; Return:     eax = First line index or -1 if nothing is selected, edx = last line index.

PrnSelLines proc pEditor:POINTER
  mov xax, pEditor
  mov xcx, [xax].$Obj(Editor).SelectionRange.pBegSelInfo
  mov xdx, [xax].$Obj(Editor).SelectionRange.pEndSelInfo
  .if xcx == NULL || xdx == NULL
    mov eax, -1
    ret
  .endif
  mov eax, [xcx].LOCATION.dLineIndex
  .if eax == [xdx].LOCATION.dLineIndex
    mov eax, [xcx].LOCATION.dCharIndex
    .if eax == [xdx].LOCATION.dCharIndex
      mov eax, -1                                       ;Empty selection
      ret
    .endif
  .endif
  mov ecx, [xcx].LOCATION.dLineIndex                    ;First line
  mov eax, [xdx].LOCATION.dLineIndex                    ;Last line
  .if [xdx].LOCATION.dCharIndex == 0 && eax > ecx
    dec eax                                             ;Ends at a line start
  .endif
  mov edx, eax
  mov eax, ecx
  ret
PrnSelLines endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnJobInit
; Purpose:    Compute the page layout and create the fonts for a printer or information context.
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: -> Editor.
;             Arg3: Printer DC or IC.
;             Arg4: TRUE to print the selected lines only.
; Return:     eax = TRUE if succeeded.

PrnJobInit proc uses xbx xdi xsi pJob:POINTER, pEditor:POINTER, hDC:HDC, dSelOnly:DWORD
  local LogPix:POINT, PrintSize:POINT, MarginPx:RECT, LogFnt:LOGFONT, TM:TEXTMETRIC
  local hPrvFont:HFONT, dValue:DWORD, pFace:PSTRING

  mov xdi, pJob
  invoke MemZero, xdi, sizeof(PRINTJOB)
  mov xsi, pEditor
  mov [xdi].PRINTJOB.pEditor, xsi
  mov xbx, [xsi].$Obj(Editor).pOwner
  mov xbx, [xbx].$Obj(ClientWnd).pOwner                 ;xbx -> Application

  ;Lines
  m2m [xdi].PRINTJOB.dLineCount, [xsi].$Obj(Editor).Lines.dCount, eax
  .if dSelOnly != FALSE
    invoke PrnSelLines, xsi
    .if eax != -1
      mov [xdi].PRINTJOB.dFirstLine, eax
      sub edx, eax
      inc edx
      mov [xdi].PRINTJOB.dLineCount, edx
      mov [xdi].PRINTJOB.dSelection, TRUE
    .endif
  .endif

  ;Page geometry
  mov [xdi].PRINTJOB.PageSize.x, $32($invoke(GetDeviceCaps, hDC, PHYSICALWIDTH))
  mov [xdi].PRINTJOB.PageSize.y, $32($invoke(GetDeviceCaps, hDC, PHYSICALHEIGHT))
  mov [xdi].PRINTJOB.PageOffset.x, $32($invoke(GetDeviceCaps, hDC, PHYSICALOFFSETX))
  mov [xdi].PRINTJOB.PageOffset.y, $32($invoke(GetDeviceCaps, hDC, PHYSICALOFFSETY))
  mov PrintSize.x, $32($invoke(GetDeviceCaps, hDC, HORZRES))
  mov PrintSize.y, $32($invoke(GetDeviceCaps, hDC, VERTRES))
  mov LogPix.x, $32($invoke(GetDeviceCaps, hDC, LOGPIXELSX))
  mov LogPix.y, $32($invoke(GetDeviceCaps, hDC, LOGPIXELSY))
  .if [xdi].PRINTJOB.PageSize.x == 0 || [xdi].PRINTJOB.PageSize.y == 0
    m2m [xdi].PRINTJOB.PageSize.x, PrintSize.x, eax     ;Not a printer
    m2m [xdi].PRINTJOB.PageSize.y, PrintSize.y, eax
  .endif
  .if LogPix.x == 0 || LogPix.y == 0 || [xdi].PRINTJOB.PageSize.x == 0
    xor eax, eax
    ret
  .endif

  ;Margins (1/100 mm => printer px), at least the unprintable border
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.left, LogPix.x, 2540
  .if SDWORD ptr eax < [xdi].PRINTJOB.PageOffset.x
    mov eax, [xdi].PRINTJOB.PageOffset.x
  .endif
  mov [xdi].PRINTJOB.BodyRect.left, eax
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.top, LogPix.y, 2540
  .if SDWORD ptr eax < [xdi].PRINTJOB.PageOffset.y
    mov eax, [xdi].PRINTJOB.PageOffset.y
  .endif
  mov [xdi].PRINTJOB.BodyRect.top, eax
  mov [xdi].PRINTJOB.dHeaderY, eax
  ;Right/bottom: unprintable border = page - offset - printable size
  mov eax, [xdi].PRINTJOB.PageSize.x
  sub eax, [xdi].PRINTJOB.PageOffset.x
  sub eax, PrintSize.x
  mov dValue, eax
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.right, LogPix.x, 2540
  .if SDWORD ptr eax < SDWORD ptr dValue
    mov eax, dValue
  .endif
  mov ecx, [xdi].PRINTJOB.PageSize.x
  sub ecx, eax
  mov [xdi].PRINTJOB.BodyRect.right, ecx
  mov eax, [xdi].PRINTJOB.PageSize.y
  sub eax, [xdi].PRINTJOB.PageOffset.y
  sub eax, PrintSize.y
  mov dValue, eax
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.bottom, LogPix.y, 2540
  .if SDWORD ptr eax < SDWORD ptr dValue
    mov eax, dValue
  .endif
  mov ecx, [xdi].PRINTJOB.PageSize.y
  sub ecx, eax
  mov [xdi].PRINTJOB.BodyRect.bottom, ecx

  ;Fonts: editor font face, Application.dPrintFontSize
  invoke MemZero, addr LogFnt, sizeof(LOGFONT)
  mov xcx, [xsi].$Obj(Editor).pResources
  .if xcx != NULL
    lea xax, [xcx].$Obj(EditorResources).EditorTextRegular.LogFont.lfFaceName
    mov pFace, xax
    .if CHR ptr [xax] != 0
      invoke StrCCopy, addr LogFnt.lfFaceName, pFace, LF_FACESIZE - 1
    .endif
  .endif
  .if LogFnt.lfFaceName == 0
    invoke StrCopy, addr LogFnt.lfFaceName, $OfsCStr("Courier New")
  .endif
  mov eax, [xbx].$Obj(Application).dPrintFontSize
  .if eax == 0
    mov eax, PRN_FONT_POINTS
  .endif
  invoke MulDiv, eax, LogPix.y, -72
  mov LogFnt.lfHeight, eax
  mov LogFnt.lfWeight, FW_NORMAL
  mov LogFnt.lfCharSet, DEFAULT_CHARSET
  mov LogFnt.lfOutPrecision, OUT_DEFAULT_PRECIS
  mov LogFnt.lfClipPrecision, CLIP_DEFAULT_PRECIS
  mov LogFnt.lfQuality, DEFAULT_QUALITY
  mov LogFnt.lfPitchAndFamily, FIXED_PITCH or FF_MODERN
  mov [xdi].PRINTJOB.hFont, $invoke(CreateFontIndirect, addr LogFnt)
  mov LogFnt.lfWeight, FW_BOLD
  mov [xdi].PRINTJOB.hFontBold, $invoke(CreateFontIndirect, addr LogFnt)

  ;Text metrics
  mov hPrvFont, $invoke(SelectObject, hDC, [xdi].PRINTJOB.hFont)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrvFont
  mov eax, TM.tmHeight
  add eax, TM.tmExternalLeading
  .if eax == 0
    inc eax
  .endif
  mov [xdi].PRINTJOB.dLineHeight, eax
  mov eax, TM.tmAveCharWidth
  .if eax == 0
    inc eax
  .endif
  mov [xdi].PRINTJOB.dCharWidth, eax
  mov ecx, 8
  mov xdx, [xsi].$Obj(Editor).pResources
  .if xdx != NULL && [xdx].$Obj(EditorResources).dTabWidth != 0
    mov ecx, [xdx].$Obj(EditorResources).dTabWidth
  .endif
  mul ecx
  mov [xdi].PRINTJOB.dTabPixels, eax
  invoke MulDiv, LogPix.y, 1, 100                       ;~0.25 mm
  .if eax == 0
    inc eax
  .endif
  mov [xdi].PRINTJOB.dPenWidth, eax

  ;Line number column: digits of the last line number + 2 chars gap
  mov dValue, 10
  mov eax, [xdi].PRINTJOB.dFirstLine
  add eax, [xdi].PRINTJOB.dLineCount
  mov ecx, 1
  .while eax >= 10
    xor edx, edx
    div dValue
    inc ecx
  .endw
  add ecx, 2
  mov eax, [xdi].PRINTJOB.dCharWidth
  mul ecx
  mov [xdi].PRINTJOB.dNumWidth, eax

  ;Header (2 lines) above the body, pages
  mov eax, [xdi].PRINTJOB.dLineHeight
  add eax, eax
  add [xdi].PRINTJOB.BodyRect.top, eax
  mov eax, [xdi].PRINTJOB.BodyRect.bottom
  sub eax, [xdi].PRINTJOB.BodyRect.top
  .if SDWORD ptr eax <= 0
    mov eax, 1
  .endif
  xor edx, edx
  div [xdi].PRINTJOB.dLineHeight
  .if eax == 0
    inc eax
  .endif
  mov [xdi].PRINTJOB.dLinesPerPage, eax
  mov ecx, eax
  mov eax, [xdi].PRINTJOB.dLineCount
  add eax, ecx
  dec eax
  xor edx, edx
  div ecx
  .if eax == 0
    inc eax                                             ;An empty file has 1 page
  .endif
  mov [xdi].PRINTJOB.dPageCount, eax
  mov eax, TRUE
  ret
PrnJobInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnJobDone
; Purpose:    Free the resources of a PRINTJOB.
; Arguments:  Arg1: -> PRINTJOB.
; Return:     Nothing.

PrnJobDone proc uses xbx pJob:POINTER
  mov xbx, pJob
  .if [xbx].PRINTJOB.hFont != 0
    invoke DeleteObject, [xbx].PRINTJOB.hFont
    mov [xbx].PRINTJOB.hFont, 0
  .endif
  .if [xbx].PRINTJOB.hFontBold != 0
    invoke DeleteObject, [xbx].PRINTJOB.hFontBold
    mov [xbx].PRINTJOB.hFontBold, 0
  .endif
  ret
PrnJobDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnJobDrawPage
; Purpose:    Draw a page. The DC must map the physical page coordinates (printer px).
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: DC.
;             Arg3: Page index (0-based).
; Return:     Nothing.

PrnJobDrawPage proc uses xbx xdi xsi pJob:POINTER, hDC:HDC, dPage:DWORD
  local dLine:DWORD, dLast:DWORD, dPosY:DWORD, dTextX:DWORD, hPen:HPEN, hPrvPen:HPEN
  local hPrvFont:HFONT, cBuffer[64]:CHR, pName:PSTRING, dLength:DWORD, dPages:DWORD
  local dLineIdx:DWORD, dNumLen:DWORD, dNumX:DWORD, pTabs:POINTER

  mov xdi, pJob
  mov xsi, [xdi].PRINTJOB.pEditor
  invoke SaveDC, hDC
  invoke SetBkMode, hDC, TRANSPARENT
  invoke SetTextColor, hDC, $RGB(0,0,0)

  ;Header: file name (left), page / pages (right), separator line
  mov hPrvFont, $invoke(SelectObject, hDC, [xdi].PRINTJOB.hFontBold)
  mov pName, $invoke(PathFindFileName, [xsi].$Obj(Editor).pFullFileName)
  invoke SetTextAlign, hDC, TA_LEFT or TA_TOP
  invoke StrLength, pName
  mov dLength, eax
  invoke TextOut, hDC, [xdi].PRINTJOB.BodyRect.left, [xdi].PRINTJOB.dHeaderY, pName, dLength
  mov eax, dPage
  inc eax
  mov dLine, eax                                        ;Reused: page number
  lea xbx, cBuffer
  .if [xdi].PRINTJOB.dSelection != FALSE
    invoke SbLoadText, xsi, PRN_STR_SELECTION, xbx, 32  ;"Selection"
    invoke StrLength, xbx
    lea xbx, [xbx + sizeof(CHR)*xax]
    mov CHR ptr [xbx], " "
    mov CHR ptr [xbx + sizeof(CHR)], " "
    add xbx, 2*sizeof(CHR)
  .endif
  m2m dPages, [xdi].PRINTJOB.dPageCount, eax
  WriteF xbx, "各D / 各D", dLine, dPages
  invoke SetTextAlign, hDC, TA_RIGHT or TA_TOP
  invoke StrLength, addr cBuffer
  mov dLength, eax
  invoke TextOut, hDC, [xdi].PRINTJOB.BodyRect.right, [xdi].PRINTJOB.dHeaderY, addr cBuffer, dLength
  mov eax, [xdi].PRINTJOB.dLineHeight
  mov ecx, eax
  shr ecx, 1
  add eax, ecx
  add eax, [xdi].PRINTJOB.dHeaderY
  mov dPosY, eax
  mov hPen, $invoke(CreatePen, PS_SOLID, [xdi].PRINTJOB.dPenWidth, $RGB(0,0,0))
  mov hPrvPen, $invoke(SelectObject, hDC, hPen)
  invoke MoveToEx, hDC, [xdi].PRINTJOB.BodyRect.left, dPosY, NULL
  invoke LineTo, hDC, [xdi].PRINTJOB.BodyRect.right, dPosY
  invoke SelectObject, hDC, hPrvPen
  invoke DeleteObject, hPen

  ;Body
  invoke SelectObject, hDC, [xdi].PRINTJOB.hFont
  invoke IntersectClipRect, hDC, [xdi].PRINTJOB.BodyRect.left, [xdi].PRINTJOB.BodyRect.top, \
                            [xdi].PRINTJOB.BodyRect.right, [xdi].PRINTJOB.BodyRect.bottom
  mov eax, dPage
  mul [xdi].PRINTJOB.dLinesPerPage
  mov dLine, eax                                        ;Relative to dFirstLine
  add eax, [xdi].PRINTJOB.dLinesPerPage
  .if eax > [xdi].PRINTJOB.dLineCount
    mov eax, [xdi].PRINTJOB.dLineCount
  .endif
  mov dLast, eax
  m2m dPosY, [xdi].PRINTJOB.BodyRect.top, eax
  mov eax, [xdi].PRINTJOB.BodyRect.left
  add eax, [xdi].PRINTJOB.dNumWidth
  mov dTextX, eax
  .while TRUE
    mov eax, dLine
    .break .if eax >= dLast
    add eax, [xdi].PRINTJOB.dFirstLine
    .break .if eax >= [xsi].$Obj(Editor).Lines.dCount
    mov dLineIdx, eax

    ;Line number (gray, right aligned)
    inc eax
    mov dLength, eax                                    ;Reused: line number
    lea xbx, cBuffer
    WriteF xbx, "各D", dLength
    invoke SetTextColor, hDC, $RGB(128,128,128)
    invoke SetTextAlign, hDC, TA_RIGHT or TA_TOP
    mov eax, dTextX
    sub eax, [xdi].PRINTJOB.dCharWidth
    mov dNumX, eax
    invoke StrLength, addr cBuffer
    mov dNumLen, eax
    invoke TextOut, hDC, dNumX, dPosY, addr cBuffer, dNumLen

    ;Text
    invoke SetTextColor, hDC, $RGB(0,0,0)
    invoke SetTextAlign, hDC, TA_LEFT or TA_TOP
    OCall [xsi].$Obj(Editor).Lines::Collection.ItemAt, dLineIdx
    .if xax != NULL && [xax].$Obj(EditorLine).pBuffer != NULL && [xax].$Obj(EditorLine).dLength != 0
      m2m pName, [xax].$Obj(EditorLine).pBuffer, xcx
      m2m dLength, [xax].$Obj(EditorLine).dLength, ecx
      lea xax, [xdi].PRINTJOB.dTabPixels
      mov pTabs, xax
      invoke TabbedTextOut, hDC, dTextX, dPosY, pName, dLength, 1, pTabs, dTextX
    .endif

    mov eax, [xdi].PRINTJOB.dLineHeight
    add dPosY, eax
    inc dLine
  .endw

  invoke SelectObject, hDC, hPrvFont
  invoke RestoreDC, hDC, -1
  ret
PrnJobDrawPage endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnGetDefaults
; Purpose:    Make sure the Application has a printer (hDevMode/hDevNames). The default printer is
;             used if none was selected.
; Arguments:  Arg1: -> Application.
; Return:     eax = TRUE if a printer is available.

PrnGetDefaults proc uses xbx pApp:POINTER
  local PrtDlg:PRINTDLG

  mov xbx, pApp
  .if [xbx].$Obj(Application).hDevNames != 0
    mov eax, TRUE
    ret
  .endif
  invoke MemZero, addr PrtDlg, sizeof(PRINTDLG)
  mov PrtDlg.lStructSize, sizeof(PRINTDLG)
  mov PrtDlg.Flags, PD_RETURNDEFAULT
  invoke PrintDlg, addr PrtDlg
  .if eax != FALSE
    m2m [xbx].$Obj(Application).hDevMode, PrtDlg.hDevMode, xax
    m2m [xbx].$Obj(Application).hDevNames, PrtDlg.hDevNames, xax
    mov eax, TRUE
  .endif
  ret
PrnGetDefaults endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnCreateIC
; Purpose:    Create an information context of the current printer.
; Arguments:  Arg1: -> Application.
; Return:     xax = HDC or 0.

PrnCreateIC proc uses xbx xdi xsi pApp:POINTER
  local hIC:HDC, pDevMode:POINTER, pDriver:PSTRING, pDevice:PSTRING

  mov xbx, pApp
  mov hIC, 0
  invoke PrnGetDefaults, xbx
  .if eax != FALSE
    invoke GlobalLock, [xbx].$Obj(Application).hDevNames
    .if xax != NULL
      mov xsi, xax                                      ;xsi -> DEVNAMES
      movzx eax, [xsi].DEVNAMES.wDriverOffset
      lea xax, [xsi + sizeof(CHR)*xax]
      mov pDriver, xax
      movzx eax, [xsi].DEVNAMES.wDeviceOffset
      lea xax, [xsi + sizeof(CHR)*xax]
      mov pDevice, xax
      mov pDevMode, NULL
      .if [xbx].$Obj(Application).hDevMode != 0
        mov pDevMode, $invoke(GlobalLock, [xbx].$Obj(Application).hDevMode)
      .endif
      mov hIC, $invoke(CreateIC, pDriver, pDevice, NULL, pDevMode)
      .if pDevMode != NULL
        invoke GlobalUnlock, [xbx].$Obj(Application).hDevMode
      .endif
      invoke GlobalUnlock, [xbx].$Obj(Application).hDevNames
    .endif
  .endif
  mov xax, hIC
  ret
PrnCreateIC endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPrinterSetup
; Purpose:    Show the printer setup dialog and keep the selected printer.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

PrnPrinterSetup proc uses xbx pApp:POINTER
  local PrtDlg:PRINTDLG

  mov xbx, pApp
  invoke MemZero, addr PrtDlg, sizeof(PRINTDLG)
  mov PrtDlg.lStructSize, sizeof(PRINTDLG)
  m2m PrtDlg.hwndOwner, [xbx].$Obj(Application).hWnd, xax
  m2m PrtDlg.hDevMode, [xbx].$Obj(Application).hDevMode, xax
  m2m PrtDlg.hDevNames, [xbx].$Obj(Application).hDevNames, xax
  mov PrtDlg.Flags, PD_PRINTSETUP
  invoke PrintDlg, addr PrtDlg
  .if eax != FALSE
    m2m [xbx].$Obj(Application).hDevMode, PrtDlg.hDevMode, xax
    m2m [xbx].$Obj(Application).hDevNames, PrtDlg.hDevNames, xax
  .endif
  ret
PrnPrinterSetup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewUpdate
; Purpose:    Update the window title and the button states of the preview.
; Arguments:  Arg1: -> PREVIEWINFO.
; Return:     Nothing.

PrnPreviewUpdate proc uses xbx xdi pInfo:PPREVIEWINFO
  local cTitle[ADE_PATH_CHARS + 64]:CHR, dPageNum:DWORD, pName:PSTRING, dState:DWORD, dPages:DWORD

  mov xbx, pInfo
  mov xax, [xbx].PREVIEWINFO.Job.pEditor
  mov pName, $invoke(PathFindFileName, [xax].$Obj(Editor).pFullFileName)
  lea xdi, cTitle
  invoke SbLoadText, [xbx].PREVIEWINFO.Job.pEditor, PRN_STR_PREVIEW, xdi, 64
  invoke StrLength, xdi
  lea xdi, [xdi + sizeof(CHR)*xax]
  mov eax, [xbx].PREVIEWINFO.dPage
  inc eax
  mov dPageNum, eax
  m2m dPages, [xbx].PREVIEWINFO.Job.dPageCount, eax
  WriteF xdi, " - 吁T - 各D / 各D", pName, dPageNum, dPages
  invoke SetWindowText, [xbx].PREVIEWINFO.hWnd, addr cTitle

  xor eax, eax
  .if [xbx].PREVIEWINFO.dPage != 0
    inc eax
  .endif
  mov dState, eax
  invoke EnableWindow, [xbx].PREVIEWINFO.hBtnPrev, dState
  mov eax, [xbx].PREVIEWINFO.dPage
  inc eax
  xor ecx, ecx
  .if eax < [xbx].PREVIEWINFO.Job.dPageCount
    inc ecx
  .endif
  mov dState, ecx
  invoke EnableWindow, [xbx].PREVIEWINFO.hBtnNext, dState
  invoke InvalidateRect, [xbx].PREVIEWINFO.hWnd, NULL, FALSE
  ret
PrnPreviewUpdate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewGoto
; Purpose:    Show another page of the preview.
; Arguments:  Arg1: -> PREVIEWINFO.
;             Arg2: New page index (clamped).
; Return:     Nothing.

PrnPreviewGoto proc pInfo:PPREVIEWINFO, sdPage:SDWORD
  mov xcx, pInfo
  mov eax, sdPage
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov edx, [xcx].PREVIEWINFO.Job.dPageCount
  dec edx
  .if SDWORD ptr eax > SDWORD ptr edx
    mov eax, edx
  .endif
  .if eax != [xcx].PREVIEWINFO.dPage
    mov [xcx].PREVIEWINFO.dPage, eax
    invoke PrnPreviewUpdate, pInfo
  .endif
  ret
PrnPreviewGoto endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewClose
; Purpose:    Close the preview window (the owner is enabled first to keep the window order).
; Arguments:  Arg1: -> PREVIEWINFO.
; Return:     Nothing.

PrnPreviewClose proc uses xbx pInfo:PPREVIEWINFO
  mov xbx, pInfo
  invoke EnableWindow, [xbx].PREVIEWINFO.hOwner, TRUE
  invoke SetActiveWindow, [xbx].PREVIEWINFO.hOwner
  invoke DestroyWindow, [xbx].PREVIEWINFO.hWnd
  ret
PrnPreviewClose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewKey
; Purpose:    Keyboard navigation of the preview.
; Arguments:  Arg1: -> PREVIEWINFO.
;             Arg2: Virtual key code.
; Return:     eax = TRUE if handled.

PrnPreviewKey proc uses xbx pInfo:PPREVIEWINFO, dKey:DWORD
  mov xbx, pInfo
  mov eax, dKey
  .if eax == VK_ESCAPE
    invoke PrnPreviewClose, xbx
  .elseif eax == VK_NEXT || eax == VK_RIGHT || eax == VK_DOWN || eax == VK_SPACE
    mov eax, [xbx].PREVIEWINFO.dPage
    inc eax
    invoke PrnPreviewGoto, xbx, eax
  .elseif eax == VK_PRIOR || eax == VK_LEFT || eax == VK_UP || eax == VK_BACK
    mov eax, [xbx].PREVIEWINFO.dPage
    dec eax
    invoke PrnPreviewGoto, xbx, eax
  .elseif eax == VK_HOME
    invoke PrnPreviewGoto, xbx, 0
  .elseif eax == VK_END
    invoke PrnPreviewGoto, xbx, 7FFFFFFFh
  .else
    xor eax, eax
    ret
  .endif
  mov eax, TRUE
  ret
PrnPreviewKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewPlace
; Purpose:    Position of the page on one axis: centered if it fits, otherwise moved by the scroll
;             offset, which is limited (and set to the middle if it is -1).
; Arguments:  Arg1: Available size [px].
;             Arg2: Page size [px].
;             Arg3: Offset of the available area [px].
;             Arg4: -> Scroll offset (SDWORD).
; Return:     eax = Page position [px].

PrnPreviewPlace proc dAvail:DWORD, dSize:DWORD, dOffset:DWORD, pScroll:POINTER
  mov eax, dAvail
  .if SDWORD ptr eax >= SDWORD ptr dSize
    sub eax, dSize
    shr eax, 1
    add eax, dOffset
  .else
    mov ecx, dSize
    sub ecx, eax                                        ;ecx = Largest offset
    mov xdx, pScroll
    mov eax, [xdx]
    .if eax == -1
      mov eax, ecx
      shr eax, 1
    .elseif SDWORD ptr eax < 0
      xor eax, eax
    .elseif SDWORD ptr eax > SDWORD ptr ecx
      mov eax, ecx
    .endif
    mov [xdx], eax
    neg eax
    add eax, dOffset
  .endif
  ret
PrnPreviewPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewPaint
; Purpose:    Draw the preview (double buffered): gray background, page with shadow, content.
; Arguments:  Arg1: -> PREVIEWINFO.
;             Arg2: Window DC.
; Return:     Nothing.

PrnPreviewPaint proc uses xbx xdi xsi pInfo:PPREVIEWINFO, hDC:HDC
  local ClientRect:RECT, PageRect:RECT, ShadowRect:RECT, hMemDC:HDC, hBmp:HBITMAP, hPrvBmp:HBITMAP
  local dAvailX:DWORD, dAvailY:DWORD, dPageX:DWORD, dPageY:DWORD, dWidth:DWORD, dHeight:DWORD

  mov xbx, pInfo
  invoke GetClientRect, [xbx].PREVIEWINFO.hWnd, addr ClientRect
  m2m dWidth, ClientRect.right, eax
  m2m dHeight, ClientRect.bottom, eax
  .if dWidth == 0 || dHeight == 0
    ret
  .endif
  mov hMemDC, $invoke(CreateCompatibleDC, hDC)
  mov hBmp, $invoke(CreateCompatibleBitmap, hDC, dWidth, dHeight)
  mov hPrvBmp, $invoke(SelectObject, hMemDC, hBmp)

  ;Background
  invoke GetSysColorBrush, COLOR_APPWORKSPACE
  invoke FillRect, hMemDC, addr ClientRect, xax

  ;Page size on the screen (aspect ratio of the paper)
  mov eax, dWidth
  sub eax, 2*PRV_BORDER
  mov dAvailX, eax
  mov eax, dHeight
  sub eax, 2*PRV_BORDER + PRV_TOOLBAR_HEIGHT
  mov dAvailY, eax
  .if SDWORD ptr dAvailX > 16 && SDWORD ptr dAvailY > 16
    invoke MulDiv, dAvailY, [xbx].PREVIEWINFO.Job.PageSize.x, [xbx].PREVIEWINFO.Job.PageSize.y
    mov dPageX, eax
    m2m dPageY, dAvailY, eax
    mov eax, dPageX
    .if eax > dAvailX
      m2m dPageX, dAvailX, eax
      invoke MulDiv, dAvailX, [xbx].PREVIEWINFO.Job.PageSize.y, [xbx].PREVIEWINFO.Job.PageSize.x
      mov dPageY, eax
    .endif
    ;Zoom by touch (ADE_Touch.inc): larger than the whole page, moved by Scroll
    .if [xbx].PREVIEWINFO.dZoom > 100
      mov dPageX, $32($invoke(MulDiv, dPageX, [xbx].PREVIEWINFO.dZoom, 100))
      mov dPageY, $32($invoke(MulDiv, dPageY, [xbx].PREVIEWINFO.dZoom, 100))
    .endif
    ;Centered below the button bar (or moved, if larger)
    invoke PrnPreviewPlace, dWidth, dPageX, 0, addr [xbx].PREVIEWINFO.Scroll.x
    mov PageRect.left, eax
    add eax, dPageX
    mov PageRect.right, eax
    invoke PrnPreviewPlace, dAvailY, dPageY, PRV_TOOLBAR_HEIGHT + PRV_BORDER, \
                            addr [xbx].PREVIEWINFO.Scroll.y
    mov PageRect.top, eax
    add eax, dPageY
    mov PageRect.bottom, eax

    ;Shadow and paper
    s2s ShadowRect, PageRect, xax, xcx
    add ShadowRect.left, 4
    add ShadowRect.top, 4
    add ShadowRect.right, 4
    add ShadowRect.bottom, 4
    invoke GetSysColorBrush, COLOR_3DDKSHADOW
    invoke FillRect, hMemDC, addr ShadowRect, xax
    invoke GetStockObject, WHITE_BRUSH
    invoke FillRect, hMemDC, addr PageRect, xax

    ;Content: page coordinates => screen
    invoke SaveDC, hMemDC
    invoke IntersectClipRect, hMemDC, PageRect.left, PageRect.top, PageRect.right, PageRect.bottom
    invoke SetMapMode, hMemDC, MM_ANISOTROPIC
    invoke SetWindowExtEx, hMemDC, [xbx].PREVIEWINFO.Job.PageSize.x, [xbx].PREVIEWINFO.Job.PageSize.y, NULL
    invoke SetViewportExtEx, hMemDC, dPageX, dPageY, NULL
    invoke SetViewportOrgEx, hMemDC, PageRect.left, PageRect.top, NULL
    invoke PrnJobDrawPage, addr [xbx].PREVIEWINFO.Job, hMemDC, [xbx].PREVIEWINFO.dPage
    invoke RestoreDC, hMemDC, -1
  .endif

  invoke BitBlt, hDC, 0, 0, dWidth, dHeight, hMemDC, 0, 0, SRCCOPY
  invoke SelectObject, hMemDC, hPrvBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hMemDC
  ret
PrnPreviewPaint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewProc
; Purpose:    Window procedure of the print preview.
; Arguments:  Window procedure arguments.
; Return:     Message dependent.

PrnPreviewProc proc uses xbx xdi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, cText[64]:CHR, hGuiFont:HFONT, dPosX:DWORD, dStrID:DWORD, hCtlID:HMENU

  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xbx, [xax].CREATESTRUCT.lpCreateParams
    invoke SetWindowLongPtr, hWnd, GWLP_USERDATA, xbx
    m2m [xbx].PREVIEWINFO.hWnd, hWnd, xax
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam
    ret
  .endif
  invoke GetWindowLongPtr, hWnd, GWLP_USERDATA
  mov xbx, xax                                          ;xbx -> PREVIEWINFO or NULL
  .if xbx == NULL
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam
    ret
  .endif

  mov eax, uMsg
  .if eax == WM_CREATE
    ;Buttons
    mov hGuiFont, $invoke(GetStockObject, DEFAULT_GUI_FONT)
    mov dPosX, 8
    xor edi, edi
    .while edi < 4
      mov eax, edi
      add eax, PRN_STR_PRINT
      mov dStrID, eax
      invoke SbLoadText, [xbx].PREVIEWINFO.Job.pEditor, dStrID, addr cText, lengthof cText
      mov eax, edi
      add eax, PRV_ID_PRINT
      mov hCtlID, xax
      invoke CreateWindowEx, 0, $OfsCStr("BUTTON"), addr cText, \
                             WS_CHILD or WS_VISIBLE or WS_TABSTOP or BS_PUSHBUTTON, \
                             dPosX, 6, 96, 26, hWnd, hCtlID, hInstance, NULL
      mov [xbx + sizeof(HWND)*xdi].PREVIEWINFO.hBtnPrint, xax
      invoke SendMessage, xax, WM_SETFONT, hGuiFont, FALSE
      add dPosX, 104
      inc edi
    .endw
    invoke PrnPreviewUpdate, xbx
    xor eax, eax

  .elseif eax == WM_ERASEBKGND
    mov eax, TRUE                                       ;Everything is painted in WM_PAINT

  .elseif eax == WM_PAINT
    invoke BeginPaint, hWnd, addr PS
    invoke PrnPreviewPaint, xbx, PS.hdc
    invoke EndPaint, hWnd, addr PS
    xor eax, eax

  .elseif eax == WM_SIZE
    invoke InvalidateRect, hWnd, NULL, FALSE
    xor eax, eax

  .elseif eax == WM_COMMAND
    movzx eax, WORD ptr wParam
    .if eax == PRV_ID_PRINT
      mov [xbx].PREVIEWINFO.dPrint, TRUE
      invoke PrnPreviewClose, xbx
    .elseif eax == PRV_ID_PREV
      invoke PrnPreviewKey, xbx, VK_PRIOR
    .elseif eax == PRV_ID_NEXT
      invoke PrnPreviewKey, xbx, VK_NEXT
    .elseif eax == PRV_ID_CLOSE || eax == IDCANCEL
      invoke PrnPreviewClose, xbx
    .endif
    .if [xbx].PREVIEWINFO.hWnd != 0
      invoke IsWindow, hWnd
      .if eax != FALSE
        invoke SetFocus, hWnd                           ;Keep the keys in the preview
      .endif
    .endif
    xor eax, eax

  .elseif eax == WM_KEYDOWN
    invoke PrnPreviewKey, xbx, DWORD ptr wParam
    xor eax, eax

  .elseif eax == WM_GESTURE || eax == WM_GESTURENOTIFY || eax == WM_LBUTTONDBLCLK
    invoke TouchPreviewMsg, xbx, hWnd, uMsg, wParam, lParam  ;ADE_Touch.inc
    .if eax == FALSE
      invoke DefWindowProc, hWnd, uMsg, wParam, lParam
    .else
      xor eax, eax
    .endif

  .elseif eax == WM_MOUSEWHEEL
    mov eax, DWORD ptr wParam
    sar eax, 16
    .if SDWORD ptr eax > 0
      invoke PrnPreviewKey, xbx, VK_PRIOR
    .else
      invoke PrnPreviewKey, xbx, VK_NEXT
    .endif
    xor eax, eax

  .elseif eax == WM_CLOSE
    invoke PrnPreviewClose, xbx
    xor eax, eax

  .elseif eax == WM_NCDESTROY
    invoke SetWindowLongPtr, hWnd, GWLP_USERDATA, 0
    mov [xbx].PREVIEWINFO.hWnd, 0
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam

  .else
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
PrnPreviewProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreview
; Purpose:    Show the print preview of an Editor (modal). "Print" in the preview opens the print
;             dialog afterwards.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

PrnPreview proc uses xbx xdi xsi pEditor:POINTER
  local Info:PREVIEWINFO, hIC:HDC, WC:WNDCLASSEX, Msg:MSG, WndRect:RECT, pApp:POINTER
  local dWidth:DWORD, dHeight:DWORD

  mov xsi, pEditor
  mov xax, [xsi].$Obj(Editor).pOwner
  mov xbx, [xax].$Obj(ClientWnd).pOwner                 ;xbx -> Application
  mov pApp, xbx

  ;Layout of the current printer
  mov hIC, $invoke(PrnCreateIC, xbx)
  .if xax == 0
    invoke MessageBeep, MB_ICONWARNING                  ;No printer installed
    ret
  .endif
  invoke MemZero, addr Info, sizeof(PREVIEWINFO)
  invoke PrnJobInit, addr Info.Job, xsi, hIC, FALSE
  mov edi, eax
  invoke DeleteDC, hIC
  .if edi == FALSE
    invoke PrnJobDone, addr Info.Job
    ret
  .endif

  ;Window class
  .if dPrvClassReady == FALSE
    invoke MemZero, addr WC, sizeof(WNDCLASSEX)
    mov WC.cbSize, sizeof(WNDCLASSEX)
    mov WC.style, CS_HREDRAW or CS_VREDRAW or CS_DBLCLKS          ;Double tap (ADE_Touch.inc)
    mov xax, offset PrnPreviewProc
    mov WC.lpfnWndProc, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, NULL, IDC_ARROW)
    mov WC.hbrBackground, NULL
    mov xax, $OfsCStr("ADE_PrintPreview")
    mov WC.lpszClassName, xax
    invoke RegisterClassEx, addr WC
    mov dPrvClassReady, TRUE
  .endif

  ;Same size as the main window, modal
  m2m Info.hOwner, [xbx].$Obj(Application).hWnd, xax
  invoke GetWindowRect, Info.hOwner, addr WndRect
  mov eax, WndRect.right
  sub eax, WndRect.left
  mov dWidth, eax
  mov eax, WndRect.bottom
  sub eax, WndRect.top
  mov dHeight, eax
  invoke EnableWindow, Info.hOwner, FALSE
  invoke CreateWindowEx, 0, $OfsCStr("ADE_PrintPreview"), NULL, WS_OVERLAPPEDWINDOW or WS_VISIBLE, \
                         WndRect.left, WndRect.top, dWidth, dHeight, Info.hOwner, 0, hInstance, addr Info
  .if xax == 0
    invoke EnableWindow, Info.hOwner, TRUE
    invoke PrnJobDone, addr Info.Job
    ret
  .endif
  invoke SetFocus, xax

  ;Modal message loop
  .while Info.hWnd != 0
    invoke GetMessage, addr Msg, 0, 0, 0
    .if eax == 0
      invoke PostQuitMessage, DWORD ptr Msg.wParam      ;WM_QUIT for the main loop
      .if Info.hWnd != 0
        invoke PrnPreviewClose, addr Info
      .endif
      .break
    .endif
    ;Navigation keys of the buttons go to the preview
    .if Msg.message == WM_KEYDOWN && Info.hWnd != 0
      mov xax, Msg.hwnd
      .if xax != Info.hWnd
        invoke IsChild, Info.hWnd, Msg.hwnd
        .if eax != FALSE && Msg.wParam != VK_TAB && Msg.wParam != VK_RETURN
          invoke PrnPreviewKey, addr Info, DWORD ptr Msg.wParam
          .if eax != FALSE
            .continue
          .endif
        .endif
      .endif
    .endif
    invoke TranslateMessage, addr Msg
    invoke DispatchMessage, addr Msg
  .endw
  invoke EnableWindow, Info.hOwner, TRUE                ;In any case
  invoke PrnJobDone, addr Info.Job

  .if Info.dPrint != FALSE
    OCall xsi::Editor.Print
  .endif
  ret
PrnPreview endp
