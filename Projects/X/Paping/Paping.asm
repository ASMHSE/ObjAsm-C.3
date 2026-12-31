; ==================================================================================================
; Title:      Paping.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm version of Paping 1.5.5, a "ping" that connects to a TCP port.
; Link:       ..\..\..\AddedSoftware\Paping-master\src (original C++ source)
; Notes:      Version C.1.0, December 2026
;               - Initial release. Conversion of the C++ program of Mike Lovell.
;                 Copyright (c) 2010 Mike Lovell, MIT licence, see COPYRIGHT.
;               - Options, colors and exit codes are those of the original.
;               - Bitness neutral code: change CON64 to CON32 in SysSetup for a 32 bit EXE.
;             Version C.1.1, December 2026
;               - A failed attempt shows its reason: refused, timed out, host or network
;                 unreachable, invalid address, access denied. The original always wrote
;                 "Connection timed out". The same applies to a failed name lookup.
;               - A refused attempt is reported at once, not after the 2 seconds Windows needs.
;             Differences to the original:
;               - The connection time is measured with the performance counter. The system time
;                 used before advances in steps, so short times were shown as 0.00ms.
;               - Timeouts above 2147483 ms do not overflow.
;               - A server that sends data at once makes the socket readable and writable. The
;                 original took this for a timeout, here it is a connection.
;               - Ctrl+C before the first result shows 0.00 instead of "-nan(ind)".
;               - Ctrl+C waits until the current line is complete.
;             Kept from the original:
;               - Failed attempts count for the average time, and the minimum stays 0.00 if the
;                 first attempt fails.
;               - "-?" and "--help" are not recognized as options. They show the usage because
;                 the port is missing.
; ==================================================================================================


WIN32_LEAN_AND_MEAN         equ 1                       ;Necessary to exclude WinSock.inc

% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, CON64, ANSI_STRING, CPU(SSE2, FPU), DEBUG(WND)  ;Load OOP files and OS related objects

% include &MacPath&fMath.inc
% include &MacPath&StringF.inc
% include &IncPath&Windows\tlhelp32.inc
% include &IncPath&Windows\WinSock2.inc

% includelib &LibPath&Windows\Ws2_32.lib

MakeObjects Primer, Stream, ConsoleApp

include Paping_Shared.inc
include Paping_Main.inc                                 ;Application object

.code
start proc uses xbx                                     ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init, NULL   ;Initialize application
  OCall $ObjTmpl(Application)::Application.Run          ;Execute application
  mov ebx, eax                                          ;Exit code
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize application

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, ebx                               ;Exit program returning the result to the OS
start endp

end
