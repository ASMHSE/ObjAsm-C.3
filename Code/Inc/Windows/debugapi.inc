;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\debugapi.h
;             Created on (UTC) 27/11/2026 12:29:16
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _APISETDEBUG_
  _APISETDEBUG_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    if (_WIN32_WINNT ge 0400h) or (_WIN32_WINDOWS gt 0400h)
      @DefProto DllImport, IsDebuggerPresent, WIN_STD_CALL_CONV,, <>, 0
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, DebugBreak, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, OutputDebugStringA, WIN_STD_CALL_CONV,, <:LPCSTR>, 4
    @DefProto DllImport, OutputDebugStringW, WIN_STD_CALL_CONV,, <:LPCWSTR>, 4
    ifdef UNICODE
      OutputDebugString equ <OutputDebugStringW>
    else
      ifndef OutputDebugString
      OutputDebugString equ <OutputDebugStringA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, ContinueDebugEvent, WIN_STD_CALL_CONV,, <:DWORD, :DWORD, :DWORD>, 12
    @DefProto DllImport, WaitForDebugEvent, WIN_STD_CALL_CONV,, <:LPDEBUG_EVENT, :DWORD>, 8
    @DefProto DllImport, DebugActiveProcess, WIN_STD_CALL_CONV,, <:DWORD>, 4
    @DefProto DllImport, DebugActiveProcessStop, WIN_STD_CALL_CONV,, <:DWORD>, 4
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if (_WIN32_WINNT ge 0501h)
      @DefProto DllImport, CheckRemoteDebuggerPresent, WIN_STD_CALL_CONV,, <:HANDLE, :PBOOL>, 8
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    @DefProto DllImport, WaitForDebugEventEx, WIN_STD_CALL_CONV,, <:LPDEBUG_EVENT, :DWORD>, 8
  endif
  ;[...]
endif
