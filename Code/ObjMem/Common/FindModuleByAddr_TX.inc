; ==================================================================================================
; Title:      FindModuleByAddr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


% include &IncPath&Windows\Psapi.inc

TypeEnumProcessModules   typedef proto :HANDLE, :POINTER, :DWORD, :POINTER
TypeGetModuleInformation typedef proto :HANDLE, :HANDLE, :POINTER, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  FindModuleByAddrA / FindModuleByAddrW
; Purpose:    Find the module name from an address on a WinNT system.
; Arguments:  Arg1: Address.
;             Arg2: -> Module name buffer.
; Return:     eax = Number of characters copied into the buffer.

.code
align ALIGN_CODE
ProcName proc uses xdi xsi xbx pAddress:POINTER, pModuleName:POINTER
  local dPID:DWORD
  local hProcess:HANDLE
  local hMods[1024]:HANDLE
  local cbNeeded:DWORD
  local ModInfo:MODULEINFO
  local hModule:HANDLE
  local hLib:HANDLE
  local pEnumProcessModules:POINTER
  local pGetModuleInformation:POINTER
  local cModName[MAX_PATH]:CHR

  invoke GetModuleHandle, 0                             ;Important to ensure that
  invoke LoadLibrary, $OfsCStr("psapi.dll")             ;  LoadLibrary works well
  test xax, xax
  jnz @F
  ret
@@:
  mov hLib, xax
  invoke GetProcAddress, hLib, $OfsCStrA("EnumProcessModules")
  mov pEnumProcessModules, xax
  test xax, xax
  jnz @F
  ret
@@:
  invoke GetProcAddress, hLib, $OfsCStrA("GetModuleInformation")
  mov [pGetModuleInformation], xax
  test xax, xax
  jnz @F
  ret
@@:

  mov xax, pModuleName
  m2z CHR ptr [xax]                                     ;Set terminating zero

  mov xbx, pAddress
  invoke GetCurrentProcessId
  mov dPID, eax
  invoke OpenProcess, PROCESS_QUERY_INFORMATION + PROCESS_VM_READ, FALSE, dPID
  mov hProcess, xax

  invoke TypeEnumProcessModules ptr pEnumProcessModules, hProcess, addr hMods, sizeof(hMods), \
                                                         addr cbNeeded
  test xax, xax
  jz @@Done
    mov edi, cbNeeded
    shr xdi, $Log2(sizeof(HANDLE))                      ;xdi = number of modules
    lea xax, hMods
    mov xsi, xax
@@L1:
    mov xax, [xsi]
    mov hModule, xax
    add xsi, sizeof(HANDLE)

    invoke TypeGetModuleInformation ptr pGetModuleInformation, hProcess, hModule, addr ModInfo, \
                                                               sizeof(MODULEINFO)
    test xax, xax
    jz @@Done
    cmp xbx, ModInfo.lpBaseOfDll
    jae @@L2
      dec xdi
      or xdi, xdi
      jz @@Done
      jmp @@L1
@@L2:
      mov eax, ModInfo.SizeOfImage
      add xax, ModInfo.lpBaseOfDll
      cmp xbx, xax
      jb @@L3
      dec xdi
      or xdi, xdi
      jz @@Done
      jmp @@L1
@@L3:
    invoke GetModuleFileName, hModule, addr cModName, lengthof cModName
    invoke GetFileTitle, addr cModName, pModuleName, lengthof cModName

@@Done:
  invoke CloseHandle, hProcess
  invoke FreeLibrary, hLib
  invoke StrLength, pModuleName
  ret
ProcName endp
