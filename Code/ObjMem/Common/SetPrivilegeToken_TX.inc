; ==================================================================================================
; Title:      SetPrivilegeToken_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


TypeOpenProcessToken      typedef proto :HANDLE, :DWORD, :POINTER
TypeLookupPrivilegeValue  typedef proto :POINTER, :POINTER, :POINTER
TypeAdjustTokenPrivileges typedef proto :HANDLE, :DWORD, :POINTER, :DWORD, :POINTER, :POINTER

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $LookupPrivilegeValue textequ <"LookupPrivilegeValueW">
else
  $LookupPrivilegeValue textequ <"LookupPrivilegeValueA">
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPrivilegeTokenA / SetPrivilegeTokenW
; Purpose:    Enable privilege tokens.
; Arguments:  Arg1: Process handle.
;             Arg2: -> Privilege name (string).
;             Arg3: Enable = TRUE, disable = FALSE.
; Return:     eax = Zero if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx hProcess:HANDLE, pPrivilegeName:POINTER, dEnable:DWORD
  local TokenPriv:TOKEN_PRIVILEGES, PrevTokenPriv:TOKEN_PRIVILEGES
  local luid:LUID, hToken:HANDLE, dReturnLenght:DWORD
  local hLibrary:HANDLE
  local pOpenProcessToken:POINTER, pLookupPrivilegeValue:POINTER, pAdjustTokenPrivileges:POINTER

  .if $invoke(IsWinNT) != FALSE
    invoke LoadLibrary, $OfsCStr("Advapi32.dll")
    .if xax != 0
      mov hLibrary, xax

      ;Load the NT only functions
      invoke GetProcAddress, hLibrary, $OfsCStrA("OpenProcessToken")
      mov pOpenProcessToken, xax
      invoke GetProcAddress, hLibrary, $OfsCStrA($LookupPrivilegeValue)
      mov pLookupPrivilegeValue, xax
      invoke GetProcAddress, hLibrary, $OfsCStrA("AdjustTokenPrivileges")
      mov pAdjustTokenPrivileges, xax

      ;Get the token for this process
      invoke TypeOpenProcessToken ptr pOpenProcessToken, \
             hProcess, TOKEN_ADJUST_PRIVILEGES or TOKEN_QUERY, addr hToken

      invoke TypeLookupPrivilegeValue ptr pLookupPrivilegeValue, NULL, pPrivilegeName, addr luid
      .if eax != 0
        ;Get current privilege setting
        mov TokenPriv.PrivilegeCount, 1
        m2m TokenPriv.Privileges.Luid.LowPart, luid.LowPart, eax
        m2m TokenPriv.Privileges.Luid.HighPart, luid.HighPart, ecx
        m2z TokenPriv.Privileges.Attributes
        invoke TypeAdjustTokenPrivileges ptr pAdjustTokenPrivileges, hToken, FALSE, \
               addr TokenPriv, sizeof(TokenPriv), addr PrevTokenPriv, addr dReturnLenght
        .if eax != 0
          ;Set privilege based on previous setting
          mov PrevTokenPriv.PrivilegeCount, 1
          m2m PrevTokenPriv.Privileges.Luid.LowPart, luid.LowPart, eax
          m2m PrevTokenPriv.Privileges.Luid.HighPart, luid.HighPart, ecx
          .if dEnable != FALSE
            BitSet PrevTokenPriv.Privileges.Attributes, SE_PRIVILEGE_ENABLED
          .else
            BitClr PrevTokenPriv.Privileges.Attributes, SE_PRIVILEGE_ENABLED
          .endif
          invoke TypeAdjustTokenPrivileges ptr pAdjustTokenPrivileges, \
                 hToken, FALSE, addr PrevTokenPriv, dReturnLenght, NULL, NULL
        .endif
      .endif
      mov ebx, eax                                    ;Save result value
      invoke CloseHandle, hToken                      ;Close the handle
      invoke FreeLibrary, hLibrary                    ;Free Advapi32 library
      mov eax, ebx                                    ;Restore result value
    .endif
  .endif
  ret
ProcName endp
