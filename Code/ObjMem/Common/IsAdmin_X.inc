; ==================================================================================================
; Title:      IsAdmin_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  IsAdmin
; Purpose:    Check if the current user has administrator rights.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

.code
align ALIGN_CODE
IsAdmin proc uses xbx xdi xsi
  local hCurrentThread:HANDLE, hAccessToken:HANDLE, hCurrentProcess:HANDLE
  local dInfoBufferSize:DWORD, pInfoBuffer:POINTER, dSuccess:DWORD
  local psidAdministrators:POINTER
  local siaNtAuthority:SID_IDENTIFIER_AUTHORITY

  mov hCurrentThread, $invoke(GetCurrentThread)
  invoke OpenThreadToken, hCurrentThread, TOKEN_QUERY, TRUE, addr hAccessToken
  .if eax == 0
    invoke GetLastError
    .if eax != ERROR_NO_TOKEN
      xor eax, eax
      ret
    .endif
    mov hCurrentProcess, $invoke(GetCurrentProcess)
    invoke OpenProcessToken, hCurrentProcess, TOKEN_QUERY, addr hAccessToken
    .if xax == FALSE
      ret
    .endif
  .endif
  invoke GetTokenInformation, hAccessToken, TokenGroups, NULL, NULL, addr dInfoBufferSize
  .if dInfoBufferSize > 0
    invoke GlobalAlloc, GMEM_FIXED, dInfoBufferSize
    mov pInfoBuffer, xax
    invoke GetTokenInformation, hAccessToken, TokenGroups, pInfoBuffer, \
                                dInfoBufferSize, addr dInfoBufferSize
  .endif
  mov dSuccess, eax
  invoke CloseHandle, hAccessToken

  .if dSuccess == FALSE
    xor eax, eax
    ret
  .endif

  ;Copy SECURITY_NT_AUTHORITY into siaNtAuthority
  m2z DWORD ptr [siaNtAuthority]
  mov WORD ptr [siaNtAuthority + 4], 500h

  invoke AllocateAndInitializeSid, addr siaNtAuthority, 2, \
                                   SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, \
                                   0, 0, 0, 0, 0, 0, addr psidAdministrators
  .if xax == FALSE
    ret
  .endif

  m2z dSuccess

  mov xbx, pInfoBuffer
  mov ecx, TOKEN_GROUPS.GroupCount[xbx]
  xor xsi, xsi
  .while xsi < xcx
    mov xdi, xcx
    imul xax, xsi, sizeof(TOKEN_GROUPS.Groups)          ;xax = offset of SID_AND_ATTRIBUTES[xsi]
    mov xdx, TOKEN_GROUPS.Groups.Sid[xbx + xax]         ;xdx -> SID of the group
    invoke EqualSid, psidAdministrators, xdx
    mov xcx, xdi
    .if xax != 0
      mov dSuccess, TRUE
      .break
    .endif
    inc xsi
  .endw
  invoke FreeSid, psidAdministrators
  invoke GlobalFree, pInfoBuffer
  mov eax, dSuccess
  ret
IsAdmin endp
