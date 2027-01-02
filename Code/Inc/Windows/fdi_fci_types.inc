;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\fdi_fci_types.h
;             Created on (UTC) 27/11/2026 12:29:18
;             Last modified on (UTC) 21/06/2021 16:00:04

ifndef INCLUDED_TYPES_FCI_FDI
  INCLUDED_TYPES_FCI_FDI equ 1
  include winapifamily.inc
  ;[...]
  ifndef HUGE_
    HUGE_ equ <>
  endif
  ifndef FAR_
    ifndef FAR_
    FAR_ equ <>
    endif
  endif
  ifndef DIAMONDAPI
    DIAMONDAPI equ <__cdecl>
  endif
  ifndef _WIN64
    @PackPush 4
  endif
  if  not Defined(_INC_WINDOWS) and  not Defined(_WINDOWS_)
    BOOL typedef SDWORD
    UINT typedef DWORD
    USHORT typedef WORD
    ULONG typedef DWORD
  endif
  CHECKSUM typedef DWORD
  UOFF typedef DWORD
  COFF typedef DWORD
  ifndef TRUE
    ifndef TRUE
    TRUE equ 1
    endif
  endif
  ifndef FALSE
    ifndef FALSE
    FALSE equ 0
    endif
  endif
  ifndef NULL
    ifndef NULL
    NULL equ 0
    endif
  endif
  ERF struct @Align
    erfOper SDWORD ?
    erfType SDWORD ?
    fError BOOL ?
  ERF ends
  PERF typedef ptr ERF
  ifdef _DEBUG
    STATIC equ <>
  else
    ifndef STATIC
    STATIC equ <static>
    endif
  endif
  CB_MAX_CHUNK equ 32768
  CB_MAX_DISK equ 7fffffffh
  CB_MAX_FILENAME equ 256
  CB_MAX_CABINET_NAME equ 256
  CB_MAX_CAB_PATH equ 256
  CB_MAX_DISK_NAME equ 256
  TCOMP typedef WORD
  tcompMASK_TYPE equ 000Fh
  tcompTYPE_NONE equ 0000h
  tcompTYPE_MSZIP equ 0001h
  tcompTYPE_QUANTUM equ 0002h
  tcompTYPE_LZX equ 0003h
  tcompBAD equ 000Fh
  tcompMASK_LZX_WINDOW equ 1F00h
  tcompLZX_WINDOW_LO equ 0F00h
  tcompLZX_WINDOW_HI equ 1500h
  tcompSHIFT_LZX_WINDOW equ 8
  tcompMASK_QUANTUM_LEVEL equ 00F0h
  tcompQUANTUM_LEVEL_LO equ 0010h
  tcompQUANTUM_LEVEL_HI equ 0070h
  tcompSHIFT_QUANTUM_LEVEL equ 4
  tcompMASK_QUANTUM_MEM equ 1F00h
  tcompQUANTUM_MEM_LO equ 0A00h
  tcompQUANTUM_MEM_HI equ 1500h
  tcompSHIFT_QUANTUM_MEM equ 8
  tcompMASK_RESERVED equ 0E000h
  CompressionTypeFromTCOMP macro tc
    exitm <((tc) and tcompMASK_TYPE)>
  endm
  CompressionLevelFromTCOMP macro tc
    exitm <(((tc) and tcompMASK_QUANTUM_LEVEL) shr tcompSHIFT_QUANTUM_LEVEL)>
  endm
  CompressionMemoryFromTCOMP macro tc
    exitm <(((tc) and tcompMASK_QUANTUM_MEM) shr tcompSHIFT_QUANTUM_MEM)>
  endm
  TCOMPfromTypeLevelMemory macro t, l, m
    exitm <(((m) shl tcompSHIFT_QUANTUM_MEM) or ((l) shl tcompSHIFT_QUANTUM_LEVEL) or (t))>
  endm
  LZXCompressionWindowFromTCOMP macro tc
    exitm <(((tc) and tcompMASK_LZX_WINDOW) shr tcompSHIFT_LZX_WINDOW)>
  endm
  TCOMPfromLZXWindow macro w
    exitm <(((w) shl tcompSHIFT_LZX_WINDOW) or (tcompTYPE_LZX))>
  endm
  ifndef _WIN64
    @PackPop
  endif
  ;[...]
endif
