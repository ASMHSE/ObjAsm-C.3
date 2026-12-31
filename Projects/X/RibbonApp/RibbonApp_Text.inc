; ==================================================================================================
; Title:      RibbonApp_Text.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application: text view (RichEdit control), documents and font control.
; Notes:      - Files with the extension .rtf are rich text, all others are plain text.
;             - Plain text is written as UTF-8. A file that was read with another encoding or with a
;               BOM is written with a BOM.
; ==================================================================================================


TEXT_FONT_SIZE                equ   11*20               ;Default font size in twips
TEXT_INDENT                   equ   720                 ;Paragraph indent step in twips
TEXT_LIST_INDENT              equ   360                 ;Distance between list mark and text
TEXT_FONT_MASK                equ   CFM_FACE or CFM_SIZE or CFM_COLOR or CFM_BACKCOLOR or CFM_BOLD \
                                    or CFM_ITALIC or CFM_UNDERLINE or CFM_STRIKEOUT \
                                    or CFM_SUBSCRIPT
ZOOM_STEP                     equ   25                  ;Percent
ZOOM_MIN                      equ   25
ZOOM_MAX                      equ   500
ZOOM_INVALID                  equ   0

FILE_TYPE_RTF                 equ   1                   ;1-based index in szFileFilter
FILE_TYPE_TXT                 equ   2

FONT_FLAG struct
  pKey      POINTER   ?                                 ;-> Property key
  dMask     DWORD     ?                                 ;CFM_xxx
  dEffect   DWORD     ?                                 ;CFE_xxx
FONT_FLAG ends

MEM_READER struct
  pData     POINTER   ?                                 ;-> Next byte
  dCount    DWORD     ?                                 ;Remaining bytes
MEM_READER ends

.const
align @WordSize
FontFlags FONT_FLAG {offset UI_PKEY_FontProperties_Bold,          CFM_BOLD,      CFE_BOLD}
          FONT_FLAG {offset UI_PKEY_FontProperties_Italic,        CFM_ITALIC,    CFE_ITALIC}
          FONT_FLAG {offset UI_PKEY_FontProperties_Underline,     CFM_UNDERLINE, CFE_UNDERLINE}
          FONT_FLAG {offset UI_PKEY_FontProperties_Strikethrough, CFM_STRIKEOUT, CFE_STRIKEOUT}
FONT_FLAG_COUNT equ ($ - offset FontFlags)/sizeof(FONT_FLAG)

ZoomValues  DWORD  50, 75, 100, 150, 200, 400           ;Entries of the zoom combo box
ZOOM_COUNT equ ($ - offset ZoomValues)/sizeof(DWORD)

bUtf8Bom  BYTE 0EFh, 0BBh, 0BFh

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ReadStreamProc
; Purpose:    EM_STREAMIN callback. Read from memory.
; Arguments:  Arg1: -> MEM_READER.
;             Arg2: -> Buffer.
;             Arg3: Buffer size.
;             Arg4: -> Number of bytes read.
; Return:     eax = Zero (no error).

ReadStreamProc proc uses xbx xdi xCookie:XWORD, pBuffer:POINTER, dSize:DWORD, pCount:POINTER
  mov xbx, xCookie
  mov edi, dSize
  .if edi > [xbx].MEM_READER.dCount
    mov edi, [xbx].MEM_READER.dCount
  .endif
  .if edi != 0
    invoke MemClone, pBuffer, [xbx].MEM_READER.pData, edi
    add [xbx].MEM_READER.pData, xdi
    sub [xbx].MEM_READER.dCount, edi
  .endif
  mov xax, pCount
  mov DWORD ptr [xax], edi
  xor eax, eax
  ret
ReadStreamProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteStreamProc
; Purpose:    EM_STREAMOUT callback. Write to a file.
; Arguments:  Arg1: File HANDLE.
;             Arg2: -> Data.
;             Arg3: Data size.
;             Arg4: -> Number of bytes written.
; Return:     eax = Zero or a system error code.

WriteStreamProc proc uses xbx xCookie:XWORD, pBuffer:POINTER, dSize:DWORD, pCount:POINTER
  local dWritten:DWORD

  m2z dWritten
  invoke WriteFile, xCookie, pBuffer, dSize, addr dWritten, NULL
  .if eax == FALSE
    invoke GetLastError
    mov ebx, eax
  .else
    mov ebx, ERROR_DISK_FULL
    mov eax, dWritten
    .if eax == dSize
      xor ebx, ebx
    .endif
  .endif
  mov xcx, pCount
  mov eax, dWritten
  mov DWORD ptr [xcx], eax
  mov eax, ebx
  ret
WriteStreamProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsRichTextFile
; Purpose:    Check the extension of a file name.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if the extension is .rtf, otherwise FALSE.

IsRichTextFile proc pFileName:PSTRING
  invoke PathFindExtension, pFileName
  invoke lstrcmpi, xax, $OfsCStr(".rtf")
  .if eax == 0
    inc eax
  .else
    xor eax, eax
  .endif
  ret
IsRichTextFile endp


; ==================================================================================================
;    Application implementation: control
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextCreate
; Purpose:    Create the RichEdit control.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.TextCreate, uses xsi
  SetObject xsi
  invoke LoadLibrary, $OfsCStr("Msftedit.dll")
  .if xax != 0
    invoke CreateWindowEx, 0, $OfsCStr("RICHEDIT50W"), NULL, \
                           WS_CHILD or WS_VSCROLL or WS_TABSTOP or ES_MULTILINE or ES_AUTOVSCROLL or \
                           ES_NOHIDESEL or ES_WANTRETURN, \
                           0, 0, 0, 0, [xsi].hWnd, IDC_TEXT, hInstance, NULL
    mov [xsi].hText, xax
    .if xax != 0
      invoke GetModuleHandle, $OfsCStr("Msftedit.dll")
      invoke ReplaceDelayImport, xax, $OfsCStrA("GetSysColor"), offset TextSysColor
      mov [xsi].fTextColors, eax
      invoke SetWindowSubclass, [xsi].hText, offset TextSubclassProc, 1, 0
      invoke SendMessage, [xsi].hText, EM_EXLIMITTEXT, 0, 7FFFFFFEh
      invoke SendMessage, [xsi].hText, EM_SETEVENTMASK, 0, ENM_CHANGE or ENM_SELCHANGE
      OCall xsi.TextClear
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextClear
; Purpose:    Remove the text and restore the default formatting. The document has no name.
; Arguments:  None.
; Return:     Nothing.

Method Application.TextClear, uses xsi
  local CharFmt:CHARFORMAT2W, ParaFmt:PARAFORMAT2

  SetObject xsi
  invoke SendMessage, [xsi].hText, WM_SETTEXT, 0, NULL

  invoke MemZero, addr CharFmt, sizeof(CharFmt)
  mov CharFmt.cbSize, sizeof(CharFmt)
  mov CharFmt.dwMask, TEXT_FONT_MASK
  mov CharFmt.dwEffects, CFE_AUTOCOLOR or CFE_AUTOBACKCOLOR
  mov CharFmt.yHeight, TEXT_FONT_SIZE
  invoke lstrcpyW, addr CharFmt.szFaceName, $OfsCStrW("Segoe UI")
  invoke SendMessage, [xsi].hText, EM_SETCHARFORMAT, SCF_DEFAULT, addr CharFmt
  invoke SendMessage, [xsi].hText, EM_SETCHARFORMAT, SCF_SELECTION, addr CharFmt

  invoke MemZero, addr ParaFmt, sizeof(ParaFmt)
  mov ParaFmt.cbSize, sizeof(ParaFmt)
  mov ParaFmt.dwMask, PFM_STARTINDENT or PFM_OFFSET or PFM_ALIGNMENT or PFM_NUMBERING
  mov ParaFmt.wAlignment, PFA_LEFT
  invoke SendMessage, [xsi].hText, EM_SETPARAFORMAT, 0, addr ParaFmt

  mov [xsi].cFileName, 0
  m2z [xsi].fTextBom
  m2z [xsi].fTextPreview
  OCall xsi.TextSetUnchanged
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextSetUnchanged
; Purpose:    The text is the same as in the file: no undo, no changes, new caption.
; Arguments:  None.
; Return:     Nothing.

Method Application.TextSetUnchanged, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hText, EM_EMPTYUNDOBUFFER, 0, 0
  invoke SendMessage, [xsi].hText, EM_SETMODIFY, FALSE, 0
  OCall xsi.TextShowName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextShowName
; Purpose:    Show the name of the document in the caption, with an asterisk if it was changed.
; Arguments:  None.
; Return:     Nothing.

Method Application.TextShowName, uses xbx xsi
  local cCaption[MAX_PATH + 64]:CHR

  SetObject xsi
  lea xbx, [xsi].cFileName
  .if CHR ptr [xbx] == 0
    invoke lstrcpy, addr cCaption, $OfsCStr("Untitled")
  .else
    invoke PathFindFileName, xbx
    invoke lstrcpyn, addr cCaption, xax, MAX_PATH
  .endif
  invoke SendMessage, [xsi].hText, EM_GETMODIFY, 0, 0
  .if eax != 0
    invoke lstrcat, addr cCaption, $OfsCStr("*")
  .endif
  invoke lstrcat, addr cCaption, $OfsCStr(" - ")
  invoke lstrcat, addr cCaption, offset szAppTitle
  invoke SetWindowText, [xsi].hWnd, addr cCaption
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextIsSelected
; Purpose:    Check if there is a selection.
; Arguments:  None.
; Return:     eax = Number of selected characters.

Method Application.TextIsSelected, uses xsi
  local Range:CHARRANGE

  SetObject xsi
  invoke SendMessage, [xsi].hText, EM_EXGETSEL, 0, addr Range
  mov eax, Range.cpMax
  sub eax, Range.cpMin
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextGetZoom
; Purpose:    Return the size of the shown text.
; Arguments:  None.
; Return:     eax = Percent.

Method Application.TextGetZoom, uses xsi
  local dNumerator:DWORD, dDenominator:DWORD

  SetObject xsi
  m2z dNumerator
  m2z dDenominator
  invoke SendMessage, [xsi].hText, EM_GETZOOM, addr dNumerator, addr dDenominator
  mov eax, 100
  .if dDenominator != 0                                 ;0/0 = not zoomed
    mul dNumerator
    div dDenominator
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextSetZoom
; Purpose:    Change the size of the shown text.
; Arguments:  Arg1: Percent. Is limited to the possible range.
; Return:     Nothing.

Method Application.TextSetZoom, uses xsi, sdPercent:SDWORD
  SetObject xsi
  mov eax, sdPercent
  .if SDWORD ptr eax < ZOOM_MIN
    mov eax, ZOOM_MIN
  .elseif SDWORD ptr eax > ZOOM_MAX
    mov eax, ZOOM_MAX
  .endif
  invoke SendMessage, [xsi].hText, EM_SETZOOM, xax, 100
  OCall xsi.TextShowZoom
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextShowZoom
; Purpose:    Let the ribbon show the zoom value if it was changed, e.g. with the mouse wheel.
; Arguments:  None.
; Return:     Nothing.

Method Application.TextShowZoom, uses xsi
  SetObject xsi
  OCall xsi.TextGetZoom
  .if eax != [xsi].dShownZoom
    mov [xsi].dShownZoom, eax
    OCall xsi.Invalidate, IDM_ZOOM, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_SelectedItem
    OCall xsi.Invalidate, IDM_ZOOM, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_StringValue
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ParsePercent
; Purpose:    Convert a typed text like "125 %" to a number.
; Arguments:  Arg1: -> WIDE string.
; Return:     eax = Number or ZOOM_INVALID.

ParsePercent proc pString:PSTRINGW
  local dDigits:DWORD

  m2z dDigits
  mov xcx, pString
  xor eax, eax
  movzx edx, CHRW ptr [xcx]
  .while edx == " "
    add xcx, sizeof(CHRW)
    movzx edx, CHRW ptr [xcx]
  .endw
  .while edx >= "0" && edx <= "9" && dDigits < 6
    lea eax, [xax + 4*xax]
    lea eax, [2*xax + xdx - "0"]
    inc dDigits
    add xcx, sizeof(CHRW)
    movzx edx, CHRW ptr [xcx]
  .endw
  .while edx == " " || edx == "%"
    add xcx, sizeof(CHRW)
    movzx edx, CHRW ptr [xcx]
  .endw
  .if edx != 0 || eax < ZOOM_MIN || eax > ZOOM_MAX
    mov eax, ZOOM_INVALID
  .endif
  ret
ParsePercent endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ZoomExecute
; Purpose:    Handle the zoom combo box.
; Arguments:  Arg1: UI_EXECUTIONVERB_xxx.
;             Arg2: -> PROPVARIANT with the selected index or NULL.
;             Arg3: -> IUISimplePropertySet or NULL. Contains the typed text.
; Return:     Nothing.

Method Application.ZoomExecute, uses xbx xsi, dVerb:DWORD, pValue:POINTER, pProperties:POINTER
  local Value:VARIANT

  SetObject xsi
  mov xcx, pValue
  .if dVerb == UI_EXECUTIONVERB_EXECUTE && xcx != NULL && [xcx].VARIANT.vt == VT_UI4
    mov ebx, ZOOM_INVALID
    mov eax, DWORD ptr [xcx].VARIANT.lVal
    .if eax < ZOOM_COUNT
      lea xcx, ZoomValues
      mov ebx, [xcx + sizeof(DWORD)*xax]
    .elseif pProperties != NULL
      invoke MemZero, addr Value, sizeof(Value)
      ICall pProperties::IUISimplePropertySet.GetValue, offset UI_PKEY_Label, addr Value
      .if SUCCEEDED(eax)
        .if (Value.vt == VT_LPWSTR || Value.vt == VT_BSTR) && POINTER ptr Value.lVal != NULL
          mov xcx, POINTER ptr Value.lVal
          mov ebx, $32($invoke(ParsePercent, xcx))
        .endif
        invoke PropVariantClear, addr Value
      .endif
    .endif
    mov [xsi].dShownZoom, ZOOM_INVALID                  ;Replace "125" by "125 %" in any case
    .if ebx == ZOOM_INVALID
      ;No message box inside the framework callback
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_ZOOM, 0
    .else
      OCall xsi.TextSetZoom, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ZoomUpdate
; Purpose:    Return a property of the zoom combo box.
; Arguments:  Arg1: UIKEY_xxx.
;             Arg2: -> Current PROPVARIANT.
;             Arg3: -> New PROPVARIANT.
; Return:     eax = HRESULT.

Method Application.ZoomUpdate, uses xbx xdi xsi, dKey:DWORD, pCurValue:POINTER, pNewValue:POINTER
  local Items[ZOOM_COUNT]:ITEM_DEF, wLabels[ZOOM_COUNT*8]:CHRW, wBuffer[16]:CHRW

  SetObject xsi
  mov ebx, dKey
  .if ebx == UIKEY_ITEMSSOURCE
    invoke MemZero, addr Items, sizeof(Items)
    xor ebx, ebx
    .repeat
      mov ecx, ebx
      shl ecx, 4                                        ;8 characters per label
      lea xdi, wLabels
      add xdi, xcx
      lea xcx, ZoomValues
      mov eax, [xcx + sizeof(DWORD)*xbx]
      invoke wsprintfW, xdi, $OfsCStrW("%u %%"), eax
      imul ecx, ebx, sizeof(ITEM_DEF)
      lea xax, Items
      mov [xax + xcx].ITEM_DEF.pLabel, xdi
      mov [xax + xcx].ITEM_DEF.dCategory, UI_COLLECTION_INVALIDINDEX
      inc ebx
    .until ebx == ZOOM_COUNT
    invoke FillCollection, pCurValue, addr Items, ZOOM_COUNT

  .elseif ebx == UIKEY_CATEGORIES
    mov eax, S_FALSE

  .elseif ebx == UIKEY_SELECTEDITEM
    OCall xsi.TextGetZoom
    mov edx, UI_COLLECTION_INVALIDINDEX
    xor ecx, ecx
    lea xbx, ZoomValues
    .repeat
      .if eax == [xbx + sizeof(DWORD)*xcx]
        mov edx, ecx
      .endif
      inc ecx
    .until ecx == ZOOM_COUNT
    mov eax, S_FALSE                                    ;Not in the list: only show the text
    .if edx != UI_COLLECTION_INVALIDINDEX
      invoke SetPropUI4, pNewValue, edx
    .endif

  .elseif ebx == UIKEY_STRINGVALUE
    OCall xsi.TextGetZoom
    invoke wsprintfW, addr wBuffer, $OfsCStrW("%u %%"), eax
    invoke SetPropString, pNewValue, addr wBuffer

  .elseif ebx == UIKEY_REPRESENTATIVESTRING             ;Width of the combo box
    invoke SetPropString, pNewValue, $OfsCStrW("500 %xx")

  .else
    mov eax, E_NOTIMPL
  .endif
MethodEnd


; ==================================================================================================
;    Application implementation: documents
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocError
; Purpose:    Report a problem with a file.
; Arguments:  Arg1: -> Text, shown before the file name.
;             Arg2: -> File name.
; Return:     Nothing.

Method Application.DocError, uses xsi, pText:PSTRING, pFileName:PSTRING
  local cMessage[MAX_PATH + 128]:CHR

  SetObject xsi
  invoke lstrcpyn, addr cMessage, pText, 120
  invoke lstrcat, addr cMessage, $OfsCStr(13, 10)
  invoke lstrlen, addr cMessage
  lea xcx, cMessage
  lea xcx, [xcx + sizeof(CHR)*xax]
  invoke lstrcpyn, xcx, pFileName, MAX_PATH
  invoke MessageBox, [xsi].hWnd, addr cMessage, offset szAppTitle, MB_OK or MB_ICONERROR
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocOpen
; Purpose:    Load a document. The current one must be saved before.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.DocOpen, uses xbx xdi xsi, pFileName:PSTRING
  local hFile:HANDLE, dSize:DWORD, dSizeHigh:DWORD, dRead:DWORD, dCodePage:DWORD
  local pRaw:POINTER, pWide:POINTER, dFormat:DWORD, fBom:DWORD, fDone:DWORD
  local Reader:MEM_READER, Stream_:EDITSTREAM

  SetObject xsi
  m2z pRaw
  m2z pWide
  m2z fDone
  m2z fBom
  mov hFile, $invoke(CreateFile, pFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, \
                                 FILE_ATTRIBUTE_NORMAL, 0)
  .if xax != INVALID_HANDLE_VALUE
    mov dSize, $32($invoke(GetFileSize, hFile, addr dSizeHigh))
    .if dSizeHigh == 0 && dSize < 40000000h             ;1 GB
      mov ebx, dSize
      add ebx, 4                                        ;Never request 0 bytes
      mov pRaw, $invoke(GlobalAlloc, GPTR, xbx)
      .if xax != NULL
        invoke ReadFile, hFile, pRaw, dSize, addr dRead, NULL
        .if eax != FALSE
          mov eax, dRead
          .if eax == dSize
            mov fDone, TRUE
          .endif
        .endif
      .endif
    .endif
    invoke CloseHandle, hFile
  .endif

  .if fDone != FALSE
    mov xdi, pRaw                                       ;xdi -> Text
    mov ebx, dSize                                      ;ebx = Text size in bytes
    mov dFormat, SF_RTF
    invoke IsRichTextFile, pFileName
    .if eax == FALSE
      mov dFormat, SF_TEXT or SF_UNICODE
      .if ebx >= 2 && WORD ptr [xdi] == 0FEFFh          ;UTF-16 LE
        mov fBom, TRUE
        add xdi, 2
        sub ebx, 2
        and ebx, -2
      .else
        mov dCodePage, CP_UTF8
        .if ebx >= 3 && WORD ptr [xdi] == 0BBEFh && BYTE ptr [xdi + 2] == 0BFh
          mov fBom, TRUE
          add xdi, 3
          sub ebx, 3
        .endif
        .if ebx != 0
          m2z fDone
          invoke MultiByteToWideChar, CP_UTF8, MB_ERR_INVALID_CHARS, xdi, ebx, NULL, 0
          .if eax == 0                                  ;No UTF-8 => ANSI
            mov dCodePage, CP_ACP
            mov fBom, TRUE                              ;Saved as UTF-8, make it recognizable
            invoke MultiByteToWideChar, CP_ACP, 0, xdi, ebx, NULL, 0
          .endif
          mov dRead, eax
          add eax, eax
          .if eax != 0
            mov pWide, $invoke(GlobalAlloc, GMEM_FIXED, xax)
            .if xax != NULL
              invoke MultiByteToWideChar, dCodePage, 0, xdi, ebx, pWide, dRead
              mov xdi, pWide
              lea ebx, [2*eax]
              mov fDone, TRUE
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif

  .if fDone != FALSE
    OCall xsi.TextClear
    mov Reader.pData, xdi
    mov Reader.dCount, ebx
    lea xax, Reader
    mov Stream_.dwCookie, xax
    m2z Stream_.dwError
    c2m Stream_.pfnCallback, offset ReadStreamProc, xax
    invoke SendMessage, [xsi].hText, EM_STREAMIN, dFormat, addr Stream_
    .if Stream_.dwError != 0
      m2z fDone
      OCall xsi.TextClear
    .else
      invoke lstrcpyn, addr [xsi].cFileName, pFileName, MAX_PATH
      m2m [xsi].fTextBom, fBom, eax
      OCall xsi.TextSetUnchanged
      OCall xsi.RecentAdd, pFileName
    .endif
  .endif

  .if pWide != NULL
    invoke GlobalFree, pWide
  .endif
  .if pRaw != NULL
    invoke GlobalFree, pRaw
  .endif
  .if fDone == FALSE
    OCall xsi.DocError, $OfsCStr("The document could not be opened:"), pFileName
  .endif
  mov eax, fDone
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocSave
; Purpose:    Save the document.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.DocSave, uses xsi, pFileName:PSTRING
  local hFile:HANDLE, dWritten:DWORD, xFormat:WPARAM, Stream_:EDITSTREAM

  SetObject xsi
  mov Stream_.dwError, ERROR_OPEN_FAILED
  mov hFile, $invoke(CreateFile, pFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, \
                                 FILE_ATTRIBUTE_NORMAL, 0)
  .if xax != INVALID_HANDLE_VALUE
    m2z Stream_.dwError
    mov xFormat, SF_RTF
    invoke IsRichTextFile, pFileName
    .if eax == FALSE
      mov eax, (CP_UTF8 shl 16) or SF_USECODEPAGE or SF_TEXT  ;Would be sign extended in xFormat
      mov xFormat, xax
      .if [xsi].fTextBom != FALSE
        invoke WriteStreamProc, hFile, offset bUtf8Bom, sizeof(bUtf8Bom), addr dWritten
        mov Stream_.dwError, eax
      .endif
    .endif
    .if Stream_.dwError == 0
      m2m Stream_.dwCookie, hFile, xax
      c2m Stream_.pfnCallback, offset WriteStreamProc, xax
      invoke SendMessage, [xsi].hText, EM_STREAMOUT, xFormat, addr Stream_
    .endif
    invoke CloseHandle, hFile
  .endif

  .if Stream_.dwError == 0
    lea xcx, [xsi].cFileName
    .if xcx != pFileName
      invoke lstrcpyn, xcx, pFileName, MAX_PATH
    .endif
    invoke SendMessage, [xsi].hText, EM_SETMODIFY, FALSE, 0
    OCall xsi.TextShowName
    OCall xsi.RecentAdd, addr [xsi].cFileName
    mov eax, TRUE
  .else
    OCall xsi.DocError, $OfsCStr("The document could not be saved:"), pFileName
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocSaveAs
; Purpose:    Ask for a file name and save the document.
; Arguments:  Arg1: Suggested FILE_TYPE_xxx.
; Return:     eax = TRUE if saved, otherwise FALSE.

Method Application.DocSaveAs, uses xsi, dFileType:DWORD
  local OFN:OPENFILENAME, cBuffer[MAX_PATH]:CHR

  SetObject xsi
  invoke lstrcpy, addr cBuffer, addr [xsi].cFileName
  .if cBuffer[0] != 0                                   ;Suggest the name with the right extension
    .if dFileType == FILE_TYPE_RTF
      invoke PathRenameExtension, addr cBuffer, $OfsCStr(".rtf")
    .else
      invoke IsRichTextFile, addr cBuffer
      .if eax != FALSE
        invoke PathRenameExtension, addr cBuffer, $OfsCStr(".txt")
      .endif
    .endif
  .endif
  invoke MemZero, addr OFN, sizeof(OFN)
  mov OFN.lStructSize, sizeof(OFN)
  m2m OFN.hwndOwner, [xsi].hWnd, xax
  c2m OFN.lpstrFilter, offset szFileFilter, xax
  m2m OFN.nFilterIndex, dFileType, eax
  c2m OFN.lpstrDefExt, $OfsCStr("rtf"), xax
  .if dFileType == FILE_TYPE_TXT
    c2m OFN.lpstrDefExt, $OfsCStr("txt"), xax
  .endif
  lea xax, cBuffer
  mov OFN.lpstrFile, xax
  mov OFN.nMaxFile, lengthof(cBuffer)
  mov OFN.Flags, OFN_OVERWRITEPROMPT or OFN_HIDEREADONLY or OFN_PATHMUSTEXIST
  invoke GetSaveFileName, addr OFN
  .if eax != FALSE
    OCall xsi.DocSave, addr cBuffer
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocSaveCurrent
; Purpose:    Save the document with its name. Ask for a name if it has none.
; Arguments:  None.
; Return:     eax = TRUE if saved, otherwise FALSE.

Method Application.DocSaveCurrent, uses xsi
  SetObject xsi
  .if [xsi].cFileName[0] != 0
    OCall xsi.DocSave, addr [xsi].cFileName
  .else
    OCall xsi.DocSaveAs, FILE_TYPE_RTF
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocQueryDiscard
; Purpose:    Ask what to do with unsaved changes.
; Arguments:  None.
; Return:     eax = TRUE if the document can be discarded, otherwise FALSE.

Method Application.DocQueryDiscard, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hText, EM_GETMODIFY, 0, 0
  .if eax == 0
    inc eax
  .else
    invoke MessageBox, [xsi].hWnd, $OfsCStr("Do you want to save the changes of the document?"), \
                       offset szAppTitle, MB_YESNOCANCEL or MB_ICONQUESTION
    .if eax == IDYES
      OCall xsi.DocSaveCurrent
    .elseif eax == IDNO
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DocBrowse
; Purpose:    Ask for a file name and open the document.
; Arguments:  None.
; Return:     Nothing.

Method Application.DocBrowse, uses xsi
  local OFN:OPENFILENAME, cBuffer[MAX_PATH]:CHR

  SetObject xsi
  mov cBuffer[0], 0
  invoke MemZero, addr OFN, sizeof(OFN)
  mov OFN.lStructSize, sizeof(OFN)
  m2m OFN.hwndOwner, [xsi].hWnd, xax
  c2m OFN.lpstrFilter, offset szFileFilter, xax
  mov OFN.nFilterIndex, FILE_TYPE_RTF
  lea xax, cBuffer
  mov OFN.lpstrFile, xax
  mov OFN.nMaxFile, lengthof(cBuffer)
  mov OFN.Flags, OFN_FILEMUSTEXIST or OFN_HIDEREADONLY or OFN_PATHMUSTEXIST
  invoke GetOpenFileName, addr OFN
  .if eax != FALSE
    OCall xsi.DocOpen, addr cBuffer
  .endif
MethodEnd


; ==================================================================================================
;    Application implementation: recent documents
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentLoad
; Purpose:    Read the list of recent documents from the registry.
; Arguments:  None.
; Return:     Nothing.

Method Application.RecentLoad, uses xsi
  local dSize:DWORD

  SetObject xsi
  mov dSize, RECENT_SIZE
  invoke RegGetValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegRecent, RRF_RT_REG_BINARY, \
                      NULL, addr [xsi].cRecent, addr dSize
  .if eax != ERROR_SUCCESS || dSize != RECENT_SIZE
    invoke MemZero, addr [xsi].cRecent, RECENT_SIZE
  .else
    lea xax, [xsi].cRecent
    mov ecx, RECENT_COUNT
    .repeat                                             ;Never trust foreign data
      add xax, MAX_PATH*sizeof(CHR)
      mov CHR ptr [xax - sizeof(CHR)], 0
      dec ecx
    .until ecx == 0
    mov dSize, RECENT_COUNT*sizeof(DWORD)
    invoke RegGetValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegPinned, RRF_RT_REG_BINARY, \
                        NULL, addr [xsi].dPinned, addr dSize
    .if eax != ERROR_SUCCESS
      invoke MemZero, addr [xsi].dPinned, RECENT_COUNT*sizeof(DWORD)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentFind
; Purpose:    Search a file name in the list of recent documents.
; Arguments:  Arg1: -> File name.
; Return:     eax = Index or -1 if the list doesn't contain it.

Method Application.RecentFind, uses xbx xdi xsi, pFileName:PSTRING
  SetObject xsi
  xor ebx, ebx
  lea xdi, [xsi].cRecent
  .while ebx < RECENT_COUNT
    invoke lstrcmpi, xdi, pFileName
    .if eax == 0
      mov eax, ebx
      ExitMethod
    .endif
    add xdi, MAX_PATH*sizeof(CHR)
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentDelete
; Purpose:    Delete an entry of the list of recent documents.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method Application.RecentDelete, uses xbx xdi xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, RECENT_COUNT - 1
  sub ebx, dIndex                                       ;ebx = Number of following entries
  .if ebx != 0
    imul eax, dIndex, MAX_PATH*sizeof(CHR)
    lea xdi, [xsi].cRecent[xax]
    imul eax, ebx, MAX_PATH*sizeof(CHR)
    invoke MemShift, xdi, addr [xdi + MAX_PATH*sizeof(CHR)], eax
    mov eax, dIndex
    lea xdi, [xsi].dPinned[sizeof(DWORD)*xax]
    shl ebx, 2
    invoke MemShift, xdi, addr [xdi + sizeof(DWORD)], ebx
  .endif
  mov CHR ptr [xsi].cRecent[RECENT_SIZE - MAX_PATH*sizeof(CHR)], 0
  m2z [xsi].dPinned[(RECENT_COUNT - 1)*sizeof(DWORD)]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentRemove
; Purpose:    Remove a file name from the list of recent documents, also if it is pinned.
; Arguments:  Arg1: -> File name.
; Return:     Nothing.

Method Application.RecentRemove, uses xsi, pFileName:PSTRING
  SetObject xsi
  OCall xsi.RecentFind, pFileName
  .if eax != -1
    OCall xsi.RecentDelete, eax
    OCall xsi.RecentSave
    OCall xsi.RecentShow
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentAdd
; Purpose:    Put a file name at the begin of the list of recent documents.
; Arguments:  Arg1: -> File name.
; Return:     Nothing.
; Note:       If the list is full, the oldest entry that is not pinned is dropped. If all entries are
;             pinned, the file name is not added.

Method Application.RecentAdd, uses xbx xdi xsi, pFileName:PSTRING
  SetObject xsi
  xor edi, edi                                          ;edi = Pin state
  mov ebx, $32($OCall(xsi.RecentFind, pFileName))
  .if ebx != -1
    mov edi, [xsi].dPinned[sizeof(DWORD)*xbx]
    OCall xsi.RecentDelete, ebx
  .elseif CHR ptr [xsi].cRecent[RECENT_SIZE - MAX_PATH*sizeof(CHR)] != 0
    mov ebx, RECENT_COUNT - 1
    .while [xsi].dPinned[sizeof(DWORD)*xbx] != FALSE
      dec ebx
      .if SIGN?
        ExitMethod
      .endif
    .endw
    OCall xsi.RecentDelete, ebx
  .endif

  lea xbx, [xsi].dPinned
  invoke MemShift, addr [xbx + sizeof(DWORD)], xbx, (RECENT_COUNT - 1)*sizeof(DWORD)
  mov [xbx], edi
  lea xbx, [xsi].cRecent
  invoke MemShift, addr [xbx + MAX_PATH*sizeof(CHR)], xbx, RECENT_SIZE - MAX_PATH*sizeof(CHR)
  invoke lstrcpyn, xbx, pFileName, MAX_PATH
  OCall xsi.RecentSave
  OCall xsi.RecentShow
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentPin
; Purpose:    Store the pins that the user has changed in the application menu.
; Arguments:  Arg1: -> PROPVARIANT with an array of IUISimplePropertySet.
; Return:     Nothing.

Method Application.RecentPin, uses xbx xdi xsi, pValue:POINTER
  local dIndex:DWORD, dUpper:DWORD, pItem:POINTER, Name_:VARIANT, Pinned:VARIANT

  SetObject xsi
  mov xcx, pValue
  .if [xcx].VARIANT.vt == VT_ARRAY or VT_UNKNOWN && POINTER ptr [xcx].VARIANT.lVal != NULL
    mov xdi, POINTER ptr [xcx].VARIANT.lVal             ;xdi -> SAFEARRAY
    mov dUpper, -1
    invoke SafeArrayGetLBound, xdi, 1, addr dIndex
    .if SUCCEEDED(eax)
      invoke SafeArrayGetUBound, xdi, 1, addr dUpper
      .while SUCCEEDED(eax)
        mov eax, dIndex
        .break .if SDWORD ptr eax > dUpper
        m2z pItem
        invoke SafeArrayGetElement, xdi, addr dIndex, addr pItem  ;Adds a reference
        .if SUCCEEDED(eax) && pItem != NULL
          invoke MemZero, addr Name_, sizeof(Name_)
          invoke MemZero, addr Pinned, sizeof(Pinned)
          ICall pItem::IUISimplePropertySet.GetValue, offset UI_PKEY_LabelDescription, addr Name_
          ICall pItem::IUISimplePropertySet.GetValue, offset UI_PKEY_Pinned, addr Pinned
          .if (Name_.vt == VT_LPWSTR || Name_.vt == VT_BSTR) && Pinned.vt == VT_BOOL
            movzx eax, WORD ptr Pinned.lVal
            OCall xsi.RecentSetPin, POINTER ptr Name_.lVal, eax
          .endif
          invoke PropVariantClear, addr Name_
          invoke PropVariantClear, addr Pinned
          ICall pItem::IUnknown.Release
        .endif
        inc dIndex
        xor eax, eax
      .endw
      OCall xsi.RecentSave                              ;The ribbon already shows the pins
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentSetPin
; Purpose:    Set the pin of a recent document.
; Arguments:  Arg1: -> WIDE file name.
;             Arg2: Zero = not pinned, otherwise pinned.
; Return:     Nothing.

Method Application.RecentSetPin, uses xsi, pFileName:PSTRINGW, fPin:DWORD
  local cName[MAX_PATH]:CHR

  SetObject xsi
  .if pFileName != NULL
    mov cName[0], 0
if TARGET_STR_TYPE eq STR_TYPE_WIDE
    invoke lstrcpyn, addr cName, pFileName, MAX_PATH
else
    invoke WideCharToMultiByte, CP_ACP, 0, pFileName, -1, addr cName, MAX_PATH, NULL, NULL
endif
    OCall xsi.RecentFind, addr cName
    .if eax != -1
      xor ecx, ecx
      cmp ecx, fPin
      sbb ecx, ecx
      neg ecx                                           ;TRUE or FALSE
      mov [xsi].dPinned[sizeof(DWORD)*xax], ecx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentSave
; Purpose:    Write the list of recent documents to the registry.
; Arguments:  None.
; Return:     Nothing.

Method Application.RecentSave, uses xsi
  SetObject xsi
  invoke RegSetKeyValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegRecent, REG_BINARY, \
                         addr [xsi].cRecent, RECENT_SIZE
  invoke RegSetKeyValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegPinned, REG_BINARY, \
                         addr [xsi].dPinned, RECENT_COUNT*sizeof(DWORD)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentShow
; Purpose:    Let the ribbon ask for the list of recent documents.
; Arguments:  None.
; Return:     Nothing.

Method Application.RecentShow, uses xsi
  SetObject xsi
  OCall xsi.Invalidate, IDM_RECENT, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_RecentItems
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RecentGetItems
; Purpose:    Return the recent documents as value of UI_PKEY_RecentItems.
; Arguments:  Arg1: -> PROPVARIANT.
; Return:     eax = HRESULT.

Method Application.RecentGetItems, uses xbx xdi xsi, pValue:POINTER
  local dCount:DWORD, dIndex:DWORD, pArray:POINTER

  SetObject xsi
  lea xdi, [xsi].cRecent
  xor ebx, ebx
  .while ebx < RECENT_COUNT && CHR ptr [xdi] != 0
    add xdi, MAX_PATH*sizeof(CHR)
    inc ebx
  .endw
  mov dCount, ebx

  mov pArray, $invoke(SafeArrayCreateVector, VT_UNKNOWN, 0, dCount)
  .if xax == NULL
    mov eax, E_OUTOFMEMORY
  .else
    m2z dIndex
    lea xdi, [xsi].cRecent
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dCount
      mov ebx, [xsi].dPinned[sizeof(DWORD)*xax]
      invoke PathFindFileName, xdi
      invoke CreateRibbonItem, xax, xdi, NULL, 0, UI_COLLECTION_INVALIDINDEX, ebx
      mov xbx, xax
      invoke SafeArrayPutElement, pArray, addr dIndex, xbx  ;Adds its own reference
      ICall xbx::IUnknown.Release
      add xdi, MAX_PATH*sizeof(CHR)
      inc dIndex
    .endw
    mov xcx, pValue
    mov [xcx].VARIANT.vt, VT_ARRAY or VT_UNKNOWN
    m2m POINTER ptr [xcx].VARIANT.lVal, pArray, xax
    xor eax, eax
  .endif
MethodEnd


; ==================================================================================================
;    Application implementation: font control
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.FontToStore
; Purpose:    Write the character format of the selection to the property store of the font control.
; Arguments:  Arg1: -> IPropertyStore.
; Return:     Nothing.

Method Application.FontToStore, uses xbx xdi xsi, pStore:POINTER
  local CharFmt:CHARFORMAT2W, Value:VARIANT

  SetObject xsi
  invoke MemZero, addr CharFmt, sizeof(CharFmt)
  mov CharFmt.cbSize, sizeof(CharFmt)
  invoke SendMessage, [xsi].hText, EM_GETCHARFORMAT, SCF_SELECTION, addr CharFmt
  invoke MemZero, addr Value, sizeof(Value)

  lea xbx, FontFlags
  mov edi, FONT_FLAG_COUNT
  .repeat
    mov edx, UI_FONTPROPERTIES_NOTAVAILABLE             ;Different values in the selection
    mov eax, CharFmt.dwMask
    .if eax & [xbx].FONT_FLAG.dMask
      mov edx, UI_FONTPROPERTIES_NOTSET
      mov eax, CharFmt.dwEffects
      .if eax & [xbx].FONT_FLAG.dEffect
        mov edx, UI_FONTPROPERTIES_SET
      .endif
    .endif
    invoke SetPropUI4, addr Value, edx
    ICall pStore::IPropertyStore.SetValue, [xbx].FONT_FLAG.pKey, addr Value
    add xbx, sizeof(FONT_FLAG)
    dec edi
  .until ZERO?

  mov edx, UI_FONTVERTICALPOSITION_NOTAVAILABLE
  .if CharFmt.dwMask & CFM_SUBSCRIPT                    ;Same mask for both positions
    mov edx, UI_FONTVERTICALPOSITION_NOTSET
    .if CharFmt.dwEffects & CFE_SUPERSCRIPT
      mov edx, UI_FONTVERTICALPOSITION_SUPERSCRIPT
    .elseif CharFmt.dwEffects & CFE_SUBSCRIPT
      mov edx, UI_FONTVERTICALPOSITION_SUBSCRIPT
    .endif
  .endif
  invoke SetPropUI4, addr Value, edx
  ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_VerticalPositioning, addr Value

  mov edx, UI_SWATCHCOLORTYPE_AUTOMATIC
  .if !(CharFmt.dwEffects & CFE_AUTOCOLOR) && (CharFmt.dwMask & CFM_COLOR)
    invoke SetPropUI4, addr Value, CharFmt.crTextColor
    ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_ForegroundColor, addr Value
    mov edx, UI_SWATCHCOLORTYPE_RGB
  .endif
  invoke SetPropUI4, addr Value, edx
  ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_ForegroundColorType, addr Value

  mov edx, UI_SWATCHCOLORTYPE_NOCOLOR
  .if !(CharFmt.dwEffects & CFE_AUTOBACKCOLOR) && (CharFmt.dwMask & CFM_BACKCOLOR)
    invoke SetPropUI4, addr Value, CharFmt.crBackColor
    ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_BackgroundColor, addr Value
    mov edx, UI_SWATCHCOLORTYPE_RGB
  .endif
  invoke SetPropUI4, addr Value, edx
  ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_BackgroundColorType, addr Value

  ;Size in points: DECIMAL with at most one digit after the decimal point
  xor ecx, ecx                                          ;Number of decimal places
  xor eax, eax                                          ;0 = different sizes
  .if CharFmt.dwMask & CFM_SIZE
    mov eax, CharFmt.yHeight
    shr eax, 1                                          ;Tenths of a point
    xor edx, edx
    mov edi, 10
    push xax
    div edi
    pop xdi
    .if edx != 0
      mov eax, edi
      inc ecx
    .endif
  .endif
  shl ecx, 16
  or ecx, VT_DECIMAL
  mov DWORD ptr Value[0], ecx                           ;vt, scale, sign
  m2z DWORD ptr Value[4]
  mov DWORD ptr Value[8], eax
  m2z DWORD ptr Value[12]
  ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_Size, addr Value

  .if !(CharFmt.dwMask & CFM_FACE)
    mov CharFmt.szFaceName[0], 0
  .endif
  invoke MemZero, addr Value, sizeof(Value)
  invoke SetPropString, addr Value, addr CharFmt.szFaceName
  ICall pStore::IPropertyStore.SetValue, offset UI_PKEY_FontProperties_Family, addr Value
  invoke PropVariantClear, addr Value
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  GetStoreUI4
; Purpose:    Read an integer property.
; Arguments:  Arg1: -> IPropertyStore.
;             Arg2: -> Property key.
; Return:     eax = TRUE if the store contains the property, otherwise FALSE.
;             ecx = Value.

GetStoreUI4 proc pStore:POINTER, pKey:POINTER
  local Value:VARIANT, dValue:DWORD, fFound:DWORD

  m2z dValue
  m2z fFound
  invoke MemZero, addr Value, sizeof(Value)
  ICall pStore::IPropertyStore.GetValue, pKey, addr Value
  .if SUCCEEDED(eax)
    .if Value.vt == VT_UI4
      m2m dValue, DWORD ptr Value.lVal, eax
      mov fFound, TRUE
    .endif
    invoke PropVariantClear, addr Value
  .endif
  mov ecx, dValue
  mov eax, fFound
  ret
GetStoreUI4 endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.FontFromStore
; Purpose:    Apply the changes made in the font control to the selection.
; Arguments:  Arg1: -> IPropertyStore with the changed properties.
; Return:     eax = TRUE if the format was set (one undo step), otherwise FALSE.

Method Application.FontFromStore, uses xbx xdi xsi, pStore:POINTER
  local CharFmt:CHARFORMAT2W, Value:VARIANT, r8Size:REAL8, r4Twips:REAL4

  SetObject xsi
  invoke MemZero, addr CharFmt, sizeof(CharFmt)
  mov CharFmt.cbSize, sizeof(CharFmt)

  lea xbx, FontFlags
  mov edi, FONT_FLAG_COUNT
  .repeat
    invoke GetStoreUI4, pStore, [xbx].FONT_FLAG.pKey
    .if eax != FALSE && ecx != UI_FONTPROPERTIES_NOTAVAILABLE
      mov eax, [xbx].FONT_FLAG.dMask
      or CharFmt.dwMask, eax
      .if ecx == UI_FONTPROPERTIES_SET
        mov eax, [xbx].FONT_FLAG.dEffect
        or CharFmt.dwEffects, eax
      .endif
    .endif
    add xbx, sizeof(FONT_FLAG)
    dec edi
  .until ZERO?

  invoke GetStoreUI4, pStore, offset UI_PKEY_FontProperties_VerticalPositioning
  .if eax != FALSE && ecx != UI_FONTVERTICALPOSITION_NOTAVAILABLE
    or CharFmt.dwMask, CFM_SUBSCRIPT                    ;Same mask for both positions
    .if ecx == UI_FONTVERTICALPOSITION_SUPERSCRIPT
      or CharFmt.dwEffects, CFE_SUPERSCRIPT
    .elseif ecx == UI_FONTVERTICALPOSITION_SUBSCRIPT
      or CharFmt.dwEffects, CFE_SUBSCRIPT
    .endif
  .endif

  invoke GetStoreUI4, pStore, offset UI_PKEY_FontProperties_ForegroundColorType
  .if eax != FALSE && ecx == UI_SWATCHCOLORTYPE_AUTOMATIC
    or CharFmt.dwMask, CFM_COLOR
    or CharFmt.dwEffects, CFE_AUTOCOLOR
  .else
    invoke GetStoreUI4, pStore, offset UI_PKEY_FontProperties_ForegroundColor
    .if eax != FALSE
      or CharFmt.dwMask, CFM_COLOR
      mov CharFmt.crTextColor, ecx
    .endif
  .endif

  invoke GetStoreUI4, pStore, offset UI_PKEY_FontProperties_BackgroundColorType
  .if eax != FALSE && ecx == UI_SWATCHCOLORTYPE_NOCOLOR
    or CharFmt.dwMask, CFM_BACKCOLOR
    or CharFmt.dwEffects, CFE_AUTOBACKCOLOR
  .else
    invoke GetStoreUI4, pStore, offset UI_PKEY_FontProperties_BackgroundColor
    .if eax != FALSE
      or CharFmt.dwMask, CFM_BACKCOLOR
      mov CharFmt.crBackColor, ecx
    .endif
  .endif

  invoke MemZero, addr Value, sizeof(Value)
  ICall pStore::IPropertyStore.GetValue, offset UI_PKEY_FontProperties_Family, addr Value
  .if SUCCEEDED(eax)
    mov xax, POINTER ptr Value.lVal
    .if Value.vt == VT_LPWSTR && xax != NULL && CHRW ptr [xax] != 0
      or CharFmt.dwMask, CFM_FACE
      invoke lstrcpynW, addr CharFmt.szFaceName, xax, LF_FACESIZE
    .endif
    invoke PropVariantClear, addr Value
  .endif

  invoke MemZero, addr Value, sizeof(Value)
  ICall pStore::IPropertyStore.GetValue, offset UI_PKEY_FontProperties_Size, addr Value
  .if SUCCEEDED(eax)
    .if Value.vt == VT_DECIMAL
      invoke VarR8FromDec, addr Value, addr r8Size
      .if SUCCEEDED(eax)
        mov r4Twips, 41A00000h                          ;20.0 twips per point
        fld r8Size
        fmul r4Twips
        fistp CharFmt.yHeight
        .if SDWORD ptr CharFmt.yHeight > 0
          or CharFmt.dwMask, CFM_SIZE
        .endif
      .endif
    .endif
    invoke PropVariantClear, addr Value
  .endif

  .if CharFmt.dwMask != 0
    invoke SendMessage, [xsi].hText, EM_SETCHARFORMAT, SCF_SELECTION, addr CharFmt
    mov eax, TRUE
  .else
    invoke GetStoreUI4, pStore, offset UI_PKEY_FontProperties_DeltaSize
    .if eax != FALSE                                    ;Grow or shrink different sizes
      mov eax, 1
      .if ecx == UI_FONTDELTASIZE_SHRINK
        mov xax, -1
      .endif
      invoke SendMessage, [xsi].hText, EM_SETFONTSIZE, xax, 0
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FontExecute
; Purpose:    Handle the font control.
; Arguments:  Arg1: UI_EXECUTIONVERB_xxx.
;             Arg2: -> IUISimplePropertySet or NULL.
; Return:     Nothing.
; Note:       A preview is a normal change of the text that is taken back with the undo function.
;             Each change of the format is exactly one undo step, also if it changes nothing.
;             Without a selection there is nothing to undo, therefore there is no preview.

Method Application.FontExecute, uses xsi, dVerb:DWORD, pProperties:POINTER
  local Value:VARIANT, pStore:POINTER

  SetObject xsi
  .if [xsi].fTextPreview != FALSE                       ;Take the last preview back
    invoke SendMessage, [xsi].hText, EM_UNDO, 0, 0
    invoke SendMessage, [xsi].hText, EM_SETMODIFY, [xsi].fTextWasModified, 0
  .endif

  .if dVerb == UI_EXECUTIONVERB_PREVIEW
    OCall xsi.TextIsSelected
    .if eax == 0
      m2z [xsi].fTextPreview
      ExitMethod
    .endif
    .if [xsi].fTextPreview == FALSE
      invoke SendMessage, [xsi].hText, EM_GETMODIFY, 0, 0
      mov [xsi].fTextWasModified, eax
    .endif
  .endif

  .if dVerb != UI_EXECUTIONVERB_CANCELPREVIEW && pProperties != NULL
    invoke MemZero, addr Value, sizeof(Value)
    ICall pProperties::IUISimplePropertySet.GetValue, \
                       offset UI_PKEY_FontProperties_ChangedProperties, addr Value
    .if SUCCEEDED(eax)
      .if Value.vt == VT_UNKNOWN && POINTER ptr Value.lVal != NULL
        mov xcx, POINTER ptr Value.lVal
        ICall xcx::IUnknown.QueryInterface, offset IID_IPropertyStore, addr pStore
        .if SUCCEEDED(eax)
          .if dVerb == UI_EXECUTIONVERB_PREVIEW
            mov [xsi].fTextPreview, TRUE                ;Set before: no updates while previewing
            OCall xsi.FontFromStore, pStore
            mov [xsi].fTextPreview, eax                 ;FALSE = nothing to undo
          .else
            m2z [xsi].fTextPreview
            OCall xsi.FontFromStore, pStore
          .endif
          ICall pStore::IPropertyStore.Release
        .endif
      .endif
      invoke PropVariantClear, addr Value
    .endif
  .else
    m2z [xsi].fTextPreview
  .endif

  .if [xsi].fTextPreview == FALSE
    OCall xsi.TextShowName
    OCall xsi.TextUpdateRibbon
  .endif
MethodEnd


; ==================================================================================================
;    Application implementation: paragraphs
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.ParaIsActive
; Purpose:    Return the state of a paragraph command.
; Arguments:  Arg1: Command ID.
; Return:     eax = TRUE if the selected paragraphs have this property, otherwise FALSE.

Method Application.ParaIsActive, uses xsi, dCommandID:DWORD
  local ParaFmt:PARAFORMAT2

  SetObject xsi
  invoke MemZero, addr ParaFmt, sizeof(ParaFmt)
  mov ParaFmt.cbSize, sizeof(ParaFmt)
  invoke SendMessage, [xsi].hText, EM_GETPARAFORMAT, 0, addr ParaFmt
  xor eax, eax
  mov ecx, dCommandID
  .if ecx == IDM_BULLETS || ecx == IDM_NUMBERS
    .if ParaFmt.dwMask & PFM_NUMBERING
      movzx edx, ParaFmt.wNumbering
      .if (ecx == IDM_BULLETS && edx == PFN_BULLET) || (ecx == IDM_NUMBERS && edx > PFN_BULLET)
        inc eax
      .endif
    .endif
  .elseif ParaFmt.dwMask & PFM_ALIGNMENT
    movzx edx, ParaFmt.wAlignment
    .if (ecx == IDM_LEFT && edx == PFA_LEFT) || (ecx == IDM_CENTER && edx == PFA_CENTER) || \
        (ecx == IDM_RIGHT && edx == PFA_RIGHT)
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ParaExecute
; Purpose:    Execute a paragraph command.
; Arguments:  Arg1: Command ID.
; Return:     Nothing.

Method Application.ParaExecute, uses xbx xsi, dCommandID:DWORD
  local ParaFmt:PARAFORMAT2

  SetObject xsi
  invoke MemZero, addr ParaFmt, sizeof(ParaFmt)
  mov ParaFmt.cbSize, sizeof(ParaFmt)
  mov ebx, dCommandID

  .if ebx == IDM_BULLETS || ebx == IDM_NUMBERS
    mov ParaFmt.dwMask, PFM_NUMBERING or PFM_NUMBERINGSTYLE or PFM_NUMBERINGSTART or \
                        PFM_NUMBERINGTAB or PFM_OFFSET
    OCall xsi.ParaIsActive, ebx
    .if eax == FALSE                                    ;Otherwise end the list
      mov ParaFmt.wNumbering, PFN_BULLET
      .if ebx == IDM_NUMBERS
        mov ParaFmt.wNumbering, PFN_ARABIC
        mov ParaFmt.wNumberingStyle, 200h               ;1. 2. 3.
        mov ParaFmt.wNumberingStart, 1
      .endif
      mov ParaFmt.wNumberingTab, TEXT_LIST_INDENT
      mov ParaFmt.dxOffset, TEXT_LIST_INDENT
    .endif
  .elseif ebx == IDM_INDENT
    mov ParaFmt.dwMask, PFM_OFFSETINDENT
    mov ParaFmt.dxStartIndent, TEXT_INDENT
  .elseif ebx == IDM_OUTDENT
    invoke SendMessage, [xsi].hText, EM_GETPARAFORMAT, 0, addr ParaFmt
    .if SDWORD ptr ParaFmt.dxStartIndent > TEXT_INDENT
      mov ParaFmt.dwMask, PFM_OFFSETINDENT
      mov ParaFmt.dxStartIndent, -TEXT_INDENT
    .else
      mov ParaFmt.dwMask, PFM_STARTINDENT               ;Never beyond the margin
      m2z ParaFmt.dxStartIndent
    .endif
  .else
    mov ParaFmt.dwMask, PFM_ALIGNMENT
    mov ParaFmt.wAlignment, PFA_LEFT
    .if ebx == IDM_CENTER
      mov ParaFmt.wAlignment, PFA_CENTER
    .elseif ebx == IDM_RIGHT
      mov ParaFmt.wAlignment, PFA_RIGHT
    .endif
  .endif
  invoke SendMessage, [xsi].hText, EM_SETPARAFORMAT, 0, addr ParaFmt
  OCall xsi.TextUpdateRibbon
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextUpdateRibbon
; Purpose:    Let the ribbon ask for everything that depends on the selection.
; Arguments:  None.
; Return:     Nothing.

Method Application.TextUpdateRibbon, uses xbx xsi
  SetObject xsi
  .if [xsi].fTextPreview == FALSE
    OCall xsi.Invalidate, IDM_FONT, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_FontProperties
    mov ebx, IDM_BULLETS
    .repeat
      OCall xsi.Invalidate, ebx, UI_INVALIDATIONS_VALUE, NULL
      inc ebx
    .until ebx > IDM_RIGHT
    OCall xsi.Invalidate, IDM_CUT, UI_INVALIDATIONS_STATE, NULL
    OCall xsi.Invalidate, IDM_COPY, UI_INVALIDATIONS_STATE, NULL
    OCall xsi.Invalidate, IDM_DELETE, UI_INVALIDATIONS_STATE, NULL
    OCall xsi.Invalidate, IDM_UNDO, UI_INVALIDATIONS_STATE, NULL
    OCall xsi.Invalidate, IDM_REDO, UI_INVALIDATIONS_STATE, NULL
  .endif
MethodEnd
