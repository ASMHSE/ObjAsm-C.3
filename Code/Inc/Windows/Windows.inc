;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\windows.h
;             Created on (UTC) 11/09/2021 17:35:24
;             Last modified on (UTC) 11/09/2021 17:35:24

include WinAsm.inc

include winapifamily.inc
ifndef _WINDOWS_
  _WINDOWS_ equ <>
  include sdkddkver.inc
  ifndef _INC_WINDOWS
    _INC_WINDOWS equ <>
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      ;[...]
      if  not Defined(_68K_) and  not Defined(_MPPC_) and  not Defined(_X86_) and  not Defined(_IA64_) and  not Defined(_AMD64_) and  not Defined(_ARM_) and  not Defined(_ARM64_) and Defined(_M_IX86)
        _X86_ equ <>
        _CHPE_X86_ARM64_ equ <>
      endif
      if  not Defined(_68K_) and  not Defined(_MPPC_) and  not Defined(_X86_) and  not Defined(_IA64_) and  not Defined(_AMD64_) and  not Defined(_ARM_) and  not Defined(_ARM64_) and Defined(_M_AMD64)
        _AMD64_ equ <>
      endif
      ;[...]
      ifndef __WINDOWS_DONT_DISABLE_PRAGMA_PACK_WARNING__
      endif
      include excpt.inc ;excpt.h (Header Mapping)
      ;include stdarg.h ;skipped (Header Mapping)
      include windef.inc
      include winbase.inc
      include wingdi.inc
      include winuser.inc
      include winnls.inc
      include wincon.inc
      include winver.inc
      include winreg.inc
      include winnetwk.inc
      ifndef WIN32_LEAN_AND_MEAN
        include cderr.inc
        include dde.inc
        include ddeml.inc
        include dlgs.inc
        include lzexpand.inc
        include mmsystem.inc
        include nb30.inc
        include rpc.inc
        include shellapi.inc
        include winperf.inc
        include winsock.inc
        ifndef NOCRYPT
          include wincrypt.inc
          include winefs.inc
          include winscard.inc
        endif
        ifndef NOGDI
          include winspool.inc
          ifdef INC_OLE1
            include ole.inc
          else
            include ole2.inc
          endif
          include commdlg.inc
        endif
      endif
      include stralign.inc
      ;[...]
      ifdef INC_OLE2
        include ole2.inc
      endif
      ifndef NOSERVICE
        include winsvc.inc
      endif
      if (WINVER ge 0400h)
        ifndef NOMCX
          include mcx.inc
        endif
        ifndef NOIME
          include imm.inc
        endif
      endif
      ;[...]
    endif
  endif
endif
