; ==================================================================================================
; Title:      URL_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm URL encoding and decoding routines.
; Notes:      Version C.1.0, December 2020
;               - Initial release.
;             Version C.1.1, December 2026
;               - UTF-8 support added. Single escaped BYTEs that are not valid UTF-8 are still
;                 decoded as a char.
;               - UrlEscEncode: crash with chars above 0FFh and buffer overflow corrected.
; ==================================================================================================


externdef HexCharTableW:CHRW

; --------------------------------------------------------------------------------------------------
; Procedure:  UrlEscDecode
; Purpose:    Translate a wide string containig URL escape sequences to a plain wide string.
; Arguments:  Arg1: -> Input wide string.
;             Arg2: -> Output Buffer.
;             Arg3: Output Buffer size in BYTEs.
; Return:     eax = Number of chars written, including the ZTC.

UrlEscDecodeGetHex macro
  .if (ax >= "0" && ax <= "9")
    sub ax, "0"
  .elseif ax >= "A" && ax <= "F"
    sub ax, "A" - 10
  .elseif ax >= "a" && ax <= "f"
    sub ax, "a" - 10
  .else
    xor eax, eax
    jmp @@Exit                                          ;Error
  .endif
endm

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
    xor eax, eax
    lodsw
    .if eax != "%"
      xor eax, eax
      jmp @@Exit
    .endif
    lodsw
    UrlEscDecodeGetHex
    mov edx, eax
    lodsw
    UrlEscDecodeGetHex
    shl edx, 4
    add edx, eax
    .if edx < 80h || edx > 0BFh                         ;Not a continuation BYTE
      xor eax, eax
      jmp @@Exit
    .endif
    and edx, 3Fh
    shl ebx, 6
    or ebx, edx
    dec edi
  .until ZERO?

  mov eax, ebx
  .if eax < dMinimum || eax > 10FFFFh || (eax >= 0D800h && eax <= 0DFFFh)
    xor eax, eax
  .endif
@@Exit:
  mov ecx, dChars
  ret
UrlEscDecodeUTF8 endp

.code
align ALIGN_CODE
UrlEscDecode proc uses xbx xdi xsi pInputStr:PSTRINGW, pBuffer:PSTRINGW, dCount:DWORD
  local dByte:DWORD
.const
  UrlEscDecodeJumpTable POINTER @@0, @@1, @@2

.code
align ALIGN_CODE
  mov xsi, pInputStr
  mov xdi, pBuffer
  mov ebx, dCount
  shr ebx, 1
  xor ecx, ecx
  if TARGET_BITNESS eq 64
    lea r8, UrlEscDecodeJumpTable
  endif

  .while ebx != 0
    lodsw                                               ;ax = [xsi]; add xsi, 2

    .if ax == 0
      mov [xdi], ax
      dec ebx
      .break
    .endif

    if TARGET_BITNESS eq 32
      jmp POINTER ptr [UrlEscDecodeJumpTable + sizeof(POINTER)*ecx]
    else
      jmp POINTER ptr [r8 + sizeof(POINTER)*rcx]
    endif

@@0:
    .if ax == "%"
      mov ecx, 1
    .else
      stosw
      dec ebx
    .endif
    .continue
@@1:
    inc ecx
    UrlEscDecodeGetHex
    mov dx, ax
    .continue
@@2:
    xor ecx, ecx
    UrlEscDecodeGetHex
    shl edx, 4
    add ax, dx
    movzx eax, ax
    .if eax >= 0C2h && eax <= 0F4h                      ;First BYTE of an UTF-8 character?
      mov dByte, eax
      invoke UrlEscDecodeUTF8, xsi, eax
      .if eax == 0
        mov eax, dByte                                  ;No => keep the BYTE as char
      .else
        lea xsi, [xsi + sizeof(CHRW)*xcx]
        .if eax > 0FFFFh                                ;Surrogate pair
          .if ebx < 2
            m2z CHRW ptr [xdi]
            dec ebx
            .break
          .endif
          sub eax, 10000h
          mov edx, eax
          shr eax, 10
          add eax, 0D800h
          stosw
          dec ebx
          mov eax, edx
          and eax, 3FFh
          add eax, 0DC00h
        .endif
      .endif
      xor ecx, ecx
      if TARGET_BITNESS eq 64
        lea r8, UrlEscDecodeJumpTable
      endif
    .endif
    stosw
    dec ebx
  .endw

  mov eax, dCount
  shr eax, 1
  sub eax, ebx
@@Exit:
  ret
UrlEscDecode endp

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
.const
  UrlEscEncodeJumpTable label POINTER
  ;       NUL  SOH  STX  ETX  EDT  ENQ  ACK  BEL  BS   TAB  LF   VF   FF   CR   SO   SI
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;       DLE  DC1  DC2  DC3  DC4  NAK  SYN  ETB  CAN  BM   SUB  ESC  FS   GS   RS   US
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;       SPC   !    "    #    $    %    &    '    (    )    *    +    ,    -    .    /
  POINTER @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@, @@@
  ;        0    1    2    3    4    5    6    7    8    9    :    ;    <    =    >    ?
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@@, @@@, @@@, @@@, @@@, @@@
  ;        @    A    B    C    D    E    F    G    H    I    J    K    L    M    N    O
  POINTER @@@, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;       P    Q    R    S    T    U    V    W    X    Y    Z    [    \    ]    ^    _
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@@, @@@, @@@, @@?, @@?
  ;       `    a    b    c    d    e    f    g    h    i    j    k    l    m    n    o
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;       p    q    r    s    t    u    v    w    x    y    z    {    |    }    ~
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@@, @@@, @@@, @@?, @@?

.code
align ALIGN_CODE
  mov xsi, pInputStr
  mov xdi, pBuffer
  mov ebx, dCount
  shr ebx, 1
  if TARGET_BITNESS eq 64
    lea r8, UrlEscEncodeJumpTable
  endif

  .while ebx != 0
    xor eax, eax
    lodsw                                               ;ax = [xsi]; add xsi, 2

    .if eax > 127
      jmp @@UTF8
    .endif
    if TARGET_BITNESS eq 32
      jmp POINTER ptr [UrlEscEncodeJumpTable + sizeof(POINTER)*eax]
    else
      jmp POINTER ptr [r8 + sizeof(POINTER)*rax]
    endif

@@?:
    stosw
    dec ebx
    .break .if ax == 0
    .continue
@@UTF8:                                                  ;Translate the char to 2..4 UTF-8 BYTEs
    mov ecx, eax
    and ecx, 0F800h
    .if ecx == 0D800h                                   ;Surrogate
      movzx ecx, CHRW ptr [xsi]
      sub ecx, 0DC00h
      .if eax < 0DC00h && ecx < 400h                    ;Valid pair
        add xsi, sizeof(CHRW)
        sub eax, 0D800h
        shl eax, 10
        lea eax, [eax + ecx + 10000h]
      .else
        mov eax, 0FFFDh                                 ;Replacement char, like Windows does
      .endif
    .endif
    mov edx, eax                                        ;edx = UTF-8 BYTEs, the first in dl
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
@@@:
    mov edx, eax
    mov ecx, 1
@@Write:                                                ;Write ecx escape sequences
    lea eax, [ecx + 2*ecx]
    .if eax >= ebx                                      ;No room for them and the ZTC
      m2z CHRW ptr [xdi]
      dec ebx
      .break
    .endif
    sub ebx, eax
    .repeat
      mov ax, '%'
      stosw
      movzx eax, dl
      if TARGET_BITNESS eq 32
        mov eax, DCHRW ptr [HexCharTableW + sizeof(DCHRW)*eax]
      else
        lea r9, HexCharTableW
        mov eax, DCHRW ptr [r9 + sizeof(DCHRW)*rax]
      endif
      stosd
      shr edx, 8
      dec ecx
    .until ZERO?
  .endw

  mov eax, dCount
  shr eax, 1
  sub eax, ebx
  ret
UrlEscEncode endp

; --------------------------------------------------------------------------------------------------
; Method:     UrlEscEncodeSize
; Purpose:    Calculates the requiered buffer size for UrlEscEncode method.
; Arguments:  Arg1: -> Input wide string.
; Return:     eax = Number of BYTEs requierd, including the ZTC.

UrlEscEncodeSize proc uses xsi pInputStr:PSTRINGW
.const
  UrlEscEncodeSizeTable label POINTER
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

.code
align ALIGN_CODE
  mov xsi, pInputStr
  xor ecx, ecx
  xor eax, eax
  if TARGET_BITNESS eq 64 
    lea r8, UrlEscEncodeSizeTable
  endif

  .while TRUE
    lodsw                                               ;ax = [xsi]; add xsi, 2
    .if ax < 128
      if TARGET_BITNESS eq 32
        movzx edx, BYTE ptr [UrlEscEncodeSizeTable + eax]
      else
        movzx edx, BYTE ptr [r8 + rax]
      endif
      add ecx, edx
      .break .if ax == 0
    .elseif ax < 800h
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

