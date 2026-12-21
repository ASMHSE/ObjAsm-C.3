; ==================================================================================================
; Title:      Json.inc
; Author:     G. Friedrich
; Version:    C.2.7
; Purpose:    ObjAsm support of JSON (JavaScript Object Notation) objects.
; Links:      https://www.json.org/json-en.html
;             https://www.rfc-editor.org/rfc/rfc8259
;             https://www.ietf.org/rfc/rfc4627.txt
;             https://tools.ietf.org/html/rfc8259
;             https://www.w3schools.com/js/js_json.asp
;             https://jsonformatter.curiousconcept.com/#
; References: RFC8259, RFC7159, RFC4627, ECMA-404
; Notes:      Version C.1.0, December 2020.
;               - Initial release.
;             Version C.1.1, June 2021.
;               - Booleans were saved now in double quotes.
;               - Comments added.
;             Version C.1.2, December 2022.
;               - BOM reading added.
;               - Empty Arrays/Objects are written in one line.
;               - Description corrected.
;             Version C.2.1, February 2023.
;               - String encoding and decoding always active.
;               - JsonEscEncode and JsonEscDecode modified JsonEscEncodeSize corrected.
;             Version C.2.2, February 2023.
;               - Bug in JsonGetValue detected by HSE.
;             Version C.2.3, September 2023.
;               - JsonGetNumberEnd bug corrected.
;             Version C.2.4, March 2024.
;               - JSON_TYPE_NULL leak corrected.
;             Version C.2.5, April 2025.
;               - Quotes removed from JSON_TYPE_BOOLEAN and JSON_TYPE_NULL.
;             Version C.2.6, September 2025.
;               - JsonEscEncode & JsonEscDecode bugs corrected.
;               - GetFirstProperty and GetLastProperty methods added.
;             Version C.2.7, November 2026.
;               - JsonGetStringEnd: escaped quotes (\") are now handled correctly.
;               - JsonGetStringEnd: unescaped control chars are rejected (RFC8259 sec. 7).
;               - JsonEscDecode: robust char counting, error return value -1.
;               - JsonEscEncode: '"' and all control chars are escaped now.
;               - JsonEscEncode: new dOptions argument (CR+LF => "\n" if JSON_FLAG_USE_CRLF).
;               - JsonEscEncode: ANSI chars > 127 are converted using the ANSI code page.
;               - JsonEscEncodeSize: buffer size calculation corrected.
;               - JsonGetNumberEnd: end checks corrected, "-", "-.5", "-e5" rejected.
;               - Keys are escaped on writing and decoded on reading.
;               - Trailing commas and trailing characters after the root value are rejected.
;               - Read: BOM skipping, return value, memory leak and UTF-8 ZTC corrected.
;               - GetFirstProperty, GetLastProperty: NULL returned if there are no children.
;               - Navigation methods check that the parent can hold children.
;               - AddData: JSON_TYPE_NULL supported, booleans validated, NULL on failure.
;               - Write: line breaks according to JSON_FLAG_USE_CRLF.
;               - Write: booleans written as literals, invalid values written as null.
;               - Done: root value of scalar documents is freed.
;               - Comments corrected.
;               - The returned strings are defined only once, to allow LoadObjects.
; ==================================================================================================


JSON_TYPE_NULL      equ 0
JSON_TYPE_STRING    equ 1
JSON_TYPE_NUMBER    equ 2
JSON_TYPE_BOOLEAN   equ 3
JSON_TYPE_ARRAY     equ 4
JSON_TYPE_OBJECT    equ 5
JSON_TYPE_ERROR     equ -1
JSON_TYPE_ROOT      equ -2

INDENTATION_STEP    equ 2

if IMPLEMENT
  CStr JSON_TRUE,  "true"                   ;Returned strings matching the target string type
  CStr JSON_FALSE, "false"
  CStr JSON_NULL,  "null"
else
  externdef JSON_TRUE:CHR                              ;Defined in the object library
  externdef JSON_FALSE:CHR
  externdef JSON_NULL:CHR
endif

PJSON_PROPERTY typedef ptr JSON_PROPERTY
JSON_PROPERTY struc
  pParent       PJSON_PROPERTY  ?
  Siblings      LDLL_MEMBER     <>
  dType         DWORD           ?         ;JSON_TYPE_xxx (JSON_TYPE_ROOT .. JSON_TYPE_OBJECT)
  pName         PSTRING         ?
  union
    pValue      PSTRING         ?         ;String representation of the value (scalar types)
    Children    LDLL_CONTROL    <>        ;Child list (JSON_TYPE_ARRAY, JSON_TYPE_OBJECT, root)
  ends
JSON_PROPERTY ends

JSON_FLAG_USE_CRLF  equ   BIT00           ;Read:  "\n" is decoded as CR+LF.
                                          ;Write: CR+LF is encoded as "\n" and
                                          ;        line breaks are written as CR+LF (otherwise LF).

; --------------------------------------------------------------------------------------------------
; Object:     Json
; Purpose:    This object provides the functionality to read and write information in JSON format.
; Notes:      - Numeric and Boolean values are recognized when reading, but not translated into
;               a value. It is up to the host to interpret the string value and convert it to the
;               desired format, e.g. BYTE, WORD, DWORD, QWORD, REAL4, REAL8 etc.
;             - JSON is encoded using UTF-8 => https://www.rfc-editor.org/rfc/rfc8259#section-8.1
;               It is strongly recommended to compile this object using WIDE strings. Using ANSI
;               strings may lead to data loss when converting to ANSI.
;             - In this implementation, a property is a Key/Value pair.
;             - The root property is always unnamed. The host must set its type
;               (JSON_TYPE_OBJECT or JSON_TYPE_ARRAY) before adding properties to it.
;             - Only properties of type JSON_TYPE_ARRAY, JSON_TYPE_OBJECT, JSON_TYPE_ROOT or
;               JSON_TYPE_ERROR can hold children.
;
; Sample code when creating a new JSON:
;
;    local DskStream:$Obj(DiskStream), pParent:PJSON_PROPERTY, pChild:PJSON_PROPERTY
;
;    New DskStream::DiskStream
;    OCall DskStream::DiskStream.Init, xsi, addr cConfigFileName, GENERIC_WRITE, \
;                                      -1, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
;    mov xbx, $New(Json)
;    OCall xbx::Json.Init, xsi
;    mov [xbx].$Obj(Json).RootProperty.dType, JSON_TYPE_OBJECT
;    mov [xbx].$Obj(Json).dFlags, JSON_FLAG_USE_CRLF
;
;    ...
;
;    OCall xbx::Json.Write, addr DskStream
;    Destroy xbx
;    OCall DskStream::DiskStream.Truncate
;    OCall DskStream::DiskStream.Done
;
;
; Sample code when reading an existing JSON:
;
;    local DskStream:$Obj(DiskStream)
;
;    New DskStream::DiskStream
;    OCall DskStream::DiskStream.Init, xsi, addr cConfigFileName, GENERIC_READ, \
;                                      -1, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
;    mov xbx, $New(Json)
;    OCall xbx::Json.Init, xsi
;    OCall xbx::Json.Read, addr DskStream
;
;
;    Destroy xbx
;    OCall DskStream::DiskStream.Done


Object Json, JsonID, Streamable
  VirtualMethod     AddArray,         PJSON_PROPERTY, PSTRING
  VirtualMethod     AddData,          PJSON_PROPERTY, PSTRING, DWORD, PSTRING
  VirtualMethod     AddObject,        PJSON_PROPERTY, PSTRING
  VirtualMethod     DelProperty,      PJSON_PROPERTY
  RedefineMethod    Done
  VirtualMethod     GetArrayItem,     PJSON_PROPERTY, DWORD
  VirtualMethod     GetFirstProperty, PJSON_PROPERTY
  VirtualMethod     GetLastProperty,  PJSON_PROPERTY
  VirtualMethod     GetNextProperty,  PJSON_PROPERTY
  VirtualMethod     GetPrevProperty,  PJSON_PROPERTY
  VirtualMethod     GetProperty,      PJSON_PROPERTY, PSTRING
  VirtualMethod     Read,             $ObjPtr(Stream)
  VirtualMethod     Write,            $ObjPtr(Stream)
  VirtualMethod     WriteProperty,    $ObjPtr(Stream), PJSON_PROPERTY, POINTER
  RedefineMethod    Load,             $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    Store,            $ObjPtr(Stream)

  DefineVariable    RootProperty,     JSON_PROPERTY,  {, {}, JSON_TYPE_ERROR, NULL}
  DefineVariable    dFlags,           DWORD,          0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

externdef HexCharTableW:CHRW

JsonIsContainer       proto :PJSON_PROPERTY
JsonNewProperty       proto :PJSON_PROPERTY, :PSTRING, :DWORD
JsonClearRoot         proto :$ObjPtr(Json)
JsonNewStr            proto :PSTRINGW, :DWORD
JsonWriteEscStr       proto :$ObjPtr(Stream), :PSTRING, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonEscDecode
; Purpose:    Translate a WIDE string containing JSON escape sequences to a plain WIDE string.
; Arguments:  Arg1: -> Input WIDE string.
;             Arg2: -> Output WIDE buffer. It can be the same as the input string.
;             Arg3: Input WIDE chars.
;             Arg4: Options: JSON_FLAG_USE_CRLF set means decode "\n" as CR+LF.
; Return:     eax = Number of chars written or -1 if an invalid escape sequence was found.
; Note:       - The output buffer only contains a ZTC if it is part of the input string.
;               The ZTC is not included in the returned char count.
;             - The output is never longer than the input, so in-place decoding is safe.

JsonEscDecodeGetHex macro
  .if ax >= "0" && ax <= "9"
    sub ax, "0"
  .elseif ax >= "A" && ax <= "F"
    sub ax, "A" - 10
  .elseif ax >= "a" && ax <= "f"
    sub ax, "a" - 10
  .else
    jmp @@Error                                         ;Invalid hex digit
  .endif
endm

JsonEscDecode proc uses xbx xdi xsi pInputStr:PSTRINGW, pBuffer:PSTRINGW, dCharCount:DWORD, dOptions:DWORD
.const
  JsonEscDecodeJumpTable POINTER @@0, @@1, @@2, @@3, @@4, @@5

.code
  mov xsi, pInputStr
  mov xdi, pBuffer
  mov ebx, dCharCount                                   ;ebx = remaining input chars
  xor ecx, ecx                                          ;ecx = state
  xor edx, edx                                          ;edx = \uXXXX accumulator
  if TARGET_BITNESS eq 64
    lea r8, JsonEscDecodeJumpTable
  endif

  .while ebx != 0
    lodsw                                               ;ax = [xsi]; add xsi, 2
    dec ebx                                             ;Each input char is counted once

    .if ax == 0
      mov [xdi], ax                                     ;Copy the ZTC but don't count it
      .break
    .endif

    if TARGET_BITNESS eq 32
      jmp POINTER ptr [JsonEscDecodeJumpTable + sizeof(POINTER)*xcx]
    else
      jmp POINTER ptr [r8 + sizeof(POINTER)*xcx]
    endif

@@0:                                                    ;Plain char
    .if ax == '\'
      mov ecx, 1
    .else
      stosw
    .endif
    .continue
@@1:                                                    ;Char after "\"
    xor ecx, ecx
    .if ax == '"' || ax == '\' || ax == '/'
      stosw
    .elseif ax == 'b'
      mov CHRW ptr [xdi], 08                            ;Backspace
      add xdi, sizeof(CHRW)
    .elseif ax == 'f'
      mov CHRW ptr [xdi], 12                            ;Formfeed
      add xdi, sizeof(CHRW)
    .elseif ax == 'n'
      .ifBitSet dOptions, JSON_FLAG_USE_CRLF
        mov DCHRW ptr [xdi], 10*256*256+13              ;CR + LF (Windows)
        add xdi, 2*sizeof(CHRW)
      .else
        mov CHRW ptr [xdi], 10                          ;Linefeed
        add xdi, sizeof(CHRW)
      .endif
    .elseif ax == 'r'
      mov CHRW ptr [xdi], 13                            ;Carriage return
      add xdi, sizeof(CHRW)
    .elseif ax == 't'
      mov CHRW ptr [xdi], 09                            ;Horizontal tab
      add xdi, sizeof(CHRW)
    .elseif ax == 'u'
      mov ecx, 2                                        ;4 hex digits follow
    .else
      jmp @@Error                                       ;Invalid escape sequence
    .endif
    .continue
@@2:                                                    ;1st hex digit
    inc ecx
    JsonEscDecodeGetHex
    mov dx, ax
    .continue
@@3:                                                    ;2nd hex digit
    inc ecx
    JsonEscDecodeGetHex
    shl edx, 4
    add dx, ax
    .continue
@@4:                                                    ;3rd hex digit
    inc ecx
    JsonEscDecodeGetHex
    shl edx, 4
    add dx, ax
    .continue
@@5:                                                    ;4th hex digit
    xor ecx, ecx
    JsonEscDecodeGetHex
    shl edx, 4
    add ax, dx
    stosw
  .endw

  test ecx, ecx                                         ;Incomplete escape sequence?
  jnz @@Error
  mov xax, xdi
  sub xax, pBuffer
  shr eax, $Log2(CHRW)
  ret

@@Error:
  mov eax, -1
  ret
JsonEscDecode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonEscEncode
; Purpose:    Translate a plain string to a WIDE string containing JSON escape sequences.
; Arguments:  Arg1: -> Input ANSI/WIDE string according to TARGET_STR_TYPE.
;             Arg2: -> Output WIDE buffer. Use JsonEscEncodeSize to calculate its size.
;             Arg3: Input chars.
;             Arg4: Options: JSON_FLAG_USE_CRLF set means encode CR+LF as "\n".
; Return:     eax = Number of chars written, including the ZTC if it is part of the input string.
; Note:       - The output buffer only contains a ZTC if it is part of the input string.
;             - All chars > 127 are written as \uXXXX, so the output contains only ASCII chars.
;             - ANSI: chars > 127 are converted using the ANSI code page (single byte only).

JsonEscEncode proc uses xbx xdi xsi pInputStr:PSTRING, pBuffer:PSTRINGW, dCharCount:DWORD, dOptions:DWORD
  local pAnsiChar:POINTER, wChar:CHRW
.const
  JsonEscEncodeJumpTable label POINTER
  ;       NUL  SOH  STX  ETX  EOT  ENQ  ACK  BEL  BS   TAB  LF   VT   FF   CR   SO   SI
  POINTER @@?, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@b, @@t, @@n, @@u, @@f, @@r, @@u, @@u
  ;       DLE  DC1  DC2  DC3  DC4  NAK  SYN  ETB  CAN  EM   SUB  ESC  FS   GS   RS   US
  POINTER @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u, @@u
  ;       SPC   !    "    #    $    %    &    '    (    )    *    +    ,    -    .    /
  POINTER @@?, @@?, @@3, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@2
  ;        0    1    2    3    4    5    6    7    8    9    :    ;    <    =    >    ?
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;        @    A    B    C    D    E    F    G    H    I    J    K    L    M    N    O
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;        P    Q    R    S    T    U    V    W    X    Y    Z    [    \    ]    ^    _
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@1, @@?, @@?, @@?
  ;        `    a    b    c    d    e    f    g    h    i    j    k    l    m    n    o
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?
  ;        p    q    r    s    t    u    v    w    x    y    z    {    |    }    ~   DEL
  POINTER @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?, @@?

.code
  mov xsi, pInputStr
  mov xdi, pBuffer
  mov ebx, dCharCount
  if TARGET_BITNESS eq 64
    lea r8, JsonEscEncodeJumpTable
  endif

  .while ebx != 0
    xor eax, eax
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      lodsw                                             ;ax = [xsi]; add xsi, 2
    else
      lodsb                                             ;al = [xsi]; add xsi, 1
    endif

    .if ax > 127
      if TARGET_STR_TYPE eq STR_TYPE_ANSI
        lea xax, [xsi - 1]
        mov pAnsiChar, xax
        mov wChar, 0
        invoke MultiByteToWideChar, CP_ACP, 0, pAnsiChar, 1, addr wChar, 1
        movzx eax, wChar
        if TARGET_BITNESS eq 64
          lea r8, JsonEscEncodeJumpTable                ;Restore volatile register
        endif
      endif
      jmp @@u
    .endif
    if TARGET_BITNESS eq 32
      jmp POINTER ptr [JsonEscEncodeJumpTable + sizeof(POINTER)*xax]
    else
      jmp POINTER ptr [r8 + sizeof(POINTER)*xax]
    endif

@@?:                                                    ;Char without escaping
    stosw
    dec ebx
    .break .if ax == 0
    .continue
@@u:                                                    ;\uXXXX
    movzx edx, ax
    mov eax, 'u'*65536 + '\'
    stosd
    movzx eax, dh
    mov xcx, offset HexCharTableW
    mov eax, [xcx + sizeof(DCHRW)*xax]
    stosd
    movzx eax, dl
    mov eax, [xcx + sizeof(DCHRW)*xax]
    stosd
    dec ebx
    .continue
@@1:
    mov eax, '\'*65536 + '\'
    stosd
    dec ebx
    .continue
@@2:
    mov eax, '/'*65536 + '\'
    stosd
    dec ebx
    .continue
@@3:
    mov eax, '"'*65536 + '\'
    stosd
    dec ebx
    .continue
@@b:
    mov eax, 'b'*65536 + '\'
    stosd
    dec ebx
    .continue
@@f:
    mov eax, 'f'*65536 + '\'
    stosd
    dec ebx
    .continue
@@n:
    mov eax, 'n'*65536 + '\'
    stosd
    dec ebx
    .continue
@@r:
    .ifBitSet dOptions, JSON_FLAG_USE_CRLF
      .if ebx > 1                                       ;Is there a next char?
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          movzx edx, CHRW ptr [xsi]
        else
          movzx edx, BYTE ptr [xsi]
        endif
        .if edx == 10                                   ;CR + LF => "\n"
          if TARGET_STR_TYPE eq STR_TYPE_WIDE
            add xsi, sizeof(CHRW)
          else
            add xsi, sizeof(BYTE)
          endif
          mov eax, 'n'*65536 + '\'
          stosd
          sub ebx, 2
          .continue
        .endif
      .endif
    .endif
    mov eax, 'r'*65536 + '\'
    stosd
    dec ebx
    .continue
@@t:
    mov eax, 't'*65536 + '\'
    stosd
    dec ebx
  .endw

  mov xax, xdi
  sub xax, pBuffer
  shr eax, $Log2(CHRW)
  ret
JsonEscEncode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonEscEncodeSize
; Purpose:    Calculate the required buffer size for the JsonEscEncode procedure.
; Arguments:  Arg1: -> Input ANSI/WIDE string according to TARGET_STR_TYPE.
; Return:     eax = Number of bytes required, including the ZTC, to hold the output STRINGW.

JsonEscEncodeSize proc uses xsi pInputStr:PSTRING
.const
  JsonEscEncodeSizeTable label BYTE
  ;       NUL  SOH  STX  ETX  EOT  ENQ  ACK  BEL  BS   TAB  LF   VT   FF   CR   SO   SI
  BYTE      1,   6,   6,   6,   6,   6,   6,   6,   2,   2,   2,   6,   2,   2,   6,   6
  ;       DLE  DC1  DC2  DC3  DC4  NAK  SYN  ETB  CAN  EM   SUB  ESC  FS   GS   RS   US
  BYTE      6,   6,   6,   6,   6,   6,   6,   6,   6,   6,   6,   6,   6,   6,   6,   6
  ;       SPC   !    "    #    $    %    &    '    (    )    *    +    ,    -    .    /
  BYTE      1,   1,   2,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   2
  ;        0    1    2    3    4    5    6    7    8    9    :    ;    <    =    >    ?
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;        @    A    B    C    D    E    F    G    H    I    J    K    L    M    N    O
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;        P    Q    R    S    T    U    V    W    X    Y    Z    [    \    ]    ^    _
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   2,   1,   1,   1
  ;        `    a    b    c    d    e    f    g    h    i    j    k    l    m    n    o
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1
  ;        p    q    r    s    t    u    v    w    x    y    z    {    |    }    ~   DEL
  BYTE      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1

.code
  mov xsi, pInputStr
  xor ecx, ecx
  xor eax, eax
  if TARGET_BITNESS eq 64
    lea r8, JsonEscEncodeSizeTable
  endif

  .while TRUE
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      lodsw                                             ;ax = [xsi]; add xsi, 2
    else
      lodsb                                             ;al = [xsi]; add xsi, 1
    endif
    .if ax < 128
      if TARGET_BITNESS eq 32
        movzx edx, BYTE ptr [JsonEscEncodeSizeTable + xax]
      else
        movzx edx, BYTE ptr [r8 + xax]
      endif
      add ecx, edx
      .break .if ax == 0
    .else
      add ecx, 6                                        ;\uXXXX
    .endif
  .endw

  lea eax, [2*ecx]
  ret
JsonEscEncodeSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonIsContainer
; Purpose:    Check if a JSON_PROPERTY can hold children (i.e. it does not hold a scalar value).
; Arguments:  Arg1: -> JSON_PROPERTY.
; Return:     eax = TRUE if the property can hold children, otherwise FALSE.

JsonIsContainer proc pProperty:PJSON_PROPERTY
  xor eax, eax
  mov xcx, pProperty
  .if xcx != NULL
    mov edx, [xcx].JSON_PROPERTY.dType
    .if edx != JSON_TYPE_STRING && edx != JSON_TYPE_NUMBER && \
        edx != JSON_TYPE_BOOLEAN && edx != JSON_TYPE_NULL
      inc eax
    .endif
  .endif
  ret
JsonIsContainer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonNewProperty
; Purpose:    Create a new JSON_PROPERTY and append it to the children of a parent JSON_PROPERTY.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
;             Arg2: -> Name. Ignored for array items, otherwise required.
;             Arg3: Property type.
; Return:     xax -> JSON_PROPERTY or NULL if failed.

JsonNewProperty proc uses xbx xdi pParent:PJSON_PROPERTY, pName:PSTRING, dType:DWORD
  xor ebx, ebx                                          ;xbx -> new JSON_PROPERTY
  invoke JsonIsContainer, pParent
  .if eax != FALSE
    mov xdi, pParent
    .if [xdi].JSON_PROPERTY.dType == JSON_TYPE_ARRAY || pName != NULL
      MemAlloc sizeof(JSON_PROPERTY), MEM_INIT_ZERO
      .if xax != NULL
        mov xbx, xax
        mov [xbx].JSON_PROPERTY.pParent, xdi
        mov eax, dType
        mov [xbx].JSON_PROPERTY.dType, eax
        .if [xdi].JSON_PROPERTY.dType != JSON_TYPE_ARRAY  ;Array items have no name
          invoke StrNew, pName
          .if xax == NULL
            MemFree xbx
            xor ebx, ebx
            jmp @@Exit
          .endif
          mov [xbx].JSON_PROPERTY.pName, xax
        .endif
        lea xax, [xdi].JSON_PROPERTY.Children
        lea xcx, [xbx].JSON_PROPERTY.Siblings
        LDLL_Append xax, xcx, xdx
      .endif
    .endif
  .endif
@@Exit:
  mov xax, xbx
  ret
JsonNewProperty endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonClearRoot
; Purpose:    Free the content of the root property.
; Arguments:  Arg1: -> Json instance.
; Return:     Nothing.

JsonClearRoot proc uses xbx xsi pJson:$ObjPtr(Json)
  mov xsi, pJson
  lea xbx, [xsi].$Obj(Json).RootProperty
  invoke JsonIsContainer, xbx
  .if eax == FALSE
    invoke StrDispose, [xbx].JSON_PROPERTY.pValue       ;Scalar root value
  .else
    ;Delete all children recursively
    .while TRUE
      mov xax, [xbx].JSON_PROPERTY.Children.pLastMember
      .break .if xax == NULL
      lea xdx, [xax - offset JSON_PROPERTY.Siblings]    ;xdx -> JSON_PROPERTY
      OCall xsi::Json.DelProperty, xdx
    .endw
  .endif
  mov [xbx].JSON_PROPERTY.Children.pFirstMember, NULL   ;Also clears pValue
  mov [xbx].JSON_PROPERTY.Children.pLastMember, NULL
  ret
JsonClearRoot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonNewStr
; Purpose:    Create a new string according to TARGET_STR_TYPE from a part of a WIDE string.
; Arguments:  Arg1: -> WIDE chars.
;             Arg2: Number of WIDE chars.
; Return:     xax -> New string or NULL if failed.

JsonNewStr proc uses xbx pWideStr:PSTRINGW, dChars:DWORD
  local pStr:POINTER

  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    mov ebx, dChars
    add ebx, ebx                                        ;DBCS: max. 2 bytes per WIDE char
    mov pStr, $invoke(StrAllocA, ebx)
    .if xax != NULL
      invoke WideCharToMultiByte, CP_ACP, 0, pWideStr, dChars, pStr, ebx, NULL, NULL
      mov xcx, pStr
      mov CHRA ptr [xcx + xax], 0                       ;Set the ZTC
      mov xax, xcx
    .endif
  else
    invoke StrCNewW, pWideStr, dChars
  endif
  ret
JsonNewStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  JsonWriteEscStr
; Purpose:    Write a string in double quotes, JSON escaped and UTF-8 encoded, to a stream.
; Arguments:  Arg1: -> Stream.
;             Arg2: -> String according to TARGET_STR_TYPE. NULL is written as "".
;             Arg3: Options (JSON_FLAG_USE_CRLF).
; Return:     Nothing.

JsonWriteEscStr proc uses xbx xdi xsi pStream:$ObjPtr(Stream), pStr:PSTRING, dOptions:DWORD
  OCall pStream::Stream.BinWrite8, '"'
  mov xbx, pStr
  .if xbx != NULL
    invoke JsonEscEncodeSize, xbx
    mov xdi, $MemAlloc(eax)
    .if xdi != NULL
      invoke StrSize, xbx                               ;Bytes, incl. ZTC
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        shr eax, 1                                      ;Chars, incl. ZTC
      endif
      invoke JsonEscEncode, xbx, xdi, eax, dOptions
      invoke WideToUTF8Size, xdi
      mov xsi, $MemAlloc(eax)
      .if xsi != NULL
        invoke WideToUTF8, xsi, xdi, -1
        dec eax                                         ;Discard ZTC
        OCall pStream::Stream.BinWrite, xsi, eax
        MemFree xsi
      .endif
      MemFree xdi
    .endif
  .endif
  OCall pStream::Stream.BinWrite8, '"'
  ret
JsonWriteEscStr endp

; --------------------------------------------------------------------------------------------------
; Method:     Json.AddArray
; Purpose:    Create a new JSON array.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
;             Arg2: -> Array name. Ignored if the parent is an array.
; Return:     xax -> JSON_PROPERTY or NULL if failed.

Method Json.AddArray,, pParent:PJSON_PROPERTY, pName:PSTRING
  invoke JsonNewProperty, pParent, pName, JSON_TYPE_ARRAY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.AddData
; Purpose:    Create a new JSON value.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
;             Arg2: -> Name. Ignored if the parent is an array.
;             Arg3: Property type [JSON_TYPE_STRING, JSON_TYPE_NUMBER, JSON_TYPE_BOOLEAN,
;                                  JSON_TYPE_NULL].
;             Arg4: -> String representation of the value.
;                   JSON_TYPE_BOOLEAN: "true" or "false".
;                   JSON_TYPE_NULL: ignored.
; Return:     xax -> JSON_PROPERTY or NULL if failed.

Method Json.AddData, uses xbx, pParent:PJSON_PROPERTY, pName:PSTRING, dType:DWORD, pValue:PSTRING
  local pNewValue:PSTRING

  mov pNewValue, NULL
  mov eax, dType
  .if eax == JSON_TYPE_STRING || eax == JSON_TYPE_NUMBER
    .if pValue != NULL
      mov pNewValue, $invoke(StrNew, pValue)
    .endif
  .elseif eax == JSON_TYPE_BOOLEAN
    .if pValue != NULL
      invoke StrComp, pValue, offset JSON_TRUE
      .if eax == 0
        mov pNewValue, $invoke(StrNew, offset JSON_TRUE)
      .else
        invoke StrComp, pValue, offset JSON_FALSE
        .if eax == 0
          mov pNewValue, $invoke(StrNew, offset JSON_FALSE)
        .endif
      .endif
    .endif
  .elseif eax == JSON_TYPE_NULL
    mov pNewValue, $invoke(StrNew, offset JSON_NULL)
  .endif

  xor ebx, ebx                                          ;xbx -> new JSON_PROPERTY
  .if pNewValue != NULL
    invoke JsonNewProperty, pParent, pName, dType
    .if xax != NULL
      mov xbx, xax
      mov xax, pNewValue
      mov [xbx].JSON_PROPERTY.pValue, xax
    .else
      invoke StrDispose, pNewValue
    .endif
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.AddObject
; Purpose:    Create a new JSON object.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
;             Arg2: -> Object name. Ignored if the parent is an array.
; Return:     xax -> JSON_PROPERTY or NULL if failed.

Method Json.AddObject,, pParent:PJSON_PROPERTY, pName:PSTRING
  invoke JsonNewProperty, pParent, pName, JSON_TYPE_OBJECT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.Done
; Purpose:    Finalize the Json object.
; Arguments:  None.
; Return:     Nothing.

Method Json.Done, uses xsi
  SetObject xsi
  invoke JsonClearRoot, xsi
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.DelProperty
; Purpose:    Delete a JSON_PROPERTY and all its children.
; Arguments:  Arg1: -> JSON_PROPERTY. If it is the root property, only its content is deleted.
; Return:     Nothing.

Method Json.DelProperty, uses xbx xsi, pProperty:PJSON_PROPERTY
  SetObject xsi
  mov xbx, pProperty
  lea xax, [xsi].RootProperty
  .if xbx == xax
    invoke JsonClearRoot, xsi                           ;The root is embedded in the object
  .elseif xbx != NULL
    invoke JsonIsContainer, xbx
    .if eax == FALSE
      invoke StrDispose, [xbx].JSON_PROPERTY.pValue
    .else
      ;Delete all children recursively
      .while TRUE
        mov xax, [xbx].JSON_PROPERTY.Children.pLastMember
        .break .if xax == NULL
        lea xdx, [xax - offset JSON_PROPERTY.Siblings]  ;xdx -> JSON_PROPERTY
        OCall xsi.DelProperty, xdx
      .endw
    .endif
    invoke StrDispose, [xbx].JSON_PROPERTY.pName
    mov xdx, [xbx].JSON_PROPERTY.pParent
    .if xdx != NULL
      lea xax, [xdx].JSON_PROPERTY.Children
      lea xcx, [xbx].JSON_PROPERTY.Siblings
      LDLL_Remove xax, xcx, xdx, xsi                    ;xsi is not used afterwards
    .endif
    MemFree xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.GetArrayItem
; Purpose:    Get a JSON_PROPERTY from an array at a specific index position.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
;             Arg2: Index [0..n-1].
; Return:     xax -> JSON_PROPERTY or NULL if not found.

Method Json.GetArrayItem,, pParent:PJSON_PROPERTY, dIndex:DWORD
  invoke JsonIsContainer, pParent                       ;xax = 0 if FALSE
  .if eax != FALSE
    mov xax, pParent
    mov xax, [xax].JSON_PROPERTY.Children.pFirstMember
    mov edx, dIndex
    .while xax != NULL
      lea xcx, [xax - offset JSON_PROPERTY.Siblings]    ;xcx -> JSON_PROPERTY
      .if edx == 0
        mov xax, xcx
        .break
      .endif
      mov xax, [xcx].JSON_PROPERTY.Siblings.pLinkFwrd
      dec edx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.GetFirstProperty
; Purpose:    Get the first JSON_PROPERTY from a parent JSON_PROPERTY.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
; Return:     xax -> JSON_PROPERTY or NULL if not found.

Method Json.GetFirstProperty,, pParent:PJSON_PROPERTY
  invoke JsonIsContainer, pParent                       ;xax = 0 if FALSE
  .if eax != FALSE
    mov xax, pParent
    mov xax, [xax].JSON_PROPERTY.Children.pFirstMember
    .if xax != NULL
      lea xax, [xax - offset JSON_PROPERTY.Siblings]    ;xax -> JSON_PROPERTY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.GetLastProperty
; Purpose:    Get the last JSON_PROPERTY from a parent JSON_PROPERTY.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
; Return:     xax -> JSON_PROPERTY or NULL if not found.

Method Json.GetLastProperty,, pParent:PJSON_PROPERTY
  invoke JsonIsContainer, pParent                       ;xax = 0 if FALSE
  .if eax != FALSE
    mov xax, pParent
    mov xax, [xax].JSON_PROPERTY.Children.pLastMember
    .if xax != NULL
      lea xax, [xax - offset JSON_PROPERTY.Siblings]    ;xax -> JSON_PROPERTY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.GetNextProperty
; Purpose:    Get the next JSON_PROPERTY from a specific JSON_PROPERTY.
; Arguments:  Arg1: -> Starting JSON_PROPERTY.
; Return:     xax -> JSON_PROPERTY or NULL if not found.

Method Json.GetNextProperty,, pProperty:PJSON_PROPERTY
  mov xax, pProperty
  .if xax != NULL
    mov xax, [xax].JSON_PROPERTY.Siblings.pLinkFwrd
    .if xax != NULL
      lea xax, [xax - offset JSON_PROPERTY.Siblings]    ;xax -> JSON_PROPERTY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.GetPrevProperty
; Purpose:    Get the previous JSON_PROPERTY from a specific JSON_PROPERTY.
; Arguments:  Arg1: -> Starting JSON_PROPERTY.
; Return:     xax -> JSON_PROPERTY or NULL if not found.

Method Json.GetPrevProperty,, pProperty:PJSON_PROPERTY
  mov xax, pProperty
  .if xax != NULL
    mov xax, [xax].JSON_PROPERTY.Siblings.pLinkBack
    .if xax != NULL
      lea xax, [xax - offset JSON_PROPERTY.Siblings]    ;xax -> JSON_PROPERTY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.GetProperty
; Purpose:    Find the JSON_PROPERTY with a specific name.
; Arguments:  Arg1: -> Parent JSON_PROPERTY.
;             Arg2: -> Property name.
; Return:     xax -> JSON_PROPERTY or NULL if not found.

Method Json.GetProperty, uses xbx, pParent:PJSON_PROPERTY, pName:PSTRING
  xor ebx, ebx                                          ;xbx -> JSON_PROPERTY found
  .if pName != NULL
    invoke JsonIsContainer, pParent
    .if eax != FALSE
      mov xax, pParent
      mov xbx, [xax].JSON_PROPERTY.Children.pFirstMember
      .while xbx != NULL
        lea xbx, [xbx - offset JSON_PROPERTY.Siblings]  ;xbx -> JSON_PROPERTY
        .if [xbx].JSON_PROPERTY.pName != NULL           ;Array items have no name
          invoke StrComp, [xbx].JSON_PROPERTY.pName, pName
          .break .if eax == 0                           ;Found if eax = 0
        .endif
        mov xbx, [xbx].JSON_PROPERTY.Siblings.pLinkFwrd
      .endw
    .endif
  .endif
  mov xax, xbx
MethodEnd

JsonParseUTF8 proto :POINTER, :POINTER, :DWORD           ;Defined behind JsonGetValue

; --------------------------------------------------------------------------------------------------
; Method:     Json.Load
; Purpose:    Load the JSON document from a stream. The text is stored with a size prefix, so that
;             a Json can be part of a larger stream.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     eax = Error code.

Method Json.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  local pMemBlockUTF8:POINTER

  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo                   ;Load ancestor object
  mov [xsi].dFlags, $32($OCall(pStream::Stream.BinRead32))

  ;Discard any previous content
  invoke JsonClearRoot, xsi
  mov [xsi].RootProperty.Siblings.pLinkFwrd, NULL
  mov [xsi].RootProperty.Siblings.pLinkBack, NULL
  mov [xsi].RootProperty.dType, JSON_TYPE_ROOT

  xor edi, edi                                          ;OBJ_OK
  OCall pStream::Stream.BinRead32                       ;Size of the UTF-8 text in BYTEs
  mov ebx, eax
  .if ebx != 0
    lea eax, [ebx + 1]                                  ;Space for a ZTC
    MemAlloc eax
    .if xax != NULL
      mov pMemBlockUTF8, xax
      OCall pStream::Stream.BinRead, pMemBlockUTF8, ebx
      .if eax == ebx
        invoke JsonParseUTF8, xsi, pMemBlockUTF8, ebx
        .if eax == FALSE
          mov edi, STM_READ_ERROR
        .endif
      .else
        mov edi, STM_READ_ERROR
      .endif
      MemFree pMemBlockUTF8
    .else
      mov edi, STM_OUT_OF_MEMORY
    .endif
  .endif
  .if edi != OBJ_OK
    OCall xsi.ErrorReport, NULL, edi
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.Read
; Purpose:    Read a JSON object from stream (also known as "Parse" operation).
;             Any previous content is discarded.
; Arguments:  Arg1: -> Stream.
; Return:     TRUE if succeeded, otherwise FALSE.

;Note: the following helper procedures do not preserve xbx, xdi & xsi, since these registers
;      are used to pass the following values:
;        xbx -> ZTC at the end of the WIDE buffer (last char + 1). The ZTC acts as sentinel.
;        xsi -> current char.
;        xdi -> Json instance when called from Json.Read, otherwise used as volatile register.

JsonSkipBlanks        proto
JsonCreateProperty    proto :PJSON_PROPERTY, :PSTRING
JsonGetStringEnd      proto
JsonGetNumberEnd      proto
JsonGetArrayContent   proto :PJSON_PROPERTY, :DWORD
JsonGetObjectContent  proto :PJSON_PROPERTY, :DWORD
JsonGetValue          proto :PJSON_PROPERTY, :DWORD

JsonSkipBlanks proc
  ANNOTATION prv:xbx xsi

  mov eax, TRUE                                         ;Always return success = TRUE
  .while TRUE
    .break .if xsi == xbx
    mov cx, [xsi]
    .break .if (cx != " " && cx != 9 && cx != 10 && cx != 13)
    add xsi, sizeof(CHRW)
  .endw
  ret
JsonSkipBlanks endp

JsonGetStringEnd proc                                   ;On entry, xsi -> first char after "
  ANNOTATION prv:xbx xsi                                ;On exit,  xsi -> first char after "

  xor eax, eax
  .while xsi != xbx
    mov cx, [xsi]
    add xsi, sizeof(CHRW)
    .break .if cx < 20h                                 ;Unescaped control chars are not allowed
    .if cx == '\'
      .break .if xsi == xbx
      add xsi, sizeof(CHRW)                             ;Skip the escaped char
    .elseif cx == '"'
      inc eax                                           ;Return success = TRUE
      .break
    .endif
  .endw
  ret
JsonGetStringEnd endp

JsonGetNumberEnd proc                                   ;On entry, xsi -> first char in number
  ANNOTATION prv:xbx xsi                                ;On exit,  xsi -> first char after number

  ;Only allow numbers in the format -?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
  ;See https://www.json.org/json-en.html
  ;No explicit end checks are required since the ZTC at xbx stops all loops.

  xor eax, eax
  mov cx, [xsi]
  .if cx == "-"
    add xsi, sizeof(CHRW)
    mov cx, [xsi]
  .endif

  .if cx == "0"
    add xsi, sizeof(CHRW)
    mov cx, [xsi]
  .elseif cx >= "1" && cx <= "9"
    .repeat
      add xsi, sizeof(CHRW)
      mov cx, [xsi]
    .until cx < "0" || cx > "9"
  .else
    jmp @@Exit                                          ;Integer part missing
  .endif

  .if cx == "."
    add xsi, sizeof(CHRW)
    mov cx, [xsi]
    .if cx < "0" || cx > "9"
      jmp @@Exit                                        ;Fraction digits missing
    .endif
    .repeat
      add xsi, sizeof(CHRW)
      mov cx, [xsi]
    .until cx < "0" || cx > "9"
  .endif

  .if cx == "E" || cx == "e"
    add xsi, sizeof(CHRW)
    mov cx, [xsi]
    .if cx == "+" || cx == "-"
      add xsi, sizeof(CHRW)
      mov cx, [xsi]
    .endif
    .if cx < "0" || cx > "9"
      jmp @@Exit                                        ;Exponent digits missing
    .endif
    .repeat
      add xsi, sizeof(CHRW)
      mov cx, [xsi]
    .until cx < "0" || cx > "9"
  .endif

  inc eax                                               ;Return success = TRUE
@@Exit:
  ret
JsonGetNumberEnd endp

JsonGetArrayContent proc pParent:PJSON_PROPERTY, dFlags:DWORD
  ANNOTATION prv:xbx xdi xsi                            ;On entry, xsi -> first char after [

  invoke JsonSkipBlanks
  .if CHRW ptr [xsi] == "]"                             ;Empty array
    add xsi, sizeof(CHRW)
    mov eax, TRUE                                       ;Return success = TRUE
    ret
  .endif

  .while TRUE
    invoke JsonCreateProperty, pParent, NULL            ;Pass xbx & xsi implicitly
    .if xax == NULL
      xor eax, eax                                      ;Error
      .break
    .endif
    invoke JsonGetValue, xax, dFlags                    ;Pass xbx & xsi implicitly
    .break .if eax == FALSE

    mov ax, [xsi]                                       ;At xbx, this is the ZTC
    .if ax == ","
      add xsi, sizeof(CHRW)
      .continue                                         ;A value must follow (no trailing comma)
    .endif

    .if ax == "]"
      add xsi, sizeof(CHRW)
      mov eax, TRUE                                     ;Return success = TRUE
      .break
    .endif

    xor eax, eax                                        ;Error
    .break
  .endw
  ret
JsonGetArrayContent endp

JsonGetObjectContent proc pParent:PJSON_PROPERTY, dFlags:DWORD
  ANNOTATION prv:xbx xdi xsi                            ;On entry, xsi -> first char after {
  local pBegin:POINTER

  invoke JsonSkipBlanks
  .if CHRW ptr [xsi] == "}"                             ;Empty object
    add xsi, sizeof(CHRW)
    mov eax, TRUE                                       ;Return success = TRUE
    ret
  .endif

  .while TRUE
    invoke JsonSkipBlanks
    .if CHRW ptr [xsi] != '"'                           ;A name must follow (no trailing comma)
      xor eax, eax                                      ;Error
      .break
    .endif

    ;Get the name
    add xsi, sizeof(CHRW)
    mov pBegin, xsi
    invoke JsonGetStringEnd                             ;Pass xbx & xsi implicitly
    .break .if eax == FALSE
    mov xax, xsi
    sub xax, pBegin
    shr eax, $Log2(CHRW)
    dec eax                                             ;Go back 1 char (closing ")
    invoke JsonEscDecode, pBegin, pBegin, eax, dFlags   ;Decode in place
    .if eax == -1
      xor eax, eax                                      ;Error
      .break
    .endif
    mov xdi, $invoke(JsonNewStr, pBegin, eax)           ;xdi -> Name
    .if xdi == NULL
      xor eax, eax                                      ;Error
      .break
    .endif

    invoke JsonSkipBlanks
    .if CHRW ptr [xsi] != ":"
      invoke StrDispose, xdi
      xor eax, eax                                      ;Error
      .break
    .endif
    add xsi, sizeof(CHRW)

    invoke JsonCreateProperty, pParent, xdi             ;Takes ownership of the name
    .if xax == NULL
      xor eax, eax                                      ;Error
      .break
    .endif
    invoke JsonGetValue, xax, dFlags                    ;Pass xbx & xsi implicitly
    .break .if eax == FALSE

    mov ax, [xsi]                                       ;At xbx, this is the ZTC
    .if ax == ","
      add xsi, sizeof(CHRW)
      .continue
    .endif

    .if ax == "}"
      add xsi, sizeof(CHRW)
      mov eax, TRUE                                     ;Return success = TRUE
      .break
    .endif

    xor eax, eax                                        ;Error
    .break
  .endw
  ret
JsonGetObjectContent endp

JsonCreateProperty proc pParent:PJSON_PROPERTY, pName:PSTRING
  ANNOTATION prv:xdi

  MemAlloc sizeof(JSON_PROPERTY), MEM_INIT_ZERO         ;Create a new property
  .if xax != NULL
    mrm [xax].JSON_PROPERTY.pParent, pParent, xdx
    lea xdi, [xdx].JSON_PROPERTY.Children               ;xdi -> PLDLL_CONTROL
    lea xcx, [xax].JSON_PROPERTY.Siblings               ;xcx -> new LDLL_MEMBER to insert
    LDLL_Append xdi, xcx, xdx                           ;xdx = aux. register
    m2m [xax].JSON_PROPERTY.pName, pName, xdx
  .else
    invoke StrDispose, pName                            ;Dispose the string if it can not be managed
    xor eax, eax
  .endif
  ret
JsonCreateProperty endp

JsonGetValue proc pProperty:PJSON_PROPERTY, dFlags:DWORD
  ANNOTATION prv:xbx xdi xsi                            ;xbx -> ZTC, xsi -> current CHRW
  local pBegin:POINTER

  mov xdi, pProperty

  invoke JsonSkipBlanks
  mov ax, [xsi]                                         ;At xbx, this is the ZTC => error

  .if ax == '"'
    add xsi, sizeof(CHRW)                               ;Skip this char
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_STRING
    mov pBegin, xsi
    invoke JsonGetStringEnd                             ;Pass xbx & xsi implicitly
    test eax, eax
    jz @@Error
    mov xax, xsi
    sub xax, pBegin
    shr eax, $Log2(CHRW)
    dec eax                                             ;Go back 1 char (closing ")
    invoke JsonEscDecode, pBegin, pBegin, eax, dFlags   ;Decode in place
    cmp eax, -1
    je @@Error
    invoke JsonNewStr, pBegin, eax
    test xax, xax
    jz @@Error
    mov [xdi].JSON_PROPERTY.pValue, xax
    jmp @@Success
  .endif

  .if ax == "-" || (ax >= "0" && ax <= "9")
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_NUMBER
    mov pBegin, xsi
    invoke JsonGetNumberEnd                             ;Pass xbx & xsi implicitly
    test eax, eax
    jz @@Error
    mov xax, xsi
    sub xax, pBegin
    shr eax, $Log2(CHRW)
    invoke JsonNewStr, pBegin, eax
    test xax, xax
    jz @@Error
    mov [xdi].JSON_PROPERTY.pValue, xax
    jmp @@Success
  .endif

  .if ax == "{"
    add xsi, sizeof(CHRW)
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_OBJECT
    invoke JsonGetObjectContent, xdi, dFlags            ;Destroys xdi
    test eax, eax
    jz @@Exit
    jmp @@Success
  .endif

  .if ax == "["
    add xsi, sizeof(CHRW)
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_ARRAY
    invoke JsonGetArrayContent, xdi, dFlags             ;Destroys xdi
    test eax, eax
    jz @@Exit
    jmp @@Success
  .endif

  DoesTextMatchW? [xsi], <true>
  .if ZERO?
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_BOOLEAN
    mov [xdi].JSON_PROPERTY.pValue, $invoke(StrNew, offset JSON_TRUE)
    add xsi, 4*sizeof(CHRW)
    jmp @@Success
  .endif

  DoesTextMatchW? [xsi], <false>
  .if ZERO?
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_BOOLEAN
    mov [xdi].JSON_PROPERTY.pValue, $invoke(StrNew, offset JSON_FALSE)
    add xsi, 5*sizeof(CHRW)
    jmp @@Success
  .endif

  DoesTextMatchW? [xsi], <null>
  .if ZERO?
    mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_NULL
    mov [xdi].JSON_PROPERTY.pValue, $invoke(StrNew, offset JSON_NULL)
    add xsi, 4*sizeof(CHRW)
    jmp @@Success
  .endif

@@Error:
  mov [xdi].JSON_PROPERTY.dType, JSON_TYPE_ERROR        ;pValue is NULL here
  xor eax, eax
  jmp @@Exit

@@Success:
  invoke JsonSkipBlanks                                 ;Returns TRUE

@@Exit:
  ret
JsonGetValue endp


; --------------------------------------------------------------------------------------------------
; Procedure:  JsonParseUTF8
; Purpose:    Parse UTF-8 JSON text from a memory block into the root property of a Json object.
; Arguments:  Arg1: -> Json object. Its root property must be cleared.
;             Arg2: -> UTF-8 text. The block must have 1 BYTE of room behind the text for a ZTC.
;             Arg3: Text size in BYTEs.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

JsonParseUTF8 proc uses xbx xdi xsi pJson:POINTER, pMemBlockUTF8:POINTER, dSize:DWORD
  local pMemBlockWide:POINTER, dResult:DWORD

  mov dResult, FALSE
  mov xdi, pJson
  mov ebx, dSize
  mov xcx, pMemBlockUTF8
  mov BYTE ptr [xcx + xbx], 0                           ;Terminate the UTF-8 input
  lea ebx, [sizeof(CHRW)*ebx + sizeof(CHRW)]            ;Conservative guess + space for ZTC
  MemAlloc ebx                                          ;ebx is always >= 2
  .if xax != NULL
    mov pMemBlockWide, xax
    invoke UTF8ToWide, xax, pMemBlockUTF8, ebx          ;Adds always a ZTC
    .if eax >= sizeof(CHRW)
      mov xsi, pMemBlockWide                            ;xsi -> first CHRW in Buffer
      lea xbx, [xsi + xax - sizeof(CHRW)]               ;xbx -> last CHRW in Buffer = ZTC
      .if xsi != xbx && CHRW ptr [xsi] == 0FEFFh        ;Skip the BOM (U+FEFF after conversion)
        add xsi, sizeof(CHRW)
      .endif

      ;Read in all values contained in the memory block
      invoke JsonGetValue, addr [xdi].$Obj(Json).RootProperty, [xdi].$Obj(Json).dFlags  ;Destroys xdi
      .if eax != FALSE && xsi != xbx                    ;Trailing chars after the root value?
        xor eax, eax
      .endif
      mov dResult, eax
    .endif
    MemFree pMemBlockWide
  .endif
  mov eax, dResult
  ret
JsonParseUTF8 endp

Method Json.Read, uses xbx xdi, pStream:$ObjPtr(Stream)
  local pMemBlockUTF8:POINTER, dResult:DWORD

  SetObject xdi
  mov dResult, FALSE

  ;Discard any previous content
  invoke JsonClearRoot, xdi
  mov [xdi].RootProperty.Siblings.pLinkFwrd, NULL
  mov [xdi].RootProperty.Siblings.pLinkBack, NULL
  mov [xdi].RootProperty.dType, JSON_TYPE_ROOT

  mov xbx, $OCall(pStream::Stream.GetSize)
  .if eax != -1 && eax != 0
    inc ebx                                             ;Space for a ZTC
    MemAlloc ebx
    dec ebx
    .if xax != NULL
      mov pMemBlockUTF8, xax
      OCall pStream::Stream.BinRead, pMemBlockUTF8, ebx
      .if eax != 0
        invoke JsonParseUTF8, xdi, pMemBlockUTF8, eax   ;eax = bytes read
        mov dResult, eax
      .endif
      MemFree pMemBlockUTF8
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.Store
; Purpose:    Store the JSON document in a stream as UTF-8 text with a size prefix.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.
; Note:       The stream must support GetPos and Seek.

Method Json.Store, uses xbx xsi, pStream:$ObjPtr(Stream)
  local qSizePos:QWORD, qEndPos:QWORD

  SetObject xsi
  ACall xsi.Store, pStream                              ;Store ancestor object
  OCall pStream::Stream.BinWrite32, [xsi].dFlags
  OCall pStream::Stream.GetPos
  if TARGET_BITNESS eq 32
    mov DWORD ptr [qSizePos], eax
    mov DWORD ptr [qSizePos + sizeof(DWORD)], edx
  else
    mov qSizePos, rax
  endif
  OCall pStream::Stream.BinWrite32, 0                   ;Placeholder for the text size
  OCall xsi.Write, pStream
  OCall pStream::Stream.GetPos
  if TARGET_BITNESS eq 32
    mov DWORD ptr [qEndPos], eax
    mov DWORD ptr [qEndPos + sizeof(DWORD)], edx
  else
    mov qEndPos, rax
  endif
  mov ebx, DWORD ptr [qEndPos]
  sub ebx, DWORD ptr [qSizePos]
  sub ebx, sizeof(DWORD)                                ;ebx = text size
  OCall pStream::Stream.Seek, qSizePos, STM_BEGIN
  OCall pStream::Stream.BinWrite32, ebx
  OCall pStream::Stream.Seek, qEndPos, STM_BEGIN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.Write
; Purpose:    Write a JSON object to stream (also known as Stringify).
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.
; Note:       The dFlags member controls the output (see JSON_FLAG_USE_CRLF).

Method Json.Write,, pStream:$ObjPtr(Stream)
  local dIndentation:DWORD

  SetObject xcx
  mov dIndentation, 0
  OCall xcx::Json.WriteProperty, pStream, addr [xcx].RootProperty, addr dIndentation
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Json.WriteProperty
; Purpose:    Write a JSON_PROPERTY and all its children to stream.
; Arguments:  Arg1: -> Stream.
;             Arg2: -> JSON_PROPERTY.
;             Arg3: -> DWORD containing the current indentation.
; Return:     Nothing.
; Note:       Properties with an invalid type or value are written as null.

IndentNow macro
  mov esi, [xdi]
  test esi, esi
  .while !ZERO?
    OCall pStream::Stream.BinWrite8, " "
    dec esi
  .endw
endm

JsonWriteNewLine macro
  .ifBitSet dOptions, JSON_FLAG_USE_CRLF
    OCall pStream::Stream.BinWrite, $OfsCStrA(13, 10), ??StrLength
  .else
    OCall pStream::Stream.BinWrite8, 10
  .endif
endm

Method Json.WriteProperty, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pProperty:PJSON_PROPERTY, \
                                             pIndentation:POINTER
  local dOptions:DWORD

  SetObject xax
  m2m dOptions, [xax].dFlags, ecx

  mov xbx, pProperty
  mov xdi, pIndentation
  IndentNow

  .if [xbx].JSON_PROPERTY.pName != NULL
    invoke JsonWriteEscStr, pStream, [xbx].JSON_PROPERTY.pName, dOptions
    OCall pStream::Stream.BinWrite8, ":"
  .endif

  mov eax, [xbx].JSON_PROPERTY.dType
  .if eax == JSON_TYPE_OBJECT || eax == JSON_TYPE_ARRAY
    mov xsi, [xbx].JSON_PROPERTY.Children.pFirstMember
    .if xsi == NULL
      .if [xbx].JSON_PROPERTY.dType == JSON_TYPE_OBJECT
        OCall pStream::Stream.BinWrite, $OfsCStrA("{}"), ??StrLength
      .else
        OCall pStream::Stream.BinWrite, $OfsCStrA("[]"), ??StrLength
      .endif
    .else
      .if [xbx].JSON_PROPERTY.dType == JSON_TYPE_OBJECT
        OCall pStream::Stream.BinWrite8, "{"
      .else
        OCall pStream::Stream.BinWrite8, "["
      .endif
      JsonWriteNewLine
      ;Write all children recursively
      add DWORD ptr [xdi], INDENTATION_STEP             ;Increment indentation
      .while xsi != NULL
        lea xax, [xsi - offset JSON_PROPERTY.Siblings]  ;xax -> JSON_PROPERTY
        OCall pSelf::Json.WriteProperty, pStream, xax, xdi
        mov xsi, [xsi].LDLL_MEMBER.pLinkFwrd
        .if xsi != NULL
          OCall pStream::Stream.BinWrite8, ","
        .endif
        JsonWriteNewLine
      .endw
      sub DWORD ptr [xdi], INDENTATION_STEP             ;Decrement indentation
      IndentNow
      .if [xbx].JSON_PROPERTY.dType == JSON_TYPE_OBJECT
        OCall pStream::Stream.BinWrite8, "}"
      .else
        OCall pStream::Stream.BinWrite8, "]"
      .endif
    .endif

  .elseif eax == JSON_TYPE_STRING
    invoke JsonWriteEscStr, pStream, [xbx].JSON_PROPERTY.pValue, dOptions

  .elseif eax == JSON_TYPE_NUMBER && [xbx].JSON_PROPERTY.pValue != NULL
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      invoke WideToUTF8Size, [xbx].JSON_PROPERTY.pValue
      mov xsi, $MemAlloc(eax)
      .if xsi != NULL
        invoke WideToUTF8, xsi, [xbx].JSON_PROPERTY.pValue, -1
        dec eax                                         ;Discard ZTC
        OCall pStream::Stream.BinWrite, xsi, eax
        MemFree xsi
      .endif
    else
      invoke StrSize, [xbx].JSON_PROPERTY.pValue
      dec eax                                           ;Discard ZTC
      OCall pStream::Stream.BinWrite, [xbx].JSON_PROPERTY.pValue, eax
    endif

  .elseif eax == JSON_TYPE_BOOLEAN && [xbx].JSON_PROPERTY.pValue != NULL
    invoke StrComp, [xbx].JSON_PROPERTY.pValue, offset JSON_TRUE
    .if eax == 0
      OCall pStream::Stream.BinWrite, $OfsCStrA("true"), ??StrLength
    .else
      invoke StrComp, [xbx].JSON_PROPERTY.pValue, offset JSON_FALSE
      .if eax == 0
        OCall pStream::Stream.BinWrite, $OfsCStrA("false"), ??StrLength
      .else
        OCall pStream::Stream.BinWrite, $OfsCStrA("null"), ??StrLength
      .endif
    .endif

  .else                                                 ;JSON_TYPE_NULL and invalid properties
    OCall pStream::Stream.BinWrite, $OfsCStrA("null"), ??StrLength
  .endif
MethodEnd

endif
