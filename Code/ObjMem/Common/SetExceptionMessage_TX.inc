; ==================================================================================================
; Title:      SetExceptionMessage_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


externdef hInstance:HANDLE

TypeExceptionFilter typedef proto :POINTER

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $CBTProc               textequ <CBTProcW>
  $FinalExceptionHandler textequ <FinalExceptionHandlerW>
  $ClipboardFormat       textequ <CF_UNICODETEXT>
  $HexComma              textequ <wHexComma>            ;Public symbols => different names for A and W
  $HexCommaNewLine       textequ <wHexCommaNewLine>
  CStrW wHexComma, "h, ", 9
  CStrW wHexCommaNewLine, "h, ", 13, 10
else
  $CBTProc               textequ <CBTProcA>
  $FinalExceptionHandler textequ <FinalExceptionHandlerA>
  $ClipboardFormat       textequ <CF_TEXT>
  $HexComma              textequ <bHexComma>
  $HexCommaNewLine       textequ <bHexCommaNewLine>
  CStrA bHexComma, "h, ", 9
  CStrA bHexCommaNewLine, "h, ", 13, 10
endif

if TARGET_BITNESS eq 32
  xword2hex textequ <dword2hex>
else
  xword2hex textequ <qword2hex>
endif

.data?
cExUserMessage    CHR 64 DUP (?)
cExUserTitle      CHR 64 DUP (?)
pCallback         POINTER    ?
hCBTProc          HANDLE     ?

pPrevUnhandledExceptionFilter  POINTER  ?

.code
align ALIGN_CODE
%$CBTProc proc dCode:DWORD, wParam:WPARAM, lParam:LPARAM
  .if dCode == HCBT_ACTIVATE
    invoke GetDlgItem, wParam, IDCANCEL
    invoke SetWindowText, xax, $OfsCStr("&Exit")
    invoke GetDlgItem, wParam, IDOK
    invoke SetWindowText, xax, $OfsCStr("&Copy && Exit")
    invoke UnhookWindowsHookEx, hCBTProc
    xor eax, eax
  .else
    invoke CallNextHookEx, hCBTProc, dCode, wParam, lParam
  .endif
  ret
%$CBTProc endp

CpuFlagTest macro BitPos:req, FlagStr:req
  bt eax, BitPos
  jnc @F
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    FillStringW [xcx], <FlagStr>
  else
    FillStringA [xcx], <FlagStr>
  endif
  add xcx, 3*sizeof(CHR)                                ;;3 characters
@@:
endm

; --------------------------------------------------------------------------------------------------
; Macro:      AddReg
; Purpose:    Append "Name = Value" and an optional separator to the message (xbx).
; Arguments:  Arg1: Conversion procedure.
;             Arg2: CONTEXT member (xsi -> CONTEXT).
;             Arg3: Register text.
;             Arg4: Separator (optional).

AddReg macro ConvProc:req, Member:req, RegText:req, Separator
  invoke ConvProc, addr cExceptionBuffer, [xsi].CONTEXT.&Member
  invoke StrCCat, xbx, $OfsCStr(RegText), lengthof cExceptionMsg - 1
  invoke StrCCat, xbx, addr cExceptionBuffer, lengthof cExceptionMsg - 1
  ifnb <Separator>
    invoke StrCCat, xbx, offset Separator, lengthof cExceptionMsg - 1
  endif
endm

align ALIGN_CODE
%$FinalExceptionHandler proc uses xbx xdi xsi pExceptInfo:ptr EXCEPTION_POINTERS
  local cExceptionBuffer[512]:CHR
  local cExceptionMsg[1024]:CHR

  ;Execute previous filter
  mov xax, [pPrevUnhandledExceptionFilter]
  .if xax != NULL
    invoke TypeExceptionFilter ptr xax, pExceptInfo
    .if eax == EXCEPTION_CONTINUE_EXECUTION
      ret
    .endif
  .endif

  ;Clean up any things in the callback, like freeing memory and handles
  .if pCallback != NULL
    invoke TypeExceptionFilter ptr pCallback, pExceptInfo
    .if eax != 0
      mov eax, EXCEPTION_EXECUTE_HANDLER
      ret
    .endif
  .endif

  m2z CHR ptr [cExceptionMsg]
  m2z CHR ptr [cExceptionBuffer]
  lea xbx, cExceptionMsg

  invoke StrCCopy, xbx, offset cExUserMessage, lengthof cExceptionMsg - 1

  invoke StrCCat, xbx, $OfsCStr($Esc("\nMain Module = ")), lengthof cExceptionMsg - 1
  invoke StrLength, xbx
  mov ecx, lengthof cExceptionMsg - 1
  sub ecx, eax
  lea xdx, [xbx + sizeof(CHR)*xax]
  mov eax, ecx
  invoke GetModuleFileName, 0, xdx, eax
  invoke StrCCat, xbx, offset szCRLF, lengthof cExceptionMsg - 1

  mov xax, pExceptInfo
  mov xdi, [xax].EXCEPTION_POINTERS.ExceptionRecord
  mov xsi, [xax].EXCEPTION_POINTERS.ContextRecord

  invoke FindModuleByAddr, [xdi].EXCEPTION_RECORD.ExceptionAddress, addr cExceptionBuffer

  ;Create the output text
  invoke StrCCat, xbx, $OfsCStr($Esc("\nModule = ")), lengthof cExceptionMsg - 1
  invoke StrCCat, xbx, addr cExceptionBuffer, lengthof cExceptionMsg - 1

  invoke StrCCat, xbx, $OfsCStr($Esc("\nException Type = ")), lengthof cExceptionMsg - 1
  invoke GetExceptionStr, [xdi].EXCEPTION_RECORD.ExceptionCode
  invoke StrCCat, xbx, xax, lengthof cExceptionMsg - 1

  invoke xword2hex, addr cExceptionBuffer, [xdi].EXCEPTION_RECORD.ExceptionAddress
  invoke StrCCat, xbx, $OfsCStr($Esc("\nException Address = ")), lengthof cExceptionMsg - 1
  invoke StrCCat, xbx, addr cExceptionBuffer, lengthof cExceptionMsg - 1
  invoke StrCCat, xbx, $OfsCStr($Esc("h\n\nCPU Registers:\n")), lengthof cExceptionMsg - 1
if TARGET_BITNESS eq 32
  AddReg xword2hex, Eax_, "eax = ", $HexComma
  AddReg xword2hex, Ebx_, "ebx = ", $HexComma
  AddReg xword2hex, Ecx_, "ecx = ", $HexCommaNewLine

  AddReg xword2hex, Edx_, "edx = ", $HexComma
  AddReg xword2hex, Edi_, "edi = ", $HexComma
  AddReg xword2hex, Esi_, "esi = ", $HexCommaNewLine

  AddReg xword2hex, Ebp_, "ebp = ", $HexComma
  AddReg xword2hex, Esp_, "esp = ", $HexComma
  AddReg xword2hex, Eip_, "eip = ", $HexCommaNewLine
else
  AddReg xword2hex, Rax_, "rax = ", $HexComma
  AddReg xword2hex, Rbx_, "rbx = ", $HexCommaNewLine

  AddReg xword2hex, Rcx_, "rcx = ", $HexComma
  AddReg xword2hex, Rdx_, "rdx = ", $HexCommaNewLine

  AddReg xword2hex, Rdi_, "rdi = ", $HexComma
  AddReg xword2hex, Rsi_, "rsi = ", $HexCommaNewLine

  AddReg xword2hex, Rbp_, "rbp = ", $HexComma
  AddReg xword2hex, Rsp_, "rsp = ", $HexCommaNewLine

  AddReg xword2hex, Rip_, "rip = ", $HexCommaNewLine

  AddReg xword2hex, R8_, "r8 = ", $HexComma
  AddReg xword2hex, R9_, "r9 = ", $HexCommaNewLine

  AddReg xword2hex, R10_, "r10 = ", $HexComma
  AddReg xword2hex, R11_, "r11 = ", $HexCommaNewLine

  AddReg xword2hex, R12_, "r12 = ", $HexComma
  AddReg xword2hex, R13_, "r13 = ", $HexCommaNewLine

  AddReg xword2hex, R14_, "r14 = ", $HexComma
  AddReg xword2hex, R15_, "r15 = ", $HexCommaNewLine
endif
  AddReg dword2hex, SegGs, "GS = ", $HexComma
  AddReg dword2hex, SegFs, "FS = ", $HexComma
  AddReg dword2hex, SegEs, "ES = ", $HexCommaNewLine
  AddReg dword2hex, SegDs, "DS = ", $HexComma
  AddReg dword2hex, SegCs, "CS = ", $HexComma
  AddReg dword2hex, SegSs, "SS = "
  invoke StrCCatChar, xbx, "h", lengthof cExceptionMsg - 1

  invoke StrCCat, xbx, $OfsCStr($Esc("\n\nCPU Flags:   ")), lengthof cExceptionMsg - 1

  ;Build the CPU Flags string
  lea xcx, cExceptionBuffer
  m2z CHR ptr [xcx]
  mov eax, [xsi].CONTEXT.EFlags_
  CpuFlagTest 00, < FC>
  CpuFlagTest 02, < FP>
  CpuFlagTest 04, < FA>
  CpuFlagTest 06, < FZ>
  CpuFlagTest 07, < FS>
  CpuFlagTest 08, < FT>
  CpuFlagTest 09, < FI>
  CpuFlagTest 10, < FD>
  CpuFlagTest 11, < FO>
  m2z CHR ptr [xcx]
  invoke StrCCat, xbx, addr cExceptionBuffer, lengthof cExceptionMsg - 1

  invoke StrCCat, xbx, offset szCRLF, lengthof cExceptionMsg - 1

  ;MessageBox customization
  invoke GetCurrentThreadId
  invoke SetWindowsHookEx, WH_CBT, offset $CBTProc, hInstance, eax
  mov hCBTProc, xax
  invoke MessageBox, 0, xbx, offset cExUserTitle, \
         MB_ICONERROR + MB_OKCANCEL + MB_APPLMODAL + MB_TOPMOST + MB_SETFOREGROUND + MB_DEFBUTTON2
  .if eax == IDOK                                     ;"Copy and Exit" was pressed
    invoke StrSize, xbx
    invoke GlobalAlloc, GMEM_MOVEABLE, eax            ;xax = Memory HANDLE = HGLOBAL
    .if xax != 0
      mov xdi, xax
      invoke GlobalLock, xdi                          ;xax -> Memory
      invoke StrCopy, xax, xbx                       ;Copy string to memory
      invoke GlobalUnlock, xdi
      invoke OpenClipboard, 0
      invoke EmptyClipboard
      invoke SetClipboardData, $ClipboardFormat, xdi
      invoke CloseClipboard
    .endif
  .endif

  mov eax, EXCEPTION_EXECUTE_HANDLER                  ;Terminate the application
  ret
%$FinalExceptionHandler endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetExceptionMessageA / SetExceptionMessageW
; Purpose:    Install a final exception handler that displays a messagebox showing detailed exception
;             information and a user text.
; Arguments:  Arg1: -> User message string.
;             Arg2: -> Messagebox title string.
;             Arg3: -> Callback procedure fired when an exception reaches the final handler.
;                   If the callback returns zero, the messagebox is displayed, otherwise
;                   EXCEPTION_EXECUTE_HANDLER is passed to the OS without showing the messagebox.
;                   If this parameter is NULL, the messgebox is displayed.
; Return:     Nothing.

align ALIGN_CODE
ProcName proc pMessage:POINTER, pTitle:POINTER, pCallbackFunc:POINTER
  ;Because the exception handler is not set up at this point, we have to
  ;be especially careful so verify the pointers before using them.
  .if $invoke(IsBadStringPtr, pMessage, 1) == FALSE
    invoke StrCCopy, offset cExUserMessage, pMessage, \
                      lengthof cExUserMessage - lengthof szCRLF - 1
    invoke StrCat, offset cExUserMessage, offset szCRLF
  .else
    invoke StrCopy, offset cExUserMessage, \
                     $OfsCStr($Esc("An unrecoverable exception has occurred\n"))
  .endif

  .if $invoke(IsBadStringPtr, pTitle, 1) == FALSE
    invoke StrCCopy, offset cExUserTitle, pTitle, lengthof cExUserTitle - 1
  .else
    invoke StrCopy, offset cExUserTitle, $OfsCStr("Exception report")
  .endif

  .if $invoke(IsBadCodePtr, pCallbackFunc) == FALSE
    m2m pCallback, pCallbackFunc, xax
  .else
    m2z pCallback
  .endif

  invoke SetUnhandledExceptionFilter, offset $FinalExceptionHandler
  mov pPrevUnhandledExceptionFilter, xax

  ret
ProcName endp
