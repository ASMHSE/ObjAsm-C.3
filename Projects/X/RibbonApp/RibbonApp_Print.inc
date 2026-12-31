; ==================================================================================================
; Title:      RibbonApp_Print.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application: printing and page setup.
; Notes:      - The printer and its settings are kept in hDevMode and hDevNames. They are shared by
;               the page setup dialog, the print dialog and the quick print command.
;             - The margins are measured from the edges of the paper in 1/100 mm.
; ==================================================================================================


MARGIN_MAX                    equ   50000               ;Limit for values of the registry
TWIPS_PER_INCH                equ   1440
HIMETRIC_PER_INCH             equ   2540

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintLoad
; Purpose:    Read the margins from the registry.
; Arguments:  None.
; Return:     Nothing.

Method Application.PrintLoad, uses xsi
  local Rct:RECT, dSize:DWORD

  SetObject xsi
  mov dSize, sizeof(Rct)
  invoke RegGetValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegMargins, RRF_RT_REG_BINARY, \
                      NULL, addr Rct, addr dSize
  .if eax == ERROR_SUCCESS && dSize == sizeof(Rct)
    .if Rct.left <= MARGIN_MAX && Rct.top <= MARGIN_MAX && Rct.right <= MARGIN_MAX && \
        Rct.bottom <= MARGIN_MAX
      invoke MemClone, addr [xsi].Margins, addr Rct, sizeof(RECT)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintFree
; Purpose:    Release the printer settings.
; Arguments:  None.
; Return:     Nothing.

Method Application.PrintFree, uses xsi
  SetObject xsi
  .if [xsi].hDevMode != 0
    invoke GlobalFree, [xsi].hDevMode
    m2z [xsi].hDevMode
  .endif
  .if [xsi].hDevNames != 0
    invoke GlobalFree, [xsi].hDevNames
    m2z [xsi].hDevNames
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintError
; Purpose:    Report the problem of a common dialog. Nothing happens if it was only canceled.
; Arguments:  None.
; Return:     Nothing.

Method Application.PrintError, uses xsi
  SetObject xsi
  invoke CommDlgExtendedError
  .if eax != 0
    OCall xsi.PrintFree                                 ;The printer may have been removed
    invoke MessageBox, [xsi].hWnd, $OfsCStr("There is no printer available."), \
                       offset szAppTitle, MB_OK or MB_ICONERROR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintPageSetup
; Purpose:    Show the page setup dialog.
; Arguments:  None.
; Return:     Nothing.

Method Application.PrintPageSetup, uses xbx xsi
  local PSD:PAGESETUPDLG

  SetObject xsi
  invoke MemZero, addr PSD, sizeof(PSD)
  mov PSD.lStructSize, sizeof(PSD)
  m2m PSD.hwndOwner, [xsi].hWnd, xax
  m2m PSD.hDevMode, [xsi].hDevMode, xax
  m2m PSD.hDevNames, [xsi].hDevNames, xax
  mov PSD.Flags, PSD_MARGINS or PSD_INHUNDREDTHSOFMILLIMETERS
  invoke MemClone, addr PSD.rtMargin, addr [xsi].Margins, sizeof(RECT)
  invoke PageSetupDlg, addr PSD
  mov ebx, eax
  m2m [xsi].hDevMode, PSD.hDevMode, xax                 ;The dialog may have replaced them
  m2m [xsi].hDevNames, PSD.hDevNames, xax
  .if ebx != FALSE
    invoke MemClone, addr [xsi].Margins, addr PSD.rtMargin, sizeof(RECT)
    invoke RegSetKeyValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegMargins, REG_BINARY, \
                           addr [xsi].Margins, sizeof(RECT)
  .else
    OCall xsi.PrintError
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintDocument
; Purpose:    Print the document.
; Arguments:  Arg1: TRUE = show the print dialog, FALSE = print everything at once.
; Return:     Nothing.

Method Application.PrintDocument, uses xbx xdi xsi, fDialog:DWORD
  local PD:PRINTDLG, hDC:HDC, pDevNames:POINTER

  SetObject xsi
  invoke MemZero, addr PD, sizeof(PD)
  mov PD.lStructSize, sizeof(PD)
  m2m PD.hwndOwner, [xsi].hWnd, xax
  m2m PD.hDevMode, [xsi].hDevMode, xax
  m2m PD.hDevNames, [xsi].hDevNames, xax
  mov PD.nMinPage, 1
  mov PD.nMaxPage, 0FFFFh                               ;The number of pages is not known yet
  mov PD.nFromPage, 1
  mov PD.nToPage, 1
  mov PD.nCopies, 1

  .if fDialog != FALSE
    mov PD.Flags, PD_USEDEVMODECOPIESANDCOLLATE or PD_HIDEPRINTTOFILE
    OCall xsi.TextIsSelected
    .if eax == 0
      or PD.Flags, PD_NOSELECTION
    .endif
    invoke PrintDlg, addr PD
  .elseif PD.hDevNames == 0                             ;Get the default printer
    mov PD.Flags, PD_RETURNDEFAULT
    invoke PrintDlg, addr PD
    and PD.Flags, not (PD_SELECTION or PD_PAGENUMS)
  .else
    mov eax, TRUE
  .endif
  mov ebx, eax
  m2m [xsi].hDevMode, PD.hDevMode, xax
  m2m [xsi].hDevNames, PD.hDevNames, xax

  .if ebx == FALSE
    OCall xsi.PrintError
  .else
    ;The names are stored as offsets in characters
    mov pDevNames, $invoke(GlobalLock, [xsi].hDevNames)
    mov xdi, xax
    movzx ebx, [xdi].DEVNAMES.wDeviceOffset
    lea xbx, [xdi + sizeof(CHR)*xbx]
    movzx ecx, [xdi].DEVNAMES.wDriverOffset
    lea xdi, [xdi + sizeof(CHR)*xcx]
    invoke GlobalLock, [xsi].hDevMode
    invoke CreateDC, xdi, xbx, NULL, xax
    mov hDC, xax
    invoke GlobalUnlock, [xsi].hDevMode
    invoke GlobalUnlock, [xsi].hDevNames

    xor ebx, ebx
    .if hDC != 0
      mov ebx, 1                                        ;First page
      mov edi, -1                                       ;Last page
      .if PD.Flags & PD_PAGENUMS
        movzx ebx, PD.nFromPage
        movzx edi, PD.nToPage
      .endif
      mov eax, PD.Flags
      and eax, PD_SELECTION
      OCall xsi.PrintPages, hDC, eax, ebx, edi
      mov ebx, eax
      invoke DeleteDC, hDC
    .endif
    .if ebx == FALSE
      invoke MessageBox, [xsi].hWnd, $OfsCStr("The document could not be printed."), \
                         offset szAppTitle, MB_OK or MB_ICONERROR
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintPages
; Purpose:    Send pages of the document to the printer.
; Arguments:  Arg1: Printer DC.
;             Arg2: Zero = whole text, otherwise only the selection.
;             Arg3: First page to print, 1-based.
;             Arg4: Last page to print.
; Return:     eax = TRUE if succeeded or canceled by the user, otherwise FALSE.

Method Application.PrintPages, uses xbx xdi xsi, hDC:HDC, fSelection:DWORD, dFirst:DWORD, dLast:DWORD
  local Fmt:FORMATRANGE, Area:RECT, Limit:RECT, Doc:DOCINFO, Range:CHARRANGE, TextLen:GETTEXTLENGTHEX
  local dDpiX:DWORD, dDpiY:DWORD, dPage:DWORD, fRender:DWORD, hCursor:HANDLE
  local fDone:DWORD

  SetObject xsi
  m2z fDone

  ;All positions in twips, measured from the edges of the paper
  invoke MemZero, addr Fmt, sizeof(Fmt)
  m2m Fmt.hdc, hDC, xax
  m2m Fmt.hdcTarget, hDC, xax
  mov dDpiX, $32($invoke(GetDeviceCaps, hDC, LOGPIXELSX))
  mov dDpiY, $32($invoke(GetDeviceCaps, hDC, LOGPIXELSY))
  mov ebx, $32($invoke(GetDeviceCaps, hDC, PHYSICALWIDTH))
  mov edi, $32($invoke(GetDeviceCaps, hDC, HORZRES))
  mov Limit.left, $32($invoke(GetDeviceCaps, hDC, PHYSICALOFFSETX))
  add edi, eax
  mov Fmt.rcPage.right, $32($invoke(MulDiv, ebx, TWIPS_PER_INCH, dDpiX))
  mov Limit.right, $32($invoke(MulDiv, edi, TWIPS_PER_INCH, dDpiX))
  mov Limit.left, $32($invoke(MulDiv, Limit.left, TWIPS_PER_INCH, dDpiX))
  mov ebx, $32($invoke(GetDeviceCaps, hDC, PHYSICALHEIGHT))
  mov edi, $32($invoke(GetDeviceCaps, hDC, VERTRES))
  mov Limit.top, $32($invoke(GetDeviceCaps, hDC, PHYSICALOFFSETY))
  add edi, eax
  mov Fmt.rcPage.bottom, $32($invoke(MulDiv, ebx, TWIPS_PER_INCH, dDpiY))
  mov Limit.bottom, $32($invoke(MulDiv, edi, TWIPS_PER_INCH, dDpiY))
  mov Limit.top, $32($invoke(MulDiv, Limit.top, TWIPS_PER_INCH, dDpiY))

  mov Area.left, $32($invoke(MulDiv, [xsi].Margins.left, TWIPS_PER_INCH, HIMETRIC_PER_INCH))
  mov Area.top, $32($invoke(MulDiv, [xsi].Margins.top, TWIPS_PER_INCH, HIMETRIC_PER_INCH))
  invoke MulDiv, [xsi].Margins.right, TWIPS_PER_INCH, HIMETRIC_PER_INCH
  mov ecx, Fmt.rcPage.right
  sub ecx, eax
  mov Area.right, ecx
  invoke MulDiv, [xsi].Margins.bottom, TWIPS_PER_INCH, HIMETRIC_PER_INCH
  mov ecx, Fmt.rcPage.bottom
  sub ecx, eax
  mov Area.bottom, ecx
  invoke IntersectRect, addr Area, addr Area, addr Limit ;Stay inside of the printable area
  .if eax != FALSE                                      ;Otherwise the margins are too big
    .if fSelection != 0
      invoke SendMessage, [xsi].hText, EM_EXGETSEL, 0, addr Range
    .else
      m2z Range.cpMin
      mov TextLen.flags, GTL_NUMCHARS or GTL_PRECISE
      mov TextLen.codepage, 1200                        ;Unicode
      mov Range.cpMax, $32($invoke(SendMessage, [xsi].hText, EM_GETTEXTLENGTHEX, addr TextLen, 0))
    .endif

    invoke MemZero, addr Doc, sizeof(Doc)
    mov Doc.cbSize, sizeof(Doc)
    lea xbx, [xsi].cFileName
    .if CHR ptr [xbx] == 0
      c2m Doc.lpszDocName, $OfsCStr("Untitled"), xax
    .else
      mov Doc.lpszDocName, $invoke(PathFindFileName, xbx)
    .endif
    invoke StartDoc, hDC, addr Doc
    .if SDWORD ptr eax <= 0
      invoke GetLastError
      .if eax == ERROR_CANCELLED                        ;E.g. no file name for a PDF printer
        mov fDone, TRUE
      .endif
    .else
      mov hCursor, $invoke(SetCursor, $invoke(LoadCursor, 0, IDC_WAIT))
      mov fDone, TRUE
      mov dPage, 1
      mov ebx, Range.cpMin                              ;ebx = Position in the text
      .repeat
        xor edi, edi
        mov eax, dPage
        .if eax >= dFirst                               ;Pages before are only measured
          invoke StartPage, hDC
          mov edi, 1
          .if SDWORD ptr eax <= 0
            m2z fDone
          .endif
        .endif
        .break .if fDone == FALSE
        mov Fmt.chrg.cpMin, ebx
        m2m Fmt.chrg.cpMax, Range.cpMax, eax
        invoke MemClone, addr Fmt.rc, addr Area, sizeof(RECT)  ;The control changes it
        mov fRender, edi
        invoke SendMessage, [xsi].hText, EM_FORMATRANGE, fRender, addr Fmt
        mov edi, eax                                    ;Begin of the next page
        .if fRender != FALSE
          invoke EndPage, hDC
          .if SDWORD ptr eax <= 0
            m2z fDone
            .break
          .endif
        .endif
        .break .if SDWORD ptr edi <= ebx                ;Never stay on the same position
        mov ebx, edi
        inc dPage
        mov eax, dPage
        .break .if eax > dLast
      .until SDWORD ptr ebx >= Range.cpMax
      invoke SendMessage, [xsi].hText, EM_FORMATRANGE, FALSE, NULL  ;Free the cached information
      .if fDone != FALSE
        invoke EndDoc, hDC
      .else
        invoke AbortDoc, hDC
      .endif
      invoke SetCursor, hCursor
    .endif
  .endif
  mov eax, fDone
MethodEnd
