;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\winver.h
;             Created on (UTC) 27/11/2026 12:29:35
;             Last modified on (UTC) 11/09/2021 15:32:24

include winapifamily.inc
ifndef VER_H
  VER_H equ <>
  include SpecStrings.inc
  include verrsrc.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    VerFindFileA proto WIN_STD_CALL_CONV :DWORD, :LPCSTR, :LPCSTR, :LPCSTR, :LPSTR, :PUINT, :LPSTR, :PUINT
    VerFindFileW proto WIN_STD_CALL_CONV :DWORD, :LPCWSTR, :LPCWSTR, :LPCWSTR, :LPWSTR, :PUINT, :LPWSTR, :PUINT
    ifdef UNICODE
      VerFindFile equ <VerFindFileW>
    else
      ifndef VerFindFile
      VerFindFile equ <VerFindFileA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    VerInstallFileA proto WIN_STD_CALL_CONV :DWORD, :LPCSTR, :LPCSTR, :LPCSTR, :LPCSTR, :LPCSTR, :LPSTR, :PUINT
    VerInstallFileW proto WIN_STD_CALL_CONV :DWORD, :LPCWSTR, :LPCWSTR, :LPCWSTR, :LPCWSTR, :LPCWSTR, :LPWSTR, :PUINT
    ifdef UNICODE
      VerInstallFile equ <VerInstallFileW>
    else
      ifndef VerInstallFile
      VerInstallFile equ <VerInstallFileA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    GetFileVersionInfoSizeA proto WIN_STD_CALL_CONV :LPCSTR, :LPDWORD
    GetFileVersionInfoSizeW proto WIN_STD_CALL_CONV :LPCWSTR, :LPDWORD
    ifdef UNICODE
      GetFileVersionInfoSize equ <GetFileVersionInfoSizeW>
    else
      ifndef GetFileVersionInfoSize
      GetFileVersionInfoSize equ <GetFileVersionInfoSizeA>
      endif
    endif
    GetFileVersionInfoA proto WIN_STD_CALL_CONV :LPCSTR, :DWORD, :DWORD, :LPVOID
    GetFileVersionInfoW proto WIN_STD_CALL_CONV :LPCWSTR, :DWORD, :DWORD, :LPVOID
    ifdef UNICODE
      GetFileVersionInfo equ <GetFileVersionInfoW>
    else
      ifndef GetFileVersionInfo
      GetFileVersionInfo equ <GetFileVersionInfoA>
      endif
    endif
    GetFileVersionInfoSizeExA proto WIN_STD_CALL_CONV :DWORD, :LPCSTR, :LPDWORD
    GetFileVersionInfoSizeExW proto WIN_STD_CALL_CONV :DWORD, :LPCWSTR, :LPDWORD
    ifdef UNICODE
      GetFileVersionInfoSizeEx equ <GetFileVersionInfoSizeExW>
    else
      ifndef GetFileVersionInfoSizeEx
      GetFileVersionInfoSizeEx equ <GetFileVersionInfoSizeExA>
      endif
    endif
    GetFileVersionInfoExA proto WIN_STD_CALL_CONV :DWORD, :LPCSTR, :DWORD, :DWORD, :LPVOID
    GetFileVersionInfoExW proto WIN_STD_CALL_CONV :DWORD, :LPCWSTR, :DWORD, :DWORD, :LPVOID
    ifdef UNICODE
      GetFileVersionInfoEx equ <GetFileVersionInfoExW>
    else
      ifndef GetFileVersionInfoEx
      GetFileVersionInfoEx equ <GetFileVersionInfoExA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    VerLanguageNameA proto WIN_STD_CALL_CONV :DWORD, :LPSTR, :DWORD
    VerLanguageNameW proto WIN_STD_CALL_CONV :DWORD, :LPWSTR, :DWORD
    ifdef UNICODE
      VerLanguageName equ <VerLanguageNameW>
    else
      ifndef VerLanguageName
      VerLanguageName equ <VerLanguageNameA>
      endif
    endif
    VerQueryValueA proto WIN_STD_CALL_CONV :LPCVOID, :LPCSTR, :ptr LPVOID, :PUINT
    VerQueryValueW proto WIN_STD_CALL_CONV :LPCVOID, :LPCWSTR, :ptr LPVOID, :PUINT
    ifdef UNICODE
      VerQueryValue equ <VerQueryValueW>
    else
      ifndef VerQueryValue
      VerQueryValue equ <VerQueryValueA>
      endif
    endif
  endif
  ;[...]
endif
