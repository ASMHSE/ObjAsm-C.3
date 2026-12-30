; ==================================================================================================
; Title:      ADE_Editor.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Editor implementation.
; ==================================================================================================


;Editor Flags
EDF_NEW_FILE                equ   BIT00
EDF_DIRTY                   equ   BIT01
EDF_OVERWRITE_MODE          equ   BIT02
EDF_BLOCK_MODE              equ   BIT03
EDF_CARET_LOCKED            equ   BIT04
EDF_BACKUP                  equ   BIT05     ;SaveTo writes a backup copy (ADE_Backup.inc)
EDF_BACKUP_PENDING          equ   BIT06     ;Text changed since the last backup (ADE_Backup.inc)

;Editor.FoldAll modes
FOLD_ALL_AUTO               equ   -1        ;Collapse all, or expand all if none is expanded
FOLD_ALL_COLLAPSE           equ   0
FOLD_ALL_EXPAND             equ   1


; ==================================================================================================
; Editor implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     Editor.ClpBrdDelete
; Purpose:    Clipboard delete opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.ClpBrdDelete, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pFocusedView
  .if xbx != NULL
    OCall xbx::EditorView.ClpBrdDelete
    .if eax != FALSE
      invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW   ;Redraw Views
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.ClpBrdCopy
; Purpose:    Clipboard copy opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.ClpBrdCopy, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pFocusedView
  .if xbx != NULL
    OCall xbx::EditorView.ClpBrdCopy
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.ClpBrdCut
; Purpose:    Clipboard cut opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.ClpBrdCut, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pFocusedView
  .if xbx != NULL
    OCall xbx::EditorView.ClpBrdCut
    .if eax != FALSE
      invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW   ;Redraw Views
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.ClpBrdPaste
; Purpose:    Clipboard paste opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Link:       https://msdn.microsoft.com/en-us/library/windows/desktop/ms649016(v=vs.85).aspx#_win32_Copying_Information_to_the_Clipboard
; Note:       CF_TEXT = Each line ends with a carriage return/linefeed (CR-LF) combination.
;             A null character signals the end of the data. Use this format for ANSI text.

Method Editor.ClpBrdPaste, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pFocusedView
  .if xbx != NULL
    OCall xbx::EditorView.ClpBrdPaste
    .if eax != FALSE
      invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW   ;Redraw Views
      OCall xbx::EditorView.CaretSet
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.CreateSelAction
; Purpose:    Create a new Selection ACTION.
; Arguments:  Arg1: Assocaiated action group.
; Return:     Nothing.
; Note:       Must be the first ACTION in the group. Since the ACTIONs are processed in reverse
;             order, the selection ACTION is the last processed.

Method Editor.CreateSelAction,, dActionGroup:DWORD

;  DbgText "Editor.CreateSelAction"
  mov xcx, pSelf
  OCall xcx::Editor.CursorsResetAll                     ;An edit ends the multiple cursors
  MemAlloc sizeof(ACTION)
  .if xax != NULL
    SetObject xcx
    m2m [xax].ACTION.dGroup, dActionGroup, edx
    mov [xax].ACTION.dAction, AAT_SELECTION              ;Note: no pEditorLine (union)
    mov xdx, [xcx].SelectionRange.pBegSelInfo
    .if xdx != NULL
      s2s [xax].ACTION.SelBegLocation, LOCATION ptr [xdx], xdx, xmm0
    .else
      mov [xax].ACTION.SelBegLocation.dCharIndex, 0
      mov [xax].ACTION.SelBegLocation.dLineIndex, 0
    .endif
    mov xdx, [xcx].SelectionRange.pEndSelInfo
    .if xdx != NULL
      s2s [xax].ACTION.SelEndLocation, LOCATION ptr [xdx], xdx, xmm0
    .else
      mov [xax].ACTION.SelEndLocation.dCharIndex, 0
      mov [xax].ACTION.SelEndLocation.dLineIndex, 0
    .endif
    OCall [xcx].Actions::ActionCollection.Insert, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  UrlEncodeAppend
; Purpose:    Write a character range as UTF-8 percent-encoded text to a buffer.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: Free characters in the destination buffer, including the ZTC.
;             Arg3: -> Source characters.
;             Arg4: Number of source characters.
; Return:     xax -> ZTC of the destination string.

UrlPutChr macro
  if sizeof(CHR) eq 2
    mov [xdi], ax
  else
    mov [xdi], al
  endif
  add xdi, sizeof(CHR)
  dec dDestFree
endm

UrlHexDigit macro
  add eax, '0'
  .if eax > '9'
    add eax, 'A' - '9' - 1
  .endif
endm

UrlEncodeAppend proc uses xbx xdi xsi pDest:POINTER, dDestFree:DWORD, pSrc:POINTER, dSrcChars:DWORD
  local pUtf8:POINTER, dUtf8Len:DWORD, dBufSize:DWORD

  mov xdi, pDest
  .if dDestFree != 0
    dec dDestFree                                       ;Reserve room for the ZTC
    .if dSrcChars != 0
      mov eax, dSrcChars
      lea eax, [4*eax + 4]
      mov dBufSize, eax
      MemAlloc eax
      .if xax != NULL
        mov pUtf8, xax
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        invoke WideCharToMultiByte, CP_UTF8, 0, pSrc, dSrcChars, pUtf8, dBufSize, NULL, NULL
      else
        invoke MemClone, pUtf8, pSrc, dSrcChars
        mov eax, dSrcChars
      endif
        mov dUtf8Len, eax
        mov xsi, pUtf8
        xor ebx, ebx
        .while ebx < dUtf8Len
          movzx eax, BYTE ptr [xsi + xbx]
          .if (eax >= 'A' && eax <= 'Z') || (eax >= 'a' && eax <= 'z') || \
              (eax >= '0' && eax <= '9') || eax == '-' || eax == '_' || eax == '.' || eax == '~'
            .break .if dDestFree < 1
            UrlPutChr
          .else
            .break .if dDestFree < 3
            mov ecx, eax                                ;Save the byte
            mov eax, '%'
            UrlPutChr
            mov eax, ecx
            shr eax, 4
            UrlHexDigit
            UrlPutChr
            mov eax, ecx
            and eax, 0Fh
            UrlHexDigit
            UrlPutChr
          .endif
          inc ebx
        .endw
        MemFree pUtf8
      .endif
    .endif
    m2z CHR ptr [xdi]
  .endif
  mov xax, xdi
  ret
UrlEncodeAppend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  OpenSelectionUrl
; Purpose:    Open a web page whose URL is a prefix followed by the URL encoded selection. The
;             selection may span several lines.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> URL prefix.
;             Arg3: Char that joins the lines: LF keeps the line breaks (DeepL Write), a blank
;                   makes one line of them (search query).
; Return:     Nothing.

URL_MAX_SRC_CHARS   equ   16384                         ;Longer selections are cut

OpenSelectionUrl proc uses xbx xdi xsi pEditor:$ObjPtr(Editor), pPrefix:PSTRING, dJoinChar:DWORD
  local dCount:DWORD, dFree:DWORD, dPrefixLen:DWORD, pUrl:POINTER, pDest:POINTER
  local dFirst:DWORD, dLast:DWORD, pText:POINTER

  mov xsi, pEditor
  mov xbx, [xsi].$Obj(Editor).SelectionRange.pBegSelInfo
  mov xdx, [xsi].$Obj(Editor).SelectionRange.pEndSelInfo
  .if xbx == NULL || xdx == NULL
    ret
  .endif
  m2m dFirst, [xbx].LOCATION.dLineIndex, eax
  m2m dLast, [xdx].LOCATION.dLineIndex, eax
  .if eax < dFirst                                      ;Selected upwards
    xchg eax, dFirst
    mov dLast, eax
  .endif

  ;Selected text of all lines, joined with LF
  invoke ScriptLineRangeText, xsi, dFirst, dLast, TRUE
  .if xax == NULL
    ret
  .endif
  mov pText, xax
  mov xdi, xax
  ;Lines joined with another char, line ends and trailing blanks counted
  xor ecx, ecx
  .while CHR ptr [xdi + sizeof(CHR)*xcx] != 0
    .if CHR ptr [xdi + sizeof(CHR)*xcx] == LF
      mov eax, dJoinChar
      mov CHR ptr [xdi + sizeof(CHR)*xcx], $SubReg(xax, sizeof(CHR))
    .endif
    inc ecx
  .endw
  .if ecx > URL_MAX_SRC_CHARS
    mov ecx, URL_MAX_SRC_CHARS
  .endif
  mov dCount, ecx
  .if ecx != 0
    mov dPrefixLen, $32($invoke(StrLength, pPrefix))
    ;Worst case: 3 UTF-8 bytes per char, each one encoded as "%XX" => 9 chars per char
    mov eax, dCount
    lea eax, [eax + 8*eax]
    add eax, dPrefixLen
    inc eax                                             ;ZTC
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add eax, eax                                        ;Chars => bytes
  endif
    invoke MStrNewFromStr, eax, pPrefix                 ;MStr sized for the complete URL
    .if xax != NULL
      mov pUrl, xax
      mov ecx, [xax - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dSize
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      shr ecx, 1                                        ;Bytes => chars
    endif
      sub ecx, dPrefixLen                               ;Free chars including the ZTC
      mov dFree, ecx
      mov ecx, dPrefixLen
      lea xax, [xax + xcx*sizeof(CHR)]
      mov pDest, xax                                    ;-> ZTC of the prefix
      invoke UrlEncodeAppend, pDest, dFree, pText, dCount ;xax -> ZTC
      mov xcx, pUrl
      sub xax, xcx
      add eax, sizeof(CHR)
      mov [xcx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed, eax
      invoke ShellExecute, [xsi].$Obj(Editor).hWnd, $OfsCStr("open"), pUrl, NULL, NULL, SW_SHOWNORMAL
      invoke MemBlockFree, pUrl
    .endif
  .endif
  MemFree pText
  ret
OpenSelectionUrl endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.DeepLWrite
; Purpose:    Open DeepL-Write web page for a correction of the selection (several lines too).
; Arguments:  None.
; Return:     Nothing.

Method Editor.DeepLWrite, uses xsi
  SetObject xsi
  invoke OpenSelectionUrl, xsi, $OfsCStr("https://www.deepl.com/en/write#en-GB/"), LF
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Done
; Purpose:    Finalize the Editor object.
; Arguments:  None.
; Return:     Nothing.

Method Editor.Done, uses xbx xdi xsi
  SetObject xsi

;  DbgText "Editor.Done"
  ;Destroy all lines
  OCall [xsi].Lines::Collection.Done

  ;Free resources
  mov xdi, [xsi].pOwner
  mov xbx, [xdi].$Obj(ClientWnd).pOwner
  OCall [xsi].Actions::ActionCollection.Done
  OCall [xsi].Snapper::Magnetism.Done
  OCall [xsi].Caption::EditorCaption.Done
  OCall [xsi].SplitV::NeoSplitter.Done
  OCall [xsi].SplitH::NeoSplitter.Done
  OCall [xsi].Displays::Collection.Done
  ACall xsi.Done

  ;Main menu update
  .if [xdi].$Obj(ClientWnd).dChildCount == 0              ;No more child windows ?
    OCall xbx::Application.ManageGuiCmds, 0
    invoke AppMenuSet, [xbx].$Obj(Application).hMenuInit
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFileStamp
; Purpose:    Get the last write time and the size of a file.
; Arguments:  Arg1: -> WIDE file name.
;             Arg2: -> FILESTAMP.
; Return:     eax = TRUE if succeeded, otherwise FALSE (e.g. the file does not exist).

GetFileStamp proc pFileName:PSTRINGW, pStamp:PFILESTAMP
  local FAD:WIN32_FILE_ATTRIBUTE_DATA

  invoke GetFileAttributesExW, pFileName, 0, addr FAD   ;0 = GetFileExInfoStandard
  .if eax != FALSE
    mov xcx, pStamp
    mov eax, FAD.ftLastWriteTime.dwLowDateTime
    mov [xcx].FILESTAMP.ftLastWrite.dwLowDateTime, eax
    mov eax, FAD.ftLastWriteTime.dwHighDateTime
    mov [xcx].FILESTAMP.ftLastWrite.dwHighDateTime, eax
    mov eax, FAD.nFileSizeLow
    mov [xcx].FILESTAMP.dSizeLow, eax
    mov eax, FAD.nFileSizeHigh
    mov [xcx].FILESTAMP.dSizeHigh, eax
    mov eax, TRUE
  .endif
  ret
GetFileStamp endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FileCheckChanged
; Purpose:    Check if the file was changed outside the Editor since it was loaded or saved.
; Arguments:  None.
; Return:     eax = TRUE if the file was changed, otherwise FALSE.
;             A file that no longer exists is not reported.

Method Editor.FileCheckChanged, uses xsi
  local Stamp:FILESTAMP

  SetObject xsi
  xor eax, eax
  .if [xsi].dStampValid != FALSE && [xsi].pFullFileName != NULL
    invoke GetFileStamp, [xsi].pFullFileName, addr Stamp
    .if eax != FALSE
      mov ecx, Stamp.ftLastWrite.dwLowDateTime
      xor ecx, [xsi].FileStamp.ftLastWrite.dwLowDateTime
      mov edx, Stamp.ftLastWrite.dwHighDateTime
      xor edx, [xsi].FileStamp.ftLastWrite.dwHighDateTime
      or ecx, edx
      mov edx, Stamp.dSizeLow
      xor edx, [xsi].FileStamp.dSizeLow
      or ecx, edx
      mov edx, Stamp.dSizeHigh
      xor edx, [xsi].FileStamp.dSizeHigh
      or ecx, edx
      xor eax, eax
      test ecx, ecx
      setnz al                                          ;Any difference => changed
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FileStampUpdate
; Purpose:    Remember the current version of the file on disk.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.FileStampUpdate, uses xsi
  SetObject xsi
  xor eax, eax
  .ifBitClr [xsi].dFlags, EDF_NEW_FILE
    .if [xsi].pFullFileName != NULL
      invoke GetFileStamp, [xsi].pFullFileName, addr [xsi].FileStamp
    .endif
  .endif
  mov [xsi].dStampValid, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FindStr
; Purpose:    Search a string from a starting location to an ending location.
;             Select it and update the stating location for the next search.
; Arguments:  Arg1: -> Search string.
;             Arg2: -> Starting LOCATION.
;             Arg3: -> Ending LOCATION.
;             Arg4: -> FINDDLGCHOICES.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.FindStr, uses xbx xdi xsi, pSrchStr:PSTRING, pSrchBeg:PLOCATION, pSrchEnd:PLOCATION, \
                                         pChoices:PFINDDLGCHOICES
  local dRetVal:DWORD
  local dCurLineIndex:DWORD, dStartCharIndex:DWORD, dSrchLength:DWORD, dMatchIndex:DWORD
  local pCode:POINTER, dRxFrom:DWORD, dRxTo:DWORD, dRxLast:DWORD

  SetObject xsi
  mov dRetVal, FALSE
  OCall xsi.SelectionResetAll
  FindLog "reset"
  mov dSrchLength, $32($invoke(StrLength, pSrchStr))
  .if eax == 0
    jmp @@Exit                                          ;Nothing to search for
  .endif

  mov xdi, pChoices

  ;Regular expression (ADE_Regex.inc): line by line, in both directions
  .ifBitSet [xdi].FINDDLGCHOICES.dOptions, FDO_USE_REGEX
    invoke RxCompile, pSrchStr, [xdi].FINDDLGCHOICES.dOptions
    .if xax == NULL
      jmp @@Exit                                        ;Invalid pattern
    .endif
    mov pCode, xax
    mov xbx, pSrchBeg
    mov eax, [xbx].LOCATION.dLineIndex
    .if eax >= [xsi].Lines.dCount
      jmp @@Exit
    .endif
    mov dCurLineIndex, eax
    m2m dStartCharIndex, [xbx].LOCATION.dCharIndex, eax
    .while TRUE
      OCall [xsi].Lines::Collection.ItemAt, dCurLineIndex
      mov xbx, xax                                      ;xbx -> current EditorLine
      mov eax, dStartCharIndex
      .if eax > [xbx].$Obj(EditorLine).dLength
        m2m dStartCharIndex, [xbx].$Obj(EditorLine).dLength, eax
      .endif
      mov xax, pSrchEnd
      .if [xdi].FINDDLGCHOICES.dDirection == FDD_UP
        ;[End char on the end line or 0, start char): the last match
        mov dRxFrom, 0
        mov ecx, [xax].LOCATION.dLineIndex
        .if ecx == dCurLineIndex
          m2m dRxFrom, [xax].LOCATION.dCharIndex, ecx
        .endif
        m2m dRxTo, dStartCharIndex, ecx
        mov dRxLast, TRUE
      .else
        ;[start char, end char on the end line or line end): the first match
        m2m dRxFrom, dStartCharIndex, ecx
        m2m dRxTo, [xbx].$Obj(EditorLine).dLength, ecx
        mov ecx, [xax].LOCATION.dLineIndex
        .if ecx == dCurLineIndex
          mov ecx, [xax].LOCATION.dCharIndex
          .if ecx < dRxTo
            mov dRxTo, ecx
          .endif
        .endif
        mov dRxLast, FALSE
      .endif
      mov eax, dRxFrom
      .if eax <= dRxTo
        invoke RxFindInLine, pCode, [xbx].$Obj(EditorLine).pBuffer, dRxFrom, dRxTo, dRxLast
        .if SDWORD ptr eax >= 0
          mov dSrchLength, ecx                          ;Length of this match
          mov ecx, eax
          mov xax, [xbx].$Obj(EditorLine).pBuffer
          lea xax, [xax + sizeof(CHR)*xcx]              ;xax -> match, xbx -> EditorLine
          jmp @@Found
        .endif
      .endif
      ;Next line
      invoke FindAbortCheck                             ;Esc pressed => abort the search
      .break .if eax != FALSE
      mov xax, pSrchEnd
      mov ecx, [xax].LOCATION.dLineIndex
      .break .if ecx == dCurLineIndex                   ;End line done
      .if [xdi].FINDDLGCHOICES.dDirection == FDD_UP
        .break .if dCurLineIndex == 0
        dec dCurLineIndex
        mov dStartCharIndex, -1                         ;=> line length
      .else
        inc dCurLineIndex
        mov eax, dCurLineIndex
        .break .if eax >= [xsi].Lines.dCount
        mov dStartCharIndex, 0
      .endif
    .endw
    jmp @@Exit
  .endif

  .if [xdi].FINDDLGCHOICES.dDirection == FDD_DOWN || [xdi].FINDDLGCHOICES.dDirection == FDD_ALL
    ;Direction: FDD_DOWN or FDD_ALL
    mov xbx, pSrchBeg
    mov edx, [xbx].LOCATION.dLineIndex
    .if edx >= [xsi].Lines.dCount
      jmp @@Exit
    .endif
    OCall [xsi].Lines::Collection.ItemAt, edx
    mov ecx, [xbx].LOCATION.dCharIndex
    mov edx, [xax].$Obj(EditorLine).dLength
    .if ecx > edx
      mov ecx, edx
    .endif
    mov dStartCharIndex, ecx
    m2m dCurLineIndex, [xbx].LOCATION.dLineIndex, edx

    ;Start searching line by line and break if a match is found
    .while TRUE
      ;Check if the current line is the last
      mov xbx, xax                                      ;xbx -> current EditorLine
      mov xax, pSrchEnd
      mov edx, [xax].LOCATION.dLineIndex
      .if edx != dCurLineIndex
        ;  |----|ABCDEFGHIJK|                           !Ending line => up to the last line char
        ;  0    A           dLength
        mov edx, [xbx].$Obj(EditorLine).dLength
      .else
        ;  |----|ABCDEF|----|                           Ending line => up to the last search char
        ;  0    A     End   dLength
        mov edx, [xax].LOCATION.dCharIndex              ;Last search character
      .endif
      sub edx, dStartCharIndex
      mov xcx, [xbx].$Obj(EditorLine).pBuffer
      mov eax, dStartCharIndex
      lea xcx, [xcx + sizeof(CHR)*xax]

      .ifBitSet [xdi].FINDDLGCHOICES.dOptions, FDO_MATCH_CASE
        invoke StrCCPos, xcx, edx, pSrchStr, dSrchLength
      .else
        invoke StrCCIPos, xcx, edx, pSrchStr, dSrchLength
      .endif

      .if xax != NULL
        .break .if !([xdi].FINDDLGCHOICES.dOptions & FDO_WHOLE_WORD)  ;Match found =>
                                                                      ;break if not whole Word
        ;FDO_WHOLE_WORD => Check the end
        mov ecx, dSrchLength
        movzx edx, CHR ptr [xax + xcx*sizeof(CHR)]
        GetCharType edx, ecx
        .if !(ecx & CHR_WORD)
          ;Check the begin
          .break .if xax == [xbx].$Obj(EditorLine).pBuffer  ;First char is at buffer begin
          movzx edx, CHR ptr [xax - sizeof(CHR)]
          GetCharType edx, ecx
          .break .if !(ecx & CHR_WORD)
        .endif
        ;Not a whole word => continue in the same line after this position
        sub xax, [xbx].$Obj(EditorLine).pBuffer
      if sizeof(CHR) eq 2
        shr eax, 1
      endif
        inc eax
        mov dStartCharIndex, eax
        mov xax, xbx                                    ;xax -> current EditorLine
        .continue
      .endif

      ;Check exit condition
      invoke FindAbortCheck                             ;Esc pressed => abort the search
      .if eax != FALSE
        xor eax, eax
        .break
      .endif
      xor eax, eax
      mov xcx, pSrchEnd
      mov edx, [xcx].LOCATION.dLineIndex
      .break .if edx == dCurLineIndex                   ;Last line => break
      ;Move to next EditorLine
      inc dCurLineIndex
      mov edx, dCurLineIndex
      .break .if edx >= [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, edx

      mov dStartCharIndex, 0
    .endw

  .else
    ;Direction: FDD_UP
    mov xbx, pSrchBeg
    mov edx, [xbx].LOCATION.dLineIndex
    .if edx >= [xsi].Lines.dCount
      jmp @@Exit
    .endif
    OCall [xsi].Lines::Collection.ItemAt, edx
    mov ecx, [xbx].LOCATION.dCharIndex
    mov edx, [xax].$Obj(EditorLine).dLength
    .if ecx > edx
      mov ecx, edx
    .endif
    mov dStartCharIndex, ecx
    m2m dCurLineIndex, [xbx].LOCATION.dLineIndex, edx

    ;Start searching line by line and break if a match is found
    .while TRUE
      ;Check if the current line is the first
      mov xbx, xax                                      ;xbx -> current EditorLine
      mov xax, pSrchEnd
      mov edx, [xax].LOCATION.dLineIndex
      .if edx != dCurLineIndex
        ;  |ABCDEFGHIJK|----|                           !Begin line => up to the first line char
        ;  0           A    dLength
        mov edx, dStartCharIndex
        mov xcx, [xbx].$Obj(EditorLine).pBuffer
      .else
        ;  |----|ABCDEF|----|                           Begin line => up to the last search char
        ;  0   End     A    dLength
        mov edx, dStartCharIndex
        mov eax, [xax].LOCATION.dCharIndex              ;End
        sub edx, eax
        mov xcx, [xbx].$Obj(EditorLine).pBuffer
        lea xcx, [xcx + sizeof(CHR)*xax]
      .endif

      .ifBitSet [xdi].FINDDLGCHOICES.dOptions, FDO_MATCH_CASE
        invoke StrRCCPos, xcx, edx, pSrchStr, dSrchLength
      .else
        invoke StrRCCIPos, xcx, edx, pSrchStr, dSrchLength
      .endif

      .if xax != NULL
        .break .if !([xdi].FINDDLGCHOICES.dOptions & FDO_WHOLE_WORD)  ;Match found =>
                                                                      ;break if not whole Word

        ;FDO_WHOLE_WORD => Check the end
        mov ecx, dSrchLength
        movzx edx, CHR ptr [xax + xcx*sizeof(CHR)]
        GetCharType edx, ecx
        .if !(ecx & CHR_WORD)
          ;Check the begin
          .break .if xax == [xbx].$Obj(EditorLine).pBuffer  ;First char is at buffer begin
          movzx edx, CHR ptr [xax - sizeof(CHR)]
          GetCharType edx, ecx
          .break .if !(ecx & CHR_WORD)
        .endif
        ;Not a whole word => continue in the same line before this position
        sub xax, [xbx].$Obj(EditorLine).pBuffer
      if sizeof(CHR) eq 2
        shr eax, 1
      endif
        add eax, dSrchLength
        dec eax                                         ;Matches must start before this one
        mov dStartCharIndex, eax
        mov xax, xbx                                    ;xax -> current EditorLine
        .continue
      .endif

      ;Check exit condition
      invoke FindAbortCheck                             ;Esc pressed => abort the search
      .if eax != FALSE
        xor eax, eax
        .break
      .endif
      xor eax, eax
      mov xcx, pSrchEnd
      mov edx, [xcx].LOCATION.dLineIndex
      .break .if edx == dCurLineIndex                   ;Last line => break
      ;Move to prev EditorLine
      dec dCurLineIndex
      mov edx, dCurLineIndex
      .break .if edx >= [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, edx

      m2m dStartCharIndex, [xax].$Obj(EditorLine).dLength, edx
    .endw
  .endif

@@Found:
  .if xax != NULL
    ;Select the match
    sub xax, [xbx].$Obj(EditorLine).pBuffer
  if sizeof(CHR) eq 2
    shr eax, 1
  endif
    mov dMatchIndex, eax                                ;No push/pop: keeps the 64-bit stack aligned
    FindLog "scan", dCurLineIndex
    OCall xsi.FoldReveal, dCurLineIndex                 ;Expand collapsed blocks hiding the match
    FindLog "fold"
    mov eax, dMatchIndex
    mov edx, dCurLineIndex
    mov [xsi].SelectionFst.LOCATION.dLineIndex, edx
    mov [xsi].SelectionLst.LOCATION.dLineIndex, edx
    mov [xsi].SelectionFst.LOCATION.dCharIndex, eax
    add eax, dSrchLength
    mov [xsi].SelectionLst.LOCATION.dCharIndex, eax
    OCall xsi.SelectionSet
    FindLog "sel"

    ;Set the caret at the end of the selection
    mov xcx, [xsi].pFocusedView
    .if xcx != NULL
      s2s [xcx].$Obj(EditorView).CaretLocation, [xsi].SelectionLst, xax, xax
      OCall xcx::EditorView.CaretSet

      ;Bring the match in view (vertically and horizontally)
      mov xcx, [xsi].pFocusedView
      OCall xcx::EditorView.ScrollCaretInViewTop
      mov xcx, [xsi].pFocusedView
      OCall xcx::EditorView.ScrollCaretInViewBottom
      mov xcx, [xsi].pFocusedView
      OCall xcx::EditorView.ScrollCaretInViewLeft
      mov xcx, [xsi].pFocusedView
      OCall xcx::EditorView.ScrollCaretInViewRight
      mov xcx, [xsi].pFocusedView
      OCall xcx::EditorView.CaretSet
    .endif

    FindLog "caret"
    ;Update start information for next search
    mov xax, pSrchBeg
    m2m [xax].LOCATION.dLineIndex, dCurLineIndex, edx
    .if [xdi].FINDDLGCHOICES.dDirection == FDD_DOWN || [xdi].FINDDLGCHOICES.dDirection == FDD_ALL
      mov ecx, [xsi].SelectionLst.dCharIndex
    .else
      mov ecx, [xsi].SelectionFst.dCharIndex
    .endif
    mov [xax].LOCATION.dCharIndex, ecx

    mov dRetVal, TRUE

  .endif

@@Exit:
  FindLog "exit"
  mov eax, dRetVal
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.HilitedWordReset
; Purpose:    Reset the Hilited Word.
; Arguments:  None.
; Return:     Nothing.

Method Editor.HilitedWordReset
  SetObject xcx
  mov [xcx].pHilitedWord, NULL
  mov [xcx].dHilitedLen, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.InformDeletionOf
; Purpose:    Inform all Views that a specific line was deleted.
; Arguments:  Arg1: Line index.
; Return:     Nothing.

Method Editor.InformDeletionOf, uses xbx xsi, dLineIndex:DWORD
  SetObject xsi
  .ColForEach [xsi].Displays, ebx
    OCall xax::EditorDisplay.InformDeletionOf, dLineIndex
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.InformInsertionOf
; Purpose:    Inform all Views that a specific line was inserted.
; Arguments:  Arg1: Line index.
; Return:     Nothing.

Method Editor.InformInsertionOf, uses xbx xsi, dLineIndex:DWORD
  SetObject xsi
  .ColForEach [xsi].Displays, ebx
    OCall xax::EditorDisplay.InformInsertionOf, dLineIndex
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.CursorsResetAll
; Purpose:    Remove the additional text insertion cursors of all EditorViews.
; Arguments:  None.
; Return:     Nothing.

Method Editor.CursorsResetAll, uses xbx xsi
  SetObject xsi
  .ColForEach [xsi].Displays, ebx
    OCall [xax].$Obj(EditorDisplay).View::EditorView.CursorsReset
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Init
; Purpose:    Initialize the Editor object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> EditorResources.
;             Arg2: -> WIDE full file name string.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       This method creates a hidden MDI window that needs to be shown using ShowWindow.

Method Editor.Init, uses xbx xdi xsi, pOwner:POINTER, pResources:$ObjPtr(EditorResources), pFileName:PSTRINGW
  local cBuffer[MAX_PATH]:CHR, dStyle:DWORD

  SetObject xsi
  ACall xsi.Init, pOwner                                ;hWnd is set in WndProc
  m2m [xsi].pResources, pResources, xax
  OCall [xsi].Lines::Collection.Init, xsi, 100, 100, COL_MAX_CAPACITY

  mov xdi, pOwner                                       ;xdi -> ClientWnd
  .if pFileName == NULL
    BitSet [xsi].dFlags, EDF_NEW_FILE or EDF_DIRTY
    mov [xsi].Actions.dSaveIndex, -1                    ;Never saved => stays dirty
    mov xax, pResources
    m2m [xsi].dLineTermination, [xax].$Obj(EditorResources).dLineTermination, ecx
    ;Insert an empty line
    OCall xsi.LineNew, 0, -1, 0
    mov [xsi].dMaxLineCharCount, 0
    inc [xsi].dVisLineCount

    inc [xdi].$Obj(ClientWnd).dUnnamedCount
    lea xbx, cBuffer
    WriteFW xbx, "Unnamed ¦UD", [xdi].$Obj(ClientWnd).dUnnamedCount
    lea xcx, cBuffer
  .else
    OCall xsi.Open, pFileName
    .if eax != TRUE                                     ;FALSE = failed, -1 = delegated to the OS
      ExitMethod
    .endif
    mov xcx, pFileName
  .endif
  mov [xsi].pFullFileName, $invoke(StrNewW, xcx)
  OCall xsi.FileStampUpdate                             ;Remember the file version (not for new files)
  invoke BmApplyToEditor, xsi                           ;Bookmarks of this file

  ;Check if the avtive window is maximized
  mov xcx, pOwner                                       ;-> ClientWnd
  mov dStyle, 0
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax != 0
    invoke IsZoomed, xax
    .if eax != FALSE
      mov dStyle, WS_MAXIMIZE
      ;The new Editor is created maximized, hidden here and shown by the caller. The client is
      ;  frozen for all these steps and drawn once when the message loop runs again (no flicker).
      invoke CwFreeze, pOwner, 0
      .if eax != FALSE
        mov xcx, pOwner
        inc [xcx].$Obj(ClientWnd).dThawPending
        invoke SetTimer, [xcx].$Obj(ClientWnd).hWnd, CW_THAW_TIMER, 1, NULL
      .endif
    .endif
  .endif

  invoke CreateMDIWindowW, offset szEditorClassName, [xsi].pFullFileName, dStyle, \
                           CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                           [xdi].$Obj(ClientWnd).hWnd, hInstance, pSelf
  .if xax != NULL
    invoke ShowWindow, [xsi].hWnd, SW_HIDE              ;Short flicker but acceptable
    .if [xdi].$Obj(ClientWnd).dChildCount == 1          ;First child window ?
      mov xbx, [xdi].$Obj(ClientWnd).pOwner             ;xbx -> Application
      invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_CANCELMODE, 0, 0 ;Close any opened submenu
      invoke AppMenuSet, [xbx].$Obj(Application).hMenuChild
      OCall xbx::Application.ManageGuiCmds, [xsi].hWnd
    .endif
    OCall xsi.ManageEditCmds

    OCall [xsi].Displays::Collection.ItemAt, 0
    invoke SetFocus, [xax].$Obj(EditorDisplay).View.hWnd
    mov eax, TRUE
  .else
    DbgApiError
    invoke AppMsgBox, [xdi].$Obj(Application).hWnd, MSG_EDITOR_CREATE, NULL, MB_OK or MB_ICONERROR
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.InternetSearch
; Purpose:    Open Google web page for a search of the line selection.
; Arguments:  None.
; Return:     Nothing.

Method Editor.InternetSearch, uses xsi
  SetObject xsi
  invoke OpenSelectionUrl, xsi, $OfsCStr("https://www.google.com/search?q="), " "
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.LineNew
; Purpose:    Create a new EditorLine and adds it to the end.
; Arguments:  Arg1: Character buffer size not including the ZTC.
;             Arg2: Line index where to insert. -1 to insert at the end.
;             Arg2: ActionGroup. If 0, no ACTION will be logged.
; Return:     xax -> EditorLine or NULL if failed.

Method Editor.LineNew, uses xdi xsi, dCharCapacity:DWORD, dLineIndex:DWORD, dActionGroup:DWORD
  SetObject xsi
  mov [xsi].dFoldsDirty, TRUE                           ;Re-detect folds
  New EditorLine
  .if xax != NULL
    mov xdi, xax
    OCall xdi::EditorLine.Init, xsi
    OCall xdi::EditorLine.BufferResize, dCharCapacity
    .if xax == NULL
      Destroy xdi
      xor eax, eax
    .else
      ;Keep track of the change
      mov eax, [xsi].Lines.dCount
      .if dLineIndex > eax
        mov dLineIndex, eax
      .endif
      .if dActionGroup != 0
        MemAlloc sizeof(ACTION)
        .if xax != NULL
          mov [xax].ACTION.dAction, AAT_INSERTLINE
          m2m [xax].ACTION.dGroup, dActionGroup, ecx
          mov [xax].ACTION.pEditorLine, xdi
          mov [xax].ACTION.dOwnsLine, FALSE             ;The line is in control of the editor
          m2m [xax].ACTION.dLineIndex, dLineIndex, edx
          SetActionState xax, xdi
          OCall [xsi].Actions::ActionCollection.Insert, xax
        .endif
      .endif
      OCall [xsi].Lines::Collection.InsertAt, dLineIndex, xdi
      mov [xsi].dVisCountsDirty, TRUE                   ;Visible line indices changed
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Load
; Purpose:    Load and initialize the streamable instance from a stream object. Descendant objects
;             should redefine this method and load new members.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method Editor.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  local pCaption:PSTRING, WP:WINDOWPLACEMENT

  SetObject xsi
  mov xbx, pDeserInfo
  ACall xsi.Load, pStream, pDeserInfo                   ;WinPrimer returns the previous hWnd
  mov xdi, xax

  mov pCaption, $OCall(pStream::Stream.StrRead)
  OCall xsi.Init, [xsi].pOwner, NULL, pCaption
  invoke StrDispose, pCaption
  OCall [xbx].DESER_INFO.pDesLUT::DesLUT.Insert, xdi, [xsi].hWnd
  OCall pStream::Stream.BinRead, addr WP, sizeof WP
  invoke SetWindowPlacement, [xsi].hWnd, addr WP
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.ManageEditCmds
; Purpose:    Set the state of the Edit related buttons and menu items like the
;             cut, copy & paste clipboard buttons.
; Arguments:  None.
; Return:     Nothing.

Method Editor.ManageEditCmds, uses xbx xdi xsi
  local hCurrentMenu:HMENU, dActivate:DWORD

  SetObject xsi
  ;The toolbar and the menus show the state of the active Editor only. Many callers work on any
  ;  Editor (SelectionSet, Undo history load, Find in hidden Editors, workspace load); a background
  ;  Editor must not overwrite the state of the active one. While WM_MDIACTIVATE is sent, the MDI
  ;  client already reports the new child as active.
  mov xcx, [xsi].pOwner
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax != [xsi].hWnd
    ExitMethod
  .endif
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(ClientWnd).pOwner
  mov hCurrentMenu, $invoke(AppMenuGet)   ;Get the current menu
  .if [xsi].SelectionRange.pBegSelInfo == NULL || [xsi].SelectionRange.pEndSelInfo == NULL
    ;No selection
    lea xbx, [xdi].$Obj(Application).TbEdit
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_CUT, FALSE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COPY, FALSE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_DELETE, FALSE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_INDENT, FALSE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_OUTDENT, FALSE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COMMENT, FALSE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNCOMMENT, FALSE
    mov xbx, hCurrentMenu
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_DELETE, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_INDENT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_OUTDENT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_COMMENT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_UNCOMMENT, MF_BYCOMMAND or MF_GRAYED
    mov xbx, [xdi].$Obj(Application).hMenuContextEditor
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_DELETE, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_INETSEARCH, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_DEEPLWRITE, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_INDENT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_OUTDENT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_COMMENT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_UNCOMMENT, MF_BYCOMMAND or MF_GRAYED
  .else
    lea xbx, [xdi].$Obj(Application).TbEdit
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_CUT, TRUE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COPY, TRUE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_DELETE, TRUE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_INDENT, TRUE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_OUTDENT, TRUE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COMMENT, TRUE
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNCOMMENT, TRUE
    mov xbx, hCurrentMenu
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_DELETE, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_INDENT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_OUTDENT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_COMMENT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_UNCOMMENT, MF_BYCOMMAND or MF_ENABLED
    mov xbx, $ObjTmpl(Application).hMenuContextEditor
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_DELETE, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_INETSEARCH, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_DEEPLWRITE, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_INDENT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_OUTDENT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_COMMENT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_UNCOMMENT, MF_BYCOMMAND or MF_ENABLED
  .endif

  ;Paste command
  mov dActivate, FALSE
  .if $invoke(IsClipboardFormatAvailable, CF_TEXT)
    mov dActivate, TRUE
  .else
    .if $invoke(IsClipboardFormatAvailable, CF_UNICODETEXT)
      mov dActivate, TRUE
    .endif
  .endif

  lea xbx, [xdi].$Obj(Application).TbEdit
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_PASTE, dActivate
  .if dActivate
    mov ebx, MF_BYCOMMAND or MF_ENABLED
  .else
    mov ebx, MF_BYCOMMAND or MF_GRAYED
  .endif
  invoke EnableMenuItem, hCurrentMenu, IDM_EDIT_PASTE, ebx
  invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_PASTE, ebx

  .if [xsi].Actions.dActionIndex == 0
    lea xbx, [xdi].$Obj(Application).TbEdit
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNDO, FALSE
    invoke EnableMenuItem, hCurrentMenu, IDM_EDIT_UNDO, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_UNDO, MF_BYCOMMAND or MF_GRAYED
  .else
    lea xbx, [xdi].$Obj(Application).TbEdit
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNDO, TRUE
    invoke EnableMenuItem, hCurrentMenu, IDM_EDIT_UNDO, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_UNDO, MF_BYCOMMAND or MF_ENABLED
  .endif

  mov edx, [xsi].Actions.dActionIndex
  .if edx < [xsi].Actions.dCount
    lea xbx, [xdi].$Obj(Application).TbEdit
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_REDO, TRUE
    invoke EnableMenuItem, hCurrentMenu, IDM_EDIT_REDO, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_REDO, MF_BYCOMMAND or MF_ENABLED
  .else
    lea xbx, [xdi].$Obj(Application).TbEdit
    invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_REDO, FALSE
    invoke EnableMenuItem, hCurrentMenu, IDM_EDIT_REDO, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_REDO, MF_BYCOMMAND or MF_GRAYED
  .endif

  lea xbx, [xdi].$Obj(Application).TbEdit
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_FIND, TRUE
  invoke EnableMenuItem, hCurrentMenu, IDM_EDIT_FIND, MF_BYCOMMAND or MF_ENABLED
  invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_FIND, MF_BYCOMMAND or MF_ENABLED
  ;Grayed by Application.ManageGuiCmds when the last editor was closed
  invoke EnableMenuItem, [xdi].$Obj(Application).hMenuContextEditor, IDM_EDIT_SELECTALL, MF_BYCOMMAND or MF_ENABLED
  OCall [xsi].Caption::EditorCaption.BarState           ;Toolbar in the caption
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnClose
; Purpose:    Event procedure for WM_CLOSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnClose, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
;  DbgText "Editor.OnClose"
  invoke BmEditorSync, xsi                              ;Keep the bookmark lines of this file
  OCall xsi.Save
  .if eax == IDCANCEL
    xor eax, eax
  .else
    invoke DefMDIChildProc, [xsi].hWnd, WM_CLOSE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnClose
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ClientRect:RECT

  ANNOTATION use:wParam lParam

  SetObject xsi
;  DbgText "Editor.OnCreate"

  OCall [xsi].Displays::Collection.Init, xsi, 2, 2, COL_MAX_CAPACITY
  invoke GetClientRect, [xsi].hWnd, addr ClientRect

  ;Create a EditorDisplay instance
  New EditorDisplay
  .if xax != NULL
    mov xbx, xax
    OCall [xsi].Displays::Collection.Insert, xbx
    OCall xbx::EditorDisplay.Init, xsi, addr ClientRect, [xsi].pResources
  .endif
  OCall [xsi].Caption::EditorCaption.Create, xsi        ;ADE_EditorCaption.inc
  OCall xsi.SplitInit                                   ;Splitter bars, hidden (ADE_EditorSplit.inc)

  ;Install Magnetism
  OCall [xsi].Snapper::Magnetism.Init, xsi, [xsi].hWnd, 10

  OCall [xsi].Actions::ActionCollection.Init, xsi, 100, 100, COL_MAX_CAPACITY

  invoke DefWindowProc, [xsi].hWnd, WM_CREATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnEnterSizeMove
; Purpose:    Event procedure for WM_ENTERSIZEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnEnterSizeMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "Editor.OnEnterSizeMove"
  SetObject xsi
  .ColForEach [xsi].Displays, ebx
    OCall [xax].$Obj(EditorDisplay).View::EditorView.CaretHide
  .ColNext
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnExitSizeMove
; Purpose:    Event procedure for WM_EXITSIZEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnExitSizeMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "Editor.OnExitSizeMove"
  SetObject xsi
  .ColForEach [xsi].Displays, ebx
    OCall [xax].$Obj(EditorDisplay).View::EditorView.CaretShow
  .ColNext
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnSetFocus,, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "Editor.OnSetFocus"
  SetObject xcx
  mov xax, [xcx].pFocusedView
  .if xax != NULL
    invoke SetFocus, [xax].$Obj(EditorView).hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter. wParam = SIZE_xxx
;             Arg2: Second message parameter. lParam = POINTS containing client area size.
; Return:     eax = Zero if handled.

Method Editor.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  local ClientSize:POINT

  ANNOTATION use:wParam lParam

;  DbgText "Editor.OnSize"
  SetObject xsi
  .if wParam != SIZE_MINIMIZED && lParam != 0           ;x = 0 & y = 0
    .if [xsi].Displays.dCount != 0
      OCall xsi.SplitLayout                             ;Position the panes (ADE_EditorSplit.inc)
    .endif
  .endif
  .if wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED
    invoke EcTipHide                                    ;Tooltip of the minimized Editor
    invoke AppFrameThemeRequest                         ;Maximized or restored: frame theme
  .endif
  invoke DefMDIChildProc, [xsi].hWnd, WM_SIZE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  IsUtf16LeText
; Purpose:    Check if data without BOM is UTF-16 LE text. ANSI and UTF-8 text contains no NUL bytes,
;             while UTF-16 LE text has a NUL high byte for each ASCII char (odd offsets).
; Arguments:  Arg1: -> Data.
;             Arg2: Data size in bytes.
; Return:     eax = TRUE if the data looks like UTF-16 LE, otherwise FALSE.

IsUtf16LeText proc uses xbx xdi pData:POINTER, dSize:DWORD
  mov eax, dSize
  .if eax < 2 || eax & 1                                ;UTF-16 data has an even size
    xor eax, eax
    ret
  .endif
  .if eax > 4096                                        ;The begin is sufficient
    mov eax, 4096
  .endif
  mov xcx, pData
  xor edx, edx                                          ;Index
  xor ebx, ebx                                          ;NULs at even offsets
  xor edi, edi                                          ;NULs at odd offsets
  .while edx < eax
    .if BYTE ptr [xcx + xdx] == 0
      inc ebx
    .endif
    .if BYTE ptr [xcx + xdx + 1] == 0
      inc edi
    .endif
    add edx, 2
  .endw
  xor eax, eax
  .if edi != 0 && edi > ebx
    inc eax
  .endif
  ret
IsUtf16LeText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsBinaryData
; Purpose:    Check if data without BOM (and not UTF-16 LE) is binary. ANSI and UTF-8 text contain
;             no NUL bytes.
; Arguments:  Arg1: -> Data.
;             Arg2: Data size in bytes.
; Return:     eax = TRUE if a NUL byte is found in the first 4096 bytes, otherwise FALSE.

IsBinaryData proc pData:POINTER, dSize:DWORD
  mov eax, dSize
  .if eax > 4096                                        ;The begin is sufficient
    mov eax, 4096
  .endif
  mov xcx, pData
  xor edx, edx
  .while edx < eax
    .if BYTE ptr [xcx + xdx] == 0
      mov eax, TRUE
      ret
    .endif
    inc edx
  .endw
  xor eax, eax
  ret
IsBinaryData endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeIsBinaryFile
; Purpose:    Check if a file holds binary data (icon, bitmap, executable, ...). Only the first 4 KB
;             are read.
; Arguments:  Arg1: -> File name (environment variables are expanded).
; Return:     eax = TRUE if the file is binary, FALSE if it is text or can not be read.
; Note:       Data with an UTF-8 or UTF-16 LE BOM is text. UTF-16 LE text has no NUL chars, while the
;             headers of icons, bitmaps and executables contain them. IsUtf16LeText alone is not
;             sufficient, it can take an icon header for UTF-16 text.

AdeIsBinaryFile proc uses xbx xdi pFileName:PSTRING
  local pExpName:PSTRING, hFile:HANDLE, dBytesRead:DWORD

  xor ebx, ebx                                          ;Return value
  mov pExpName, $invoke(CreateExpFullFileName, pFileName)
  .if xax != NULL
    invoke CreateFile, pExpName, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE, NULL, \
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
    .if xax != INVALID_HANDLE_VALUE
      mov hFile, xax
      MemAlloc 4096
      .if xax != NULL
        mov xdi, xax
        mov dBytesRead, 0
        invoke ReadFile, hFile, xdi, 4096, addr dBytesRead, NULL
        .if eax != FALSE && dBytesRead >= 2
          .if WORD ptr [xdi] != 0FEFFh && WORD ptr [xdi] != 0BBEFh  ;No BOM
            invoke IsBinaryData, xdi, dBytesRead
            .if eax != FALSE
              inc ebx                                   ;NULs => binary, if it is not UTF-16 LE
              invoke IsUtf16LeText, xdi, dBytesRead
              .if eax != FALSE
                xor ebx, ebx
                mov ecx, dBytesRead                     ;Even size, checked by IsUtf16LeText
                xor edx, edx
                .while edx < ecx
                  .if WORD ptr [xdi + xdx] == 0         ;NUL char => no text
                    mov ebx, TRUE
                    .break
                  .endif
                  add edx, 2
                .endw
              .endif
            .endif
          .endif
        .endif
        MemFree xdi
      .endif
      invoke CloseHandle, hFile
    .endif
    invoke StrDispose, pExpName
  .endif
  mov eax, ebx
  ret
AdeIsBinaryFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsUtf8Text
; Purpose:    Check if 8 bit data without BOM is UTF-8: it has at least one multi-byte sequence and
;             all sequences are valid (2..4 bytes, no overlong 2 byte forms).
; Arguments:  Arg1: -> Data.
;             Arg2: Data size in bytes.
; Return:     eax = TRUE if the data is UTF-8 with non-ASCII chars, FALSE if it is pure ASCII or
;                   not valid UTF-8 (=> ANSI).

IsUtf8Text proc uses xbx xdi xsi pData:POINTER, dSize:DWORD
  mov xsi, pData
  mov edi, dSize
  xor ebx, ebx                                          ;Multi-byte sequences found
  xor edx, edx                                          ;Index
  .while edx < edi
    movzx eax, BYTE ptr [xsi + xdx]
    .if eax < 80h
      inc edx
      .continue
    .endif
    .if eax >= 0C2h && eax <= 0DFh
      mov ecx, 1
    .elseif eax >= 0E0h && eax <= 0EFh
      mov ecx, 2
    .elseif eax >= 0F0h && eax <= 0F4h
      mov ecx, 3
    .else
      xor eax, eax                                      ;Invalid lead byte
      ret
    .endif
    inc edx
    .while ecx != 0
      .if edx >= edi
        xor eax, eax                                    ;Truncated sequence
        ret
      .endif
      movzx eax, BYTE ptr [xsi + xdx]
      and eax, 0C0h
      .if eax != 80h
        xor eax, eax                                    ;No continuation byte
        ret
      .endif
      inc edx
      dec ecx
    .endw
    inc ebx
  .endw
  xor eax, eax
  .if ebx != 0
    inc eax
  .endif
  ret
IsUtf8Text endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HasNonAsciiChars
; Purpose:    Check if 8 bit data has bytes above 7Fh.
; Arguments:  Arg1: -> Data.
;             Arg2: Data size in bytes.
; Return:     eax = TRUE if at least one byte is >= 80h, FALSE if the data is pure ASCII.

HasNonAsciiChars proc pData:POINTER, dSize:DWORD
  mov xcx, pData
  mov eax, dSize
  xor edx, edx                                          ;Index
  .while edx < eax
    .if BYTE ptr [xcx + xdx] >= 80h
      mov eax, TRUE
      ret
    .endif
    inc edx
  .endw
  xor eax, eax
  ret
HasNonAsciiChars endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Open
; Purpose:    Open a code file.
; Arguments:  Arg1: -> FullFileName.
; Return:     eax = TRUE if succeeded, FALSE if failed, -1 if the file was delegated to the OS.
; Note:       Statusbar is updated when the new child window is activated.

Method Editor.Open, uses xbx xdi xsi, pFullFileName:PSTRINGW
  local hFile:HANDLE, dFileSize:DWORD, dBytesRead:DWORD, pFileBuffer:POINTER, pDataBegin:POINTER
  local dFileLineLength:DWORD, pFileLineBegin:POINTER, dLineTermination:DWORD, dFileFormat:DWORD
  local dRetValue:DWORD, dCfgLineTermination:DWORD, dTermFound:DWORD
  local dAllowedFormats:DWORD, dWide:DWORD

  SetObject xsi
  mov dRetValue, FALSE
  mov xbx, [xsi].pResources
  mov eax, [xbx].$Obj(EditorResources).dLineTermination
  mov dCfgLineTermination, eax
  .if eax != ELT_NULL
    mov eax, ELT_CRLF                                   ;Auto detect CRLF, CR or LF
  .endif
  mov dLineTermination, eax
  mov dTermFound, FALSE
  mov xax, [xsi].pOwner
  mov xdi, [xax].$Obj(ClientWnd).pOwner
  OCall [xdi].$Obj(Application).FileTypes::FileTypeCollection.GetFileTypeInfo, pFullFileName
  .if xax == NULL
    ExitMethod
  .endif
  m2m [xsi].FileTypeInfo.dContentType, [xax].FILETYPEINFO.dContentType, edx
  mov ecx, [xax].FILETYPEINFO.dFileFormat              ;Packed: default + allowed encodings
  mov dAllowedFormats, ecx
  and ecx, EFF_DEFAULT_MASK
  mov dFileFormat, ecx                                  ;Default, replaced by the detected encoding
  invoke LoadCursor, 0, IDC_WAIT
  invoke SetCursor, xax
  invoke CreateFileW, pFullFileName, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE, NULL, \
                      OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    invoke GetFileSize, hFile, NULL
    mov dFileSize, eax
    add eax, 2*sizeof(CHRW)                             ;Add space for a (WIDE) double ZTC
    MemAlloc xax
    .if xax != NULL
      mov pFileBuffer, xax
      invoke ReadFile, hFile, pFileBuffer, dFileSize, addr dBytesRead, NULL
      .if eax != FALSE
        mov xdi, pFileBuffer
        mov eax, dBytesRead
        mov DCHRW ptr [xdi + xax], 0                    ;Set WIDE double ZTC at the end of the data

        ;Check the BOM if present
        mov pDataBegin, xdi
        ;Check if an UTF-8 BOM is present
        .if dBytesRead >= 3 && WORD ptr [xdi] == 0BBEFh && BYTE ptr [xdi + sizeof(WORD)] == 0BFh
          mov dFileFormat, EFF_UTF8BOM
          add xdi, 3*sizeof(BYTE)
          mov pDataBegin, xdi
          sub dBytesRead, 3*sizeof(BYTE)

        ;Check if an UTF-16 BOM is present
        .elseif dBytesRead >= 2 && WORD ptr [xdi] == 0FEFFh
          mov dFileFormat, EFF_UTF16BOM
          add xdi, sizeof(WORD)
          mov pDataBegin, xdi
          sub dBytesRead, sizeof(WORD)

        .else
          .if dFileFormat == EFF_UNKNOWN
            ;No encoding is configured for this file type (e.g. no [File Types] entry in ADE.ini).
            ;  Text is opened here (UTF-16 LE, UTF-8 or ANSI); only binary data is delegated to
            ;  the OS, which starts the program associated with it.
            invoke IsUtf16LeText, xdi, dBytesRead
            .if eax != FALSE
              mov dFileFormat, EFF_UTF16
              jmp @@FormatKnown
            .endif
            invoke IsBinaryData, xdi, dBytesRead
            .if eax != FALSE
              mov xax, [xsi].pOwner
              mov xax, [xax].$Obj(ClientWnd).pOwner       ;xax -> Application
              OCall xax::Application.Execute, pFullFileName
              mov dRetValue, -1                         ;Delegated: no Editor, but no error either
              jmp @@Exit
            .endif
            invoke IsUtf8Text, xdi, dBytesRead
            .if eax != FALSE
              mov dFileFormat, EFF_UTF8
            .else
              mov dFileFormat, EFF_ANSI
            .endif
            jmp @@FormatKnown
          .endif

          ;No BOM: UTF-16 LE data, if this encoding is allowed for the file type
          .ifBitSet dAllowedFormats, 1 shl (EFF_ALLOWED_SHIFT + EFF_UTF16)
            invoke IsUtf16LeText, xdi, dBytesRead
            .if eax != FALSE
              mov dFileFormat, EFF_UTF16
              jmp @@FormatKnown
            .endif
          .endif

          ;Otherwise an 8 bit encoding is required. If the default needs a BOM or UTF-16 data,
          ;  use another allowed encoding (ANSI before UTF-8).
          mov eax, dFileFormat
          .if eax == EFF_UTF8BOM || eax == EFF_UTF16BOM || eax == EFF_UTF16
            .ifBitSet dAllowedFormats, 1 shl (EFF_ALLOWED_SHIFT + EFF_ANSI)
              mov dFileFormat, EFF_ANSI
            .else
              .ifBitSet dAllowedFormats, 1 shl (EFF_ALLOWED_SHIFT + EFF_UTF8)
                mov dFileFormat, EFF_UTF8
              .else
                mov eax, dFileFormat
                .if eax == EFF_UTF8BOM
                  invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_BOM_UTF8, pFullFileName, NULL, NULL
                .elseif eax == EFF_UTF16BOM
                  invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_BOM_UTF16, pFullFileName, NULL, NULL
                .else
                  invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_NOT_UTF16, pFullFileName, NULL, NULL
                .endif
                jmp @@Exit
              .endif
            .endif
          .endif

          ;8 bit data with non-ASCII chars: the content decides. Data that is not valid UTF-8 is
          ;  always loaded as ANSI, otherwise these chars would be lost (U+FFFD) on load and save.
          ;  Valid UTF-8 is loaded as UTF-8 if allowed for the file type. Pure ASCII data keeps
          ;  the default encoding.
          invoke HasNonAsciiChars, xdi, dBytesRead
          .if eax != FALSE
            invoke IsUtf8Text, xdi, dBytesRead
            .if eax == FALSE
              mov dFileFormat, EFF_ANSI
            .else
              .ifBitSet dAllowedFormats, 1 shl (EFF_ALLOWED_SHIFT + EFF_UTF8)
                mov dFileFormat, EFF_UTF8
              .endif
            .endif
          .endif
        .endif
@@FormatKnown:
        ;Remember the encoding of this file (used to save it)
        m2m [xsi].FileTypeInfo.dFileFormat, dFileFormat, eax
        xor eax, eax
        .if dFileFormat == EFF_UTF16BOM || dFileFormat == EFF_UTF16
          inc eax
        .endif
        mov dWide, eax                                  ;UTF-16 data (2 bytes per char)

        ;Average line length ~36 chars. Div by 32 gives us 10% reserve
        mov edx, dFileSize
        .if dWide != FALSE
          shr edx, 6                                    ;/64
        .else
          shr edx, 5                                    ;/32
        .endif
        OCall [xsi].Lines::Collection.SetLimit, edx     ;edx = Expected number of EditorLines

        .while TRUE
          ;Start searching for line ends
          ;Calc eax = scan remaining CHRs
          mov ebx, dBytesRead
          sub xbx, xdi
          add xbx, pDataBegin
          .break .if SIGN? || ZERO?                     ;All chars consumend

          .if dWide != FALSE
            shr ebx, 1
            .if dLineTermination == ELT_NULL
              invoke StrCScanCharW, xdi, ebx, 0         ;Search for NULL
            .elseif dLineTermination == ELT_LF
              invoke StrCScanCharW, xdi, ebx, LF        ;Search for LF
            .elseif dLineTermination == ELT_CR
              invoke StrCScanCharW, xdi, ebx, CR        ;Search for CR
            .else
              invoke StrCScanCharW, xdi, ebx, CR        ;Search for CR
              .if xax != NULL
                .if CHRW ptr [xax + sizeof(CHRW)] != LF ;Check if the next char is a LF
                  mov dLineTermination, ELT_CR          ;Assume ELT_CR
                .endif
              .else
                invoke StrCScanCharW, xdi, ebx, LF
                ;Search for LF
                .if xax != NULL
                  mov dLineTermination, ELT_LF          ;Assume ELT_LF
                .endif
              .endif
            .endif
          .else
            .if dLineTermination == ELT_NULL
              invoke StrScanCharA, xdi, ebx, 0          ;Search for NULL
            .elseif dLineTermination == ELT_LF
              invoke StrScanCharA, xdi, ebx, LF         ;Search for LF
            .elseif dLineTermination == ELT_CR
              invoke StrScanCharA, xdi, ebx, CR         ;Search for CR
            .else
              invoke StrScanCharA, xdi, ebx, CR         ;Search for CR
              .if xax != NULL
                .if CHRA ptr [xax + sizeof(CHRA)] != LF ;Check if the next char is a LF
                  mov dLineTermination, ELT_CR          ;Assume ELT_CR
                .endif
              .else
                invoke StrScanCharA, xdi, ebx, LF       ;Search for LF
                .if xax != NULL
                  mov dLineTermination, ELT_LF          ;Assume ELT_LF
                .endif
              .endif
            .endif
          .endif

          .if xax != NULL
            mov dTermFound, TRUE                        ;At least one line break was found
          .endif
          mov pFileLineBegin, xdi
          .if xax == NULL
            mov eax, dBytesRead
            add xax, pDataBegin                         ;Point to last char (Buffer ZTC)
          .endif

          .if dWide != FALSE
            .if dLineTermination == ELT_CRLF
              mov DCHRW ptr [xax], 0                    ;Set double ZTC @ CR
              lea xdi, [xax + 2*sizeof(CHRW)]           ;xdi -> Skip CRLF
            .else
              mov CHRW ptr [xax], 0                     ;Set ZTC
              lea xdi, [xax + sizeof(CHRW)]             ;xdi -> next CHRA
            .endif
            sub xax, pFileLineBegin
            shr eax, 1
          .else
            .if dLineTermination == ELT_CRLF
              mov DCHRA ptr [xax], 0                    ;Set double ZTC @ CR
              lea xdi, [xax + 2*sizeof(CHRA)]           ;xdi -> Skip LF
            .else
              mov CHRA ptr [xax], 0                     ;Set ZTC
              lea xdi, [xax + sizeof(CHRA)]             ;xdi -> next CHRA
            .endif
            sub xax, pFileLineBegin
          .endif
          mov dFileLineLength, eax                      ;Pessimistic value since UTF-8 chars are larger

          OCall xsi.LineNew, dFileLineLength, -1, 0     ;Not including the ZTC.
          .if xax == NULL
            DbgText "Failed to allocate a new EditorLine"
            .break
          .else
            mov xbx, xax
            inc dFileLineLength                         ;Include ZTC in the FileBuffer
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
            .if dFileFormat == EFF_ANSI
              invoke MultiByteToWideChar, CP_ACP, 0, pFileLineBegin, dFileLineLength, \
                                          [xbx].$Obj(EditorLine).pBuffer, dFileLineLength
            .elseif dWide != FALSE
              mov eax, dFileLineLength
              add eax, eax
              invoke MemClone, [xbx].$Obj(EditorLine).pBuffer, pFileLineBegin, eax
              mov eax, dFileLineLength
            .else                                       ;Default UTF8
              invoke MultiByteToWideChar, CP_UTF8, 0, pFileLineBegin, dFileLineLength, \
                                          [xbx].$Obj(EditorLine).pBuffer, dFileLineLength
            .endif
  else
            .if dFileFormat == EFF_ANSI
              invoke MemClone, [xbx].$Obj(EditorLine).pBuffer, pFileLineBegin, dFileLineLength
              mov eax, dFileLineLength
            .elseif dWide != FALSE
              invoke WideCharToMultiByte, CP_ACP, 0, pFileLineBegin, dFileLineLength, \
                                          [xbx].$Obj(EditorLine).pBuffer, \
                                          [xbx].$Obj(EditorLine).dCharCapacity, NULL, NULL
            .else
              invoke MemClone, [xbx].$Obj(EditorLine).pBuffer, pFileLineBegin, dFileLineLength
              mov eax, dFileLineLength
            .endif
  endif
            dec eax                                     ;Discard the ZTC from returned char count
            mov [xbx].$Obj(EditorLine).dLength, eax
            OCall xbx::EditorLine.GetColumnCount        ;Columns (TABs expanded)
            .if eax > [xsi].dMaxLineCharCount           ;Keep the largest value
              mov [xsi].dMaxLineCharCount, eax
            .endif
            inc [xsi].dVisLineCount
          .endif
        .endw

        ;Remember the line termination. If the file has no line breaks, use the configured one.
        mov eax, dLineTermination
        .if dTermFound == FALSE
          mov eax, dCfgLineTermination
        .endif
        mov [xsi].dLineTermination, eax

        ;An empty file still needs one (empty) EditorLine
        .if [xsi].Lines.dCount == 0
          OCall xsi.LineNew, 0, -1, 0
          .if xax != NULL
            inc [xsi].dVisLineCount
          .endif
        .endif
        mov dRetValue, TRUE

      .endif
@@Exit:
      MemFree pFileBuffer
    .else
      DbgText "Failed to allocate memory for file read operation"
    .endif
    invoke CloseHandle, hFile
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Print
; Purpose:    Print the editor content (all, a page range or the selected lines) on the printer
;             chosen in the print dialog. Layout: ADE_Print.inc.
; Arguments:  None.
; Return:     Nothing.

Method Editor.Print, uses xbx xdi xsi
  local PrtDlg:PRINTDLG, DocInfo:DOCINFO, Job:PRINTJOB, dPage:DWORD, dLastPage:DWORD
  local dSelOnly:DWORD, dOffsetX:DWORD, dOffsetY:DWORD

  SetObject xsi
  mov xbx, [xsi].pOwner
  mov xbx, [xbx].$Obj(ClientWnd).pOwner                 ;xbx -> Application

  invoke MemZero, addr PrtDlg, sizeof(PRINTDLG)
  mov PrtDlg.lStructSize, sizeof(PRINTDLG)
  m2m PrtDlg.hwndOwner, [xbx].$Obj(Application).hWnd, xax
  m2m PrtDlg.hDevMode, [xbx].$Obj(Application).hDevMode, xax
  m2m PrtDlg.hDevNames, [xbx].$Obj(Application).hDevNames, xax
  mov PrtDlg.Flags, PD_RETURNDC or PD_USEDEVMODECOPIESANDCOLLATE
  invoke PrnSelLines, xsi
  .if eax == -1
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

        invoke MemZero, addr DocInfo, sizeof(DOCINFO)
        mov DocInfo.cbSize, sizeof(DOCINFO)
        m2m DocInfo.lpszDocName, [xsi].pFullFileName, xax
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
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  CBTProc
; Purpose:    Customization procedure using SetWindowsHookEx.
; Arguments:  Arg1: Hook code.
;             Arg2: Depends on hook code. For HCBT_ACTIVATE, wParam = hWnd.
;             Arg3: Depends on hook code. For HCBT_ACTIVATE, lParam -> CBTACTIVATESTRUCT.
; Return:     eax = Zero if handled.

CBTProc proc uses xbx dCode:DWORD, wParam:WPARAM, lParam:LPARAM
  local cText[16]:CHR

  .if dCode == HCBT_ACTIVATE
    lea xbx, cText

    invoke AppStrLoad, MSG_BTN_YES, xbx, lengthof cText
    invoke GetDlgItem, wParam, IDYES
    invoke SetWindowText, xax, xbx

    invoke AppStrLoad, MSG_BTN_NO, xbx, lengthof cText
    invoke GetDlgItem, wParam, IDNO
    invoke SetWindowText, xax, xbx

    invoke AppStrLoad, MSG_BTN_CANCEL, xbx, lengthof cText
    invoke GetDlgItem, wParam, IDCANCEL
    invoke SetWindowText, xax, xbx

    invoke UnhookWindowsHookEx, hCBTProc

    xor eax, eax
  .else
    invoke CallNextHookEx, hCBTProc, dCode, wParam, lParam
  .endif
  ret
CBTProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorClampCaret
; Purpose:    Keep the caret of the focused EditorView inside the existing text, e.g. after Undo/Redo.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

EditorClampCaret proc uses xbx xdi pEditor:$ObjPtr(Editor)
  mov xbx, pEditor
  mov xdi, [xbx].$Obj(Editor).pFocusedView
  .if xdi != NULL
    mov eax, [xbx].$Obj(Editor).Lines.dCount
    .if eax != 0
      dec eax
      .if [xdi].$Obj(EditorView).CaretLocation.dLineIndex > eax
        mov [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
      .endif
      .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
        .if xax != NULL
          mov ecx, [xax].$Obj(EditorLine).dLength
          .if [xdi].$Obj(EditorView).CaretLocation.dCharIndex > ecx
            mov [xdi].$Obj(EditorView).CaretLocation.dCharIndex, ecx
          .endif
        .endif
      .endif
      mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
      OCall xdi::EditorView.CaretSet
    .endif
  .endif
  ret
EditorClampCaret endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Redo
; Purpose:    Redo action.
; Arguments:  None.
; Return:     Nothing.

Method Editor.Redo, uses xbx xsi
  SetObject xsi
  OCall xsi.CursorsResetAll
  OCall [xsi].Actions::ActionCollection.GetRedoAction, 0
  .if xax != NULL
    mov ebx, [xax].ACTION.dGroup
    .while TRUE
      ;A selection ACTION only stores the selection before the group was applied => skip it
      .if [xax].ACTION.dAction != AAT_SELECTION
        OCall [xax].ACTION.pEditorLine::EditorLine.Redo, xax
      .endif
      OCall [xsi].Actions::ActionCollection.GetRedoAction, ebx
      .break .if xax == NULL
    .endw

    ;Back at the save point => the text matches the file again
    mov eax, [xsi].Actions.dActionIndex
    .if eax == [xsi].Actions.dSaveIndex
      OCall xsi.SetDirty, FALSE
    .endif

    mov [xsi].dVisCountsDirty, TRUE                     ;Lines and their flags were restored
    OCall xsi.SelectionResetAll
    OCall xsi.ManageEditCmds
    invoke EditorClampCaret, xsi
    mov xcx, [xsi].pFocusedView
    .if xcx != NULL
      OCall xcx::EditorView.CaretShow
    .endif
    invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Reload
; Purpose:    Discard the content and the undo history and load the file again from disk.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       The caret and the scroll position are kept where possible.

Method Editor.Reload, uses xbx xdi xsi
  local dResult:DWORD, dLastLine:DWORD, dRedrawOff:DWORD

  SetObject xsi
  xor eax, eax
  .ifBitSet [xsi].dFlags, EDF_NEW_FILE
    ExitMethod                                          ;Nothing on disk to reload from
  .endif

  ;No painting while the lines are replaced. Hidden Editors must stay hidden (WM_SETREDRAW TRUE
  ;  would make them visible).
  invoke IsWindowVisible, [xsi].hWnd
  mov dRedrawOff, eax
  .if eax != FALSE
    invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, FALSE, 0
  .endif

  ;The selection and the highlighted word refer to the old lines
  OCall xsi.SelectionResetInfo
  xor eax, eax
  mov [xsi].SelectionFst.dCharIndex, eax
  mov [xsi].SelectionFst.dLineIndex, eax
  mov [xsi].SelectionLst.dCharIndex, eax
  mov [xsi].SelectionLst.dLineIndex, eax

  invoke BmEditorSync, xsi                              ;Store the bookmark lines before reloading

  ;The undo history refers to the old lines => dispose it first, since it owns removed lines
  OCall [xsi].Actions::ActionCollection.DisposeAll
  mov [xsi].Actions.dActionIndex, 0
  mov [xsi].Actions.dSaveIndex, 0                       ;The text will match the file

  OCall [xsi].Lines::Collection.DisposeAll
  mov [xsi].dVisCountsDirty, TRUE
  mov [xsi].dVisLineCount, 0
  mov [xsi].dMaxLineCharCount, 0
  mov [xsi].dFoldsDirty, TRUE

  OCall xsi.Open, [xsi].pFullFileName
  xor ecx, ecx
  .if eax == TRUE
    inc ecx
  .endif
  mov dResult, ecx

  .if [xsi].Lines.dCount == 0                           ;Load failed => at least one empty line
    OCall xsi.LineNew, 0, -1, 0
    .if xax != NULL
      inc [xsi].dVisLineCount
    .endif
  .endif
  mov eax, [xsi].Lines.dCount
  dec eax
  mov dLastLine, eax

  ;Keep the view positions where possible. After loading, no line is hidden by folding.
  .ColForEach [xsi].Displays, ebx
    lea xdi, [xax].$Obj(EditorDisplay).View
    mov eax, dLastLine
    .if [xdi].$Obj(EditorView).FirstVisChar.dLineIndex > eax
      mov [xdi].$Obj(EditorView).FirstVisChar.dLineIndex, eax
    .endif
    mov eax, [xdi].$Obj(EditorView).FirstVisChar.dLineIndex
    mov [xdi].$Obj(EditorView).dFirstVisLineCount, eax
    mov eax, dLastLine
    .if [xdi].$Obj(EditorView).CaretLocation.dLineIndex > eax
      mov [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
    .endif
    .ifBitClr [xsi].dFlags, EDF_BLOCK_MODE
      OCall [xsi].Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
      .if xax != NULL
        mov ecx, [xax].$Obj(EditorLine).dLength
        .if [xdi].$Obj(EditorView).CaretLocation.dCharIndex > ecx
          mov [xdi].$Obj(EditorView).CaretLocation.dCharIndex, ecx
        .endif
      .endif
    .endif
    mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
  .ColNext

  .if dRedrawOff != FALSE
    invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, TRUE, 0
  .endif
  invoke BmApplyToEditor, xsi                           ;Bookmarks on the reloaded lines
  invoke EditorClampCaret, xsi                          ;Place the caret of the focused view
  OCall xsi.FileStampUpdate                             ;Don't report this version again
  OCall xsi.SetDirty, FALSE                             ;Updates the GUI commands too
  OCall xsi.ManageEditCmds
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Save
; Purpose:    Save the editor content to a file.
;             During an operation (dQOp, e.g. a workspace switch), the question names it: Cancel
;             stops it.
; Arguments:  None.
; Return:     eax = IDYES, IDNO, IDCANCEL.

Method Editor.Save, uses xdi xsi
  local pMsgText1:POINTER                             ;MSG_xxx
  local cOpA[64]:CHR, cOpB[64]:CHR

  SetObject xsi
  .ifBitSet [xsi].dFlags, EDF_DIRTY
    ;MessageBox customization
    invoke SetWindowsHookEx, WH_CBT, offset CBTProc, hInstance, $32($invoke(GetCurrentThreadId))
    mov hCBTProc, xax
    .ifBitSet [xsi].dFlags, EDF_NEW_FILE
      c2m pMsgText1, MSG_SAVE_NEW, xax
    .else
      c2m pMsgText1, MSG_SAVE_CHANGES, xax
    .endif
    .if dQOp != QOP_NONE                                ;Operation: "Cancel stops ..."
      .ifBitSet [xsi].dFlags, EDF_NEW_FILE
        c2m pMsgText1, MSG_Q_FILE_NEW, xax
      .else
        c2m pMsgText1, MSG_Q_FILE, xax
      .endif
    .endif
    invoke QopTexts, addr cOpA, addr cOpB, lengthof cOpA
  @@:
    invoke AppMsgBoxF, [xsi].hWnd, MB_YESNOCANCEL or MB_ICONQUESTION, \
                       pMsgText1, [xsi].pFullFileName, addr cOpA, addr cOpB
    .if eax == IDYES
      .ifBitSet [xsi].dFlags, EDF_NEW_FILE
        OCall xsi.SaveAs
        cmp eax, FALSE
        jz @B
        mov eax, IDYES
      .else
        OCall xsi.SaveTo, [xsi].pFullFileName
        .if eax != FALSE
          mov eax, IDYES
        .else
          mov eax, IDCANCEL                             ;Saving failed => don't discard the content
        .endif
      .endif
    .endif
  .else
    mov eax, IDYES
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SaveAs
; Purpose:    Save the editor content to a file.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SaveAs, uses xbx xsi
  local dRetValue:DWORD
  local pIFSDlg:POINTER, pIShellItem:POINTER, pDisplayName:PSTRINGW
  local dTypeIndex:DWORD, pDefExt:POINTER

  SetObject xsi
  mov dRetValue, FALSE

  ;File type (1-based index in MultiFileSpec) and default extension. New file: its template.
  mov dTypeIndex, 2                                     ;Assembly
  mov xax, $OfsCStrW("asm")
  mov pDefExt, xax
  mov xcx, [xsi].pResources
  lea xax, $ObjTmpl(Application).ResEditorResources
  lea xdx, $ObjTmpl(Application).TxtEditorResources
  .if xcx == xax
    mov dTypeIndex, 4                                   ;Resource
    mov xax, $OfsCStrW("rc")
    mov pDefExt, xax
  .elseif xcx == xdx
    mov dTypeIndex, 5                                   ;Text
    mov xax, $OfsCStrW("txt")
    mov pDefExt, xax
  .endif
  ;Existing file: its own extension
  .ifBitClr [xsi].dFlags, EDF_NEW_FILE
    invoke PathFindExtension, [xsi].pFullFileName
    mov xbx, xax                                        ;xbx -> ".ext" or ZTC
    .if CHR ptr [xbx] != 0
      lea xax, [xbx + sizeof(CHR)]
      mov pDefExt, xax
      mov dTypeIndex, 1                                 ;All
      invoke StrIComp, xbx, $OfsCStr(".asm")
      .if eax == 0
        mov dTypeIndex, 2
      .endif
      invoke StrIComp, xbx, $OfsCStr(".inc")
      .if eax == 0
        mov dTypeIndex, 3
      .endif
      invoke StrIComp, xbx, $OfsCStr(".rc")
      .if eax == 0
        mov dTypeIndex, 4
      .endif
      invoke StrIComp, xbx, $OfsCStr(".txt")
      .if eax == 0
        mov dTypeIndex, 5
      .endif
    .endif
  .endif

  invoke CoCreateInstance, offset CLSID_FileSaveDialog, NULL, CLSCTX_ALL, \
                           offset IID_IFileSaveDialog, addr pIFSDlg
  .if SUCCEEDED(eax)
    ICall pIFSDlg::IFileSaveDialog.SetFileTypes, MultiFileSpecCount, addr MultiFileSpec
    ICall pIFSDlg::IFileSaveDialog.SetFileTypeIndex, dTypeIndex
    ICall pIFSDlg::IFileSaveDialog.SetDefaultExtension, pDefExt
    invoke AppFileDlgTexts, pIFSDlg, MSG_FD_SAVE_FILE_AS, MSG_FD_SAVE, 0

    ICall pIFSDlg::IFileSaveDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)                                  ;ERROR_CANCELLED (0x800704C7) if cancel button was pressed
      ICall pIFSDlg::IFileSaveDialog.GetResult, addr pIShellItem
      ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDisplayName
      mov xcx, [xsi].pOwner                             ;ClientWnd
      mov xax, [xcx].$Obj(ClientWnd).pOwner
      OCall [xax].$Obj(Application).FileTypes::FileTypeCollection.GetFileTypeInfo, pDisplayName
      .if xax == NULL
        invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_UNKNOWN_FORMAT, pDisplayName, NULL, NULL
      .else
        ;Keep the current encoding if the new file type allows it, otherwise use its default
        mov edx, [xax].FILETYPEINFO.dFileFormat         ;Packed: default + allowed encodings
        mov ecx, [xsi].FileTypeInfo.dFileFormat         ;Current encoding
        mov eax, edx
        and eax, EFF_DEFAULT_MASK
        .if ecx != EFF_UNKNOWN
          add ecx, EFF_ALLOWED_SHIFT
          shr edx, cl
          .if edx & 1
            mov eax, [xsi].FileTypeInfo.dFileFormat
          .endif
        .endif
        mov [xsi].FileTypeInfo.dFileFormat, eax
        BitSet [xsi].dFlags, EDF_DIRTY                  ;Force save operation
        OCall xsi.SaveTo, pDisplayName
        .if eax != FALSE
          mov dRetValue, TRUE
          invoke SetWindowTextW, [xsi].hWnd, pDisplayName
          invoke StrNewW, pDisplayName                ;pDisplayName is freed below => copy it
          invoke StrReplaceW, addr [xsi].pFullFileName, xax
        .endif
      .endif
      invoke CoTaskMemFree, pDisplayName
      ICall pIShellItem::IShellItem.Release
    .endif
    ICall pIFSDlg::IFileSaveDialog.Release
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SaveTo
; Purpose:    Save the editor content to a given FileName.
; Arguments:  Arg1: -> FullFileName.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

SaveTo_Write macro pData:req, dSize:req
  invoke WriteFile, hFile, pData, dSize, xdi, NULL
  .if eax == FALSE
    mov dWriteOk, FALSE
  .endif
endm

Method Editor.SaveTo, uses xbx xdi xsi, pFullFileName:PSTRINGW
  local hFile:HANDLE, pMemBuffer:POINTER, dMemBufferSize:DWORD, dBytesWritten:DWORD, dRetValue:DWORD
  local bBOM[4]:BYTE, dWriteOk:DWORD, dTermSize:DWORD, dWideChars:DWORD, dIsBackup:DWORD
  local dFileAttr:DWORD

  SetObject xsi
  mov dIsBackup, FALSE
  .ifBitSet [xsi].dFlags, EDF_BACKUP
    mov dIsBackup, TRUE                                 ;Backup copy: the Editor state is kept
  .endif
  .ifBitSet [xsi].dFlags, EDF_DIRTY
    mov dRetValue, FALSE
    lea xdi, dBytesWritten
    .if pFullFileName != NULL
      ;Size the line conversion buffer using the longest line
      mov dMemBufferSize, 0
      .ColForEach [xsi].Lines
        mov ecx, [xax].$Obj(EditorLine).dLength
        .if ecx > dMemBufferSize
          mov dMemBufferSize, ecx
        .endif
      .ColNext
      mov eax, dMemBufferSize
      lea eax, [4*eax + 8]                              ;Max UTF-8 expansion (x4) + line termination
      mov dMemBufferSize, eax
      shr eax, 1
      mov dWideChars, eax                               ;Capacity in WIDE chars
      mov eax, dMemBufferSize
      MemAlloc eax
      .if xax != NULL
        mov pMemBuffer, xax

        ;A hidden file stays hidden (CREATE_ALWAYS fails on a hidden file without this attribute)
        ;  and the files of the output pane (.adeout) are always hidden.
        mov dFileAttr, FILE_ATTRIBUTE_NORMAL
        invoke GetFileAttributesW, pFullFileName
        .if eax != INVALID_FILE_ATTRIBUTES
          .ifBitSet eax, FILE_ATTRIBUTE_HIDDEN
            mov dFileAttr, FILE_ATTRIBUTE_HIDDEN
          .endif
        .endif
        invoke PathFindExtensionW, pFullFileName
        invoke StrICompW, xax, $OfsCStrW(".adeout")
        .if eax == 0
          mov dFileAttr, FILE_ATTRIBUTE_HIDDEN
        .endif

        ;Create the file only now, so that it is not truncated if the allocation fails
        invoke CreateFileW, pFullFileName, GENERIC_WRITE, FILE_SHARE_READ, NULL, \
                            CREATE_ALWAYS, dFileAttr, 0
        .if xax != INVALID_HANDLE_VALUE
          mov hFile, xax
          mov dWriteOk, TRUE

          ;Write the BOM if required
          .if [xsi].FileTypeInfo.dFileFormat == EFF_UTF8BOM
            mov DWORD ptr bBOM, 0BFBBEFh                ;EF BB BF ...
            invoke WriteFile, hFile, addr bBOM, 3, xdi, NULL
            .if eax == FALSE
              mov dWriteOk, FALSE
            .endif
          .elseif [xsi].FileTypeInfo.dFileFormat == EFF_UTF16BOM   ;Not for EFF_UTF16 (no BOM)
            mov DWORD ptr bBOM, 0FEFFh                  ;FF FE ...
            invoke WriteFile, hFile, addr bBOM, 2, xdi, NULL
            .if eax == FALSE
              mov dWriteOk, FALSE
            .endif
          .endif

          ;Start looping
          .ColForEach [xsi].Lines
            mov xbx, xax

            ;Write the line content
            .if [xbx].$Obj(EditorLine).pBuffer != NULL && [xbx].$Obj(EditorLine).dLength != 0
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
              .if [xsi].FileTypeInfo.dFileFormat == EFF_ANSI
                invoke WideCharToMultiByte, CP_ACP, 0, [xbx].$Obj(EditorLine).pBuffer, \
                                            [xbx].$Obj(EditorLine).dLength, \
                                            pMemBuffer, dMemBufferSize, NULL, NULL
                .if eax == 0
                  mov dWriteOk, FALSE                   ;Conversion failed
                .endif
                SaveTo_Write pMemBuffer, eax
              .elseif [xsi].FileTypeInfo.dFileFormat == EFF_UTF16BOM || [xsi].FileTypeInfo.dFileFormat == EFF_UTF16
                mov eax, [xbx].$Obj(EditorLine).dLength
                add eax, eax
                SaveTo_Write [xbx].$Obj(EditorLine).pBuffer, eax
              .else
                invoke WideCharToMultiByte, CP_UTF8, 0, [xbx].$Obj(EditorLine).pBuffer, \
                                            [xbx].$Obj(EditorLine).dLength, \
                                            pMemBuffer, dMemBufferSize, NULL, NULL
                .if eax == 0
                  mov dWriteOk, FALSE                   ;Conversion failed
                .endif
                SaveTo_Write pMemBuffer, eax
              .endif
    else
              .if [xsi].FileTypeInfo.dFileFormat == EFF_UTF16BOM || [xsi].FileTypeInfo.dFileFormat == EFF_UTF16
                invoke MultiByteToWideChar, CP_ACP, 0, [xbx].$Obj(EditorLine).pBuffer, \
                                            [xbx].$Obj(EditorLine).dLength, \
                                            pMemBuffer, dWideChars
                add eax, eax                            ;WIDE chars => bytes
                SaveTo_Write pMemBuffer, eax
              .else
                SaveTo_Write [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength
              .endif
    endif
            .endif

            ;Write the line termination
            mov xcx, pMemBuffer
            mov eax, [xsi].dLineTermination
            .if [xsi].FileTypeInfo.dFileFormat == EFF_UTF16BOM || [xsi].FileTypeInfo.dFileFormat == EFF_UTF16
              .if eax == ELT_LF
                mov CHRW ptr [xcx], LF
                mov dTermSize, 2
              .elseif eax == ELT_CR
                mov CHRW ptr [xcx], CR
                mov dTermSize, 2
              .elseif eax == ELT_NULL
                mov CHRW ptr [xcx], 0
                mov dTermSize, 2
              .else
                mov DCHRW ptr [xcx], LF*256*256 + CR    ;CRLF
                mov dTermSize, 4
              .endif
            .else
              .if eax == ELT_LF
                mov CHRA ptr [xcx], LF
                mov dTermSize, 1
              .elseif eax == ELT_CR
                mov CHRA ptr [xcx], CR
                mov dTermSize, 1
              .elseif eax == ELT_NULL
                mov CHRA ptr [xcx], 0
                mov dTermSize, 1
              .else
                mov DCHRA ptr [xcx], LF*256 + CR        ;CRLF
                mov dTermSize, 2
              .endif
            .endif
            SaveTo_Write pMemBuffer, dTermSize
          .ColNext
          invoke CloseHandle, hFile

          .if dWriteOk != FALSE && dIsBackup != FALSE
            mov dRetValue, TRUE                         ;Backup written, the Editor stays dirty
          .elseif dWriteOk != FALSE
            ;Mark the changed lines as saved only when the whole file was written successfully
            .ColForEach [xsi].Lines
              mov xbx, xax
              .ifBitSet [xbx].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_PREV
                BitSet [xbx].$Obj(EditorLine).dFlags, ELF_SAVED_LINE_PREV
              .endif
              .ifBitSet [xbx].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_CURR
                BitSet [xbx].$Obj(EditorLine).dFlags, ELF_SAVED_LINE_CURR
              .endif
              .ifBitSet [xbx].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_NEXT
                BitSet [xbx].$Obj(EditorLine).dFlags, ELF_SAVED_LINE_NEXT
              .endif
            .ColNext
            inc [xsi].dSaveCount                        ;Undo must not restore pre-save indicators
            m2m [xsi].Actions.dSaveIndex, [xsi].Actions.dActionIndex, eax  ;New save point
            BitClr [xsi].dFlags, EDF_NEW_FILE or EDF_DIRTY
            lea xcx, $ObjTmpl(Application)
            OCall xcx::Application.RequestOpenMarks     ;Solution Manager: no unsaved dot
            ;Remember the written file version => this save is not reported as an external change
            invoke GetFileStamp, pFullFileName, addr [xsi].FileStamp
            mov [xsi].dStampValid, eax
            OCall $ObjTmpl(Application).Tips::CodeTips.RequestRefresh   ;Scan the saved file
            mov dRetValue, TRUE
          .endif
        .endif
        MemFree pMemBuffer
      .endif
    .endif

    .if dRetValue != FALSE
      .if dIsBackup == FALSE
        invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
      .endif
    .elseif dIsBackup == FALSE                          ;A failed backup is silent
      invoke AppMsgBox, [xsi].hWnd, MSG_SAVE_FAIL, NULL, MB_OK or MB_ICONERROR
    .endif
  .else
    mov dRetValue, TRUE
  .endif
  .if dIsBackup == FALSE                                ;A backup changes nothing and must not send
    mov xcx, [xsi].pOwner                               ;  messages (AdeCrashBackup)
    OCall [xcx].$Obj(ClientWnd).pOwner::Application.ManageGuiCmds, [xsi].hWnd
    invoke GitActivated                                 ;ADE_GitHub.inc
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectAll
; Purpose:    Select all lines.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SelectAll, uses xsi
;  DbgText "Editor.SelectAll"
  SetObject xsi
  xor eax, eax
  .ifBitClr [xsi].dFlags, EDF_BLOCK_MODE
    mov [xsi].SelectionFst.dCharIndex, 0
    mov [xsi].SelectionFst.dLineIndex, 0
    mov edx, [xsi].Lines.dCount
    dec edx
    mov [xsi].SelectionLst.dLineIndex, edx
    OCall [xsi].Lines::Collection.ItemAt, edx           ;Get the last line
    mov edx, [xax].$Obj(EditorLine).dLength
    mov [xsi].SelectionLst.dCharIndex, edx

    OCall xsi.SelectionSet
    .if eax != 0
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionComment
; Purpose:    Comment the selected Lines.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SelectionComment, uses xbx xdi xsi
  local dActionGroup:DWORD, pEditorLine:$ObjPtr(EditorLine)

;  DbgText "Editor.SelectionComment"
  SetObject xsi
  mov xax, [xsi].SelectionRange.pBegSelInfo
  mov xcx, [xsi].SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov ebx, [xax].LOCATION.dLineIndex                  ;Current index
    mov edi, [xcx].LOCATION.dLineIndex                  ;Last index
    mov pEditorLine, NULL

    ;Do the job
    mov dActionGroup, $32($OCall([xsi].Actions::ActionCollection.GetNewActionGroup))
    OCall xsi.CreateSelAction, dActionGroup
    .while TRUE
      .break .if ebx >= [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      mov pEditorLine, xax
      OCall pEditorLine::EditorLine.CharInsert, 0, 1, $OfsCStr(";"), ebx, dActionGroup
      .break .if ebx == edi
      inc ebx
    .endw

    .if pEditorLine != NULL
      mov xcx, [xsi].SelectionRange.pBegSelInfo
      mov [xcx].LOCATION.dCharIndex, 0                  ;First char index
      mov xcx, [xsi].SelectionRange.pEndSelInfo
      mov [xcx].LOCATION.dCharIndex, -1                 ;Last char index
    .endif
    OCall xsi.SelectionSet
    OCall xsi.ManageEditCmds
    invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionDelete
; Purpose:    Delete selection from all lines.
; Arguments:  Arg1: ActionGroup. If 0, no ACTION will be logged.
; Return:     Nothing.

Method Editor.SelectionDelete, uses xbx xdi xsi, dActionGroup:DWORD
  local dDoMerge:DWORD, dCurrLineIndex:DWORD

  SetObject xsi
  mov xax, [xsi].SelectionRange.pBegSelInfo
  mov xcx, [xsi].SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov ebx, [xax].LOCATION.dLineIndex
    mov edi, [xcx].LOCATION.dLineIndex

    .ifBitClr [xsi].dFlags, EDF_BLOCK_MODE

      ;Check if the first and last lines need to be merged after the deletion job
      mov dDoMerge, FALSE
      .if ebx != edi
        .if [xax].LOCATION.dCharIndex > 0               ;Not the first char selected
          .if edi < [xsi].Lines.dCount
            OCall [xsi].Lines::Collection.ItemAt, edi     ;Get last EditorLine
            mov xcx, [xsi].SelectionRange.pEndSelInfo
            mov edx, [xcx].LOCATION.dCharIndex
            .if edx != -1 ;Not all selected
              mov dDoMerge, TRUE                        ;Merge first and last lines
            .endif
          .endif
        .endif
      .endif

      ;Do the deletion job
      mov dCurrLineIndex, ebx
      .while dCurrLineIndex <= edi
        mov edx, dCurrLineIndex
        .break .if  edx >= [xsi].Lines.dCount
        OCall [xsi].Lines::Collection.ItemAt, edx
        .if [xax].$Obj(EditorLine).Selection.dBegIndex == 0 && \
            [xax].$Obj(EditorLine).Selection.dEndIndex == -1
          ;Delete the line completely
          OCall xax::EditorLine.LineDelete, dCurrLineIndex, dActionGroup
          dec edi                                       ;Don't inc dCurrLineIndex
        .else
          mov xbx, xax
          mov eax, [xbx].$Obj(EditorLine).Selection.dEndIndex
          mov edx, [xbx].$Obj(EditorLine).Selection.dBegIndex
          .if eax == -1
            mov eax, [xbx].$Obj(EditorLine).dLength
          .endif
          sub eax, edx
          .if eax != 0
            OCall xbx::EditorLine.CharDelete, edx, eax, dCurrLineIndex, dActionGroup
            OCall xbx::EditorLine.SelectionReset
          .endif
          inc dCurrLineIndex
        .endif
      .endw

      ;Merge first and last lines if necessary
      .if dDoMerge != FALSE
        mov xbx, [xsi].SelectionRange.pBegSelInfo
        mov edx, [xbx].LOCATION.dLineIndex
        .if edx < [xsi].Lines.dCount
          OCall [xsi].Lines::Collection.ItemAt, edx
          OCall xax::EditorLine.LineJoinNext, [xbx].LOCATION.dLineIndex, dActionGroup
        .endif
      .endif

      .if [xsi].Lines.dCount == 0
        ;Insert a blank line (recorded, so Undo removes it again)
        OCall xsi.LineNew, 0, -1, dActionGroup
        mov [xsi].dMaxLineCharCount, 0
        mov [xsi].dVisLineCount, 1
      .endif

    .else
      ;BLK mode

      ;Do the deletion job
      mov dCurrLineIndex, ebx
      .while dCurrLineIndex <= edi
        mov edx, dCurrLineIndex
        .break .if edx >= [xsi].Lines.dCount
        OCall [xsi].Lines::Collection.ItemAt, edx
        mov xbx, xax                                    ;xbx -> EditorLine
        mov eax, [xbx].$Obj(EditorLine).Selection.dEndIndex
        mov edx, [xbx].$Obj(EditorLine).Selection.dBegIndex
        .if eax > [xbx].$Obj(EditorLine).dLength
          mov eax, [xbx].$Obj(EditorLine).dLength
        .endif
        sub eax, edx
        .if SDWORD ptr eax > 0                          ;Selection may lie beyond the line end
          OCall xbx::EditorLine.CharDelete, edx, eax, dCurrLineIndex, dActionGroup
        .endif
        OCall xbx::EditorLine.SelectionReset
        inc dCurrLineIndex
      .endw

    .endif

    ;Cleanup
    OCall xsi.SelectionResetAll
    mov [xsi].dSelectionVisLineCnt, 0
  .endif

  OCall xsi.ManageEditCmds
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionIndent
; Purpose:    Indent the selected Lines.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SelectionIndent, uses xbx xdi xsi
  local dActionGroup:DWORD, pTabBuffer:POINTER, dTabWidth:DWORD, pEditorLine:$ObjPtr(EditorLine)

;  DbgText "Editor.SelectionIndent"
  SetObject xsi
  mov xax, [xsi].SelectionRange.pBegSelInfo
  mov xcx, [xsi].SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov ebx, [xax].LOCATION.dLineIndex                  ;Current index
    mov edi, [xcx].LOCATION.dLineIndex                  ;Last index

    ;Do the indentation job
    mov dActionGroup, $32($OCall([xsi].Actions::ActionCollection.GetNewActionGroup))
    OCall xsi.CreateSelAction, dActionGroup
    mov xax, [xsi].pResources
    mrm dTabWidth, [xax].$Obj(EditorResources).dTabWidth, edx
    invoke StrRepChr, SPC, edx
    .if xax != NULL
      mov pTabBuffer, xax
      .while TRUE
        .break .if ebx >= [xsi].Lines.dCount
        OCall [xsi].Lines::Collection.ItemAt, ebx
        mov pEditorLine, xax
        OCall xax::EditorLine.CharInsert, 0, dTabWidth, pTabBuffer, ebx, dActionGroup
        .break .if ebx == edi
        inc ebx
      .endw

      invoke StrDispose, pTabBuffer
      mov xax, pEditorLine
      .if xax != NULL
        mov xcx, [xsi].SelectionRange.pBegSelInfo
        mov [xcx].LOCATION.dCharIndex, 0                ;First char index
        mov xcx, [xsi].SelectionRange.pEndSelInfo
        mov [xcx].LOCATION.dCharIndex, -1               ;Last char index
      .endif
      OCall xsi.SelectionSet
      OCall xsi.ManageEditCmds
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
      mov eax, TRUE
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionOutdent
; Purpose:    OutIndent the selected Lines.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SelectionOutdent, uses xbx xdi xsi
  local dActionGroup:DWORD, pTabBuffer:POINTER, dTabWidth:DWORD, pEditorLine:$ObjPtr(EditorLine)

;  DbgText "Editor.SelectionOutdent"
  SetObject xsi
  mov xax, [xsi].SelectionRange.pBegSelInfo
  mov xcx, [xsi].SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov ebx, [xax].LOCATION.dLineIndex                  ;Current index
    mov edi, [xcx].LOCATION.dLineIndex                  ;Last index

    ;Do the outdentation job
    mov dActionGroup, $32($OCall([xsi].Actions::ActionCollection.GetNewActionGroup))
    OCall xsi.CreateSelAction, dActionGroup
    mov xax, [xsi].pResources
    m2m dTabWidth, [xax].$Obj(EditorResources).dTabWidth, ecx
    invoke StrRepChr, SPC, dTabWidth
    .if xax != NULL
      mov pTabBuffer, xax

      ;Do the outdentation job
      .while TRUE
        .break .if ebx >= [xsi].Lines.dCount
        OCall [xsi].Lines::Collection.ItemAt, ebx
        mov pEditorLine, xax
        invoke StrCComp, [xax].$Obj(EditorLine).pBuffer, pTabBuffer, dTabWidth
        .if eax == 0
          OCall pEditorLine::EditorLine.CharDelete, 0, dTabWidth, ebx, dActionGroup
        .endif
        .break .if ebx == edi
        inc ebx
      .endw

      invoke StrDispose, pTabBuffer
      mov xax, pEditorLine
      .if xax != NULL
        mov xcx, [xsi].SelectionRange.pBegSelInfo
        mov [xcx].LOCATION.dCharIndex, 0                ;First char index
        mov xcx, [xsi].SelectionRange.pEndSelInfo
        mov [xcx].LOCATION.dCharIndex, -1               ;Last char index
      .endif
      OCall xsi.SelectionSet
      OCall xsi.ManageEditCmds
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
      mov eax, TRUE
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionReplace
; Purpose:    Replace the selection with a new text.
; Arguments:  Arg1: -> New text.
;             Arg2: ActionGroup. If 0, no ACTION will be logged.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SelectionReplace, uses xbx xdi xsi, pReplString:PSTRING, dActionGroup:DWORD
  local dLineIndex:DWORD

;  DbgText "Editor.SelectionReplace"
  SetObject xsi

  mov xax, [xsi].SelectionRange.pBegSelInfo
  .if xax != NULL
    mov edi, [xax].LOCATION.dCharIndex
    mrm dLineIndex, [xax].LOCATION.dLineIndex, edx
    .if edx < [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, edx
      mov xbx, xax
      OCall xsi.SelectionDelete, dActionGroup
      invoke StrLength, pReplString
      OCall xbx::EditorLine.CharInsert, edi, eax, pReplString, dLineIndex, dActionGroup

      OCall xsi.HilitedWordReset
      OCall xsi.ManageEditCmds
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionResetAll
; Purpose:    Reset selection from all EditorLines.
; Arguments:  None.
; Return:     eax = TRUE if the change has a visual impact, otherwise FALSE.

Method Editor.SelectionResetAll, uses xbx xsi
;  DbgText "Editor.SelectionResetAll"
  SetObject xsi
  OCall xsi.SelectionResetLines                         ;Reset all affected lines
  mov ebx, eax                                          ;Save return value
  OCall xsi.SelectionResetInfo                          ;Reset selection information
  OCall xsi.ManageEditCmds                              ;Switch button state
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionResetInfo
; Purpose:    Reset selection information.
; Arguments:  None.
; Return:     Nothing.

Method Editor.SelectionResetInfo
;  DbgText "Editor.SelectionResetInfo"
  SetObject xcx
  mov [xcx].SelectionRange.pBegSelInfo, NULL
  mov [xcx].SelectionRange.pEndSelInfo, NULL
  mov [xcx].dSelectionVisLineCnt, 0
  OCall xcx.HilitedWordReset
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionResetLines
; Purpose:    Reset selection from all EditorLines.
; Arguments:  None.
; Return:     eax = TRUE if the change has a visual impact, otherwise FALSE.

Method Editor.SelectionResetLines, uses xbx xdi xsi
  local dNeedRedrawing:DWORD

;  DbgText "Editor.SelectionResetLines"
  SetObject xsi
  mov dNeedRedrawing, 0
  mov xax, [xsi].SelectionRange.pBegSelInfo
  mov xcx, [xsi].SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov ebx, [xax].LOCATION.dLineIndex
    mov edi, [xcx].LOCATION.dLineIndex
    .while ebx <= edi
      .break .if ebx >= [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      OCall xax::EditorLine.SelectionReset
      add dNeedRedrawing, eax
      inc ebx
    .endw
  .endif
  OCall xsi.HilitedWordReset

  xor eax, eax
  cmp dNeedRedrawing, 0
  setnz al
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionSet
; Purpose:    Arrange the selection parameters and set the selection of affected EditorLines.
; Arguments:  None.
; Return:     eax = Number of selected visible lines.
; Note:       On exit, dSelectionVisLineCnt contains the number of selected visible lines.
;             On exit, the caret is hidden.

Method Editor.SelectionSet, uses xdi xbx xsi
  local dLastLineIndex:DWORD, dBegCharIndex:DWORD, dEndCharIndex:DWORD

  SetObject xsi
;  DbgText "Editor.SelectionSet"

  mov [xsi].dSelectionVisLineCnt, 0

  ;Keep the selection line indices inside the existing lines
  mov eax, [xsi].Lines.dCount
  .if eax == 0
    OCall xsi.SelectionResetInfo
    jmp @@Exit
  .endif
  dec eax
  .if [xsi].SelectionFst.dLineIndex > eax
    mov [xsi].SelectionFst.dLineIndex, eax
  .endif
  .if [xsi].SelectionLst.dLineIndex > eax
    mov [xsi].SelectionLst.dLineIndex, eax
  .endif

  lea xcx, [xsi].SelectionFst
  lea xdx, [xsi].SelectionLst

  ;Arrange the selection by topology (Begin/End)
  mov eax, [xcx].LOCATION.dLineIndex
  .if eax == [xdx].LOCATION.dLineIndex                  ;Same LineIndex?
    ;Same EditorLine
    mov eax, [xcx].LOCATION.dCharIndex
    .if eax == [xdx].LOCATION.dCharIndex                ;Same CharIndex?
      OCall xsi.SelectionResetInfo
      jmp @@Exit                                        ;Nothing selected => Exit
    .endif
    .if eax > [xdx].LOCATION.dCharIndex
      xchg xcx, xdx                                     ;Switch POINTERs
    .endif
  .elseif eax > [xdx].LOCATION.dLineIndex
    xchg xcx, xdx                                       ;Switch POINTERs
  .endif
  mov [xsi].SelectionRange.pBegSelInfo, xcx             ;Set selection begin
  mov [xsi].SelectionRange.pEndSelInfo, xdx             ;Set selection end

  ;Set selection indices on all target EditorLines
  .ifBitSet [xsi].dFlags, EDF_BLOCK_MODE
    ;BLK mode selection
    mov xax, [xsi].SelectionRange.pEndSelInfo
    mrm dLastLineIndex, [xax].LOCATION.dLineIndex, edx

    mov xax, [xsi].SelectionRange.pBegSelInfo
    mov ebx, [xax].LOCATION.dLineIndex

    mov xdx, [xsi].SelectionRange.pBegSelInfo
    mov ecx, [xdx].LOCATION.dCharIndex
    mov xdx, [xsi].SelectionRange.pEndSelInfo
    mov edx, [xdx].LOCATION.dCharIndex
    ;Make sure that ecx < edx
    .if ecx > edx
      xchg ecx, edx
    .endif
    mov dBegCharIndex, ecx
    mov dEndCharIndex, edx

    ;Loop through target lines
    .while TRUE
      .break .if ebx >= [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        inc [xsi].dSelectionVisLineCnt
      .endif

      ;Set Selection
      m2m [xax].$Obj(EditorLine).Selection.dBegIndex, dBegCharIndex, ecx
      m2m [xax].$Obj(EditorLine).Selection.dEndIndex, dEndCharIndex, ecx

      .break .if ebx == dLastLineIndex                  ;Last selected line reached
      inc ebx
    .endw

  .else
    ;INS/OVR mode selection
    mov xcx, [xsi].SelectionRange.pBegSelInfo
    mov xdx, [xsi].SelectionRange.pEndSelInfo
    mov eax, [xcx].LOCATION.dLineIndex

    .if eax == [xdx].LOCATION.dLineIndex
      ;Same EditorLine
      .if eax < [xsi].Lines.dCount
        OCall [xsi].Lines::Collection.ItemAt, eax
        .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
          inc [xsi].dSelectionVisLineCnt
        .endif

        mov xdx, [xsi].SelectionRange.pBegSelInfo       ;Set selection begin
        mov ecx, [xdx].LOCATION.dCharIndex
        mov [xax].$Obj(EditorLine).Selection.dBegIndex, ecx
        mov xdx, [xsi].SelectionRange.pEndSelInfo       ;Set selection end
        mov ecx, [xdx].LOCATION.dCharIndex
        mov [xax].$Obj(EditorLine).Selection.dEndIndex, ecx

        OCall xsi.HilitedWordReset                      ;Reset pHilitedWord & dHilitedLen
        mov xbx, [xax].$Obj(EditorLine).pBuffer
        ;Check before the selection beginning for !CHR_WORD
        mov edx, [xax].$Obj(EditorLine).Selection.dBegIndex
        cmp edx, 0
        lea xdi, [xbx + sizeof(CHR)*xdx]
        jz @F
        movzx ecx, CHR ptr [xdi - sizeof(CHR)]
        GetCharType ecx, edx
        .if !(edx & CHR_WORD)
      @@:
          ;Check after the selection ending for !CHR_WORD
          mov edx, [xax].$Obj(EditorLine).Selection.dEndIndex
          cmp edx, -1
          jz @F
          cmp edx, [xax].$Obj(EditorLine).dLength
          lea xbx, [xbx + sizeof(CHR)*xdx]
          jz @F
          movzx ecx, CHR ptr [xbx]
          GetCharType ecx, edx
          .if !(edx & CHR_WORD)
      @@:
            ;Set pHilitedWord & dHilitedLen
            mov [xsi].pHilitedWord, xdi
            sub xbx, xdi
          if TARGET_STR_TYPE eq STR_TYPE_WIDE
            shr ebx, 1
          endif
            mov [xsi].dHilitedLen, ebx

            ;Check the selection inside for all CHR_WORDs
            test ebx, ebx
            .while !ZERO?
              movzx ecx, CHR ptr [xdi]
              GetCharType ecx, edx
              .break .if !(edx & CHR_WORD)
              add xdi, sizeof CHR
              dec ebx
            .endw

            ;Reset pHilitedWord & dHilitedLen
            .if ebx != 0
              OCall xsi.HilitedWordReset
            .endif
          .endif
        .endif
      .endif
    .else
      ;Multiple lines.
      mov ebx, eax                                      ;Set start index
      mov edx, [xdx].LOCATION.dLineIndex
      mov dLastLineIndex, edx

      ;Set the first target Line
      .if eax < [xsi].Lines.dCount
        OCall [xsi].Lines::Collection.ItemAt, eax
        .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
          inc [xsi].dSelectionVisLineCnt
        .endif

        mov xcx, [xsi].SelectionRange.pBegSelInfo
        mov edx, [xcx].LOCATION.dCharIndex
        mov [xax].$Obj(EditorLine).Selection.dBegIndex, edx   ;Set begin index of 1st target line
        mov [xax].$Obj(EditorLine).Selection.dEndIndex, -1    ;Set end index of 1st target line

        ;Loop through the following target lines
        inc ebx
        .while ebx < dLastLineIndex
          OCall [xsi].Lines::Collection.ItemAt, ebx
          .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
            inc [xsi].dSelectionVisLineCnt
          .endif
          mov [xax].$Obj(EditorLine).Selection.dBegIndex, 0   ;Set begin index to zero
          mov [xax].$Obj(EditorLine).Selection.dEndIndex, -1
          inc ebx
        .endw
        ;Set the last target Line
        OCall [xsi].Lines::Collection.ItemAt, dLastLineIndex
        mov xcx, [xsi].SelectionRange.pEndSelInfo
        mov edx, [xcx].LOCATION.dCharIndex
        mov [xax].$Obj(EditorLine).Selection.dEndIndex, edx
        mov [xax].$Obj(EditorLine).Selection.dBegIndex, 0
      .endif
    .endif
  .endif

  OCall xsi.ManageEditCmds
  mov xcx, [xsi].pFocusedView
  .if xcx != NULL
    OCall xcx::EditorView.CaretHide
  .endif
@@Exit:
  mov eax, [xsi].dSelectionVisLineCnt
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SelectionUncomment
; Purpose:    Uncomment the selected Lines.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Editor.SelectionUncomment, uses xbx xdi xsi
  local dActionGroup:DWORD, pEditorLine:$ObjPtr(EditorLine), dDeletedChars:DWORD

;  DbgText "Editor.SelectionUncomment"
  SetObject xsi
  mov xax, [xsi].SelectionRange.pBegSelInfo
  mov xcx, [xsi].SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov ebx, [xax].LOCATION.dLineIndex                  ;Current line index
    mov edi, [xcx].LOCATION.dLineIndex                  ;Last line index
    mov pEditorLine, NULL
    mov dDeletedChars, 0

    ;Do the job
    mov dActionGroup, $32($OCall([xsi].Actions::ActionCollection.GetNewActionGroup))
    OCall xsi.CreateSelAction, dActionGroup
    .while TRUE
      .break .if ebx >= [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      mov pEditorLine, xax
      mov xdx, [xax].$Obj(EditorLine).pBuffer
      .if [xax].$Obj(EditorLine).dLength != 0 && CHR ptr [xdx] == ";"
        OCall pEditorLine::EditorLine.CharDelete, 0, 1, ebx, dActionGroup
        add dDeletedChars, eax
      .endif
      .break .if ebx == edi
      inc ebx
    .endw

    .if pEditorLine != NULL && dDeletedChars != 0
      mov xcx, [xsi].SelectionRange.pBegSelInfo
      mov [xcx].LOCATION.dCharIndex, 0                  ;First char index
      mov xcx, [xsi].SelectionRange.pEndSelInfo
      mov [xcx].LOCATION.dCharIndex, -1                 ;Last char index
    .endif
    OCall xsi.SelectionSet
    OCall xsi.ManageEditCmds

    invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorLine.SetDirty
; Purpose:    Set the dirty flag.
; Arguments:  Arg1: TRUE to set the flag, otherwise FALSE.
; Return:     Nothing.

Method Editor.SetDirty, uses xbx xsi, dAction:DWORD
  SetObject xsi
  mov [xsi].dVisCountsDirty, TRUE                       ;Lines may have been inserted or removed
  ;Solution Manager: dot of an unsaved file (only when the state changes)
  mov eax, [xsi].dFlags
  and eax, EDF_DIRTY
  .if dAction == FALSE
    .if eax != 0
      lea xcx, $ObjTmpl(Application)
      OCall xcx::Application.RequestOpenMarks
    .endif
  .elseif eax == 0
    lea xcx, $ObjTmpl(Application)
    OCall xcx::Application.RequestOpenMarks
  .endif
  .if dAction == FALSE
    BitClr [xsi].dFlags, EDF_DIRTY
  .else
    BitSet [xsi].dFlags, EDF_DIRTY or EDF_BACKUP_PENDING   ;Each text change, Undo/Redo included
    mov [xsi].dFoldsDirty, TRUE                         ;The text has changed => re-detect folds
    ;Split Editor: the text is shared, so all panes must show the change, not only the one where
    ;it was made. The repaint is deferred, several changes in a row cost one repaint per pane.
    .if [xsi].Displays.dCount > 1
      .ColForEach [xsi].Displays, ebx
        invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, \
                             RDW_INVALIDATE or RDW_ALLCHILDREN
      .ColNext
    .endif
  .endif
  mov xcx, [xsi].pOwner
  OCall [xcx].$Obj(ClientWnd).pOwner::Application.ManageGuiCmds, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method Editor.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CS_HREDRAW or CS_VREDRAW
  m2m WC.lpfnWndProc, $MethodAddr(Editor.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szEditorClassName, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP_CHILD"))
  m2z WC.hIconSm
  m2z WC.hCursor

  invoke RegisterClassExW, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.Store
; Purpose:    Store the streamable instance in a stream object. Descendant objects should redefine
;             this method and store new members.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method Editor.Store, uses xdi xsi, pStream:$ObjPtr(Stream)
  local WP:WINDOWPLACEMENT

  SetObject xsi
  ACall xsi.Store, pStream                              ;Store pSelf, ..., hWnd
;  OCall pStream::Stream.BinWrite32, [xsi].dColorIndex
  invoke GetWindowTextMStr, [xsi].hWnd                  ;Complete text, no length limit
  mov xdi, xax
  .if xdi != NULL
    OCall pStream::Stream.StrWrite, xdi
    invoke MemBlockFree, xdi
  .else
    OCall pStream::Stream.StrWrite, offset cAdeEmptyStr ;Keep the stream layout
  .endif
  mov WP.length_, sizeof WP
  invoke GetWindowPlacement, [xsi].hWnd, addr WP
  OCall pStream::Stream.BinWrite, addr WP, sizeof WP
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorLine.Undo
; Purpose:    Undo action.
; Arguments:  None.
; Return:     Nothing.

Method Editor.Undo, uses xbx xsi
  SetObject xsi
  OCall xsi.CursorsResetAll
  OCall xsi.SelectionResetAll
  OCall [xsi].Actions::ActionCollection.GetUndoAction, 0  ;Get last ACTION in the collection
  .if xax != NULL                                       ;Nothing to undo?
    mov ebx, [xax].ACTION.dGroup                        ;Remenber the group in ebx
    .while xax != NULL                                  ;xax -> ACTION
      mov edx, [xax].ACTION.dAction
      .if edx == AAT_SELECTION
        s2s [xsi].SelectionFst, [xax].ACTION.SelBegLocation, xcx, xdx
        s2s [xsi].SelectionLst, [xax].ACTION.SelEndLocation, xcx, xdx
        OCall xsi.SelectionSet                          ;SelectionSet hides the caret
      .else
        OCall [xax].ACTION.pEditorLine::EditorLine.Undo, xax
      .endif
      OCall [xsi].Actions::ActionCollection.GetUndoAction, ebx  ;Get next ACTION from same group
    .endw
    mov [xsi].dVisCountsDirty, TRUE                     ;Lines and their flags were restored
    invoke EditorClampCaret, xsi

    ;Back at the save point => the text matches the file again
    mov eax, [xsi].Actions.dActionIndex
    .if eax == [xsi].Actions.dSaveIndex
      OCall xsi.SetDirty, FALSE
    .endif
  .endif
  OCall xsi.ManageEditCmds
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.UpdateStatusbar
; Purpose:    Draw new information on the Statusbar.
; Arguments:  None.
; Return:     Nothing.

Method Editor.UpdateStatusbar, uses xbx xdi xsi
  local cTextBuffer[1024]:CHR
  local pContentType:PSTRING, pFileFormat:PSTRING, pLineTermination:PSTRING

;  DbgText "DbgMdiChildTxt.UpdateStatusbar"
  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xbx, [xcx].$Obj(ClientWnd).pOwner                 ;xbx -> Application

  lea xdi, cTextBuffer
  mov eax, [xsi].FileTypeInfo.dContentType
  .if eax == ECT_ASM
    c2m pContentType, $OfsCStr("MASM"), ecx
  .elseif eax == ECT_RES
    c2m pContentType, $OfsCStr("Resource"), ecx
  .elseif eax == ECT_OUT
    c2m pContentType, $OfsCStr("Output"), ecx
  .else
    c2m pContentType, $OfsCStr("Text"), ecx
  .endif
  WriteF xdi, "¦ST", pContentType
  OCall [xbx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 4, addr cTextBuffer, SBT_SUNKEN

  lea xdi, cTextBuffer
  mov eax, [xsi].FileTypeInfo.dFileFormat
  .if eax == EFF_ANSI
    c2m pFileFormat, $OfsCStr("ANSI"), ecx
  .elseif eax == EFF_UTF8
    c2m pFileFormat, $OfsCStr("UTF-8"), ecx
  .elseif eax == EFF_UTF8BOM
    c2m pFileFormat, $OfsCStr("UTF-8 BOM"), ecx
  .elseif eax == EFF_UTF16BOM
    c2m pFileFormat, $OfsCStr("UTF-16 BOM"), ecx
  .elseif eax == EFF_UTF16
    c2m pFileFormat, $OfsCStr("UTF-16"), ecx
  .else
    c2m pFileFormat, $OfsCStr("Unknown"), ecx
  .endif
  mov eax, [xsi].dLineTermination
  .if eax == ELT_LF
    c2m pLineTermination, $OfsCStr("LF"), ecx
  .elseif eax == ELT_CR
    c2m pLineTermination, $OfsCStr("CR"), ecx
  .elseif eax == ELT_NULL
    c2m pLineTermination, $OfsCStr("NULL"), ecx
  .else
    c2m pLineTermination, $OfsCStr("CR+LF"), ecx
  .endif
  WriteF xdi, "¦ST  ¦ST", pFileFormat, pLineTermination
  OCall [xbx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 5, addr cTextBuffer, SBT_SUNKEN

  ;Caret position and selection of the first View
  OCall [xsi].Displays::Collection.ItemAt, 0
  .if xax != NULL
    OCall [xax].$Obj(EditorDisplay).View::EditorView.StatusInfoUpdate, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.WindowProc
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
;             Window HANDLE is passed in pSelf (hidden parameter).

Method Editor.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgMessage uMsg,, "Editor"
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xcx, [xax].CREATESTRUCT.lpCreateParams
    mov xsi, [xcx].MDICREATESTRUCT.lParam
    mrm [xsi].$Obj(MdiChildWnd).hWnd, pSelf, xcx        ;pSelf = hWnd
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWLP_USERDATA wasn't set,
    test xax, xax                                       ;  it returns NULL
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mov xsi, xax
  .endif
  DispatchEvent <DefMDIChildProc, pSelf>                ;xsi -> Object Instance
MethodEnd


; --------------------------------------------------------------------------------------------------
; Procedure:  TextInsertAt
; Purpose:    Insert a text at a location. Line breaks (CR LF, LF or CR) create new lines, the
;             inserted lines keep their own indentation. The selection is not touched.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> LOCATION: in = insertion point, out = location behind the inserted text.
;             Arg3: -> Text (ZTC).
;             Arg4: Action group.
; Return:     Nothing.

TextInsertAt proc uses xbx xdi xsi pEditor:POINTER, pLoc:POINTER, pText:PSTRING, dActionGroup:DWORD
  local pLine:POINTER, dCharIndex:DWORD, dLineIndex:DWORD, dBreakChar:DWORD, dCount:DWORD

  mov xsi, pEditor
  mov xax, pLoc
  m2m dCharIndex, [xax].LOCATION.dCharIndex, ecx
  m2m dLineIndex, [xax].LOCATION.dLineIndex, edx
  mov edx, dLineIndex
  .if edx >= [xsi].$Obj(Editor).Lines.dCount
    ret
  .endif
  OCall [xsi].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
  mov pLine, xax
  mov ecx, [xax].$Obj(EditorLine).dLength
  .if dCharIndex > ecx                                  ;Virtual space => fill with blanks
    sub dCharIndex, ecx
    m2m dCount, dCharIndex, eax
    OCall pLine::EditorLine.SpaceFill, dCount, dLineIndex, dActionGroup
    mov xax, pLine
    m2m dCharIndex, [xax].$Obj(EditorLine).dLength, ecx
  .endif

  mov xdi, pText
  xor ebx, ebx                                          ;ebx = chars of the current piece
  .repeat
    movzx edx, CHR ptr [xdi + sizeof(CHR)*xbx]
    .break .if edx == 0
    .if edx != CR && edx != LF
      inc ebx
    .else
      mov dBreakChar, edx
      .if ebx != 0
        OCall pLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
      .endif
      mov edx, dCharIndex
      add edx, ebx
      mov dCount, edx
      OCall pLine::EditorLine.LineBreak, dCount, dLineIndex, dActionGroup
      .break .if xax == NULL
      mov pLine, xax                                    ;New line
      inc dLineIndex
      mov dCount, ecx                                   ;ecx = auto indentation of LineBreak
      .if ecx != 0
        OCall pLine::EditorLine.CharDelete, 0, dCount, dLineIndex, dActionGroup
      .endif
      lea xdi, [xdi + sizeof(CHR)*xbx + sizeof(CHR)]
      .if dBreakChar == CR && CHR ptr [xdi] == LF
        add xdi, sizeof(CHR)                            ;CR LF
      .endif
      mov dCharIndex, 0
      xor ebx, ebx
    .endif
  .until FALSE
  .if ebx != 0
    OCall pLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
    add dCharIndex, ebx
  .endif
  mov xax, pLoc
  m2m [xax].LOCATION.dCharIndex, dCharIndex, ecx
  m2m [xax].LOCATION.dLineIndex, dLineIndex, edx
  ret
TextInsertAt endp
