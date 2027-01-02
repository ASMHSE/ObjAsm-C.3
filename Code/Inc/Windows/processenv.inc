;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\processenv.h
;             Created on (UTC) 27/11/2026 12:29:27
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _PROCESSENV_
  _PROCESSENV_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SetEnvironmentStringsW, WIN_STD_CALL_CONV,, <:LPWCH>, 4
    ifdef UNICODE
      SetEnvironmentStrings equ <SetEnvironmentStringsW>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_PC_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetStdHandle, WIN_STD_CALL_CONV,, <:DWORD>, 4
    @DefProto DllImport, SetStdHandle, WIN_STD_CALL_CONV,, <:DWORD, :HANDLE>, 8
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, SetStdHandleEx, WIN_STD_CALL_CONV,, <:DWORD, :HANDLE, :PHANDLE>, 12
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, GetCommandLineA, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, GetCommandLineW, WIN_STD_CALL_CONV,, <>, 0
    ifdef UNICODE
      GetCommandLine equ <GetCommandLineW>
    else
      ifndef GetCommandLine
      GetCommandLine equ <GetCommandLineA>
      endif
    endif
    @DefProto DllImport, GetEnvironmentStrings, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, GetEnvironmentStringsW, WIN_STD_CALL_CONV,, <>, 0
    ifdef UNICODE
      ifndef GetEnvironmentStrings
      GetEnvironmentStrings equ <GetEnvironmentStringsW>
      endif
    else
      GetEnvironmentStringsA equ <GetEnvironmentStrings>
    endif
    @DefProto DllImport, FreeEnvironmentStringsA, WIN_STD_CALL_CONV,, <:LPCH>, 4
    @DefProto DllImport, FreeEnvironmentStringsW, WIN_STD_CALL_CONV,, <:LPWCH>, 4
    ifdef UNICODE
      FreeEnvironmentStrings equ <FreeEnvironmentStringsW>
    else
      ifndef FreeEnvironmentStrings
      FreeEnvironmentStrings equ <FreeEnvironmentStringsA>
      endif
    endif
    @DefProto DllImport, GetEnvironmentVariableA, WIN_STD_CALL_CONV,, <:LPCSTR, :LPSTR, :DWORD>, 12
    @DefProto DllImport, GetEnvironmentVariableW, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPWSTR, :DWORD>, 12
    ifdef UNICODE
      GetEnvironmentVariable equ <GetEnvironmentVariableW>
    else
      ifndef GetEnvironmentVariable
      GetEnvironmentVariable equ <GetEnvironmentVariableA>
      endif
    endif
    @DefProto DllImport, SetEnvironmentVariableA, WIN_STD_CALL_CONV,, <:LPCSTR, :LPCSTR>, 8
    @DefProto DllImport, SetEnvironmentVariableW, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR>, 8
    ifdef UNICODE
      SetEnvironmentVariable equ <SetEnvironmentVariableW>
    else
      ifndef SetEnvironmentVariable
      SetEnvironmentVariable equ <SetEnvironmentVariableA>
      endif
    endif
    @DefProto DllImport, ExpandEnvironmentStringsA, WIN_STD_CALL_CONV,, <:LPCSTR, :LPSTR, :DWORD>, 12
    @DefProto DllImport, ExpandEnvironmentStringsW, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPWSTR, :DWORD>, 12
    ifdef UNICODE
      ExpandEnvironmentStrings equ <ExpandEnvironmentStringsW>
    else
      ifndef ExpandEnvironmentStrings
      ExpandEnvironmentStrings equ <ExpandEnvironmentStringsA>
      endif
    endif
    @DefProto DllImport, SetCurrentDirectoryA, WIN_STD_CALL_CONV,, <:LPCSTR>, 4
    @DefProto DllImport, SetCurrentDirectoryW, WIN_STD_CALL_CONV,, <:LPCWSTR>, 4
    ifdef UNICODE
      SetCurrentDirectory equ <SetCurrentDirectoryW>
    else
      ifndef SetCurrentDirectory
      SetCurrentDirectory equ <SetCurrentDirectoryA>
      endif
    endif
    @DefProto DllImport, GetCurrentDirectoryA, WIN_STD_CALL_CONV,, <:DWORD, :LPSTR>, 8
    @DefProto DllImport, GetCurrentDirectoryW, WIN_STD_CALL_CONV,, <:DWORD, :LPWSTR>, 8
    ifdef UNICODE
      GetCurrentDirectory equ <GetCurrentDirectoryW>
    else
      ifndef GetCurrentDirectory
      GetCurrentDirectory equ <GetCurrentDirectoryA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SearchPathW, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :LPCWSTR, :DWORD, :LPWSTR, :ptr LPWSTR>, 24
    ifdef UNICODE
      SearchPath equ <SearchPathW>
    else
      ifndef SearchPath
      SearchPath equ <SearchPathA>
      endif
    endif
    @DefProto DllImport, SearchPathA, WIN_STD_CALL_CONV,, <:LPCSTR, :LPCSTR, :LPCSTR, :DWORD, :LPSTR, :ptr LPSTR>, 24
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if _WIN32_WINNT ge 0502h
      @DefProto DllImport, NeedCurrentDirectoryForExePathA, WIN_STD_CALL_CONV,, <:LPCSTR>, 4
      @DefProto DllImport, NeedCurrentDirectoryForExePathW, WIN_STD_CALL_CONV,, <:LPCWSTR>, 4
      ifdef UNICODE
        NeedCurrentDirectoryForExePath equ <NeedCurrentDirectoryForExePathW>
      else
        ifndef NeedCurrentDirectoryForExePath
        NeedCurrentDirectoryForExePath equ <NeedCurrentDirectoryForExePathA>
        endif
      endif
    endif
  endif
  ;[...]
endif
