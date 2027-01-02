;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\lzexpand.h
;             Created on (UTC) 27/11/2026 12:29:22
;             Last modified on (UTC) 11/09/2021 15:32:02

ifndef _LZEXPAND_
  _LZEXPAND_ equ <>
  include winapifamily.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    LZERROR_BADINHANDLE equ (- 1)
    LZERROR_BADOUTHANDLE equ (- 2)
    LZERROR_READ equ (- 3)
    LZERROR_WRITE equ (- 4)
    LZERROR_GLOBALLOC equ (- 5)
    LZERROR_GLOBLOCK equ (- 6)
    LZERROR_BADVALUE equ (- 7)
    LZERROR_UNKNOWNALG equ (- 8)
    LZStart proto WIN_STD_CALL_CONV
    LZDone proto WIN_STD_CALL_CONV
    CopyLZFile proto WIN_STD_CALL_CONV :INT_, :INT_
    LZCopy proto WIN_STD_CALL_CONV :INT_, :INT_
    LZInit proto WIN_STD_CALL_CONV :INT_
    GetExpandedNameA proto WIN_STD_CALL_CONV :LPSTR, :LPSTR
    GetExpandedNameW proto WIN_STD_CALL_CONV :LPWSTR, :LPWSTR
    ifdef UNICODE
      GetExpandedName equ <GetExpandedNameW>
    else
      ifndef GetExpandedName
      GetExpandedName equ <GetExpandedNameA>
      endif
    endif
    LZOpenFileA proto WIN_STD_CALL_CONV :LPSTR, :LPOFSTRUCT, :WORD
    LZOpenFileW proto WIN_STD_CALL_CONV :LPWSTR, :LPOFSTRUCT, :WORD
    ifdef UNICODE
      LZOpenFile equ <LZOpenFileW>
    else
      ifndef LZOpenFile
      LZOpenFile equ <LZOpenFileA>
      endif
    endif
    LZSeek proto WIN_STD_CALL_CONV :INT_, :LONG, :INT_
    LZRead proto WIN_STD_CALL_CONV :INT_, :ptr CHAR, :INT_
    LZClose proto WIN_STD_CALL_CONV :INT_
  endif
  ;[...]
endif
