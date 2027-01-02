;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\fileapifromapp.h
;             Created on (UTC) 27/11/2026 12:29:18
;             Last modified on (UTC) 11/09/2021 15:27:42

ifndef _FILEAPIFROMAPP_H_
  _FILEAPIFROMAPP_H_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  include fileapi.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
    if ((_WIN32_WINNT ge _WIN32_WINNT_WIN10) and (NTDDI_VERSION ge NTDDI_WIN10_RS3))
      CopyFileFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :LPCWSTR, :BOOL
      ;[...]
      CreateDirectoryFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :LPSECURITY_ATTRIBUTES
      CreateFileFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :DWORD, :DWORD, :LPSECURITY_ATTRIBUTES, :DWORD, :DWORD, :HANDLE
      CreateFile2FromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :DWORD, :DWORD, :DWORD, :LPCREATEFILE2_EXTENDED_PARAMETERS
      DeleteFileFromAppW proto WIN_STD_CALL_CONV :LPCWSTR
      FindFirstFileExFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :FINDEX_INFO_LEVELS, :LPVOID, :FINDEX_SEARCH_OPS, :LPVOID, :DWORD
      GetFileAttributesExFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :GET_FILEEX_INFO_LEVELS, :LPVOID
      MoveFileFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :LPCWSTR
      RemoveDirectoryFromAppW proto WIN_STD_CALL_CONV :LPCWSTR
      ReplaceFileFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :LPCWSTR, :LPCWSTR, :DWORD, :LPVOID, :LPVOID
      SetFileAttributesFromAppW proto WIN_STD_CALL_CONV :LPCWSTR, :DWORD
    endif
  endif
  ;[...]
endif
