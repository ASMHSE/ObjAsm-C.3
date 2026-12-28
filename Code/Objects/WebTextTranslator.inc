; ==================================================================================================
; Title:      WebTextTranslator.inc
; Author:     G. Friedrich
; Version:    C.1.2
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
;             Note: this object requires WIDE strings (Compare, KeyOf and PutItem use them).
; ==================================================================================================


WTT_TRANSLATION struct
  pText         PSTRINGW  ?
  pHint         PSTRINGW  ?
  pTranslation  PSTRINGW  ?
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

RCV_BUFFER_SIZE equ 4*PAGESIZE         ;Reserve 4 pages, should be enough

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

      invoke VirtualAlloc, NULL, RCV_BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE
      .if xax != NULL
        mov [xsi].pRcvBufferUTF8, xax
        invoke VirtualAlloc, NULL, sizeof(CHRW)*RCV_BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE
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
; Method:     WebTextTranslator.Translate
; Purpose:    Translates a given text. For a better translation, a hint text can be supplied, e.g.
;             a context keyword. Translations are cached using the text as key.
; Arguments:  Arg1: -> Text to be translated.
;             Arg2: -> Text hint or NULL.
; Return:     xax -> Translated WIDE text or NULL if failed. The returned string belongs to the
;                    object and must NOT be freed. It is valid until the object is destroyed.

Method WebTextTranslator.Translate, uses xbx xdi xsi, pSrcText:PSTRING, pHint:PSTRING
  local hRequest:HINTERNET, pURI:PSTRINGW, pItem:PWTT_TRANSLATION
  local dBytesRead:DWORD, pStartChar:POINTER

  SetObject xsi
  OCall xsi.Search, pSrcText
  .if eax != FALSE
    mov edx, ecx
    OCall xsi.ItemAt, edx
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
    .if [xbx].WTT_TRANSLATION.pText == NULL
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
      mov xdi, [xsi].pRcvBufferUTF8
      mov ebx, RCV_BUFFER_SIZE - 1
      .repeat
        invoke InternetReadFile, hRequest, xdi, ebx, addr dBytesRead
        mov ecx, dBytesRead
        .break .if eax == 0 || ecx == 0
        add xdi, xcx
        sub ebx, ecx
      .until FALSE

      ;Discard a character that is cut off at the end of the received data
      mov xcx, xdi
      mov edx, 1                                        ;edx = bytes from xcx to the end
      .while edx <= 3 && xcx > [xsi].pRcvBufferUTF8
        dec xcx
        movzx eax, BYTE ptr [xcx]
        .break .if eax < 80h                            ;1 byte encoding: nothing is missing
        .if eax >= 0C0h                                 ;First byte of a sequence
          .if (eax < 0F8h) && (edx == 1 || (edx == 2 && eax >= 0E0h) || (edx == 3 && eax >= 0F0h))
            mov xdi, xcx
          .endif
          .break
        .endif
        inc edx                                         ;Continuation byte
      .endw
      mov CHRA ptr [xdi], 0

      invoke UTF8ToWide, [xsi].pRcvBufferW, [xsi].pRcvBufferUTF8, sizeof(CHRW)*RCV_BUFFER_SIZE
      .if ecx == 0
        invoke StrPosW, [xsi].pRcvBufferW, $OfsCStrW(3Ch, 'div class="result-container"', 3Eh)
        .if xax != NULL
          lea xdi, [xax + sizeof(CHRW)*30]
          invoke StrPosW, xdi, $OfsCStrW(3Ch, "/div", 3Eh)
          .if xax != NULL
            mov CHRW ptr [xax], 0
            mov xbx, offset WTT_DELIMITER_LIST
            .while [xbx].WTT_DELIMITERS.dBegSize != 0
              invoke StrPosW, xdi, [xbx].WTT_DELIMITERS.pBegDelimiter
              .if xax != NULL
                mov ecx, [xbx].WTT_DELIMITERS.dBegSize
                add xax, xcx
                mov pStartChar, xax
                invoke StrPosW, xax, [xbx].WTT_DELIMITERS.pEndDelimiter
                .if xax != NULL
                  mov CHRW ptr [xax], 0
                  invoke StrNewW, pStartChar
                  mov xcx, pItem
                  mov [xcx].WTT_TRANSLATION.pTranslation, xax
                  .break
                .endif
              .endif
              add xbx, sizeof WTT_DELIMITERS
            .endw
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
