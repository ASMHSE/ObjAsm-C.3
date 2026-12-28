; ==================================================================================================
; Title:      MemView3D_List.inc
; Author:     G. Friedrich
; Version:    See MemView3D.asm
; Purpose:    List of the running programs.
; Notes:      - Sorted by the private memory, the largest first. Programs that Windows does not allow to
;               read are at the end.
; ==================================================================================================


MemListID           equ   900043                        ;Used only in this application

LIST_PROGRAMS       equ   2000
LIST_FIND_CHARS     equ   40

MEMPROGRAM struc
  r4Private     REAL4     ?                             ;Private memory, -1 = may not be read
  dPid          DWORD     ?
  bWow64        DWORD     ?                             ;32 bit program on a 64 bit Windows
  dUnused       DWORD     ?
  cName         CHR       64 dup(?)
MEMPROGRAM ends

Object MemList, MemListID, Primer
  RedefineMethod  Done
  StaticMethod    Filter,           POINTER
  StaticMethod    FindName,         POINTER
  StaticMethod    FindPid,          DWORD
  StaticMethod    GetShown,         DWORD
  RedefineMethod  Init,             POINTER
  StaticMethod    Read

  DefineVariable  pPrograms,        POINTER,      NULL    ;LIST_PROGRAMS MEMPROGRAMs, not sorted
  DefineVariable  dPrograms,        DWORD,        0
  DefineVariable  dShown,           DWORD,        0
  DefineVariable  Order,            DWORD,        LIST_PROGRAMS dup(0)
  DefineVariable  Shown,            DWORD,        LIST_PROGRAMS dup(0)  ;Those that match the filter
ObjectEnd

.code
; ==================================================================================================
;    MemList implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     MemList.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method MemList.Done, uses xsi
  SetObject xsi
  .if [xsi].pPrograms != NULL
    invoke VirtualFree, [xsi].pPrograms, 0, MEM_RELEASE
    m2z [xsi].pPrograms
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemList.Filter
; Purpose:    Find the programs that contain a text in their name.
; Arguments:  Arg1: -> Text, empty = all.
; Return:     Nothing.

Method MemList.Filter, uses xbx xdi xsi, pText:POINTER
  SetObject xsi
  mov [xsi].dShown, 0
  xor ebx, ebx
  .while ebx < [xsi].dPrograms
    mov edi, [xsi + sizeof(DWORD)*xbx].$Obj(MemList).Order
    mov xcx, pText
    mov eax, TRUE
    .if CHR ptr [xcx] != 0
      imul eax, edi, sizeof MEMPROGRAM
      add xax, [xsi].pPrograms
      invoke StrStrIW, addr [xax].MEMPROGRAM.cName, pText
      .if xax != NULL
        mov eax, TRUE
      .endif
    .endif
    .if eax != FALSE
      mov eax, [xsi].dShown
      mov [xsi + sizeof(DWORD)*xax].$Obj(MemList).Shown, edi
      inc [xsi].dShown
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemList.FindName
; Purpose:    Find a program by its name.
; Arguments:  Arg1: -> Name with or without ".exe".
; Return:     xax -> MEMPROGRAM or NULL. Several ones: the largest.

Method MemList.FindName, uses xbx xdi xsi, pName:POINTER
  local cFull[128]:CHR

  SetObject xsi
  invoke wsprintf, addr cFull, $OfsCStr("%.100s.exe"), pName
  xor ebx, ebx
  .while ebx < [xsi].dPrograms
    imul edi, [xsi + sizeof(DWORD)*xbx].$Obj(MemList).Order, sizeof MEMPROGRAM
    add xdi, [xsi].pPrograms
    invoke lstrcmpi, addr [xdi].MEMPROGRAM.cName, pName
    .if eax != 0
      invoke lstrcmpi, addr [xdi].MEMPROGRAM.cName, addr cFull
    .endif
    .if eax == 0
      mov xax, xdi
      ExitMethod
    .endif
    inc ebx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemList.FindPid
; Purpose:    Find a program by its process ID.
; Arguments:  Arg1: Process ID.
; Return:     xax -> MEMPROGRAM or NULL.

Method MemList.FindPid, uses xsi, dProcessId:DWORD
  SetObject xsi
  mov xax, [xsi].pPrograms
  mov ecx, [xsi].dPrograms
  mov edx, dProcessId
  .while ecx != 0
    .if edx == [xax].MEMPROGRAM.dPid
      ExitMethod
    .endif
    add xax, sizeof MEMPROGRAM
    dec ecx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemList.GetShown
; Purpose:    Get a line of the list.
; Arguments:  Arg1: Line, has to be lower than dShown.
; Return:     xax -> MEMPROGRAM.

Method MemList.GetShown, uses xsi, dLine:DWORD
  SetObject xsi
  mov eax, dLine
  imul eax, [xsi + sizeof(DWORD)*xax].$Obj(MemList).Shown, sizeof MEMPROGRAM
  add xax, [xsi].pPrograms
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemList.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pPrograms = NULL if it failed.

Method MemList.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].pPrograms, $invoke(VirtualAlloc, NULL, LIST_PROGRAMS*sizeof(MEMPROGRAM), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemList.Read
; Purpose:    Read the list of the running programs.
; Arguments:  None.
; Return:     Nothing. Filter has to be called afterwards.

Method MemList.Read, uses xbx xdi xsi
  local Entry:PROCESSENTRY32W, hSnap:HANDLE, hProcess:HANDLE, bMore:DWORD

  SetObject xsi
  mov [xsi].dPrograms, 0
  mov [xsi].dShown, 0
  mov hSnap, $invoke(CreateToolhelp32Snapshot, TH32CS_SNAPPROCESS, 0)
  .if xax == INVALID_HANDLE_VALUE
    ExitMethod
  .endif
  mov Entry.dwSize, sizeof Entry
  invoke Process32FirstW, hSnap, addr Entry
  mov bMore, eax
  mov xbx, [xsi].pPrograms
  .while bMore != FALSE && [xsi].dPrograms < LIST_PROGRAMS
    .if Entry.th32ProcessID != 0
      m2m [xbx].MEMPROGRAM.dPid, Entry.th32ProcessID, eax
      m2z [xbx].MEMPROGRAM.bWow64
      m2m [xbx].MEMPROGRAM.r4Private, $CReal4(-1.0), eax
      invoke lstrcpyn, addr [xbx].MEMPROGRAM.cName, addr Entry.szExeFile, 64
      ;Only the right to query is needed for this
      mov hProcess, $invoke(OpenProcess, PROCESS_QUERY_INFORMATION, FALSE, Entry.th32ProcessID)
      .if xax != 0
        invoke ReadPrivate, hProcess
        movss [xbx].MEMPROGRAM.r4Private, xmm0
        invoke IsWow64Process, hProcess, addr [xbx].MEMPROGRAM.bWow64
        invoke CloseHandle, hProcess
      .endif
      ;Insert it. Order of REAL4 = order of SDWORD, also for the only negative value
      mov ecx, [xsi].dPrograms
      mov edi, SDWORD ptr [xbx].MEMPROGRAM.r4Private
      .while ecx != 0
        imul eax, [xsi + sizeof(DWORD)*xcx - sizeof(DWORD)].$Obj(MemList).Order, sizeof MEMPROGRAM
        add xax, [xsi].pPrograms
        .break .if edi <= SDWORD ptr [xax].MEMPROGRAM.r4Private
        m2m [xsi + sizeof(DWORD)*xcx].$Obj(MemList).Order, [xsi + sizeof(DWORD)*xcx - sizeof(DWORD)].$Obj(MemList).Order, eax
        dec ecx
      .endw
      mov eax, [xsi].dPrograms
      mov [xsi + sizeof(DWORD)*xcx].$Obj(MemList).Order, eax
      inc [xsi].dPrograms
      add xbx, sizeof MEMPROGRAM
    .endif
    invoke Process32NextW, hSnap, addr Entry
    mov bMore, eax
  .endw
  invoke CloseHandle, hSnap
MethodEnd
