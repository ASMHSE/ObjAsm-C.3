; ==================================================================================================
; Title:      WebTextTranslator.inc
; Author:     G. Friedrich
; Version:    C.1.4
; Purpose:    ObjAsm support of WebTextTranslator objects.
; Notes:      Version C.1.0, November 2022
;               - Initial release.
;             Version C.1.1, November 2026
;               - GetItem: argument list matches Collection.GetItem (-> Stream, -> DESER_INFO).
;                 In 32 bit, the shorter argument list corrupted the stack on every Load.
;               - Translate: the request URI is allocated for the actual text length and the
;                 text is URL encoded (UTF-8). The fixed 128 character buffer could overflow.
;               - Translate: missing closing tag checked, request handle closed, send result
;                 and buffers checked, failed insertion handled. A cached item without
;                 translation is requested again.
;               - Documentation: the returned string belongs to the object.
;             Version C.1.2, December 2026
;               - Translate: a character that is cut off at the end of the receive buffer no longer
;                 makes the conversion fail. A completely received translation is found now.
;             Version C.1.3, December 2026
;               - Translate: pages of up to RCV_BUFFER_LIMIT bytes are read. The limit was 16 KB.
;                 The text in front of an invalid UTF-8 sequence is always searched.
;               - Translate: a stored translation is only used for the same text, hint and languages.
;                 An empty hint is the same as no hint.
;               - Load, Store: the languages are stored behind the collection. Older streams can
;                 still be loaded. Their translations are used for all languages.
;               - Translate: HTML character references in the translation are decoded.
;             Version C.1.4, December 2026
;               - Translate: quotation marks inside the translation no longer end it.
;             Note: this object requires WIDE strings (Compare, KeyOf and PutItem use them).
; ==================================================================================================


WTT_TRANSLATION struct
  pText         PSTRINGW  ?
  pHint         PSTRINGW  ?
  pTranslation  PSTRINGW  ?
  pDstLang      PSTRINGW  ?                             ;NULL = unknown (loaded from an old stream)
  pSrcLang      PSTRINGW  ?                             ;NULL = unknown
WTT_TRANSLATION ends
PWTT_TRANSLATION typedef ptr WTT_TRANSLATION

; --------------------------------------------------------------------------------------------------
; Object:     WebTextTranslator
; Purpose:    This object is able to translate a text in any supported language using the free
;             Web translation service from GOOGLE.
; Links:      https://cloud.google.com/translate/docs/languages

Object WebTextTranslator, WebTextTranslatorID, SortedCollection
  RedefineMethod    Compare,            PSTRINGW, PSTRINGW
  RedefineMethod    DestroyItem,        PWTT_TRANSLATION
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, PSTRING, PSTRING
  VirtualMethod     Translate,          PSTRING, PSTRING
  RedefineMethod    GetItem,            $ObjPtr(Stream), PDESER_INFO        ;-> Stream, -> DESER_INFO
  RedefineMethod    PutItem,            $ObjPtr(Stream), PWTT_TRANSLATION   ;-> Stream, -> Item
  RedefineMethod    KeyOf,              PWTT_TRANSLATION
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO        ;-> Stream, -> DESER_INFO
  RedefineMethod    Store,              $ObjPtr(Stream)                     ;-> Stream

  DefineVariable    pSrcLang,           PSTRING,      NULL
  DefineVariable    pDstLang,           PSTRING,      NULL
  DefineVariable    hInternet,          HINTERNET,    0
  DefineVariable    hConnect,           HINTERNET,    0
  DefineVariable    pRcvBufferUTF8,     POINTER,      NULL
  DefineVariable    pRcvBufferW,        POINTER,      NULL
ObjectEnd


; ==================================================================================================

if IMPLEMENT

if TARGET_STR_TYPE ne STR_TYPE_WIDE
  echo <Warning: WebTextTranslator requires WIDE strings>
endif

RCV_BUFFER_STEP   equ 4*PAGESIZE        ;The receive buffer grows in steps of this size
RCV_BUFFER_LIMIT  equ 64*RCV_BUFFER_STEP  ;1 MB, the rest of a longer page is ignored
WTT_LANGUAGES     equ 80000000h         ;Bit in the stored dDuplicates: languages follow

WTT_DELIMITERS struct
  dBegSize      DWORD     ?
  pBegDelimiter PSTRINGW  ?
  dEndSize      DWORD     ?
  pEndDelimiter PSTRINGW  ?
WTT_DELIMITERS ends

.const
WTT_DELIMITER_LIST label WTT_DELIMITERS
  WTT_DELIMITERS  {12, $OfsTStrW("&quot;"), 12, $OfsTStrW("&quot;")}
  WTT_DELIMITERS  {02, $OfsTStrW("«"),      02, $OfsTStrW("»")}
  WTT_DELIMITERS  {02, $OfsTStrW(201Ch),    02, $OfsTStrW(201Dh)}
  WTT_DELIMITERS  {02, $OfsTStrW(300Ch),    02, $OfsTStrW(300Dh)}
  WTT_DELIMITERS  {02, $OfsTStrW(201Eh),    02, $OfsTStrW(201Ch)}
  WTT_DELIMITERS  {00, NULL,                00, NULL}

WTT_ENTITY struct
  dChar         DWORD     ?
  pName         PSTRINGW  ?
WTT_ENTITY ends

WTT_ENTITY_LIST label WTT_ENTITY
  WTT_ENTITY  {26h,  $OfsTStrW("amp;")}
  WTT_ENTITY  {3Ch,  $OfsTStrW("lt;")}
  WTT_ENTITY  {3Eh,  $OfsTStrW("gt;")}
  WTT_ENTITY  {22h,  $OfsTStrW("quot;")}
  WTT_ENTITY  {27h,  $OfsTStrW("apos;")}
  WTT_ENTITY  {0A0h, $OfsTStrW("nbsp;")}
  WTT_ENTITY  {0,    NULL}

.code
; --------------------------------------------------------------------------------------------------
; Macros:     WTT_HEXCHR, WTT_PCT
; Purpose:    Helpers of _WTT_UrlEncode_. WTT_PCT writes "%XX" for the byte in eax to [xdi] and
;             advances xdi. It uses ecx and edx.

WTT_HEXCHR macro Reg32
  add Reg32, '0'
  .if Reg32 > '9'
    add Reg32, 'A' - '9' - 1
  .endif
endm

WTT_PCT macro
  mov ecx, eax
  shr ecx, 4
  and ecx, 0Fh
  WTT_HEXCHR ecx
  mov edx, eax
  and edx, 0Fh
  WTT_HEXCHR edx
  mov CHRW ptr [xdi], 25h                               ;"%"
  mov CHRW ptr [xdi + sizeof(CHRW)], cx
  mov CHRW ptr [xdi + 2*sizeof(CHRW)], dx
  add xdi, 3*sizeof(CHRW)
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  _WTT_UrlEncode_
; Purpose:    Write the URL encoded UTF-8 form of a WIDE string.
; Arguments:  Arg1: -> Destination WIDE buffer. Worst case size: 9 characters per source
;                   character + ZTC.
;             Arg2: -> Source WIDE string.
; Return:     xax -> ZTC of the destination string.
; Note:       Unpaired surrogates are encoded as U+FFFD.

_WTT_UrlEncode_ proc uses xbx xdi xsi, pDest:PSTRINGW, pSrc:PSTRINGW
  mov xdi, pDest
  mov xsi, pSrc
  .while TRUE
    movzx ebx, CHRW ptr [xsi]
    .break .if ebx == 0
    add xsi, sizeof(CHRW)
    .if ebx < 80h
      .if (ebx >= 'A' && ebx <= 'Z') || (ebx >= 'a' && ebx <= 'z') || (ebx >= '0' && ebx <= '9')
        jmp @@Plain
      .elseif ebx == '-' || ebx == '_' || ebx == '.' || ebx == '~'
@@Plain:
        mov CHRW ptr [xdi], bx                          ;Unreserved character
        add xdi, sizeof(CHRW)
      .else
        mov eax, ebx
        WTT_PCT
      .endif
    .elseif ebx < 800h
      mov eax, ebx
      shr eax, 6
      or eax, 0C0h
      WTT_PCT
      mov eax, ebx
      and eax, 3Fh
      or eax, 80h
      WTT_PCT
    .else
      .if ebx >= 0D800h && ebx < 0E000h                 ;Surrogate
        mov ecx, 0FFFDh                                 ;Replacement character
        .if ebx < 0DC00h
          movzx eax, CHRW ptr [xsi]
          .if eax >= 0DC00h && eax < 0E000h             ;Valid pair
            add xsi, sizeof(CHRW)
            sub ebx, 0D800h
            shl ebx, 10
            lea ecx, [xbx + xax + 10000h - 0DC00h]      ;Code point
          .endif
        .endif
        mov ebx, ecx
      .endif
      .if ebx >= 10000h
        mov eax, ebx
        shr eax, 18
        or eax, 0F0h
        WTT_PCT
        mov eax, ebx
        shr eax, 12
        and eax, 3Fh
        or eax, 80h
        WTT_PCT
      .else
        mov eax, ebx
        shr eax, 12
        or eax, 0E0h
        WTT_PCT
      .endif
      mov eax, ebx
      shr eax, 6
      and eax, 3Fh
      or eax, 80h
      WTT_PCT
      mov eax, ebx
      and eax, 3Fh
      or eax, 80h
      WTT_PCT
    .endif
  .endw
  mov CHRW ptr [xdi], 0
  mov xax, xdi
  ret
_WTT_UrlEncode_ endp

; --------------------------------------------------------------------------------------------------
; Procedure:  _WTT_DecodeHtml_
; Purpose:    Decode the HTML character references of a WIDE string in place, each of them once:
;             &amp; &lt; &gt; &quot; &apos; &nbsp; and the numeric forms &#n; and &#xn;
; Arguments:  Arg1: -> WIDE string.
; Return:     Nothing.
; Note:       Unknown, incomplete and invalid references remain unchanged.

_WTT_DecodeHtml_ proc uses xbx xdi xsi, pText:PSTRINGW
  mov xsi, pText
  mov xdi, xsi
  .while TRUE
    movzx eax, CHRW ptr [xsi]
    .if eax == 26h                                      ;"&"
      xor ecx, ecx                                      ;ecx = code point, 0 = not found
      lea xdx, [xsi + sizeof(CHRW)]
      .if CHRW ptr [xdx] == 23h                         ;"#"
        add xdx, sizeof(CHRW)
        movzx eax, CHRW ptr [xdx]
        .if eax == 'x' || eax == 'X'
          .while TRUE
            add xdx, sizeof(CHRW)
            movzx eax, CHRW ptr [xdx]
            .if eax >= '0' && eax <= '9'
              sub eax, '0'
            .else
              or eax, 20h                               ;Lower case
              .break .if eax < 'a' || eax > 'f'
              sub eax, 'a' - 10
            .endif
            shl ecx, 4
            add ecx, eax
            .if ecx > 10FFFFh
              mov ecx, 110000h                          ;Remains invalid, no overflow
            .endif
          .endw
        .else
          .while eax >= '0' && eax <= '9'
            imul ecx, ecx, 10
            lea ecx, [xcx + xax - '0']
            .if ecx > 10FFFFh
              mov ecx, 110000h
            .endif
            add xdx, sizeof(CHRW)
            movzx eax, CHRW ptr [xdx]
          .endw
        .endif
        .if CHRW ptr [xdx] != 3Bh || ecx > 10FFFFh || (ecx >= 0D800h && ecx < 0E000h)
          xor ecx, ecx
        .endif
      .else
        mov xbx, offset WTT_ENTITY_LIST
        .while [xbx].WTT_ENTITY.dChar != 0
          push xsi
          push xdi
          mov xsi, xdx
          mov xdi, [xbx].WTT_ENTITY.pName
          .repeat
            movzx eax, CHRW ptr [xdi]
            .break .if eax == 0 || CHRW ptr [xsi] != ax
            add xdi, sizeof(CHRW)
            add xsi, sizeof(CHRW)
          .until FALSE
          .if eax == 0
            mov ecx, [xbx].WTT_ENTITY.dChar
            lea xdx, [xsi - sizeof(CHRW)]               ;xdx -> ";"
          .endif
          pop xdi
          pop xsi
          .break .if ecx != 0
          add xbx, sizeof WTT_ENTITY
        .endw
      .endif
      .if ecx != 0
        lea xsi, [xdx + sizeof(CHRW)]                   ;Continue behind the ";"
        .if ecx >= 10000h
          sub ecx, 10000h
          mov eax, ecx
          shr eax, 10
          add eax, 0D800h                               ;High surrogate
          mov CHRW ptr [xdi], ax
          add xdi, sizeof(CHRW)
          and ecx, 3FFh
          add ecx, 0DC00h                               ;Low surrogate
        .endif
        mov CHRW ptr [xdi], cx
        add xdi, sizeof(CHRW)
        .continue
      .endif
      mov eax, 26h
    .endif
    mov CHRW ptr [xdi], ax
    add xsi, sizeof(CHRW)
    add xdi, sizeof(CHRW)
    .break .if eax == 0
  .endw
  ret
_WTT_DecodeHtml_ endp

; --------------------------------------------------------------------------------------------------
; Procedure:  _WTT_FindText_
; Purpose:    Find the translated text between its delimiters and terminate it with a ZTC.
; Arguments:  Arg1: -> Content of the result container (WIDE string, still HTML coded).
;             Arg2: TRUE = the content includes the translation of a hint.
; Return:     xax -> Text or NULL if not found.
; Notes:      - The page is HTML and doesn't escape the quotation marks of the text. They look like the
;               delimiters. A backslash is a normal character and part of the text.
;             - The text ends at the last end delimiter if there is no hint or if the hint is in front
;               of the text. If the content begins with the text, the hint is behind it. Then further
;               marks may belong to the hint and the text ends at the first end delimiter.
;             - The first pair of WTT_DELIMITER_LIST that is found is used. A pair that encloses it has
;               priority, since the other marks belong to the text then.

_WTT_FindText_ proc uses xbx xdi xsi, pContent:PSTRINGW, dHint:DWORD
  local pBegin:PSTRINGW, pText:PSTRINGW, pEnd:PSTRINGW, dLast:DWORD

  xor eax, eax
  mov pBegin, xax
  mov pText, xax
  mov pEnd, xax
  mov xbx, offset WTT_DELIMITER_LIST
  .while [xbx].WTT_DELIMITERS.dBegSize != 0
    invoke StrPosW, pContent, [xbx].WTT_DELIMITERS.pBegDelimiter
    .if xax != NULL
      mov xdi, xax                                      ;xdi -> begin delimiter
      mov dLast, TRUE
      .if dHint != FALSE
        mov dLast, FALSE
        mov xcx, pContent
        .while xcx < xdi
          .if CHRW ptr [xcx] > 20h                      ;Something is in front of the text
            mov dLast, TRUE
            .break
          .endif
          add xcx, sizeof(CHRW)
        .endw
      .endif
      mov ecx, [xbx].WTT_DELIMITERS.dBegSize
      lea xax, [xdi + xcx]
      xor esi, esi                                      ;xsi -> end delimiter
      .while TRUE
        invoke StrPosW, xax, [xbx].WTT_DELIMITERS.pEndDelimiter
        .break .if xax == NULL
        mov xsi, xax
        .break .if dLast == FALSE
        mov ecx, [xbx].WTT_DELIMITERS.dEndSize
        add xax, xcx
      .endw
      .if xsi != NULL
        .if pText == NULL || (dLast != FALSE && xdi < pBegin && xsi > pEnd)
          mov pBegin, xdi
          mov pEnd, xsi
          mov ecx, [xbx].WTT_DELIMITERS.dBegSize
          add xdi, xcx
          mov pText, xdi
        .endif
      .endif
    .endif
    add xbx, sizeof WTT_DELIMITERS
  .endw
  .if pText != NULL
    mov xcx, pEnd
    mov CHRW ptr [xcx], 0
  .endif
  mov xax, pText
  ret
_WTT_FindText_ endp

; --------------------------------------------------------------------------------------------------
; Procedure:  _WTT_SameStr_
; Purpose:    Check if two WIDE strings are equal. NULL and an empty string are the same.
; Arguments:  Arg1: -> First WIDE string or NULL.
;             Arg2: -> Second WIDE string or NULL.
; Return:     eax = TRUE if equal, otherwise FALSE.

_WTT_SameStr_ proc uses xbx xdi, pStr1:PSTRINGW, pStr2:PSTRINGW
  mov xbx, pStr1
  mov xdi, pStr2
  .if xbx == NULL
    mov xbx, $OfsCStrW(0)
  .endif
  .if xdi == NULL
    mov xdi, $OfsCStrW(0)
  .endif
  invoke StrCompW, xbx, xdi
  test eax, eax
  sete al
  movzx eax, al
  ret
_WTT_SameStr_ endp

; --------------------------------------------------------------------------------------------------
; Procedure:  _WTT_FindItem_
; Purpose:    Find the item of a text, a hint and the languages of the object. Items with the same
;             text are neighbours in the collection.
; Arguments:  Arg1: -> WebTextTranslator.
;             Arg2: -> Text.
;             Arg3: -> Hint or NULL.
; Return:     xax -> Item or NULL if not found.
;             ecx = Insertion index for a new item.
; Notes:      - An item with unknown languages (old stream) is used for all languages.
;             - An object with unknown or two equal languages can't translate. It uses the stored
;               translations of all languages, e.g. to show the content of a loaded stream.
;             - Items with exactly the same languages are preferred.

_WTT_FindItem_ proc uses xbx xdi xsi, pWTT:$ObjPtr(WebTextTranslator), pText:PSTRINGW, pHint:PSTRINGW
  local dAnyLang:DWORD, pAnyItem:PWTT_TRANSLATION, pEmptyItem:PWTT_TRANSLATION

  mov xsi, pWTT
  xor eax, eax
  mov pAnyItem, xax
  mov pEmptyItem, xax
  mov dAnyLang, TRUE
  .if [xsi].$Obj(WebTextTranslator).pDstLang != NULL && [xsi].$Obj(WebTextTranslator).pSrcLang != NULL
    invoke _WTT_SameStr_, [xsi].$Obj(WebTextTranslator).pDstLang, [xsi].$Obj(WebTextTranslator).pSrcLang
    mov dAnyLang, eax
  .endif

  OCall xsi::WebTextTranslator.Search, pText
  mov edi, ecx
  .if eax != FALSE
    .while edi != 0                                     ;Go to the first item with this text
      mov xax, [xsi].$Obj(WebTextTranslator).pItems
      mov xbx, [xax + sizeof(POINTER)*xdi - sizeof(POINTER)]
      OCall xsi::WebTextTranslator.Compare, [xbx].WTT_TRANSLATION.pText, pText
      .break .if eax != 0
      dec edi
    .endw
    .while edi < [xsi].$Obj(WebTextTranslator).dCount
      mov xax, [xsi].$Obj(WebTextTranslator).pItems
      mov xbx, [xax + sizeof(POINTER)*xdi]
      OCall xsi::WebTextTranslator.Compare, [xbx].WTT_TRANSLATION.pText, pText
      .break .if eax != 0
      invoke _WTT_SameStr_, [xbx].WTT_TRANSLATION.pHint, pHint
      .if eax != FALSE
        invoke _WTT_SameStr_, [xbx].WTT_TRANSLATION.pDstLang, [xsi].$Obj(WebTextTranslator).pDstLang
        .if eax != FALSE
          invoke _WTT_SameStr_, [xbx].WTT_TRANSLATION.pSrcLang, [xsi].$Obj(WebTextTranslator).pSrcLang
        .endif
        .if eax != FALSE
          .if [xbx].WTT_TRANSLATION.pTranslation != NULL
            mov xax, xbx
            mov ecx, edi
            ret
          .endif
          mov pEmptyItem, xbx                           ;To be requested again
        .elseif [xbx].WTT_TRANSLATION.pTranslation != NULL && pAnyItem == NULL
          .if dAnyLang != FALSE || [xbx].WTT_TRANSLATION.pDstLang == NULL || \
              [xbx].WTT_TRANSLATION.pSrcLang == NULL
            mov pAnyItem, xbx
          .endif
        .endif
      .endif
      inc edi
    .endw
  .endif
  mov xax, pAnyItem
  .if xax == NULL
    mov xax, pEmptyItem
  .endif
  mov ecx, edi
  ret
_WTT_FindItem_ endp

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.Compare
; Purpose:    Compare the WIDE strings Key1 and Key2.
; Arguments:  Arg1: -> First key.
;             Arg2: -> Second key.
; Return:     eax =   (-)  if Key1 < Key2
;                      0   if Key1 = Key2
;                     (+)  if Key1 > Key2

Method WebTextTranslator.Compare,, pKey1:PSTRINGW, pKey2:PSTRINGW
  invoke StrCompW, pKey1, pKey2
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.DestroyItem
; Purpose:    Helper function to dispose of an item from the collection. Do not call directly!
; Arguments:  Arg1: -> Item.
; Return:     Nothing.

Method WebTextTranslator.DestroyItem, uses xbx, pItem:PWTT_TRANSLATION
  .if pItem != NULL
    mov xbx, pItem
    invoke StrDispose, [xbx].WTT_TRANSLATION.pText
    invoke StrDispose, [xbx].WTT_TRANSLATION.pHint
    invoke StrDispose, [xbx].WTT_TRANSLATION.pTranslation
    invoke StrDispose, [xbx].WTT_TRANSLATION.pDstLang
    invoke StrDispose, [xbx].WTT_TRANSLATION.pSrcLang
    MemFree xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.Done
; Purpose:    Finalizes the object.
; Arguments:  None.
; Return:     Nothing.

Method WebTextTranslator.Done, uses xsi
  SetObject xsi
  .if [xsi].hConnect != 0
    invoke InternetCloseHandle, [xsi].hConnect
  .endif
  .if [xsi].hInternet != 0
    invoke InternetCloseHandle, [xsi].hInternet
  .endif
  .if [xsi].pRcvBufferUTF8 != NULL
    invoke VirtualFree, [xsi].pRcvBufferUTF8, 0, MEM_RELEASE
  .endif
  .if [xsi].pRcvBufferW != NULL
    invoke VirtualFree, [xsi].pRcvBufferW, 0, MEM_RELEASE
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.GetItem
; Purpose:    Read a WTT_TRANSLATION from the stream by calling Stream.StrReadW.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     xax -> WTT_TRANSLATION or NULL if failed.

Method WebTextTranslator.GetItem, uses xbx, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  MemAlloc sizeof WTT_TRANSLATION
  .if xax != NULL
    mov xbx, xax
    m2z [xbx].WTT_TRANSLATION.pDstLang                  ;Load reads the languages later
    m2z [xbx].WTT_TRANSLATION.pSrcLang
    mov [xbx].WTT_TRANSLATION.pText, $OCall(pStream::Stream.StrReadW)
    mov [xbx].WTT_TRANSLATION.pHint, $OCall(pStream::Stream.StrReadW)
    mov [xbx].WTT_TRANSLATION.pTranslation, $OCall(pStream::Stream.StrReadW)
    .if [xbx].WTT_TRANSLATION.pText == NULL             ;No key => unusable item
      OCall pSelf::WebTextTranslator.DestroyItem, xbx
      xor ebx, ebx
    .endif
    mov xax, xbx
  .else
    OCall pSelf::WebTextTranslator.ErrorReport, NULL, COL_OUT_OF_MEMORY
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.PutItem
; Purpose:    Write a WTT_TRANSLATION to the stream by calling Stream.StrWriteW.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> WTT_TRANSLATION.
; Return:     Nothing.

Method WebTextTranslator.PutItem, uses xbx, pStream:$ObjPtr(Stream), pItem:PWTT_TRANSLATION
  .if pItem != NULL
    mov xbx, pItem
    OCall pStream::Stream.StrWriteW, [xbx].WTT_TRANSLATION.pText
    OCall pStream::Stream.StrWriteW, [xbx].WTT_TRANSLATION.pHint 
    OCall pStream::Stream.StrWriteW, [xbx].WTT_TRANSLATION.pTranslation
  .endif 
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.Init
; Purpose:    Initializes the object.
; Arguments:  Arg1: -> Owner.
;             Arg2: -> Destination language.
;             Arg3: -> Source language.
; Return:     Nothing.
; Note:       See https://cloud.google.com/translate/docs/languages

Method WebTextTranslator.Init, uses xsi, pOwner:POINTER, pDstLang:PSTRING, pSrcLang:PSTRING
  SetObject xsi
  ACall xsi.Init, pOwner, 10, 10, COL_MAX_CAPACITY
  mov [xsi].dDuplicates, FALSE
  m2m [xsi].pSrcLang, pSrcLang, xax
  m2m [xsi].pDstLang, pDstLang, xcx
  invoke InternetOpen, NULL, INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0
  .if xax != 0
    mov [xsi].hInternet, xax
    invoke InternetConnect, [xsi].hInternet, $OfsCStr("translate.google.com"), \
                            INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, NULL
    .if xax != 0
      mov [xsi].hConnect, xax

      ;Reserve the address space only. Translate commits the memory it needs, Done releases it.
      invoke VirtualAlloc, NULL, RCV_BUFFER_LIMIT, MEM_RESERVE, PAGE_READWRITE
      .if xax != NULL
        mov [xsi].pRcvBufferUTF8, xax
        invoke VirtualAlloc, NULL, sizeof(CHRW)*RCV_BUFFER_LIMIT, MEM_RESERVE, PAGE_READWRITE
        .if xax != NULL
          mov [xsi].pRcvBufferW, xax
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.KeyOf
; Purpose:    KeyOf is overridden in cases where the key of the item is not the item itself.
; Arguments:  Arg1: -> Item.
; Return:     eax = Given an item from the collection, KeyOf should return the corresponding key of
;                   the item.

Method WebTextTranslator.KeyOf,, pItem:PWTT_TRANSLATION
  ?mov xdx, pItem
  mov xax, [xdx].WTT_TRANSLATION.pText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.Load
; Purpose:    Load the translations from a stream. The languages of the object remain unchanged.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     eax = OBJ_OK or error code.

Method WebTextTranslator.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  .if eax == OBJ_OK
    .if [xsi].dDuplicates & WTT_LANGUAGES               ;Otherwise it is an old stream
      and [xsi].dDuplicates, not WTT_LANGUAGES
      xor edi, edi
      .while edi < [xsi].dCount
        mov xax, [xsi].pItems
        mov xbx, [xax + sizeof(POINTER)*xdi]
        mov [xbx].WTT_TRANSLATION.pDstLang, $OCall(pStream::Stream.StrReadW)
        mov [xbx].WTT_TRANSLATION.pSrcLang, $OCall(pStream::Stream.StrReadW)
        inc edi
      .endw
    .endif
    xor eax, eax                                        ;Return OBJ_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.Store
; Purpose:    Store the translations in a stream. The languages follow behind the data of the
;             ancestor, so that the items have the same format as in older versions.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method WebTextTranslator.Store, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  or [xsi].dDuplicates, WTT_LANGUAGES
  ACall xsi.Store, pStream
  and [xsi].dDuplicates, not WTT_LANGUAGES
  xor edi, edi
  .while edi < [xsi].dCount
    mov xax, [xsi].pItems
    mov xbx, [xax + sizeof(POINTER)*xdi]
    OCall pStream::Stream.StrWriteW, [xbx].WTT_TRANSLATION.pDstLang
    OCall pStream::Stream.StrWriteW, [xbx].WTT_TRANSLATION.pSrcLang
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WebTextTranslator.Translate
; Purpose:    Translates a given text. For a better translation, a hint text can be supplied, e.g.
;             a context keyword. Translations are cached using the text, the hint and the languages as
;             key. HTML character references in the translation are decoded.
;             The text is sent in quotation marks to separate it from the hint. The translation can
;             contain quotation marks itself. Only if the service puts the hint behind the text, it
;             still ends at the first one, since the others may belong to the hint.
; Arguments:  Arg1: -> Text to be translated.
;             Arg2: -> Text hint or NULL. An empty hint is the same as NULL.
; Return:     xax -> Translated WIDE text or NULL if failed. The returned string belongs to the
;                    object and must NOT be freed. It is valid until the object is destroyed.

Method WebTextTranslator.Translate, uses xbx xdi xsi, pSrcText:PSTRING, pHint:PSTRING
  local hRequest:HINTERNET, pURI:PSTRINGW, pItem:PWTT_TRANSLATION
  local dBytesRead:DWORD, dBufferSize:DWORD

  SetObject xsi
  mov xax, pHint
  .if xax != NULL
    .if CHRW ptr [xax] == 0
      m2z pHint
    .endif
  .endif
  invoke _WTT_FindItem_, xsi, pSrcText, pHint
  .if xax != NULL
    mov pItem, xax
    mov xax, [xax].WTT_TRANSLATION.pTranslation
    test xax, xax
    jnz @@Exit                                          ;Cached translation
  .else
    mov edi, ecx                                        ;Insertion index
    MemAlloc sizeof WTT_TRANSLATION
    .if xax == NULL
      OCall xsi.ErrorReport, NULL, COL_OUT_OF_MEMORY
      jmp @@Fail
    .endif
    mov pItem, xax
    mov xbx, xax
    mov [xbx].WTT_TRANSLATION.pText, $invoke(StrNew, pSrcText)
    mov [xbx].WTT_TRANSLATION.pHint, $invoke(StrNew, pHint)
    m2z [xbx].WTT_TRANSLATION.pTranslation
    mov [xbx].WTT_TRANSLATION.pDstLang, $invoke(StrNewW, [xsi].pDstLang)
    mov [xbx].WTT_TRANSLATION.pSrcLang, $invoke(StrNewW, [xsi].pSrcLang)
    mov xax, pHint
    .if xax != NULL
      mov xax, [xbx].WTT_TRANSLATION.pHint
      test xax, xax
      setz al                                           ;al = 1: no memory for the hint
    .endif
    .if al != 0 || [xbx].WTT_TRANSLATION.pText == NULL || \
        [xbx].WTT_TRANSLATION.pDstLang == NULL || [xbx].WTT_TRANSLATION.pSrcLang == NULL
      OCall xsi.DestroyItem, xbx
      jmp @@Fail
    .endif
    OCall xsi.InsertAt, edi, xbx
    .if xax == NULL
      OCall xsi.DestroyItem, xbx                        ;InsertAt reported the error
      jmp @@Fail
    .endif
  .endif

  .if [xsi].hConnect == 0 || [xsi].pRcvBufferUTF8 == NULL || [xsi].pRcvBufferW == NULL
    jmp @@Fail
  .endif

  ;Build the request URI. Worst case: 9 characters per text character (3 UTF-8 bytes as %XX).
  invoke StrLengthW, pSrcText
  mov ebx, eax
  .if pHint != NULL
    invoke StrLengthW, pHint
    add ebx, eax
  .endif
  imul ebx, ebx, 9
  invoke StrLengthW, [xsi].pDstLang
  add ebx, eax
  invoke StrLengthW, [xsi].pSrcLang
  add ebx, eax
  add ebx, 40                                           ;Fixed parts and ZTC
  shl ebx, $Log2(sizeof(CHRW))
  MemAlloc ebx
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, COL_OUT_OF_MEMORY
    jmp @@Fail
  .endif
  mov pURI, xax
  invoke StrECopyW, xax, $OfsCStrW("/m?hl=en", 26h, "tl=")
  invoke StrECopyW, xax, [xsi].pDstLang
  invoke StrECopyW, xax, $OfsCStrW(26h, "sl=")
  invoke StrECopyW, xax, [xsi].pSrcLang
  invoke StrECopyW, xax, $OfsCStrW(26h, "q=")
  .if pHint != NULL
    invoke _WTT_UrlEncode_, xax, pHint
    invoke StrECopyW, xax, $OfsCStrW(25h, "20")         ;Space
  .endif
  invoke StrECopyW, xax, $OfsCStrW(25h, "22")           ;Quotation mark
  invoke _WTT_UrlEncode_, xax, pSrcText
  invoke StrECopyW, xax, $OfsCStrW(25h, "22")           ;Quotation mark

  invoke HttpOpenRequest, [xsi].hConnect, NULL, pURI, NULL, NULL, NULL, \
                          INTERNET_FLAG_RELOAD or INTERNET_FLAG_EXISTING_CONNECT or \
                          INTERNET_FLAG_SECURE, NULL
  mov hRequest, xax
  MemFree pURI
  .if hRequest != 0
    invoke HttpSendRequest, hRequest, NULL, 0, NULL, 0
    .if eax != FALSE
      ;Read the page. The search is done in the received part if the page is too long, if there is
      ;no more memory or if the connection breaks.
      m2z dBufferSize
      mov xdi, [xsi].pRcvBufferUTF8
      xor ebx, ebx                                      ;ebx = free bytes in the buffer
      .repeat
        .if ebx == 0
          .break .if dBufferSize == RCV_BUFFER_LIMIT
          mov eax, dBufferSize
          add xax, [xsi].pRcvBufferUTF8
          invoke VirtualAlloc, xax, RCV_BUFFER_STEP, MEM_COMMIT, PAGE_READWRITE
          .break .if xax == NULL
          mov ebx, RCV_BUFFER_STEP
          .if dBufferSize == 0
            dec ebx                                     ;Room for the ZTC
          .endif
          add dBufferSize, RCV_BUFFER_STEP
        .endif
        invoke InternetReadFile, hRequest, xdi, ebx, addr dBytesRead
        mov ecx, dBytesRead
        .break .if eax == 0 || ecx == 0
        add xdi, xcx
        sub ebx, ecx
      .until FALSE

      mov ebx, dBufferSize
      shl ebx, $Log2(sizeof(CHRW))
      .if ebx != 0
        mov CHRA ptr [xdi], 0
        invoke VirtualAlloc, [xsi].pRcvBufferW, ebx, MEM_COMMIT, PAGE_READWRITE
      .else
        xor eax, eax
      .endif
      .if xax != NULL
        ;The conversion stops in front of an invalid or cut off character. The text up to there is
        ;complete and zero terminated.
        invoke UTF8ToWide, [xsi].pRcvBufferW, [xsi].pRcvBufferUTF8, ebx
        invoke StrPosW, [xsi].pRcvBufferW, $OfsCStrW(3Ch, 'div class="result-container"', 3Eh)
        .if xax != NULL
          lea xdi, [xax + sizeof(CHRW)*30]
          invoke StrPosW, xdi, $OfsCStrW(3Ch, "/div", 3Eh)
          .if xax != NULL
            mov CHRW ptr [xax], 0
            xor eax, eax
            cmp pHint, NULL
            setne al
            invoke _WTT_FindText_, xdi, eax
            .if xax != NULL
              mov xbx, xax
              invoke _WTT_DecodeHtml_, xbx
              invoke StrNewW, xbx
              mov xcx, pItem
              mov [xcx].WTT_TRANSLATION.pTranslation, xax
            .endif
          .endif
        .endif
      .endif
    .endif
    invoke InternetCloseHandle, hRequest
  .endif
  mov xcx, pItem
  mov xax, [xcx].WTT_TRANSLATION.pTranslation
  jmp @@Exit

@@Fail:
  xor eax, eax
@@Exit:
MethodEnd

endif
