; ==================================================================================================
; Title:      ADE_FileAssoc.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    File associations dialog (File > File associations...) and the registration of ADE
;             as the program that opens a file type.
; Notes:      - Each type gets the ProgID "ADE.<ext>" with a description, DefaultIcon (ADE.exe,0)
;               and shell\open\command ("ADE.exe" "%1"), under HKCU\Software\Classes (current
;               user) or HKLM\Software\Classes (all users). The extension key gets the ProgID as
;               default value and an entry in OpenWithProgids.
;             - The previous default value of the extension key is kept in its value
;               "ADE_Previous". When the association is removed, it is restored (option) if that
;               ProgID still exists, otherwise the default value is deleted.
;             - A choice made with "Open with > Always use this app" (UserChoice and, on newer
;               Windows versions, UserChoiceLatest under HKCU\...\Explorer\FileExts\.<ext>) has
;               priority over the registration. Programs can't write it (hash), but deleting it
;               usually works. Apply asks first; if Windows refuses, the user is sent to
;               Default apps.
;             - All users needs administrator rights. If ADE can't write HKLM\Software\Classes,
;               it starts itself elevated ("runas") with "/ADEASSOC R|N ext+ ext- ..." and
;               AssocHelperRun (called from start, before Application.Init) does the work.
;             - The list holds ADE's own types (.adewsp, .adesln, .adeprj), the file types of
;               ADE.ini [File Types] and the extensions added in the dialog. An added extension
;               is written to [File Types] as plain text (TXT, ANSI|UTF8) when it is applied.
;             - The options are stored in ADE.ini [Associations] (AllUsers, Restore).
;             - The dialog is English only, like the other dialogs of ADE.
; ==================================================================================================


IDD_DLG_FILEASSOC               equ 5100
IDC_FA_INTRO                    equ 1001
IDC_FA_LIST                     equ 1002
IDC_FA_ADDLBL                   equ 1003
IDC_FA_NEWEXT                   equ 1004
IDC_FA_ADD                      equ 1005
IDC_FA_SELALL                   equ 1006
IDC_FA_ADEONLY                  equ 1007
IDC_FA_SCOPE                    equ 1008
IDC_FA_USER                     equ 1009
IDC_FA_ALL                      equ 1010
IDC_FA_RESTORE                  equ 1011
IDC_FA_NOTE                     equ 1012
IDC_FA_DEFAPPS                  equ 1013
IDC_FA_STATUS                   equ 1014
IDC_FA_APPLY                    equ 1015

FA_MAX_ITEMS        equ   64                            ;Rows of the list
FA_EXT_CHARS        equ   20                            ;Extension without the dot, incl. ZTC
FA_EXT_MAX          equ   16                            ;Longest extension accepted
FA_NOW_CHARS        equ   128                           ;"Opens now with" text

FAF_ADE             equ   1                             ;ADE's own file type
FAF_ADDED           equ   2                             ;Added in the dialog, not yet in ADE.ini
FAF_USERCHOICE      equ   4                             ;Windows has its own choice (UserChoice)

FA_GROUP_ADE        equ   1
FA_GROUP_OTHER      equ   2

FA_ITEM struct
  cExt      CHR     FA_EXT_CHARS dup(?)                 ;Lower case, without the dot
  dFlags    DWORD   ?                                   ;FAF_xxx
  dOn       DWORD   ?                                   ;Checked in the list
  dIsAde    DWORD   ?                                   ;Windows opens it with this ADE.exe now
  dHasProg  DWORD   ?                                   ;Windows opens it with any program now
  cNow      CHR     FA_NOW_CHARS dup(?)                 ;Name of that program
FA_ITEM ends
PFA_ITEM typedef ptr FA_ITEM

.data?
align ALIGN_DATA
FaItems             FA_ITEM   FA_MAX_ITEMS dup(<>)
dFaCount            DWORD     ?
dFaFilling          DWORD     ?                         ;Ignore LVN_ITEMCHANGED while TRUE

CStr szFaClasses,     "Software\Classes\"
CStr szFaFileExts,    "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\"
CStr szFaProgPrefix,  "ADE."
CStr szFaPrevious,    "ADE_Previous"
CStr szFaOpenWith,    "\OpenWithProgids"
CStr szFaDefIcon,     "\DefaultIcon"
CStr szFaCommand,     "\shell\open\command"
CStr szFaUserChoice,  "\UserChoice"
CStr szFaUserChoiceL, "\UserChoiceLatest"
CStr szFaSection,     "Associations"
CStr szFaAllUsers,    "AllUsers"
CStr szFaRestore,     "Restore"
CStr szFaHelperSw,    "/ADEASSOC"
CStr szFaNotAssoc,    "Not associated"
CStr szFaWindows,     "Windows"
CStr szFaWinChoice,   " (Windows choice)"
CStr szFaAde,         "ADE"
CStr szFaRemoved,     "removed"
CStr szFaFile,        " file"
CStr szFaNoChanges,   "No changes"
CStr szFaUpdated,     "Associations updated"
CStr szFaOneChange,   "1 change not applied"
CStr szFaTxtArgs,     ",TXT,ANSI|UTF8"

.const
cFaDot              CHR   '.', 0
cFaSpace            CHR   ' ', 0
cFaPlus             CHR   '+', 0
cFaMinus            CHR   '-', 0
cFaOne              CHR   '1', 0
cFaZero             CHR   '0', 0
cFaSep              CHR   ',', ' ', 0
cFaQuote            CHR   '"', 0
cFaCmdTail          CHR   '"', ' ', '"', '%', '1', '"', 0   ;Closing quote, then "%1"
cFaIconTail         CHR   ',', '0', 0
cFaArrow            CHR   ' ', 2192h, ' ', 0          ;" -> " (ADE is a WIDE_STRING build)

;File type names (extension, name). Other extensions get "<EXT> file".
CStr szFaE00, "adewsp"
CStr szFaT00, "ADE workspace"
CStr szFaE01, "adesln"
CStr szFaT01, "ADE solution"
CStr szFaE02, "adeprj"
CStr szFaT02, "ADE project"
CStr szFaE04, "asm"
CStr szFaT04, "Assembler source"
CStr szFaE05, "inc"
CStr szFaT05, "Assembler include"
CStr szFaE06, "rc"
CStr szFaT06, "Resource script"
CStr szFaE07, "bat"
CStr szFaT07, "Batch file"
CStr szFaE08, "cmd"
CStr szFaT08, "Command script"
CStr szFaE09, "c"
CStr szFaT09, "C source"
CStr szFaE10, "cpp"
CStr szFaT10, "C++ source"
CStr szFaE11, "h"
CStr szFaT11, "C/C++ header"
CStr szFaE12, "css"
CStr szFaT12, "Style sheet"
CStr szFaE13, "htm"
CStr szFaT13, "HTML page"
CStr szFaE14, "html"
CStr szFaT14, "HTML page"
CStr szFaE15, "ini"
CStr szFaT15, "Settings file"
CStr szFaE16, "json"
CStr szFaT16, "JSON data"
CStr szFaE17, "log"
CStr szFaT17, "Log file"
CStr szFaE18, "lua"
CStr szFaT18, "Lua script"
CStr szFaE19, "txt"
CStr szFaT19, "Text file"
CStr szFaE20, "def"
CStr szFaT20, "Module definition"
CStr szFaE21, "lst"
CStr szFaT21, "Listing"

.const
align ALIGN_DATA
FaTypeNames label POINTER
  POINTER offset szFaE00, offset szFaT00
  POINTER offset szFaE01, offset szFaT01
  POINTER offset szFaE02, offset szFaT02
  POINTER offset szFaE04, offset szFaT04
  POINTER offset szFaE05, offset szFaT05
  POINTER offset szFaE06, offset szFaT06
  POINTER offset szFaE07, offset szFaT07
  POINTER offset szFaE08, offset szFaT08
  POINTER offset szFaE09, offset szFaT09
  POINTER offset szFaE10, offset szFaT10
  POINTER offset szFaE11, offset szFaT11
  POINTER offset szFaE12, offset szFaT12
  POINTER offset szFaE13, offset szFaT13
  POINTER offset szFaE14, offset szFaT14
  POINTER offset szFaE15, offset szFaT15
  POINTER offset szFaE16, offset szFaT16
  POINTER offset szFaE17, offset szFaT17
  POINTER offset szFaE18, offset szFaT18
  POINTER offset szFaE19, offset szFaT19
  POINTER offset szFaE20, offset szFaT20
  POINTER offset szFaE21, offset szFaT21
  POINTER NULL, NULL


; ==================================================================================================
;    Registry helpers
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  FaJoin
; Purpose:    Concatenate up to three strings into a buffer.
; Arguments:  Arg1: -> Buffer.
;             Arg2: -> First string.
;             Arg3: -> Second string or NULL.
;             Arg4: -> Third string or NULL.
; Return:     Nothing.

FaJoin proc pBuffer:PSTRING, p1:PSTRING, p2:PSTRING, p3:PSTRING
  invoke StrCopy, pBuffer, p1
  .if p2 != NULL
    invoke StrCat, pBuffer, p2
  .endif
  .if p3 != NULL
    invoke StrCat, pBuffer, p3
  .endif
  ret
FaJoin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaRegSetStr
; Purpose:    Create a registry key if needed and set a REG_SZ value.
; Arguments:  Arg1: Root key.
;             Arg2: -> Sub key.
;             Arg3: -> Value name, NULL = default value.
;             Arg4: -> Value.
; Return:     eax = TRUE if succeeded.

FaRegSetStr proc hRoot:HKEY, pSubKey:PSTRING, pName:PSTRING, pValue:PSTRING
  local hKey:HKEY, dResult:DWORD, dSize:DWORD

  invoke RegCreateKeyEx, hRoot, pSubKey, 0, NULL, 0, KEY_SET_VALUE, NULL, addr hKey, NULL
  .if eax != ERROR_SUCCESS
    xor eax, eax
    ret
  .endif
  invoke StrLength, pValue
  inc eax
  shl eax, sizeof(CHR) - 1                              ;Size in bytes including the ZTC
  mov dSize, eax                                        ;A register would be overwritten (A2166)
  invoke RegSetValueEx, hKey, pName, 0, REG_SZ, pValue, dSize
  mov dResult, eax
  invoke RegCloseKey, hKey
  xor eax, eax
  .if dResult == ERROR_SUCCESS
    inc eax
  .endif
  ret
FaRegSetStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaRegSetNone
; Purpose:    Create a registry key if needed and set an empty REG_NONE value (OpenWithProgids).
; Arguments:  Arg1: Root key.
;             Arg2: -> Sub key.
;             Arg3: -> Value name.
; Return:     eax = TRUE if succeeded.

FaRegSetNone proc hRoot:HKEY, pSubKey:PSTRING, pName:PSTRING
  local hKey:HKEY, dResult:DWORD

  invoke RegCreateKeyEx, hRoot, pSubKey, 0, NULL, 0, KEY_SET_VALUE, NULL, addr hKey, NULL
  .if eax != ERROR_SUCCESS
    xor eax, eax
    ret
  .endif
  invoke RegSetValueEx, hKey, pName, 0, REG_NONE, NULL, 0
  mov dResult, eax
  invoke RegCloseKey, hKey
  xor eax, eax
  .if dResult == ERROR_SUCCESS
    inc eax
  .endif
  ret
FaRegSetNone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaRegGetStr
; Purpose:    Read a REG_SZ or REG_EXPAND_SZ value.
; Arguments:  Arg1: Root key.
;             Arg2: -> Sub key.
;             Arg3: -> Value name, NULL = default value.
;             Arg4: -> Buffer.
;             Arg5: Buffer size in CHRs.
; Return:     eax = TRUE if a non-empty string was read. The buffer is empty otherwise.

FaRegGetStr proc hRoot:HKEY, pSubKey:PSTRING, pName:PSTRING, pBuffer:PSTRING, dChars:DWORD
  local hKey:HKEY, dType:DWORD, dSize:DWORD, dResult:DWORD

  mov xcx, pBuffer
  m2z CHR ptr [xcx]
  invoke RegOpenKeyEx, hRoot, pSubKey, 0, KEY_QUERY_VALUE, addr hKey
  .if eax != ERROR_SUCCESS
    xor eax, eax
    ret
  .endif
  mov eax, dChars
  dec eax                                               ;Room for the ZTC
  shl eax, sizeof(CHR) - 1
  mov dSize, eax
  invoke RegQueryValueEx, hKey, pName, NULL, addr dType, pBuffer, addr dSize
  mov dResult, eax
  invoke RegCloseKey, hKey
  mov xcx, pBuffer
  .if dResult == ERROR_SUCCESS && (dType == REG_SZ || dType == REG_EXPAND_SZ)
    mov eax, dSize
    shr eax, sizeof(CHR) - 1                            ;CHRs
    m2z CHR ptr [xcx + xax*sizeof(CHR)]                 ;The value may lack its ZTC
    xor eax, eax
    .if CHR ptr [xcx] != 0
      inc eax
    .endif
  .else
    m2z CHR ptr [xcx]
    xor eax, eax
  .endif
  ret
FaRegGetStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaRegDeleteValue
; Purpose:    Delete a value of a registry key.
; Arguments:  Arg1: Root key.
;             Arg2: -> Sub key.
;             Arg3: -> Value name, NULL = default value.
; Return:     Nothing.

FaRegDeleteValue proc hRoot:HKEY, pSubKey:PSTRING, pName:PSTRING
  local hKey:HKEY

  invoke RegOpenKeyEx, hRoot, pSubKey, 0, KEY_SET_VALUE, addr hKey
  .if eax == ERROR_SUCCESS
    invoke RegDeleteValue, hKey, pName
    invoke RegCloseKey, hKey
  .endif
  ret
FaRegDeleteValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaKeyExists
; Purpose:    Check if a registry key exists.
; Arguments:  Arg1: Root key.
;             Arg2: -> Sub key.
; Return:     eax = TRUE if it exists.

FaKeyExists proc hRoot:HKEY, pSubKey:PSTRING
  local hKey:HKEY

  invoke RegOpenKeyEx, hRoot, pSubKey, 0, KEY_READ, addr hKey
  .if eax == ERROR_SUCCESS
    invoke RegCloseKey, hKey
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
FaKeyExists endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaExtValid
; Purpose:    Check an extension (without the dot): 1..FA_EXT_MAX letters, digits or underscores.
; Arguments:  Arg1: -> Extension.
; Return:     eax = TRUE if valid.

FaExtValid proc pFileExt:PSTRING
  mov xcx, pFileExt
  xor edx, edx
  .while TRUE
    movzx eax, CHR ptr [xcx + xdx*sizeof(CHR)]
    .break .if eax == 0
    .if (eax < '0') || (eax > 'z')
      jmp @@Invalid
    .elseif (eax > '9') && (eax < 'A')
      jmp @@Invalid
    .elseif (eax > 'Z') && (eax < 'a') && (eax != '_')
      jmp @@Invalid
    .endif
    inc edx
    .if edx > FA_EXT_MAX
      jmp @@Invalid
    .endif
  .endw
  .if edx != 0
    mov eax, TRUE
    ret
  .endif
@@Invalid:
  xor eax, eax
  ret
FaExtValid endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaTypeName
; Purpose:    Get the name of a file type, e.g. "Assembler source", or "<EXT> file".
; Arguments:  Arg1: -> Extension without the dot.
;             Arg2: -> Buffer (at least FA_EXT_CHARS + 32 CHRs).
;             Arg3: TRUE: in the ADE language (list), FALSE: English (registry description).
; Return:     Nothing.

FaTypeName proc uses xbx pFileExt:PSTRING, pBuffer:PSTRING, dTranslate:DWORD
  lea xbx, FaTypeNames
  .while POINTER ptr [xbx] != NULL
    invoke StrIComp, POINTER ptr [xbx], pFileExt
    .if eax == 0
      mov xax, POINTER ptr [xbx + sizeof(POINTER)]
      .if dTranslate != FALSE
        invoke AppTrStr, xax
      .endif
      invoke StrCopy, pBuffer, xax
      ret
    .endif
    add xbx, 2*sizeof(POINTER)
  .endw
  invoke StrCopy, pBuffer, pFileExt
  invoke CharUpper, pBuffer
  lea xax, szFaFile
  .if dTranslate != FALSE
    invoke AppTrStr, xax
  .endif
  invoke StrCat, pBuffer, xax
  ret
FaTypeName endp


; ==================================================================================================
;    Registration
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  AssocRegister
; Purpose:    Register this ADE.exe as the program that opens a file type.
; Arguments:  Arg1: HKEY_CURRENT_USER or HKEY_LOCAL_MACHINE.
;             Arg2: -> Extension without the dot.
; Return:     eax = TRUE if succeeded.

AssocRegister proc hRoot:HKEY, pFileExt:PSTRING
  local cKey[MAX_PATH]:CHR, cProgId[64]:CHR, cPrev[MAX_PATH]:CHR, cTmp[MAX_PATH]:CHR
  local cExe[MAX_PATH]:CHR, cValue[MAX_PATH + 32]:CHR

  invoke FaJoin, addr cProgId, addr szFaProgPrefix, pFileExt, NULL
  invoke FaJoin, addr cKey, addr szFaClasses, addr cFaDot, pFileExt

  ;Keep the previous ProgID (only the first one ADE replaced)
  invoke FaRegGetStr, hRoot, addr cKey, NULL, addr cPrev, lengthof cPrev
  .if eax != FALSE
    invoke StrIComp, addr cPrev, addr cProgId
    .if eax != 0
      invoke FaRegGetStr, hRoot, addr cKey, addr szFaPrevious, addr cTmp, lengthof cTmp
      .if eax == FALSE
        invoke FaRegSetStr, hRoot, addr cKey, addr szFaPrevious, addr cPrev
      .endif
    .endif
  .endif

  ;.ext = ADE.ext, OpenWithProgids\ADE.ext
  invoke FaRegSetStr, hRoot, addr cKey, NULL, addr cProgId
  .if eax == FALSE
    ret
  .endif
  invoke StrCat, addr cKey, addr szFaOpenWith
  invoke FaRegSetNone, hRoot, addr cKey, addr cProgId

  ;ADE.ext = description, DefaultIcon = ADE.exe,0
  invoke GetModuleFileName, NULL, addr cExe, lengthof cExe
  invoke FaJoin, addr cKey, addr szFaClasses, addr cProgId, NULL
  invoke FaTypeName, pFileExt, addr cValue, FALSE      ;English description
  invoke FaRegSetStr, hRoot, addr cKey, NULL, addr cValue
  invoke StrCat, addr cKey, addr szFaDefIcon
  invoke FaJoin, addr cValue, addr cExe, addr cFaIconTail, NULL
  invoke FaRegSetStr, hRoot, addr cKey, NULL, addr cValue

  ;ADE.ext\shell\open\command = "ADE.exe" "%1"
  invoke FaJoin, addr cKey, addr szFaClasses, addr cProgId, addr szFaCommand
  invoke FaJoin, addr cValue, addr cFaQuote, addr cExe, addr cFaCmdTail
  invoke FaRegSetStr, hRoot, addr cKey, NULL, addr cValue
  ret
AssocRegister endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AssocUnregister
; Purpose:    Remove the registration of ADE for a file type.
; Arguments:  Arg1: HKEY_CURRENT_USER or HKEY_LOCAL_MACHINE.
;             Arg2: -> Extension without the dot.
;             Arg3: TRUE = give the type back to its previous ProgID (if it still exists).
; Return:     eax = TRUE.

AssocUnregister proc uses xbx hRoot:HKEY, pFileExt:PSTRING, dRestore:DWORD
  local cKey[MAX_PATH]:CHR, cProgId[64]:CHR, cCur[MAX_PATH]:CHR, cPrev[MAX_PATH]:CHR
  local cTmp[MAX_PATH]:CHR

  invoke FaJoin, addr cProgId, addr szFaProgPrefix, pFileExt, NULL
  invoke FaJoin, addr cKey, addr szFaClasses, addr cFaDot, pFileExt

  invoke FaRegGetStr, hRoot, addr cKey, NULL, addr cCur, lengthof cCur
  .if eax != FALSE
    invoke StrIComp, addr cCur, addr cProgId
    .if eax == 0                                        ;Still ADE's
      xor ebx, ebx                                      ;Not restored
      .if dRestore != FALSE
        invoke FaRegGetStr, hRoot, addr cKey, addr szFaPrevious, addr cPrev, lengthof cPrev
        .if eax != FALSE
          invoke FaKeyExists, HKEY_CLASSES_ROOT, addr cPrev
          .if eax != FALSE
            invoke FaRegSetStr, hRoot, addr cKey, NULL, addr cPrev
            mov ebx, eax
          .endif
        .endif
      .endif
      .if ebx == FALSE
        invoke FaRegDeleteValue, hRoot, addr cKey, NULL
      .endif
    .endif
  .endif
  invoke FaRegDeleteValue, hRoot, addr cKey, addr szFaPrevious
  invoke FaJoin, addr cTmp, addr cKey, addr szFaOpenWith, NULL
  invoke FaRegDeleteValue, hRoot, addr cTmp, addr cProgId
  invoke FaJoin, addr cKey, addr szFaClasses, addr cProgId, NULL
  invoke SHDeleteKey, hRoot, addr cKey
  mov eax, TRUE
  ret
AssocUnregister endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AssocUserChoiceGet
; Purpose:    Check if Windows has its own choice for a file type ("Open with > Always").
; Arguments:  Arg1: -> Extension without the dot.
; Return:     eax = TRUE if UserChoice or UserChoiceLatest exists.

AssocUserChoiceGet proc pFileExt:PSTRING
  local cKey[MAX_PATH]:CHR

  invoke FaJoin, addr cKey, addr szFaFileExts, addr cFaDot, pFileExt
  invoke StrCat, addr cKey, addr szFaUserChoice
  invoke FaKeyExists, HKEY_CURRENT_USER, addr cKey
  .if eax == FALSE
    invoke FaJoin, addr cKey, addr szFaFileExts, addr cFaDot, pFileExt
    invoke StrCat, addr cKey, addr szFaUserChoiceL
    invoke FaKeyExists, HKEY_CURRENT_USER, addr cKey
  .endif
  ret
AssocUserChoiceGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AssocUserChoiceDelete
; Purpose:    Delete the choice Windows keeps for a file type.
; Arguments:  Arg1: -> Extension without the dot.
; Return:     eax = TRUE if it is gone.

AssocUserChoiceDelete proc pFileExt:PSTRING
  local cKey[MAX_PATH]:CHR

  invoke FaJoin, addr cKey, addr szFaFileExts, addr cFaDot, pFileExt
  invoke StrCat, addr cKey, addr szFaUserChoice
  invoke SHDeleteKey, HKEY_CURRENT_USER, addr cKey
  invoke FaJoin, addr cKey, addr szFaFileExts, addr cFaDot, pFileExt
  invoke StrCat, addr cKey, addr szFaUserChoiceL
  invoke SHDeleteKey, HKEY_CURRENT_USER, addr cKey
  invoke AssocUserChoiceGet, pFileExt                       ;Check: Windows may refuse (UCPD)
  xor eax, 1
  ret
AssocUserChoiceDelete endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaHklmWritable
; Purpose:    Check if this process can write HKLM\Software\Classes (administrator rights).
; Arguments:  None.
; Return:     eax = TRUE if it can.

FaHklmWritable proc
  local hKey:HKEY

  invoke RegOpenKeyEx, HKEY_LOCAL_MACHINE, addr szFaClasses, 0, \
                       KEY_CREATE_SUB_KEY or KEY_SET_VALUE, addr hKey
  .if eax == ERROR_SUCCESS
    invoke RegCloseKey, hKey
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
FaHklmWritable endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaRunElevated
; Purpose:    Start ADE.exe with administrator rights ("runas") and wait until it ends.
; Arguments:  Arg1: Owner window.
;             Arg2: -> Parameters ("/ADEASSOC ...").
; Return:     eax = TRUE if the process ran and returned 0.

FaRunElevated proc hWnd:HWND, pParams:PSTRING
  local SEI:SHELLEXECUTEINFO, cExe[MAX_PATH]:CHR, dExitCode:DWORD

  invoke GetModuleFileName, NULL, addr cExe, lengthof cExe
  mov SEI.cbSize, sizeof(SEI)
  mov SEI.fMask, SEE_MASK_NOCLOSEPROCESS
  m2m SEI.hwnd, hWnd, xax
  c2m SEI.lpVerb, $OfsCStr("runas"), xax
  lea xax, cExe
  mov SEI.lpFile, xax
  m2m SEI.lpParameters, pParams, xax
  mov SEI.lpDirectory, NULL
  mov SEI.nShow, SW_HIDE
  mov SEI.hInstApp, 0
  mov SEI.lpIDList, NULL
  mov SEI.lpClass, NULL
  mov SEI.hkeyClass, 0
  mov SEI.dwHotKey, 0
  mov SEI.hIcon, 0
  mov SEI.hProcess, 0
  invoke ShellExecuteEx, addr SEI                       ;FALSE: e.g. the user said No (UAC)
  .if eax == FALSE || SEI.hProcess == 0
    xor eax, eax
    ret
  .endif
  invoke WaitForSingleObject, SEI.hProcess, INFINITE
  mov dExitCode, 1
  invoke GetExitCodeProcess, SEI.hProcess, addr dExitCode
  invoke CloseHandle, SEI.hProcess
  xor eax, eax
  .if dExitCode == 0
    inc eax
  .endif
  ret
FaRunElevated endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AssocHelperRun
; Purpose:    Elevated helper mode: "ADE.exe /ADEASSOC R|N ext+ ext- ...". Registers (+) or removes
;             (-) the types for all users. R = give removed types back to their previous program.
;             Called from start before Application.Init.
; Arguments:  None.
; Return:     eax = -1 if the command line is not a helper command (normal start), otherwise
;                   the exit code: 0 = all done, 1 = something failed.

AssocHelperRun proc uses xbx xdi
  local dRestore:DWORD, dFail:DWORD, dSign:DWORD, cExt[FA_EXT_CHARS + 2]:CHR

  invoke GetCommandLine
  mov xbx, xax
  ;Find the switch (the first part of the command line is the program name)
  .while TRUE
    .if CHR ptr [xbx] == 0
      mov eax, -1
      ret
    .endif
    lea xcx, szFaHelperSw
    xor edx, edx
    .while TRUE
      movzx eax, CHR ptr [xcx + xdx*sizeof(CHR)]
      .break .if eax == 0
      .break .if ax != CHR ptr [xbx + xdx*sizeof(CHR)]
      inc edx
    .endw
    .if eax == 0                                        ;Whole switch matched
      lea xbx, [xbx + xdx*sizeof(CHR)]
      .break
    .endif
    add xbx, sizeof(CHR)
  .endw

  ;Option R|N
  .while CHR ptr [xbx] == ' '
    add xbx, sizeof(CHR)
  .endw
  xor eax, eax
  .if CHR ptr [xbx] == 'R'
    inc eax
  .endif
  mov dRestore, eax
  .while CHR ptr [xbx] != ' ' && CHR ptr [xbx] != 0
    add xbx, sizeof(CHR)
  .endw

  ;Extensions
  mov dFail, FALSE
  .while TRUE
    .while CHR ptr [xbx] == ' '
      add xbx, sizeof(CHR)
    .endw
    .break .if CHR ptr [xbx] == 0
    xor edi, edi
    .while CHR ptr [xbx] != ' ' && CHR ptr [xbx] != 0
      .if edi < FA_EXT_CHARS
        mov ax, CHR ptr [xbx]
        mov cExt[xdi*sizeof(CHR)], ax
        inc edi
      .endif
      add xbx, sizeof(CHR)
    .endw
    .if edi < 2 || edi >= FA_EXT_CHARS
      mov dFail, TRUE
      .continue
    .endif
    dec edi
    movzx eax, cExt[xdi*sizeof(CHR)]                    ;'+' or '-'
    mov dSign, eax
    m2z cExt[xdi*sizeof(CHR)]
    invoke FaExtValid, addr cExt
    .if eax == FALSE
      mov dFail, TRUE
    .elseif dSign == '+'
      invoke AssocRegister, HKEY_LOCAL_MACHINE, addr cExt
      .if eax == FALSE
        mov dFail, TRUE
      .endif
    .elseif dSign == '-'
      invoke AssocUnregister, HKEY_LOCAL_MACHINE, addr cExt, dRestore
    .else
      mov dFail, TRUE
    .endif
  .endw
  invoke SHChangeNotify, SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL
  mov eax, dFail                                        ;0 or 1
  ret
AssocHelperRun endp


; ==================================================================================================
;    List items
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FaItemPtr
; Purpose:    Get a list item.
; Arguments:  Arg1: Index.
; Return:     xax -> FA_ITEM.

FaItemPtr proc dIndex:DWORD
  mov eax, dIndex
  imul eax, eax, sizeof(FA_ITEM)
  lea xcx, FaItems
  add xax, xcx
  ret
FaItemPtr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaItemAdd
; Purpose:    Add a file type to the list (not "adeout", no duplicates).
; Arguments:  Arg1: -> Extension without the dot.
;             Arg2: Flags (FAF_xxx).
; Return:     xax -> New FA_ITEM or NULL.

FaItemAdd proc uses xbx xdi pFileExt:PSTRING, dFlags:DWORD
  invoke StrLength, pFileExt
  .if eax == 0 || eax >= FA_EXT_CHARS || dFaCount >= FA_MAX_ITEMS
    xor eax, eax
    ret
  .endif
  invoke StrIComp, pFileExt, $OfsCStr("adeout")             ;Output pane, not a file type for users
  .if eax == 0
    xor eax, eax
    ret
  .endif
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    invoke StrIComp, addr [xbx].FA_ITEM.cExt, pFileExt
    .if eax == 0
      xor eax, eax
      ret
    .endif
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw
  invoke StrCopy, addr [xbx].FA_ITEM.cExt, pFileExt
  invoke CharLower, addr [xbx].FA_ITEM.cExt
  m2m [xbx].FA_ITEM.dFlags, dFlags, eax
  mov [xbx].FA_ITEM.dOn, FALSE
  mov [xbx].FA_ITEM.dIsAde, FALSE
  mov [xbx].FA_ITEM.dHasProg, FALSE
  m2z CHR ptr [xbx].FA_ITEM.cNow
  inc dFaCount
  mov xax, xbx
  ret
FaItemAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaQuery
; Purpose:    Find out which program Windows uses now for an item.
; Arguments:  Arg1: -> FA_ITEM.
; Return:     Nothing.

FaQuery proc uses xbx pItem:PFA_ITEM
  local cExt[FA_EXT_CHARS + 2]:CHR, cExe[MAX_PATH]:CHR, cOwn[MAX_PATH]:CHR, dSize:DWORD

  mov xbx, pItem
  invoke FaJoin, addr cExt, addr cFaDot, addr [xbx].FA_ITEM.cExt, NULL
  and [xbx].FA_ITEM.dFlags, not FAF_USERCHOICE
  mov [xbx].FA_ITEM.dIsAde, FALSE
  mov [xbx].FA_ITEM.dHasProg, FALSE

  mov dSize, lengthof cExe
  invoke AssocQueryString, ASSOCF_NOTRUNCATE, ASSOCSTR_EXECUTABLE, addr cExt, NULL, \
                           addr cExe, addr dSize
  .if eax == S_OK
    mov [xbx].FA_ITEM.dHasProg, TRUE
    invoke GetModuleFileName, NULL, addr cOwn, lengthof cOwn
    invoke StrIComp, addr cExe, addr cOwn
    .if eax == 0
      mov [xbx].FA_ITEM.dIsAde, TRUE
    .endif
    mov dSize, FA_NOW_CHARS
    invoke AssocQueryString, ASSOCF_NONE, ASSOCSTR_FRIENDLYAPPNAME, addr cExt, NULL, \
                             addr [xbx].FA_ITEM.cNow, addr dSize
    .if eax != S_OK
      invoke StrCopy, addr [xbx].FA_ITEM.cNow, addr szFaWindows
    .endif
  .else
    invoke AppTrStr, addr szFaNotAssoc
    invoke StrCopy, addr [xbx].FA_ITEM.cNow, xax
  .endif

  invoke AssocUserChoiceGet, addr [xbx].FA_ITEM.cExt
  .if eax != FALSE
    or [xbx].FA_ITEM.dFlags, FAF_USERCHOICE
  .endif
  ret
FaQuery endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaStatusText
; Purpose:    Text of the "Opens now with" column, e.g. "qEditor -> ADE".
; Arguments:  Arg1: -> FA_ITEM.
;             Arg2: -> Buffer (FA_NOW_CHARS + 64 CHRs).
; Return:     Nothing.

FaStatusText proc uses xbx pItem:PFA_ITEM, pBuffer:PSTRING
  mov xbx, pItem
  .if [xbx].FA_ITEM.dIsAde != FALSE
    invoke StrCopy, pBuffer, addr szFaAde
  .else
    invoke StrCopy, pBuffer, addr [xbx].FA_ITEM.cNow
    .ifBitSet [xbx].FA_ITEM.dFlags, FAF_USERCHOICE
      invoke AppTrStr, addr szFaWinChoice
      invoke StrCat, pBuffer, xax
    .endif
  .endif
  mov eax, [xbx].FA_ITEM.dOn
  .if eax != [xbx].FA_ITEM.dIsAde
    invoke StrCat, pBuffer, addr cFaArrow
    .if [xbx].FA_ITEM.dOn != FALSE
      invoke StrCat, pBuffer, addr szFaAde
    .else
      invoke AppTrStr, addr szFaRemoved
      invoke StrCat, pBuffer, xax
    .endif
  .endif
  ret
FaStatusText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaFileTypeAdd
; Purpose:    Add an extension to ADE.ini [File Types] (plain text) and to the file types of the
;             running ADE.
; Arguments:  Arg1: -> Application.
;             Arg2: -> Extension without the dot.
; Return:     Nothing.

FaFileTypeAdd proc uses xbx xdi xsi pApp:POINTER, pFileExt:PSTRING
  local pIni:PSTRING, dIndex:DWORD, cName[20]:CHR, cRead[8]:CHR, cValue[FA_EXT_CHARS + 32]:CHR

  mov pIni, $invoke(SupIniFile)
  mov dIndex, 0
  .repeat
    inc dIndex
    lea xdi, cName
    WriteF xdi, "FT¦UD", dIndex
    invoke GetPrivateProfileString, addr szFileTypes, addr cName, addr szSupEmpty, \
                                    addr cRead, lengthof cRead, pIni
  .until eax == 0 || dIndex >= 999
  invoke FaJoin, addr cValue, pFileExt, addr szFaTxtArgs, NULL
  invoke WritePrivateProfileString, addr szFileTypes, addr cName, addr cValue, pIni
  invoke GetFileTypeArgs, addr cValue                   ;Changes cValue, returns ebx and edi
  .if eax != FALSE
    mov xsi, pApp
    OCall [xsi].$Obj(Application).FileTypes::FileTypeCollection.Insert, addr cValue, edi, ebx
  .endif
  ret
FaFileTypeAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FaOpenDefaultApps
; Purpose:    Open Windows' Default apps (Windows 10/11) or Default Programs (Windows 7).
; Arguments:  Arg1: Owner window.
; Return:     Nothing.

FaOpenDefaultApps proc hWnd:HWND
  invoke ShellExecute, hWnd, NULL, $OfsCStr("ms-settings:defaultapps"), NULL, NULL, SW_SHOWNORMAL
  .if xax <= 32
    invoke ShellExecute, hWnd, NULL, $OfsCStr("control.exe"), \
                         $OfsCStr("/name Microsoft.DefaultPrograms"), NULL, SW_SHOWNORMAL
  .endif
  ret
FaOpenDefaultApps endp


; ==================================================================================================
; FileAssocDialog implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.AddExtension
; Purpose:    Add the extension of the edit control to the list (checked).
; Arguments:  None.
; Return:     Nothing.

Method FileAssocDialog.AddExtension, uses xbx xdi xsi
  local cBuffer[40]:CHR, hEdit:HWND

  SetObject xsi
  mov hEdit, $invoke(GetDlgItem, [xsi].hWnd, IDC_FA_NEWEXT)
  invoke GetWindowText, hEdit, addr cBuffer, lengthof cBuffer
  lea xdi, cBuffer
  .while CHR ptr [xdi] == ' ' || CHR ptr [xdi] == '.'
    add xdi, sizeof(CHR)
  .endw
  invoke StrLength, xdi
  .while eax != 0
    .break .if CHR ptr [xdi + xax*sizeof(CHR) - sizeof(CHR)] != ' '
    dec eax
    m2z CHR ptr [xdi + xax*sizeof(CHR)]
  .endw
  invoke FaExtValid, xdi
  .if eax == FALSE
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONWARNING, MSG_FA_EXT_INVALID, NULL, NULL, NULL
    invoke SetFocus, hEdit
    ExitMethod
  .endif
  invoke CharLower, xdi
  invoke FaItemAdd, xdi, FAF_ADDED
  .if xax == NULL
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONWARNING, MSG_FA_EXT_PRESENT, xdi, NULL, NULL
    invoke SetFocus, hEdit
    ExitMethod
  .endif
  mov xbx, xax
  invoke FaQuery, xbx
  mov [xbx].FA_ITEM.dOn, TRUE
  mov ebx, dFaCount
  dec ebx
  OCall xsi.RowInsert, ebx
  invoke GetDlgItem, [xsi].hWnd, IDC_FA_LIST
  invoke SendMessage, xax, LVM_ENSUREVISIBLE, ebx, FALSE
  invoke SetWindowText, hEdit, addr szSupEmpty
  OCall xsi.StatusUpdate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.Apply
; Purpose:    Register or remove the changed file types.
; Arguments:  None.
; Return:     eax = TRUE if the dialog may close, FALSE if the user cancelled.

Method FileAssocDialog.Apply, uses xbx xdi xsi
  local dAllUsers:DWORD, dRestore:DWORD, dDelUc:DWORD, dChanges:DWORD, pIni:PSTRING
  local cList[1024]:CHR, cCmd[2048]:CHR

  SetObject xsi
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_FA_ALL
  mov dAllUsers, eax
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_FA_RESTORE
  mov dRestore, eax

  ;Options
  mov pIni, $invoke(SupIniFile)
  lea xax, cFaZero
  lea xcx, cFaOne
  .if dAllUsers != FALSE
    mov xax, xcx
  .endif
  invoke WritePrivateProfileString, addr szFaSection, addr szFaAllUsers, xax, pIni
  lea xax, cFaZero
  lea xcx, cFaOne
  .if dRestore != FALSE
    mov xax, xcx
  .endif
  invoke WritePrivateProfileString, addr szFaSection, addr szFaRestore, xax, pIni

  ;Batch files would no longer run on a double click
  m2z cList
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    .if [xbx].FA_ITEM.dOn != FALSE && [xbx].FA_ITEM.dIsAde == FALSE
      invoke StrIComp, addr [xbx].FA_ITEM.cExt, $OfsCStr("bat")
      .if eax != 0
        invoke StrIComp, addr [xbx].FA_ITEM.cExt, $OfsCStr("cmd")
      .endif
      .if eax == 0
        .if cList != 0
          invoke StrCat, addr cList, addr cFaSep
        .endif
        invoke StrCat, addr cList, addr cFaDot
        invoke StrCat, addr cList, addr [xbx].FA_ITEM.cExt
      .endif
    .endif
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw
  .if cList != 0
    invoke AppMsgBoxF, [xsi].hWnd, MB_YESNO or MB_ICONWARNING, MSG_FA_RUN_WARN, addr cList, NULL, NULL
    .if eax != IDYES
      xor eax, eax
      ExitMethod
    .endif
  .endif

  ;Windows' own choices of the changed types
  mov dDelUc, FALSE
  m2z cList
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    mov eax, [xbx].FA_ITEM.dOn
    .if eax != [xbx].FA_ITEM.dIsAde
      .ifBitSet [xbx].FA_ITEM.dFlags, FAF_USERCHOICE
        .if cList != 0
          invoke StrCat, addr cList, addr cFaSep
        .endif
        invoke StrCat, addr cList, addr cFaDot
        invoke StrCat, addr cList, addr [xbx].FA_ITEM.cExt
      .endif
    .endif
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw
  .if cList != 0
    invoke AppMsgBoxF, [xsi].hWnd, MB_YESNOCANCEL or MB_ICONQUESTION, MSG_FA_UC_ASK, addr cList, NULL, NULL
    .if eax == IDCANCEL
      xor eax, eax
      ExitMethod
    .elseif eax == IDYES
      mov dDelUc, TRUE
    .endif
  .endif

  ;New file types to ADE.ini
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    .ifBitSet [xbx].FA_ITEM.dFlags, FAF_ADDED
      .if [xbx].FA_ITEM.dOn != FALSE
        invoke FaFileTypeAdd, [xsi].pOwner, addr [xbx].FA_ITEM.cExt
        and [xbx].FA_ITEM.dFlags, not FAF_ADDED
      .endif
    .endif
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw

  ;Registry
  .if dAllUsers != FALSE
    invoke FaHklmWritable
    mov dAllUsers, eax                                  ;TRUE = direct, FALSE = elevated helper
    m2z cCmd
    invoke StrCopy, addr cCmd, addr szFaHelperSw
    .if dRestore != FALSE
      invoke StrCat, addr cCmd, $OfsCStr(" R")
    .else
      invoke StrCat, addr cCmd, $OfsCStr(" N")
    .endif
    mov dChanges, FALSE                                 ;Changes for the helper
    lea xbx, FaItems
    xor edi, edi
    .while edi < dFaCount
      mov eax, [xbx].FA_ITEM.dOn
      .if eax != [xbx].FA_ITEM.dIsAde
        ;An entry of ADE for the current user would hide the one for all users
        invoke AssocUnregister, HKEY_CURRENT_USER, addr [xbx].FA_ITEM.cExt, dRestore
        .if dAllUsers != FALSE
          .if [xbx].FA_ITEM.dOn != FALSE
            invoke AssocRegister, HKEY_LOCAL_MACHINE, addr [xbx].FA_ITEM.cExt
          .else
            invoke AssocUnregister, HKEY_LOCAL_MACHINE, addr [xbx].FA_ITEM.cExt, dRestore
          .endif
        .else
          invoke StrCat, addr cCmd, addr cFaSpace
          invoke StrCat, addr cCmd, addr [xbx].FA_ITEM.cExt
          lea xax, cFaMinus
          .if [xbx].FA_ITEM.dOn != FALSE
            lea xax, cFaPlus
          .endif
          invoke StrCat, addr cCmd, xax
          mov dChanges, TRUE
        .endif
      .endif
      add xbx, sizeof(FA_ITEM)
      inc edi
    .endw
    .if dAllUsers == FALSE && dChanges != FALSE
      invoke FaRunElevated, [xsi].hWnd, addr cCmd
      .if eax == FALSE
        invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_FA_ELEVATE_FAIL, NULL, NULL, NULL
      .endif
    .endif
  .else
    lea xbx, FaItems
    xor edi, edi
    .while edi < dFaCount
      mov eax, [xbx].FA_ITEM.dOn
      .if eax != [xbx].FA_ITEM.dIsAde
        .if [xbx].FA_ITEM.dOn != FALSE
          invoke AssocRegister, HKEY_CURRENT_USER, addr [xbx].FA_ITEM.cExt
        .else
          invoke AssocUnregister, HKEY_CURRENT_USER, addr [xbx].FA_ITEM.cExt, dRestore
        .endif
      .endif
      add xbx, sizeof(FA_ITEM)
      inc edi
    .endw
  .endif

  ;Windows' own choices
  .if dDelUc != FALSE
    m2z cList
    lea xbx, FaItems
    xor edi, edi
    .while edi < dFaCount
      mov eax, [xbx].FA_ITEM.dOn
      .if eax != [xbx].FA_ITEM.dIsAde
        .ifBitSet [xbx].FA_ITEM.dFlags, FAF_USERCHOICE
          invoke AssocUserChoiceDelete, addr [xbx].FA_ITEM.cExt
          .if eax == FALSE
            .if cList != 0
              invoke StrCat, addr cList, addr cFaSep
            .endif
            invoke StrCat, addr cList, addr cFaDot
            invoke StrCat, addr cList, addr [xbx].FA_ITEM.cExt
          .endif
        .endif
      .endif
      add xbx, sizeof(FA_ITEM)
      inc edi
    .endw
    .if cList != 0
      invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONWARNING, MSG_FA_UC_FAIL, addr cList, NULL, NULL
    .endif
  .endif
  invoke SHChangeNotify, SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL

  ;Show what Windows does now
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    invoke FaQuery, xbx
    m2m [xbx].FA_ITEM.dOn, [xbx].FA_ITEM.dIsAde, eax
    OCall xsi.RowUpdate, edi
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw
  OCall xsi.StatusUpdate
  invoke AppTrStr, addr szFaUpdated
  invoke SetDlgItemText, [xsi].hWnd, IDC_FA_STATUS, xax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.CheckAll
; Purpose:    Check all rows, or only ADE's own types.
; Arguments:  Arg1: TRUE = all, FALSE = ADE's own types only.
; Return:     Nothing.

Method FileAssocDialog.CheckAll, uses xbx xdi xsi, dOthers:DWORD
  SetObject xsi
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    mov eax, dOthers
    .ifBitSet [xbx].FA_ITEM.dFlags, FAF_ADE
      mov eax, TRUE
    .endif
    mov [xbx].FA_ITEM.dOn, eax
    OCall xsi.RowUpdate, edi
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw
  OCall xsi.StatusUpdate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.CtlsSet
; Purpose:    Fill the list and set the options.
; Arguments:  None.
; Return:     eax = TRUE.

Method FileAssocDialog.CtlsSet, uses xbx xdi xsi
  local hList:HWND, LVC:LVCOLUMN, LVG:LVGROUP, Rect:RECT, pIni:PSTRING

  SetObject xsi
  mov hList, $invoke(GetDlgItem, [xsi].hWnd, IDC_FA_LIST)
  invoke SendMessage, hList, LVM_SETEXTENDEDLISTVIEWSTYLE, \
                      LVS_EX_CHECKBOXES or LVS_EX_FULLROWSELECT, \
                      LVS_EX_CHECKBOXES or LVS_EX_FULLROWSELECT

  ;Columns: Extension 20%, File type 38%, Opens now with the rest
  invoke GetClientRect, hList, addr Rect
  invoke AdeMetric, SM_CXVSCROLL
  mov ebx, Rect.right
  sub ebx, eax                                          ;ebx = width without the scrollbar
  mov LVC.mask_, LVCF_TEXT or LVCF_WIDTH
  mov eax, ebx
  imul eax, eax, 20
  xor edx, edx
  mov ecx, 100
  div ecx
  mov edi, eax
  mov LVC.cx_, eax
  invoke AppTrStr, $OfsCStr("Extension")
  mov LVC.pszText, xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, 0, addr LVC
  mov eax, ebx
  imul eax, eax, 38
  xor edx, edx
  mov ecx, 100
  div ecx
  add edi, eax
  mov LVC.cx_, eax
  invoke AppTrStr, $OfsCStr("File type")
  mov LVC.pszText, xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, 1, addr LVC
  sub ebx, edi
  mov LVC.cx_, ebx
  invoke AppTrStr, $OfsCStr("Opens now with")
  mov LVC.pszText, xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, 2, addr LVC

  ;Groups
  invoke SendMessage, hList, LVM_ENABLEGROUPVIEW, TRUE, 0
  mov LVG.cbSize, sizeof(LVGROUP)
  mov LVG.mask_, LVGF_HEADER or LVGF_GROUPID
  invoke AppTrStr, $OfsCStr("ADE files")
  mov LVG.pszHeader, xax
  mov LVG.iGroupId, FA_GROUP_ADE
  invoke SendMessage, hList, LVM_INSERTGROUP, -1, addr LVG
  invoke AppTrStr, $OfsCStr("Other file types")
  mov LVG.pszHeader, xax
  mov LVG.iGroupId, FA_GROUP_OTHER
  invoke SendMessage, hList, LVM_INSERTGROUP, -1, addr LVG

  ;Items: ADE's own types, then the file types of ADE.ini
  mov dFaCount, 0
  invoke FaItemAdd, $OfsCStr("adewsp"), FAF_ADE
  invoke FaItemAdd, $OfsCStr("adesln"), FAF_ADE
  invoke FaItemAdd, $OfsCStr("adeprj"), FAF_ADE
  mov xax, [xsi].pOwner
  lea xbx, [xax].$Obj(Application).FileTypes
  xor edi, edi
  .while edi < [xbx].$Obj(FileTypeCollection).dCount
    OCall xbx::FileTypeCollection.ItemAt, edi
    .if xax != NULL
      invoke FaItemAdd, [xax].FILETYPEINFOEX.pExtension, 0
    .endif
    inc edi
  .endw

  ;State: checked if ADE opens it now; ADE's own types also if no program opens them
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    invoke FaQuery, xbx
    m2m [xbx].FA_ITEM.dOn, [xbx].FA_ITEM.dIsAde, eax
    .ifBitSet [xbx].FA_ITEM.dFlags, FAF_ADE
      .if [xbx].FA_ITEM.dHasProg == FALSE
        mov [xbx].FA_ITEM.dOn, TRUE
      .endif
    .endif
    OCall xsi.RowInsert, edi
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw

  ;Options
  mov pIni, $invoke(SupIniFile)
  invoke GetPrivateProfileInt, addr szFaSection, addr szFaAllUsers, 0, pIni
  mov edx, IDC_FA_USER
  .if eax != 0
    mov edx, IDC_FA_ALL
  .endif
  mov eax, edx
  invoke CheckRadioButton, [xsi].hWnd, IDC_FA_USER, IDC_FA_ALL, eax
  invoke GetPrivateProfileInt, addr szFaSection, addr szFaRestore, 1, pIni
  .if eax != 0
    mov eax, BST_CHECKED
  .endif
  invoke CheckDlgButton, [xsi].hWnd, IDC_FA_RESTORE, eax

  invoke GetDlgItem, [xsi].hWnd, IDC_FA_NEWEXT
  mov xbx, xax
  invoke SendMessage, xbx, EM_LIMITTEXT, FA_EXT_MAX + 1, 0
  invoke SendMessage, xbx, EM_SETCUEBANNER, FALSE, $OfsCStrW(".def")
  OCall xsi.StatusUpdate
  invoke AppTrDialog, [xsi].hWnd
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.Init
; Purpose:    Initialize the FileAssocDialog object.
; Arguments:  Arg1: -> Owner object (Application).
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method FileAssocDialog.Init, uses xsi, pOwner:POINTER, hParent:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_DLG_FILEASSOC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method FileAssocDialog.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use: lParam

  SetObject xsi
  LoWord(wParam)
  .if ax == IDOK
    ;Enter in the extension box adds the extension
    invoke GetDlgItem, [xsi].hWnd, IDC_FA_NEWEXT
    mov xbx, xax
    invoke GetFocus
    .if xax == xbx
      invoke GetWindowTextLength, xbx
      .if eax != 0
        OCall xsi.AddExtension
        xor eax, eax
        ExitMethod
      .endif
    .endif
    OCall xsi.Apply
    .if eax != FALSE
      OCall xsi.DestroyDialog, IDOK
    .endif
  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, IDCANCEL
  .elseif ax == IDC_FA_APPLY
    OCall xsi.Apply
  .elseif ax == IDC_FA_ADD
    OCall xsi.AddExtension
  .elseif ax == IDC_FA_SELALL
    OCall xsi.CheckAll, TRUE
  .elseif ax == IDC_FA_ADEONLY
    OCall xsi.CheckAll, FALSE
  .elseif ax == IDC_FA_DEFAPPS
    invoke FaOpenDefaultApps, [xsi].hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message: a check box of the list was clicked.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> NMHDR).
; Return:     eax = Zero.

Method FileAssocDialog.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use: wParam

  SetObject xsi
  mov xbx, lParam
  .if [xbx].NMHDR.idFrom == IDC_FA_LIST && dFaFilling == FALSE
    .if [xbx].NMHDR.code == LVN_ITEMCHANGED
      .ifBitSet [xbx].NMLISTVIEW.uChanged, LVIF_STATE
        mov eax, [xbx].NMLISTVIEW.uNewState
        xor eax, [xbx].NMLISTVIEW.uOldState
        .ifBitSet eax, LVIS_STATEIMAGEMASK
          mov edi, [xbx].NMLISTVIEW.iItem
          .if edi < dFaCount
            invoke FaItemPtr, edi
            mov ecx, [xbx].NMLISTVIEW.uNewState
            and ecx, LVIS_STATEIMAGEMASK
            xor edx, edx
            .if ecx == 2000h                            ;State image 2 = checked
              inc edx
            .endif
            mov [xax].FA_ITEM.dOn, edx
            OCall xsi.RowUpdate, edi
            OCall xsi.StatusUpdate
          .endif
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.RowInsert
; Purpose:    Insert the row of a list item (at the end, in its group).
; Arguments:  Arg1: Item index.
; Return:     Nothing.

Method FileAssocDialog.RowInsert, uses xbx xsi, dIndex:DWORD
  local LVI:LVITEM, cText[FA_EXT_CHARS + 2]:CHR

  SetObject xsi
  invoke FaItemPtr, dIndex
  mov xbx, xax
  invoke FaJoin, addr cText, addr cFaDot, addr [xbx].FA_ITEM.cExt, NULL
  mov LVI.mask_, LVIF_TEXT or LVIF_PARAM or LVIF_GROUPID
  m2m LVI.iItem, dIndex, eax
  mov LVI.iSubItem, 0
  lea xax, cText
  mov LVI.pszText, xax
  mov eax, dIndex
  mov LVI.lParam, xax
  mov LVI.iGroupId, FA_GROUP_OTHER
  .ifBitSet [xbx].FA_ITEM.dFlags, FAF_ADE
    mov LVI.iGroupId, FA_GROUP_ADE
  .endif
  mov dFaFilling, TRUE
  invoke GetDlgItem, [xsi].hWnd, IDC_FA_LIST
  mov xcx, xax
  invoke SendMessage, xcx, LVM_INSERTITEM, 0, addr LVI
  mov dFaFilling, FALSE
  OCall xsi.RowUpdate, dIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.RowUpdate
; Purpose:    Show the texts and the check box of a list item.
; Arguments:  Arg1: Item index.
; Return:     Nothing.

Method FileAssocDialog.RowUpdate, uses xbx xdi xsi, dIndex:DWORD
  local LVI:LVITEM, cText[FA_NOW_CHARS + 64]:CHR

  SetObject xsi
  invoke FaItemPtr, dIndex
  mov xbx, xax
  mov xdi, $invoke(GetDlgItem, [xsi].hWnd, IDC_FA_LIST)
  mov dFaFilling, TRUE

  invoke FaTypeName, addr [xbx].FA_ITEM.cExt, addr cText, TRUE
  mov LVI.iSubItem, 1
  lea xax, cText
  mov LVI.pszText, xax
  invoke SendMessage, xdi, LVM_SETITEMTEXT, dIndex, addr LVI

  invoke FaStatusText, xbx, addr cText
  mov LVI.iSubItem, 2
  lea xax, cText
  mov LVI.pszText, xax
  invoke SendMessage, xdi, LVM_SETITEMTEXT, dIndex, addr LVI

  mov LVI.stateMask, LVIS_STATEIMAGEMASK
  mov eax, [xbx].FA_ITEM.dOn
  inc eax                                               ;State image 1 = unchecked, 2 = checked
  shl eax, 12
  mov LVI.state, eax
  invoke SendMessage, xdi, LVM_SETITEMSTATE, dIndex, addr LVI
  mov dFaFilling, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileAssocDialog.StatusUpdate
; Purpose:    Show the number of changes that are not applied yet.
; Arguments:  None.
; Return:     Nothing.

Method FileAssocDialog.StatusUpdate, uses xbx xdi xsi
  local dCount:DWORD, cText[64]:CHR

  SetObject xsi
  mov dCount, 0
  lea xbx, FaItems
  xor edi, edi
  .while edi < dFaCount
    mov eax, [xbx].FA_ITEM.dOn
    .if eax != [xbx].FA_ITEM.dIsAde
      inc dCount
    .endif
    add xbx, sizeof(FA_ITEM)
    inc edi
  .endw
  .if dCount == 0
    invoke AppTrStr, addr szFaNoChanges
  .elseif dCount == 1
    invoke AppTrStr, addr szFaOneChange
  .else
    lea xdi, cText
    WriteF xdi, "¦UD ", dCount
    invoke AppTrStr, $OfsCStr("changes not applied")
    invoke StrCat, addr cText, xax
    lea xax, cText
  .endif
  invoke SetDlgItemText, [xsi].hWnd, IDC_FA_STATUS, xax
MethodEnd
