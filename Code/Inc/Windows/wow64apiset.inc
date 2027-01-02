;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\wow64apiset.h
;             Created on (UTC) 27/11/2026 12:29:35
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _WOW64APISET_H_
  _WOW64APISET_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if _WIN32_WINNT ge 0501h or Defined(WINBASE_DECLARE_GET_SYSTEM_WOW64_DIRECTORY)
      @DefProto DllImport, Wow64EnableWow64FsRedirection, WIN_STD_CALL_CONV,, <:BOOLEAN>, 4
      @DefProto DllImport, Wow64DisableWow64FsRedirection, WIN_STD_CALL_CONV,, <:ptr PVOID>, 4
      @DefProto DllImport, Wow64RevertWow64FsRedirection, WIN_STD_CALL_CONV,, <:PVOID>, 4
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    if (_WIN32_WINNT ge 0501h)
      @DefProto DllImport, IsWow64Process, WIN_STD_CALL_CONV,, <:HANDLE, :PBOOL>, 8
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if _WIN32_WINNT ge 0501h or Defined(WINBASE_DECLARE_GET_SYSTEM_WOW64_DIRECTORY)
      @DefProto DllImport, GetSystemWow64DirectoryA, WIN_STD_CALL_CONV,, <:LPSTR, :UINT>, 8
      @DefProto DllImport, GetSystemWow64DirectoryW, WIN_STD_CALL_CONV,, <:LPWSTR, :UINT>, 8
      ifdef UNICODE
        GetSystemWow64Directory equ <GetSystemWow64DirectoryW>
      else
        ifndef GetSystemWow64Directory
        GetSystemWow64Directory equ <GetSystemWow64DirectoryA>
        endif
      endif
    endif
    if (_WIN32_WINNT ge 0A00h)
      @DefProto DllImport, Wow64SetThreadDefaultGuestMachine, WIN_STD_CALL_CONV,, <:USHORT>, 4
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    if (_WIN32_WINNT ge 0A00h)
      @DefProto DllImport, IsWow64Process2, WIN_STD_CALL_CONV,, <:HANDLE, :ptr USHORT, :ptr USHORT>, 12
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if (_WIN32_WINNT ge 0A00h)
      @DefProto DllImport, GetSystemWow64Directory2A, WIN_STD_CALL_CONV,, <:LPSTR, :UINT, :WORD>, 12
      @DefProto DllImport, GetSystemWow64Directory2W, WIN_STD_CALL_CONV,, <:LPWSTR, :UINT, :WORD>, 12
      ifdef UNICODE
        GetSystemWow64Directory2 equ <GetSystemWow64Directory2W>
      else
        ifndef GetSystemWow64Directory2
        GetSystemWow64Directory2 equ <GetSystemWow64Directory2A>
        endif
      endif
    endif
    if (_WIN32_WINNT ge 0A00h)
      @DefProto DllImport, IsWow64GuestMachineSupported, WIN_STD_CALL_CONV,, <:USHORT, :ptr BOOL>, 8
    endif
    if (_WIN32_WINNT ge 0600h)
      @DefProto DllImport, Wow64GetThreadContext, WIN_STD_CALL_CONV,, <:HANDLE, :PWOW64_CONTEXT>, 8
      @DefProto DllImport, Wow64SetThreadContext, WIN_STD_CALL_CONV,, <:HANDLE, :ptr WOW64_CONTEXT>, 8
      @DefProto DllImport, Wow64SuspendThread, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    endif
  endif
  ;[...]
endif
