; ==================================================================================================
; Title:      URL_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Purpose:    ObjAsm URL encoding and decoding routines.
; Notes:      Version C.1.0, December 2020
;               - Initial release.
;             Version C.1.1, December 2026
;               - UTF-8 support added. Single escaped BYTEs that are not valid UTF-8 are still
;                 decoded as a char.
;               - UrlEscEncode: crash with chars above 0FFh and buffer overflow corrected.
;             Version C.1.2, December 2026
;               - Optimized for speed: tables instead of jump tables, no string instructions.
; ==================================================================================================


externdef HexCharTableW:CHRW

; --------------------------------------------------------------------------------------------------
; Procedure:  UrlEscDecode
; Purpose:    Translate a wide string containig URL escape sequences to a plain wide string.
; Arguments:  Arg1: -> Input wide string.
;             Arg2: -> Output Buffer.
;             Arg3: Output Buffer size in BYTEs.
; Return:     eax = Number of chars written, including the ZTC.

;Translate the hexadecimal digit in eax to its value. xcx is changed.
UrlEscDecodeGetHex macro
  cmp eax, "f"
  ja @@Error
if TARGET_BITNESS eq 32
  movzx eax, UrlEscHexValues[eax]
else
  lea rcx, UrlEscHexValues
  movzx eax, BYTE ptr [rcx + rax]
endif
  cmp eax, 15
  ja @@Error
endm

.const
UrlEscHexValues label BYTE                              ;Values of the hexadecimal digits
  BYTE  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1
  BYTE  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1
  BYTE  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1
  BYTE   0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  -1,  -1,  -1,  -1,  -1,  -1
  BYTE  -1,  10,  11,  12,  13,  14,  15,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1
  BYTE  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1
  BYTE  -1,  10,  11,  12,  13,  14,  15,  -1

; --------------------------------------------------------------------------------------------------
; Procedure:  UrlEscDecodeUTF8
; Purpose:    Translate the escape sequences that follow the first BYTE of an UTF-8 character.
; Arguments:  Arg1: -> Input wide string, behind the escape sequence of the first BYTE.
;             Arg2: First BYTE [0C2h..0F4h].
; Return:     eax = Code point or zero if it is not valid UTF-8.
;             ecx = Number of chars used from the input string.

.code
align ALIGN_CODE
UrlEscDecodeUTF8 proc uses xbx xdi xsi pInputStr:PSTRINGW, dFirst:DWORD
  local dMinimum:DWORD, dChars:DWORD

  mov xsi, pInputStr
  mov ebx, dFirst
  .if ebx < 0E0h
    and ebx, 1Fh
    mov edi, 1
    mov dMinimum, 80h
  .elseif ebx < 0F0h
    and ebx, 0Fh
    mov edi, 2
    mov dMinimum, 800h
  .else
    and ebx, 07h
    mov edi, 3
    mov dMinimum, 10000h
  .endif
  lea eax, [edi + 2*edi]
  mov dChars, eax

  .repeat
    cmp CHRW ptr [xsi], "%"
    jne @@Error
    movzx eax, CHRW ptr [xsi + sizeof(CHRW)]
    UrlEscDecodeGetHex
    mov edx, eax
    movzx eax, CHRW ptr [xsi + 2*sizeof(CHRW)]
    UrlEscDecodeGetHex
    add xsi, 3*sizeof(CHRW)
    shl edx, 4
    add edx, eax
    sub edx, 80h
    cmp edx, 3Fh
    ja @@Error                                          ;Not a continuation BYTE
    shl ebx, 6
    or ebx, edx
    dec edi
  .until ZERO?

  mov eax, ebx
  .if eax < dMinimum || eax > 10FFFFh || (eax >= 0D800h && eax <= 0DFFFh)
    xor eax, eax
  .endif
  mov ecx, dChars
  ret

@@Error:
  xor eax, eax
  ret
UrlEscDecodeUTF8 endp

.code
align ALIGN_CODE
UrlEscDecode proc uses xbx xdi xsi pInputStr:PSTRINGW, pBuffer:PSTRINGW, dCount:DWORD
  local dByte:DWORD

  mov xsi, pInputStr
  mov xdi, pBuffer
  mov ebx, dCount
  shr ebx, 1                                            ;ebx = free characters
  jz @@Exit

@@NextChar:
  movzx eax, CHRW ptr [xsi]
  add xsi, sizeof(CHRW)
  cmp eax, "%"
  je @@Escape
@@WriteChar:
  mov [xdi], ax
  add xdi, sizeof(CHRW)
  dec ebx
  jz @@Exit
  test eax, eax
  jnz @@NextChar
  jmp @@Exit

@@WriteZTC:                                             ;End of the string in an escape sequence
  m2z CHRW ptr [xdi]
  dec ebx
@@Exit:
  mov eax, dCount
  shr eax, 1
  sub eax, ebx
  ret

align ALIGN_CODE
@@Escape:
  movzx eax, CHRW ptr [xsi]
  test eax, eax
  jz @@WriteZTC
  UrlEscDecodeGetHex
  mov edx, eax
  movzx eax, CHRW ptr [xsi + sizeof(CHRW)]
  test eax, eax
  jz @@WriteZTC
  UrlEscDecodeGetHex
  add xsi, 2*sizeof(CHRW)
  shl edx, 4
  add eax, edx
  lea ecx, [eax - 0C2h]
  cmp ecx, 0F4h - 0C2h                                  ;First BYTE of an UTF-8 character?
  jbe @@UTF8
@@WriteByte:                                            ;Can be an escaped zero
  mov [xdi], ax
  add xdi, sizeof(CHRW)
  dec ebx
  jnz @@NextChar
  jmp @@Exit

align ALIGN_CODE
@@UTF8:
  mov dByte, eax
  invoke UrlEscDecodeUTF8, xsi, eax
  test eax, eax
  jz @@NoUTF8                                           ;Keep the BYTE as char
  lea xsi, [xsi + sizeof(CHRW)*xcx]
  cmp eax, 0FFFFh
  jbe @@WriteByte
  cmp ebx, 2                                            ;Surrogate pair
  jb @@WriteZTC
  sub eax, 10000h
  mov edx, eax
  shr eax, 10
  add eax, 0D800h
  mov [xdi], ax
  add xdi, sizeof(CHRW)
  dec ebx
  mov eax, edx
  and eax, 3FFh
  add eax, 0DC00h
  jmp @@WriteByte
@@NoUTF8:
  mov eax, dByte
  jmp @@WriteByte

@@Error:
  xor eax, eax
  ret
UrlEscDecode endp

.const
  UrlEscEncodeSizeTable label BYTE
  ;       NUL  SOH  STX  ETX  EDT  ENQ  ACK  BEL  BS   TAB  LF   VF   FF   CR   SO   SI
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;       DLE  DC1  DC2  DC3  DC4  NAK  SYN  ETB  CAN  BM   SUB  ESC  FS   GS   RS   US
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;       SPC   !    "    #    $    %    &    '    (    )    *    +    ,    -    .    /
  BYTE      3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3
  ;        0    1    2    3    4    5    6    7    8    9    :    ;    <    =    >    ?
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   3,   3,   3,   3,   3,   3
  ;        @    A    B    C    D    E    F    G    H    I    J    K    L    M    N    O
  BYTE      3,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;       P    Q    R    S    T    U    V    W    X    Y    Z    [    \    ]    ^    _
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   3,   3,   3,   1,   1
  ;       `    a    b    c    d    e    f    g    h    i    j    k    l    m    n    o
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;       p    q    r    s    t    u    v    w    x    y    z    {    |    }    ~
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   3,   3,   3,   1,   1

; --------------------------------------------------------------------------------------------------
; Procedure:  UrlEscEncode
; Purpose:    Translate a plain wide string to a wide string containig URL escape sequences.
; Arguments:  Arg1: -> Input wide string.
;             Arg2: -> Output Buffer.
;             Arg3: Output Buffer size in BYTEs.
; Return:     eax = Number of chars written.

.code
align ALIGN_CODE
UrlEscEncode proc uses xbx xdi xsi pInputStr:PSTRINGW, pBuffer:PSTRINGW, dCount:DWORD
  mov xsi, pInputStr
  mov xdi, pBuffer
  mov ebx, dCount
  shr ebx, 1                                            ;ebx = free characters
  jz @@Exit
if TARGET_BITNESS eq 64
  lea r8, UrlEscEncodeSizeTable
  lea r9, HexCharTableW
endif

@@NextChar:
  movzx eax, CHRW ptr [xsi]
  add xsi, sizeof(CHRW)
  cmp eax, 127
  ja @@UTF8
if TARGET_BITNESS eq 32
  cmp BYTE ptr UrlEscEncodeSizeTable[eax], 1
else
  cmp BYTE ptr [r8 + rax], 1
endif
  jne @@Escape
  mov [xdi], ax
  add xdi, sizeof(CHRW)
  dec ebx
  jz @@Exit
  test eax, eax
  jnz @@NextChar
@@Exit:
  mov eax, dCount
  shr eax, 1
  sub eax, ebx
  ret

align ALIGN_CODE
@@UTF8:                                                 ;Translate the char to 2..4 UTF-8 BYTEs
  mov ecx, eax
  and ecx, 0F800h
  .if ecx == 0D800h                                     ;Surrogate
    movzx ecx, CHRW ptr [xsi]
    sub ecx, 0DC00h
    .if eax < 0DC00h && ecx < 400h                      ;Valid pair
      add xsi, sizeof(CHRW)
      sub eax, 0D800h
      shl eax, 10
      lea eax, [eax + ecx + 10000h]
    .else
      mov eax, 0FFFDh                                   ;Replacement char, like Windows does
    .endif
  .endif
  mov edx, eax                                          ;edx = UTF-8 BYTEs, the first in dl
  and edx, 3Fh
  or edx, 80h
  shr eax, 6
  .if eax < 20h
    or eax, 0C0h
    mov ecx, 2
  .else
    mov ecx, eax
    and ecx, 3Fh
    or ecx, 80h
    shl edx, 8
    or edx, ecx
    shr eax, 6
    .if eax < 10h
      or eax, 0E0h
      mov ecx, 3
    .else
      mov ecx, eax
      and ecx, 3Fh
      or ecx, 80h
      shl edx, 8
      or edx, ecx
      shr eax, 6
      or eax, 0F0h
      mov ecx, 4
    .endif
  .endif
  shl edx, 8
  or edx, eax
  jmp @@Write
@@Escape:
  mov edx, eax
  mov ecx, 1
@@Write:                                                ;Write ecx escape sequences
  lea eax, [ecx + 2*ecx]
  cmp eax, ebx
  jae @@NoRoom                                          ;No room for them and the ZTC
  sub ebx, eax
@@:
  movzx eax, dl
  mov CHRW ptr [xdi], "%"
if TARGET_BITNESS eq 32
  mov eax, DCHRW ptr HexCharTableW[sizeof(DCHRW)*eax]
else
  mov eax, DCHRW ptr [r9 + sizeof(DCHRW)*rax]
endif
  mov DCHRW ptr [xdi + sizeof(CHRW)], eax
  add xdi, 3*sizeof(CHRW)
  shr edx, 8
  dec ecx
  jnz @B
  jmp @@NextChar

@@NoRoom:
  m2z CHRW ptr [xdi]
  dec ebx
  jmp @@Exit
UrlEscEncode endp

; --------------------------------------------------------------------------------------------------
; Method:     UrlEscEncodeSize
; Purpose:    Calculates the requiered buffer size for UrlEscEncode method.
; Arguments:  Arg1: -> Input wide string.
; Return:     eax = Number of BYTEs requierd, including the ZTC.

UrlEscEncodeSize proc uses xsi pInputStr:PSTRINGW
  mov xsi, pInputStr
  xor ecx, ecx
  xor eax, eax
  if TARGET_BITNESS eq 64
    lea r8, UrlEscEncodeSizeTable
  endif

  .while TRUE
    movzx eax, CHRW ptr [xsi]
    add xsi, sizeof(CHRW)
    .if eax < 128
      if TARGET_BITNESS eq 32
        movzx edx, BYTE ptr [UrlEscEncodeSizeTable + eax]
      else
        movzx edx, BYTE ptr [r8 + rax]
      endif
      add ecx, edx
      .break .if eax == 0
    .elseif eax < 800h
      add ecx, 6                                        ;2 UTF-8 BYTEs
    .else
      add ecx, 9                                        ;3 UTF-8 BYTEs
      mov edx, eax
      and edx, 0FC00h
      .if edx == 0D800h
        movzx edx, CHRW ptr [xsi]
        and edx, 0FC00h
        .if edx == 0DC00h                               ;Surrogate pair: 4 UTF-8 BYTEs
          add ecx, 3
          add xsi, sizeof(CHRW)
        .endif
      .endif
    .endif
  .endw

  lea eax, [2*ecx]
  ret
UrlEscEncodeSize endp

