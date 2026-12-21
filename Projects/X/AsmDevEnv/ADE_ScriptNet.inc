; ==================================================================================================
; Title:      ADE_ScriptNet.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - Lua bindings for HTTP requests (WinHTTP)
;             and for secrets (API keys), the base of AI assistant scripts.
;
;             Http.Request(sMethod, sUrl [, sHeaders [, sBody [, dTimeoutMs [, fOnChunk]]]])
;               => dStatus, sBody          on success (any HTTP status)
;               => nil, sError             if the request failed or the script was stopped
;               sHeaders: "Name: Value\r\nName: Value", sBody: sent as it is (UTF-8 text or bytes).
;               fOnChunk(sChunk) is called for each received piece, e.g. for streamed answers.
;               The whole body is returned too.
;
;             Application.GetSecret(sName)        => sValue or nil
;             Application.SetSecret(sName, sValue) => bSuccess, sValue nil or "" deletes it
;               The values are encrypted with DPAPI for the current Windows user and stored in
;               [Secrets] of ADE.ini. Only this user on this computer can decrypt them.
; ==================================================================================================


.const
CStr szSecretsSection,  "Secrets"

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptStopRequested
; Purpose:    Check if the Stop button was pressed while a script runs.
; Arguments:  None.
; Return:     eax = TRUE if the script should stop.

ScriptStopRequested proc
  xor eax, eax
  .ifBitSet $ObjTmpl(Application).ScriptHost.dFlags, SCRIPT_STOP_FLAG
    inc eax
  .endif
  ret
ScriptStopRequested endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpRequest
; Purpose:    Lua binding Http.Request, see the file header.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.

HttpRequest proc uses xbx xdi xsi pLuaState:ptr lua_State
  local UC:URL_COMPONENTS, cHost[256]:CHRW
  local pMethodW:POINTER, pUrlW:POINTER, pHeadersW:POINTER, pBody:POINTER, xBodyLen:XWORD
  local dTimeout:DWORD, dCallback:DWORD, hSession:HANDLE, hConnect:HANDLE, hRequest:HANDLE
  local dStatus:DWORD, dSize:DWORD, dAvail:DWORD, dRead:DWORD, dError:DWORD
  local pBuf:POINTER, dBufSize:DWORD, dUsed:DWORD, dFlags:DWORD

  mov hSession, NULL
  mov hConnect, NULL
  mov hRequest, NULL
  mov pHeadersW, NULL
  mov pBody, NULL
  mov xBodyLen, 0
  mov pBuf, NULL
  mov dUsed, 0
  mov dError, 0

  ;Arguments (all checked before anything is allocated that a Lua error would leak)
  invoke luaL_checklstring, pLuaState, 1, NULL
  invoke luaL_checklstring, pLuaState, 2, NULL
  invoke lua_type, pLuaState, 4
  .if SDWORD ptr eax > 0
    invoke luaL_checklstring, pLuaState, 4, addr xBodyLen
    mov pBody, xax
  .endif
  invoke luaL_optinteger, pLuaState, 5, 120000
  mov dTimeout, eax
  mov dCallback, FALSE
  invoke lua_type, pLuaState, 6
  .if eax == LUA_TFUNCTION
    mov dCallback, TRUE
  .endif
  invoke ScriptGetWide, pLuaState, 1
  mov pMethodW, xax
  invoke ScriptGetWide, pLuaState, 2
  mov pUrlW, xax
  invoke lua_type, pLuaState, 3
  .if SDWORD ptr eax > 0
    invoke ScriptGetWide, pLuaState, 3
    mov pHeadersW, xax
  .endif

  ;Split the URL
  invoke MemZero, addr UC, sizeof(URL_COMPONENTS)
  mov UC.dwStructSize, sizeof(URL_COMPONENTS)
  mov UC.dwSchemeLength, -1
  mov UC.dwHostNameLength, -1
  mov UC.dwUrlPathLength, -1
  mov UC.dwExtraInfoLength, -1
  invoke WinHttpCrackUrl, pUrlW, 0, 0, addr UC
  .if eax == FALSE || UC.dwHostNameLength == 0 || UC.dwHostNameLength >= lengthof cHost
    invoke GetLastError
    mov dError, eax
    jmp @@Done
  .endif
  mov ecx, UC.dwHostNameLength
  shl ecx, 1
  mov dSize, ecx
  invoke MemClone, addr cHost, UC.lpszHostName, dSize
  mov eax, UC.dwHostNameLength
  lea xcx, cHost
  mov CHRW ptr [xcx + sizeof(CHRW)*xax], 0
  .if UC.dwUrlPathLength == 0
    c2m UC.lpszUrlPath, $OfsCStrW("/"), xax
  .endif

  ;Session, connection and request
  invoke WinHttpOpen, $OfsCStrW("ADE/1.0"), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0
  .if xax == NULL                                       ;Before Windows 8.1
    invoke WinHttpOpen, $OfsCStrW("ADE/1.0"), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0
  .endif
  mov hSession, xax
  .if xax == NULL
    jmp @@LastError
  .endif
  invoke WinHttpSetTimeouts, hSession, 30000, 30000, 60000, dTimeout
  invoke WinHttpConnect, hSession, addr cHost, UC.nPort, 0
  mov hConnect, xax
  .if xax == NULL
    jmp @@LastError
  .endif
  xor eax, eax
  .if UC.nScheme == INTERNET_SCHEME_HTTPS
    mov eax, WINHTTP_FLAG_SECURE
  .endif
  mov dFlags, eax
  invoke WinHttpOpenRequest, hConnect, pMethodW, UC.lpszUrlPath, NULL, NULL, NULL, dFlags
  mov hRequest, xax
  .if xax == NULL
    jmp @@LastError
  .endif
  .if pHeadersW != NULL
    invoke WinHttpAddRequestHeaders, hRequest, pHeadersW, -1, WINHTTP_ADDREQ_FLAG_ADD
  .endif
  mov eax, DWORD ptr xBodyLen
  mov dSize, eax
  invoke WinHttpSendRequest, hRequest, NULL, 0, pBody, dSize, dSize, 0
  .if eax == FALSE
    jmp @@LastError
  .endif
  invoke WinHttpReceiveResponse, hRequest, NULL
  .if eax == FALSE
    jmp @@LastError
  .endif
  mov dStatus, 0
  mov dSize, sizeof(DWORD)
  invoke WinHttpQueryHeaders, hRequest, WINHTTP_QUERY_STATUS_CODE or WINHTTP_QUERY_FLAG_NUMBER, \
                              NULL, addr dStatus, addr dSize, NULL

  ;Body
  mov dBufSize, 8192
  MemAlloc 8192
  mov pBuf, xax
  .if xax == NULL
    mov dError, ERROR_NOT_ENOUGH_MEMORY
    jmp @@Done
  .endif
  .while TRUE
    invoke ScriptStopRequested
    .if eax != FALSE
      mov dError, -1                                    ;Stopped
      .break
    .endif
    mov dAvail, 0
    invoke WinHttpQueryDataAvailable, hRequest, addr dAvail
    .if eax == FALSE
      jmp @@LastError
    .endif
    .break .if dAvail == 0                              ;End of the body
    mov eax, dUsed
    add eax, dAvail
    .if eax > dBufSize
      add eax, 16384
      mov dBufSize, eax
      MemReAlloc pBuf, eax
      .if xax == NULL
        mov dError, ERROR_NOT_ENOUGH_MEMORY
        .break
      .endif
      mov pBuf, xax
    .endif
    mov xax, pBuf
    mov ecx, dUsed
    add xax, xcx
    mov xdi, xax                                        ;Start of this piece
    mov dRead, 0
    invoke WinHttpReadData, hRequest, xdi, dAvail, addr dRead
    .if eax == FALSE
      jmp @@LastError
    .endif
    mov eax, dRead
    add dUsed, eax
    .if dCallback != FALSE && dRead != 0
      invoke lua_pushvalue, pLuaState, 6
      invoke lua_pushlstring, pLuaState, xdi, dRead
      invoke lua_pcallk, pLuaState, 1, 0, 0, 0, NULL
      .if eax != LUA_OK
        mov dError, -2                                  ;Error in the callback, message on the stack
        .break
      .endif
    .endif
  .endw
  jmp @@Done

@@LastError:
  invoke GetLastError
  mov dError, eax

@@Done:
  .if hRequest != NULL
    invoke WinHttpCloseHandle, hRequest
  .endif
  .if hConnect != NULL
    invoke WinHttpCloseHandle, hConnect
  .endif
  .if hSession != NULL
    invoke WinHttpCloseHandle, hSession
  .endif
  MemFree pMethodW
  MemFree pUrlW
  .if pHeadersW != NULL
    MemFree pHeadersW
  .endif

  .if dError != 0
    .if pBuf != NULL
      MemFree pBuf
    .endif
    invoke lua_pushnil, pLuaState
    .if dError == -1
      invoke lua_pushstring, pLuaState, $OfsCStrA("Stopped")
    .elseif dError == -2
      invoke lua_pushvalue, pLuaState, -2               ;Error message of the callback
    .else
      invoke lua_pushfstring, pLuaState, $OfsCStrA("WinHTTP error %d"), dError
    .endif
    mov eax, 2
    ret
  .endif
  mov eax, dStatus
  invoke lua_pushinteger, pLuaState, xax
  invoke lua_pushlstring, pLuaState, pBuf, dUsed
  MemFree pBuf
  mov eax, 2
  ret
HttpRequest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptHexDecode
; Purpose:    Convert a hexadecimal WIDE string to bytes (the other direction is Mem2HexW of
;             ObjMem).
; Arguments:  Arg1: -> Destination bytes.
;             Arg2: -> Hexadecimal WIDE string.
; Return:     eax = Number of bytes written.

ScriptHexDecode proc uses xbx xdi xsi pDest:POINTER, pSrc:POINTER
  mov xdi, pDest
  mov xsi, pSrc
  xor ebx, ebx
  .while TRUE
    movzx eax, CHRW ptr [xsi]
    movzx ecx, CHRW ptr [xsi + sizeof(CHRW)]
    .break .if eax == 0 || ecx == 0
    sub eax, "0"
    .if eax > 9
      sub eax, 7
    .endif
    sub ecx, "0"
    .if ecx > 9
      sub ecx, 7
    .endif
    shl eax, 4
    or eax, ecx
    mov [xdi], al
    inc xdi
    inc ebx
    add xsi, 2*sizeof(CHRW)
  .endw
  mov eax, ebx
  ret
ScriptHexDecode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationGetSecret
; Purpose:    Lua binding Application.GetSecret, see the file header.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.

ApplicationGetSecret proc uses xbx xdi xsi pLuaState:ptr lua_State
  local InBlob:DATA_BLOB, OutBlob:DATA_BLOB, pHex:POINTER, pBytes:POINTER, dPushed:DWORD
  local pIni:PSTRING

  mov dPushed, FALSE
  invoke ScriptGetWide, pLuaState, 1
  mov xsi, xax
  MemAlloc 8192*sizeof(CHRW)
  mov pHex, xax
  .if xax != NULL
    ;xax must not be the 6th argument: invoke uses it while it stores the stack arguments
    mov pIni, $invoke(SupIniFile)
    invoke GetPrivateProfileStringW, addr szSecretsSection, xsi, NULL, pHex, 8192, pIni
    .if eax != 0
      MemAlloc 4096
      mov pBytes, xax
      .if xax != NULL
        invoke ScriptHexDecode, pBytes, pHex
        mov InBlob.cbData, eax
        m2m InBlob.pbData, pBytes, xax
        mov OutBlob.cbData, 0
        mov OutBlob.pbData, NULL
        invoke CryptUnprotectData, addr InBlob, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, addr OutBlob
        .if eax != FALSE
          invoke lua_pushlstring, pLuaState, OutBlob.pbData, OutBlob.cbData
          mov dPushed, TRUE
          invoke MemZero, OutBlob.pbData, OutBlob.cbData    ;Don't leave the clear text behind
          invoke LocalFree, OutBlob.pbData
        .endif
        MemFree pBytes
      .endif
    .endif
    MemFree pHex
  .endif
  MemFree xsi
  .if dPushed == FALSE
    invoke lua_pushnil, pLuaState
  .endif
  mov eax, 1
  ret
ApplicationGetSecret endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationSetSecret
; Purpose:    Lua binding Application.SetSecret, see the file header.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.

ApplicationSetSecret proc uses xbx xdi xsi pLuaState:ptr lua_State
  local InBlob:DATA_BLOB, OutBlob:DATA_BLOB, pHex:POINTER, xLen:XWORD, pValue:POINTER
  local dResult:DWORD, pIni:PSTRING

  mov dResult, FALSE
  mov xLen, 0
  mov pIni, $invoke(SupIniFile)
  mov pValue, NULL
  invoke lua_type, pLuaState, 2
  .if SDWORD ptr eax > 0
    invoke luaL_checklstring, pLuaState, 2, addr xLen
    mov pValue, xax
  .endif
  invoke ScriptGetWide, pLuaState, 1
  mov xsi, xax

  .if pValue == NULL || xLen == 0
    ;Delete
    invoke WritePrivateProfileStringW, addr szSecretsSection, xsi, NULL, pIni
    mov dResult, eax
  .elseif xLen < 2048
    m2m InBlob.pbData, pValue, xax
    mov eax, DWORD ptr xLen
    mov InBlob.cbData, eax
    mov OutBlob.cbData, 0
    mov OutBlob.pbData, NULL
    invoke CryptProtectData, addr InBlob, $OfsCStrW("ADE"), NULL, NULL, NULL, \
                             CRYPTPROTECT_UI_FORBIDDEN, addr OutBlob
    .if eax != FALSE
      mov eax, OutBlob.cbData
      lea eax, [4*eax + 2]
      MemAlloc eax
      mov pHex, xax
      .if xax != NULL
        invoke Mem2HexW, pHex, OutBlob.pbData, OutBlob.cbData
        invoke WritePrivateProfileStringW, addr szSecretsSection, xsi, pHex, pIni
        mov dResult, eax
        MemFree pHex
      .endif
      invoke LocalFree, OutBlob.pbData
    .endif
  .endif
  MemFree xsi
  .if dResult != FALSE
    mov dResult, TRUE
  .endif
  invoke lua_pushboolean, pLuaState, dResult
  mov eax, 1
  ret
ApplicationSetSecret endp


; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptSetPackagePath
; Purpose:    Let require() find Lua modules in the folder of the script and in the Scripts folder
;             next to ADE.exe: package.path = "<ScriptDir>\?.lua;<ExeDir>\Scripts\?.lua;" .. path
; Arguments:  Arg1: -> lua_State
;             Arg2: -> UTF-8 file name of the script or NULL.
; Return:     Nothing.

ScriptSetPackagePath proc uses xbx xdi xsi pLuaState:ptr lua_State, pScriptName:PSTRINGA
  local cExeW[MAX_PATH]:CHRW, cPrefix[3*MAX_PATH + 64]:CHRA

  lea xdi, cPrefix
  mov BYTE ptr [xdi], 0
  ;Folder of the script
  mov xsi, pScriptName
  .if xsi != NULL
    invoke StrLengthA, xsi
    .while eax != 0
      .break .if BYTE ptr [xsi + xax - 1] == "\" || BYTE ptr [xsi + xax - 1] == "/"
      dec eax
    .endw
    .if eax != 0 && eax < MAX_PATH
      mov ebx, eax
      invoke MemClone, xdi, xsi, ebx
      add xdi, xbx
      invoke StrCopyA, xdi, $OfsCStrA("?.lua;")
      invoke StrLengthA, xdi
      add xdi, xax
    .endif
  .endif
  ;Scripts folder next to ADE.exe
  invoke GetModuleFileNameW, NULL, addr cExeW, lengthof cExeW
  .if eax != 0 && eax < lengthof cExeW
    invoke PathRemoveFileSpecW, addr cExeW
    invoke WideCharToMultiByte, CP_UTF8, 0, addr cExeW, -1, xdi, MAX_PATH*3, NULL, NULL
    .if eax != 0
      invoke StrLengthA, xdi
      add xdi, xax
      invoke StrCopyA, xdi, $OfsCStrA("\Scripts\?.lua;")
    .endif
  .endif
  .if cPrefix == 0
    ret
  .endif
  invoke lua_getglobal, pLuaState, $OfsCStrA("package")
  invoke lua_pushstring, pLuaState, addr cPrefix
  invoke lua_getfield, pLuaState, -2, $OfsCStrA("path")
  invoke lua_concat, pLuaState, 2
  invoke lua_setfield, pLuaState, -2, $OfsCStrA("path")
  invoke lua_settop, pLuaState, -2                      ;Remove "package"
  ret
ScriptSetPackagePath endp
