; ==================================================================================================
; Title:      h2inc+_RenderComInterface.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ COM interface translation procedures.
; Notes:      COM interfaces are rendered using the ObjAsm COM macros (COM.inc):
;               COM_INTERFACE_BEG IfcName, AncName, <IID>
;                 COM_MTD_STD MtdName, Args
;               COM_INTERFACE_END
;             - The first method argument (This) is implicit and is therefore omitted.
;             - Methods inherited from the ancestor interface are not repeated.
;             - MIDL "interface IFoo {CONST_VTBL struct IFooVtbl *lpVtbl;};" structs are dropped.
;             - Method counts of rendered interfaces are stored in H2I_NewIfcs.lst. They are
;               needed to skip the inherited methods of classic DECLARE_INTERFACE_ declarations.
;             - IIDs found are stored in H2I_NewIIDs.lst.
;             - Known values (H2I_KnwIfcs.lst / [Interface Method Count] and
;               H2I_KnwIIDs.lst / [Interface IIDs]) take precedence over the new ones.
; ==================================================================================================


.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ComGetMethodCount
; Purpose:    Return the number of methods of an interface, including the inherited ones.
; Arguments:  Arg1: -> Interface name.
;             xbx -> IncFile.
; Return:     eax = Method count or -1 if unknown.

ComGetMethodCount proc pIfcName:PSTRINGA
  OCall pKnwInterfaces::List.Search, pIfcName           ;Known interfaces first
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwInterfaces::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = length
    mov eax, [xax + xdx]                                ;eax = method count
    ret
  .endif
  OCall pNewInterfaces::List.Search, pIfcName
  .if eax != FALSE
    mov edx, ecx
    OCall pNewInterfaces::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = length
    mov eax, [xax + xdx]                                ;eax = method count
    ret
  .endif
  mov xax, pIfcName
  .if $DoesStringMatchA?([xax], <IUnknown>)
    mov eax, 3
    ret
  .endif
  mov xax, pIfcName
  .if $DoesStringMatchA?([xax], <IDispatch>)
    mov eax, 7
    ret
  .endif
  mov eax, -1
  ret
ComGetMethodCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComSetMethodCount
; Purpose:    Store the number of methods of an interface, including the inherited ones.
; Arguments:  Arg1: -> Interface name.
;             Arg2: Method count.
;             xbx -> IncFile.
; Return:     Nothing.

ComSetMethodCount proc pIfcName:PSTRINGA, dCount:DWORD
  mov xax, pIfcName
  .if CHRA ptr [xax] != 0
    OCall pKnwInterfaces::List.Search, pIfcName         ;Known interfaces are not modified
    .if eax != FALSE
      ret
    .endif
    OCall pNewInterfaces::List.Search, pIfcName
    .if eax != FALSE
      mov edx, ecx
      OCall pNewInterfaces::List.ItemAt, edx
      mov edx, [xax - sizeof(DWORD)]                    ;edx = length
      mov ecx, dCount
      mov [xax + xdx], ecx                              ;Update the method count
    .else
      invoke StrLengthA, pIfcName
      invoke InsertAttr, pNewInterfaces, pIfcName, eax, dCount
    .endif
  .endif
  ret
ComSetMethodCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComScanVtbl
; Purpose:    Check if a struct is a MIDL generated interface vtable and get its ancestor.
;             typedef struct IFooVtbl
;             {
;               BEGIN_INTERFACE
;               DECLSPEC_XFGVIRT(IUnknown, QueryInterface)
;               HRESULT (STDMETHODCALLTYPE *QueryInterface)(IFoo * This, REFIID riid, void **ppv);
;               ...
;               END_INTERFACE
;             } IFooVtbl;
;             The ancestor is the declaring interface (DECLSPEC_XFGVIRT) of the last method that
;             is not declared by the interface itself.
; Arguments:  Arg1: -> Struct name.
;             xbx -> IncFile. The input stream is positioned after '{'.
; Return:     eax = TRUE if it is an interface vtable, otherwise FALSE.
;             If TRUE: bComMode = COM_MODE_MIDL, cComIfc = interface name, cComAnc = ancestor.

ComScanVtbl proc uses xdi xsi pName:PSTRINGA
  local InpStat:INP_STAT, pToken:PTOKEN
  local dDepth:DWORD, dCount:DWORD, bFirst:DWORD, bEOF:DWORD

  invoke StrLengthA, pName
  cmp eax, 4
  jbe @NoCom
  cmp eax, MAX_NAME_CHARS
  jae @NoCom
  mov xcx, pName
  cmp DWORD ptr [xcx + xax - 4], "lbtV"                 ;Name must end with "Vtbl"
  jne @NoCom
  sub eax, 4
  lea xdi, [xbx].$Obj(IncFile).cComIfc
  invoke StrCCopyA, xdi, pName, eax                     ;Interface name = name without "Vtbl"
  mov [xbx].$Obj(IncFile).cComAnc, 0

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  movzx eax, [xbx].$Obj(IncFile).bEOF
  mov bEOF, eax
  inc [xbx].$Obj(IncFile).bSkipLinePP

  mov dDepth, 1
  mov dCount, 0
  mov bFirst, TRUE
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    .break .if xax == NULL
    .continue .if !IsIfLevelActive?(InpStat)
    mov pToken, xax
    .if bFirst != FALSE                                 ;First token must be BEGIN_INTERFACE
      mov bFirst, FALSE
      mov xax, pToken
      .break .if !$DoesStringMatchA?([xax], <BEGIN_INTERFACE>)
      .continue
    .endif

    mov xax, pToken
    mov cl, [xax]
    .if cl == '{'
      inc dDepth
    .elseif cl == '}'
      dec dDepth
      .break .if ZERO?
    .elseif cl == ';'
      .if dDepth == 1
        inc dCount                                      ;Count the methods
      .endif
    .else
      .if $DoesStringMatchA?([xax], <DECLSPEC_XFGVIRT>)
        OCall xbx::IncFile.GetNextTokenC
        .break .if xax == NULL
        .if CHRA ptr [xax] == '('
          OCall xbx::IncFile.GetNextTokenC              ;xax -> declaring interface
          .break .if xax == NULL
          mov xsi, xax
          lea xax, [xbx].$Obj(IncFile).cComIfc
          invoke StrCompA, xsi, xax
          .if eax != 0                                  ;Declared by an ancestor
            lea xax, [xbx].$Obj(IncFile).cComAnc
            invoke StrCCopyA, xax, xsi, MAX_NAME_CHARS - 1
          .endif
        .endif
      .endif
    .endif
  .endw

  dec [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, bEOF
  mov [xbx].$Obj(IncFile).bEOF, al

  .if dDepth != 0                                       ;Not a MIDL vtable
    mov [xbx].$Obj(IncFile).cComIfc, 0
    mov [xbx].$Obj(IncFile).cComAnc, 0
    jmp @NoCom
  .endif

  mov [xbx].$Obj(IncFile).bComMode, COM_MODE_MIDL
  mov [xbx].$Obj(IncFile).cComDecl, 0
  lea xax, [xbx].$Obj(IncFile).cComIfc
  invoke ComSetMethodCount, xax, dCount
  mov eax, TRUE
  ret

@NoCom:
  xor eax, eax
  ret
ComScanVtbl endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderComInterfaceBeg
; Purpose:    Render a classic interface declaration header.
;             DECLARE_INTERFACE(IFoo)
;             DECLARE_INTERFACE_(IFoo, IBase)
;             DECLARE_INTERFACE_IID(IFoo, "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx")
;             DECLARE_INTERFACE_IID_(IFoo, IBase, "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx")
;             The block that follows is terminated with COM_INTERFACE_END (see RenderC).
; Arguments:  xbx -> IncFile.
; Return:     eax = TRUE if rendered, otherwise FALSE (no macro invocation).

RenderComInterfaceBeg proc uses xdi xsi
  local pIfc:PSTRINGA, pAnc:PSTRINGA, cIID[64]:CHRA

  OCall xbx::IncFile.PeekNextTokenC
  .if xax == NULL || CHRA ptr [xax] != '('
    xor eax, eax
    ret
  .endif
  OCall xbx::IncFile.GetNextTokenC                      ;Consume '('

  mov pIfc, NULL
  mov pAnc, NULL
  mov cIID, 0
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    .if xax == NULL
      inc [xbx].$Obj(IncFile).dErrorCount
      OCall xbx::IncFile.StmWriteError
      xor eax, eax
      ret
    .endif
    .break .if CHRA ptr [xax] == ')'
    .continue .if CHRA ptr [xax] == ','
    .if CHRA ptr [xax] == '"'                           ;IID string literal
      lea xsi, [xax + sizeof(CHRA)]
      invoke StrCCopyA, addr cIID, xsi, lengthof(cIID) - 1
      invoke StrLengthA, addr cIID
      .if eax != 0 && cIID[xax - 1] == '"'
        mov cIID[xax - 1], 0                            ;Remove trailing quote
      .endif
    .else
      .if pIfc == NULL
        mov pIfc, xax
      .else
        mov pAnc, xax
      .endif
    .endif
  .endw

  .if pIfc == NULL
    OCall xbx::IncFile.ShowError, $OfsCStr("RenderComInterfaceBeg")
    OCall xbx::IncFile.StmWriteError
    mov eax, TRUE
    ret
  .endif

  lea xdi, [xbx].$Obj(IncFile).cComIfc
  invoke StrCCopyA, xdi, pIfc, MAX_NAME_CHARS - 1
  lea xdi, [xbx].$Obj(IncFile).cComAnc
  mov CHRA ptr [xdi], 0
  mov [xbx].$Obj(IncFile).dComSkip, 0
  mov [xbx].$Obj(IncFile).dComCount, 0
  .if pAnc != NULL
    invoke ComGetMethodCount, pAnc
    .if eax == -1
      OCall xbx::IncFile.ShowWarning, WARNING_MAYOR, \
            $OfsCStr("Unknown ancestor '%hs' of interface '%hs', inherited methods are kept"), \
            pAnc, pIfc
    .else
      mov [xbx].$Obj(IncFile).dComSkip, eax
      invoke StrCCopyA, xdi, pAnc, MAX_NAME_CHARS - 1
    .endif
  .endif

  invoke ComWriteHeader, addr cIID

  mov [xbx].$Obj(IncFile).bComMode, COM_MODE_CLASSIC
  mov [xbx].$Obj(IncFile).bInsideInterface, TRUE
  lea xax, szComInterface
  mov [xbx].$Obj(IncFile).pEndMacro, xax                ;=> COM_INTERFACE_END
  mov eax, [xbx].$Obj(IncFile).dBraces
  mov [xbx].$Obj(IncFile).dBlockLevel, eax
  inc [xbx].$Obj(IncFile).dIndentation
  mov eax, TRUE
  ret
RenderComInterfaceBeg endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipComInterfaceStruct
; Purpose:    Skip a MIDL interface struct: interface IFoo {CONST_VTBL struct IFooVtbl *lpVtbl;};
; Arguments:  xbx -> IncFile. The input stream is positioned after "interface".
; Return:     eax = TRUE if skipped, otherwise FALSE (input stream unchanged).

SkipComInterfaceStruct proc
  local InpStat:INP_STAT, bEOF:DWORD

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  movzx eax, [xbx].$Obj(IncFile).bEOF
  mov bEOF, eax
  inc [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.GetNextTokenC                      ;Interface name
  .if xax != NULL
    IsValidName? xax
    .if eax != FALSE
      OCall xbx::IncFile.GetNextTokenC
      .if xax != NULL && CHRA ptr [xax] == '{'
        invoke SkipBraces, '{', '}'                     ;Consume up to the matching '}'
        dec [xbx].$Obj(IncFile).bSkipLinePP
        mov eax, TRUE                                   ;';' is consumed by the caller
        ret
      .endif
    .endif
  .endif
  dec [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, bEOF
  mov [xbx].$Obj(IncFile).bEOF, al
  xor eax, eax
  ret
SkipComInterfaceStruct endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComNextToken
; Purpose:    Return the next significant token of the raw token stream (no PP processing).
; Arguments:  Arg1: -> Current token.
; Return:     xax -> Next token or NULL if the end of the stream is reached.

ComNextToken proc pToken:PTOKEN
  mov xax, pToken
  .repeat
    .while CHRA ptr [xax] != 0                          ;Skip current token
      inc xax
    .endw
    inc xax
    .if CHRA ptr [xax] == 0                             ;End of stream
      xor eax, eax
      ret
    .endif
    mov cl, [xax]
  .until cl < PCT_EOL && cl != 5Ch                      ;Skip EOL, comments, "\", etc.
  ret
ComNextToken endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComParseNum
; Purpose:    Convert a C number token (decimal, 0x... or ...h) to a DWORD.
; Arguments:  Arg1: -> Number token.
; Return:     eax = Value.

ComParseNum proc uses xsi pToken:PTOKEN
  mov xsi, pToken
  xor eax, eax
  mov cx, [xsi]
  or ch, 20h
  .if cx == "x0"                                        ;0x prefix
    add xsi, 2
    jmp @Hex
  .endif
  invoke StrLengthA, xsi
  .if eax != 0
    mov cl, [xsi + xax - 1]
    or cl, 20h
    .if cl == 'h'                                       ;MASM hex notation
      xor eax, eax
      jmp @Hex
    .endif
  .endif
  xor eax, eax
  .while TRUE                                           ;Decimal
    movzx ecx, CHRA ptr [xsi]
    sub ecx, '0'
    .break .if ecx > 9
    imul eax, 10
    add eax, ecx
    inc xsi
  .endw
  ret

@Hex:
  .while TRUE
    movzx ecx, CHRA ptr [xsi]
    .if ecx >= '0' && ecx <= '9'
      sub ecx, '0'
    .else
      or ecx, 20h
      .break .if ecx < 'a' || ecx > 'f'
      sub ecx, 'a' - 10
    .endif
    shl eax, 4
    add eax, ecx
    inc xsi
  .endw
  ret
ComParseNum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComFindIID
; Purpose:    Search the IID of the current interface (cComIfc) backwards in the token stream:
;               MIDL_INTERFACE("xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx") IFoo
;               DEFINE_GUID(IID_IFoo, 0x..., 0x..., 0x..., 0x.., 0x.., 0x.., 0x.., 0x.., 0x.., 0x.., 0x..)
; Arguments:  Arg1: -> Buffer receiving the IID string (at least 64 chars).
;             xbx -> IncFile.
; Return:     eax = TRUE if found, otherwise FALSE.

ComFindIID proc uses xdi xsi pBuffer:PSTRINGA
  local pStart:POINTER, pLiteral:PTOKEN, dValues[11]:DWORD
  local cIIDName[MAX_NAME_CHARS + 8]:CHRA

  mov xax, pBuffer
  mov CHRA ptr [xax], 0
  lea xsi, [xbx].$Obj(IncFile).cComIfc
  invoke wsprintfA, addr cIIDName, $OfsCStrA("IID_%hs"), xsi

  mov xax, [xbx].$Obj(IncFile).pStmBuffer1
  mov pStart, xax
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while TRUE
    .break .if xsi <= pStart
    dec xsi
    mov xax, pStart
    .if xsi != xax
      .continue .if CHRA ptr [xsi - 1] != 0             ;Not the beginning of a token
    .endif

    .if CHRA ptr [xsi] == 'M'
      .if $DoesStringMatchA?([xsi], <MIDL_INTERFACE>)
        invoke ComNextToken, xsi
        .continue .if xax == NULL || CHRA ptr [xax] != '('
        invoke ComNextToken, xax
        .continue .if xax == NULL || CHRA ptr [xax] != '"'
        mov pLiteral, xax
        invoke ComNextToken, xax
        .continue .if xax == NULL || CHRA ptr [xax] != ')'
        invoke ComNextToken, xax
        .continue .if xax == NULL
        lea xdx, [xbx].$Obj(IncFile).cComIfc
        invoke StrCompA, xax, xdx
        .continue .if eax != 0
        mov xdi, pLiteral
        inc xdi                                         ;Skip leading quote
        invoke StrCCopyA, pBuffer, xdi, 63
        invoke StrLengthA, pBuffer
        mov xcx, pBuffer
        .if eax != 0 && CHRA ptr [xcx + xax - 1] == '"'
          mov CHRA ptr [xcx + xax - 1], 0               ;Remove trailing quote
        .endif
        mov eax, TRUE
        ret
      .endif
    .endif

    .if CHRA ptr [xsi] == 'D'
      .if $DoesStringMatchA?([xsi], <DEFINE_GUID>)
        invoke ComNextToken, xsi
        .continue .if xax == NULL || CHRA ptr [xax] != '('
        invoke ComNextToken, xax
        .continue .if xax == NULL
        mov xdi, xax
        invoke StrCompA, xdi, addr cIIDName
        .continue .if eax != 0
        mov pLiteral, xdi
        xor edi, edi                                    ;edi = value index
        .while edi < 11
          invoke ComNextToken, pLiteral                 ;','
          .break .if xax == NULL || CHRA ptr [xax] != ','
          invoke ComNextToken, xax                      ;Number
          .break .if xax == NULL
          mov pLiteral, xax
          invoke ComParseNum, xax
          mov dValues[xdi*sizeof(DWORD)], eax
          inc edi
        .endw
        .continue .if edi != 11
        invoke wsprintfA, pBuffer, \
               $OfsCStrA("%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X"), \
               dValues[0*sizeof(DWORD)], dValues[1*sizeof(DWORD)], dValues[2*sizeof(DWORD)], \
               dValues[3*sizeof(DWORD)], dValues[4*sizeof(DWORD)], dValues[5*sizeof(DWORD)], \
               dValues[6*sizeof(DWORD)], dValues[7*sizeof(DWORD)], dValues[8*sizeof(DWORD)], \
               dValues[9*sizeof(DWORD)], dValues[10*sizeof(DWORD)]
        mov eax, TRUE
        ret
      .endif
    .endif
  .endw
  xor eax, eax
  ret
ComFindIID endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComLookupIID
; Purpose:    Get the IID of the current interface (cComIfc) from the IID lists
;             (H2I_KnwIIDs.lst / [Interface IIDs], then H2I_NewIIDs.lst).
; Arguments:  Arg1: -> Buffer receiving the IID string (at least 64 chars).
;             xbx -> IncFile.
; Return:     eax = TRUE if found, otherwise FALSE.

ComLookupIID proc uses xsi pBuffer:PSTRINGA
  lea xsi, [xbx].$Obj(IncFile).cComIfc
  OCall pKnwIIDs::List.Search, xsi                      ;Known IIDs first
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwIIDs::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = size
    lea xax, [xax + xdx + sizeof(DWORD)]                ;xax -> IID string
    .if CHRA ptr [xax] != 0
      invoke StrCCopyA, pBuffer, xax, 63
      mov eax, TRUE
      ret
    .endif
  .endif
  OCall pNewIIDs::List.Search, xsi
  .if eax != FALSE
    mov edx, ecx
    OCall pNewIIDs::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = size
    lea xax, [xax + xdx + sizeof(DWORD)]                ;xax -> IID string
    .if CHRA ptr [xax] != 0
      invoke StrCCopyA, pBuffer, xax, 63
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
ComLookupIID endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComStoreIID
; Purpose:    Store the IID of the current interface (cComIfc) in the IID list (H2I_NewIIDs.lst).
; Arguments:  Arg1: -> IID string.
;             xbx -> IncFile.
; Return:     Nothing.

ComStoreIID proc uses xdi xsi pIID:PSTRINGA
  lea xsi, [xbx].$Obj(IncFile).cComIfc
  .if CHRA ptr [xsi] != 0
    OCall pKnwIIDs::List.Search, xsi                    ;Already a known IID?
    .if eax != FALSE
      ret
    .endif
    invoke StrLengthA, pIID
    mov edi, eax
    invoke StrLengthA, xsi
    invoke InsertEqui, pNewIIDs, xsi, eax, pIID, edi
  .endif
  ret
ComStoreIID endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComWriteHeader
; Purpose:    Write "COM_INTERFACE_BEG IfcName, AncName, <IID>" using cComIfc and cComAnc.
; Arguments:  Arg1: -> IID string or NULL / empty string to search it in the token stream.
;             xbx -> IncFile.
; Return:     Nothing.

ComWriteHeader proc uses xdi xsi pIID:PSTRINGA
  local cIID[64]:CHRA

  mov cIID, 0
  mov xax, pIID
  .if xax != NULL && CHRA ptr [xax] != 0
    invoke StrCCopyA, addr cIID, pIID, lengthof(cIID) - 1
    invoke ComStoreIID, addr cIID
  .else
    invoke ComLookupIID, addr cIID                      ;Found in a previous run?
    .if eax == FALSE
      invoke ComFindIID, addr cIID                      ;Search it in the token stream
      .if eax != FALSE
        invoke ComStoreIID, addr cIID
      .endif
    .endif
  .endif

  lea xsi, [xbx].$Obj(IncFile).cComIfc
  lea xdi, [xbx].$Obj(IncFile).cComAnc
  invoke DefType, xsi
  invoke IL_Begin, xsi, xdi, addr cIID                  ;-f interface list
  OCall xbx::IncFile.StmWriteF, $OfsCStrA("COM_INTERFACE_BEG %hs"), xsi
  .if CHRA ptr [xdi] != 0
    OCall xbx::IncFile.StmWriteF, $OfsCStrA(", %hs"), xdi
  .elseif cIID != 0
    OCall xbx::IncFile.StmWrite, $OfsCStrA(",")
  .endif
  .if cIID != 0
    OCall xbx::IncFile.StmWriteF, $OfsCStrA(", <%hs>"), addr cIID
  .endif
  ret
ComWriteHeader endp
