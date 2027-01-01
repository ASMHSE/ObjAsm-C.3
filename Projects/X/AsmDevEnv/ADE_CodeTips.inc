; ==================================================================================================
; Title:      ADE_CodeTips.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - code tips (API arguments, structures).
; Objects:    CodeTipList   Hash table of "Key=Value" entries.
;             CodeTipFile   Scan result of one source file (definitions and includes).
;             CodeTips      Lists, project scan and the tooltip (Application.Tips).
; Notes:      - ADE_WinAPI.adelst, ADE_WinStructs.adelst and ADE_WinIfcs.adelst are read at startup from the
;               folder of ADE.exe. They cover the Windows headers (Code\Inc\Windows\...).
;             - Project scan: the .asm and .inc files of all projects of the solution are scanned,
;               together with the files they include. Windows headers are not followed.
;               Collected definitions:
;                 Name proc ... a:T, b:T       => API tip with the argument names
;                 Name proto :T, :T            => API tip (used when there is no proc)
;                 Name struct|union ... ends   => Structure tip (nested blocks as Parent.Member)
;                 Name typedef [ptr] X         => Structure alias
;                 Name equ|textequ <X>         => Synonym, only if X is a single identifier
;               Include forms: "include x.inc", "% include &MacPath&x.inc" (ObjAsm path macros),
;               "@Environ(VAR)", "%VAR%", relative names (folder of the including file) and
;               MakeObjects/LoadObjects/VirtualObjects (&ObjPath&Name.inc).
;               Includes are followed everywhere (also inside macros, e.g. SysSetup), definitions
;               inside macro bodies are ignored. if/else branches are all scanned, the first
;               definition wins.
;             - A long scan (CT_SCAN_BUSY_MS) shows the busy curtain "Scanning..."; <ESC> aborts it
;               (CtScanProgress). The files scanned so far are kept.
;             - The scan runs posted (WM_ADE_CODETIPS) after changes of the solution (load, drop,
;               remove, close), after an editor was saved and when ADE is activated. Files whose
;               time stamp didn't change are not scanned again.
;             - Lookup order: project definitions, then the lists. Synonym chains are followed.
;             - API tip: "invoke Name" or "$invoke(Name" followed by a separator shows
;                 Name(Arg1, Arg2, ...)
;               below the line. The argument at the caret is enclosed in セ. A Name without A/W
;               suffix is also found (CreateWindowEx => CreateWindowExW).
;             - Structure tip: typing a separator directly behind a structure name (case-sensitive)
;               shows its definition in MASM layout. Names that don't lead to a structure (e.g.
;               typedefs of simple types) show nothing.
;             - Interface tip: typing a separator directly behind an interface name of
;               ADE_WinIfcs.adelst (case-sensitive) shows its IID, the ancestor chain and all methods
;               with their arguments: inherited methods first (root first), then the own methods.
;               Typed "." makes it selectable: the method name filters, <UP>/<DOWN>/<PGUP>/<PGDN>
;               select, <ENTER>/<TAB> insert (CtIfcKey).
;             - Method tip: "ICall [x::]Interface.Method," shows the arguments of the method.
;             - Objects: "Object Name, ID, Parent ... ObjectEnd" (method declarations) and
;               "Method Class.Name, ..." (argument names) are scanned. OCall/ACall/DCall with
;               "Name", "reg.Name", "[reg].Name" (class of the enclosing Method) or
;               "Inst::Class.Name" open a selectable method list ("." typed or 2 characters) and
;               show the argument tip. ACall lists the methods of the parent class.
;             - All tips are owner drawn popups. Colors: "[xxx Popups]" sections of ADE.ini
;               (EditorResources.PopupColors, CtThemeLoad).
;             - <ESC>, focus loss and closing the editor hide the tip. Only MASM editors show tips.
; ==================================================================================================


if sizeof(CHR) ne 2
  .err <ADE_CodeTips.inc requires WIDE_STRING>
endif

CT_TEXT_MAX         equ   8192                          ;Characters of the tip text
CT_KEY_MAX          equ   512                           ;Characters of a (nested) key
CT_PATH_MAX         equ   1024                          ;Characters of a path
CT_LINE_MAX         equ   4096                          ;Characters of a logical source line
CT_LVL_MAX          equ   8                             ;Nesting of struct blocks that is stored
CT_NAME_MAX         equ   128                           ;Characters of a struct block name
CT_LVL_CHARS        equ   8192                          ;Member characters of a struct block
CT_FILE_MAX         equ   64*1024*1024                  ;Maximum file size
CT_INVOKE_MAX       equ   8                             ;Invokes per line that are checked
CT_ALIAS_DEPTH      equ   8                             ;Maximum alias/synonym chain
CT_INCLUDE_DEPTH    equ   32                            ;Maximum include nesting
CT_NEST_MAX         equ   16                            ;Maximum indentation of nested blocks
CT_INDENT           equ   2                             ;Indentation of members
CT_TIP_WIDTH        equ   100                           ;Maximum tip width in characters
CT_MARK_BEG         equ   00ABh                         ;� Current argument
CT_MARK_END         equ   00BBh                         ;�

CT_MODE_NONE        equ   0
CT_MODE_API         equ   1
CT_MODE_STRUCT      equ   2
CT_MODE_IFACE       equ   3                             ;Interface tip (popup, CtIfcShow)
CT_MODE_METHOD      equ   4                             ;Interface method arguments (popup, CtArgShow)

CTK_LIST            equ   0                             ;Entry of ADE_WinAPI.adelst/ADE_WinStructs.adelst
CTK_API             equ   1                             ;proc
CTK_PROTO           equ   2                             ;proto
CTK_STRUCT          equ   3                             ;struct, union, typedef
CTK_SYN             equ   4                             ;equ/textequ synonym
CTK_INCLUDE         equ   5                             ;Included file (key = full name, not hashed)
CTK_OBJECT          equ   6                             ;ObjAsm Object (value: parent)
CTK_OBJMTD          equ   7                             ;Method declaration (Object.Method, kind, types)
CTK_OBJIMP          equ   8                             ;Method implementation (Object.Method, a:T, ...)

CTENTRY struct
  pNext             POINTER   ?                         ;-> Next CTENTRY in the bucket
  pKey              PSTRING   ?                         ;-> Key (ZTC)
  pValue            PSTRING   ?                         ;-> Value (ZTC)
  dKeyLen           DWORD     ?                         ;Key length in characters
  dHash             DWORD     ?                         ;Hash of the lower case key
  dKind             DWORD     ?                         ;CTK_xxx
CTENTRY ends

CStr szCtIncPath,     "IncPath"
CStr szCtIncSub,      "Code\Inc\"
CStr szCtObjPath,     "ObjPath"
CStr szCtObjSub,      "Code\Objects\"
CStr szCtMacPath,     "MacPath"
CStr szCtMacSub,      "Code\Macros\"
CStr szCtCOMPath,     "COMPath"
CStr szCtCOMSub,      "Code\Inc\COM\"
CStr szCtRadPath,     "RadPath"
CStr szCtRadSub,      "Code\RadASM\"
CStr szCtObjMemPath,  "ObjMemPath"
CStr szCtObjMemSub,   "Code\ObjMem\"
CStr szCtResPath,     "ResPath"
CStr szCtResSub,      "Resources\"
CStr szCtHelpPath,    "HelpPath"
CStr szCtHelpSub,     "Help\"

.const
CtPathMacros        POINTER   offset szCtIncPath,     offset szCtIncSub
                    POINTER   offset szCtObjPath,     offset szCtObjSub
                    POINTER   offset szCtMacPath,     offset szCtMacSub
                    POINTER   offset szCtCOMPath,     offset szCtCOMSub
                    POINTER   offset szCtRadPath,     offset szCtRadSub
                    POINTER   offset szCtObjMemPath,  offset szCtObjMemSub
                    POINTER   offset szCtResPath,     offset szCtResSub
                    POINTER   offset szCtHelpPath,    offset szCtHelpSub
CT_PATH_MACROS      equ       8

.data?
CtToolInfo          TTTOOLINFOW <>
CtText              CHR         CT_TEXT_MAX dup (?)     ;Tip text
CtKey               CHR         CT_KEY_MAX dup (?)      ;Nested keys, suffixed API names

;Scanner state (CodeTipFile.Scan, single threaded)
CtScSrc             POINTER     ?                       ;-> Source position
CtScOut             POINTER     ?                       ;-> Next output character
CtScOutEnd          POINTER     ?                       ;Output limit
CtScEnt             POINTER     ?                       ;-> Next CTENTRY
CtScEntEnd          POINTER     ?                       ;CTENTRY limit
CtScKey             POINTER     ?                       ;-> Key of the open entry
CtScVal             POINTER     ?                       ;-> Value of the open entry
CtScOaPath          PSTRING     ?                       ;-> ObjAsm path with "\" or NULL
CtScKind            DWORD       ?                       ;Kind of the open entry
CtScOpen            DWORD       ?                       ;An entry is open
CtScFull            DWORD       ?                       ;Output or entry buffer exhausted
CtScCount           DWORD       ?                       ;Entries written
CtScDepth           DWORD       ?                       ;macro/for/repeat/while nesting
CtScLvl             DWORD       ?                       ;struct nesting (0 = outside)
CtScComment         DWORD       ?                       ;Delimiter of a "comment" block or 0
CtScParams          DWORD       ?                       ;Arguments written (CtScParamOut)
CtLvlNameLen        DWORD       CT_LVL_MAX dup (?)
CtLvlLen            DWORD       CT_LVL_MAX dup (?)
CtLvlUnion          DWORD       CT_LVL_MAX dup (?)
CtLvlAnon           DWORD       CT_LVL_MAX dup (?)
CtLvlName           CHR         CT_LVL_MAX*CT_NAME_MAX dup (?)
CtLvlMem            CHR         CT_LVL_MAX*CT_LVL_CHARS dup (?)
CtLine              CHR         CT_LINE_MAX dup (?)
CtScDir             CHR         CT_PATH_MAX dup (?)     ;Folder of the scanned file with "\"
CtWinPrefix         CHR         CT_PATH_MAX dup (?)     ;<OBJASM_PATH>\Code\Inc\Windows\ or ""
CtPathBuf           CHR         CT_PATH_MAX dup (?)
CtPathFull          CHR         CT_PATH_MAX dup (?)
CtTmp               CHR         CT_PATH_MAX dup (?)
CtObjName           CHR         CT_PATH_MAX dup (?)

.code

; ==================================================================================================
; Helper procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIsIdent
; Purpose:    Check if a character is part of an identifier.
; Arguments:  Arg1: Character.
; Return:     eax = TRUE if it is.

CtIsIdent proc dChar:DWORD
  mov eax, dChar
  .if (eax >= "a" && eax <= "z") || (eax >= "A" && eax <= "Z") || (eax >= "0" && eax <= "9") || \
      eax == "_" || eax == "@" || eax == "$" || eax == "?"
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
CtIsIdent endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIdentLen
; Purpose:    Count the identifier characters at a position.
; Arguments:  Arg1: -> Characters.
; Return:     eax = Number of characters.

CtIdentLen proc uses xbx xsi pChars:POINTER
  mov xsi, pChars
  xor ebx, ebx
  .while TRUE
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
    invoke CtIsIdent, eax
    .break .if eax == FALSE
    inc ebx
  .endw
  mov eax, ebx
  ret
CtIdentLen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtSkipBlanks
; Purpose:    Skip blanks and TABs.
; Arguments:  Arg1: -> Characters.
; Return:     xax -> First other character.

CtSkipBlanks proc pChars:POINTER
  mov xax, pChars
  .while CHR ptr [xax] == SPC || CHR ptr [xax] == TAB
    add xax, sizeof(CHR)
  .endw
  ret
CtSkipBlanks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtCompare
; Purpose:    Compare 2 character ranges.
; Arguments:  Arg1: -> Characters.
;             Arg2: -> Characters.
;             Arg3: Number of characters.
;             Arg4: TRUE = case-sensitive, FALSE = case-insensitive (ASCII).
; Return:     eax = TRUE if equal.

CtCompare proc uses xbx xdi xsi pChars1:POINTER, pChars2:POINTER, dCount:DWORD, dCaseSens:DWORD
  mov xsi, pChars1
  mov xdi, pChars2
  mov ecx, dCount
  .while ecx != 0
    movzx eax, CHR ptr [xsi]
    movzx ebx, CHR ptr [xdi]
    .if eax != ebx
      .if dCaseSens != FALSE
        jmp @@NotEqual
      .endif
      .if eax >= "A" && eax <= "Z"
        or eax, 20h
      .endif
      .if ebx >= "A" && ebx <= "Z"
        or ebx, 20h
      .endif
      cmp eax, ebx
      jne @@NotEqual
    .endif
    add xsi, sizeof(CHR)
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  mov eax, TRUE
  ret
@@NotEqual:
  xor eax, eax
  ret
CtCompare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtKw
; Purpose:    Check if a token is a keyword (case-insensitive).
; Arguments:  Arg1: -> Token.
;             Arg2: Token length.
;             Arg3: -> Keyword (ZTC).
; Return:     eax = TRUE if it is.

CtKw proc pTok:POINTER, dLen:DWORD, pKeyword:PSTRING
  invoke StrLength, pKeyword
  .if eax == 0 || eax != dLen
    xor eax, eax
    ret
  .endif
  invoke CtCompare, pTok, pKeyword, dLen, FALSE
  ret
CtKw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtStructKw
; Purpose:    Check if a token is "struct", "struc" or "union".
; Arguments:  Arg1: -> Token.
;             Arg2: Token length.
; Return:     eax = 0 none, 1 struct, 2 union.

CtStructKw proc pTok:POINTER, dLen:DWORD
  invoke CtKw, pTok, dLen, $OfsCStr("struct")
  .if eax == FALSE
    invoke CtKw, pTok, dLen, $OfsCStr("struc")
  .endif
  .if eax != FALSE
    mov eax, 1
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("union")
  .if eax != FALSE
    mov eax, 2
  .endif
  ret
CtStructKw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtHash
; Purpose:    FNV-1a hash of a character range (ASCII lower case).
; Arguments:  Arg1: -> Characters.
;             Arg2: Number of characters.
; Return:     eax = Hash.

CtHash proc uses xbx pChars:POINTER, dCount:DWORD
  mov xcx, pChars
  mov edx, dCount
  mov eax, 811C9DC5h
  .while edx != 0
    movzx ebx, CHR ptr [xcx]
    .if ebx >= "A" && ebx <= "Z"
      or ebx, 20h
    .endif
    xor eax, ebx
    imul eax, eax, 01000193h
    add xcx, sizeof(CHR)
    dec edx
  .endw
  ret
CtHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtReadFileWide
; Purpose:    Read a text file into a WIDE buffer. UTF-16 LE (BOM), UTF-8 (with or without BOM)
;             and ANSI are detected.
; Arguments:  Arg1: -> Full file name.
;             Arg2: -> DWORD, receives the number of characters.
; Return:     xax -> ZTC buffer (MemFree) or NULL.

CtReadFileWide proc uses xbx xdi xsi pFileName:PSTRING, pChars:POINTER
  local hFile:HANDLE, dSize:DWORD, dRead:DWORD, dOk:DWORD, pData:POINTER, dCodePage:DWORD
  local dFlags:DWORD, dChars:DWORD, pResult:POINTER

  mov pResult, NULL
  invoke CreateFile, pFileName, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE, NULL, \
                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
  .if xax == INVALID_HANDLE_VALUE
    xor eax, eax
    ret
  .endif
  mov hFile, xax
  invoke GetFileSize, hFile, NULL
  .if eax > CT_FILE_MAX                                 ;Includes INVALID_FILE_SIZE
    invoke CloseHandle, hFile
    xor eax, eax
    ret
  .endif
  mov dSize, eax
  add eax, 4
  MemAlloc eax
  .if xax == NULL
    invoke CloseHandle, hFile
    xor eax, eax
    ret
  .endif
  mov pData, xax
  mov dRead, 0
  invoke ReadFile, hFile, pData, dSize, addr dRead, NULL
  mov dOk, eax
  invoke CloseHandle, hFile
  mov eax, dRead
  .if dOk == FALSE || eax != dSize
    MemFree pData
    xor eax, eax
    ret
  .endif

  mov xsi, pData
  mov ebx, dSize
  .if ebx >= 2 && BYTE ptr [xsi] == 0FFh && BYTE ptr [xsi + 1] == 0FEh
    ;UTF-16 LE
    sub ebx, 2
    shr ebx, 1
    mov dChars, ebx
    lea eax, [ebx + 1]
    add eax, eax
    MemAlloc eax
    .if xax != NULL
      mov pResult, xax
      mov xdi, xax
      add xsi, 2
      mov ecx, dChars
      add ecx, ecx
      cld
      rep movsb
      mov CHR ptr [xdi], 0
    .endif
  .else
    mov dCodePage, CP_UTF8
    mov dFlags, MB_ERR_INVALID_CHARS
    .if ebx >= 3 && BYTE ptr [xsi] == 0EFh && BYTE ptr [xsi + 1] == 0BBh && BYTE ptr [xsi + 2] == 0BFh
      add xsi, 3                                        ;UTF-8 BOM
      sub ebx, 3
      mov dFlags, 0
    .endif
    mov dChars, 0
    .if ebx != 0
      invoke MultiByteToWideChar, dCodePage, dFlags, xsi, ebx, NULL, 0
      .if eax == 0                                      ;Not UTF-8 => ANSI
        mov dCodePage, CP_ACP
        mov dFlags, 0
        invoke MultiByteToWideChar, dCodePage, dFlags, xsi, ebx, NULL, 0
      .endif
      mov dChars, eax
    .endif
    mov eax, dChars
    inc eax
    add eax, eax
    MemAlloc eax
    .if xax != NULL
      mov pResult, xax
      .if dChars != 0
        invoke MultiByteToWideChar, dCodePage, dFlags, xsi, ebx, pResult, dChars
        mov dChars, eax
      .endif
      mov edx, dChars
      mov xcx, pResult
      mov CHR ptr [xcx + sizeof(CHR)*xdx], 0
    .endif
  .endif
  MemFree pData
  mov xcx, pChars
  m2m DWORD ptr [xcx], dChars, eax
  mov xax, pResult
  ret
CtReadFileWide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtShrink
; Purpose:    Shrink a memory block in place (the address doesn't change).
; Arguments:  Arg1: -> Memory block.
;             Arg2: New size in bytes.
; Return:     Nothing.

CtShrink proc pMem:POINTER, dSize:DWORD
  .if pMem != NULL && dSize != 0
    invoke HeapReAlloc, hProcessHeap, HEAP_REALLOC_IN_PLACE_ONLY, pMem, dSize
  .endif
  ret
CtShrink endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtListPath
; Purpose:    Build the full name of a file located next to ADE.exe.
; Arguments:  Arg1: -> Buffer (CT_PATH_MAX characters).
;             Arg2: -> File name.
; Return:     eax = TRUE if succeeded.

CtListPath proc pBuffer:POINTER, pFileName:PSTRING
  invoke GetModuleFileName, NULL, pBuffer, CT_PATH_MAX - 64
  .if eax == 0 || eax >= CT_PATH_MAX - 64
    xor eax, eax
    ret
  .endif
  invoke PathRemoveFileSpec, pBuffer
  invoke PathAppend, pBuffer, pFileName
  ret
CtListPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIsAsmFile
; Purpose:    Check if a file name has the extension .asm or .inc.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if it has.

CtIsAsmFile proc uses xbx pFileName:PSTRING
  invoke PathFindExtension, pFileName
  mov xbx, xax
  invoke lstrcmpi, xbx, $OfsCStr(".asm")
  .if eax != 0
    invoke lstrcmpi, xbx, $OfsCStr(".inc")
  .endif
  .if eax == 0
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
CtIsAsmFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtAliasTarget
; Purpose:    Get the target name of an alias value ("alias: [ptr] Name").
; Arguments:  Arg1: -> Value.
;             Arg2: -> DWORD, receives the name length.
; Return:     xax -> Name.

CtAliasTarget proc uses xsi pValue:POINTER, pLen:POINTER
  mov xsi, pValue
  add xsi, 6*sizeof(CHR)                                ;"alias:"
  .while TRUE
    invoke CtSkipBlanks, xsi
    mov xsi, xax
    invoke CtCompare, xsi, $OfsCStr("ptr "), 4, FALSE
    .break .if eax == FALSE
    add xsi, 4*sizeof(CHR)
  .endw
  xor ecx, ecx
  .while CHR ptr [xsi + sizeof(CHR)*xcx] != 0 && CHR ptr [xsi + sizeof(CHR)*xcx] != SPC && \
         CHR ptr [xsi + sizeof(CHR)*xcx] != TAB
    inc ecx
  .endw
  mov xdx, pLen
  mov [xdx], ecx
  mov xax, xsi
  ret
CtAliasTarget endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtTipMove
; Purpose:    Move a tracking tooltip.
; Arguments:  Arg1: Tooltip HWND.
;             Arg2: Screen x.
;             Arg3: Screen y.
; Return:     Nothing.

CtTipMove proc hTip:HWND, sdPosX:SDWORD, sdPosY:SDWORD
  movzx eax, WORD ptr sdPosX
  mov ecx, sdPosY
  shl ecx, 16
  or eax, ecx
  invoke SendMessage, hTip, TTM_TRACKPOSITION, 0, xax
  ret
CtTipMove endp

; ==================================================================================================
; Popup tips: interface (ADE_WinIfcs.adelst), API and method arguments
; ==================================================================================================
; Layout of ADE_WinIfcs.adelst:
;   Name=interface: IID, Ancestor, Method1, Method2, ...   (own methods in vtable order)
;   Name.Method=method: arg:type, arg:type, ...            (without "This")
; The popup is owner drawn with the colors of the ASM editor (CtThemeLoad):
;   - Interface tip: header (badge, name, IID, ancestor chain), the methods of the ancestors (root
;     first), the own methods and a footer. Opened by a "." behind the name it is selectable:
;     the typed prefix filters, <UP>/<DOWN>/<PGUP>/<PGDN> select, <ENTER>/<TAB> insert the method
;     with ", " (if it has arguments) and open its argument tip, <ESC> closes (CtIfcKey). If the tip is higher than 2/3 of the
;     monitor work area, rows are hidden.
;   - Argument tip of "invoke Name," (Windows API, proc, proto) and "ICall [x::]Interface.Method,":
;     the current argument is highlighted; more than CT_ARG_VERT arguments are listed one per line.

CT_IFC_CHAIN_MAX    equ   16                            ;Ancestor chain depth
CT_IFC_ROWS_MAX     equ   1024                          ;Methods of an interface incl. inherited
CT_ARG_VERT         equ   6                             ;More arguments => one argument per line
CT_IFC_PAGE         equ   10                            ;<PGUP>/<PGDN> rows
CT_IFC_PAD_LEFT     equ   10                            ;Left border to the badge
CT_IFC_PAD_TOP      equ   4                             ;Top border to the text, text to the footer
CT_IFC_PAD_BADGE    equ   8                             ;Badge to the text
CT_IFC_PAD_RIGHT    equ   14                            ;Text to the right border
CT_IFC_ROW_EXTRA    equ   6                             ;Line height = font height + CT_IFC_ROW_EXTRA
CT_IFC_FOOT_EXTRA   equ   8                             ;Footer height = font height + CT_IFC_FOOT_EXTRA

CTP_IFACE           equ   1                             ;CtPopMode: interface tip
CTP_ARGS            equ   2                             ;CtPopMode: argument tip
CTP_TEXT            equ   3                             ;CtPopMode: structure tip (CtText)

CTA_API             equ   0                             ;Argument tip: ADE_WinAPI.adelst
CTA_PROC            equ   1                             ;Argument tip: project proc
CTA_PROTO           equ   2                             ;Argument tip: project proto
CTA_METHOD          equ   3                             ;Argument tip: interface method
CTA_OBJMTD          equ   4                             ;Argument tip: object method

CTL_IFACE           equ   0                             ;CtListKind: interface methods
CTL_OBJECT          equ   1                             ;CtListKind: object methods
CT_OBJ_SCAN_LINES   equ   20000                         ;Lines searched upwards for "Method"

CTIFCROW struct
  pOwner            POINTER   ?                         ;-> Interface CTENTRY declaring the method
  pName             POINTER   ?                         ;-> Method name
  dNameLen          DWORD     ?
  dLevel            DWORD     ?                         ;Chain level (0 = own method)
  dShown            DWORD     ?                         ;Passes the prefix filter
  pDecl             POINTER   ?                         ;Objects: -> Method declaration CTENTRY
  dKindChar         DWORD     ?                         ;Objects: kind letter (s, v, d, r, a, i, e)
  dRedef            DWORD     ?                         ;Objects (ACall): redefined by the context
CTIFCROW ends

CStr szCtIfcClass, "ADE_CtPopupTip"

.const
CtIfcArrow          CHR       20h, 2192h, 20h           ;" -> "
CtIfcDot            CHR       20h, 00B7h, 20h           ;" � "

.data?
CtIfcList           POINTER   ?                         ;-> CodeTips.IfcList
CtIfcWnd            HWND      ?                         ;Popup window
CtIfcAtom           DWORD     ?                         ;Its window class
CtPopMode           DWORD     ?                         ;CTP_xxx

;Colors (CtThemeLoad, "[xxx Popups]" of ADE.ini)
CtClr               POPUP_COLORS <>

;Interface tip
CtIfcChain          POINTER   CT_IFC_CHAIN_MAX dup (?)  ;[0] = interface ... [n-1] = root
CtIfcCount          DWORD     ?                         ;Entries in CtIfcChain
CtIfcRows           CTIFCROW  CT_IFC_ROWS_MAX dup (<>)  ;Methods in vtable order (index = slot)
CtIfcRowCount       DWORD     ?
CtIfcShownCount     DWORD     ?                         ;Rows passing the filter
CtIfcOwn            DWORD     ?                         ;Own methods
CtIfcNameW          DWORD     ?                         ;Longest method name
CtIfcSlotW          DWORD     ?                         ;Digits of the highest slot
CtIfcFirst          DWORD     ?                         ;First drawn shown row
CtIfcRowsMax        DWORD     ?                         ;Drawn shown rows
CtIfcSelMode        DWORD     ?                         ;Selectable (opened by ".")
CtIfcSel            DWORD     ?                         ;Selected row or -1
CtIfcFilterLen      DWORD     ?                         ;Prefix length of the last filter
CtIfcDotLine        DWORD     ?                         ;Line of the "."
CtIfcDotPos         DWORD     ?                         ;Char index behind the "."
CtIfcPrefix         POINTER   ?                         ;-> Typed prefix
CtIfcPrefixLen      DWORD     ?
CtListKind          DWORD     ?                         ;CTL_xxx
CtObjACall          DWORD     ?                         ;Object list of an ACall (parent class)
CtObjCtxEntry       POINTER   ?                         ;Class of the context method

;Argument tip
CtArgKind           DWORD     ?                         ;CTA_xxx
CtArgName           POINTER   ?                         ;-> Name
CtArgNameLen        DWORD     ?
CtArgOwner          POINTER   ?                         ;-> Interface CTENTRY (CTA_METHOD) or NULL
CtArgList           POINTER   ?                         ;-> Arguments "a:T, b:T" (ZTC)
CtArgCount          DWORD     ?                         ;Number of arguments
CtArgIndex          DWORD     ?                         ;Current argument (1 based), 0 = none
CtArgSlot           DWORD     ?                         ;vtable slot (CTA_METHOD)
CtArgFile           POINTER   ?                         ;-> Source file name (CTA_PROC/PROTO) or NULL
CtArgKindChar       DWORD     ?                         ;Method kind letter (CTA_OBJMTD)

;Metrics and drawing state
CtIfcFont           HFONT     ?                         ;Editor font
CtIfcCharW          DWORD     ?
CtIfcCharH          DWORD     ?
CtIfcLineH          DWORD     ?
CtIfcFootH          DWORD     ?
CtIfcX              DWORD     ?                         ;Walk: x of the next character
CtIfcMaxX           DWORD     ?                         ;Walk: rightmost x
CtIfcW              DWORD     ?                         ;Walk: window width
CtIfcH              DWORD     ?                         ;Walk: window height

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcNext
; Purpose:    Get the next field of a comma separated list (blanks trimmed).
; Arguments:  Arg1: -> Position (behind "interface:"/"method:" or a previous field) or NULL.
;             Arg2: -> Variable that receives the field pointer.
;             Arg3: -> Variable that receives the field length (0 = empty field).
; Return:     xax -> Position behind the field or NULL if there is no more field.

CtIfcNext proc uses xsi pPos:POINTER, ppField:POINTER, pdLen:POINTER
  mov xsi, pPos
  .if xsi == NULL
    xor eax, eax
    ret
  .endif
  .while CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB
    add xsi, sizeof(CHR)
  .endw
  .if CHR ptr [xsi] == 0
    xor eax, eax
    ret
  .endif
  mov xax, ppField
  mov [xax], xsi
  mov xdx, xsi
  .while CHR ptr [xdx] != 0 && CHR ptr [xdx] != ","
    add xdx, sizeof(CHR)
  .endw
  mov xcx, xdx
  .while xcx > xsi
    movzx eax, CHR ptr [xcx - sizeof(CHR)]
    .break .if eax != SPC && eax != TAB
    sub xcx, sizeof(CHR)
  .endw
  sub xcx, xsi
  shr ecx, 1                                            ;sizeof(CHR) = 2
  mov xax, pdLen
  mov DWORD ptr [xax], ecx
  .if CHR ptr [xdx] == ","
    add xdx, sizeof(CHR)
  .endif
  mov xax, xdx
  ret
CtIfcNext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcFind
; Purpose:    Find an interface in ADE_WinIfcs.adelst (case-sensitive).
; Arguments:  Arg1: -> Name characters.
;             Arg2: Number of characters.
; Return:     xax -> CTENTRY ("interface: ...") or NULL.

CtIfcFind proc uses xbx pChars:POINTER, dChars:DWORD
  mov xbx, CtIfcList
  .if xbx == NULL || dChars == 0
    xor eax, eax
    ret
  .endif
  OCall xbx::CodeTipList.Find, pChars, dChars, TRUE, CTK_LIST
  .if xax != NULL
    mov xbx, xax
    invoke CtCompare, [xbx].CTENTRY.pValue, $OfsCStr("interface:"), 10, TRUE
    .if eax != FALSE
      mov xax, xbx
    .else
      xor eax, eax
    .endif
  .endif
  ret
CtIfcFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcMethod
; Purpose:    Get the arguments of a method ("Interface.Method=method: ...").
; Arguments:  Arg1: -> Interface CTENTRY.
;             Arg2: -> Method name characters.
;             Arg3: Number of characters.
; Return:     xax -> Arguments (behind "method:") or NULL.

CtIfcMethod proc uses xbx xdi xsi pEntry:POINTER, pName:POINTER, dNameLen:DWORD
  local dKeyLen:DWORD

  mov xbx, pEntry
  mov eax, [xbx].CTENTRY.dKeyLen
  add eax, dNameLen
  inc eax
  .if eax >= CT_KEY_MAX || CtIfcList == NULL
    xor eax, eax
    ret
  .endif
  mov dKeyLen, eax
  lea xdi, CtKey
  mov xsi, [xbx].CTENTRY.pKey
  mov ecx, [xbx].CTENTRY.dKeyLen
  rep movsw
  mov CHR ptr [xdi], "."
  add xdi, sizeof(CHR)
  mov xsi, pName
  mov ecx, dNameLen
  rep movsw
  mov CHR ptr [xdi], 0
  mov xbx, CtIfcList
  OCall xbx::CodeTipList.Find, addr CtKey, dKeyLen, TRUE, CTK_LIST
  .if xax != NULL
    mov xbx, [xax].CTENTRY.pValue
    invoke CtCompare, xbx, $OfsCStr("method:"), 7, TRUE
    .if eax != FALSE
      lea xax, [xbx + 7*sizeof(CHR)]
    .else
      xor eax, eax
    .endif
  .endif
  ret
CtIfcMethod endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtThemeLoad
; Purpose:    Take the popup colors ("[xxx Popups]" of ADE.ini) and the font of an editor class.
; Arguments:  Arg1: -> EditorResources.
; Return:     Nothing.

CtThemeLoad proc uses xbx xdi xsi pRes:POINTER
  mov xbx, pRes
  lea xsi, [xbx].$Obj(EditorResources).PopupColors
  lea xdi, CtClr
  mov ecx, sizeof(POPUP_COLORS)/sizeof(DWORD)
  rep movsd
  m2m CtIfcFont,  [xbx].$Obj(EditorResources).EditorTextRegular.hFont, xax
  m2m CtIfcCharW, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x, eax
  m2m CtIfcCharH, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.y, eax
  mov eax, CtIfcCharH
  add eax, CT_IFC_ROW_EXTRA
  mov CtIfcLineH, eax
  mov eax, CtIfcCharH
  add eax, CT_IFC_FOOT_EXTRA
  mov CtIfcFootH, eax
  ret
CtThemeLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcChainBuild
; Purpose:    Collect the ancestor chain of an interface and its methods in vtable order.
; Arguments:  Arg1: -> Interface CTENTRY.
; Return:     Nothing.

CtIfcChainBuild proc uses xbx xdi xsi pEntry:POINTER
  local pPos:POINTER, pField:POINTER, dLen:DWORD, pAnc:POINTER, dAncLen:DWORD, dLevel:DWORD

  ;Chain
  mov CtListKind, CTL_IFACE
  mov CtIfcCount, 0
  mov xbx, pEntry
  .while xbx != NULL && CtIfcCount < CT_IFC_CHAIN_MAX
    mov ecx, CtIfcCount
    lea xax, CtIfcChain
    mov [xax + sizeof(POINTER)*xcx], xbx
    inc CtIfcCount
    mov xax, [xbx].CTENTRY.pValue
    add xax, 10*sizeof(CHR)                             ;Behind "interface:"
    mov xcx, xax
    invoke CtIfcNext, xcx, addr pField, addr dLen       ;IID
    .break .if xax == NULL
    mov pPos, xax
    invoke CtIfcNext, pPos, addr pField, addr dLen      ;Ancestor
    .break .if xax == NULL || dLen == 0
    invoke CtIfcFind, pField, dLen
    mov xbx, xax
  .endw

  ;Methods: root first
  mov CtIfcRowCount, 0
  mov CtIfcOwn, 0
  mov CtIfcNameW, 0
  lea xdi, CtIfcRows
  m2m dLevel, CtIfcCount, eax
  .while dLevel != 0
    dec dLevel
    mov ecx, dLevel
    lea xax, CtIfcChain
    mov xbx, [xax + sizeof(POINTER)*xcx]
    mov xax, [xbx].CTENTRY.pValue
    add xax, 10*sizeof(CHR)
    mov xcx, xax
    invoke CtIfcNext, xcx, addr pField, addr dLen       ;IID
    mov pPos, xax
    invoke CtIfcNext, pPos, addr pField, addr dLen      ;Ancestor
    mov pPos, xax
    .while CtIfcRowCount < CT_IFC_ROWS_MAX
      invoke CtIfcNext, pPos, addr pField, addr dLen
      .break .if xax == NULL
      mov pPos, xax
      .continue .if dLen == 0
      mov [xdi].CTIFCROW.pOwner, xbx
      m2m [xdi].CTIFCROW.pName, pField, xax
      m2m [xdi].CTIFCROW.dNameLen, dLen, eax
      m2m [xdi].CTIFCROW.dLevel, dLevel, eax
      mov [xdi].CTIFCROW.dShown, TRUE
      add xdi, sizeof(CTIFCROW)
      inc CtIfcRowCount
      .if dLevel == 0
        inc CtIfcOwn
      .endif
      mov eax, dLen
      .if eax > CtIfcNameW
        mov CtIfcNameW, eax
      .endif
    .endw
  .endw
  m2m CtIfcShownCount, CtIfcRowCount, eax

  ;Digits of the highest slot
  mov CtIfcSlotW, 1
  mov eax, CtIfcRowCount
  .if eax != 0
    dec eax
  .endif
  .while eax >= 10
    imul eax, eax, 0CCCDh                               ;/10 for values < 65536
    shr eax, 19
    inc CtIfcSlotW
  .endw
  ret
CtIfcChainBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcFilter
; Purpose:    Show the rows starting with a prefix (case-insensitive) and update the selection:
;             an exactly typed name, else the first own method, else the first row. A kept prefix
;             keeps the selection.
; Arguments:  Arg1: -> Prefix characters.
;             Arg2: Prefix length.
; Return:     Nothing.

CtIfcFilter proc uses xbx xdi pPrefix:POINTER, dLen:DWORD
  local dFirst:DWORD, dFirstOwn:DWORD, dExact:DWORD, dSelShown:DWORD

  mov CtIfcShownCount, 0
  mov dFirst, -1
  mov dFirstOwn, -1
  mov dExact, -1
  mov dSelShown, FALSE
  lea xbx, CtIfcRows
  xor edi, edi
  .while edi < CtIfcRowCount
    mov [xbx].CTIFCROW.dShown, FALSE
    mov eax, [xbx].CTIFCROW.dNameLen
    .if eax >= dLen
      mov eax, TRUE
      .if dLen != 0
        invoke CtCompare, [xbx].CTIFCROW.pName, pPrefix, dLen, FALSE
      .endif
      .if eax != FALSE
        mov [xbx].CTIFCROW.dShown, TRUE
        inc CtIfcShownCount
        .if dFirst == -1
          mov dFirst, edi
        .endif
        .if [xbx].CTIFCROW.dLevel == 0 && dFirstOwn == -1
          mov dFirstOwn, edi
        .endif
        mov eax, [xbx].CTIFCROW.dNameLen
        .if eax == dLen && dExact == -1
          mov dExact, edi
        .endif
        .if edi == CtIfcSel
          mov dSelShown, TRUE
        .endif
      .endif
    .endif
    add xbx, sizeof(CTIFCROW)
    inc edi
  .endw

  mov eax, dLen
  .if dSelShown != FALSE && eax == CtIfcFilterLen
    ret                                                 ;Keep the selection
  .endif
  mov CtIfcFilterLen, eax
  .if dExact != -1 && dLen != 0
    m2m CtIfcSel, dExact, eax
  .elseif dFirstOwn != -1
    m2m CtIfcSel, dFirstOwn, eax
  .else
    m2m CtIfcSel, dFirst, eax
  .endif
  ret
CtIfcFilter endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcShownIndex
; Purpose:    Position of a row among the shown rows.
; Arguments:  Arg1: Row index.
; Return:     eax = Shown index.

CtIfcShownIndex proc uses xbx dRow:DWORD
  lea xbx, CtIfcRows
  xor ecx, ecx
  xor eax, eax
  .while ecx < dRow && ecx < CtIfcRowCount
    .if [xbx].CTIFCROW.dShown != FALSE
      inc eax
    .endif
    add xbx, sizeof(CTIFCROW)
    inc ecx
  .endw
  ret
CtIfcShownIndex endp

; --------------------------------------------------------------------------------------------------
; ObjAsm objects (tips): OCall/ACall/DCall method list and argument tip
;   OCall|ACall|DCall Name / reg.Name / [reg].Name   class of the enclosing "Method Class.X"
;   OCall|ACall|DCall Inst::Class.Name               the named class
;   ACall lists the methods of the parent class.

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjFind
; Purpose:    Find an object declaration (case-sensitive first).
; Arguments:  Arg1: -> Name characters.
;             Arg2: Number of characters.
; Return:     xax -> CTENTRY (CTK_OBJECT) or NULL.

CtObjFind proc uses xbx pChars:POINTER, dChars:DWORD
  .if dChars == 0
    xor eax, eax
    ret
  .endif
  lea xbx, $ObjTmpl(Application).Tips
  OCall [xbx].$Obj(CodeTips).ProjList::CodeTipList.Find, pChars, dChars, TRUE, CTK_OBJECT
  .if xax == NULL
    OCall [xbx].$Obj(CodeTips).ProjList::CodeTipList.Find, pChars, dChars, FALSE, CTK_OBJECT
  .endif
  ret
CtObjFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjFile
; Purpose:    Get the scanned file that holds an entry.
; Arguments:  Arg1: -> CTENTRY.
; Return:     xax -> CodeTipFile or NULL.

CtObjFile proc uses xbx xdi pEntry:POINTER
  local dIdx:DWORD

  lea xbx, $ObjTmpl(Application).Tips
  mov dIdx, 0
  .while TRUE
    mov eax, dIdx
    .break .if eax >= [xbx].$Obj(CodeTips).Files.dCount
    OCall [xbx].$Obj(CodeTips).Files::Collection.ItemAt, dIdx
    .if xax != NULL
      mov xdi, xax
      mov xcx, [xdi].$Obj(CodeTipFile).pEntries
      mov edx, [xdi].$Obj(CodeTipFile).dCount
      imul edx, edx, sizeof(CTENTRY)
      add xdx, xcx
      mov xax, pEntry
      .if xax >= xcx && xax < xdx
        mov xax, xdi
        ret
      .endif
    .endif
    inc dIdx
  .endw
  xor eax, eax
  ret
CtObjFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjFileName
; Purpose:    Get the file name (without path) of the scanned file that holds an entry.
; Arguments:  Arg1: -> CTENTRY or NULL.
; Return:     xax -> File name or NULL.

CtObjFileName proc pEntry:POINTER
  .if pEntry != NULL
    invoke CtObjFile, pEntry
    .if xax != NULL
      invoke PathFindFileName, [xax].$Obj(CodeTipFile).pFileName
      ret
    .endif
  .endif
  xor eax, eax
  ret
CtObjFileName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjParent
; Purpose:    Get the parent of an object.
; Arguments:  Arg1: -> CTENTRY (CTK_OBJECT).
; Return:     xax -> Parent CTENTRY or NULL.

CtObjParent proc uses xbx pEntry:POINTER
  mov xbx, pEntry
  invoke StrLength, [xbx].CTENTRY.pValue
  .if eax == 0
    ret
  .endif
  invoke CtObjFind, [xbx].CTENTRY.pValue, eax
  ret
CtObjParent endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjImpl
; Purpose:    Find the implementation entry "Class.Method" (argument names and types).
; Arguments:  Arg1: -> Class CTENTRY.
;             Arg2: -> Method name.
;             Arg3: Name length.
; Return:     xax -> CTENTRY (CTK_OBJIMP) or NULL.

CtObjImpl proc uses xbx xdi xsi pClass:POINTER, pName:POINTER, dNameLen:DWORD
  local dKeyLen:DWORD, cKey[2*CT_NAME_MAX + 2]:CHR

  mov xbx, pClass
  mov eax, [xbx].CTENTRY.dKeyLen
  add eax, dNameLen
  inc eax
  .if eax >= 2*CT_NAME_MAX
    xor eax, eax
    ret
  .endif
  mov dKeyLen, eax
  lea xdi, cKey
  mov xsi, [xbx].CTENTRY.pKey
  mov ecx, [xbx].CTENTRY.dKeyLen
  rep movsw
  mov CHR ptr [xdi], "."
  add xdi, sizeof(CHR)
  mov xsi, pName
  mov ecx, dNameLen
  rep movsw
  lea xbx, $ObjTmpl(Application).Tips
  OCall [xbx].$Obj(CodeTips).ProjList::CodeTipList.Find, addr cKey, dKeyLen, TRUE, CTK_OBJIMP
  ret
CtObjImpl endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjKindColor
; Purpose:    Badge color of a method kind.
; Arguments:  Arg1: Kind letter.
; Return:     eax = Color.

CtObjKindColor proc dKind:DWORD
  mov eax, dKind
  .if eax == "s"
    mov eax, CtClr.dBadgeOwn
  .elseif eax == "v" || eax == "i"
    mov eax, CtClr.dBadgeIfc
  .elseif eax == "d"
    mov eax, CtClr.dBadgeProc
  .elseif eax == "r"
    mov eax, CtClr.dBadgeApi
  .elseif eax == "e"
    mov eax, CtClr.dBadgeStruct
  .else
    mov eax, CtClr.dBadgeInh
  .endif
  ret
CtObjKindColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjKindWord
; Purpose:    Text of a method kind.
; Arguments:  Arg1: Kind letter.
; Return:     xax -> ZTC string.

CtObjKindWord proc dKind:DWORD
  mov eax, dKind
  .if eax == "s"
    mov xax, $OfsCStr("static method")
  .elseif eax == "v"
    mov xax, $OfsCStr("virtual method")
  .elseif eax == "d"
    mov xax, $OfsCStr("dynamic method")
  .elseif eax == "r"
    mov xax, $OfsCStr("redefined method")
  .elseif eax == "a"
    mov xax, $OfsCStr("abstract method")
  .elseif eax == "i"
    mov xax, $OfsCStr("interface method")
  .elseif eax == "e"
    mov xax, $OfsCStr("event")
  .else
    mov xax, $OfsCStr("method")
  .endif
  invoke AppTrStr, xax                                  ;ADE language
  ret
CtObjKindWord endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjDecls
; Purpose:    Get the method declarations of an object: they follow its CTENTRY in the file.
; Arguments:  Arg1: -> Object CTENTRY.
; Return:     xax -> First declaration (may be the end), xdx -> End of the file entries.

CtObjDecls proc uses xbx pEntry:POINTER
  invoke CtObjFile, pEntry
  .if xax == NULL
    xor eax, eax
    xor edx, edx
    ret
  .endif
  mov xcx, [xax].$Obj(CodeTipFile).pEntries
  mov edx, [xax].$Obj(CodeTipFile).dCount
  imul edx, edx, sizeof(CTENTRY)
  add xdx, xcx
  mov xax, pEntry
  add xax, sizeof(CTENTRY)
  ret
CtObjDecls endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjChainBuild
; Purpose:    Collect the ancestor chain of an object and its methods: own methods first, then the
;             methods of the ancestors that are not redefined. ACall (CtObjACall): the methods
;             redefined by the context class (CtObjCtxEntry) are marked.
; Arguments:  Arg1: -> Object CTENTRY (start class).
; Return:     Nothing.

CtObjChainBuild proc uses xbx xdi xsi pEntry:POINTER
  local dLevel:DWORD, pEnd:POINTER, pDecl:POINTER, pName:POINTER, dNameLen:DWORD, pCls:POINTER
  local pCmp:POINTER, dRowIdx:DWORD

  mov CtListKind, CTL_OBJECT
  mov CtIfcCount, 0
  mov xbx, pEntry
  .while xbx != NULL && CtIfcCount < CT_IFC_CHAIN_MAX
    mov ecx, CtIfcCount
    lea xax, CtIfcChain
    mov [xax + sizeof(POINTER)*xcx], xbx
    inc CtIfcCount
    invoke CtObjParent, xbx
    .break .if xax == xbx
    mov xbx, xax
  .endw

  mov CtIfcRowCount, 0
  mov CtIfcOwn, 0
  mov CtIfcNameW, 0
  mov CtIfcSlotW, 0
  lea xdi, CtIfcRows
  mov dLevel, 0
  .while TRUE
    mov eax, dLevel
    .break .if eax >= CtIfcCount
    lea xcx, CtIfcChain
    mov xax, [xcx + sizeof(POINTER)*xax]
    mov pCls, xax
    invoke CtObjDecls, pCls
    mov pEnd, xdx
    mov pDecl, xax
    .while TRUE
      mov xsi, pDecl
      .break .if xsi == NULL || xsi >= pEnd || CtIfcRowCount >= CT_IFC_ROWS_MAX
      .break .if [xsi].CTENTRY.dKind != CTK_OBJMTD
      ;Name behind "Class."
      mov xcx, pCls
      mov eax, [xcx].CTENTRY.dKeyLen
      inc eax
      mov ecx, [xsi].CTENTRY.dKeyLen
      sub ecx, eax
      .if SDWORD ptr ecx > 0
        mov dNameLen, ecx
        mov xcx, [xsi].CTENTRY.pKey
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov pName, xcx
        ;Ancestor methods that are already listed (redefined) are skipped
        mov ebx, FALSE
        .if dLevel != 0
          lea xax, CtIfcRows
          mov pCmp, xax
          mov dRowIdx, 0
          .while TRUE
            mov eax, dRowIdx
            .break .if eax >= CtIfcRowCount
            mov xdx, pCmp
            mov eax, [xdx].CTIFCROW.dNameLen
            .if eax == dNameLen
              invoke CtCompare, [xdx].CTIFCROW.pName, pName, dNameLen, TRUE
              .if eax != FALSE
                mov ebx, TRUE
                .break
              .endif
            .endif
            add pCmp, sizeof(CTIFCROW)
            inc dRowIdx
          .endw
        .endif
        .if ebx == FALSE
          m2m [xdi].CTIFCROW.pOwner, pCls, xax
          mov [xdi].CTIFCROW.pDecl, xsi
          m2m [xdi].CTIFCROW.pName, pName, xax
          m2m [xdi].CTIFCROW.dNameLen, dNameLen, eax
          m2m [xdi].CTIFCROW.dLevel, dLevel, eax
          mov [xdi].CTIFCROW.dShown, TRUE
          mov [xdi].CTIFCROW.dRedef, FALSE
          mov xax, [xsi].CTENTRY.pValue
          movzx eax, CHR ptr [xax]
          mov [xdi].CTIFCROW.dKindChar, eax
          add xdi, sizeof(CTIFCROW)
          inc CtIfcRowCount
          .if dLevel == 0
            inc CtIfcOwn
          .endif
          mov eax, dNameLen
          .if eax > CtIfcNameW
            mov CtIfcNameW, eax
          .endif
        .endif
      .endif
      add pDecl, sizeof(CTENTRY)
    .endw
    inc dLevel
  .endw
  m2m CtIfcShownCount, CtIfcRowCount, eax

  ;ACall: mark the methods that the context class redefines
  .if CtObjACall != FALSE && CtObjCtxEntry != NULL
    invoke CtObjDecls, CtObjCtxEntry
    mov pEnd, xdx
    mov pDecl, xax
    .while TRUE
      mov xsi, pDecl
      .break .if xsi == NULL || xsi >= pEnd
      .break .if [xsi].CTENTRY.dKind != CTK_OBJMTD
      mov xax, [xsi].CTENTRY.pValue
      .if CHR ptr [xax] == "r"
        mov xcx, CtObjCtxEntry
        mov eax, [xcx].CTENTRY.dKeyLen
        inc eax
        mov ecx, [xsi].CTENTRY.dKeyLen
        sub ecx, eax
        mov dNameLen, ecx
        mov xcx, [xsi].CTENTRY.pKey
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov pName, xcx
        lea xdi, CtIfcRows
        xor ebx, ebx
        .while ebx < CtIfcRowCount
          mov eax, [xdi].CTIFCROW.dNameLen
          .if eax == dNameLen
            invoke CtCompare, [xdi].CTIFCROW.pName, pName, dNameLen, TRUE
            .if eax != FALSE
              mov [xdi].CTIFCROW.dRedef, TRUE
            .endif
          .endif
          add xdi, sizeof(CTIFCROW)
          inc ebx
        .endw
      .endif
      add pDecl, sizeof(CTENTRY)
    .endw
  .endif
  ret
CtObjChainBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtRowArgs
; Purpose:    Get the arguments of a list row: interface method (ADE_WinIfcs.adelst) or object method
;             (implementation "name:type", else the declared types).
; Arguments:  Arg1: -> CTIFCROW.
; Return:     xax -> Arguments (ZTC) or NULL.

CtRowArgs proc uses xbx pRow:POINTER
  local pField:POINTER, dLen:DWORD

  mov xbx, pRow
  .if CtListKind != CTL_OBJECT
    invoke CtIfcMethod, [xbx].CTIFCROW.pOwner, [xbx].CTIFCROW.pName, [xbx].CTIFCROW.dNameLen
    ret
  .endif
  invoke CtObjImpl, [xbx].CTIFCROW.pOwner, [xbx].CTIFCROW.pName, [xbx].CTIFCROW.dNameLen
  .if xax != NULL
    mov xax, [xax].CTENTRY.pValue
    ret
  .endif
  mov xax, [xbx].CTIFCROW.pDecl
  .if xax != NULL
    mov xcx, xax
    invoke CtIfcNext, [xcx].CTENTRY.pValue, addr pField, addr dLen  ;Skip the kind letter
  .endif
  ret
CtRowArgs endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjContext
; Purpose:    Get the class of the enclosing "Method Class.Name" line.
; Arguments:  Arg1: -> EditorView.
; Return:     xax -> Object CTENTRY or NULL.

CtObjContext proc uses xbx xdi xsi pView:POINTER
  local dLine:DWORD, dCount:DWORD, dLength:DWORD, dCaretLine:DWORD

  mov xdi, pView
  mov xbx, [xdi].$Obj(EditorView).pEditor
  m2m dLine, [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
  mov dCaretLine, eax
  mov dCount, CT_OBJ_SCAN_LINES
  .while TRUE
    mov eax, dLine
    .break .if eax >= [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
    mov xsi, [xax].$Obj(EditorLine).pBuffer
    m2m dLength, [xax].$Obj(EditorLine).dLength, ecx
    .if xsi != NULL
      ;First word of the line
      xor ecx, ecx
      .while ecx < dLength && (CHR ptr [xsi + sizeof(CHR)*xcx] == SPC || CHR ptr [xsi + sizeof(CHR)*xcx] == TAB)
        inc ecx
      .endw
      lea xsi, [xsi + sizeof(CHR)*xcx]
      sub dLength, ecx
      mov eax, dLength
      .if eax >= 9
        invoke CtCompare, xsi, $OfsCStr("MethodEnd"), 9, FALSE
        .if eax != FALSE
          mov eax, dLine
          .if eax != dCaretLine
            .break                                      ;Outside a method
          .endif
        .endif
      .endif
      mov eax, dLength
      .if eax > 7
        invoke CtCompare, xsi, $OfsCStr("Method"), 6, FALSE
        .if eax != FALSE && (CHR ptr [xsi + 6*sizeof(CHR)] == SPC || CHR ptr [xsi + 6*sizeof(CHR)] == TAB)
          add xsi, 6*sizeof(CHR)
          sub dLength, 6
          .while dLength != 0 && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
            add xsi, sizeof(CHR)
            dec dLength
          .endw
          xor ebx, ebx
          .while ebx < dLength
            movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
            invoke CtIsIdent, eax
            .break .if eax == FALSE
            inc ebx
          .endw
          invoke CtObjFind, xsi, ebx
          ret
        .endif
      .endif
    .endif
    .break .if dLine == 0
    dec dLine
    dec dCount
    .break .if ZERO?
  .endw
  xor eax, eax
  ret
CtObjContext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcOut
; Purpose:    Draw characters at CtIfcX (hDC = 0: measure only) and advance CtIfcX.
; Arguments:  Arg1: DC or 0.
;             Arg2: y position.
;             Arg3: -> Characters.
;             Arg4: Number of characters.
;             Arg5: Color.
; Return:     Nothing.

CtIfcOut proc hDC:HDC, dPosY:DWORD, pChars:POINTER, dCount:DWORD, dColor:DWORD
  .if hDC != 0 && dCount != 0
    invoke SetTextColor, hDC, dColor
    invoke TextOut, hDC, CtIfcX, dPosY, pChars, dCount
  .endif
  mov eax, dCount
  mul CtIfcCharW
  add eax, CtIfcX
  mov CtIfcX, eax
  .if eax > CtIfcMaxX
    mov CtIfcMaxX, eax
  .endif
  ret
CtIfcOut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcOutZ
; Purpose:    CtIfcOut of a ZTC string.
; Arguments:  Arg1: DC or 0.
;             Arg2: y position.
;             Arg3: -> ZTC string.
;             Arg4: Color.
; Return:     Nothing.

CtIfcOutZ proc hDC:HDC, dPosY:DWORD, pStr:POINTER, dColor:DWORD
  local dCount:DWORD

  invoke StrLength, pStr
  mov dCount, eax
  invoke CtIfcOut, hDC, dPosY, pStr, dCount, dColor
  ret
CtIfcOutZ endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcOutNum
; Purpose:    CtIfcOut of a decimal number.
; Arguments:  Arg1: DC or 0.
;             Arg2: y position.
;             Arg3: Number.
;             Arg4: Color.
; Return:     Nothing.

CtIfcOutNum proc hDC:HDC, dPosY:DWORD, dValue:DWORD, dColor:DWORD
  local cNum[16]:CHR

  invoke dword2dec, addr cNum, dValue
  invoke CtIfcOutZ, hDC, dPosY, addr cNum, dColor
  ret
CtIfcOutNum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcBadge
; Purpose:    Draw a badge (square of the font height with a letter).
; Arguments:  Arg1: DC or 0 (nothing is drawn).
;             Arg2: x position.
;             Arg3: y position (text line).
;             Arg4: Letter.
;             Arg5: Color.
; Return:     Nothing.

CtIfcBadge proc hDC:HDC, dPosX:DWORD, dPosY:DWORD, dChar:DWORD, dColor:DWORD
  local Rect:RECT, hBrush:HBRUSH, hPrvBrush:HBRUSH, hPrvPen:HPEN, dRight:DWORD, dBottom:DWORD
  local cBadge[2]:CHR

  .if hDC == 0
    ret
  .endif
  m2m Rect.left, dPosX, eax
  add eax, CtIfcCharH
  mov Rect.right, eax
  inc eax                                               ;NULL_PEN: right/bottom are excluded
  mov dRight, eax
  m2m Rect.top, dPosY, eax
  add eax, CtIfcCharH
  mov Rect.bottom, eax
  inc eax
  mov dBottom, eax
  invoke CreateSolidBrush, dColor
  mov hBrush, xax
  invoke SelectObject, hDC, hBrush
  mov hPrvBrush, xax
  invoke GetStockObject, NULL_PEN
  invoke SelectObject, hDC, xax
  mov hPrvPen, xax
  invoke RoundRect, hDC, Rect.left, Rect.top, dRight, dBottom, 4, 4
  invoke SelectObject, hDC, hPrvPen
  invoke SelectObject, hDC, hPrvBrush
  invoke DeleteObject, hBrush
  mov eax, dChar
  mov cBadge[0], ax
  mov cBadge[sizeof(CHR)], 0
  invoke SetTextColor, hDC, CtClr.dBadgeText
  invoke DrawText, hDC, addr cBadge, 1, addr Rect, DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
  ret
CtIfcBadge endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcFill
; Purpose:    Fill a horizontal band from x = 1 to a right end.
; Arguments:  Arg1: DC or 0 (nothing is drawn).
;             Arg2: Left x.
;             Arg3: Top y.
;             Arg4: Height.
;             Arg5: Right end (exclusive).
;             Arg6: Color.
; Return:     Nothing.

CtIfcFill proc hDC:HDC, dLeft:DWORD, dTop:DWORD, dHeight:DWORD, dRight:DWORD, dColor:DWORD
  local Rect:RECT, hBrush:HBRUSH

  .if hDC != 0
    m2m Rect.left, dLeft, eax
    m2m Rect.right, dRight, eax
    m2m Rect.top, dTop, eax
    add eax, dHeight
    mov Rect.bottom, eax
    invoke CreateSolidBrush, dColor
    mov hBrush, xax
    invoke FillRect, hDC, addr Rect, hBrush
    invoke DeleteObject, hBrush
  .endif
  ret
CtIfcFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtArgSplit
; Purpose:    Split an argument "name:type" at the first ":".
; Arguments:  Arg1: -> Argument characters.
;             Arg2: Number of characters.
; Return:     eax = Length of the name part (the rest is ":type").

CtArgSplit proc pArg:POINTER, dArgLen:DWORD
  xor eax, eax
  mov xdx, pArg
  .while eax < dArgLen
    .break .if CHR ptr [xdx + sizeof(CHR)*xax] == ":"
    inc eax
  .endw
  ret
CtArgSplit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcArgsOut
; Purpose:    Draw an argument list "a:T, b:T" on one line. A marked argument gets the selection
;             colors.
; Arguments:  Arg1: DC or 0.
;             Arg2: y position (text line).
;             Arg3: -> Arguments (ZTC).
;             Arg4: Argument to mark (1 based), 0 = none.
;             Arg5: Color of the names.
;             Arg6: Color of the types.
;             Arg7: Color of the separators.
; Return:     Nothing.

CtIfcArgsOut proc hDC:HDC, dPosY:DWORD, pArgs:POINTER, dMark:DWORD, dNameColor:DWORD, \
                  dTypeColor:DWORD, dSepColor:DWORD
  local pPos:POINTER, pArg:POINTER, dArgLen:DWORD, dIdx:DWORD, dName:DWORD, pType:POINTER
  local dTypeLen:DWORD, dNC:DWORD, dTC:DWORD, dLeft:DWORD, dRight:DWORD, dTop:DWORD

  m2m pPos, pArgs, xax
  mov dIdx, 0
  .while TRUE
    invoke CtIfcNext, pPos, addr pArg, addr dArgLen
    .break .if xax == NULL
    mov pPos, xax
    .continue .if dArgLen == 0
    inc dIdx
    .if dIdx > 1
      invoke CtIfcOutZ, hDC, dPosY, $OfsCStr(", "), dSepColor
    .endif
    invoke CtArgSplit, pArg, dArgLen
    mov dName, eax
    mov xcx, pArg
    lea xcx, [xcx + sizeof(CHR)*xax]
    mov pType, xcx
    mov ecx, dArgLen
    sub ecx, eax
    mov dTypeLen, ecx
    m2m dNC, dNameColor, eax
    m2m dTC, dTypeColor, eax
    mov eax, dIdx
    .if eax == dMark
      m2m dLeft, CtIfcX, eax
      mov eax, dArgLen
      mul CtIfcCharW
      add eax, dLeft
      mov dRight, eax
      mov eax, dPosY
      sub eax, CT_IFC_ROW_EXTRA/2
      mov dTop, eax
      invoke CtIfcFill, hDC, dLeft, dTop, CtIfcLineH, dRight, CtClr.dSelBack
      m2m dNC, CtClr.dSelText, eax
      m2m dTC, CtClr.dSelText, eax
    .endif
    invoke CtIfcOut, hDC, dPosY, pArg, dName, dNC
    invoke CtIfcOut, hDC, dPosY, pType, dTypeLen, dTC
  .endw
  ret
CtIfcArgsOut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcWalk
; Purpose:    Draw (hDC != 0) or measure (hDC = 0) the interface tip.
; Arguments:  Arg1: DC or 0.
;             Arg2: Client width (drawing only).
; Return:     Nothing. CtIfcW/CtIfcH = window size.

CtIfcWalk proc uses xbx xdi xsi hDC:HDC, dWidth:DWORD
  local dPosY:DWORD, dTextY:DWORD, dX0:DWORD, dXT:DWORD, dRight:DWORD, dLevel:DWORD
  local pField:POINTER, dFieldLen:DWORD, dRow:DWORD, dVis:DWORD, dLast:DWORD, dPrevLevel:DWORD
  local dCount:DWORD, dColor:DWORD, dNameColor:DWORD, dTypeColor:DWORD, dDimColor:DWORD
  local dMatchColor:DWORD, pKey:POINTER, dKeyLen:DWORD, pName:POINTER, dNameLen:DWORD
  local dBadgeChar:DWORD, cIid[64]:CHR

  mov CtIfcMaxX, 0
  mov dPosY, 1 + CT_IFC_PAD_TOP
  mov eax, 1 + CT_IFC_PAD_LEFT
  mov dX0, eax
  add eax, CtIfcCharH
  add eax, CT_IFC_PAD_BADGE
  mov dXT, eax
  mov eax, dWidth
  dec eax
  mov dRight, eax
  mov xbx, CtIfcChain                                   ;xbx -> Interface CTENTRY

  ;Header: badge, name, "interface"
  mov eax, dPosY
  add eax, CT_IFC_ROW_EXTRA/2
  mov dTextY, eax
  .if CtListKind == CTL_OBJECT
    invoke CtIfcBadge, hDC, dX0, dTextY, "o", CtClr.dBadgeStruct
    m2m CtIfcX, dXT, eax
    invoke CtIfcOut, hDC, dTextY, [xbx].CTENTRY.pKey, [xbx].CTENTRY.dKeyLen, CtClr.dText
    .if CtObjACall != FALSE
      invoke AppTrStr, $OfsCStr("  ancestor")
      invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dDim
    .else
      invoke AppTrStr, $OfsCStr("  object")
      invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dDim
    .endif
    invoke CtObjFileName, xbx
    .if xax != NULL
      mov pField, xax
      invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dDim
      invoke CtIfcOutZ, hDC, dTextY, pField, CtClr.dDim
    .endif
  .else
    invoke CtIfcBadge, hDC, dX0, dTextY, "I", CtClr.dBadgeIfc
    m2m CtIfcX, dXT, eax
    invoke CtIfcOut, hDC, dTextY, [xbx].CTENTRY.pKey, [xbx].CTENTRY.dKeyLen, CtClr.dText
    invoke AppTrStr, $OfsCStr("  interface")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dDim
  .endif
  mov eax, CtIfcLineH
  add dPosY, eax

  ;IID (upper case, in braces)
  xor eax, eax
  .if CtListKind != CTL_OBJECT
    mov xax, [xbx].CTENTRY.pValue
    add xax, 10*sizeof(CHR)
    mov xcx, xax
    invoke CtIfcNext, xcx, addr pField, addr dFieldLen
  .endif
  .if xax != NULL && dFieldLen != 0 && dFieldLen < 60
    lea xdi, cIid
    mov CHR ptr [xdi], "{"
    add xdi, sizeof(CHR)
    mov xsi, pField
    mov ecx, dFieldLen
    .while ecx != 0
      movzx eax, CHR ptr [xsi]
      .if eax >= "a" && eax <= "z"
        sub eax, 20h
      .endif
      mov CHR ptr [xdi], ax
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
      dec ecx
    .endw
    mov CHR ptr [xdi], "}"
    mov CHR ptr [xdi + sizeof(CHR)], 0
    mov eax, dPosY
    add eax, CT_IFC_ROW_EXTRA/2
    mov dTextY, eax
    m2m CtIfcX, dXT, eax
    invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("IID "), CtClr.dDim
    invoke CtIfcOutZ, hDC, dTextY, addr cIid, CtClr.dAccent
    mov eax, CtIfcLineH
    add dPosY, eax
  .endif

  ;Ancestor chain, root first
  .if CtIfcCount > 1
    mov eax, dPosY
    add eax, CT_IFC_ROW_EXTRA/2
    mov dTextY, eax
    m2m CtIfcX, dXT, eax
    m2m dLevel, CtIfcCount, eax
    .while dLevel != 0
      dec dLevel
      mov ecx, dLevel
      lea xax, CtIfcChain
      mov xax, [xax + sizeof(POINTER)*xcx]
      m2m pKey, [xax].CTENTRY.pKey, xcx
      m2m dKeyLen, [xax].CTENTRY.dKeyLen, ecx
      m2m dColor, CtClr.dType, eax
      .if dLevel == 0
        m2m dColor, CtClr.dText, eax
      .endif
      invoke CtIfcOut, hDC, dTextY, pKey, dKeyLen, dColor
      .if dLevel != 0
        invoke CtIfcOut, hDC, dTextY, offset CtIfcArrow, 3, CtClr.dDim
      .endif
    .endw
    mov eax, CtIfcLineH
    add dPosY, eax
  .endif

  ;Method rows (shown rows CtIfcFirst ... CtIfcFirst + CtIfcRowsMax - 1)
  mov eax, CtIfcFirst
  add eax, CtIfcRowsMax
  mov dLast, eax
  mov dVis, 0
  mov dPrevLevel, -1
  mov dRow, 0
  lea xsi, CtIfcRows
  .while TRUE
    mov eax, dRow
    .break .if eax >= CtIfcRowCount
    .if [xsi].CTIFCROW.dShown != FALSE
      mov eax, dVis
      .if eax >= CtIfcFirst && eax < dLast
        m2m pName, [xsi].CTIFCROW.pName, xax
        m2m dNameLen, [xsi].CTIFCROW.dNameLen, eax

        ;Section line when the level changes
        mov eax, [xsi].CTIFCROW.dLevel
        .if eax != dPrevLevel
          mov dPrevLevel, eax
          invoke CtIfcFill, hDC, 1, dPosY, CtIfcLineH, dRight, CtClr.dSecBack
          mov eax, dPosY
          add eax, CT_IFC_ROW_EXTRA/2
          mov dTextY, eax
          m2m CtIfcX, dX0, eax
          mov xax, [xsi].CTIFCROW.pOwner
          m2m pKey, [xax].CTENTRY.pKey, xcx
          m2m dKeyLen, [xax].CTENTRY.dKeyLen, ecx
          .if [xsi].CTIFCROW.dLevel == 0
            invoke CtIfcOut, hDC, dTextY, pKey, dKeyLen, CtClr.dSecText
            invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dSecText
            .if CtListKind == CTL_OBJECT && CtObjACall != FALSE
              invoke AppTrStr, $OfsCStr("methods")
              invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dSecText
            .else
              invoke AppTrStr, $OfsCStr("own methods")
              invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dSecText
            .endif
          .else
            invoke AppTrStr, $OfsCStr("inherited from ")
            invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dSecText
            invoke CtIfcOut, hDC, dTextY, pKey, dKeyLen, CtClr.dSecText
          .endif
          mov eax, CtIfcLineH
          add dPosY, eax
        .endif

        ;Row colors (selection)
        m2m dNameColor, CtClr.dText, eax
        m2m dTypeColor, CtClr.dType, eax
        m2m dDimColor, CtClr.dDim, eax
        m2m dMatchColor, CtClr.dMatch, eax
        m2m dColor, CtClr.dBadgeInh, eax
        .if [xsi].CTIFCROW.dLevel == 0
          m2m dColor, CtClr.dBadgeOwn, eax
        .endif
        mov eax, dRow
        .if CtIfcSelMode != FALSE && eax == CtIfcSel
          invoke CtIfcFill, hDC, 1, dPosY, CtIfcLineH, dRight, CtClr.dSelBack
          m2m dNameColor, CtClr.dSelText, eax
          m2m dTypeColor, CtClr.dSelText, eax
          m2m dDimColor, CtClr.dSelText, eax
        .endif

        ;Badge, slot (right aligned), name (typed prefix highlighted), arguments
        mov eax, dPosY
        add eax, CT_IFC_ROW_EXTRA/2
        mov dTextY, eax
        mov dBadgeChar, "m"
        .if CtListKind == CTL_OBJECT
          m2m dBadgeChar, [xsi].CTIFCROW.dKindChar, eax
          invoke CtObjKindColor, dBadgeChar
          mov dColor, eax
        .endif
        invoke CtIfcBadge, hDC, dX0, dTextY, dBadgeChar, dColor
        m2m CtIfcX, dXT, eax
        .if CtListKind != CTL_OBJECT                    ;vtable slot
          mov eax, 1
          mov ecx, dRow
          .while ecx >= 10
            imul ecx, ecx, 0CCCDh
            shr ecx, 19
            inc eax
          .endw
          mov ecx, CtIfcSlotW
          sub ecx, eax
          .if SDWORD ptr ecx > 0
            mov dCount, ecx
            invoke CtIfcOut, 0, 0, NULL, dCount, 0
          .endif
          invoke CtIfcOutNum, hDC, dTextY, dRow, dDimColor
          invoke CtIfcOut, 0, 0, NULL, 2, 0
        .endif
        mov eax, CtIfcPrefixLen
        .if eax > dNameLen
          mov eax, dNameLen
        .endif
        mov dCount, eax
        invoke CtIfcOut, hDC, dTextY, pName, dCount, dMatchColor
        mov eax, dCount
        mov xcx, pName
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov pField, xcx
        mov eax, dNameLen
        sub eax, dCount
        mov dCount, eax
        invoke CtIfcOut, hDC, dTextY, pField, dCount, dNameColor
        mov eax, CtIfcNameW
        sub eax, dNameLen
        inc eax
        mov dCount, eax
        invoke CtIfcOut, 0, 0, NULL, dCount, 0
        invoke CtRowArgs, xsi
        .if xax != NULL
          mov pField, xax
          invoke CtIfcArgsOut, hDC, dTextY, pField, 0, dNameColor, dTypeColor, dDimColor
        .endif
        .if CtListKind == CTL_OBJECT && [xsi].CTIFCROW.dRedef != FALSE
          invoke AppTrStr, $OfsCStr("  redefined")
          invoke CtIfcOutZ, hDC, dTextY, xax, dDimColor
        .endif
        mov eax, CtIfcLineH
        add dPosY, eax
      .endif
      inc dVis
    .endif
    add xsi, sizeof(CTIFCROW)
    inc dRow
  .endw

  ;Footer: "Name � interface � n methods � m own" or "� k of n methods" (+ "� h hidden")
  add dPosY, CT_IFC_PAD_TOP
  mov eax, dPosY
  add eax, 1 + CT_IFC_FOOT_EXTRA/2
  mov dTextY, eax
  m2m CtIfcX, dX0, eax
  invoke CtIfcOut, hDC, dTextY, [xbx].CTENTRY.pKey, [xbx].CTENTRY.dKeyLen, CtClr.dFootText
  invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
  .if CtListKind == CTL_OBJECT
    invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("object"), CtClr.dFootText
  .else
    invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("interface"), CtClr.dFootText
  .endif
  invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
  mov eax, CtIfcShownCount
  .if eax != CtIfcRowCount
    invoke CtIfcOutNum, hDC, dTextY, CtIfcShownCount, CtClr.dFootText
    invoke AppTrStr, $OfsCStr(" of ")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .endif
  invoke CtIfcOutNum, hDC, dTextY, CtIfcRowCount, CtClr.dFootText
  .if CtIfcRowCount == 1
    invoke AppTrStr, $OfsCStr(" method")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .else
    invoke AppTrStr, $OfsCStr(" methods")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .endif
  mov eax, CtIfcShownCount
  .if eax == CtIfcRowCount
    invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
    invoke CtIfcOutNum, hDC, dTextY, CtIfcOwn, CtClr.dFootText
    invoke AppTrStr, $OfsCStr(" own")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .endif
  mov eax, CtIfcShownCount
  sub eax, CtIfcRowsMax
  .if SDWORD ptr eax > 0
    mov dCount, eax
    invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
    invoke CtIfcOutNum, hDC, dTextY, dCount, CtClr.dFootText
    invoke AppTrStr, $OfsCStr(" hidden")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .endif

  ;Size: text + right padding + frame, rows + separator + footer + frame
  mov eax, CtIfcMaxX
  add eax, CT_IFC_PAD_RIGHT + 1
  mov CtIfcW, eax
  mov eax, dPosY
  add eax, CtIfcFootH
  add eax, 2
  mov CtIfcH, eax
  ret
CtIfcWalk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtArgWalk
; Purpose:    Draw (hDC != 0) or measure (hDC = 0) the argument tip.
; Arguments:  Arg1: DC or 0.
;             Arg2: Client width (drawing only).
; Return:     Nothing. CtIfcW/CtIfcH = window size.

CtArgWalk proc uses xbx xsi hDC:HDC, dWidth:DWORD
  local dPosY:DWORD, dTextY:DWORD, dX0:DWORD, dXT:DWORD, dRight:DWORD, dIdx:DWORD
  local pPos:POINTER, pArg:POINTER, dArgLen:DWORD, dName:DWORD, pType:POINTER, dTypeLen:DWORD
  local dNC:DWORD, dTC:DWORD, dDC:DWORD, dColor:DWORD, dChar:DWORD

  mov CtIfcMaxX, 0
  mov dPosY, 1 + CT_IFC_PAD_TOP
  mov eax, 1 + CT_IFC_PAD_LEFT
  mov dX0, eax
  add eax, CtIfcCharH
  add eax, CT_IFC_PAD_BADGE
  mov dXT, eax
  mov eax, dWidth
  dec eax
  mov dRight, eax

  ;Name line: badge, [Interface.]Name(
  mov eax, dPosY
  add eax, CT_IFC_ROW_EXTRA/2
  mov dTextY, eax
  .if CtArgKind == CTA_METHOD
    mov dChar, "m"
    m2m dColor, CtClr.dBadgeOwn, eax
  .elseif CtArgKind == CTA_OBJMTD
    m2m dChar, CtArgKindChar, eax
    invoke CtObjKindColor, dChar
    mov dColor, eax
  .elseif CtArgKind == CTA_API
    mov dChar, "f"
    m2m dColor, CtClr.dBadgeApi, eax
  .else
    mov dChar, "p"
    m2m dColor, CtClr.dBadgeProc, eax
  .endif
  invoke CtIfcBadge, hDC, dX0, dTextY, dChar, dColor
  m2m CtIfcX, dXT, eax
  mov xbx, CtArgOwner
  .if xbx != NULL
    invoke CtIfcOut, hDC, dTextY, [xbx].CTENTRY.pKey, [xbx].CTENTRY.dKeyLen, CtClr.dDim
    invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("."), CtClr.dDim
  .endif
  invoke CtIfcOut, hDC, dTextY, CtArgName, CtArgNameLen, CtClr.dText
  invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("("), CtClr.dText

  .if CtArgCount <= CT_ARG_VERT
    ;All arguments on the name line
    invoke CtIfcArgsOut, hDC, dTextY, CtArgList, CtArgIndex, CtClr.dText, CtClr.dType, CtClr.dDim
    invoke CtIfcOutZ, hDC, dTextY, $OfsCStr(")"), CtClr.dText
    mov eax, CtIfcLineH
    add dPosY, eax
  .else
    ;One argument per line: number, name, type
    mov eax, CtIfcLineH
    add dPosY, eax
    m2m pPos, CtArgList, xax
    mov dIdx, 0
    .while TRUE
      invoke CtIfcNext, pPos, addr pArg, addr dArgLen
      .break .if xax == NULL
      mov pPos, xax
      .continue .if dArgLen == 0
      inc dIdx
      mov eax, dPosY
      add eax, CT_IFC_ROW_EXTRA/2
      mov dTextY, eax
      m2m dNC, CtClr.dText, eax
      m2m dTC, CtClr.dType, eax
      m2m dDC, CtClr.dDim, eax
      mov eax, dIdx
      .if eax == CtArgIndex
        invoke CtIfcFill, hDC, 1, dPosY, CtIfcLineH, dRight, CtClr.dSelBack
        m2m dNC, CtClr.dSelText, eax
        m2m dTC, CtClr.dSelText, eax
        m2m dDC, CtClr.dSelText, eax
      .endif
      m2m CtIfcX, dXT, eax
      .if dIdx < 10
        invoke CtIfcOut, 0, 0, NULL, 1, 0
      .endif
      invoke CtIfcOutNum, hDC, dTextY, dIdx, dDC
      invoke CtIfcOut, 0, 0, NULL, 1, 0
      invoke CtArgSplit, pArg, dArgLen
      mov dName, eax
      mov xcx, pArg
      lea xcx, [xcx + sizeof(CHR)*xax]
      mov pType, xcx
      mov ecx, dArgLen
      sub ecx, eax
      mov dTypeLen, ecx
      invoke CtIfcOut, hDC, dTextY, pArg, dName, dNC
      invoke CtIfcOut, hDC, dTextY, pType, dTypeLen, dTC
      mov eax, dIdx
      .if eax == CtArgCount
        invoke CtIfcOutZ, hDC, dTextY, $OfsCStr(" )"), CtClr.dText
      .endif
      mov eax, CtIfcLineH
      add dPosY, eax
    .endw
  .endif

  ;Footer: origin and "argument n of m"
  add dPosY, CT_IFC_PAD_TOP
  mov eax, dPosY
  add eax, 1 + CT_IFC_FOOT_EXTRA/2
  mov dTextY, eax
  m2m CtIfcX, dX0, eax
  .if CtArgKind == CTA_METHOD
    mov xbx, CtArgOwner
    invoke CtIfcOut, hDC, dTextY, [xbx].CTENTRY.pKey, [xbx].CTENTRY.dKeyLen, CtClr.dFootText
    invoke AppTrStr, $OfsCStr(" method")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
    invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
    invoke AppTrStr, $OfsCStr("slot ")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
    invoke CtIfcOutNum, hDC, dTextY, CtArgSlot, CtClr.dFootText
  .elseif CtArgKind == CTA_OBJMTD
    invoke CtObjKindWord, CtArgKindChar
    mov pPos, xax
    invoke CtIfcOutZ, hDC, dTextY, pPos, CtClr.dFootText
    .if CtArgFile != NULL
      invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
      invoke CtIfcOutZ, hDC, dTextY, CtArgFile, CtClr.dFootText
    .endif
  .elseif CtArgKind == CTA_API
    invoke AppTrStr, $OfsCStr("Windows API")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .else
    .if CtArgKind == CTA_PROC
      invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("proc"), CtClr.dFootText
    .else
      invoke CtIfcOutZ, hDC, dTextY, $OfsCStr("proto"), CtClr.dFootText
    .endif
    .if CtArgFile != NULL
      invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
      invoke CtIfcOutZ, hDC, dTextY, CtArgFile, CtClr.dFootText
    .endif
  .endif
  .if CtArgCount == 0
    invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
    invoke AppTrStr, $OfsCStr("no arguments")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
  .elseif CtArgIndex != 0
    invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
    invoke AppTrStr, $OfsCStr("argument ")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
    invoke CtIfcOutNum, hDC, dTextY, CtArgIndex, CtClr.dFootText
    invoke AppTrStr, $OfsCStr(" of ")
    invoke CtIfcOutZ, hDC, dTextY, xax, CtClr.dFootText
    invoke CtIfcOutNum, hDC, dTextY, CtArgCount, CtClr.dFootText
  .endif

  mov eax, CtIfcMaxX
  add eax, CT_IFC_PAD_RIGHT + 1
  mov CtIfcW, eax
  mov eax, dPosY
  add eax, CtIfcFootH
  add eax, 2
  mov CtIfcH, eax
  ret
CtArgWalk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtTextIsKw
; Purpose:    Check if a word of a structure tip is a keyword (struct, union, ends, typedef, ptr,
;             dup, ?).
; Arguments:  Arg1: -> Word characters.
;             Arg2: Number of characters.
; Return:     eax = TRUE if it is.

CtTextIsKw proc uses xbx pWord:POINTER, dLen:DWORD
  mov xbx, pWord
  xor eax, eax
  .if dLen == 1
    .if CHR ptr [xbx] == "?"
      mov eax, TRUE
    .endif
  .elseif dLen == 3
    invoke CtCompare, xbx, $OfsCStr("ptr"), 3, FALSE
    .if eax == FALSE
      invoke CtCompare, xbx, $OfsCStr("dup"), 3, FALSE
    .endif
  .elseif dLen == 4
    invoke CtCompare, xbx, $OfsCStr("ends"), 4, FALSE
  .elseif dLen == 5
    invoke CtCompare, xbx, $OfsCStr("union"), 5, FALSE
  .elseif dLen == 6
    invoke CtCompare, xbx, $OfsCStr("struct"), 6, FALSE
  .elseif dLen == 7
    invoke CtCompare, xbx, $OfsCStr("typedef"), 7, FALSE
  .endif
  ret
CtTextIsKw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtTextWalk
; Purpose:    Draw (hDC != 0) or measure (hDC = 0) the structure tip (CtText, MASM layout).
;             The first word of a line is a name, keywords are dimmed, other words are types.
; Arguments:  Arg1: DC or 0.
;             Arg2: Client width (drawing only).
; Return:     Nothing. CtIfcW/CtIfcH = window size.

CtTextWalk proc uses xbx xsi hDC:HDC, dWidth:DWORD
  local dPosY:DWORD, dTextY:DWORD, dX0:DWORD, dXT:DWORD, dLine:DWORD, dTokIdx:DWORD
  local pTok:POINTER, dTokLen:DWORD, dColor:DWORD, pName:POINTER, dNameLen:DWORD
  local pKind:POINTER, dKindLen:DWORD

  mov CtIfcMaxX, 0
  mov dPosY, 1 + CT_IFC_PAD_TOP
  mov eax, 1 + CT_IFC_PAD_LEFT
  mov dX0, eax
  add eax, CtIfcCharH
  add eax, CT_IFC_PAD_BADGE
  mov dXT, eax
  mov pName, NULL
  mov dNameLen, 0
  mov pKind, NULL
  mov dKindLen, 0
  mov dLine, 0
  lea xsi, CtText
  .while CHR ptr [xsi] != 0
    mov eax, dPosY
    add eax, CT_IFC_ROW_EXTRA/2
    mov dTextY, eax
    .if dLine == 0
      invoke CtIfcBadge, hDC, dX0, dTextY, "s", CtClr.dBadgeStruct
    .endif
    m2m CtIfcX, dXT, eax
    mov dTokIdx, 0
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0 || eax == CR || eax == LF
      .if eax == SPC || eax == TAB
        invoke CtIfcOut, 0, 0, NULL, 1, 0
        add xsi, sizeof(CHR)
        .continue
      .endif
      mov pTok, xsi
      .while TRUE
        movzx eax, CHR ptr [xsi]
        .break .if eax == 0 || eax == CR || eax == LF || eax == SPC || eax == TAB
        add xsi, sizeof(CHR)
      .endw
      mov xax, xsi
      sub xax, pTok
      shr eax, 1                                        ;sizeof(CHR) = 2
      mov dTokLen, eax
      invoke CtTextIsKw, pTok, dTokLen
      .if eax != FALSE
        m2m dColor, CtClr.dDim, eax
      .elseif dTokIdx == 0
        m2m dColor, CtClr.dText, eax
      .else
        m2m dColor, CtClr.dType, eax
      .endif
      .if dLine == 0
        .if dTokIdx == 0
          m2m pName, pTok, xax
          m2m dNameLen, dTokLen, eax
        .elseif dTokIdx == 1
          m2m pKind, pTok, xax
          m2m dKindLen, dTokLen, eax
        .endif
      .endif
      invoke CtIfcOut, hDC, dTextY, pTok, dTokLen, dColor
      inc dTokIdx
    .endw
    .if CHR ptr [xsi] == CR
      add xsi, sizeof(CHR)
    .endif
    .if CHR ptr [xsi] == LF
      add xsi, sizeof(CHR)
    .endif
    mov eax, CtIfcLineH
    add dPosY, eax
    inc dLine
  .endw

  ;Footer: "Name � struct"
  add dPosY, CT_IFC_PAD_TOP
  mov eax, dPosY
  add eax, 1 + CT_IFC_FOOT_EXTRA/2
  mov dTextY, eax
  m2m CtIfcX, dX0, eax
  invoke CtIfcOut, hDC, dTextY, pName, dNameLen, CtClr.dFootText
  .if dKindLen != 0
    invoke CtIfcOut, hDC, dTextY, offset CtIfcDot, 3, CtClr.dFootText
    invoke CtIfcOut, hDC, dTextY, pKind, dKindLen, CtClr.dFootText
  .endif

  mov eax, CtIfcMaxX
  add eax, CT_IFC_PAD_RIGHT + 1
  mov CtIfcW, eax
  mov eax, dPosY
  add eax, CtIfcFootH
  add eax, 2
  mov CtIfcH, eax
  ret
CtTextWalk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtPopPaint
; Purpose:    WM_PAINT of the popup tip.
; Arguments:  Arg1: Window handle.
; Return:     Nothing.

CtPopPaint proc uses xbx hWnd:HWND
  local PS:PAINTSTRUCT, Rect:RECT, FootRect:RECT, hBrush:HBRUSH, hPrvFont:HFONT

  invoke BeginPaint, hWnd, addr PS
  mov xbx, xax                                          ;xbx = HDC
  invoke GetClientRect, hWnd, addr Rect
  invoke CreateSolidBrush, CtClr.dBack
  mov hBrush, xax
  invoke FillRect, xbx, addr Rect, hBrush
  invoke DeleteObject, hBrush

  ;Footer
  mov FootRect.left, 1
  mov eax, Rect.right
  dec eax
  mov FootRect.right, eax
  mov eax, Rect.bottom
  dec eax
  mov FootRect.bottom, eax
  sub eax, CtIfcFootH
  mov FootRect.top, eax
  invoke CreateSolidBrush, CtClr.dFootBack
  mov hBrush, xax
  invoke FillRect, xbx, addr FootRect, hBrush
  invoke DeleteObject, hBrush

  ;Frame and footer separator
  invoke CreateSolidBrush, CtClr.dBorder
  mov hBrush, xax
  invoke FrameRect, xbx, addr Rect, hBrush
  mov eax, FootRect.top
  mov FootRect.bottom, eax
  dec eax
  mov FootRect.top, eax
  invoke FillRect, xbx, addr FootRect, hBrush
  invoke DeleteObject, hBrush

  ;Content
  invoke SelectObject, xbx, CtIfcFont
  mov hPrvFont, xax
  invoke SetBkMode, xbx, TRANSPARENT
  .if CtPopMode == CTP_IFACE
    .if CtIfcCount != 0
      invoke CtIfcWalk, xbx, Rect.right
    .endif
  .elseif CtPopMode == CTP_ARGS
    invoke CtArgWalk, xbx, Rect.right
  .elseif CtPopMode == CTP_TEXT
    invoke CtTextWalk, xbx, Rect.right
  .endif
  invoke SelectObject, xbx, hPrvFont
  invoke EndPaint, hWnd, addr PS
  ret
CtPopPaint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtPopWndProc
; Purpose:    Window procedure of the popup tip. It never activates and lets the mouse through.
; Arguments:  Window procedure arguments.
; Return:     Message result.

CtPopWndProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_MOUSEACTIVATE
    mov eax, MA_NOACTIVATE
    ret
  .elseif uMsg == WM_NCHITTEST
    mov xax, HTTRANSPARENT                              ;-1, sign extended
    ret
  .elseif uMsg == WM_ERASEBKGND
    mov eax, 1
    ret
  .elseif uMsg == WM_PAINT
    invoke CtPopPaint, hWnd
    xor eax, eax
    ret
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
CtPopWndProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtPopPrepare
; Purpose:    Load the theme of an EditorView and create the popup window if necessary.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = TRUE if the window exists.

CtPopPrepare proc pView:POINTER
  local WC:WNDCLASSEX

  mov xax, pView
  invoke CtThemeLoad, [xax].$Obj(EditorView).pResources
  .if CtIfcWnd == 0
    .if CtIfcAtom == 0
      mov WC.cbSize, sizeof(WNDCLASSEX)
      mov WC.style, CS_DROPSHADOW
      mov xax, offset CtPopWndProc
      mov WC.lpfnWndProc, xax
      mov WC.cbClsExtra, 0
      mov WC.cbWndExtra, 0
      m2m WC.hInstance, hInstance, xax
      mov WC.hIcon, 0
      invoke LoadCursor, 0, IDC_ARROW
      mov WC.hCursor, xax
      mov WC.hbrBackground, 0
      mov WC.lpszMenuName, NULL
      mov xax, offset szCtIfcClass
      mov WC.lpszClassName, xax
      mov WC.hIconSm, 0
      invoke RegisterClassEx, addr WC
      .if eax == 0
        ret                                             ;eax = FALSE
      .endif
      mov CtIfcAtom, eax
    .endif
    invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE or WS_EX_TOPMOST, \
                           offset szCtIfcClass, NULL, WS_POPUP, 0, 0, 10, 10, \
                           $ObjTmpl(Application).hWnd, 0, hInstance, NULL
    .if xax == 0
      xor eax, eax
      ret
    .endif
    mov CtIfcWnd, xax
  .endif
  mov eax, TRUE
  ret
CtPopPrepare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtPopPlace
; Purpose:    Position and show the popup (size CtIfcW x CtIfcH). The text column is placed under
;             the name, below the caret line or above it if there is no room.
; Arguments:  Arg1: -> MONITORINFO of the editor.
;             Arg2: x of the name (screen).
;             Arg3: y below the caret line (screen).
;             Arg4: y of the caret line top (screen).
; Return:     eax = TRUE.

CtPopPlace proc uses xbx pMonInfo:POINTER, sdPosX:SDWORD, sdPosY:SDWORD, sdLineTop:SDWORD
  local sdX:SDWORD, sdY:SDWORD

  mov xbx, pMonInfo
  mov eax, sdPosX
  sub eax, 1 + CT_IFC_PAD_LEFT + CT_IFC_PAD_BADGE
  sub eax, CtIfcCharH
  mov sdX, eax
  m2m sdY, sdPosY, eax
  add eax, CtIfcH
  .if SDWORD ptr eax > [xbx].MONITORINFO.rcWork.bottom
    mov eax, sdLineTop
    sub eax, CtIfcH
    mov sdY, eax
  .endif
  mov eax, [xbx].MONITORINFO.rcWork.top
  mov ecx, sdY
  .if SDWORD ptr ecx < eax
    mov sdY, eax
  .endif
  mov eax, sdX
  add eax, CtIfcW
  .if SDWORD ptr eax > [xbx].MONITORINFO.rcWork.right
    mov eax, [xbx].MONITORINFO.rcWork.right
    sub eax, CtIfcW
    mov sdX, eax
  .endif
  mov eax, [xbx].MONITORINFO.rcWork.left
  mov ecx, sdX
  .if SDWORD ptr ecx < eax
    mov sdX, eax
  .endif
  invoke SetWindowPos, CtIfcWnd, HWND_TOPMOST, sdX, sdY, CtIfcW, CtIfcH, \
                       SWP_NOACTIVATE or SWP_SHOWWINDOW
  invoke InvalidateRect, CtIfcWnd, NULL, FALSE
  mov eax, TRUE
  ret
CtPopPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcShow
; Purpose:    Show or update the interface tip.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> Interface CTENTRY.
;             Arg3: x of the name (screen).
;             Arg4: y below the caret line (screen).
;             Arg5: y of the caret line top (screen).
; Return:     eax = TRUE if shown.

CtIfcShow proc uses xbx pView:POINTER, pEntry:POINTER, sdPosX:SDWORD, sdPosY:SDWORD, \
                         sdLineTop:SDWORD
  local MonInfo:MONITORINFO, dMaxH:DWORD, dSelVis:DWORD, dFirst:DWORD

  mov xbx, pView
  invoke CtPopPrepare, xbx
  .if eax == FALSE
    ret
  .endif
  mov CtPopMode, CTP_IFACE
  mov xax, pEntry
  .if [xax].CTENTRY.dKind == CTK_OBJECT
    invoke CtObjChainBuild, pEntry
  .else
    invoke CtIfcChainBuild, pEntry
  .endif
  .if CtIfcSelMode != FALSE
    invoke CtIfcFilter, CtIfcPrefix, CtIfcPrefixLen
  .else
    mov CtIfcPrefixLen, 0
  .endif
  .if CtIfcShownCount == 0
    xor eax, eax                                        ;Nothing matches the typed prefix
    ret
  .endif

  ;Size: rows are hidden if the tip is higher than 2/3 of the work area
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke MonitorFromWindow, [xbx].$Obj(EditorView).hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr MonInfo
  .if eax == FALSE
    ret
  .endif
  mov eax, MonInfo.rcWork.bottom
  sub eax, MonInfo.rcWork.top
  add eax, eax
  xor edx, edx
  mov ecx, 3
  div ecx
  mov dMaxH, eax
  m2m dFirst, CtIfcFirst, eax                           ;Previous first row (selection mode)
  mov CtIfcFirst, 0
  m2m CtIfcRowsMax, CtIfcShownCount, eax
  invoke CtIfcWalk, 0, 0
  mov eax, CtIfcH
  .if eax > dMaxH
    sub eax, dMaxH
    add eax, CtIfcLineH
    dec eax
    xor edx, edx
    div CtIfcLineH                                      ;Rows to hide
    mov ecx, CtIfcShownCount
    sub ecx, eax
    .if SDWORD ptr ecx < 1
      mov ecx, 1
    .endif
    mov CtIfcRowsMax, ecx
    mov eax, CtIfcShownCount
    sub eax, ecx                                        ;Highest first row
    .if CtIfcSelMode != FALSE && CtIfcSel != -1
      mov dMaxH, eax
      invoke CtIfcShownIndex, CtIfcSel
      mov dSelVis, eax
      mov ecx, dFirst
      .if ecx > dMaxH
        mov ecx, dMaxH
      .endif
      .if eax < ecx
        mov ecx, eax
      .endif
      mov edx, ecx
      add edx, CtIfcRowsMax
      .if eax >= edx
        mov ecx, eax
        sub ecx, CtIfcRowsMax
        inc ecx
      .endif
      mov eax, ecx
    .endif
    mov CtIfcFirst, eax
    invoke CtIfcWalk, 0, 0
  .endif
  invoke CtPopPlace, addr MonInfo, sdPosX, sdPosY, sdLineTop
  ret
CtIfcShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtArgShow
; Purpose:    Show or update the argument tip (CtArgName, CtArgList, ... set by the caller).
; Arguments:  Arg1: -> EditorView.
;             Arg2: x of the name (screen).
;             Arg3: y below the caret line (screen).
;             Arg4: y of the caret line top (screen).
; Return:     eax = TRUE if shown.

CtArgShow proc uses xbx pView:POINTER, sdPosX:SDWORD, sdPosY:SDWORD, sdLineTop:SDWORD
  local MonInfo:MONITORINFO, pPos:POINTER, pArg:POINTER, dArgLen:DWORD

  mov xbx, pView
  invoke CtPopPrepare, xbx
  .if eax == FALSE
    ret
  .endif
  mov CtPopMode, CTP_ARGS

  ;Number of arguments. Behind a last VARARG argument the index stays on it.
  mov CtArgCount, 0
  m2m pPos, CtArgList, xax
  .while TRUE
    invoke CtIfcNext, pPos, addr pArg, addr dArgLen
    .break .if xax == NULL
    mov pPos, xax
    .continue .if dArgLen == 0
    inc CtArgCount
  .endw
  mov eax, CtArgIndex
  .if eax > CtArgCount && CtArgCount != 0 && dArgLen >= 6
    mov eax, dArgLen
    sub eax, 6
    mov xcx, pArg
    lea xcx, [xcx + sizeof(CHR)*xax]
    invoke CtCompare, xcx, $OfsCStr("VARARG"), 6, FALSE
    .if eax != FALSE
      m2m CtArgIndex, CtArgCount, eax
    .endif
  .endif

  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke MonitorFromWindow, [xbx].$Obj(EditorView).hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr MonInfo
  .if eax == FALSE
    ret
  .endif
  invoke CtArgWalk, 0, 0
  invoke CtPopPlace, addr MonInfo, sdPosX, sdPosY, sdLineTop
  ret
CtArgShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtTextShow
; Purpose:    Show or update the structure tip (CtText written by CodeTips.BuildStruct).
; Arguments:  Arg1: -> EditorView.
;             Arg2: x of the name (screen).
;             Arg3: y below the caret line (screen).
;             Arg4: y of the caret line top (screen).
; Return:     eax = TRUE if shown.

CtTextShow proc uses xbx pView:POINTER, sdPosX:SDWORD, sdPosY:SDWORD, sdLineTop:SDWORD
  local MonInfo:MONITORINFO

  mov xbx, pView
  invoke CtPopPrepare, xbx
  .if eax == FALSE
    ret
  .endif
  mov CtPopMode, CTP_TEXT
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke MonitorFromWindow, [xbx].$Obj(EditorView).hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr MonInfo
  .if eax == FALSE
    ret
  .endif
  invoke CtTextWalk, 0, 0
  invoke CtPopPlace, addr MonInfo, sdPosX, sdPosY, sdLineTop
  ret
CtTextShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtFindICall
; Purpose:    Find "ICall x.Interface.Method", "ICall x::Interface.Method" or
;             "ICall Interface.Method" in front of the caret.
; Arguments:  Arg1: -> Line characters.
;             Arg2: Line length.
;             Arg3: Caret char index.
;             Arg4: -> DWORD, receives the char index of the interface name.
;             Arg5: -> DWORD, receives its length.
;             Arg6: -> DWORD, receives the char index of the method name.
;             Arg7: -> DWORD, receives its length.
; Return:     eax = Argument index at the caret (0 = at the method name) or -1 if not found.

CtFindICall proc uses xbx xdi xsi pText:POINTER, dLength:DWORD, dCaret:DWORD, pIfcBeg:POINTER, \
                                  pIfcLen:POINTER, pMthBeg:POINTER, pMthLen:POINTER
  local dQuote:DWORD, dPos:DWORD, dBeg:DWORD, dParen:DWORD, dAngle:DWORD, dBracket:DWORD
  local dCommas:DWORD, dPrevBeg:DWORD, dPrevLen:DWORD, dLastBeg:DWORD, dLastLen:DWORD

  mov xsi, pText
  mov dQuote, 0
  mov dPos, -1

  ;Last "ICall" in front of the caret (code only)
  xor ebx, ebx
  .while ebx < dCaret
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
    .if dQuote != 0
      .if eax == dQuote
        mov dQuote, 0
      .endif
    .elseif eax == 22h || eax == 27h
      mov dQuote, eax
    .elseif eax == ";"
      jmp @@NotFound                                    ;The caret is in a comment
    .elseif eax == "i" || eax == "I"
      mov eax, ebx
      add eax, 5
      .if eax <= dLength
        .if ebx != 0
          movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
          invoke CtIsIdent, eax
        .else
          xor eax, eax
        .endif
        .if eax == FALSE
          lea xax, [xsi + sizeof(CHR)*xbx]
          invoke CtCompare, xax, $OfsCStr("ICall"), 5, FALSE
          .if eax != FALSE
            mov eax, ebx
            add eax, 5
            .if eax < dLength
              movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx + 5*sizeof(CHR)]
              invoke CtIsIdent, eax
            .else
              xor eax, eax
            .endif
            .if eax == FALSE
              mov dPos, ebx
            .endif
          .endif
        .endif
      .endif
    .endif
    inc ebx
  .endw
  .if dQuote != 0 || dPos == -1
    jmp @@NotFound
  .endif

  ;Chain of names separated by "." or "::", e.g. xsi.IUnknown.Method, pUnk::IUnknown.Method or
  ;[xsi].IUnknown.Method: the last name is the method, the name in front of it the interface
  mov ebx, dPos
  add ebx, 5
  .while ebx < dLength && (CHR ptr [xsi + sizeof(CHR)*xbx] == SPC || CHR ptr [xsi + sizeof(CHR)*xbx] == TAB)
    inc ebx
  .endw
  mov dPrevBeg, -1
  mov dLastBeg, -1
  mov dLastLen, 0
  .while ebx < dLength
    .if CHR ptr [xsi + sizeof(CHR)*xbx] == "["
      ;[register] => skip
      .while ebx < dLength && CHR ptr [xsi + sizeof(CHR)*xbx] != "]"
        inc ebx
      .endw
      .break .if ebx >= dLength
      inc ebx
      mov dPrevBeg, -1
      mov dLastBeg, -1
    .else
      mov dBeg, ebx
      .while ebx < dLength
        movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
        invoke CtIsIdent, eax
        .break .if eax == FALSE
        inc ebx
      .endw
      .break .if ebx == dBeg
      m2m dPrevBeg, dLastBeg, eax
      m2m dPrevLen, dLastLen, eax
      m2m dLastBeg, dBeg, eax
      mov eax, ebx
      sub eax, dBeg
      mov dLastLen, eax
    .endif
    ;Separator
    mov eax, ebx
    inc eax
    .if eax < dLength && CHR ptr [xsi + sizeof(CHR)*xbx] == ":" && \
        CHR ptr [xsi + sizeof(CHR)*xbx + sizeof(CHR)] == ":"
      add ebx, 2
    .elseif ebx < dLength && CHR ptr [xsi + sizeof(CHR)*xbx] == "."
      inc ebx
    .else
      .break
    .endif
  .endw
  .if dPrevBeg == -1 || dLastBeg == -1
    jmp @@NotFound
  .endif
  mov eax, dLastBeg
  add eax, dLastLen
  .if eax > dCaret
    jmp @@NotFound                                      ;The caret is inside the method name
  .endif
  mov ebx, eax                                          ;ebx = Behind the method name
  mov xax, pIfcBeg
  m2m DWORD ptr [xax], dPrevBeg, ecx
  mov xax, pIfcLen
  m2m DWORD ptr [xax], dPrevLen, ecx
  mov xax, pMthBeg
  m2m DWORD ptr [xax], dLastBeg, ecx
  mov xax, pMthLen
  m2m DWORD ptr [xax], dLastLen, ecx

  ;Arguments up to the caret
  mov dQuote, 0
  mov dParen, 0
  mov dAngle, 0
  mov dBracket, 0
  mov dCommas, 0
  .while ebx < dCaret
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
    .if dQuote != 0
      .if eax == dQuote
        mov dQuote, 0
      .endif
    .elseif eax == 22h || eax == 27h
      mov dQuote, eax
    .elseif eax == "("
      inc dParen
    .elseif eax == ")"
      .if dParen != 0
        dec dParen
      .endif
    .elseif eax == "<"
      inc dAngle
    .elseif eax == ">"
      .if dAngle != 0
        dec dAngle
      .endif
    .elseif eax == "["
      inc dBracket
    .elseif eax == "]"
      .if dBracket != 0
        dec dBracket
      .endif
    .elseif eax == ","
      .if dParen == 0 && dAngle == 0 && dBracket == 0
        inc dCommas
      .endif
    .endif
    inc ebx
  .endw
  .if dQuote != 0
    jmp @@NotFound
  .endif
  mov eax, dCommas
  ret

@@NotFound:
  mov eax, -1
  ret
CtFindICall endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtICallTip
; Purpose:    Show the argument tip of "ICall [x::]Interface.Method, ..." at the caret.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = TRUE if shown.

CtICallTip proc uses xbx xdi xsi pView:POINTER
  local pText:POINTER, dLength:DWORD, dCaret:DWORD, dIfcBeg:DWORD, dIfcLen:DWORD
  local dMthBeg:DWORD, dMthLen:DWORD, dArg:DWORD, pIfc:POINTER, pMth:POINTER

  mov xdi, pView
  mov xbx, [xdi].$Obj(EditorView).pEditor
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    xor eax, eax
    ret
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  mov xcx, [xax].$Obj(EditorLine).pBuffer
  mov pText, xcx
  m2m dLength, [xax].$Obj(EditorLine).dLength, edx
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  mov dCaret, eax
  .if pText == NULL || eax > dLength
    xor eax, eax
    ret
  .endif
  invoke CtFindICall, pText, dLength, dCaret, addr dIfcBeg, addr dIfcLen, addr dMthBeg, addr dMthLen
  .if eax == -1
    xor eax, eax
    ret
  .endif
  mov dArg, eax
  mov eax, dIfcBeg
  mov xcx, pText
  lea xcx, [xcx + sizeof(CHR)*xax]
  invoke CtIfcFind, xcx, dIfcLen
  .if xax == NULL
    ret
  .endif
  mov pIfc, xax
  mov eax, dMthBeg
  mov xcx, pText
  lea xcx, [xcx + sizeof(CHR)*xax]
  mov pMth, xcx

  ;Method row (also inherited)
  invoke CtIfcChainBuild, pIfc
  lea xsi, CtIfcRows
  xor ebx, ebx
  .while ebx < CtIfcRowCount
    mov eax, [xsi].CTIFCROW.dNameLen
    .if eax == dMthLen
      invoke CtCompare, [xsi].CTIFCROW.pName, pMth, dMthLen, TRUE
      .break .if eax != FALSE
    .endif
    add xsi, sizeof(CTIFCROW)
    inc ebx
  .endw
  .if ebx >= CtIfcRowCount
    xor eax, eax
    ret
  .endif
  mov CtArgKind, CTA_METHOD
  m2m CtArgOwner, [xsi].CTIFCROW.pOwner, xax
  m2m CtArgName, [xsi].CTIFCROW.pName, xax
  m2m CtArgNameLen, [xsi].CTIFCROW.dNameLen, eax
  mov CtArgSlot, ebx
  mov CtArgFile, NULL
  m2m CtArgIndex, dArg, eax
  invoke CtIfcMethod, [xsi].CTIFCROW.pOwner, [xsi].CTIFCROW.pName, [xsi].CTIFCROW.dNameLen
  .if xax == NULL
    mov xax, $OfsCStr("")
  .endif
  mov CtArgList, xax
  OCall $ObjTmpl(Application).Tips::CodeTips.TipShow, xdi, CT_MODE_METHOD, pIfc, dArg, dMthBeg
  mov eax, TRUE
  ret
CtICallTip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtFindObjCall
; Purpose:    Find "OCall|ACall|DCall expression" in front of the caret.
; Arguments:  Arg1: -> Line characters.
;             Arg2: Line length.
;             Arg3: Caret char index.
;             Arg4: -> DWORD, receives the call kind (0 OCall, 1 ACall, 2 DCall).
;             Arg5: -> DWORD, receives the char index of an explicit class (Inst::Class.).
;             Arg6: -> DWORD, receives its length (0 = class of the context).
;             Arg7: -> DWORD, receives the char index of the method name.
;             Arg8: -> DWORD, receives its length.
; Return:     eax = -2: not found, -1: the method name is typed, >= 1: argument index.

CtFindObjCall proc uses xbx xdi xsi pText:POINTER, dLength:DWORD, dCaret:DWORD, pKind:POINTER, \
                   pClsBeg:POINTER, pClsLen:POINTER, pNameBeg:POINTER, pNameLen:POINTER
  local dQuote:DWORD, dPos:DWORD, dKind:DWORD, dExpr:DWORD, dComma:DWORD, dEnd:DWORD
  local dParen:DWORD, dBracket:DWORD, dAngle:DWORD, dCommas:DWORD, dNameBeg:DWORD, dResult:DWORD

  mov xsi, pText
  mov dQuote, 0
  mov dPos, -1

  ;Last OCall/ACall/DCall in front of the caret (code only)
  xor ebx, ebx
  .while ebx < dCaret
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
    .if dQuote != 0
      .if eax == dQuote
        mov dQuote, 0
      .endif
    .elseif eax == 22h || eax == 27h
      mov dQuote, eax
    .elseif eax == ";"
      jmp @@NotFound
    .else
      or eax, 20h                                       ;Lower case
      xor ecx, ecx
      .if eax == "o"
        mov ecx, 1
      .elseif eax == "a"
        mov ecx, 2
      .elseif eax == "d"
        mov ecx, 3
      .endif
      mov eax, ebx
      add eax, 5
      .if ecx != 0 && eax < dLength
        mov dKind, ecx
        .if ebx != 0
          movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
          invoke CtIsIdent, eax
        .else
          xor eax, eax
        .endif
        .if eax == FALSE
          lea xax, [xsi + sizeof(CHR)*xbx + sizeof(CHR)]
          invoke CtCompare, xax, $OfsCStr("Call"), 4, FALSE
          .if eax != FALSE
            movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx + 5*sizeof(CHR)]
            .if eax == SPC || eax == TAB
              mov eax, dKind
              dec eax
              mov dResult, eax
              mov dPos, ebx
            .endif
          .endif
        .endif
      .endif
    .endif
    inc ebx
  .endw
  .if dQuote != 0 || dPos == -1
    jmp @@NotFound
  .endif
  mov xax, pKind
  m2m DWORD ptr [xax], dResult, ecx

  ;Expression
  mov ebx, dPos
  add ebx, 5
  .while ebx < dCaret && (CHR ptr [xsi + sizeof(CHR)*xbx] == SPC || CHR ptr [xsi + sizeof(CHR)*xbx] == TAB)
    inc ebx
  .endw
  mov dExpr, ebx

  ;First top level "," and the number of commas up to the caret
  mov dComma, -1
  mov dCommas, 0
  mov dParen, 0
  mov dBracket, 0
  mov dAngle, 0
  .while ebx < dCaret
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
    .if dQuote != 0
      .if eax == dQuote
        mov dQuote, 0
      .endif
    .elseif eax == 22h || eax == 27h
      mov dQuote, eax
    .elseif eax == "("
      inc dParen
    .elseif eax == ")"
      .if dParen != 0
        dec dParen
      .endif
    .elseif eax == "["
      inc dBracket
    .elseif eax == "]"
      .if dBracket != 0
        dec dBracket
      .endif
    .elseif eax == "<"
      inc dAngle
    .elseif eax == ">"
      .if dAngle != 0
        dec dAngle
      .endif
    .elseif eax == ","
      .if dParen == 0 && dBracket == 0 && dAngle == 0
        .if dComma == -1
          mov dComma, ebx
        .endif
        inc dCommas
      .endif
    .endif
    inc ebx
  .endw
  .if dQuote != 0
    jmp @@NotFound
  .endif

  ;End of the expression: the caret (name typed) or the first ","
  .if dComma == -1
    m2m dEnd, dCaret, eax
    mov dResult, -1
  .else
    mov eax, dComma
    .while eax > dExpr && (CHR ptr [xsi + sizeof(CHR)*xax - sizeof(CHR)] == SPC || \
                           CHR ptr [xsi + sizeof(CHR)*xax - sizeof(CHR)] == TAB)
      dec eax
    .endw
    mov dEnd, eax
    m2m dResult, dCommas, eax
  .endif

  ;Method name: identifier in front of dEnd
  mov ebx, dEnd
  .while ebx > dExpr
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
    invoke CtIsIdent, eax
    .break .if eax == FALSE
    dec ebx
  .endw
  mov dNameBeg, ebx
  mov xax, pNameBeg
  mov [xax], ebx
  mov eax, dEnd
  sub eax, ebx
  mov xcx, pNameLen
  mov [xcx], eax
  .if dResult != -1 && eax == 0
    jmp @@NotFound                                      ;Arguments without a method name
  .endif

  ;Qualifier: empty, "reg.", "[reg]." or "Inst::Class."
  mov xax, pClsLen
  mov DWORD ptr [xax], 0
  .if ebx > dExpr
    .if CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)] != "."
      jmp @@NotFound
    .endif
    dec ebx                                             ;ebx -> "."
    mov edi, ebx
    .while edi > dExpr
      movzx eax, CHR ptr [xsi + sizeof(CHR)*xdi - sizeof(CHR)]
      invoke CtIsIdent, eax
      .break .if eax == FALSE
      dec edi
    .endw
    mov eax, edi
    sub eax, dExpr
    .if eax >= 2 && edi != ebx && CHR ptr [xsi + sizeof(CHR)*xdi - sizeof(CHR)] == ":" && \
        CHR ptr [xsi + sizeof(CHR)*xdi - 2*sizeof(CHR)] == ":"
      mov xax, pClsBeg
      mov [xax], edi
      mov eax, ebx
      sub eax, edi
      mov xcx, pClsLen
      mov [xcx], eax
    .endif
  .endif
  mov eax, dResult
  ret

@@NotFound:
  mov eax, -2
  ret
CtFindObjCall endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjResolve
; Purpose:    Get the start class of an object call: the explicit class or the class of the
;             context method; ACall: its parent. Sets CtObjACall and CtObjCtxEntry.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> Line characters.
;             Arg3: Call kind (0 OCall, 1 ACall, 2 DCall).
;             Arg4: Char index of an explicit class.
;             Arg5: Its length (0 = context).
; Return:     xax -> Object CTENTRY or NULL.

CtObjResolve proc uses xbx pView:POINTER, pText:POINTER, dKind:DWORD, dClsBeg:DWORD, dClsLen:DWORD
  .if dClsLen != 0
    mov eax, dClsBeg
    mov xcx, pText
    lea xcx, [xcx + sizeof(CHR)*xax]
    invoke CtObjFind, xcx, dClsLen
  .else
    invoke CtObjContext, pView
  .endif
  mov CtObjCtxEntry, xax
  mov CtObjACall, FALSE
  .if xax != NULL && dKind == 1
    mov CtObjACall, TRUE
    invoke CtObjParent, xax
  .endif
  ret
CtObjResolve endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjLine
; Purpose:    Get the caret line of an EditorView.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> POINTER, receives the characters.
;             Arg3: -> DWORD, receives the length.
; Return:     eax = Caret char index or -1.

CtObjLine proc uses xbx xdi pView:POINTER, ppText:POINTER, pdLength:POINTER
  mov xdi, pView
  mov xbx, [xdi].$Obj(EditorView).pEditor
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    mov eax, -1
    ret
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  mov xcx, [xax].$Obj(EditorLine).pBuffer
  mov edx, [xax].$Obj(EditorLine).dLength
  mov xax, ppText
  mov [xax], xcx
  mov xax, pdLength
  mov [xax], edx
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  .if xcx == NULL || eax > edx
    mov eax, -1
  .endif
  ret
CtObjLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtObjListTry
; Purpose:    Open the selectable method list of an object call while its method name is typed
;             ("." typed behind the qualifier or 2 characters of a short form name).
; Arguments:  Arg1: -> EditorView.
;             Arg2: Typed character.
; Return:     eax = TRUE if shown.

CtObjListTry proc uses xbx xdi pView:POINTER, dChar:DWORD
  local pText:POINTER, dLength:DWORD, dCaret:DWORD, dKind:DWORD, dClsBeg:DWORD, dClsLen:DWORD
  local dNameBeg:DWORD, dNameLen:DWORD, pStart:POINTER

  mov xdi, pView
  invoke CtObjLine, xdi, addr pText, addr dLength
  .if eax == -1
    xor eax, eax
    ret
  .endif
  mov dCaret, eax
  invoke CtFindObjCall, pText, dLength, dCaret, addr dKind, addr dClsBeg, addr dClsLen, \
                        addr dNameBeg, addr dNameLen
  .if eax != -1
    xor eax, eax
    ret
  .endif
  mov eax, dNameBeg
  add eax, dNameLen
  .if eax != dCaret
    xor eax, eax                                        ;The caret is not at the end of the name
    ret
  .endif
  .if dChar == "."
    .if dNameLen != 0
      xor eax, eax
      ret
    .endif
  .else
    invoke CtIsIdent, dChar
    .if eax == FALSE || dNameLen < 2
      xor eax, eax
      ret
    .endif
  .endif
  invoke CtObjResolve, xdi, pText, dKind, dClsBeg, dClsLen
  .if xax == NULL
    ret
  .endif
  mov pStart, xax
  mov CtIfcSelMode, TRUE
  m2m CtIfcDotLine, [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
  m2m CtIfcDotPos, dNameBeg, eax
  mov eax, dNameBeg
  mov xcx, pText
  lea xcx, [xcx + sizeof(CHR)*xax]
  mov CtIfcPrefix, xcx
  m2m CtIfcPrefixLen, dNameLen, eax
  mov CtIfcSel, -1
  mov CtIfcFilterLen, -1
  mov CtIfcFirst, 0
  OCall $ObjTmpl(Application).Tips::CodeTips.TipShow, xdi, CT_MODE_IFACE, pStart, 0, dNameBeg
  lea xax, $ObjTmpl(Application).Tips
  .if [xax].$Obj(CodeTips).dTipMode == CT_MODE_IFACE
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
CtObjListTry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtOCallTip
; Purpose:    Show the argument tip of "OCall|ACall|DCall ...Method, ..." at the caret.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = TRUE if shown.

CtOCallTip proc uses xbx xdi xsi pView:POINTER
  local pText:POINTER, dLength:DWORD, dCaret:DWORD, dKind:DWORD, dClsBeg:DWORD, dClsLen:DWORD
  local dNameBeg:DWORD, dNameLen:DWORD, dArg:DWORD, pStart:POINTER, pName:POINTER

  mov xdi, pView
  invoke CtObjLine, xdi, addr pText, addr dLength
  .if eax == -1
    xor eax, eax
    ret
  .endif
  mov dCaret, eax
  invoke CtFindObjCall, pText, dLength, dCaret, addr dKind, addr dClsBeg, addr dClsLen, \
                        addr dNameBeg, addr dNameLen
  .if SDWORD ptr eax < 1
    xor eax, eax
    ret
  .endif
  mov dArg, eax
  invoke CtObjResolve, xdi, pText, dKind, dClsBeg, dClsLen
  .if xax == NULL
    ret
  .endif
  mov pStart, xax
  mov eax, dNameBeg
  mov xcx, pText
  lea xcx, [xcx + sizeof(CHR)*xax]
  mov pName, xcx

  ;Method row (also inherited)
  invoke CtObjChainBuild, pStart
  lea xsi, CtIfcRows
  xor ebx, ebx
  .while ebx < CtIfcRowCount
    mov eax, [xsi].CTIFCROW.dNameLen
    .if eax == dNameLen
      invoke CtCompare, [xsi].CTIFCROW.pName, pName, dNameLen, FALSE
      .break .if eax != FALSE
    .endif
    add xsi, sizeof(CTIFCROW)
    inc ebx
  .endw
  .if ebx >= CtIfcRowCount
    xor eax, eax
    ret
  .endif
  mov CtArgKind, CTA_OBJMTD
  m2m CtArgOwner, [xsi].CTIFCROW.pOwner, xax
  m2m CtArgName, [xsi].CTIFCROW.pName, xax
  m2m CtArgNameLen, [xsi].CTIFCROW.dNameLen, eax
  m2m CtArgKindChar, [xsi].CTIFCROW.dKindChar, eax
  m2m CtArgIndex, dArg, eax
  invoke CtRowArgs, xsi
  .if xax == NULL
    mov xax, $OfsCStr("")
  .endif
  mov CtArgList, xax
  invoke CtObjImpl, [xsi].CTIFCROW.pOwner, [xsi].CTIFCROW.pName, [xsi].CTIFCROW.dNameLen
  .if xax == NULL
    mov xax, [xsi].CTIFCROW.pDecl
  .endif
  invoke CtObjFileName, xax
  mov CtArgFile, xax
  OCall $ObjTmpl(Application).Tips::CodeTips.TipShow, xdi, CT_MODE_METHOD, pStart, dArg, dNameBeg
  mov eax, TRUE
  ret
CtOCallTip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtCallTip
; Purpose:    Show the argument tip of an interface (ICall) or object (OCall/ACall/DCall) call.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = TRUE if shown.

CtCallTip proc pView:POINTER
  invoke CtICallTip, pView
  .if eax == FALSE
    invoke CtOCallTip, pView
  .endif
  ret
CtCallTip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcCommit
; Purpose:    Replace the typed prefix with the selected method and show its argument tip.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

CtIfcCommit proc uses xbx xdi xsi pView:POINTER
  local pName:POINTER, dNameLen:DWORD, dLine:DWORD, dStart:DWORD, dDelLen:DWORD
  local dActionGroup:DWORD, pLine:POINTER, dArgs:DWORD, dPos:DWORD, pArg:POINTER, dArgLen:DWORD

  mov eax, CtIfcSel
  .if eax >= CtIfcRowCount
    OCall $ObjTmpl(Application).Tips::CodeTips.TipHide
    ret
  .endif
  mov ecx, sizeof(CTIFCROW)
  mul ecx
  lea xsi, CtIfcRows
  add xsi, xax
  .if [xsi].CTIFCROW.dShown == FALSE
    OCall $ObjTmpl(Application).Tips::CodeTips.TipHide
    ret
  .endif
  m2m pName, [xsi].CTIFCROW.pName, xax
  m2m dNameLen, [xsi].CTIFCROW.dNameLen, eax
  mov dArgs, FALSE                                      ;A method with arguments gets ", "
  invoke CtRowArgs, xsi
  .if xax != NULL
    mov xcx, xax
    invoke CtIfcNext, xcx, addr pArg, addr dArgLen
    .if xax != NULL
      mov dArgs, TRUE
    .endif
  .endif

  mov xdi, pView                                        ;xdi -> EditorView
  mov xbx, [xdi].$Obj(EditorView).pEditor               ;xbx -> Editor
  m2m dLine, CtIfcDotLine, eax
  m2m dStart, CtIfcDotPos, eax
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  sub eax, dStart
  .if SIGN?
    xor eax, eax
  .endif
  mov dDelLen, eax
  OCall $ObjTmpl(Application).Tips::CodeTips.TipHide

  mov eax, dLine
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    ret
  .endif
  mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
  OCall xbx::Editor.CreateSelAction, dActionGroup
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
  mov pLine, xax
  .if dDelLen != 0
    OCall pLine::EditorLine.CharDelete, dStart, dDelLen, dLine, dActionGroup
  .endif
  OCall pLine::EditorLine.CharInsert, dStart, dNameLen, pName, dLine, dActionGroup

  ;", " behind a name with arguments (an existing "," is skipped)
  mov eax, dStart
  add eax, dNameLen
  mov dPos, eax
  .if dArgs != FALSE
    mov xax, pLine
    mov ecx, dPos
    mov xdx, [xax].$Obj(EditorLine).pBuffer
    .if ecx < [xax].$Obj(EditorLine).dLength && xdx != NULL && CHR ptr [xdx + sizeof(CHR)*xcx] == ","
      inc dPos
      inc ecx
      .if ecx < [xax].$Obj(EditorLine).dLength && CHR ptr [xdx + sizeof(CHR)*xcx] == SPC
        inc dPos
      .endif
    .else
      OCall pLine::EditorLine.CharInsert, dPos, 2, $OfsCStr(", "), dLine, dActionGroup
      add dPos, 2
    .endif
  .endif

  mov eax, dPos
  mov [xdi].$Obj(EditorView).CaretLocation.dCharIndex, eax
  mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
  OCall xdi::EditorView.CaretSet
  OCall xdi::EditorView.ScrollCaretInViewRight
  OCall xdi::EditorView.SelectBeginAtCaretLocation
  OCall xbx::Editor.ManageEditCmds
  mov xax, [xdi].$Obj(EditorView).pOwner
  invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  invoke CtCallTip, xdi                                 ;Argument tip of the inserted method
  ret
CtIfcCommit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIfcKey
; Purpose:    Keys of the selectable interface tip. Called by EditorView.OnKeyDown.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Virtual key.
; Return:     eax = TRUE if the key was used.

CtIfcKey proc uses xbx xdi xsi pView:POINTER, dVirtKey:DWORD
  local dSteps:DWORD, dDir:DWORD

  lea xsi, $ObjTmpl(Application).Tips
  .if CtIfcSelMode == FALSE || [xsi].$Obj(CodeTips).dTipMode != CT_MODE_IFACE
    xor eax, eax
    ret
  .endif
  mov xax, pView
  .if xax != [xsi].$Obj(CodeTips).pTipView
    xor eax, eax
    ret
  .endif
  mov eax, dVirtKey
  .if eax == VK_UP || eax == VK_DOWN || eax == VK_PRIOR || eax == VK_NEXT
    mov dSteps, 1
    .if eax == VK_PRIOR || eax == VK_NEXT
      mov ecx, CtIfcRowsMax
      .if ecx > CT_IFC_PAGE
        mov ecx, CT_IFC_PAGE
      .endif
      .if ecx > 1
        dec ecx
      .endif
      mov dSteps, ecx
    .endif
    mov dDir, 1
    .if eax == VK_UP || eax == VK_PRIOR
      mov dDir, -1
    .endif
    ;Move over shown rows
    mov ebx, CtIfcSel
    .while dSteps != 0
      mov edi, ebx
      .while TRUE
        add edi, dDir
        .break .if SDWORD ptr edi < 0 || edi >= CtIfcRowCount
        mov eax, edi
        mov ecx, sizeof(CTIFCROW)
        mul ecx
        lea xcx, CtIfcRows
        .break .if [xcx + xax].CTIFCROW.dShown != FALSE
      .endw
      .break .if SDWORD ptr edi < 0 || edi >= CtIfcRowCount
      mov ebx, edi
      dec dSteps
    .endw
    mov CtIfcSel, ebx
    OCall xsi::CodeTips.TipShow, pView, CT_MODE_IFACE, [xsi].$Obj(CodeTips).pTipEntry, 0, \
                                 [xsi].$Obj(CodeTips).dTipAnchor
    mov eax, TRUE
  .elseif eax == VK_RETURN || eax == VK_TAB
    invoke CtIfcCommit, pView
    mov eax, TRUE
  .elseif eax == VK_ESCAPE
    OCall xsi::CodeTips.TipHide
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
CtIfcKey endp

; ==================================================================================================
; Tip text procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CtCat
; Purpose:    Append characters to CtText.
; Arguments:  Arg1: -> Position in CtText.
;             Arg2: -> Characters.
;             Arg3: Number of characters (-1 = up to the ZTC).
; Return:     xax -> New ZTC position.

CtCat proc uses xdi xsi pDest:POINTER, pSrc:POINTER, dCount:DWORD
  mov xdi, pDest
  mov xsi, pSrc
  mov ecx, dCount
  lea xdx, CtText
  add xdx, sizeof(CHR)*(CT_TEXT_MAX - 4)                ;Limit
  .while ecx != 0
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0 || xdi >= xdx
    mov CHR ptr [xdi], ax
    add xsi, sizeof(CHR)
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  mov CHR ptr [xdi], 0
  mov xax, xdi
  ret
CtCat endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtCatChr
; Purpose:    Append a character to CtText.
; Arguments:  Arg1: -> Position in CtText.
;             Arg2: Character.
; Return:     xax -> New ZTC position.

CtCatChr proc pDest:POINTER, dChar:DWORD
  mov xax, pDest
  lea xdx, CtText
  add xdx, sizeof(CHR)*(CT_TEXT_MAX - 4)
  .if xax < xdx
    mov ecx, dChar
    mov CHR ptr [xax], cx
    add xax, sizeof(CHR)
  .endif
  mov CHR ptr [xax], 0
  ret
CtCatChr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtNewLine
; Purpose:    Append CR LF to CtText.
; Arguments:  Arg1: -> Position in CtText.
; Return:     xax -> New ZTC position.

CtNewLine proc pDest:POINTER
  invoke CtCatChr, pDest, CR
  invoke CtCatChr, xax, LF
  ret
CtNewLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtPadTo
; Purpose:    Append blanks to CtText up to a column.
; Arguments:  Arg1: -> Position in CtText.
;             Arg2: -> Beginning of the line.
;             Arg3: Column.
; Return:     xax -> New ZTC position.

CtPadTo proc pDest:POINTER, pLineBeg:POINTER, dCol:DWORD
  mov xax, pDest
  mov xcx, xax
  sub xcx, pLineBeg
  shr ecx, 1                                            ;sizeof(CHR) = 2
  lea xdx, CtText
  add xdx, sizeof(CHR)*(CT_TEXT_MAX - 4)
  .while ecx < dCol && xax < xdx
    mov CHR ptr [xax], SPC
    add xax, sizeof(CHR)
    inc ecx
  .endw
  mov CHR ptr [xax], 0
  ret
CtPadTo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtBuildApi
; Purpose:    Write "Name(Arg1, Arg2, ...)" to CtText.
; Arguments:  Arg1: -> CTENTRY.
;             Arg2: Argument to mark (1 based), 0 = none.
; Return:     Nothing.

CtBuildApi proc uses xbx xdi xsi pEntry:POINTER, dArgIndex:DWORD
  local dArg:DWORD, pArg:POINTER, dArgLen:DWORD, dMark:DWORD

  mov xbx, pEntry
  invoke CtCat, addr CtText, [xbx].CTENTRY.pKey, -1
  invoke CtCatChr, xax, "("
  mov xdi, xax
  mov xsi, [xbx].CTENTRY.pValue
  mov dArg, 1
  .while TRUE
    .while CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB
      add xsi, sizeof(CHR)
    .endw
    .break .if CHR ptr [xsi] == 0
    mov pArg, xsi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
      add xsi, sizeof(CHR)
    .endw
    mov xax, xsi
    .while xax > pArg                                   ;Trailing blanks
      movzx ecx, CHR ptr [xax - sizeof(CHR)]
      .break .if ecx != SPC && ecx != TAB
      sub xax, sizeof(CHR)
    .endw
    sub xax, pArg
    shr eax, 1                                          ;sizeof(CHR) = 2
    mov dArgLen, eax

    ;Mark the current argument. "..." is marked for all following arguments.
    mov dMark, FALSE
    mov eax, dArg
    .if eax == dArgIndex
      mov dMark, TRUE
    .elseif eax < dArgIndex && dArgLen == 3
      mov xcx, pArg
      .if CHR ptr [xcx] == "." && CHR ptr [xcx + sizeof(CHR)] == "."
        mov dMark, TRUE
      .endif
    .endif

    .if dArg > 1
      invoke CtCat, xdi, $OfsCStr(", "), -1
      mov xdi, xax
    .endif
    .if dMark != FALSE
      invoke CtCatChr, xdi, CT_MARK_BEG
      mov xdi, xax
    .endif
    invoke CtCat, xdi, pArg, dArgLen
    mov xdi, xax
    .if dMark != FALSE
      invoke CtCatChr, xdi, CT_MARK_END
      mov xdi, xax
    .endif
    inc dArg
    .break .if CHR ptr [xsi] == 0
    add xsi, sizeof(CHR)                                ;Skip ","
  .endw
  invoke CtCatChr, xdi, ")"
  ret
CtBuildApi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtNextMember
; Purpose:    Parse the next "name:type" member of a structure value.
; Arguments:  Arg1: -> Current position.
;             Arg2: -> POINTER, receives the name.
;             Arg3: -> DWORD, receives the name length.
;             Arg4: -> POINTER, receives the type.
;             Arg5: -> DWORD, receives the type length.
; Return:     xax -> Position of the next member or NULL if there are no more members.

CtNextMember proc uses xbx xdi xsi pPos:POINTER, ppName:POINTER, pNameLen:POINTER, \
                                   ppType:POINTER, pTypeLen:POINTER
  mov xsi, pPos
  .while CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB
    add xsi, sizeof(CHR)
  .endw
  .if CHR ptr [xsi] == 0
    xor eax, eax
    ret
  .endif
  mov xbx, xsi                                          ;xbx -> Member
  .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
    add xsi, sizeof(CHR)
  .endw                                                 ;xsi -> Member end

  ;Name up to ":"
  mov xdi, xbx
  .while xdi < xsi && CHR ptr [xdi] != ":"
    add xdi, sizeof(CHR)
  .endw
  mov xax, ppName
  mov [xax], xbx
  mov xax, xdi
  sub xax, xbx
  shr eax, 1
  mov xdx, pNameLen
  mov [xdx], eax

  ;Type behind ":"
  .if xdi < xsi
    add xdi, sizeof(CHR)
  .endif
  .while xdi < xsi && (CHR ptr [xdi] == SPC || CHR ptr [xdi] == TAB)
    add xdi, sizeof(CHR)
  .endw
  mov xax, ppType
  mov [xax], xdi
  mov xax, xsi
  .while xax > xdi
    movzx ecx, CHR ptr [xax - sizeof(CHR)]
    .break .if ecx != SPC && ecx != TAB
    sub xax, sizeof(CHR)
  .endw
  sub xax, xdi
  shr eax, 1
  mov xdx, pTypeLen
  mov [xdx], eax

  mov xax, xsi
  .if CHR ptr [xax] == ","
    add xax, sizeof(CHR)
  .endif
  ret
CtNextMember endp

; ==================================================================================================
; Caret line analysis
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CtInCode
; Purpose:    Check if a char index of a line is code (not in a string or comment).
; Arguments:  Arg1: -> Line characters.
;             Arg2: Char index.
; Return:     eax = TRUE if it is code.

CtInCode proc uses xbx xsi pText:POINTER, dIndex:DWORD
  mov xsi, pText
  xor ebx, ebx                                          ;ebx = quote character
  xor ecx, ecx
  .while ecx < dIndex
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xcx]
    .if ebx != 0
      .if eax == ebx
        xor ebx, ebx
      .endif
    .elseif eax == 22h || eax == 27h
      mov ebx, eax
    .elseif eax == ";"
      xor eax, eax
      ret
    .endif
    inc ecx
  .endw
  xor eax, eax
  .if ebx == 0
    mov eax, TRUE
  .endif
  ret
CtInCode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtIsInvoke
; Purpose:    Check if the word "invoke" or "$invoke" starts at a char index of a line.
; Arguments:  Arg1: -> Line characters.
;             Arg2: Line length.
;             Arg3: Char index.
; Return:     eax = TRUE if it does.

CtIsInvoke proc uses xbx xsi pText:POINTER, dLength:DWORD, dIndex:DWORD
  mov xsi, pText
  mov ebx, dIndex
  lea eax, [ebx + 6]
  .if eax >= dLength                                    ;A separator must follow
    xor eax, eax
    ret
  .endif
  lea xax, [xsi + sizeof(CHR)*xbx]
  invoke CtCompare, xax, $OfsCStr("invoke"), 6, FALSE
  .if eax == FALSE
    ret
  .endif
  movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx + 6*sizeof(CHR)]
  .if !(eax == SPC || eax == TAB || eax == "(")
    xor eax, eax
    ret
  .endif
  .if ebx != 0
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
    .if eax == "$"
      .if ebx > 1
        movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - 2*sizeof(CHR)]
        invoke CtIsIdent, eax
        .if eax != FALSE
          xor eax, eax
          ret
        .endif
      .endif
    .else
      invoke CtIsIdent, eax
      .if eax != FALSE
        xor eax, eax
        ret
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
CtIsInvoke endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtFindInvoke
; Purpose:    Find the invoke statement at the caret.
; Arguments:  Arg1: -> Line characters.
;             Arg2: Line length.
;             Arg3: Caret char index.
;             Arg4: -> DWORD, receives the char index of the API name.
;             Arg5: -> DWORD, receives the length of the API name.
;             Arg6: -> DWORD, receives the argument index at the caret (0 = at the name).
; Return:     eax = TRUE if found.

CtFindInvoke proc uses xbx xdi xsi pText:POINTER, dLength:DWORD, dCaret:DWORD, pBeg:POINTER, \
                                   pLen:POINTER, pArg:POINTER
  local dQuote:DWORD, dCount:DWORD, dInvPos[CT_INVOKE_MAX]:DWORD, dNameBeg:DWORD
  local dParen:DWORD, dAngle:DWORD, dBracket:DWORD, dCommas:DWORD, dClosed:DWORD

  mov xsi, pText
  mov dQuote, 0
  mov dCount, 0

  ;Collect the invoke positions in front of the caret (code only)
  xor ebx, ebx
  .while ebx < dCaret
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
    .if dQuote != 0
      .if eax == dQuote
        mov dQuote, 0
      .endif
    .elseif eax == 22h || eax == 27h
      mov dQuote, eax
    .elseif eax == ";"
      xor eax, eax                                      ;The caret is in a comment
      ret
    .elseif eax == "i" || eax == "I"
      invoke CtIsInvoke, xsi, dLength, ebx
      .if eax != FALSE
        mov ecx, dCount
        .if ecx == CT_INVOKE_MAX                        ;Drop the oldest
          xor edx, edx
          .while edx < CT_INVOKE_MAX - 1
            mov eax, dInvPos[sizeof(DWORD)*xdx + sizeof(DWORD)]
            mov dInvPos[sizeof(DWORD)*xdx], eax
            inc edx
          .endw
          dec ecx
          mov dCount, ecx
        .endif
        mov dInvPos[sizeof(DWORD)*xcx], ebx
        inc dCount
        add ebx, 5                                      ;+1 below
      .endif
    .endif
    inc ebx
  .endw
  .if dQuote != 0 || dCount == 0                        ;The caret is in a string
    xor eax, eax
    ret
  .endif

  ;The innermost open invoke wins
  mov edi, dCount
  .while edi != 0
    dec edi
    mov ebx, dInvPos[sizeof(DWORD)*xdi]
    add ebx, 6
    .while ebx < dLength
      movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
      .break .if eax != SPC && eax != TAB
      inc ebx
    .endw
    .if ebx < dLength && CHR ptr [xsi + sizeof(CHR)*xbx] == "("
      inc ebx
      .while ebx < dLength
        movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
        .break .if eax != SPC && eax != TAB
        inc ebx
      .endw
    .endif
    mov dNameBeg, ebx
    .while ebx < dLength
      movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
      invoke CtIsIdent, eax
      .break .if eax == FALSE
      inc ebx
    .endw
    .continue .if ebx == dNameBeg                       ;No name
    .continue .if ebx >= dCaret                         ;The name is not complete

    ;Arguments up to the caret
    mov edx, ebx
    sub edx, dNameBeg
    mov xax, pLen
    mov [xax], edx
    mov dQuote, 0
    mov dParen, 0
    mov dAngle, 0
    mov dBracket, 0
    mov dCommas, 0
    mov dClosed, FALSE
    .while ebx < dCaret
      movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx]
      .if dQuote != 0
        .if eax == dQuote
          mov dQuote, 0
        .endif
      .elseif eax == 22h || eax == 27h
        mov dQuote, eax
      .elseif eax == "("
        inc dParen
      .elseif eax == ")"
        .if dParen == 0
          mov dClosed, TRUE                             ;$invoke(...) closed
          .break
        .endif
        dec dParen
      .elseif eax == "<"
        inc dAngle
      .elseif eax == ">"
        .if dAngle != 0
          dec dAngle
        .endif
      .elseif eax == "["
        inc dBracket
      .elseif eax == "]"
        .if dBracket != 0
          dec dBracket
        .endif
      .elseif eax == ","
        .if dParen == 0 && dAngle == 0 && dBracket == 0
          inc dCommas
        .endif
      .endif
      inc ebx
    .endw
    .continue .if dClosed != FALSE

    mov xax, pBeg
    m2m DWORD ptr [xax], dNameBeg, ecx
    mov xax, pArg
    m2m DWORD ptr [xax], dCommas, ecx
    mov eax, TRUE
    ret
  .endw
  xor eax, eax
  ret
CtFindInvoke endp

; ==================================================================================================
; Source scanner (state in the CtSc* variables)
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScOutChars
; Purpose:    Append characters to the scan output.
; Arguments:  Arg1: -> Characters.
;             Arg2: Number of characters (-1 = up to the ZTC).
; Return:     Nothing.

CtScOutChars proc uses xdi xsi pChars:POINTER, dCount:DWORD
  mov xdi, CtScOut
  mov xsi, pChars
  mov ecx, dCount
  mov xdx, CtScOutEnd
  .while ecx != 0
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    .if xdi >= xdx
      mov CtScFull, TRUE
      .break
    .endif
    mov CHR ptr [xdi], ax
    add xsi, sizeof(CHR)
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  mov CtScOut, xdi
  ret
CtScOutChars endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScOutChr
; Purpose:    Append a character to the scan output.
; Arguments:  Arg1: Character.
; Return:     Nothing.

CtScOutChr proc dChar:DWORD
  mov xax, CtScOut
  .if xax < CtScOutEnd
    mov ecx, dChar
    mov CHR ptr [xax], cx
    add xax, sizeof(CHR)
    mov CtScOut, xax
  .else
    mov CtScFull, TRUE
  .endif
  ret
CtScOutChr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScOutZ
; Purpose:    Terminate a string of the scan output.
; Arguments:  None.
; Return:     Nothing.
; Note:       CtScOutEnd leaves room for the ZTC.

CtScOutZ proc
  mov xax, CtScOut
  mov CHR ptr [xax], 0
  .if xax < CtScOutEnd
    add xax, sizeof(CHR)
    mov CtScOut, xax
  .else
    mov CtScFull, TRUE
  .endif
  ret
CtScOutZ endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScEntryBegin
; Purpose:    Begin a new entry. The value is appended with CtScOutXxx, CtScEntryEnd closes it.
; Arguments:  Arg1: CTK_xxx.
;             Arg2: -> Key characters.
;             Arg3: Key length.
; Return:     eax = TRUE if the entry was opened.

CtScEntryBegin proc dKind:DWORD, pKey:POINTER, dKeyLen:DWORD
  mov CtScOpen, FALSE
  .if CtScFull != FALSE || dKeyLen == 0
    xor eax, eax
    ret
  .endif
  mov xax, CtScEnt
  .if xax >= CtScEntEnd
    mov CtScFull, TRUE
    xor eax, eax
    ret
  .endif
  m2m CtScKey, CtScOut, xax
  invoke CtScOutChars, pKey, dKeyLen
  invoke CtScOutZ
  m2m CtScVal, CtScOut, xax
  m2m CtScKind, dKind, eax
  mov CtScOpen, TRUE
  mov eax, TRUE
  ret
CtScEntryBegin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScEntryEnd
; Purpose:    Close the open entry and store its CTENTRY.
; Arguments:  None.
; Return:     Nothing.

CtScEntryEnd proc uses xdi
  .if CtScOpen == FALSE
    ret
  .endif
  mov CtScOpen, FALSE
  invoke CtScOutZ
  .if CtScFull != FALSE
    ret
  .endif
  mov xdi, CtScEnt
  mov [xdi].CTENTRY.pNext, NULL
  m2m [xdi].CTENTRY.pKey, CtScKey, xax
  m2m [xdi].CTENTRY.pValue, CtScVal, xax
  m2m [xdi].CTENTRY.dKind, CtScKind, eax
  mov xax, CtScVal
  sub xax, CtScKey
  shr eax, 1
  dec eax                                               ;Without the ZTC
  mov [xdi].CTENTRY.dKeyLen, eax
  invoke CtHash, [xdi].CTENTRY.pKey, eax
  mov [xdi].CTENTRY.dHash, eax
  add xdi, sizeof(CTENTRY)
  mov CtScEnt, xdi
  inc CtScCount
  ret
CtScEntryEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtResolvePath
; Purpose:    Resolve the file name of an include statement.
; Arguments:  Arg1: -> File name characters (may be enclosed in <> or quotes).
;             Arg2: Number of characters.
; Return:     xax -> CtPathFull or NULL (unresolvable or a Windows header).

CtResolvePath proc uses xbx xdi xsi pText:POINTER, dLen:DWORD
  local pLimit:POINTER, pName:POINTER, dNameLen:DWORD, dIndex:DWORD, dRoom:DWORD, pKeyword:POINTER

  ;Trim blanks, <> and quotes
  mov xsi, pText
  mov ebx, dLen
  .while ebx != 0 && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
    add xsi, sizeof(CHR)
    dec ebx
  .endw
  .while ebx != 0
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
    .break .if eax != SPC && eax != TAB
    dec ebx
  .endw
  .if ebx != 0
    movzx eax, CHR ptr [xsi]
    .if eax == "<" || eax == 22h || eax == 27h
      add xsi, sizeof(CHR)
      dec ebx
      .if ebx != 0
        movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
        .if eax == ">" || eax == 22h || eax == 27h
          dec ebx
        .endif
      .endif
    .endif
  .endif
  .if ebx == 0
    xor eax, eax
    ret
  .endif

  ;Expand &PathMacro& and @Environ(VAR)
  lea xdi, CtPathBuf
  lea xax, [xdi + sizeof(CHR)*(CT_PATH_MAX - 8)]
  mov pLimit, xax
  .while ebx != 0
    .if xdi >= pLimit
      jmp @@Fail
    .endif
    movzx eax, CHR ptr [xsi]
    .if eax == "$"                                      ;Macro variable ($$Name)
      jmp @@Fail
    .elseif eax == "&"
      add xsi, sizeof(CHR)
      dec ebx
      mov pName, xsi
      xor ecx, ecx
      .while ecx < ebx && CHR ptr [xsi + sizeof(CHR)*xcx] != "&"
        inc ecx
      .endw
      .if ecx >= ebx
        jmp @@Fail
      .endif
      mov dNameLen, ecx
      lea xsi, [xsi + sizeof(CHR)*xcx + sizeof(CHR)]    ;Behind the closing "&"
      sub ebx, ecx
      dec ebx
      .if CtScOaPath == NULL
        jmp @@Fail
      .endif
      mov dIndex, 0
      .while TRUE
        mov eax, dIndex
        .if eax >= CT_PATH_MACROS
          jmp @@Fail                                    ;Unknown macro (e.g. &LibPath&)
        .endif
        shl eax, 1
        lea xcx, CtPathMacros
        mov xdx, [xcx + sizeof(POINTER)*xax]
        mov pKeyword, xdx
        invoke CtKw, pName, dNameLen, pKeyword
        .break .if eax != FALSE
        inc dIndex
      .endw
      mov xax, pLimit
      sub xax, xdi
      shr eax, 1
      mov dRoom, eax
      mov eax, dIndex
      shl eax, 1
      lea xdx, CtPathMacros
      mov xax, [xdx + sizeof(POINTER)*xax + sizeof(POINTER)]
      mov pName, xax                                    ;-> Subfolder
      invoke StrLength, CtScOaPath
      mov dNameLen, eax
      invoke StrLength, pName
      add eax, dNameLen
      .if eax >= dRoom
        jmp @@Fail
      .endif
      mov CHR ptr [xdi], 0
      invoke lstrcat, xdi, CtScOaPath
      invoke lstrcat, xdi, pName
      invoke StrLength, xdi
      mov ecx, eax                                      ;Zero extended
      lea xdi, [xdi + sizeof(CHR)*xcx]
    .elseif eax == "@"
      .if ebx > 9
        invoke CtCompare, xsi, $OfsCStr("@Environ("), 9, FALSE
      .else
        xor eax, eax
      .endif
      .if eax == FALSE
        jmp @@Fail
      .endif
      add xsi, 9*sizeof(CHR)
      sub ebx, 9
      xor ecx, ecx
      .while ecx < ebx && CHR ptr [xsi + sizeof(CHR)*xcx] != ")"
        inc ecx
      .endw
      .if ecx >= ebx || ecx >= CT_PATH_MAX - 1
        jmp @@Fail
      .endif
      ;Variable name => CtTmp
      mov dNameLen, ecx
      inc ecx
      mov dRoom, ecx                                    ;Name + ZTC
      invoke lstrcpyn, addr CtTmp, xsi, dRoom
      mov ecx, dNameLen
      lea xsi, [xsi + sizeof(CHR)*xcx + sizeof(CHR)]    ;Behind ")"
      sub ebx, ecx
      dec ebx
      mov xax, pLimit
      sub xax, xdi
      shr eax, 1
      mov dRoom, eax
      invoke GetEnvironmentVariable, addr CtTmp, xdi, dRoom
      .if eax == 0 || eax >= dRoom
        jmp @@Fail
      .endif
      mov ecx, eax                                      ;Zero extended
      lea xdi, [xdi + sizeof(CHR)*xcx]
    .else
      ;Collapse "\\" (not at the beginning: UNC names)
      lea xcx, CtPathBuf
      add xcx, 2*sizeof(CHR)
      .if eax == "\" && xdi > xcx && CHR ptr [xdi - sizeof(CHR)] == "\"
        ;Skip
      .else
        mov CHR ptr [xdi], ax
        add xdi, sizeof(CHR)
      .endif
      add xsi, sizeof(CHR)
      dec ebx
    .endif
  .endw
  mov CHR ptr [xdi], 0

  ;%VAR%
  invoke StrLScan, addr CtPathBuf, "%"
  .if xax != NULL
    invoke ExpandEnvironmentStrings, addr CtPathBuf, addr CtTmp, CT_PATH_MAX
    .if eax == 0 || eax > CT_PATH_MAX
      jmp @@Fail
    .endif
    invoke lstrcpy, addr CtPathBuf, addr CtTmp
  .endif

  ;Relative => folder of the including file
  lea xsi, CtPathBuf
  movzx eax, CHR ptr [xsi]
  movzx ecx, CHR ptr [xsi + sizeof(CHR)]
  .if !(ecx == ":" || eax == "\" || eax == "/")
    invoke StrLength, addr CtScDir
    mov ebx, eax
    invoke StrLength, addr CtPathBuf
    add eax, ebx
    .if eax >= CT_PATH_MAX - 1
      jmp @@Fail
    .endif
    invoke lstrcpy, addr CtTmp, addr CtScDir
    invoke lstrcat, addr CtTmp, addr CtPathBuf
    lea xsi, CtTmp
  .endif
  invoke GetFullPathName, xsi, CT_PATH_MAX, addr CtPathFull, NULL
  .if eax == 0 || eax >= CT_PATH_MAX
    jmp @@Fail
  .endif

  ;Windows headers are covered by the lists
  invoke StrLength, addr CtWinPrefix
  .if eax != 0
    mov ebx, eax
    invoke StrLength, addr CtPathFull
    .if eax > ebx
      invoke CtCompare, addr CtPathFull, addr CtWinPrefix, ebx, FALSE
      .if eax != FALSE
        jmp @@Fail
      .endif
    .endif
  .endif
  lea xax, CtPathFull
  ret

@@Fail:
  xor eax, eax
  ret
CtResolvePath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScAddInclude
; Purpose:    Store an included file.
; Arguments:  Arg1: -> Full file name.
; Return:     Nothing.

CtScAddInclude proc pFullName:PSTRING
  invoke StrLength, pFullName
  invoke CtScEntryBegin, CTK_INCLUDE, pFullName, eax
  invoke CtScEntryEnd
  ret
CtScAddInclude endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScObjects
; Purpose:    Store the files included by MakeObjects/LoadObjects/VirtualObjects.
; Arguments:  Arg1: -> Comma separated object list.
; Return:     Nothing.

CtScObjects proc uses xbx xdi xsi pList:POINTER
  local pName:POINTER, dLen:DWORD

  mov xsi, pList
  .while TRUE
    invoke CtSkipBlanks, xsi
    mov xsi, xax
    .break .if CHR ptr [xsi] == 0
    mov pName, xsi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
      add xsi, sizeof(CHR)
    .endw
    mov xax, xsi
    .while xax > pName
      movzx ecx, CHR ptr [xax - sizeof(CHR)]
      .break .if ecx != SPC && ecx != TAB
      sub xax, sizeof(CHR)
    .endw
    sub xax, pName
    shr eax, 1
    mov dLen, eax
    .if eax != 0 && eax < CT_PATH_MAX - 32
      ;Name with a path => "Name.inc", otherwise "&ObjPath&Name.inc"
      lea xdi, CtObjName
      mov CHR ptr [xdi], 0
      xor ecx, ecx
      mov xdx, pName
      mov ebx, FALSE
      .while ecx < dLen
        .if CHR ptr [xdx + sizeof(CHR)*xcx] == "\"
          mov ebx, TRUE
        .endif
        inc ecx
      .endw
      .if ebx == FALSE
        invoke lstrcpy, xdi, $OfsCStr("&ObjPath&")
      .endif
      invoke StrLength, xdi
      mov ecx, eax
      lea xdi, [xdi + sizeof(CHR)*xcx]
      xor ecx, ecx
      mov xdx, pName
      .while ecx < dLen
        mov ax, CHR ptr [xdx + sizeof(CHR)*xcx]
        mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
        inc ecx
      .endw
      mov CHR ptr [xdi + sizeof(CHR)*xcx], 0
      invoke lstrcat, addr CtObjName, $OfsCStr(".inc")
      invoke StrLength, addr CtObjName
      invoke CtResolvePath, addr CtObjName, eax
      .if xax != NULL
        invoke CtScAddInclude, xax
      .endif
    .endif
    .break .if CHR ptr [xsi] == 0
    add xsi, sizeof(CHR)                                ;Skip ","
  .endw
  ret
CtScObjects endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtLvlPut
; Purpose:    Append characters to the member list of a struct block.
; Arguments:  Arg1: Block level.
;             Arg2: -> Characters.
;             Arg3: Number of characters (-1 = up to the ZTC).
; Return:     Nothing.

CtLvlPut proc uses xbx xdi xsi dLevel:DWORD, pChars:POINTER, dCount:DWORD
  mov eax, dLevel
  mov ecx, CT_LVL_CHARS*sizeof(CHR)
  mul ecx
  lea xdi, CtLvlMem
  add xdi, xax                                          ;xdi -> Block buffer
  mov ebx, dLevel
  lea xcx, CtLvlLen
  mov edx, [xcx + sizeof(DWORD)*xbx]                    ;edx = Length
  mov xsi, pChars
  mov ecx, dCount
  .while ecx != 0 && edx < CT_LVL_CHARS - 2
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    mov CHR ptr [xdi + sizeof(CHR)*xdx], ax
    add xsi, sizeof(CHR)
    inc edx
    dec ecx
  .endw
  lea xcx, CtLvlLen
  mov [xcx + sizeof(DWORD)*xbx], edx
  ret
CtLvlPut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScMemberAdd
; Purpose:    Add "name:type[dim]" to the member list of the current struct block.
; Arguments:  Arg1: -> Name.
;             Arg2: Name length.
;             Arg3: -> Type.
;             Arg4: Type length.
;             Arg5: -> Array dimension or NULL.
;             Arg6: Dimension length.
; Return:     Nothing.

CtScMemberAdd proc uses xbx pName:POINTER, dNameLen:DWORD, pType:POINTER, dTypeLen:DWORD, \
                                 pDim:POINTER, dDimLen:DWORD
  mov ebx, CtScLvl
  .if ebx == 0 || ebx > CT_LVL_MAX
    ret
  .endif
  dec ebx                                               ;ebx = Level
  lea xcx, CtLvlLen
  .if DWORD ptr [xcx + sizeof(DWORD)*xbx] != 0
    invoke CtLvlPut, ebx, $OfsCStr(", "), -1
  .endif
  invoke CtLvlPut, ebx, pName, dNameLen
  invoke CtLvlPut, ebx, $OfsCStr(":"), -1
  invoke CtLvlPut, ebx, pType, dTypeLen
  .if pDim != NULL && dDimLen != 0
    invoke CtLvlPut, ebx, $OfsCStr("["), -1
    invoke CtLvlPut, ebx, pDim, dDimLen
    invoke CtLvlPut, ebx, $OfsCStr("]"), -1
  .endif
  ret
CtScMemberAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScStructBegin
; Purpose:    Open a struct or union block.
; Arguments:  Arg1: -> Name.
;             Arg2: Name length.
;             Arg3: TRUE = union.
; Return:     Nothing.

CtScStructBegin proc uses xbx xdi xsi pName:POINTER, dNameLen:DWORD, dUnion:DWORD
  mov ebx, CtScLvl
  .if ebx < CT_LVL_MAX
    mov eax, ebx
    mov ecx, CT_NAME_MAX*sizeof(CHR)
    mul ecx
    lea xdi, CtLvlName
    add xdi, xax
    mov xsi, pName
    mov ecx, dNameLen
    .if ecx > CT_NAME_MAX - 1
      mov ecx, CT_NAME_MAX - 1
    .endif
    lea xdx, CtLvlNameLen
    mov [xdx + sizeof(DWORD)*xbx], ecx
    xor edx, edx
    .while edx < ecx
      mov ax, CHR ptr [xsi + sizeof(CHR)*xdx]
      mov CHR ptr [xdi + sizeof(CHR)*xdx], ax
      inc edx
    .endw
    lea xdx, CtLvlLen
    mov DWORD ptr [xdx + sizeof(DWORD)*xbx], 0
    lea xdx, CtLvlAnon
    mov DWORD ptr [xdx + sizeof(DWORD)*xbx], 0
    lea xdx, CtLvlUnion
    m2m DWORD ptr [xdx + sizeof(DWORD)*xbx], dUnion, eax
  .endif
  inc CtScLvl
  ret
CtScStructBegin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScStructAnon
; Purpose:    Open an anonymous nested struct or union block ("?1", "?2", ...).
; Arguments:  Arg1: TRUE = union.
; Return:     Nothing.

CtScStructAnon proc uses xbx dUnion:DWORD
  local cName[16]:CHR

  mov ebx, CtScLvl
  xor eax, eax
  .if ebx != 0 && ebx <= CT_LVL_MAX
    dec ebx
    lea xcx, CtLvlAnon
    inc DWORD ptr [xcx + sizeof(DWORD)*xbx]
    mov eax, [xcx + sizeof(DWORD)*xbx]
  .endif
  ;"?" + decimal number (< 10000)
  mov cName[0], "?"
  mov ebx, 1                                            ;ebx = Name length
  .if eax >= 1000
    xor edx, edx
    mov ecx, 1000
    div ecx
    add eax, "0"
    lea xcx, cName
    mov CHR ptr [xcx + sizeof(CHR)*xbx], ax
    inc ebx
    mov eax, edx
  .endif
  .if eax >= 100 || ebx > 1
    xor edx, edx
    mov ecx, 100
    div ecx
    add eax, "0"
    lea xcx, cName
    mov CHR ptr [xcx + sizeof(CHR)*xbx], ax
    inc ebx
    mov eax, edx
  .endif
  .if eax >= 10 || ebx > 1
    xor edx, edx
    mov ecx, 10
    div ecx
    add eax, "0"
    lea xcx, cName
    mov CHR ptr [xcx + sizeof(CHR)*xbx], ax
    inc ebx
    mov eax, edx
  .endif
  add eax, "0"
  lea xcx, cName
  mov CHR ptr [xcx + sizeof(CHR)*xbx], ax
  inc ebx
  invoke CtScStructBegin, addr cName, ebx, dUnion
  ret
CtScStructAnon endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScStructEnd
; Purpose:    Close the current struct block: store its entry ("Parent.Name" key) and add it as
;             member to the parent block.
; Arguments:  None.
; Return:     Nothing.

CtScStructEnd proc uses xbx xdi xsi
  local dKeyLen:DWORD, dLevel:DWORD

  .if CtScLvl == 0
    ret
  .endif
  dec CtScLvl
  mov eax, CtScLvl
  .if eax >= CT_LVL_MAX
    ret
  .endif
  mov dLevel, eax

  ;Key: names of the levels 0..dLevel joined with "."
  lea xdi, CtTmp
  mov dKeyLen, 0
  xor ebx, ebx
  .while ebx <= dLevel
    .if ebx != 0
      mov eax, dKeyLen
      mov CHR ptr [xdi + sizeof(CHR)*xax], "."
      inc dKeyLen
    .endif
    mov eax, ebx
    mov ecx, CT_NAME_MAX*sizeof(CHR)
    mul ecx
    lea xsi, CtLvlName
    add xsi, xax
    lea xcx, CtLvlNameLen
    mov ecx, [xcx + sizeof(DWORD)*xbx]
    mov eax, dKeyLen
    lea xdx, [xdi + sizeof(CHR)*xax]                    ;xdx -> Destination
    .while ecx != 0
      .break .if dKeyLen >= CT_PATH_MAX - 2
      mov ax, CHR ptr [xsi]
      mov CHR ptr [xdx], ax
      add xsi, sizeof(CHR)
      add xdx, sizeof(CHR)
      inc dKeyLen
      dec ecx
    .endw
    inc ebx
  .endw

  ;Entry "Key=struct: members" or "Key=union: members"
  invoke CtScEntryBegin, CTK_STRUCT, addr CtTmp, dKeyLen
  mov ebx, dLevel
  lea xcx, CtLvlUnion
  .if DWORD ptr [xcx + sizeof(DWORD)*xbx] != FALSE
    invoke CtScOutChars, $OfsCStr("union:"), -1
  .else
    invoke CtScOutChars, $OfsCStr("struct:"), -1
  .endif
  lea xcx, CtLvlLen
  mov eax, [xcx + sizeof(DWORD)*xbx]
  .if eax != 0
    invoke CtScOutChr, SPC
    mov eax, dLevel
    mov ecx, CT_LVL_CHARS*sizeof(CHR)
    mul ecx
    lea xsi, CtLvlMem
    add xsi, xax
    mov ebx, dLevel
    lea xcx, CtLvlLen
    mov ebx, [xcx + sizeof(DWORD)*xbx]
    invoke CtScOutChars, xsi, ebx
  .endif
  invoke CtScEntryEnd

  ;Member of the parent block
  .if dLevel != 0
    mov eax, dLevel
    mov ecx, CT_NAME_MAX*sizeof(CHR)
    mul ecx
    lea xsi, CtLvlName
    add xsi, xax
    mov ebx, dLevel
    lea xcx, CtLvlNameLen
    mov edi, [xcx + sizeof(DWORD)*xbx]
    lea xcx, CtLvlUnion
    .if DWORD ptr [xcx + sizeof(DWORD)*xbx] != FALSE
      invoke CtScMemberAdd, xsi, edi, $OfsCStr("union"), 5, NULL, 0
    .else
      invoke CtScMemberAdd, xsi, edi, $OfsCStr("struct"), 6, NULL, 0
    .endif
  .endif
  ret
CtScStructEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScStructLine
; Purpose:    Process a line inside a struct block.
; Arguments:  Arg1: -> 1st token.
;             Arg2: 1st token length.
;             Arg3: -> 2nd token.
;             Arg4: 2nd token length.
;             Arg5: -> Rest of the line behind the 2nd token.
; Return:     Nothing.

CtScStructLine proc uses xbx xdi xsi pT1:POINTER, dT1:DWORD, pT2:POINTER, dT2:DWORD, pRest:POINTER
  local pPrev:POINTER, dPrevLen:DWORD, pDim:POINTER, dDimLen:DWORD

  invoke CtKw, pT1, dT1, $OfsCStr("ends")
  .if eax == FALSE
    invoke CtKw, pT2, dT2, $OfsCStr("ends")
  .endif
  .if eax != FALSE
    invoke CtScStructEnd
    ret
  .endif
  invoke CtStructKw, pT1, dT1                           ;Anonymous nested block
  .if eax != 0
    dec eax
    invoke CtScStructAnon, eax
    ret
  .endif
  invoke CtStructKw, pT2, dT2                           ;Named nested block
  .if eax != 0
    dec eax
    invoke CtScStructBegin, pT1, dT1, eax
    ret
  .endif
  .if dT2 == 0                                          ;No member (align, org, ...)
    ret
  .endif

  ;Member: name type [count dup (?)]
  mov pDim, NULL
  mov dDimLen, 0
  mov pPrev, NULL
  mov dPrevLen, 0
  mov xsi, pRest
  .while TRUE
    invoke CtSkipBlanks, xsi
    mov xsi, xax
    .break .if CHR ptr [xsi] == 0
    xor ecx, ecx
    .while TRUE
      movzx eax, CHR ptr [xsi + sizeof(CHR)*xcx]
      .break .if eax == 0 || eax == SPC || eax == TAB
      inc ecx
    .endw
    mov ebx, ecx                                        ;ebx = Run length
    .if ebx >= 3 && pPrev != NULL
      invoke CtCompare, xsi, $OfsCStr("dup"), 3, FALSE
      .if eax != FALSE
        movzx eax, CHR ptr [xsi + 3*sizeof(CHR)]
        .if eax == 0 || eax == SPC || eax == TAB || eax == "("
          m2m pDim, pPrev, xax
          m2m dDimLen, dPrevLen, eax
          .break
        .endif
      .endif
    .endif
    mov pPrev, xsi
    mov dPrevLen, ebx
    lea xsi, [xsi + sizeof(CHR)*xbx]
  .endw
  invoke CtScMemberAdd, pT1, dT1, pT2, dT2, pDim, dDimLen
  ret
CtScStructLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScParamOut
; Purpose:    Write one argument of a proc or proto: the name or, without a name, the type.
; Arguments:  Arg1: -> Argument beginning.
;             Arg2: -> Argument end.
; Return:     Nothing.

CtScParamOut proc uses xbx xdi xsi pBeg:POINTER, pEnd:POINTER
  mov xsi, pBeg
  mov xdi, pEnd
  .while xsi < xdi && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
    add xsi, sizeof(CHR)
  .endw
  .while xdi > xsi
    movzx eax, CHR ptr [xdi - sizeof(CHR)]
    .break .if eax != SPC && eax != TAB
    sub xdi, sizeof(CHR)
  .endw
  .if xsi >= xdi
    ret
  .endif
  ;":"
  mov xbx, xsi
  .while xbx < xdi && CHR ptr [xbx] != ":"
    add xbx, sizeof(CHR)
  .endw
  .if xbx > xsi
    ;Name (trailing blanks removed)
    mov xdi, xbx
    .while xdi > xsi
      movzx eax, CHR ptr [xdi - sizeof(CHR)]
      .break .if eax != SPC && eax != TAB
      sub xdi, sizeof(CHR)
    .endw
  .elseif xbx < xdi
    ;No name => type
    lea xsi, [xbx + sizeof(CHR)]
    .while xsi < xdi && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
      add xsi, sizeof(CHR)
    .endw
  .endif
  .if xsi >= xdi
    ret
  .endif
  .if CtScParams != 0
    invoke CtScOutChars, $OfsCStr(", "), -1
  .endif
  inc CtScParams
  mov xax, xdi
  sub xax, xsi
  shr eax, 1
  invoke CtScOutChars, xsi, eax
  ret
CtScParamOut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScProc
; Purpose:    Store a proc or proto with its argument names.
; Arguments:  Arg1: -> Name.
;             Arg2: Name length.
;             Arg3: -> Rest of the line behind "proc"/"proto".
;             Arg4: CTK_API or CTK_PROTO.
; Return:     Nothing.

CtScProc proc uses xbx xdi xsi pName:POINTER, dNameLen:DWORD, pRest:POINTER, dKind:DWORD
  local pSegEnd:POINTER, pParam:POINTER

  invoke CtScEntryBegin, dKind, pName, dNameLen
  .if eax == FALSE
    ret
  .endif
  mov CtScParams, 0

  ;1st segment (up to ","): attributes, "uses" registers and the 1st argument. The 1st argument
  ;  is the last token that contains a ":" (FRAME:Handler excluded).
  mov xsi, pRest
  mov xdi, xsi
  .while CHR ptr [xdi] != 0 && CHR ptr [xdi] != ","
    add xdi, sizeof(CHR)
  .endw
  mov pSegEnd, xdi
  mov pParam, NULL
  .while xsi < xdi
    .while xsi < xdi && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
      add xsi, sizeof(CHR)
    .endw
    .break .if xsi >= xdi
    mov xbx, xsi                                        ;xbx -> Token
    xor ecx, ecx                                        ;ecx = ":" found
    .while xsi < xdi && CHR ptr [xsi] != SPC && CHR ptr [xsi] != TAB
      .if CHR ptr [xsi] == ":"
        mov ecx, TRUE
      .endif
      add xsi, sizeof(CHR)
    .endw
    .if ecx != FALSE
      invoke CtCompare, xbx, $OfsCStr("frame"), 5, FALSE
      .if eax == FALSE
        mov pParam, xbx
      .endif
    .endif
  .endw
  .if pParam != NULL
    invoke CtScParamOut, pParam, pSegEnd
  .endif

  ;Further segments
  mov xsi, pSegEnd
  .while CHR ptr [xsi] == ","
    add xsi, sizeof(CHR)
    mov xbx, xsi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
      add xsi, sizeof(CHR)
    .endw
    invoke CtScParamOut, xbx, xsi
  .endw
  invoke CtScEntryEnd
  ret
CtScProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScEqu
; Purpose:    Store "Name equ|textequ [<]X[>]" as synonym if X is a single identifier.
; Arguments:  Arg1: -> Name.
;             Arg2: Name length.
;             Arg3: -> Rest of the line behind "equ"/"textequ".
; Return:     Nothing.

CtScEqu proc uses xbx xdi xsi pName:POINTER, dNameLen:DWORD, pRest:POINTER
  mov xsi, pRest
  invoke StrLength, xsi
  mov ecx, eax
  lea xdi, [xsi + sizeof(CHR)*xcx]                      ;xdi -> End
  .if CHR ptr [xsi] == "<"
    add xsi, sizeof(CHR)
    .while xdi > xsi && CHR ptr [xdi - sizeof(CHR)] != ">"
      sub xdi, sizeof(CHR)
    .endw
    .if xdi <= xsi
      ret
    .endif
    sub xdi, sizeof(CHR)                                ;Without ">"
  .endif
  .while xsi < xdi && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
    add xsi, sizeof(CHR)
  .endw
  .while xdi > xsi
    movzx eax, CHR ptr [xdi - sizeof(CHR)]
    .break .if eax != SPC && eax != TAB
    sub xdi, sizeof(CHR)
  .endw
  mov xbx, xdi
  sub xbx, xsi
  shr ebx, 1                                            ;ebx = Length
  .if ebx == 0
    ret
  .endif
  movzx eax, CHR ptr [xsi]
  .if eax >= "0" && eax <= "9"                          ;Number
    ret
  .endif
  invoke CtIdentLen, xsi
  .if eax != ebx                                        ;Not a single identifier
    ret
  .endif
  .if ebx == dNameLen
    invoke CtCompare, xsi, pName, ebx, TRUE
    .if eax != FALSE                                    ;Itself
      ret
    .endif
  .endif
  invoke CtScEntryBegin, CTK_SYN, pName, dNameLen
  .if eax != FALSE
    invoke CtScOutChars, xsi, ebx
    invoke CtScEntryEnd
  .endif
  ret
CtScEqu endp

; --------------------------------------------------------------------------------------------------
; ObjAsm objects (scanner)
;   Object Name, ID, Parent               => CTK_OBJECT  key Name,        value "Parent"
;   xxxMethod Name, Type, Type (in Object) => CTK_OBJMTD  key Name.Method, value "k, Type, Type"
;                                             k: s static, v virtual, d dynamic, r redefined,
;                                                a abstract, i interface, e event
;   Method Class.Name, uses ..., a:T, b:T  => CTK_OBJIMP  key Class.Name,  value "a:T, b:T"

.data?
CtScObjName         CHR       CT_NAME_MAX dup (?)       ;Object of the open declaration
CtScObjLen          DWORD     ?                         ;0 = outside Object ... ObjectEnd
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScTrimOut
; Purpose:    Write characters without leading and trailing blanks.
; Arguments:  Arg1: -> Beginning.
;             Arg2: -> End (exclusive).
; Return:     eax = Number of written characters.

CtScTrimOut proc uses xdi xsi pBeg:POINTER, pEnd:POINTER
  local dCount:DWORD

  mov xsi, pBeg
  mov xdi, pEnd
  .while xsi < xdi && (CHR ptr [xsi] == SPC || CHR ptr [xsi] == TAB)
    add xsi, sizeof(CHR)
  .endw
  .while xdi > xsi
    movzx eax, CHR ptr [xdi - sizeof(CHR)]
    .break .if eax != SPC && eax != TAB
    sub xdi, sizeof(CHR)
  .endw
  mov xax, xdi
  sub xax, xsi
  shr eax, 1
  mov dCount, eax
  .if eax != 0
    invoke CtScOutChars, xsi, dCount
  .endif
  mov eax, dCount
  ret
CtScTrimOut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScObjKind
; Purpose:    Get the kind letter of a method declaration keyword.
; Arguments:  Arg1: -> Keyword.
;             Arg2: Keyword length.
; Return:     eax = Kind letter or 0.

CtScObjKind proc pTok:POINTER, dLen:DWORD
  invoke CtKw, pTok, dLen, $OfsCStr("StaticMethod")
  .if eax != FALSE
    mov eax, "s"
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("VirtualMethod")
  .if eax != FALSE
    mov eax, "v"
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("DynamicMethod")
  .if eax != FALSE
    mov eax, "d"
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("RedefineMethod")
  .if eax != FALSE
    mov eax, "r"
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("VirtualAbstract")
  .if eax == FALSE
    invoke CtKw, pTok, dLen, $OfsCStr("DynamicAbstract")
  .endif
  .if eax != FALSE
    mov eax, "a"
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("InterfaceMethod")
  .if eax != FALSE
    mov eax, "i"
    ret
  .endif
  invoke CtKw, pTok, dLen, $OfsCStr("StaticEvent")
  .if eax == FALSE
    invoke CtKw, pTok, dLen, $OfsCStr("VirtualEvent")
  .endif
  .if eax == FALSE
    invoke CtKw, pTok, dLen, $OfsCStr("DynamicEvent")
  .endif
  .if eax != FALSE
    mov eax, "e"
    ret
  .endif
  xor eax, eax
  ret
CtScObjKind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScObject
; Purpose:    Store "Object Name, ID, Parent" and open the declaration.
; Arguments:  Arg1: -> Text behind "Object".
; Return:     Nothing.

CtScObject proc uses xbx xdi xsi pAfter:POINTER
  local dLen:DWORD, pParent:POINTER, dParentLen:DWORD

  mov CtScObjLen, 0
  mov xsi, pAfter
  invoke CtIdentLen, xsi
  .if eax == 0 || eax >= CT_NAME_MAX
    ret
  .endif
  mov dLen, eax
  mov ecx, eax
  lea xdi, CtScObjName
  push xsi
  rep movsw
  pop xsi
  m2m CtScObjLen, dLen, eax

  ;Parent: 3rd field
  mov pParent, NULL
  mov dParentLen, 0
  mov xbx, xsi
  xor ecx, ecx                                          ;ecx = Commas
  .while CHR ptr [xbx] != 0
    .if CHR ptr [xbx] == ","
      inc ecx
      .break .if ecx == 2
    .endif
    add xbx, sizeof(CHR)
  .endw
  .if ecx == 2
    add xbx, sizeof(CHR)
    invoke CtSkipBlanks, xbx
    mov pParent, xax
    invoke CtIdentLen, pParent
    mov dParentLen, eax
  .endif
  invoke CtScEntryBegin, CTK_OBJECT, xsi, dLen
  .if eax != FALSE
    .if dParentLen != 0
      invoke CtScOutChars, pParent, dParentLen
    .endif
    invoke CtScEntryEnd
  .endif
  ret
CtScObject endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScObjMethod
; Purpose:    Store a method declaration of the open Object.
; Arguments:  Arg1: Kind letter.
;             Arg2: -> Text behind the keyword ("Name, Type, Type").
; Return:     Nothing.

CtScObjMethod proc uses xbx xdi xsi dKind:DWORD, pAfter:POINTER
  local dLen:DWORD, dKeyLen:DWORD, cKey[2*CT_NAME_MAX + 2]:CHR

  mov xsi, pAfter
  invoke CtIdentLen, xsi
  .if eax == 0 || eax >= CT_NAME_MAX
    ret
  .endif
  mov dLen, eax
  lea xdi, cKey
  push xsi
  lea xsi, CtScObjName
  mov ecx, CtScObjLen
  rep movsw
  mov CHR ptr [xdi], "."
  add xdi, sizeof(CHR)
  pop xsi
  mov ecx, dLen
  push xsi
  rep movsw
  pop xsi
  mov eax, CtScObjLen
  add eax, dLen
  inc eax
  mov dKeyLen, eax
  invoke CtScEntryBegin, CTK_OBJMTD, addr cKey, dKeyLen
  .if eax == FALSE
    ret
  .endif
  invoke CtScOutChr, dKind
  ;Argument types
  mov eax, dLen
  lea xsi, [xsi + sizeof(CHR)*xax]
  .while CHR ptr [xsi] != 0
    .if CHR ptr [xsi] == ","
      add xsi, sizeof(CHR)
      mov xbx, xsi
      .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
        add xsi, sizeof(CHR)
      .endw
      invoke CtScOutChars, $OfsCStr(", "), -1
      invoke CtScTrimOut, xbx, xsi
    .else
      add xsi, sizeof(CHR)
    .endif
  .endw
  invoke CtScEntryEnd
  ret
CtScObjMethod endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScMethodImpl
; Purpose:    Store the argument names and types of "Method Class.Name, uses ..., a:T, b:T".
; Arguments:  Arg1: -> Text behind "Method".
; Return:     Nothing.

CtScMethodImpl proc uses xbx xdi xsi pAfter:POINTER
  local dLen:DWORD, pColon:POINTER

  mov xsi, pAfter
  invoke CtIdentLen, xsi
  .if eax == 0
    ret
  .endif
  mov ecx, eax
  .if CHR ptr [xsi + sizeof(CHR)*xcx] != "."
    ret
  .endif
  inc ecx
  lea xax, [xsi + sizeof(CHR)*xcx]
  mov dLen, ecx
  invoke CtIdentLen, xax
  .if eax == 0
    ret
  .endif
  add dLen, eax
  invoke CtScEntryBegin, CTK_OBJIMP, xsi, dLen
  .if eax == FALSE
    ret
  .endif
  mov CtScParams, 0
  mov eax, dLen
  lea xsi, [xsi + sizeof(CHR)*xax]
  .while CHR ptr [xsi] != 0
    .if CHR ptr [xsi] == ","
      add xsi, sizeof(CHR)
      mov xbx, xsi
      mov pColon, NULL
      .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
        .if CHR ptr [xsi] == ":" && pColon == NULL
          mov pColon, xsi
        .endif
        add xsi, sizeof(CHR)
      .endw
      .if pColon != NULL                                ;"name:type" (not "uses ...")
        .if CtScParams != 0
          invoke CtScOutChars, $OfsCStr(", "), -1
        .endif
        inc CtScParams
        invoke CtScTrimOut, xbx, pColon
        invoke CtScOutChr, ":"
        mov xax, pColon
        add xax, sizeof(CHR)
        invoke CtScTrimOut, xax, xsi
      .endif
    .else
      add xsi, sizeof(CHR)
    .endif
  .endw
  invoke CtScEntryEnd
  ret
CtScMethodImpl endp

; --------------------------------------------------------------------------------------------------
; Scan progress: a Refresh that takes longer than CT_SCAN_BUSY_MS (typically the first scan of a
; solution) shows the busy curtain with "Scanning..." and can be aborted with <ESC>. The files
; scanned so far are kept; a later Refresh continues with the remaining ones.

CT_SCAN_BUSY_MS     equ   300                           ;Delay before the curtain is shown

.data?
CtScanStart         DWORD     ?                         ;GetTickCount at the Refresh start
CtScanBusy          DWORD     ?                         ;The curtain was shown by the Refresh
CtScanAbort         DWORD     ?                         ;<ESC> was pressed
CtScanTick          DWORD     ?                         ;Last <ESC> check
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScanProgress
; Purpose:    Called before a file is scanned: show the curtain after CT_SCAN_BUSY_MS and check
;             <ESC> while it is shown.
; Arguments:  None.
; Return:     eax = TRUE if the Refresh must be aborted.

CtScanProgress proc
  local cText[128]:CHR, dPID:DWORD, KeyMsg:MSG

  .if CtScanAbort != FALSE
    mov eax, TRUE
    ret
  .endif
  invoke GetTickCount
  .if CtScanBusy == FALSE
    sub eax, CtScanStart
    .if eax >= CT_SCAN_BUSY_MS
      lea xcx, $ObjTmpl(Application)
      .if [xcx].$Obj(Application).dFrameFreeze == 0     ;Not inside another busy phase
        invoke AppStrLoad, MSG_CT_SCANNING, addr cText, lengthof cText
        invoke AppCurtainSetText, addr cText
        invoke AppFreeze, addr $ObjTmpl(Application)
        mov CtScanBusy, TRUE
        invoke GetTickCount
        mov CtScanTick, eax
      .endif
    .endif
  .else
    mov ecx, eax
    sub ecx, CtScanTick
    .if ecx >= 30
      mov CtScanTick, eax
      invoke GetAsyncKeyState, VK_ESCAPE
      .ifBitSet eax, BIT15
        mov dPID, 0
        invoke GetForegroundWindow
        .if xax != 0
          mov xcx, xax
          invoke GetWindowThreadProcessId, xcx, addr dPID
        .endif
        invoke GetCurrentProcessId
        .if eax == dPID
          mov CtScanAbort, TRUE
          .while TRUE                                   ;Remove the pending key messages
            invoke PeekMessage, addr KeyMsg, 0, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE
            .break .if eax == 0
          .endw
        .endif
      .endif
    .endif
  .endif
  mov eax, CtScanAbort
  ret
CtScanProgress endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScReadLine
; Purpose:    Read the next logical source line into CtLine. Comments are removed and lines
;             ending with "\" are joined.
; Arguments:  None.
; Return:     eax = TRUE if a line was read, FALSE at the end of the source.

CtScReadLine proc uses xbx xdi xsi
  local dQuote:DWORD, dComment:DWORD

  mov xsi, CtScSrc
  .if CHR ptr [xsi] == 0
    xor eax, eax
    ret
  .endif
  lea xdi, CtLine
  lea xbx, CtLine
  add xbx, sizeof(CHR)*(CT_LINE_MAX - 4)                ;Limit
  .while TRUE
    mov dQuote, 0
    mov dComment, FALSE
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0 || eax == CR || eax == LF
      add xsi, sizeof(CHR)
      .continue .if dComment != FALSE
      .if dQuote != 0
        .if eax == dQuote
          mov dQuote, 0
        .endif
      .elseif eax == 22h || eax == 27h
        mov dQuote, eax
      .elseif eax == ";"
        mov dComment, TRUE
        .continue
      .endif
      .if xdi < xbx
        mov CHR ptr [xdi], ax
        add xdi, sizeof(CHR)
      .endif
    .endw
    ;Line break
    .if CHR ptr [xsi] == CR
      add xsi, sizeof(CHR)
      .if CHR ptr [xsi] == LF
        add xsi, sizeof(CHR)
      .endif
    .elseif CHR ptr [xsi] == LF
      add xsi, sizeof(CHR)
    .endif
    ;Trailing blanks
    lea xcx, CtLine
    .while xdi > xcx
      movzx eax, CHR ptr [xdi - sizeof(CHR)]
      .break .if eax != SPC && eax != TAB
      sub xdi, sizeof(CHR)
    .endw
    ;Continuation line?
    .break .if xdi == xcx
    .break .if CHR ptr [xdi - sizeof(CHR)] != "\"
    .break .if CHR ptr [xsi] == 0
    mov CHR ptr [xdi - sizeof(CHR)], SPC                ;"\" => blank
  .endw
  mov CHR ptr [xdi], 0
  mov CtScSrc, xsi
  mov eax, TRUE
  ret
CtScReadLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtScLine
; Purpose:    Process the logical line in CtLine.
; Arguments:  None.
; Return:     Nothing.

CtScLine proc uses xbx xdi xsi
  local pT1:POINTER, dT1:DWORD, pT2:POINTER, dT2:DWORD, pRest:POINTER, pAfterT1:POINTER

  lea xsi, CtLine

  ;Inside a "comment" block: look for the delimiter
  .if CtScComment != 0
    mov ecx, CtScComment
    .while CHR ptr [xsi] != 0
      movzx eax, CHR ptr [xsi]
      .if eax == ecx
        mov CtScComment, 0
        .break
      .endif
      add xsi, sizeof(CHR)
    .endw
    ret
  .endif

  ;Tokens
  invoke CtSkipBlanks, xsi
  .if CHR ptr [xax] == "%"                              ;% include ...
    add xax, sizeof(CHR)
    invoke CtSkipBlanks, xax
  .endif
  mov pT1, xax
  invoke CtIdentLen, pT1
  .if eax == 0
    ret
  .endif
  mov dT1, eax
  mov xcx, pT1
  lea xax, [xcx + sizeof(CHR)*xax]
  invoke CtSkipBlanks, xax
  mov pAfterT1, xax
  mov pT2, xax
  invoke CtIdentLen, pT2
  mov dT2, eax
  mov xcx, pT2
  lea xax, [xcx + sizeof(CHR)*xax]
  invoke CtSkipBlanks, xax
  mov pRest, xax

  ;comment <delimiter> ... <delimiter>
  invoke CtKw, pT1, dT1, $OfsCStr("comment")
  .if eax != FALSE
    mov xcx, pAfterT1
    movzx eax, CHR ptr [xcx]
    .if eax != 0
      mov ebx, eax                                      ;ebx = Delimiter
      invoke CtIsIdent, ebx
      .if eax == FALSE
        mov xcx, pAfterT1
        add xcx, sizeof(CHR)
        .while TRUE
          movzx eax, CHR ptr [xcx]
          .break .if eax == 0 || eax == ebx
          add xcx, sizeof(CHR)
        .endw
        .if eax == 0                                    ;Not closed on this line
          mov CtScComment, ebx
        .endif
        ret
      .endif
    .endif
  .endif

  ;include
  invoke CtKw, pT1, dT1, $OfsCStr("include")
  .if eax != FALSE
    invoke StrLength, pAfterT1
    invoke CtResolvePath, pAfterT1, eax
    .if xax != NULL
      invoke CtScAddInclude, xax
    .endif
    ret
  .endif

  ;Blocks closed by endm (their content is not a definition)
  invoke CtKw, pT2, dT2, $OfsCStr("macro")
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("for")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("forc")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("irp")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("irpc")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("repeat")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("rept")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("while")
  .endif
  .if eax != FALSE
    inc CtScDepth
    ret
  .endif
  invoke CtKw, pT1, dT1, $OfsCStr("endm")
  .if eax != FALSE
    .if CtScDepth != 0
      dec CtScDepth
    .endif
    ret
  .endif

  ;ObjAsm object files
  invoke CtKw, pT1, dT1, $OfsCStr("MakeObjects")
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("LoadObjects")
  .endif
  .if eax == FALSE
    invoke CtKw, pT1, dT1, $OfsCStr("VirtualObjects")
  .endif
  .if eax != FALSE
    .if CtScDepth == 0
      invoke CtScObjects, pAfterT1
    .endif
    ret
  .endif

  .if CtScDepth != 0                                    ;Inside a macro
    ret
  .endif

  ;ObjAsm: Object ... ObjectEnd (method declarations) and "Method Class.Name, ..."
  invoke CtKw, pT1, dT1, $OfsCStr("Object")
  .if eax != FALSE
    invoke CtScObject, pAfterT1
    ret
  .endif
  invoke CtKw, pT1, dT1, $OfsCStr("ObjectEnd")
  .if eax != FALSE
    mov CtScObjLen, 0
    ret
  .endif
  .if CtScObjLen != 0
    invoke CtScObjKind, pT1, dT1
    .if eax != 0
      invoke CtScObjMethod, eax, pAfterT1
    .endif
    ret
  .endif
  invoke CtKw, pT1, dT1, $OfsCStr("Method")
  .if eax != FALSE
    invoke CtScMethodImpl, pAfterT1
    ret
  .endif

  .if CtScLvl != 0                                      ;Inside a struct block
    invoke CtScStructLine, pT1, dT1, pT2, dT2, pRest
    ret
  .endif

  ;Name struct|union
  invoke CtStructKw, pT2, dT2
  .if eax != 0
    dec eax
    invoke CtScStructBegin, pT1, dT1, eax
    ret
  .endif

  ;Name typedef [ptr] X
  invoke CtKw, pT2, dT2, $OfsCStr("typedef")
  .if eax != FALSE
    invoke CtIdentLen, pRest
    invoke CtKw, pRest, eax, $OfsCStr("proto")
    .if eax == FALSE
      mov xcx, pRest
      .if CHR ptr [xcx] != 0
        invoke CtScEntryBegin, CTK_STRUCT, pT1, dT1
        .if eax != FALSE
          invoke CtScOutChars, $OfsCStr("alias: "), -1
          invoke CtScOutChars, pRest, -1
          invoke CtScEntryEnd
        .endif
      .endif
    .endif
    ret
  .endif

  ;Name proc|proto
  invoke CtKw, pT2, dT2, $OfsCStr("proc")
  .if eax != FALSE
    invoke CtScProc, pT1, dT1, pRest, CTK_API
    ret
  .endif
  invoke CtKw, pT2, dT2, $OfsCStr("proto")
  .if eax != FALSE
    invoke CtScProc, pT1, dT1, pRest, CTK_PROTO
    ret
  .endif

  ;Name equ|textequ X
  invoke CtKw, pT2, dT2, $OfsCStr("equ")
  .if eax == FALSE
    invoke CtKw, pT2, dT2, $OfsCStr("textequ")
  .endif
  .if eax != FALSE
    invoke CtScEqu, pT1, dT1, pRest
  .endif
  ret
CtScLine endp

; ==================================================================================================
; CodeTipList implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipList.Done
; Purpose:    Finalize the CodeTipList object.
; Arguments:  None.
; Return:     Nothing.

Method CodeTipList.Done, uses xsi
  SetObject xsi
  .if [xsi].pText != NULL
    MemFree [xsi].pText
    mov [xsi].pText, NULL
  .endif
  .if [xsi].pEntries != NULL
    MemFree [xsi].pEntries
    mov [xsi].pEntries, NULL
  .endif
  .if [xsi].pBuckets != NULL
    MemFree [xsi].pBuckets
    mov [xsi].pBuckets, NULL
  .endif
  mov [xsi].dCount, 0
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipList.Find
; Purpose:    Find an entry.
; Arguments:  Arg1: -> Name characters.
;             Arg2: Number of characters.
;             Arg3: TRUE = exact match only, FALSE = case-insensitive match allowed.
;             Arg4: CTK_xxx, CTK_LIST (0) = any kind.
; Return:     xax -> CTENTRY or NULL.

Method CodeTipList.Find, uses xbx xdi, pChars:POINTER, dChars:DWORD, dCaseSens:DWORD, dKind:DWORD
  local dHash:DWORD, pFound:POINTER

  SetObject xbx
  xor eax, eax
  .if [xbx].pBuckets == NULL || dChars == 0
    ExitMethod
  .endif
  mov pFound, NULL
  invoke CtHash, pChars, dChars
  mov dHash, eax
  and eax, [xbx].dMask
  mov xdx, [xbx].pBuckets
  mov xdi, [xdx + sizeof(POINTER)*xax]
  .while xdi != NULL
    mov eax, [xdi].CTENTRY.dHash
    mov ecx, [xdi].CTENTRY.dKeyLen
    mov edx, [xdi].CTENTRY.dKind
    .if eax == dHash && ecx == dChars && (dKind == CTK_LIST || edx == dKind)
      invoke CtCompare, [xdi].CTENTRY.pKey, pChars, dChars, TRUE
      .if eax != FALSE
        mov xax, xdi
        ExitMethod
      .endif
      .if dCaseSens == FALSE && pFound == NULL
        invoke CtCompare, [xdi].CTENTRY.pKey, pChars, dChars, FALSE
        .if eax != FALSE
          mov pFound, xdi
        .endif
      .endif
    .endif
    mov xdi, [xdi].CTENTRY.pNext
  .endw
  mov xax, pFound
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipList.HashInsert
; Purpose:    Insert an entry into the hash table. The entry stays owned by its creator.
; Arguments:  Arg1: -> CTENTRY.
; Return:     Nothing.

Method CodeTipList.HashInsert, uses xsi, pEntry:POINTER
  SetObject xsi
  mov xdx, [xsi].pBuckets
  .if xdx != NULL
    mov xcx, pEntry
    mov eax, [xcx].CTENTRY.dHash
    and eax, [xsi].dMask
    lea xdx, [xdx + sizeof(POINTER)*xax]
    mov xax, [xdx]
    mov [xcx].CTENTRY.pNext, xax
    mov [xdx], xcx
    inc [xsi].dCount
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipList.HashReset
; Purpose:    Empty the hash table and size it for a number of entries.
; Arguments:  Arg1: Expected number of entries.
; Return:     eax = TRUE if succeeded.

Method CodeTipList.HashReset, uses xsi, dExpected:DWORD
  SetObject xsi
  .if [xsi].pBuckets != NULL
    MemFree [xsi].pBuckets
    mov [xsi].pBuckets, NULL
  .endif
  mov [xsi].dCount, 0
  mov eax, dExpected
  add eax, eax
  mov ecx, 256
  .while ecx < eax
    shl ecx, 1
  .endw
  lea edx, [ecx - 1]
  mov [xsi].dMask, edx
  mov eax, ecx
  mov ecx, sizeof(POINTER)
  mul ecx
  MemAlloc eax, MEM_INIT_ZERO
  mov [xsi].pBuckets, xax
  xor eax, eax
  .if [xsi].pBuckets != NULL
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipList.Load
; Purpose:    Load a "Key=Value" list file (ADE_WinAPI.adelst, ADE_WinStructs.adelst).
; Arguments:  Arg1: -> Full file name.
; Return:     eax = TRUE if succeeded.

Method CodeTipList.Load, uses xbx xdi xsi, pFileName:PSTRING
  local dChars:DWORD, dLines:DWORD, pLine:POINTER, pEq:POINTER

  SetObject xbx
  invoke CtReadFileWide, pFileName, addr dChars
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov [xbx].pText, xax

  ;Count the lines (CR and LF, too many is no problem)
  mov xsi, xax
  mov dLines, 1
  .while CHR ptr [xsi] != 0
    .if CHR ptr [xsi] == LF || CHR ptr [xsi] == CR
      inc dLines
    .endif
    add xsi, sizeof(CHR)
  .endw
  mov eax, dLines
  mov ecx, sizeof(CTENTRY)
  mul ecx
  MemAlloc eax
  mov [xbx].pEntries, xax
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  OCall xbx.HashReset, dLines
  .if eax == FALSE
    ExitMethod
  .endif

  ;Split the lines into keys and values
  mov xsi, [xbx].pText
  mov xdi, [xbx].pEntries
  .while CHR ptr [xsi] != 0
    mov pLine, xsi
    mov pEq, NULL
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0 || eax == CR || eax == LF
      .if eax == "=" && pEq == NULL
        mov pEq, xsi
      .endif
      add xsi, sizeof(CHR)
    .endw
    movzx eax, CHR ptr [xsi]
    .if eax != 0
      mov CHR ptr [xsi], 0                              ;Terminate the value
      add xsi, sizeof(CHR)
      .if eax == CR && CHR ptr [xsi] == LF
        add xsi, sizeof(CHR)
      .endif
    .endif
    mov xax, pEq
    .if xax != NULL && xax != pLine
      mov CHR ptr [xax], 0                              ;Terminate the key
      add xax, sizeof(CHR)
      mov [xdi].CTENTRY.pValue, xax
      mov xcx, pLine
      mov [xdi].CTENTRY.pKey, xcx
      mov [xdi].CTENTRY.dKind, CTK_LIST
      mov xax, pEq
      sub xax, xcx
      shr eax, 1                                        ;sizeof(CHR) = 2
      mov [xdi].CTENTRY.dKeyLen, eax
      invoke CtHash, [xdi].CTENTRY.pKey, eax
      mov [xdi].CTENTRY.dHash, eax
      OCall xbx.HashInsert, xdi
      add xdi, sizeof(CTENTRY)
    .endif
  .endw
  mov eax, TRUE
MethodEnd

; ==================================================================================================
; CodeTipFile implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipFile.Done
; Purpose:    Finalize the CodeTipFile object.
; Arguments:  None.
; Return:     Nothing.

Method CodeTipFile.Done, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].pFileName
  mov [xsi].pFileName, NULL
  .if [xsi].pText != NULL
    MemFree [xsi].pText
    mov [xsi].pText, NULL
  .endif
  .if [xsi].pEntries != NULL
    MemFree [xsi].pEntries
    mov [xsi].pEntries, NULL
  .endif
  mov [xsi].dCount, 0
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipFile.Init
; Purpose:    Initialize the CodeTipFile object.
; Arguments:  Arg1: -> Owner object (CodeTips).
;             Arg2: -> Full file name.
; Return:     Nothing.

Method CodeTipFile.Init, uses xsi, pOwner:POINTER, pFullName:PSTRING
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].pFileName, $invoke(StrNew, pFullName)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTipFile.Scan
; Purpose:    Scan the file: collect its definitions and includes.
; Arguments:  Arg1: -> ObjAsm path with "\" or NULL.
; Return:     eax = TRUE if succeeded.

Method CodeTipFile.Scan, uses xbx xdi xsi, pOaPath:PSTRING
  local pSrc:POINTER, dChars:DWORD, dMaxEntries:DWORD, dTextChars:DWORD

  SetObject xsi
  .if [xsi].pText != NULL
    MemFree [xsi].pText
    mov [xsi].pText, NULL
  .endif
  .if [xsi].pEntries != NULL
    MemFree [xsi].pEntries
    mov [xsi].pEntries, NULL
  .endif
  mov [xsi].dCount, 0
  .if [xsi].pFileName == NULL
    xor eax, eax
    ExitMethod
  .endif
  invoke CtReadFileWide, [xsi].pFileName, addr dChars
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov pSrc, xax

  ;Upper bounds: an entry per line and per comma (MakeObjects), output = 2 x source + reserve
  mov xcx, xax
  mov ebx, 16
  .while CHR ptr [xcx] != 0
    movzx eax, CHR ptr [xcx]
    .if eax == LF || eax == CR || eax == ","
      inc ebx
    .endif
    add xcx, sizeof(CHR)
  .endw
  mov dMaxEntries, ebx
  mov eax, dChars
  add eax, eax
  add eax, 16384
  mov dTextChars, eax

  mov eax, dMaxEntries
  mov ecx, sizeof(CTENTRY)
  mul ecx
  MemAlloc eax
  mov [xsi].pEntries, xax
  mov eax, dTextChars
  add eax, eax
  MemAlloc eax
  mov [xsi].pText, xax
  .if [xsi].pEntries == NULL || [xsi].pText == NULL
    MemFree pSrc
    xor eax, eax
    ExitMethod
  .endif

  ;Scanner state
  mov xax, [xsi].pText
  mov CtScOut, xax
  mov ecx, dTextChars
  sub ecx, 4
  lea xax, [xax + sizeof(CHR)*xcx]
  mov CtScOutEnd, xax
  mov xax, [xsi].pEntries
  mov CtScEnt, xax
  mov eax, dMaxEntries
  mov ecx, sizeof(CTENTRY)
  mul ecx
  add xax, [xsi].pEntries
  mov CtScEntEnd, xax
  m2m CtScOaPath, pOaPath, xax
  m2m CtScSrc, pSrc, xax
  xor eax, eax
  mov CtScCount, eax
  mov CtScFull, eax
  mov CtScOpen, eax
  mov CtScDepth, eax
  mov CtScLvl, eax
  mov CtScComment, eax
  mov CtScObjLen, eax
  invoke lstrcpyn, addr CtScDir, [xsi].pFileName, CT_PATH_MAX - 2
  invoke PathRemoveFileSpec, addr CtScDir
  invoke PathAddBackslash, addr CtScDir

  .while TRUE
    invoke CtScReadLine
    .break .if eax == FALSE
    invoke CtScLine
  .endw
  MemFree pSrc

  ;Shrink the buffers in place (the CTENTRY pointers stay valid)
  m2m [xsi].dCount, CtScCount, eax
  mov xax, CtScOut
  sub xax, [xsi].pText
  add eax, 4*sizeof(CHR)
  invoke CtShrink, [xsi].pText, eax
  mov eax, [xsi].dCount
  inc eax
  mov ecx, sizeof(CTENTRY)
  mul ecx
  invoke CtShrink, [xsi].pEntries, eax
  mov eax, TRUE
MethodEnd

; ==================================================================================================
; CodeTips implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.Block
; Purpose:    Write a structure or union definition in MASM layout to CtText.
; Arguments:  Arg1: -> Position in CtText.
;             Arg2: -> Value ("struct: ..." or "union: ...").
;             Arg3: Length of the key of this block in CtKey (for nested blocks).
;             Arg4: -> Name characters.
;             Arg5: Name length (0 = anonymous).
;             Arg6: Indentation.
; Return:     xax -> New ZTC position.

Method CodeTips.Block, uses xbx xdi xsi, pDest:POINTER, pValue:POINTER, dKeyLen:DWORD, \
                                         pName:POINTER, dNameLen:DWORD, dIndent:DWORD
  local pKind:POINTER, dKindLen:DWORD, pMembers:POINTER, pLineBeg:POINTER
  local dNameW:DWORD, dTypeW:DWORD, pMem:POINTER, dMemLen:DWORD, pType:POINTER, dTypeLen:DWORD
  local dBaseLen:DWORD, dNested:DWORD, dNewKeyLen:DWORD, dCol:DWORD
  local dSubNameLen:DWORD, dSubIndent:DWORD, pSubValue:POINTER, pDim:POINTER, dDimLen:DWORD

  mov xdi, pDest
  mov xsi, pValue
  invoke CtCompare, xsi, $OfsCStr("struct"), 6, TRUE
  .if eax != FALSE
    mov dKindLen, 6
  .else
    invoke CtCompare, xsi, $OfsCStr("union"), 5, TRUE
    .if eax == FALSE
      mov xax, xdi                                      ;Not a structure
      ExitMethod
    .endif
    mov dKindLen, 5
  .endif
  mov pKind, xsi

  ;Header: [name] struct|union
  mov pLineBeg, xdi
  invoke CtPadTo, xdi, pLineBeg, dIndent
  .if dNameLen != 0
    invoke CtCat, xax, pName, dNameLen
    invoke CtCatChr, xax, SPC
  .endif
  invoke CtCat, xax, pKind, dKindLen
  invoke CtNewLine, xax
  mov xdi, xax

  ;Members behind "kind:"
  mov eax, dKindLen
  lea xsi, [xsi + sizeof(CHR)*xax]
  .if CHR ptr [xsi] == ":"
    add xsi, sizeof(CHR)
  .endif
  mov pMembers, xsi

  ;Pass 1: column widths
  mov dNameW, 0
  mov dTypeW, 0
  .while TRUE
    invoke CtNextMember, xsi, addr pMem, addr dMemLen, addr pType, addr dTypeLen
    .break .if xax == NULL
    mov xsi, xax
    mov eax, dMemLen
    .if eax > dNameW
      mov dNameW, eax
    .endif
    xor ecx, ecx                                        ;Base type length (up to "[")
    mov xdx, pType
    .while ecx < dTypeLen
      .break .if CHR ptr [xdx + sizeof(CHR)*xcx] == "["
      inc ecx
    .endw
    .if ecx > dTypeW
      mov dTypeW, ecx
    .endif
  .endw

  ;Pass 2: output
  mov xsi, pMembers
  .while TRUE
    invoke CtNextMember, xsi, addr pMem, addr dMemLen, addr pType, addr dTypeLen
    .break .if xax == NULL
    mov xsi, xax

    mov dNested, FALSE
    .if dTypeLen == 6
      invoke CtCompare, pType, $OfsCStr("struct"), 6, TRUE
      mov dNested, eax
    .elseif dTypeLen == 5
      invoke CtCompare, pType, $OfsCStr("union"), 5, TRUE
      mov dNested, eax
    .endif

    ;Nested block: key "Parent.Member"
    .if dNested != FALSE && dIndent < CT_NEST_MAX
      mov eax, dKeyLen
      add eax, dMemLen
      inc eax
      .if eax < CT_KEY_MAX
        mov dNewKeyLen, eax
        lea xdx, CtKey
        mov eax, dKeyLen
        lea xdx, [xdx + sizeof(CHR)*xax]
        mov CHR ptr [xdx], "."
        add xdx, sizeof(CHR)
        mov xcx, pMem
        mov ebx, dMemLen
        .while ebx != 0
          mov ax, CHR ptr [xcx]
          mov CHR ptr [xdx], ax
          add xcx, sizeof(CHR)
          add xdx, sizeof(CHR)
          dec ebx
        .endw
        OCall pSelf::CodeTips.FindStruct, addr CtKey, dNewKeyLen, TRUE
        .if xax != NULL
          mov xcx, [xax].CTENTRY.pValue
          mov pSubValue, xcx
          mov xcx, pMem
          m2m dSubNameLen, dMemLen, edx
          .if CHR ptr [xcx] == "?"                      ;Anonymous member
            mov dSubNameLen, 0
          .endif
          mov ecx, dIndent
          add ecx, CT_INDENT
          mov dSubIndent, ecx
          OCall pSelf::CodeTips.Block, xdi, pSubValue, dNewKeyLen, pMem, dSubNameLen, dSubIndent
          mov xdi, xax
          .continue
        .endif
      .endif
    .endif

    ;Member line: name  type  ?|n dup (?)
    mov pLineBeg, xdi
    mov eax, dIndent
    add eax, CT_INDENT
    mov dCol, eax
    invoke CtPadTo, xdi, pLineBeg, dCol
    invoke CtCat, xax, pMem, dMemLen
    mov xdi, xax
    mov eax, dIndent
    add eax, CT_INDENT + 2
    add eax, dNameW
    mov dCol, eax
    invoke CtPadTo, xdi, pLineBeg, dCol
    mov xdi, xax
    xor ecx, ecx
    mov xdx, pType
    .while ecx < dTypeLen
      .break .if CHR ptr [xdx + sizeof(CHR)*xcx] == "["
      inc ecx
    .endw
    mov dBaseLen, ecx
    invoke CtCat, xdi, pType, dBaseLen
    mov xdi, xax
    .if dNested == FALSE
      mov eax, dTypeW
      add eax, 2
      add dCol, eax
      invoke CtPadTo, xdi, pLineBeg, dCol
      mov xdi, xax
      mov eax, dBaseLen
      .if eax < dTypeLen                                ;Array: TYPE[n] => TYPE n dup (?)
        inc eax                                         ;Skip "["
        mov xcx, pType
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov pDim, xcx
        mov edx, dTypeLen
        sub edx, eax
        xor eax, eax
        .while eax < edx
          .break .if CHR ptr [xcx + sizeof(CHR)*xax] == "]"
          inc eax
        .endw
        mov dDimLen, eax
        invoke CtCat, xdi, pDim, dDimLen
        invoke CtCat, xax, $OfsCStr(" dup (?)"), -1
      .else
        invoke CtCatChr, xdi, "?"
      .endif
      mov xdi, xax
    .endif
    invoke CtNewLine, xdi
    mov xdi, xax
  .endw

  ;Footer: [NAME] ends
  mov pLineBeg, xdi
  invoke CtPadTo, xdi, pLineBeg, dIndent
  .if dIndent == 0 && dNameLen != 0
    invoke CtCat, xax, pName, dNameLen
    invoke CtCatChr, xax, SPC
  .endif
  invoke CtCat, xax, $OfsCStr("ends"), -1
  invoke CtNewLine, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.BuildStruct
; Purpose:    Write the definition of a structure entry to CtText. Aliases are resolved.
; Arguments:  Arg1: -> CTENTRY.
; Return:     Nothing.

Method CodeTips.BuildStruct, uses xbx xdi xsi, pEntry:POINTER
  local dDepth:DWORD, pTarget:POINTER, dTargetLen:DWORD

  mov xbx, pEntry
  lea xdi, CtText
  mov CHR ptr [xdi], 0
  mov dDepth, 0
  .while TRUE
    mov xsi, [xbx].CTENTRY.pValue
    invoke CtCompare, xsi, $OfsCStr("alias:"), 6, TRUE
    .break .if eax == FALSE
    add xsi, 6*sizeof(CHR)
    invoke CtSkipBlanks, xsi
    mov xsi, xax
    ;NAME typedef target
    invoke CtCat, xdi, [xbx].CTENTRY.pKey, -1
    invoke CtCat, xax, $OfsCStr(" typedef "), -1
    invoke CtCat, xax, xsi, -1
    invoke CtNewLine, xax
    mov xdi, xax
    inc dDepth
    .break .if dDepth > CT_ALIAS_DEPTH
    invoke CtAliasTarget, [xbx].CTENTRY.pValue, addr dTargetLen
    mov pTarget, xax
    OCall pSelf::CodeTips.FindStruct, pTarget, dTargetLen, FALSE
    .break .if xax == NULL || xax == xbx
    mov xbx, xax
  .endw

  ;Structure or union: CtKey = key
  mov ecx, [xbx].CTENTRY.dKeyLen
  .if ecx < CT_KEY_MAX
    mov xsi, [xbx].CTENTRY.pKey
    lea xdx, CtKey
    .while ecx != 0
      mov ax, CHR ptr [xsi]
      mov CHR ptr [xdx], ax
      add xsi, sizeof(CHR)
      add xdx, sizeof(CHR)
      dec ecx
    .endw
    OCall pSelf::CodeTips.Block, xdi, [xbx].CTENTRY.pValue, [xbx].CTENTRY.dKeyLen, \
                                 [xbx].CTENTRY.pKey, [xbx].CTENTRY.dKeyLen, 0
    mov xdi, xax
  .endif

  ;Remove the last line break
  lea xcx, CtText
  .while xdi > xcx
    movzx eax, CHR ptr [xdi - sizeof(CHR)]
    .break .if eax != CR && eax != LF
    sub xdi, sizeof(CHR)
    mov CHR ptr [xdi], 0
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.Done
; Purpose:    Finalize the CodeTips object.
; Arguments:  None.
; Return:     Nothing.

Method CodeTips.Done, uses xsi
  SetObject xsi
  OCall xsi.TipHide
  .if [xsi].hTip != 0
    invoke IsWindow, [xsi].hTip
    .if eax != FALSE
      invoke DestroyWindow, [xsi].hTip
    .endif
    mov [xsi].hTip, 0
  .endif
  .if CtIfcWnd != 0
    invoke IsWindow, CtIfcWnd
    .if eax != FALSE
      invoke DestroyWindow, CtIfcWnd
    .endif
    mov CtIfcWnd, 0
  .endif
  mov CtIfcList, NULL
  OCall [xsi].Files::Collection.Done                    ;Destroys the CodeTipFile objects
  OCall [xsi].ProjList::CodeTipList.Done
  OCall [xsi].IfcList::CodeTipList.Done
  OCall [xsi].StructList::CodeTipList.Done
  OCall [xsi].ApiList::CodeTipList.Done
  invoke StrDispose, [xsi].pOaPath
  mov [xsi].pOaPath, NULL
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.FindApi
; Purpose:    Find the API entry of a name. Synonyms are followed. Without a match, the name is
;             tried with the W and A suffix.
; Arguments:  Arg1: -> Name characters.
;             Arg2: Number of characters.
; Return:     xax -> CTENTRY or NULL.

Method CodeTips.FindApi, uses xdi xsi, pChars:POINTER, dChars:DWORD
  local pName:POINTER, dLen:DWORD, dDepth:DWORD, dKeyLen:DWORD

  SetObject xsi
  m2m pName, pChars, xax
  m2m dLen, dChars, eax
  mov dDepth, 0
  .while TRUE
    OCall xsi.FindApiDirect, pName, dLen
    .break .if xax != NULL
    inc dDepth
    .if dDepth > CT_ALIAS_DEPTH
      xor eax, eax
      .break
    .endif
    OCall [xsi].ProjList::CodeTipList.Find, pName, dLen, TRUE, CTK_SYN
    .break .if xax == NULL
    mov xcx, [xax].CTENTRY.pValue
    mov pName, xcx
    invoke StrLength, pName
    mov dLen, eax
  .endw

  .if xax == NULL && dChars < CT_KEY_MAX - 2
    lea xdi, CtKey
    mov xdx, pChars
    xor ecx, ecx
    .while ecx < dChars
      mov ax, CHR ptr [xdx + sizeof(CHR)*xcx]
      mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
      inc ecx
    .endw
    lea xdi, [xdi + sizeof(CHR)*xcx]
    mov CHR ptr [xdi], "W"
    inc ecx
    mov dKeyLen, ecx
    OCall xsi.FindApiDirect, addr CtKey, dKeyLen
    .if xax == NULL
      mov CHR ptr [xdi], "A"
      OCall xsi.FindApiDirect, addr CtKey, dKeyLen
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.FindApiDirect
; Purpose:    Find the API entry of a name: project procs, project protos, ADE_WinAPI.adelst.
; Arguments:  Arg1: -> Name characters.
;             Arg2: Number of characters.
; Return:     xax -> CTENTRY or NULL.

Method CodeTips.FindApiDirect, uses xsi, pChars:POINTER, dChars:DWORD
  SetObject xsi
  OCall [xsi].ProjList::CodeTipList.Find, pChars, dChars, FALSE, CTK_API
  .if xax == NULL
    OCall [xsi].ProjList::CodeTipList.Find, pChars, dChars, FALSE, CTK_PROTO
  .endif
  .if xax == NULL
    OCall [xsi].ApiList::CodeTipList.Find, pChars, dChars, FALSE, CTK_LIST
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.FindStruct
; Purpose:    Find the structure entry of a name: project definitions, ADE_WinStructs.adelst.
;             Synonyms are followed.
; Arguments:  Arg1: -> Name characters.
;             Arg2: Number of characters.
;             Arg3: TRUE = exact match only, FALSE = case-insensitive match allowed.
; Return:     xax -> CTENTRY or NULL.

Method CodeTips.FindStruct, uses xsi, pChars:POINTER, dChars:DWORD, dCaseSens:DWORD
  local pName:POINTER, dLen:DWORD, dDepth:DWORD

  SetObject xsi
  m2m pName, pChars, xax
  m2m dLen, dChars, eax
  mov dDepth, 0
  .while TRUE
    OCall [xsi].ProjList::CodeTipList.Find, pName, dLen, dCaseSens, CTK_STRUCT
    .break .if xax != NULL
    OCall [xsi].StructList::CodeTipList.Find, pName, dLen, dCaseSens, CTK_LIST
    .break .if xax != NULL
    inc dDepth
    .if dDepth > CT_ALIAS_DEPTH
      xor eax, eax
      .break
    .endif
    OCall [xsi].ProjList::CodeTipList.Find, pName, dLen, TRUE, CTK_SYN
    .break .if xax == NULL
    mov xcx, [xax].CTENTRY.pValue
    mov pName, xcx
    invoke StrLength, pName
    mov dLen, eax
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.Init
; Purpose:    Initialize the CodeTips object and load the lists.
; Arguments:  Arg1: -> Owner object (Application).
; Return:     Nothing.

Method CodeTips.Init, uses xsi, pOwner:POINTER
  local cPath[CT_PATH_MAX]:CHR

  SetObject xsi
  ACall xsi.Init, pOwner
  OCall [xsi].ApiList::CodeTipList.Init, xsi
  OCall [xsi].StructList::CodeTipList.Init, xsi
  OCall [xsi].IfcList::CodeTipList.Init, xsi
  lea xax, [xsi].IfcList
  mov CtIfcList, xax
  OCall [xsi].ProjList::CodeTipList.Init, xsi
  OCall [xsi].ProjList::CodeTipList.HashReset, 0
  OCall [xsi].Files::Collection.Init, xsi, 64, 64, COL_MAX_CAPACITY

  ;ObjAsm path for the path macros (&IncPath& ...)
  mov CtWinPrefix, 0
  invoke GetEnvironmentVariable, $OfsCStr("OBJASM_PATH"), addr cPath, CT_PATH_MAX - 64
  .if eax != 0 && eax < CT_PATH_MAX - 64
    invoke PathAddBackslash, addr cPath
    mov [xsi].pOaPath, $invoke(StrNew, addr cPath)
    invoke lstrcpy, addr CtWinPrefix, addr cPath
    invoke lstrcat, addr CtWinPrefix, $OfsCStr("Code\Inc\Windows\")
  .endif

  ;Windows lists
  invoke CtListPath, addr cPath, $OfsCStr("ADE_WinAPI.adelst")
  .if eax != FALSE
    OCall [xsi].ApiList::CodeTipList.Load, addr cPath
  .endif
  invoke CtListPath, addr cPath, $OfsCStr("ADE_WinStructs.adelst")
  .if eax != FALSE
    OCall [xsi].StructList::CodeTipList.Load, addr cPath
  .endif
  invoke CtListPath, addr cPath, $OfsCStr("ADE_WinIfcs.adelst")
  .if eax != FALSE
    OCall [xsi].IfcList::CodeTipList.Load, addr cPath
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.Refresh
; Purpose:    Scan the files of the solution and their includes. Unchanged files are kept,
;             files that are no longer used are removed.
; Arguments:  None.
; Return:     Nothing.

Method CodeTips.Refresh, uses xbx xdi xsi
  local hRoot:HTREEITEM, hItem:HTREEITEM, pName:PSTRING, dTotal:DWORD, dEntries:DWORD, pEnt:POINTER
  local cExpanded[CT_PATH_MAX]:CHR, cFull[CT_PATH_MAX]:CHR

  SetObject xsi
  mov [xsi].dRefreshPosted, FALSE
  mov [xsi].dChanged, FALSE
  mov CtScanStart, $32($invoke(GetTickCount))
  mov CtScanBusy, FALSE
  mov CtScanAbort, FALSE

  ;Unmark all files
  xor ebx, ebx
  .while ebx < [xsi].Files.dCount
    mov xcx, [xsi].Files.pItems
    mov xax, [xcx + sizeof(POINTER)*xbx]
    mov [xax].$Obj(CodeTipFile).dMark, FALSE
    inc ebx
  .endw

  ;Visit the .asm and .inc files of the solution
  mov xbx, [xsi].pOwner                                 ;xbx -> Application
  invoke SendMessage, [xbx].$Obj(Application).SlnMgr.TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  mov hRoot, xax
  .if xax != 0
    OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetNextFileItem, hRoot, hRoot
    .while xax != 0
      mov hItem, xax
      OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetItemFullFileName, hItem
      .if xax != NULL
        mov pName, xax
        invoke CtIsAsmFile, pName
        .if eax != FALSE
          invoke ExpandEnvironmentStrings, pName, addr cExpanded, CT_PATH_MAX
          .if eax != 0 && eax <= CT_PATH_MAX
            invoke GetFullPathName, addr cExpanded, CT_PATH_MAX, addr cFull, NULL
            .if eax != 0 && eax < CT_PATH_MAX
              OCall xsi.Visit, addr cFull, 0
            .endif
          .endif
        .endif
        invoke StrDispose, pName
      .endif
      OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetNextFileItem, hItem, hRoot
    .endw
  .endif

  ;Remove the files that are no longer used (not after an abort: unvisited files are kept)
  mov edi, [xsi].Files.dCount
  .if CtScanAbort != FALSE
    xor edi, edi
  .endif
  .while edi != 0
    dec edi
    mov xcx, [xsi].Files.pItems
    mov xax, [xcx + sizeof(POINTER)*xdi]
    .if [xax].$Obj(CodeTipFile).dMark == FALSE
      OCall [xsi].Files::Collection.DisposeAt, edi
      mov [xsi].dChanged, TRUE
    .endif
  .endw

  ;Rebuild the project hash table
  .if [xsi].dChanged != FALSE
    OCall xsi.TipHide                                   ;The shown entry may be gone
    mov xax, [xsi].pOwner
    OCall [xax].$Obj(Application).Compl::CodeComplete.Close  ;Its members may be gone too
    mov dTotal, 0
    xor ebx, ebx
    .while ebx < [xsi].Files.dCount
      mov xcx, [xsi].Files.pItems
      mov xax, [xcx + sizeof(POINTER)*xbx]
      mov eax, [xax].$Obj(CodeTipFile).dCount
      add dTotal, eax
      inc ebx
    .endw
    OCall [xsi].ProjList::CodeTipList.HashReset, dTotal
    xor ebx, ebx
    .while ebx < [xsi].Files.dCount
      mov xcx, [xsi].Files.pItems
      mov xdi, [xcx + sizeof(POINTER)*xbx]              ;xdi -> CodeTipFile
      m2m dEntries, [xdi].$Obj(CodeTipFile).dCount, edx
      m2m pEnt, [xdi].$Obj(CodeTipFile).pEntries, xax
      .while dEntries != 0
        mov xax, pEnt
        .if [xax].CTENTRY.dKind != CTK_INCLUDE
          OCall [xsi].ProjList::CodeTipList.HashInsert, pEnt
        .endif
        add pEnt, sizeof(CTENTRY)
        dec dEntries
      .endw
      inc ebx
    .endw
  .endif

  ;Remove the curtain
  .if CtScanBusy != FALSE
    mov CtScanBusy, FALSE
    invoke AppThaw, addr $ObjTmpl(Application)
    invoke AppCurtainSetText, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.RequestRefresh
; Purpose:    Request a Refresh (WM_ADE_CODETIPS). Several requests are handled once.
; Arguments:  None.
; Return:     Nothing.

Method CodeTips.RequestRefresh, uses xsi
  SetObject xsi
  .if [xsi].dRefreshPosted == FALSE
    mov xax, [xsi].pOwner
    .if xax != NULL
      .if [xax].$Obj(Application).hWnd != 0
        mov [xsi].dRefreshPosted, TRUE
        invoke PostMessage, [xax].$Obj(Application).hWnd, WM_ADE_CODETIPS, 0, 0
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.StructResolve
; Purpose:    Follow the aliases of a structure entry.
; Arguments:  Arg1: -> CTENTRY.
; Return:     xax -> CTENTRY of the struct or union or NULL if the name doesn't lead to one.

Method CodeTips.StructResolve, uses xbx xsi, pEntry:POINTER
  local dDepth:DWORD, pTarget:POINTER, dTargetLen:DWORD

  SetObject xsi
  mov xbx, pEntry
  mov dDepth, 0
  .while xbx != NULL
    invoke CtCompare, [xbx].CTENTRY.pValue, $OfsCStr("struct"), 6, TRUE
    .if eax == FALSE
      invoke CtCompare, [xbx].CTENTRY.pValue, $OfsCStr("union"), 5, TRUE
    .endif
    .if eax != FALSE
      mov xax, xbx
      ExitMethod
    .endif
    invoke CtCompare, [xbx].CTENTRY.pValue, $OfsCStr("alias:"), 6, TRUE
    .break .if eax == FALSE
    inc dDepth
    .break .if dDepth > CT_ALIAS_DEPTH
    invoke CtAliasTarget, [xbx].CTENTRY.pValue, addr dTargetLen
    mov pTarget, xax
    OCall xsi.FindStruct, pTarget, dTargetLen, FALSE
    .break .if xax == xbx
    mov xbx, xax
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.TipCreate
; Purpose:    Create the tracking tooltip, owned by the main window.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method CodeTips.TipCreate, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pOwner
  invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("tooltips_class32"), NULL, \
                         WS_POPUP or TTS_NOPREFIX or TTS_ALWAYSTIP, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                         [xbx].$Obj(Application).hWnd, 0, hInstance, NULL
  .if xax == 0
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].hTip, xax
  mov [xsi].hTipFont, 0
  mov [xsi].dTipActive, FALSE
  mov CtToolInfo.cbSize, sizeof(TTTOOLINFOW)
  mov CtToolInfo.uFlags, TTF_TRACK or TTF_ABSOLUTE
  mov xax, [xbx].$Obj(Application).hWnd
  mov CtToolInfo.hwnd, xax
  mov CtToolInfo.uId, 1
  lea xax, CtText
  mov CtToolInfo.lpszText, xax
  mov CHR ptr [xax], 0
  invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr CtToolInfo
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.TipHide
; Purpose:    Hide the code tip.
; Arguments:  None.
; Return:     Nothing.

Method CodeTips.TipHide, uses xsi
  SetObject xsi
  .if [xsi].hTip != 0 && [xsi].dTipActive != FALSE
    invoke SendMessage, [xsi].hTip, TTM_TRACKACTIVATE, FALSE, addr CtToolInfo
  .endif
  .if CtIfcWnd != 0
    invoke ShowWindow, CtIfcWnd, SW_HIDE
  .endif
  mov CtIfcSelMode, FALSE
  mov CtIfcPrefixLen, 0
  mov [xsi].dTipActive, FALSE
  mov [xsi].dTipMode, CT_MODE_NONE
  mov [xsi].pTipView, NULL
  mov [xsi].pTipEntry, NULL
  mov [xsi].dTipArg, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.TipShow
; Purpose:    Show or update the code tip below the caret line.
; Arguments:  Arg1: -> EditorView.
;             Arg2: CT_MODE_xxx.
;             Arg3: -> CTENTRY.
;             Arg4: Marked argument (API).
;             Arg5: Char index of the name (horizontal position).
; Return:     Nothing.

Method CodeTips.TipShow, uses xbx xdi xsi, pView:POINTER, dMode:DWORD, pEntry:POINTER, \
                                           dArg:DWORD, dAnchor:DWORD
  local Pt:POINT, TipRect:RECT, MonInfo:MONITORINFO, sdLineTop:SDWORD, dChanged:DWORD
  local dMoved:DWORD, dIdx:DWORD, pObj:POINTER

  SetObject xsi
  mov xbx, pView
  mov xdi, [xbx].$Obj(EditorView).pResources

  ;Position below the caret line (client coordinates)
  OCall xbx::EditorView.CaretVertIndex
  .if eax == -1
    OCall xsi.TipHide
    ExitMethod
  .endif
  inc eax
  mul [xdi].$Obj(EditorResources).dLineHeight
  add eax, [xbx].$Obj(EditorView).TextRect.top
  mov Pt.y, eax
  invoke HorzIndex2Pos, [xbx].$Obj(EditorView).pEditor, dAnchor, \
                        [xbx].$Obj(EditorView).CaretLocation.dLineIndex
  .if [xbx].$Obj(EditorView).pWrapTab != NULL
    mov Pt.x, eax
    invoke EvWrapCaretRow, xbx                          ;Word wrap: column of the row
    mov eax, Pt.x
    sub eax, ecx
  .endif
  sub eax, [xbx].$Obj(EditorView).FirstVisChar.dCharIndex
  .if SIGN?
    xor eax, eax
  .endif
  mul [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x
  add eax, [xbx].$Obj(EditorView).TextRect.left
  mov Pt.x, eax
  invoke ClientToScreen, [xbx].$Obj(EditorView).hWnd, addr Pt
  mov eax, Pt.y
  sub eax, [xdi].$Obj(EditorResources).dLineHeight
  mov sdLineTop, eax

  ;Popup tips (interface, arguments): own window, the tooltip is hidden
  .if dMode == CT_MODE_IFACE || dMode == CT_MODE_API || dMode == CT_MODE_METHOD || \
      dMode == CT_MODE_STRUCT
    .if [xsi].hTip != 0 && [xsi].dTipActive != FALSE
      invoke SendMessage, [xsi].hTip, TTM_TRACKACTIVATE, FALSE, addr CtToolInfo
    .endif
    mov [xsi].dTipActive, FALSE
    .if dMode == CT_MODE_IFACE
      invoke CtIfcShow, xbx, pEntry, Pt.x, Pt.y, sdLineTop
    .elseif dMode == CT_MODE_STRUCT
      OCall xsi.BuildStruct, pEntry
      invoke CtTextShow, xbx, Pt.x, Pt.y, sdLineTop
    .else
      .if dMode == CT_MODE_API
        ;API, proc or proto entry (CT_MODE_METHOD: set by CtICallTip)
        mov xax, pEntry
        m2m CtArgName, [xax].CTENTRY.pKey, xcx
        m2m CtArgNameLen, [xax].CTENTRY.dKeyLen, ecx
        m2m CtArgList, [xax].CTENTRY.pValue, xcx
        mov ecx, [xax].CTENTRY.dKind
        mov CtArgKind, CTA_API
        .if ecx == CTK_API
          mov CtArgKind, CTA_PROC
        .elseif ecx == CTK_PROTO
          mov CtArgKind, CTA_PROTO
        .endif
        mov CtArgOwner, NULL
        m2m CtArgIndex, dArg, ecx
        mov CtArgFile, NULL
        .if CtArgKind != CTA_API
          ;Source file: the CodeTipFile that holds the entry
          mov dIdx, 0
          .while TRUE
            mov eax, dIdx
            .break .if eax >= [xsi].Files.dCount
            OCall [xsi].Files::Collection.ItemAt, dIdx
            .if xax != NULL
              mov pObj, xax
              mov xcx, [xax].$Obj(CodeTipFile).pEntries
              mov edx, [xax].$Obj(CodeTipFile).dCount
              imul edx, edx, sizeof(CTENTRY)
              add xdx, xcx
              mov xax, pEntry
              .if xax >= xcx && xax < xdx
                mov xax, pObj
                invoke PathFindFileName, [xax].$Obj(CodeTipFile).pFileName
                mov CtArgFile, xax
                .break
              .endif
            .endif
            inc dIdx
          .endw
        .endif
      .endif
      invoke CtArgShow, xbx, Pt.x, Pt.y, sdLineTop
    .endif
    .if eax == FALSE
      OCall xsi.TipHide
      ExitMethod
    .endif
    m2m [xsi].dTipMode, dMode, eax
    m2m [xsi].pTipEntry, pEntry, xax
    m2m [xsi].dTipArg, dArg, eax
    mov [xsi].pTipView, xbx
    m2m [xsi].dTipLine, [xbx].$Obj(EditorView).CaretLocation.dLineIndex, eax
    m2m [xsi].dTipAnchor, dAnchor, eax
    ExitMethod
  .endif
  .if CtIfcWnd != 0
    invoke ShowWindow, CtIfcWnd, SW_HIDE
  .endif

  .if [xsi].hTip == 0
    OCall xsi.TipCreate
    .if eax == FALSE
      ExitMethod
    .endif
  .endif

  ;Content
  mov dChanged, FALSE
  mov eax, dMode
  mov xcx, pEntry
  mov edx, dArg
  .if eax != [xsi].dTipMode || xcx != [xsi].pTipEntry || edx != [xsi].dTipArg || \
      xbx != [xsi].pTipView
    mov dChanged, TRUE
  .endif
  mov xax, [xdi].$Obj(EditorResources).EditorTextRegular.hFont
  .if xax != [xsi].hTipFont
    mov [xsi].hTipFont, xax
    invoke SendMessage, [xsi].hTip, WM_SETFONT, xax, FALSE
    mov dChanged, TRUE
  .endif
  .if dChanged != FALSE
    .if dMode == CT_MODE_API
      invoke CtBuildApi, pEntry, dArg
    .else
      OCall xsi.BuildStruct, pEntry
    .endif
    mov eax, [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x
    mov ecx, CT_TIP_WIDTH
    mul ecx
    invoke SendMessage, [xsi].hTip, TTM_SETMAXTIPWIDTH, 0, xax
    lea xax, CtText
    mov CtToolInfo.lpszText, xax
    invoke SendMessage, [xsi].hTip, TTM_UPDATETIPTEXT, 0, addr CtToolInfo
  .endif

  ;State
  m2m [xsi].dTipMode, dMode, eax
  m2m [xsi].pTipEntry, pEntry, xax
  m2m [xsi].dTipArg, dArg, eax
  mov [xsi].pTipView, xbx
  m2m [xsi].dTipLine, [xbx].$Obj(EditorView).CaretLocation.dLineIndex, eax
  m2m [xsi].dTipAnchor, dAnchor, eax

  ;Show
  invoke CtTipMove, [xsi].hTip, Pt.x, Pt.y
  .if [xsi].dTipActive == FALSE
    invoke SendMessage, [xsi].hTip, TTM_TRACKACTIVATE, TRUE, addr CtToolInfo
    mov [xsi].dTipActive, TRUE
  .elseif dChanged != FALSE
    invoke SendMessage, [xsi].hTip, TTM_UPDATE, 0, 0
  .endif

  ;Keep the tip on the monitor: above the line if there is no room below
  invoke GetWindowRect, [xsi].hTip, addr TipRect
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke MonitorFromWindow, [xbx].$Obj(EditorView).hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr MonInfo
  .if eax != FALSE
    mov dMoved, FALSE
    mov eax, TipRect.bottom
    .if SDWORD ptr eax > MonInfo.rcWork.bottom
      sub eax, TipRect.top                              ;Height
      mov ecx, sdLineTop
      sub ecx, eax
      mov Pt.y, ecx
      mov dMoved, TRUE
    .endif
    mov eax, TipRect.right
    .if SDWORD ptr eax > MonInfo.rcWork.right
      sub eax, TipRect.left                             ;Width
      mov ecx, MonInfo.rcWork.right
      sub ecx, eax
      .if SDWORD ptr ecx < MonInfo.rcWork.left
        mov ecx, MonInfo.rcWork.left
      .endif
      mov Pt.x, ecx
      mov dMoved, TRUE
    .endif
    .if dMoved != FALSE
      invoke CtTipMove, [xsi].hTip, Pt.x, Pt.y
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.TipUpdate
; Purpose:    Show, update or hide the code tip of an EditorView.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Typed character (EditorView.OnChar) or 0 if the caret was moved
;                   (EditorView.CaretSet).
; Return:     Nothing.
; Note:       A tip is only opened by typing. Caret moves update or close an open tip.

Method CodeTips.TipUpdate, uses xbx xdi xsi, pView:POINTER, dChar:DWORD
  local pText:POINTER, dLength:DWORD, dCaret:DWORD, dLine:DWORD
  local dBeg:DWORD, dLen:DWORD, dArg:DWORD, pWord:POINTER, pFound:POINTER

  SetObject xsi
  mov xdi, pView
  .if dChar == 0
    .if [xsi].dTipMode == CT_MODE_NONE || xdi != [xsi].pTipView
      ExitMethod
    .endif
  .endif

  ;No tip while the completion list is open
  mov xax, [xsi].pOwner
  .if [xax].$Obj(Application).Compl.dActive != FALSE
    jmp @@Hide
  .endif

  ;MASM editor with the focus and a single caret
  mov xax, [xsi].pOwner
  lea xax, [xax].$Obj(Application).AsmEditorResources
  .if [xdi].$Obj(EditorView).pResources != xax || [xdi].$Obj(EditorView).dCursorCount != 0
    jmp @@Hide
  .endif
  invoke GetFocus
  .if xax != [xdi].$Obj(EditorView).hWnd
    jmp @@Hide
  .endif

  ;Caret line
  mov xbx, [xdi].$Obj(EditorView).pEditor
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  mov dLine, eax
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    jmp @@Hide
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
  mov xcx, [xax].$Obj(EditorLine).pBuffer
  mov pText, xcx
  m2m dLength, [xax].$Obj(EditorLine).dLength, edx
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  mov dCaret, eax
  .if pText == NULL || eax > dLength
    jmp @@Hide
  .endif

  ;0. Selectable interface tip: follow the typed method name
  .if [xsi].dTipMode == CT_MODE_IFACE && CtIfcSelMode != FALSE && xdi == [xsi].pTipView
    mov eax, dLine
    mov ecx, dCaret
    .if eax == CtIfcDotLine && ecx >= CtIfcDotPos
      sub ecx, CtIfcDotPos
      mov dLen, ecx
      mov eax, CtIfcDotPos
      mov xcx, pText
      lea xcx, [xcx + sizeof(CHR)*xax]
      mov pWord, xcx
      xor ebx, ebx
      .while ebx < dLen
        mov xcx, pWord
        movzx eax, CHR ptr [xcx + sizeof(CHR)*xbx]
        invoke CtIsIdent, eax
        .break .if eax == FALSE
        inc ebx
      .endw
      .if ebx == dLen && ebx <= CT_NAME_MAX
        m2m CtIfcPrefix, pWord, xax
        m2m CtIfcPrefixLen, dLen, eax
        OCall xsi.TipShow, xdi, CT_MODE_IFACE, [xsi].pTipEntry, 0, [xsi].dTipAnchor
        ExitMethod
      .endif
    .endif
    OCall xsi.TipHide                                   ;The caret left the method name
  .endif

  ;1o. Object call: OCall|ACall|DCall [reg.|[reg].|Inst::Class.]Name => selectable method list
  .if dChar != 0
    invoke CtObjListTry, xdi, dChar
    .if eax != FALSE
      ExitMethod
    .endif
  .endif

  ;1. A separator typed behind a structure name
  .if dChar != 0 && dCaret != 0
    invoke CtIsIdent, dChar
    .if eax == FALSE
      mov ebx, dCaret
      dec ebx                                           ;ebx = Word end (typed character)
      mov dLen, ebx
      .while ebx != 0
        mov xcx, pText
        movzx eax, CHR ptr [xcx + sizeof(CHR)*xbx - sizeof(CHR)]
        invoke CtIsIdent, eax
        .break .if eax == FALSE
        dec ebx
      .endw
      mov dBeg, ebx
      mov eax, dLen
      sub eax, ebx
      mov dLen, eax
      .if eax != 0
        invoke CtInCode, pText, dBeg
        .if eax != FALSE
          mov eax, dBeg
          mov xcx, pText
          lea xcx, [xcx + sizeof(CHR)*xax]
          mov pWord, xcx
          invoke CtIfcFind, pWord, dLen                 ;Interface (ADE_WinIfcs.adelst)
          .if xax != NULL
            mov pFound, xax
            mov CtIfcSelMode, FALSE
            .if dChar == "."                            ;Selectable: the method name follows
              mov CtIfcSelMode, TRUE
              m2m CtIfcDotLine, dLine, eax
              m2m CtIfcDotPos, dCaret, eax
              mov CtIfcPrefix, NULL
              mov CtIfcPrefixLen, 0
              mov CtIfcSel, -1
              mov CtIfcFilterLen, -1
              mov CtIfcFirst, 0
            .endif
            OCall xsi.TipShow, xdi, CT_MODE_IFACE, pFound, 0, dBeg
            ExitMethod
          .endif
          OCall xsi.FindStruct, pWord, dLen, TRUE
          .if xax != NULL
            mov pFound, xax
            OCall xsi.StructResolve, pFound
            .if xax != NULL
              OCall xsi.TipShow, xdi, CT_MODE_STRUCT, pFound, 0, dBeg
              ExitMethod
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif

  ;2. API arguments
  .if dChar != 0 || [xsi].dTipMode == CT_MODE_API
    invoke CtFindInvoke, pText, dLength, dCaret, addr dBeg, addr dLen, addr dArg
    .if eax != FALSE
      mov eax, dBeg
      mov xcx, pText
      lea xcx, [xcx + sizeof(CHR)*xax]
      mov pWord, xcx
      OCall xsi.FindApi, pWord, dLen
      .if xax != NULL
        mov pFound, xax
        OCall xsi.TipShow, xdi, CT_MODE_API, pFound, dArg, dBeg
        ExitMethod
      .endif
    .endif
  .endif

  ;2b. Method arguments: ICall ...Interface.Method, / OCall|ACall|DCall ...Method,
  .if dChar != 0 || [xsi].dTipMode == CT_MODE_METHOD
    invoke CtCallTip, xdi
    .if eax != FALSE
      ExitMethod
    .endif
  .endif

  ;3. An open structure/interface tip stays while the caret is on its line behind the name
  .if ([xsi].dTipMode == CT_MODE_STRUCT || [xsi].dTipMode == CT_MODE_IFACE) && \
      xdi == [xsi].pTipView
    mov eax, dLine
    .if eax == [xsi].dTipLine
      mov eax, dCaret
      .if eax > [xsi].dTipAnchor
        OCall xsi.TipShow, xdi, [xsi].dTipMode, [xsi].pTipEntry, 0, [xsi].dTipAnchor
        ExitMethod
      .endif
    .endif
  .endif

@@Hide:
  OCall xsi.TipHide
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.TipViewGone
; Purpose:    Hide the code tip if it belongs to an EditorView (focus loss, destruction).
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

Method CodeTips.TipViewGone, uses xsi, pView:POINTER
  SetObject xsi
  mov xax, pView
  .if xax == [xsi].pTipView
    OCall xsi.TipHide
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeTips.Visit
; Purpose:    Mark a file as used, scan it if it is new or changed and visit its includes.
; Arguments:  Arg1: -> Full file name.
;             Arg2: Include depth.
; Return:     Nothing.

Method CodeTips.Visit, uses xbx xdi xsi, pFullName:PSTRING, dDepth:DWORD
  local Stamp:FILESTAMP, dScan:DWORD, dSubDepth:DWORD, pEntry:POINTER

  SetObject xsi
  .if dDepth > CT_INCLUDE_DEPTH || CtScanAbort != FALSE
    ExitMethod
  .endif

  ;Known file?
  xor edi, edi
  xor ebx, ebx
  .while ebx < [xsi].Files.dCount
    mov xcx, [xsi].Files.pItems
    mov xax, [xcx + sizeof(POINTER)*xbx]
    mov pEntry, xax
    invoke lstrcmpi, [xax].$Obj(CodeTipFile).pFileName, pFullName
    .if eax == 0
      mov xdi, pEntry
      .break
    .endif
    inc ebx
  .endw
  .if xdi != NULL
    .if [xdi].$Obj(CodeTipFile).dMark != FALSE          ;Already visited
      ExitMethod
    .endif
  .endif

  invoke GetFileStamp, pFullName, addr Stamp
  .if eax == FALSE                                      ;Missing file => it is removed later
    ExitMethod
  .endif
  mov dScan, FALSE
  .if xdi == NULL
    New CodeTipFile
    .if xax == NULL
      ExitMethod
    .endif
    mov xdi, xax
    OCall xdi::CodeTipFile.Init, xsi, pFullName
    OCall [xsi].Files::Collection.Insert, xdi
    mov dScan, TRUE
  .else
    mov eax, Stamp.ftLastWrite.dwLowDateTime
    mov ecx, Stamp.ftLastWrite.dwHighDateTime
    .if eax != [xdi].$Obj(CodeTipFile).Stamp.ftLastWrite.dwLowDateTime || \
        ecx != [xdi].$Obj(CodeTipFile).Stamp.ftLastWrite.dwHighDateTime
      mov dScan, TRUE
    .endif
    mov eax, Stamp.dSizeLow
    mov ecx, Stamp.dSizeHigh
    .if eax != [xdi].$Obj(CodeTipFile).Stamp.dSizeLow || ecx != [xdi].$Obj(CodeTipFile).Stamp.dSizeHigh
      mov dScan, TRUE
    .endif
  .endif
  .if dScan != FALSE
    invoke CtScanProgress                               ;Curtain, <ESC>
    .if eax != FALSE
      ExitMethod                                        ;Aborted: the file stays unscanned
    .endif
    OCall xdi::CodeTipFile.Scan, [xsi].pOaPath
    m2m [xdi].$Obj(CodeTipFile).Stamp.ftLastWrite.dwLowDateTime, Stamp.ftLastWrite.dwLowDateTime, eax
    m2m [xdi].$Obj(CodeTipFile).Stamp.ftLastWrite.dwHighDateTime, Stamp.ftLastWrite.dwHighDateTime, eax
    m2m [xdi].$Obj(CodeTipFile).Stamp.dSizeLow, Stamp.dSizeLow, eax
    m2m [xdi].$Obj(CodeTipFile).Stamp.dSizeHigh, Stamp.dSizeHigh, eax
    mov [xsi].dChanged, TRUE
  .endif
  mov [xdi].$Obj(CodeTipFile).dMark, TRUE

  ;Includes
  mov eax, dDepth
  inc eax
  mov dSubDepth, eax
  xor ebx, ebx
  .while ebx < [xdi].$Obj(CodeTipFile).dCount
    mov eax, ebx
    mov ecx, sizeof(CTENTRY)
    mul ecx
    add xax, [xdi].$Obj(CodeTipFile).pEntries
    .if [xax].CTENTRY.dKind == CTK_INCLUDE
      OCall xsi.Visit, [xax].CTENTRY.pKey, dSubDepth
    .endif
    inc ebx
  .endw
MethodEnd

; ==================================================================================================
; Application event
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCodeTips
; Purpose:    Event procedure for WM_ADE_CODETIPS (CodeTips.RequestRefresh).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnCodeTips, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  OCall [xsi].Tips::CodeTips.Refresh
  xor eax, eax
MethodEnd
