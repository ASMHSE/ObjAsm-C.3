; ==================================================================================================
; Title:      DebugCenter_Print.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter - printing (ported from ADE_Print.inc).
; Notes:      - Print engine (PrnJobInit, PrnJobDrawPage, PrnJobDone): all drawing is done in the
;               physical page coordinates of the printer (printer pixels, origin at the paper
;               corner). The printer DC moves its origin by the physical offset, the preview maps
;               the page to the window with MM_ANISOTROPIC. Both use the same code.
;             - The page layout is shared: margins of Page Setup (Application.PrintMargin,
;               1/100 mm), header with the window name and "page / pages" and a separator line.
;               The body is drawn by the MDI child (polymorphic):
;                 DbgMdiChild.PrnLayout   computes the pages of the child content.
;                 DbgMdiChild.PrnDrawPage draws the body of one page.
;               - DbgMdiChildTxt: the text lines with line numbers, at PRN_FONT_POINTS, TABs every
;                 8 chars. Long lines are clipped at the right margin. Selected lines only, if
;                 "Selection" is chosen in the print dialog (preselected when text is selected).
;               - DbgMdiChildBmp: the bitmap, scaled to fit the page.
;               - DbgMdiChildCht: a snapshot of the chart window, scaled to fit the page.
;             - Printer setup: PrintDlg with PD_PRINTSETUP. Page setup: PageSetupDlg (OnCommand).
;               Preview: modal window with Print, Previous, Next and Close
;               (keys: PgUp/PgDn, arrows, Home/End, Esc, mouse wheel).
; ==================================================================================================


PRN_FONT_POINTS     equ   10                            ;Font size on paper [pt]
PRN_TAB_CHARS       equ   8                             ;TAB stop distance [chars]
PRV_TOOLBAR_HEIGHT  equ   38                            ;Preview: button bar height [px at 96 dpi]
PRV_BORDER          equ   12                            ;Preview: space around the page [px at 96 dpi]

PRV_ID_PRINT        equ   100                           ;Preview button IDs
PRV_ID_PREV         equ   101
PRV_ID_NEXT         equ   102
PRV_ID_CLOSE        equ   103

PRN_STR_PREVIEW     equ   180                           ;String IDs (+ language)
PRN_STR_PRINT       equ   181
PRN_STR_PREV        equ   182
PRN_STR_NEXT        equ   183
PRN_STR_CLOSE       equ   184
PRN_STR_SELECTION   equ   142

;PRINTJOB is defined in DebugCenter_Globals.inc (used by the MDI children).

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
  hFont             HFONT     ?                         ;Button font of dDpi
  dDpi              DWORD     ?                         ;DPI of the preview window
PREVIEWINFO ends
PPREVIEWINFO typedef ptr PREVIEWINFO

CStr szPrvClass,    "OAC_DbgPrintPreview"

.data
dPrvClassReady      DWORD     FALSE

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnLoadText
; Purpose:    Load a string of the current language.
; Arguments:  Arg1: String offset (language independent).
;             Arg2: -> Buffer.
;             Arg3: Buffer size in chars.
; Return:     eax = Number of chars.

PrnLoadText proc dOffset:DWORD, pBuffer:POINTER, dChars:DWORD
  mov edx, $ObjTmpl(Application).dLanguage
  add edx, dOffset
  invoke LoadString, hInstance, edx, pBuffer, dChars
  .if eax == 0
    mov xcx, pBuffer
    m2z CHR ptr [xcx]                                   ;Not found => empty string
  .endif
  ret
PrnLoadText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnGetTitle
; Purpose:    Get the name of an MDI child (window text without path).
; Arguments:  Arg1: -> DbgMdiChild.
;             Arg2: -> Buffer.
;             Arg3: Buffer size in chars.
; Return:     xax -> Name inside the buffer.

PrnGetTitle proc pChild:POINTER, pBuffer:POINTER, dChars:DWORD
  mov xcx, pBuffer
  m2z CHR ptr [xcx]
  mov xax, pChild
  invoke GetWindowText, [xax].$Obj(DbgMdiChild).hWnd, pBuffer, dChars
  invoke StrRScan, pBuffer, "\"
  .if xax != NULL
    add xax, sizeof(CHR)
  .else
    mov xax, pBuffer
  .endif
  ret
PrnGetTitle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnJobInit
; Purpose:    Compute the page layout and create the fonts for a printer or information context.
;             The MDI child computes the pages of its content (DbgMdiChild.PrnLayout).
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: -> DbgMdiChild.
;             Arg3: Printer DC or IC.
;             Arg4: TRUE to print the selection only.
; Return:     eax = TRUE if succeeded.

PrnJobInit proc uses xbx xdi xsi pJob:POINTER, pChild:POINTER, hDC:HDC, dSelOnly:DWORD
  local PrintSize:POINT, LogFnt:LOGFONT, TM:TEXTMETRIC, hPrvFont:HFONT, dValue:DWORD

  mov xdi, pJob
  invoke MemZero, xdi, sizeof(PRINTJOB)
  mov xsi, pChild
  mov [xdi].PRINTJOB.pChild, xsi
  mov xax, [xsi].$Obj(DbgMdiChild).pOwner
  mov xbx, [xax].$Obj(DbgMdiClient).pOwner              ;xbx -> Application

  ;Page geometry
  mov [xdi].PRINTJOB.PageSize.x, $32($invoke(GetDeviceCaps, hDC, PHYSICALWIDTH))
  mov [xdi].PRINTJOB.PageSize.y, $32($invoke(GetDeviceCaps, hDC, PHYSICALHEIGHT))
  mov [xdi].PRINTJOB.PageOffset.x, $32($invoke(GetDeviceCaps, hDC, PHYSICALOFFSETX))
  mov [xdi].PRINTJOB.PageOffset.y, $32($invoke(GetDeviceCaps, hDC, PHYSICALOFFSETY))
  mov PrintSize.x, $32($invoke(GetDeviceCaps, hDC, HORZRES))
  mov PrintSize.y, $32($invoke(GetDeviceCaps, hDC, VERTRES))
  mov [xdi].PRINTJOB.LogPix.x, $32($invoke(GetDeviceCaps, hDC, LOGPIXELSX))
  mov [xdi].PRINTJOB.LogPix.y, $32($invoke(GetDeviceCaps, hDC, LOGPIXELSY))
  .if [xdi].PRINTJOB.PageSize.x == 0 || [xdi].PRINTJOB.PageSize.y == 0
    m2m [xdi].PRINTJOB.PageSize.x, PrintSize.x, eax     ;Not a printer
    m2m [xdi].PRINTJOB.PageSize.y, PrintSize.y, eax
  .endif
  .if [xdi].PRINTJOB.LogPix.x == 0 || [xdi].PRINTJOB.LogPix.y == 0 || \
      [xdi].PRINTJOB.PageSize.x == 0 || [xdi].PRINTJOB.PageSize.y == 0
    xor eax, eax
    ret
  .endif

  ;Margins (1/100 mm => printer px), at least the unprintable border
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.left, [xdi].PRINTJOB.LogPix.x, 2540
  .if SDWORD ptr eax < [xdi].PRINTJOB.PageOffset.x
    mov eax, [xdi].PRINTJOB.PageOffset.x
  .endif
  mov [xdi].PRINTJOB.BodyRect.left, eax
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.top, [xdi].PRINTJOB.LogPix.y, 2540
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
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.right, [xdi].PRINTJOB.LogPix.x, 2540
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
  invoke MulDiv, [xbx].$Obj(Application).PrintMargin.bottom, [xdi].PRINTJOB.LogPix.y, 2540
  .if SDWORD ptr eax < SDWORD ptr dValue
    mov eax, dValue
  .endif
  mov ecx, [xdi].PRINTJOB.PageSize.y
  sub ecx, eax
  mov [xdi].PRINTJOB.BodyRect.bottom, ecx

  ;Fonts: face of the application text font, PRN_FONT_POINTS
  invoke MemZero, addr LogFnt, sizeof(LOGFONT)
  .if [xbx].$Obj(Application).hFont != 0
    invoke GetObject, [xbx].$Obj(Application).hFont, sizeof(LOGFONT), addr LogFnt
  .endif
  .if LogFnt.lfFaceName == 0
    invoke StrCopy, addr LogFnt.lfFaceName, $OfsCStr("Courier New")
  .endif
  invoke MulDiv, PRN_FONT_POINTS, [xdi].PRINTJOB.LogPix.y, -72
  mov LogFnt.lfHeight, eax
  m2z LogFnt.lfWidth
  m2z LogFnt.lfEscapement
  m2z LogFnt.lfOrientation
  mov LogFnt.lfWeight, FW_NORMAL
  m2z LogFnt.lfItalic
  m2z LogFnt.lfUnderline
  m2z LogFnt.lfStrikeOut
  mov LogFnt.lfCharSet, DEFAULT_CHARSET
  mov LogFnt.lfOutPrecision, OUT_DEFAULT_PRECIS
  mov LogFnt.lfClipPrecision, CLIP_DEFAULT_PRECIS
  mov LogFnt.lfQuality, DEFAULT_QUALITY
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
  invoke MulDiv, [xdi].PRINTJOB.LogPix.y, 1, 100        ;~0.25 mm
  .if eax == 0
    inc eax
  .endif
  mov [xdi].PRINTJOB.dPenWidth, eax

  ;Header (2 lines) above the body
  mov eax, [xdi].PRINTJOB.dLineHeight
  add eax, eax
  add [xdi].PRINTJOB.BodyRect.top, eax
  mov eax, [xdi].PRINTJOB.BodyRect.bottom
  .if SDWORD ptr eax <= [xdi].PRINTJOB.BodyRect.top
    mov eax, [xdi].PRINTJOB.BodyRect.top
    inc eax
    mov [xdi].PRINTJOB.BodyRect.bottom, eax
  .endif

  ;Content pages (polymorphic)
  mov [xdi].PRINTJOB.dPageCount, 1
  OCall xsi::DbgMdiChild.PrnLayout, xdi, dSelOnly
  .if [xdi].PRINTJOB.dPageCount == 0
    mov [xdi].PRINTJOB.dPageCount, 1                    ;Empty content has 1 page
  .endif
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
  .if [xbx].PRINTJOB.dOwnImage != FALSE && [xbx].PRINTJOB.pImage != NULL
    MemFree [xbx].PRINTJOB.pImage
  .endif
  m2z [xbx].PRINTJOB.pImage
  m2z [xbx].PRINTJOB.dOwnImage
  ret
PrnJobDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnJobDrawPage
; Purpose:    Draw a page: header and the content of the MDI child (DbgMdiChild.PrnDrawPage).
;             The DC must map the physical page coordinates (printer px).
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: DC.
;             Arg3: Page index (0-based).
; Return:     Nothing.

PrnJobDrawPage proc uses xbx xdi xsi pJob:POINTER, hDC:HDC, dPage:DWORD
  local dPosY:DWORD, hPen:HPEN, hPrvPen:HPEN, hPrvFont:HFONT, cBuffer[64]:CHR
  local cTitle[MAX_PATH]:CHR, pName:PSTRING, dLength:DWORD, dPageNum:DWORD, dPages:DWORD

  mov xdi, pJob
  mov xsi, [xdi].PRINTJOB.pChild
  invoke SaveDC, hDC
  invoke SetBkMode, hDC, TRANSPARENT
  invoke SetTextColor, hDC, $RGB(0,0,0)

  ;Header: window name (left), page / pages (right), separator line
  mov hPrvFont, $invoke(SelectObject, hDC, [xdi].PRINTJOB.hFontBold)
  mov pName, $invoke(PrnGetTitle, xsi, addr cTitle, lengthof cTitle)
  invoke SetTextAlign, hDC, TA_LEFT or TA_TOP
  invoke StrLength, pName
  mov dLength, eax
  invoke TextOut, hDC, [xdi].PRINTJOB.BodyRect.left, [xdi].PRINTJOB.dHeaderY, pName, dLength
  mov eax, dPage
  inc eax
  mov dPageNum, eax
  lea xbx, cBuffer
  .if [xdi].PRINTJOB.dSelection != FALSE
    invoke PrnLoadText, PRN_STR_SELECTION, xbx, 32      ;"Selection"
    invoke StrLength, xbx
    lea xbx, [xbx + sizeof(CHR)*xax]
    mov CHR ptr [xbx], " "
    mov CHR ptr [xbx + sizeof(CHR)], " "
    add xbx, 2*sizeof(CHR)
  .endif
  m2m dPages, [xdi].PRINTJOB.dPageCount, eax
  WriteF xbx, "各D / 各D", dPageNum, dPages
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

  ;Body (polymorphic)
  invoke SelectObject, hDC, [xdi].PRINTJOB.hFont
  invoke SetTextAlign, hDC, TA_LEFT or TA_TOP
  invoke IntersectClipRect, hDC, [xdi].PRINTJOB.BodyRect.left, [xdi].PRINTJOB.BodyRect.top, \
                            [xdi].PRINTJOB.BodyRect.right, [xdi].PRINTJOB.BodyRect.bottom
  OCall xsi::DbgMdiChild.PrnDrawPage, xdi, hDC, dPage

  invoke SelectObject, hDC, hPrvFont
  invoke RestoreDC, hDC, -1
  ret
PrnJobDrawPage endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnDrawImage
; Purpose:    Draw PRINTJOB.pImage (BITMAPINFO followed by the pixels) into the body, keeping the
;             aspect ratio. Small images are not enlarged beyond 96 dpi => printer resolution.
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: DC.
; Return:     Nothing.

PrnDrawImage proc uses xbx xdi xsi pJob:POINTER, hDC:HDC
  local dSrcX:DWORD, dSrcY:DWORD, dAvailX:DWORD, dAvailY:DWORD, dDstX:DWORD, dDstY:DWORD
  local dPosX:DWORD, dMaxX:DWORD, dMaxY:DWORD

  mov xdi, pJob
  mov xbx, [xdi].PRINTJOB.pImage
  .if xbx == NULL
    ret
  .endif
  mov eax, [xbx].BITMAPINFO.bmiHeader.biWidth
  .if SDWORD ptr eax < 0
    neg eax
  .endif
  mov dSrcX, eax
  mov eax, [xbx].BITMAPINFO.bmiHeader.biHeight
  .if SDWORD ptr eax < 0
    neg eax                                             ;Top-down DIB
  .endif
  mov dSrcY, eax
  .if dSrcX == 0 || dSrcY == 0
    ret
  .endif

  ;Fit into the body
  mov eax, [xdi].PRINTJOB.BodyRect.right
  sub eax, [xdi].PRINTJOB.BodyRect.left
  mov dAvailX, eax
  mov eax, [xdi].PRINTJOB.BodyRect.bottom
  sub eax, [xdi].PRINTJOB.BodyRect.top
  mov dAvailY, eax
  .if SDWORD ptr dAvailX <= 0 || SDWORD ptr dAvailY <= 0
    ret
  .endif
  m2m dDstX, dAvailX, eax
  invoke MulDiv, dAvailX, dSrcY, dSrcX
  mov dDstY, eax
  .if eax > dAvailY
    m2m dDstY, dAvailY, eax
    invoke MulDiv, dAvailY, dSrcX, dSrcY
    mov dDstX, eax
  .endif
  ;Natural size limit
  invoke MulDiv, dSrcX, [xdi].PRINTJOB.LogPix.x, 96
  mov dMaxX, eax
  invoke MulDiv, dSrcY, [xdi].PRINTJOB.LogPix.y, 96
  mov dMaxY, eax
  mov eax, dMaxX
  .if eax < dDstX
    m2m dDstX, dMaxX, eax
    m2m dDstY, dMaxY, eax
  .endif
  ;Centered horizontally, top aligned
  mov eax, dAvailX
  sub eax, dDstX
  shr eax, 1
  add eax, [xdi].PRINTJOB.BodyRect.left
  mov dPosX, eax

  ;Pixels follow the color table
  lea xsi, [xbx + sizeof(BITMAPINFO) - sizeof(RGBQUAD)]
  .if [xbx].BITMAPINFO.bmiHeader.biBitCount == 1
    add xsi, 2*4
  .elseif [xbx].BITMAPINFO.bmiHeader.biBitCount == 4
    add xsi, 16*4
  .elseif [xbx].BITMAPINFO.bmiHeader.biBitCount == 8
    add xsi, 256*4
  .endif

  invoke SetStretchBltMode, hDC, HALFTONE
  invoke SetBrushOrgEx, hDC, 0, 0, NULL
  invoke StretchDIBits, hDC, dPosX, [xdi].PRINTJOB.BodyRect.top, dDstX, dDstY, \
                        0, 0, dSrcX, dSrcY, xsi, xbx, DIB_RGB_COLORS, SRCCOPY
  ret
PrnDrawImage endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnCaptureWindow
; Purpose:    Capture the client area of a window into a 32 bpp DIB memory block (BITMAPINFOHEADER
;             followed by the pixels). Free it with MemFree.
; Arguments:  Arg1: Window handle.
; Return:     xax -> Memory block or NULL.

PrnCaptureWindow proc uses xbx xdi xsi hWnd:HWND
  local Rct:RECT, hWndDC:HDC, hMemDC:HDC, hDib:HBITMAP, hPrvBmp:HBITMAP, pBits:POINTER
  local BmiHdr:BITMAPINFOHEADER, dSize:DWORD, pMem:POINTER

  mov pMem, NULL
  invoke GetClientRect, hWnd, addr Rct
  .if Rct.right == 0 || Rct.bottom == 0
    xor eax, eax
    ret
  .endif
  invoke MemZero, addr BmiHdr, sizeof(BITMAPINFOHEADER)
  mov BmiHdr.biSize, sizeof(BITMAPINFOHEADER)
  m2m BmiHdr.biWidth, Rct.right, eax
  m2m BmiHdr.biHeight, Rct.bottom, eax                  ;Bottom-up
  mov BmiHdr.biPlanes, 1
  mov BmiHdr.biBitCount, 32
  mov BmiHdr.biCompression, BI_RGB
  mov eax, Rct.right
  shl eax, 2
  mul Rct.bottom
  mov dSize, eax
  mov BmiHdr.biSizeImage, eax

  mov hWndDC, $invoke(GetDC, hWnd)
  mov hMemDC, $invoke(CreateCompatibleDC, hWndDC)
  mov pBits, NULL
  mov hDib, $invoke(CreateDIBSection, hWndDC, addr BmiHdr, DIB_RGB_COLORS, addr pBits, NULL, 0)
  .if hDib != 0 && pBits != NULL
    mov hPrvBmp, $invoke(SelectObject, hMemDC, hDib)
    invoke PrintWindow, hWnd, hMemDC, 3          ;PW_CLIENTONLY or PW_RENDERFULLCONTENT
    .if eax == FALSE
      invoke BitBlt, hMemDC, 0, 0, Rct.right, Rct.bottom, hWndDC, 0, 0, SRCCOPY
    .endif
    invoke GdiFlush
    mov eax, dSize
    add eax, sizeof(BITMAPINFOHEADER)
    mov pMem, $MemAlloc(eax)
    .if xax != NULL
      invoke MemClone, pMem, addr BmiHdr, sizeof(BITMAPINFOHEADER)
      mov xax, pMem
      add xax, sizeof(BITMAPINFOHEADER)
      invoke MemClone, xax, pBits, dSize
    .endif
    invoke SelectObject, hMemDC, hPrvBmp
    invoke DeleteObject, hDib
  .endif
  invoke DeleteDC, hMemDC
  invoke ReleaseDC, hWnd, hWndDC
  mov xax, pMem
  ret
PrnCaptureWindow endp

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

PrnCreateIC proc uses xbx xsi pApp:POINTER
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
; Procedure:  PrnPrint
; Purpose:    Print the content of an MDI child (all, a page range or the selection) on the printer
;             chosen in the print dialog.
; Arguments:  Arg1: -> DbgMdiChild.
; Return:     Nothing.

PrnPrint proc uses xbx xdi xsi pChild:POINTER
  local PrtDlg:PRINTDLG, DocInfo:DOCINFO, Job:PRINTJOB, dPage:DWORD, dLastPage:DWORD
  local dSelOnly:DWORD, dOffsetX:DWORD, dOffsetY:DWORD, cTitle[MAX_PATH]:CHR, pName:PSTRING

  mov xsi, pChild
  mov xax, [xsi].$Obj(DbgMdiChild).pOwner
  mov xbx, [xax].$Obj(DbgMdiClient).pOwner              ;xbx -> Application

  invoke MemZero, addr PrtDlg, sizeof(PRINTDLG)
  mov PrtDlg.lStructSize, sizeof(PRINTDLG)
  m2m PrtDlg.hwndOwner, [xbx].$Obj(Application).hWnd, xax
  m2m PrtDlg.hDevMode, [xbx].$Obj(Application).hDevMode, xax
  m2m PrtDlg.hDevNames, [xbx].$Obj(Application).hDevNames, xax
  mov PrtDlg.Flags, PD_RETURNDC or PD_USEDEVMODECOPIESANDCOLLATE
  OCall xsi::DbgMdiChild.PrnHasSelection
  .if eax == FALSE
    BitSet PrtDlg.Flags, PD_NOSELECTION
  .else
    BitSet PrtDlg.Flags, PD_SELECTION                   ;Preselect "Selection"
  .endif
  mov PrtDlg.nFromPage, 1
  mov PrtDlg.nToPage, 1
  mov PrtDlg.nMinPage, 1
  mov PrtDlg.nMaxPage, 0FFFFh
  mov PrtDlg.nCopies, 1
  m2m PrtDlg.hInstance, hInstance, xax

  invoke PrintDlg, addr PrtDlg
  .if eax != FALSE
    m2m [xbx].$Obj(Application).hDevMode, PrtDlg.hDevMode, xax
    m2m [xbx].$Obj(Application).hDevNames, PrtDlg.hDevNames, xax
    .if PrtDlg.hDC != 0
      xor eax, eax
      .ifBitSet PrtDlg.Flags, PD_SELECTION
        mov eax, TRUE
      .endif
      mov dSelOnly, eax
      invoke PrnJobInit, addr Job, xsi, PrtDlg.hDC, dSelOnly
      .if eax != FALSE
        ;Pages
        mov dPage, 0
        mov eax, Job.dPageCount
        dec eax
        mov dLastPage, eax
        .ifBitSet PrtDlg.Flags, PD_PAGENUMS
          movzx eax, PrtDlg.nFromPage
          .if eax != 0
            dec eax
          .endif
          mov dPage, eax
          movzx eax, PrtDlg.nToPage
          .if eax != 0
            dec eax
          .endif
          .if eax < dLastPage
            mov dLastPage, eax
          .endif
        .endif

        mov pName, $invoke(PrnGetTitle, xsi, addr cTitle, lengthof cTitle)
        invoke MemZero, addr DocInfo, sizeof(DOCINFO)
        mov DocInfo.cbSize, sizeof(DOCINFO)
        mov xax, pName
        .if CHR ptr [xax] == 0
          mov xax, offset szDebugCenter
        .endif
        mov DocInfo.lpszDocName, xax
        m2m dOffsetX, Job.PageOffset.x, eax
        neg dOffsetX
        m2m dOffsetY, Job.PageOffset.y, eax
        neg dOffsetY
        invoke StartDoc, PrtDlg.hDC, addr DocInfo
        .if SDWORD ptr eax > 0
          .while TRUE
            mov eax, dPage
            .break .if eax > dLastPage
            invoke StartPage, PrtDlg.hDC
            .break .if SDWORD ptr eax <= 0
            ;Physical page coordinates: the device origin is the printable area
            invoke SetMapMode, PrtDlg.hDC, MM_TEXT
            invoke SetViewportOrgEx, PrtDlg.hDC, dOffsetX, dOffsetY, NULL
            invoke PrnJobDrawPage, addr Job, PrtDlg.hDC, dPage
            invoke EndPage, PrtDlg.hDC
            .break .if SDWORD ptr eax <= 0
            inc dPage
          .endw
          invoke EndDoc, PrtDlg.hDC
        .endif
      .endif
      invoke PrnJobDone, addr Job
      invoke DeleteDC, PrtDlg.hDC
    .endif
  .endif
  ret
PrnPrint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewUpdate
; Purpose:    Update the window title and the button states of the preview.
; Arguments:  Arg1: -> PREVIEWINFO.
; Return:     Nothing.

PrnPreviewUpdate proc uses xbx xdi pInfo:PPREVIEWINFO
  local cTitle[MAX_PATH + 64]:CHR, cName[MAX_PATH]:CHR, dPageNum:DWORD, pName:PSTRING
  local dState:DWORD, dPages:DWORD

  mov xbx, pInfo
  mov pName, $invoke(PrnGetTitle, [xbx].PREVIEWINFO.Job.pChild, addr cName, lengthof cName)
  lea xdi, cTitle
  invoke PrnLoadText, PRN_STR_PREVIEW, xdi, 64
  invoke StrLength, xdi
  lea xdi, [xdi + sizeof(CHR)*xax]
  mov eax, [xbx].PREVIEWINFO.dPage
  inc eax
  mov dPageNum, eax
  m2m dPages, [xbx].PREVIEWINFO.Job.dPageCount, eax
  WriteF xdi, " - 吁U - 各D / 各D", pName, dPageNum, dPages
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
; Procedure:  PrnPreviewPaint
; Purpose:    Draw the preview (double buffered): gray background, page with shadow, content.
; Arguments:  Arg1: -> PREVIEWINFO.
;             Arg2: Window DC.
; Return:     Nothing.

PrnPreviewPaint proc uses xbx xdi xsi pInfo:PPREVIEWINFO, hDC:HDC
  local ClientRect:RECT, PageRect:RECT, ShadowRect:RECT, hMemDC:HDC, hBmp:HBITMAP, hPrvBmp:HBITMAP
  local dAvailX:DWORD, dAvailY:DWORD, dPageX:DWORD, dPageY:DWORD, dWidth:DWORD, dHeight:DWORD
  local dBorder:DWORD, dBarHeight:DWORD, dShadow:DWORD

  mov xbx, pInfo
  mov dBorder, $32($invoke(DpiScale, PRV_BORDER, [xbx].PREVIEWINFO.dDpi))
  mov dBarHeight, $32($invoke(DpiScale, PRV_TOOLBAR_HEIGHT, [xbx].PREVIEWINFO.dDpi))
  invoke NdtTop, [xbx].PREVIEWINFO.hWnd                 ;Neo caption
  add dBarHeight, eax
  mov dShadow, $32($invoke(DpiScale, 4, [xbx].PREVIEWINFO.dDpi))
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
  OCall $ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_TRACK
  invoke SetDCBrushColor, hMemDC, eax
  invoke GetStockObject, DC_BRUSH
  invoke FillRect, hMemDC, addr ClientRect, xax

  ;Bar with the buttons
  mov eax, ClientRect.bottom
  mov ShadowRect.bottom, eax
  m2m ClientRect.bottom, dBarHeight, ecx
  OCall $ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_WINDOW
  invoke SetDCBrushColor, hMemDC, eax
  invoke GetStockObject, DC_BRUSH
  invoke FillRect, hMemDC, addr ClientRect, xax
  m2m ClientRect.bottom, ShadowRect.bottom, eax

  ;Page size on the screen (aspect ratio of the paper)
  mov eax, dWidth
  sub eax, dBorder
  sub eax, dBorder
  mov dAvailX, eax
  mov eax, dHeight
  sub eax, dBorder
  sub eax, dBorder
  sub eax, dBarHeight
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
    ;Centered below the button bar
    mov eax, dWidth
    sub eax, dPageX
    shr eax, 1
    mov PageRect.left, eax
    add eax, dPageX
    mov PageRect.right, eax
    mov eax, dAvailY
    sub eax, dPageY
    shr eax, 1
    add eax, dBarHeight
    add eax, dBorder
    mov PageRect.top, eax
    add eax, dPageY
    mov PageRect.bottom, eax

    ;Shadow and paper
    s2s ShadowRect, PageRect, xax, xcx
    invoke OffsetRect, addr ShadowRect, dShadow, dShadow
    OCall $ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_BORDER
    invoke SetDCBrushColor, hMemDC, eax
    invoke GetStockObject, DC_BRUSH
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

  invoke NdtTop, [xbx].PREVIEWINFO.hWnd                 ;The caption is already painted
  mov dAvailY, eax
  sub dHeight, eax
  .if SDWORD ptr dHeight > 0
    invoke BitBlt, hDC, 0, dAvailY, dWidth, dHeight, hMemDC, 0, dAvailY, SRCCOPY
  .endif
  invoke SelectObject, hMemDC, hPrvBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hMemDC
  ret
PrnPreviewPaint endp

; --------------------------------------------------------------------------------------------------
; Object:     PrnFrame
; Purpose:    Caption and frame of the print preview, painted by NeoWindow. NdtFrameProc passes the
;             messages and destroys the object (DebugCenter_NeoDialog.inc).

PrnFrameID          equ   0

Object PrnFrame, PrnFrameID, NdtFrame
  RedefineMethod    Paint,          PRECT
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Method:     PrnFrame.Paint
; Purpose:    Paint the preview below the caption.
; Arguments:  Arg1: -> RECT below the caption.
; Return:     Nothing.

Method PrnFrame.Paint, uses xsi, pRect:PRECT
  ANNOTATION use:pRect

  SetObject xsi
  invoke GetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA
  .if xax != NULL
    invoke PrnPreviewPaint, xax, [xsi].Canvas.hDC
    invoke GdiFlush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnFrameAttach
; Purpose:    Give the preview the caption of a NeoWindow.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

PrnFrameAttach proc uses xsi hWnd:HWND
  mov xsi, $New(PrnFrame)
  .if xsi != NULL
    OCall xsi::PrnFrame.Init, NULL, hWnd
    invoke DpiGetForWindow, hWnd
    mov [xsi].$Obj(PrnFrame).dDpi, eax
    BitSet [xsi].$Obj(PrnFrame).dWndState, NWS_FRAME
    OCall xsi::PrnFrame.SetTheme, NULL
    OCall $ObjTmpl(NeoTheme)::NeoTheme.ApplyFrame, hWnd
    invoke SetWindowSubclass, hWnd, offset NdtFrameProc, NDT_SUBCLASS_ID, xsi
    OCall xsi::PrnFrame.SetCaptionBar, 0                ;Calculates dCaptionHeight
    invoke SetWindowPos, hWnd, NULL, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                         SWP_NOACTIVATE or SWP_FRAMECHANGED
  .endif
  ret
PrnFrameAttach endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewLayout
; Purpose:    Set the font and the position of the preview buttons for a DPI.
; Arguments:  Arg1: -> PREVIEWINFO.
;             Arg2: DPI.
; Return:     Nothing.

PrnPreviewLayout proc uses xbx xdi pInfo:PPREVIEWINFO, dDpi:DWORD
  local LogFnt:LOGFONT, hPrevFont:HFONT, dPosX:DWORD, dPosY:DWORD, dWidth:DWORD, dHeight:DWORD

  mov xbx, pInfo
  m2m [xbx].PREVIEWINFO.dDpi, dDpi, eax
  m2m hPrevFont, [xbx].PREVIEWINFO.hFont, xax
  invoke DpiGetMessageFont, addr LogFnt, dDpi
  mov [xbx].PREVIEWINFO.hFont, $invoke(CreateFontIndirect, addr LogFnt)
  mov dPosY, $32($invoke(DpiScale, 6, dDpi))
  invoke NdtTop, [xbx].PREVIEWINFO.hWnd                 ;Neo caption
  add dPosY, eax
  mov dWidth, $32($invoke(DpiScale, 96, dDpi))
  mov dHeight, $32($invoke(DpiScale, 26, dDpi))
  xor edi, edi
  .while edi < 4
    imul eax, edi, 104
    add eax, 8
    mov dPosX, $32($invoke(DpiScale, eax, dDpi))
    invoke MoveWindow, [xbx + sizeof(HWND)*xdi].PREVIEWINFO.hBtnPrint, dPosX, dPosY, dWidth, dHeight, TRUE
    invoke SendMessage, [xbx + sizeof(HWND)*xdi].PREVIEWINFO.hBtnPrint, WM_SETFONT, [xbx].PREVIEWINFO.hFont, TRUE
    inc edi
  .endw
  .if hPrevFont != 0
    invoke DeleteObject, hPrevFont
  .endif
  ret
PrnPreviewLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrnPreviewProc
; Purpose:    Window procedure of the print preview.
; Arguments:  Window procedure arguments.
; Return:     Message dependent.

PrnPreviewProc proc uses xbx xdi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, cText[64]:CHR, dStrID:DWORD, hCtlID:HMENU, Rct:RECT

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
    xor edi, edi
    .while edi < 4
      mov eax, edi
      add eax, PRN_STR_PRINT
      mov dStrID, eax
      invoke PrnLoadText, dStrID, addr cText, lengthof cText
      mov eax, edi
      add eax, PRV_ID_PRINT
      mov hCtlID, xax
      invoke CreateWindowEx, 0, offset szNeoButtonClass, addr cText, \
                             WS_CHILD or WS_VISIBLE or WS_TABSTOP or BS_PUSHBUTTON, \
                             0, 0, 0, 0, hWnd, hCtlID, hInstance, NULL
      mov [xbx + sizeof(HWND)*xdi].PREVIEWINFO.hBtnPrint, xax
      inc edi
    .endw
    invoke PrnFrameAttach, hWnd                         ;Neo caption
    invoke DpiGetForWindow, hWnd
    invoke PrnPreviewLayout, xbx, eax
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

  .elseif eax == WM_DPICHANGED
    mov xax, wParam
    movzx eax, ax
    invoke PrnPreviewLayout, xbx, eax
    mov xax, lParam                                     ;-> Suggested RECT
    s2s Rct, RECT ptr [xax], xcx, xdx, xmm0, xmm1
    mov eax, Rct.left
    sub Rct.right, eax                                  ;Width
    mov eax, Rct.top
    sub Rct.bottom, eax                                 ;Height
    invoke SetWindowPos, hWnd, NULL, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                         SWP_NOZORDER or SWP_NOACTIVATE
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
    .if [xbx].PREVIEWINFO.hFont != 0
      invoke DeleteObject, [xbx].PREVIEWINFO.hFont
      mov [xbx].PREVIEWINFO.hFont, 0
    .endif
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
; Purpose:    Show the print preview of an MDI child (modal). "Print" in the preview opens the
;             print dialog afterwards.
; Arguments:  Arg1: -> DbgMdiChild.
; Return:     Nothing.

PrnPreview proc uses xbx xdi xsi pChild:POINTER
  local Info:PREVIEWINFO, hIC:HDC, WC:WNDCLASSEX, Msg:MSG, WndRect:RECT
  local dWidth:DWORD, dHeight:DWORD

  mov xsi, pChild
  mov xax, [xsi].$Obj(DbgMdiChild).pOwner
  mov xbx, [xax].$Obj(DbgMdiClient).pOwner              ;xbx -> Application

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
    mov WC.style, CS_HREDRAW or CS_VREDRAW
    mov xax, offset PrnPreviewProc
    mov WC.lpfnWndProc, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, NULL, IDC_ARROW)
    mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
    mov WC.hbrBackground, NULL
    mov xax, offset szPrvClass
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
  invoke CreateWindowEx, 0, offset szPrvClass, NULL, WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN or WS_VISIBLE, \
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
    OCall xsi::DbgMdiChild.Print
  .endif
  ret
PrnPreview endp
