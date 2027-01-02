; ==================================================================================================
; Title:      h2inc+_MlCompat.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ ML/ML64 compatibility. The finished translation is corrected just before
;             it is written to the inc-file, so that it can be assembled with UASM and with ML.
; Notes:      ML limitations:
;             1. "ptr _TAG" can't be used before "_TAG typedef NAME"      => "ptr NAME"
;             2. Text items have max. 255 characters, lines max. 512      => "X = (...)" in steps,
;                no spaces between prototype arguments
;             3. RECORDs as structure members damage the memory of ML (A1016), RECORDs have max.
;                32 bits in ML                                            => BYTE ... QWORD
;             4. An inner union/struct that needs padding bytes in front of it damages the memory of
;                ML (A1016)                                 => "align", see list "Inner Alignment"
;             5. Member names can't be equal to some symbols => Name_, see list "ML Member Names"
;             6. A prototype that is declared twice is handled as used and the linker searches it
;                                                            => "@ProtoOnce", see WinAsm.inc
;             7. Equates with a macro call (X equ MAKEINTRESOURCE (n)) fail with ML 8 ("line too
;                long") when they are used                      => "X equ <((n) and 0FFFFh)>"
;             3 and 5 are written in a "ifdef __UASM__" block, nothing changes for UASM.
;             ML checks the line length in skipped conditional blocks too.
; ==================================================================================================


ML_LINE_CHARS       equ 8192                            ;Maximal line length that is processed
ML_TOKEN_CHARS      equ 512
ML_MAX_LINE         equ 480                             ;Maximal line length for ML (512)
ML_MAX_TEXT         equ 240                             ;Maximal text item length for ML (255)

ML_KEY_NONE         equ 0                               ;See ML_GetKey
ML_KEY_CONTAINER    equ 1
ML_KEY_ENDS         equ 2
ML_KEY_RECORD       equ 3
ML_KEY_EQU          equ 4
ML_KEY_DEFPROTO     equ 5
ML_KEY_PROTO        equ 6

.data?
ML_cLine    CHRA      ML_LINE_CHARS dup (?)             ;Current line
ML_cNext    CHRA      ML_LINE_CHARS dup (?)             ;Following line
ML_cWork    CHRA      ML_LINE_CHARS dup (?)
ML_cIndent  CHRA      ML_TOKEN_CHARS dup (?)            ;Leading spaces of the current line
ML_cTok1    CHRA      ML_TOKEN_CHARS dup (?)            ;First 3 words of the current line
ML_cTok2    CHRA      ML_TOKEN_CHARS dup (?)
ML_cTok3    CHRA      ML_TOKEN_CHARS dup (?)
ML_pRest    PSTRINGA  ?                                 ;-> Text behind the second word
ML_pOut     PSTRINGA  ?                                 ;-> Output position
ML_pTags    POINTER   ?                                 ;List: _TAG=NAME
ML_pProtos  POINTER   ?                                 ;List: Prototypes of this file
ML_pDupls   POINTER   ?                                 ;List: Prototypes declared more than once

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_Out, ML_OutEoL
; Purpose:    Append a text to the output buffer.

ML_Out proc pText:PSTRINGA
  invoke StrECopyA, ML_pOut, pText
  mov ML_pOut, xax
  ret
ML_Out endp

ML_OutEoL proc pText:PSTRINGA
  invoke ML_Out, pText
  invoke ML_Out, $OfsCStrA(CRLF)
  ret
ML_OutEoL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_GetLine
; Purpose:    Copy a line without CRLF.
; Arguments:  Arg1: -> Input text.
;             Arg2: -> Line buffer (ML_LINE_CHARS).
; Return:     xax -> Next line or NULL if the line is too long.

ML_GetLine proc uses xdi xsi pText:PSTRINGA, pLine:PSTRINGA
  mov xsi, pText
  mov xdi, pLine
  mov ecx, ML_LINE_CHARS - 1
  .while TRUE
    mov al, [xsi]
    .break .if al == 0
    inc xsi
    .break .if al == 10
    .if al != 13
      mov [xdi], al
      inc xdi
      dec ecx
      .if ZERO?
        mov xdi, pLine
        mov CHRA ptr [xdi], 0
        xor eax, eax
        ret
      .endif
    .endif
  .endw
  mov CHRA ptr [xdi], 0
  mov xax, xsi
  ret
ML_GetLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_GetWord
; Purpose:    Copy the next word. Words are separated by spaces, a comment ends the line.
; Arguments:  Arg1: -> Input text.
;             Arg2: -> Buffer (ML_TOKEN_CHARS). Empty if there are no more words.
; Return:     xax -> Character behind the word.

ML_GetWord proc uses xdi xsi pText:PSTRINGA, pWord:PSTRINGA
  mov xsi, pText
  mov xdi, pWord
  mov ecx, ML_TOKEN_CHARS - 1
  .while CHRA ptr [xsi] == ' '
    inc xsi
  .endw
  .while ecx != 0
    mov al, [xsi]
    .break .if al == 0 || al == ' ' || al == ';'
    mov [xdi], al
    inc xsi
    inc xdi
    dec ecx
  .endw
  mov CHRA ptr [xdi], 0
  mov xax, xsi
  ret
ML_GetWord endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_SplitLine
; Purpose:    Set ML_cIndent, ML_cTok1, ML_cTok2, ML_cTok3 and ML_pRest.
; Arguments:  Arg1: -> Line.
; Return:     Nothing.

ML_SplitLine proc uses xdi xsi pLine:PSTRINGA
  mov xsi, pLine
  lea xdi, ML_cIndent
  mov ecx, ML_TOKEN_CHARS - 1
  .while CHRA ptr [xsi] == ' ' && ecx != 0
    mov CHRA ptr [xdi], ' '
    inc xdi
    inc xsi
    dec ecx
  .endw
  mov CHRA ptr [xdi], 0
  invoke ML_GetWord, xsi, addr ML_cTok1
  invoke ML_GetWord, xax, addr ML_cTok2
  .while CHRA ptr [xax] == ' '
    inc xax
  .endw
  mov ML_pRest, xax
  invoke ML_GetWord, xax, addr ML_cTok3
  ret
ML_SplitLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_GetKey
; Purpose:    Classify a word.
; Arguments:  Arg1: -> Word.
; Return:     eax = ML_KEY_xxx.

ML_GetKey proc uses xsi pWord:PSTRINGA
  mov xsi, pWord
  .if $DoesStringMatchA?([xsi], <struct>)
    mov eax, ML_KEY_CONTAINER
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <union>)
    mov eax, ML_KEY_CONTAINER
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <ends>)
    mov eax, ML_KEY_ENDS
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <record>)
    mov eax, ML_KEY_RECORD
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <equ>)
    mov eax, ML_KEY_EQU
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <@DefProto>)
    mov eax, ML_KEY_DEFPROTO
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <proto>)
    mov eax, ML_KEY_PROTO
    ret
  .endif
  mov eax, ML_KEY_NONE
  ret
ML_GetKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_IsNameChar?
; Purpose:    Check if al is part of a symbol name.
; Return:     ecx = TRUE or FALSE. All other registers are preserved.

ML_IsNameChar? proc
  xor ecx, ecx
  .if (al >= 'a' && al <= 'z') || (al >= 'A' && al <= 'Z') || (al >= '0' && al <= '9') || \
      al == '_' || al == '?' || al == '@' || al == '$'
    inc ecx
  .endif
  ret
ML_IsNameChar? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_CollectTags
; Purpose:    Search all "_TAG typedef NAME" lines, where NAME is a structure, and all prototypes
;             that are declared more than once.
; Arguments:  Arg1: -> Translation.
;             xbx -> IncFile.
; Return:     Nothing.

ML_CollectTags proc uses xdi xsi pText:PSTRINGA
  mov xsi, pText
  .while CHRA ptr [xsi] != 0
    invoke ML_GetLine, xsi, addr ML_cLine
    .if xax == NULL                                     ;Line too long => skip it
      .while CHRA ptr [xsi] != 0 && CHRA ptr [xsi] != 10
        inc xsi
      .endw
      .if CHRA ptr [xsi] == 10
        inc xsi
      .endif
      .continue
    .endif
    mov xsi, xax
    invoke ML_SplitLine, addr ML_cLine
    .if $DoesStringMatchA?(ML_cTok2, <proto>)
      mov xax, ML_pProtos
      OCall xax::List.Search, addr ML_cTok1
      mov edi, eax
      invoke StrLengthA, addr ML_cTok1
      .if edi != FALSE
        invoke InsertStrg, ML_pDupls, addr ML_cTok1, eax
      .else
        invoke InsertStrg, ML_pProtos, addr ML_cTok1, eax
      .endif
      .continue
    .endif
    .continue .if !$DoesStringMatchA?(ML_cTok2, <typedef>)
    mov eax, DWORD ptr ML_cTok1
    .if al != '_'
      and eax, 0FFFFFFh
      .continue .if eax != "gat"                        ;"tag"
    .endif
    invoke StrCompA, addr ML_cTok3, $OfsCStrA("ptr")
    .continue .if eax == 0
    invoke StrCompA, addr ML_cTok3, $OfsCStrA("proto")
    .continue .if eax == 0
    OCall pRunStructs::List.Search, addr ML_cTok3
    .continue .if eax == FALSE
    invoke StrLengthA, addr ML_cTok3
    mov edi, eax
    invoke StrLengthA, addr ML_cTok1
    invoke InsertEqui, ML_pTags, addr ML_cTok1, eax, addr ML_cTok3, edi
  .endw
  ret
ML_CollectTags endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_ReplaceTags
; Purpose:    Replace the names behind "ptr ", ":" and "typedef " that are in the tag list or in the
;             list "ML Pointer Names".
; Arguments:  Arg1: -> Line.
; Return:     Nothing. The line is written with CRLF.

ML_ReplaceTags proc uses xdi xsi pLine:PSTRINGA
  local cName[ML_TOKEN_CHARS]:CHRA, bPtr:DWORD

  mov xsi, pLine
  mov xdi, ML_pOut
  .while CHRA ptr [xsi] != 0
    mov al, [xsi]
    .break .if al == ';'
    .if al == 22h || al == 27h                          ;Skip strings
      mov dl, al
      .repeat
        mov al, [xsi]
        mov [xdi], al
        inc xsi
        inc xdi
      .until CHRA ptr [xsi] == 0 || CHRA ptr [xsi] == dl
      .if CHRA ptr [xsi] == dl
        mov [xdi], dl
        inc xsi
        inc xdi
      .endif
      .continue
    .endif
    invoke ML_IsNameChar?
    .if ecx == FALSE
      mov [xdi], al
      inc xsi
      inc xdi
      .continue
    .endif

    ;Name found, check the text in front of it
    mov bPtr, FALSE
    mov xdx, xsi
    sub xdx, pLine
    .if edx >= 1 && CHRA ptr [xsi - 1] == ':'
      mov bPtr, TRUE
    .elseif edx >= 4 && DWORD ptr [xsi - 4] == " rtp"   ;"ptr "
      mov bPtr, TRUE
    .elseif edx >= 8 && DWORD ptr [xsi - 8] == "epyt" && DWORD ptr [xsi - 4] == " fed"  ;"typedef "
      mov bPtr, TRUE
    .endif

    ;Copy the name
    lea xdx, cName
    .while TRUE
      mov al, [xsi]
      invoke ML_IsNameChar?
      .break .if ecx == FALSE
      lea xcx, cName[sizeof(cName) - 1]
      .break .if xdx >= xcx
      mov [xdx], al
      inc xsi
      inc xdx
    .endw
    mov CHRA ptr [xdx], 0
    .if bPtr != FALSE
      mov xax, ML_pTags
      OCall xax::List.Search, addr cName
      .if eax != FALSE
        mov edx, ecx
        mov xax, ML_pTags
        OCall xax::List.ItemAt, edx
      .else
        OCall pKnwMlPtrNames::List.Search, addr cName
        .if eax != FALSE
          mov edx, ecx
          OCall pKnwMlPtrNames::List.ItemAt, edx
        .endif
      .endif
      .if xax != NULL
        mov edx, [xax - sizeof(DWORD)]
        lea xax, [xax + xdx + sizeof(DWORD)]            ;xax -> New name
        invoke StrECopyA, xdi, xax
        mov xdi, xax
        .continue
      .endif
    .endif
    invoke StrECopyA, xdi, addr cName
    mov xdi, xax
  .endw
  invoke StrECopyA, xdi, xsi                            ;Comment
  mov ML_pOut, xax
  invoke ML_Out, $OfsCStrA(CRLF)
  ret
ML_ReplaceTags endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_GetRecordType
; Purpose:    Get the smallest type for a RECORD.
; Arguments:  Arg1: -> Line with the RECORD definition.
; Return:     xax -> Type name.
;             ecx = Number of bits. 64 if there are symbolic widths.

ML_GetRecordType proc uses xsi pLine:PSTRINGA
  mov xsi, pLine
  xor ecx, ecx
  .while CHRA ptr [xsi] != 0 && CHRA ptr [xsi] != ';'
    .if CHRA ptr [xsi] == ':'
      inc xsi
      xor edx, edx
      .while TRUE
        movzx eax, CHRA ptr [xsi]
        .break .if al == 0 || al == ',' || al == ';'
        .if al != ' '
          .if al < '0' || al > '9'
            mov ecx, 64
            jmp @F
          .endif
          lea edx, [edx + 4*edx]
          lea edx, [eax + 2*edx - '0']
        .endif
        inc xsi
      .endw
      add ecx, edx
    .else
      inc xsi
    .endif
  .endw
@@:
  .if ecx <= 8
    lea xax, $OfsCStrA("BYTE")
  .elseif ecx <= 16
    lea xax, $OfsCStrA("WORD")
  .elseif ecx <= 32
    lea xax, $OfsCStrA("DWORD")
  .else
    lea xax, $OfsCStrA("QWORD")
  .endif
  ret
ML_GetRecordType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_WriteRecord
; Purpose:    Write a RECORD definition (ML_cLine) and the member that uses it (ML_cNext).
; Return:     eax = TRUE if both lines were written, otherwise FALSE.

ML_WriteRecord proc uses xbx xdi xsi
  local pType:PSTRINGA, dBits:DWORD, bLong:DWORD
  local cWord1[ML_TOKEN_CHARS]:CHRA, cWord2[ML_TOKEN_CHARS]:CHRA, cWord3[ML_TOKEN_CHARS]:CHRA

  ;The next line must be "[Name] RecordName <>"
  invoke ML_GetWord, addr ML_cNext, addr cWord1
  invoke ML_GetWord, xax, addr cWord2
  invoke ML_GetWord, xax, addr cWord3
  lea xbx, cWord1
  lea xdi, cWord2
  lea xsi, szEmpty                                      ;xsi -> Member name
  .if cWord3 != 0
    mov xsi, xbx
    mov xbx, xdi
    lea xdi, cWord3
  .endif
  .if WORD ptr [xdi] != 3E3Ch                           ;"<>"
    xor eax, eax
    ret
  .endif
  invoke StrCompA, xbx, addr ML_cTok1
  .if eax != 0
    xor eax, eax
    ret
  .endif

  mov pType, $invoke(ML_GetRecordType, addr ML_cLine)
  mov dBits, ecx
  invoke StrLengthA, addr ML_cLine
  xor ecx, ecx
  .if eax > ML_MAX_LINE || dBits > 32
    inc ecx
  .endif
  mov bLong, ecx

  .if bLong == FALSE
    invoke ML_OutEoL, addr ML_cLine
  .endif
  invoke ML_Out, addr ML_cIndent
  invoke ML_OutEoL, $OfsCStrA("ifdef __UASM__")
  .if bLong != FALSE                                    ;ML can't read it => one field per line
    lea xdi, ML_cLine
    mov xbx, ML_pOut
    .while CHRA ptr [xdi] != 0 && CHRA ptr [xdi] != ';'
      mov al, [xdi]
      mov [xbx], al
      inc xdi
      inc xbx
      .if al == ',' && CHRA ptr [xdi] == ' '
        mov DWORD ptr [xbx], 0A0D5C20h                  ;" \", CRLF
        add xbx, 4
        inc xdi
      .endif
    .endw
    mov CHRA ptr [xbx], 0
    mov ML_pOut, xbx
    invoke ML_Out, $OfsCStrA(CRLF)
  .endif
  invoke ML_OutEoL, addr ML_cNext
  invoke ML_Out, addr ML_cIndent
  invoke ML_OutEoL, $OfsCStrA("else")
  invoke ML_Out, addr ML_cIndent
  .if CHRA ptr [xsi] != 0
    invoke ML_Out, xsi
    invoke ML_Out, $OfsCStrA(" ")
  .endif
  invoke ML_Out, pType
  invoke ML_OutEoL, $OfsCStrA(" ?")
  invoke ML_Out, addr ML_cIndent
  invoke ML_OutEoL, $OfsCStrA("endif")
  mov eax, TRUE
  ret
ML_WriteRecord endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_WriteMember
; Purpose:    Write a member (ML_cLine), that needs another name in ML.
; Arguments:  Arg1: 64 => only in ML64, otherwise in all ML versions.
; Return:     Nothing.

ML_WriteMember proc dBitness:DWORD
  invoke ML_Out, addr ML_cIndent
  .if dBitness == 64
    invoke ML_OutEoL, $OfsCStrA("if Defined(__UASM__) or (TARGET_BITNESS eq 32)")
  .else
    invoke ML_OutEoL, $OfsCStrA("ifdef __UASM__")
  .endif
  invoke ML_ReplaceTags, addr ML_cLine
  invoke ML_Out, addr ML_cIndent
  invoke ML_OutEoL, $OfsCStrA("else")
  invoke ML_Out, addr ML_cIndent
  invoke ML_Out, addr ML_cTok1
  invoke ML_Out, $OfsCStrA("_ ")
  invoke ML_Out, addr ML_cTok2
  invoke ML_Out, $OfsCStrA(" ")
  invoke ML_OutEoL, ML_pRest
  invoke ML_Out, addr ML_cIndent
  invoke ML_OutEoL, $OfsCStrA("endif")
  ret
ML_WriteMember endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_WriteLongEquate
; Purpose:    Write "X equ (...)" with a long expression as "X = (...)". If it doesn't fit in a line,
;             "A or B or C ..." is calculated in steps.
; Return:     eax = TRUE if the line was written, otherwise FALSE.

ML_WriteLongEquate proc uses xbx xdi xsi
  local dDepth:DWORD, pStart:PSTRINGA, pLast:PSTRINGA, pEnd:PSTRINGA

  ;Find the closing parenthesis
  mov xsi, ML_pRest
  mov dDepth, 0
  .while TRUE
    mov al, [xsi]
    .if al == 0 || al == ';' || al == 22h || al == 27h || al == 3Ch
      xor eax, eax
      ret
    .endif
    inc xsi
    .if al == '('
      .if CHRA ptr [xsi] == ')'                         ;C function call, can't be calculated
        xor eax, eax
        ret
      .endif
      inc dDepth
    .elseif al == ')'
      dec dDepth
      .break .if ZERO?
    .endif
  .endw
  mov pEnd, xsi                                         ;-> Behind ')'
  mov xdi, xsi
  .while CHRA ptr [xsi] == ' '
    inc xsi
  .endw
  .if CHRA ptr [xsi] != 0 && CHRA ptr [xsi] != ';'      ;e.g. "(A) or (B)"
    xor eax, eax
    ret
  .endif

  invoke StrLengthA, addr ML_cLine
  .if eax <= ML_MAX_LINE
    invoke ML_Out, addr ML_cIndent
    invoke ML_Out, addr ML_cTok1
    invoke ML_Out, $OfsCStrA(" = ")
    invoke ML_OutEoL, ML_pRest
    mov eax, TRUE
    ret
  .endif

  ;Split it at " or ", not inside of inner parentheses
  mov xsi, ML_pRest
  inc xsi
  mov pStart, xsi
  mov pLast, NULL
  mov dDepth, 0
  xor ebx, ebx                                          ;First part
  .while TRUE
    mov al, [xsi]
    .if al == '('
      inc dDepth
    .elseif al == ')'
      dec dDepth
    .endif
    .if dDepth == 0 && DWORD ptr [xsi] == " ro " && xsi != pStart
      mov pLast, xsi
    .endif
    inc xsi
    mov xax, xsi
    sub xax, pStart
    mov xcx, pEnd
    dec xcx
    .if xsi >= xcx || (eax >= ML_MAX_TEXT && pLast != NULL)
      .if xsi >= xcx
        mov pLast, xcx
      .endif
      invoke ML_Out, addr ML_cIndent
      invoke ML_Out, addr ML_cTok1
      invoke ML_Out, $OfsCStrA(" = (")
      .if ebx != 0
        invoke ML_Out, addr ML_cTok1
        invoke ML_Out, $OfsCStrA(" or ")
      .endif
      inc ebx
      mov xsi, pLast
      mov al, [xsi]
      mov CHRA ptr [xsi], 0
      mov ML_cWork, al
      invoke ML_Out, pStart
      mov al, ML_cWork
      mov [xsi], al
      invoke ML_OutEoL, $OfsCStrA(")")
      mov xcx, pEnd
      dec xcx
      .break .if xsi >= xcx
      add xsi, 4
      mov pStart, xsi
      mov pLast, NULL
    .endif
  .endw
  mov eax, TRUE
  ret
ML_WriteLongEquate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_WriteResourceEquate
; Purpose:    Write "X equ MAKEINTRESOURCE (n)" as "X equ <((n) and 0FFFFh)>".
; Return:     eax = TRUE if the line was written, otherwise FALSE.

ML_WriteResourceEquate proc uses xdi
  invoke StrCompA, addr ML_cTok3, $OfsCStrA("MAKEINTRESOURCE")
  .if eax != 0
    xor eax, eax
    ret
  .endif
  mov xdi, ML_pRest
  add xdi, 15                                           ;Skip "MAKEINTRESOURCE"
  .while CHRA ptr [xdi] == ' '
    inc xdi
  .endw
  .if CHRA ptr [xdi] != '('
    xor eax, eax
    ret
  .endif
  invoke StrLengthA, xdi
  .while eax != 0 && CHRA ptr [xdi + xax - 1] == ' '
    dec eax
    mov CHRA ptr [xdi + xax], 0
  .endw
  .if eax == 0 || CHRA ptr [xdi + xax - 1] != ')'       ;e.g. a comment
    xor eax, eax
    ret
  .endif
  invoke ML_Out, addr ML_cIndent
  invoke ML_Out, addr ML_cTok1
  invoke ML_Out, $OfsCStrA(" equ <(")
  invoke ML_Out, xdi
  invoke ML_OutEoL, $OfsCStrA(" and 0FFFFh)>")
  mov eax, TRUE
  ret
ML_WriteResourceEquate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_ShortenPrototype
; Purpose:    Remove the spaces between the arguments of a long @DefProto line (ML_cLine). If that's
;             not enough, the pointer types (P..., LP...) are written as "ptr".
; Return:     Nothing.

ML_ShortenPrototype proc uses xdi xsi
  local dLevel:DWORD

  mov dLevel, 0
  .while TRUE
    invoke StrLengthA, addr ML_cLine
    .break .if eax <= ML_MAX_TEXT || dLevel >= 2
    .break .if eax <= ML_MAX_TEXT + 10 && dLevel == 1
    inc dLevel
    invoke StrCopyA, addr ML_cWork, addr ML_cLine
    lea xsi, ML_cWork
    lea xdi, ML_cLine
    .while CHRA ptr [xsi] != 0
      .if dLevel == 1
        .if CHRA ptr [xsi] == ',' && CHRA ptr [xsi + 1] == ' ' && CHRA ptr [xsi + 2] == ':'
          mov CHRA ptr [xdi], ','
          inc xdi
          add xsi, 2
          .continue
        .endif
      .elseif CHRA ptr [xsi] == ':' && (CHRA ptr [xsi + 1] == 'P' || \
                                        (CHRA ptr [xsi + 1] == 'L' && CHRA ptr [xsi + 2] == 'P'))
        mov DWORD ptr [xdi], "rtp:"                     ;":ptr"
        add xdi, 4
        .repeat
          inc xsi
          mov al, [xsi]
          invoke ML_IsNameChar?
        .until ecx == FALSE
        .continue
      .endif
      mov al, [xsi]
      mov [xdi], al
      inc xsi
      inc xdi
    .endw
    mov CHRA ptr [xdi], 0
  .endw
  ret
ML_ShortenPrototype endp

.const
MlProtoSuffixes label CHRA                              ;ZTC separated
  CHRA "_UserSize", 0, "_UserMarshal", 0, "_UserUnmarshal", 0, "_UserFree", 0
  CHRA "_UserSize64", 0, "_UserMarshal64", 0, "_UserUnmarshal64", 0, "_UserFree64", 0
  CHRA "_Proxy", 0, "_Stub", 0
  CHRA 0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_EndsWith?
; Purpose:    Check the end of a string.
; Arguments:  Arg1: -> String.
;             Arg2: -> Suffix.
; Return:     eax = TRUE or FALSE.

ML_EndsWith? proc uses xdi pString:PSTRINGA, pSuffix:PSTRINGA
  invoke StrLengthA, pSuffix
  mov edi, eax
  invoke StrLengthA, pString
  .if eax < edi
    xor eax, eax
    ret
  .endif
  sub eax, edi
  add xax, pString
  invoke StrCompA, xax, pSuffix
  .if eax == 0
    inc eax
  .else
    xor eax, eax
  .endif
  ret
ML_EndsWith? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ML_CheckProto
; Purpose:    Change "Name proto ..." (ML_cLine) to "@ProtoOnce Name, <...>" if the prototype is
;             declared more than once. MIDL repeats X_UserSize, X_Proxy, X_Stub, etc. in several files.
; Return:     Nothing.

ML_CheckProto proc uses xdi xsi
  local pComment:PSTRINGA

  invoke StrLengthA, addr ML_cLine
  .if eax > ML_MAX_TEXT
    ret
  .endif

  mov xax, ML_pDupls
  OCall xax::List.Search, addr ML_cTok1
  mov edi, eax
  lea xsi, MlProtoSuffixes
  .while edi == FALSE && CHRA ptr [xsi] != 0
    invoke ML_EndsWith?, addr ML_cTok1, xsi
    mov edi, eax
    invoke StrLengthA, xsi
    lea xsi, [xsi + xax + 1]
  .endw
  .if edi == FALSE
    ret
  .endif

  ;Only simple arguments
  mov xsi, ML_pRest
  .while TRUE
    mov al, [xsi]
    .break .if al == 0 || al == ';'
    invoke ML_IsNameChar?
    .if ecx == FALSE && al != ' ' && al != ',' && al != ':'
      ret
    .endif
    inc xsi
  .endw
  mov pComment, xsi

  ;Build the new line without trailing spaces
  mov xdi, $invoke(StrECopyA, addr ML_cWork, addr ML_cIndent)
  mov xdi, $invoke(StrECopyA, xdi, $OfsCStrA("@ProtoOnce "))
  mov xdi, $invoke(StrECopyA, xdi, addr ML_cTok1)
  mov xdi, $invoke(StrECopyA, xdi, $OfsCStrA(", ", 3Ch))
  mov xsi, ML_pRest
  .while xsi < pComment
    mov al, [xsi]
    mov [xdi], al
    inc xsi
    inc xdi
  .endw
  .while CHRA ptr [xdi - 1] == ' '
    dec xdi
  .endw
  mov CHRA ptr [xdi], 3Eh
  inc xdi
  mov xax, pComment
  .if CHRA ptr [xax] != 0
    mov CHRA ptr [xdi], ' '
    inc xdi
  .endif
  invoke StrCopyA, xdi, pComment
  invoke StrCopyA, addr ML_cLine, addr ML_cWork
  ret
ML_CheckProto endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MlCompat
; Purpose:    Correct the translation for ML.
; Arguments:  Arg1: -> Translation, ZTC terminated.
;             xbx -> IncFile.
; Return:     xax -> New buffer, must be freed with MemFree. NULL if failed.

MlCompat proc uses xdi xsi pText:PSTRINGA
  local pBuffer:POINTER, dDepth:DWORD, dAlign:SDWORD, pNext:PSTRINGA
  local dKey1:DWORD, dKey2:DWORD

  invoke StrLengthA, pText
  lea edi, [4*eax + 65536]
  MemAlloc edi
  .if xax == NULL
    ret
  .endif
  mov pBuffer, xax
  mov ML_pOut, xax
  mov CHRA ptr [xax], 0

  mov ML_pTags, $New(List)
  OCall xax::List.Init, NULL, 200, 200, CF_CNV
  mov ML_pProtos, $New(List)
  OCall xax::List.Init, NULL, 500, 500, CF_SNG
  mov ML_pDupls, $New(List)
  OCall xax::List.Init, NULL, 100, 100, CF_SNG
  invoke ML_CollectTags, pText

  mov dDepth, 0
  mov dAlign, -1
  mov xsi, pText
  .while CHRA ptr [xsi] != 0
    invoke ML_GetLine, xsi, addr ML_cLine
    .if xax == NULL                                     ;Line too long => copy it
      mov xdi, ML_pOut
      .while CHRA ptr [xsi] != 0
        lodsb
        stosb
        .break .if al == 10
      .endw
      mov CHRA ptr [xdi], 0
      mov ML_pOut, xdi
      .continue
    .endif
    mov xsi, xax
    invoke ML_SplitLine, addr ML_cLine
    .if ML_cTok1 == 0                                   ;Empty or comment
      invoke ML_OutEoL, addr ML_cLine
      .continue
    .endif

    ;Structures -------------------------------------------------------------------------
    invoke ML_GetKey, addr ML_cTok1
    mov dKey1, eax
    invoke ML_GetKey, addr ML_cTok2
    mov dKey2, eax
    .if dKey2 == ML_KEY_CONTAINER                       ;"Name struct"
      mov dDepth, 1
      mov dAlign, -1
      OCall pKnwMlAligns::List.Search, addr ML_cTok1
      .if eax != FALSE
        mov edx, ecx
        OCall pKnwMlAligns::List.ItemAt, edx
        mov edx, [xax - sizeof(DWORD)]
        m2m dAlign, DWORD ptr [xax + xdx], ecx
      .endif

    .elseif dDepth != 0
      .if dKey1 == ML_KEY_CONTAINER                     ;"struct [Name]"
        .if dDepth == 1 && dAlign >= 0
          invoke ML_Out, addr ML_cIndent
          .if dAlign == 0
            invoke ML_OutEoL, $OfsCStrA("align TARGET_BITNESS/8")
          .else
            invoke wsprintfA, addr ML_cWork, $OfsCStrA("align %u"), dAlign
            invoke ML_OutEoL, addr ML_cWork
          .endif
        .endif
        inc dDepth
      .elseif dKey1 == ML_KEY_ENDS
        dec dDepth
      .elseif dKey2 == ML_KEY_ENDS
        mov dDepth, 0

      .elseif dKey2 == ML_KEY_RECORD
        mov pNext, $invoke(ML_GetLine, xsi, addr ML_cNext)
        .if xax != NULL
          invoke ML_WriteRecord
          .if eax != FALSE
            mov xsi, pNext
            .continue
          .endif
        .endif

      .elseif ML_cTok3 != 0 && dKey2 != ML_KEY_EQU
        OCall pKnwMlMembers::List.Search, addr ML_cTok1
        .if eax != FALSE
          mov edx, ecx
          OCall pKnwMlMembers::List.ItemAt, edx
          mov edx, [xax - sizeof(DWORD)]
          invoke ML_WriteMember, DWORD ptr [xax + xdx]
          .continue
        .endif
      .endif
    .endif

    .if dDepth == 0 && dKey2 == ML_KEY_PROTO
      invoke ML_CheckProto
    .endif

    .if dKey2 == ML_KEY_EQU
      invoke ML_WriteResourceEquate
      .continue .if eax != FALSE
    .endif

    ;Long lines -------------------------------------------------------------------------
    invoke StrLengthA, addr ML_cLine
    .if eax > ML_MAX_TEXT
      .if dKey1 == ML_KEY_DEFPROTO
        invoke ML_ShortenPrototype
      .elseif dKey2 == ML_KEY_EQU
        mov xax, ML_pRest
        .if CHRA ptr [xax] == '('
          invoke ML_WriteLongEquate
          .continue .if eax != FALSE
        .endif
      .endif
    .endif

    invoke ML_ReplaceTags, addr ML_cLine
  .endw

  Destroy ML_pDupls::List.Done
  Destroy ML_pProtos::List.Done
  Destroy ML_pTags::List.Done
  mov xax, pBuffer
  ret
MlCompat endp
