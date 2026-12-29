; ==================================================================================================
; Title:      ADE_ScriptEngine.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; ==================================================================================================
; ScriptEngine implementation
; ==================================================================================================

CStrA szLuaScriptError,     "Lua Script Error"
CStrA szLuaErrorNoMsg,      "(error with no message)"
CStrA szLuaScriptLoadError, "Failed to load the script"
CStrA szLuaNoState,         "Failed to create the Lua state (out of memory)"
CStrA szLuaScriptBusy,      "A script is already running. Wait until it ends or stop it first."
CStrA szLuaFatalTitle,      "Lua Script Fatal Error"
CStrA szLuaFatalIntro,      "The script was stopped by a fatal error. ADE caught it and keeps running."
CStrA szLuaFatalCode,       "Exception code: 0x"
CStrA szLuaFatalAddr,       "Address: 0x"
CStrA szLuaFatalPanic,      "Unprotected Lua error (panic): "
CStrA szLuaFatalHint,       "If something looks wrong, save your work and restart ADE."
CStrA szLuaCRLF,            13, 10


;Lua Host Messages we use to communicate with the main application
SEM_SCRIPT_FINISHED equ WM_USER + 10

;ScriptEnding Flags
SEF_SCRIPT_STOP     equ BIT00
SEF_SCRIPT_RUNNING  equ BIT01                           ;Set while ScriptEngine.Execute runs

;Result of SEP_ProtectedRun when a native exception (or a Lua panic) ended the script
SEP_NATIVE_EXCEPTION  equ -1

;Exception code raised by SEP_PanicHandler (customer bit set, see RaiseException)
SEP_PANIC_EXCEPTION   equ 0E0AD0001h

CStrA szSepMsvcrt,          "msvcrt.dll"
CStrA szSepResetStkOflw,    "_resetstkoflw"
CStrA szSepSetJmp,          "_setjmp"

.data
;The static Lua library expects these 2 symbols from the C runtime (vcruntime), which ADE does
;  not link. _fltused tells the linker that floating point is used. _setjmp is forwarded to
;  msvcrt.dll, the same DLL that provides longjmp (see MSVCRT.lib), so both use one jmp_buf layout.
public _fltused
_fltused       DWORD   9875h
SEP_pSetJmp    POINTER NULL                           ;-> msvcrt.dll _setjmp, see SEP_InitCrt

.data?
SEP_dExcCode    DWORD   ?                               ;Code of the caught native exception
SEP_pExcAddr    POINTER ?                               ;Address where it was raised
SEP_cPanicMsg   CHRA    256 dup(?)                      ;Message of a Lua panic

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  _setjmp
; Purpose:    Forward the _setjmp calls of the static Lua library to msvcrt.dll.
;             The jump keeps the caller's return address and stack, as setjmp requires.
; Arguments:  Arg1: -> jmp_buf.
;             Arg2: Frame pointer (set by the C compiler).
; Return:     eax = 0 when called, the longjmp value when returning from longjmp.
; Note:       SEP_InitCrt must have been called before.

OPTION PROLOGUE:NONE
OPTION EPILOGUE:NONE

_setjmp proc public
  jmp SEP_pSetJmp
_setjmp endp

OPTION PROLOGUE:PrologueDef
OPTION EPILOGUE:EpilogueDef

; --------------------------------------------------------------------------------------------------
; Procedure:  SEP_InitCrt
; Purpose:    Resolve the C runtime entry points the static Lua library needs at runtime.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

SEP_InitCrt proc
  .if SEP_pSetJmp == NULL
    invoke GetModuleHandleA, addr szSepMsvcrt
    .if xax == NULL
      invoke LoadLibraryA, addr szSepMsvcrt
    .endif
    .if xax != NULL
      invoke GetProcAddress, xax, addr szSepSetJmp
      mov SEP_pSetJmp, xax
    .endif
  .endif
  xor eax, eax
  .if SEP_pSetJmp != NULL
    inc eax
  .endif
  ret
SEP_InitCrt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEP_GlobalErrorHandler
; Purpose:    Echo a string to DebugCenter.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Link:       https://chatgpt.com/c/685a52ef-4c34-800f-999b-dba9f246b7f4

SEP_GlobalErrorHandler proc pLuaState:ptr lua_State
  invoke lua_tolstring, pLuaState, 1, NULL
  .if xax == NULL
    lea xax, szLuaErrorNoMsg
  .endif
  invoke luaL_traceback, pLuaState, pLuaState, xax, 1
  mov eax, 1
  ret
SEP_GlobalErrorHandler endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEP_PanicHandler
; Purpose:    Lua panic function (a Lua error raised outside of any protected call).
;             By default Lua calls abort() after a panic, which would end ADE. Instead, the message
;             is saved and a native exception is raised, caught by SEP_ProtectedRun.
; Arguments:  Arg1: -> lua_State
; Return:     Does not return.

SEP_PanicHandler proc pLuaState:ptr lua_State
  mov SEP_cPanicMsg, 0
  invoke lua_tolstring, pLuaState, -1, NULL
  .if xax != NULL
    invoke StrCCopyA, addr SEP_cPanicMsg, xax, lengthof SEP_cPanicMsg - 1
  .endif
  invoke RaiseException, SEP_PANIC_EXCEPTION, 0, 0, NULL
  xor eax, eax
  ret
SEP_PanicHandler endp

; --------------------------------------------------------------------------------------------------
; Method:     SEP_HookProc
; Purpose:    Control Lua instruction flow to implement a "Stop" function.
; Arguments:  Arg1: -> lua_State
;             Arg2: -> lua_Debug
; Return:     eax = Number of arguments passed on the lua stack.

SEP_HookProc proc pLuaState:ptr lua_State, plua_Debug:ptr lua_Debug
;  ?mov edx, plua_Debug
;  DbgDec [xdx].lua_Debug.currentline
  .ifBitSet $ObjTmpl(Application).ScriptHost.dFlags, SEF_SCRIPT_STOP
    invoke lua_pushstring, pLuaState, $OfsCStrA("STOP")
    invoke lua_error, pLuaState
    mov eax, 1
  .else
    xor eax, eax
  .endif
  ret
SEP_HookProc endp

; --------------------------------------------------------------------------------------------------
; Method:     ScriptEngine.Done
; Purpose:    Finalize the Script engine object.
; Arguments:  None.
; Return:     Nothing.

Method ScriptEngine.Done, uses xsi
;  DbgText "ScriptEngine.Done"
  SetObject xsi
  .if [xsi].hThread != 0
    BitSet [xsi].dFlags, SEF_SCRIPT_STOP                ;Ask a running script to stop
    invoke WaitForSingleObject, [xsi].hThread, 4000     ;Wait max 4 secs
    .if eax == WAIT_TIMEOUT
      DbgWarning "Script thread was forced to terminate; some resources may not be released."
      invoke TerminateThread, [xsi].hThread, -1
    .endif
    invoke CloseHandle, [xsi].hThread                   ;The thread HANDLE is owned by this object
    mov [xsi].hThread, 0
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScriptEngine.Execute
; Purpose:    Script worker (sync/async).
; Arguments:  None.
; Return:     eax = return value (Lua error code).

;int main(int argc, char **argv) {
;
;    // Push error handler to stack
;    lua_pushcfunction(L, lua_error_handler);
;    int errfunc_index = lua_gettop(L);
;
;    // Load script
;    if (luaL_loadfile(L, argv[1]) != LUA_OK) {
;        fprintf(stderr, "Error loading file: %s\n", lua_tostring(L, -1));
;        lua_close(L);
;        return EXIT_FAILURE;
;    }
;
;    // Call script with error handler
;    if (lua_pcall(L, 0, LUA_MULTRET, errfunc_index) != LUA_OK) {
;        // Error is now the traceback string from our handler
;        fprintf(stderr, "Lua error:\n%s\n", lua_tostring(L, -1));
;        lua_pop(L, 1); // remove error message
;    }
;
;    // Clean up
;    lua_pop(L, 1); // remove error handler
;    lua_close(L);
;    return EXIT_SUCCESS;
;}

LuaAddToTable macro ElementGroup, ElementName
  
  invoke lua_pushstring, xbx, @CatStr(<$OfsCStrA(!">, ElementName, <!")>)
  invoke lua_pushcclosure, xbx, @CatStr(<addr >, ElementGroup, ElementName), 0
  invoke lua_settable, xbx, -3
endm

;Lua name and procedure name differ
LuaAddToTableEx macro LuaName, ProcName
  invoke lua_pushstring, xbx, $OfsCStrA(LuaName)
  invoke lua_pushcclosure, xbx, addr ProcName, 0
  invoke lua_settable, xbx, -3
endm


; --------------------------------------------------------------------------------------------------
; Procedure:  SEP_SetupState
; Purpose:    Load the standard libraries and register the ADE interface tables
;             (Application, Editor, Http, Canvas) in a new state.
; Arguments:  Arg1: -> lua_State
;             Arg2: -> UTF-8 script file name.
; Return:     Nothing.

SEP_SetupState proc uses xbx pLuaState:ptr lua_State, pScriptName:PSTRINGA
  mov xbx, pLuaState
  luaL_openlibs xbx                                     ;Load standard libraries

  ;Create interface tables
  invoke lua_createtable, xbx, 0, 0
  LuaAddToTable Application, BusyStart
  LuaAddToTable Application, BusyStop
  LuaAddToTable Application, DbgPrint
  LuaAddToTable Application, DbgPrintLn
  LuaAddToTable Application, FreezeUI
  LuaAddToTable Application, DebugStart
  LuaAddToTable Application, GetActiveEditor
  LuaAddToTable Application, GetClipboard
  LuaAddToTable Application, GetEditors
  LuaAddToTable Application, GetSecret
  LuaAddToTable Application, GetSolution
  LuaAddToTable Application, GetSolutionFiles
  LuaAddToTable Application, InpBox
  LuaAddToTable Application, ListBox
  LuaAddToTable Application, MsgBox
  LuaAddToTable Application, NewEditor
  LuaAddToTable Application, OpenFile
  LuaAddToTable Application, OpenSolution
  LuaAddToTable Application, Output
  LuaAddToTable Application, OutputClear
  LuaAddToTable Application, OutputLn
  LuaAddToTable Application, OutputState
  LuaAddToTable Application, RunCommand
  LuaAddToTable Application, SaveAll
  LuaAddToTable Application, SetClipboard
  LuaAddToTable Application, SetOutputFile
  LuaAddToTable Application, SetSecret
  LuaAddToTable Application, UnfreezeUI
  LuaAddToTable Application, WizardBox
  invoke lua_setglobal, xbx, $OfsCStrA("Application")

  invoke lua_createtable, xbx, 0, 0
  LuaAddToTable Editor, BeginUndo
  LuaAddToTable Editor, Close
  LuaAddToTable Editor, DelLine
  LuaAddToTable Editor, EndUndo
  LuaAddToTable Editor, GetCaretPos
  LuaAddToTable Editor, GetContentType
  LuaAddToTable Editor, GetDisplayCount
  LuaAddToTable Editor, GetFileName
  LuaAddToTable Editor, GetLineAttr
  LuaAddToTable Editor, GetLineCount
  LuaAddToTable Editor, GetLineText
  LuaAddToTable Editor, GetLineSelRange
  LuaAddToTable Editor, GetSelLineRange
  LuaAddToTable Editor, GetSelText
  LuaAddToTable Editor, GetText
  LuaAddToTable Editor, GetViewLocation
  LuaAddToTableEx "GotoLine", EditorGotoLineLua
  LuaAddToTable Editor, Hide
  LuaAddToTable Editor, HideCaret
  LuaAddToTable Editor, InsertText
  LuaAddToTable Editor, IsDirty
  LuaAddToTable Editor, Maximize
  LuaAddToTable Editor, Minimize
  LuaAddToTable Editor, NewLine
  LuaAddToTableEx "ReplaceSel", EditorInsertText
  LuaAddToTable Editor, Restore
  LuaAddToTable Editor, Save
  LuaAddToTable Editor, SaveAs
  LuaAddToTable Editor, SaveTo
  LuaAddToTable Editor, SelReset
  LuaAddToTable Editor, SelSet
  LuaAddToTable Editor, SetCaretPos
  LuaAddToTable Editor, SetChangeMarks
  LuaAddToTable Editor, SetLineAttr
  LuaAddToTable Editor, SetLineText
  LuaAddToTable Editor, SetText
  LuaAddToTable Editor, SetViewLocation
  LuaAddToTable Editor, Show
  LuaAddToTable Editor, ShowCaret
  invoke lua_setglobal, xbx, $OfsCStrA("Editor")
  invoke lua_createtable, xbx, 0, 0
  LuaAddToTableEx "Request", HttpRequest
  invoke lua_setglobal, xbx, $OfsCStrA("Http")

  ;Canvas table
  invoke lua_createtable, xbx, 0, 0
  LuaAddToTable Canvas, Capture
  LuaAddToTable Canvas, Clear
  LuaAddToTable Canvas, Close
  LuaAddToTable Canvas, Cursor
  LuaAddToTable Canvas, Edit
  LuaAddToTable Canvas, Ellipse
  LuaAddToTable Canvas, FillRect
  LuaAddToTable Canvas, Focus
  LuaAddToTable Canvas, Font
  LuaAddToTable Canvas, GetCursorPos
  LuaAddToTable Canvas, GetDpi
  LuaAddToTable Canvas, GetScreenPixel
  LuaAddToTable Canvas, GetText
  LuaAddToTable Canvas, Gradient
  LuaAddToTable Canvas, IsOpen
  LuaAddToTable Canvas, Line
  LuaAddToTable Canvas, Open
  LuaAddToTable Canvas, Pixels
  LuaAddToTable Canvas, Rect
  LuaAddToTable Canvas, Screen
  LuaAddToTable Canvas, SetText
  LuaAddToTable Canvas, SetTimer
  LuaAddToTable Canvas, SetTitle
  LuaAddToTable Canvas, Size
  LuaAddToTable Canvas, Text
  LuaAddToTable Canvas, TextSize
  LuaAddToTable Canvas, Update
  LuaAddToTable Canvas, WaitEvent
  invoke lua_setglobal, xbx, $OfsCStrA("Canvas")
  invoke ScriptSetPackagePath, xbx, pScriptName         ;require finds modules next to the script
  ret
SEP_SetupState endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEP_ProtectedRun
; Purpose:    Set up, load and run the script inside a native exception guard.
;             Lua errors are handled by lua_pcallk. Native exceptions (access violations in a
;             binding, a Lua panic, a stack overflow, ...) are caught here, so that they end the
;             script instead of ADE.
; Arguments:  Arg1: -> ScriptEngine
;             Arg2: -> lua_State
;             Arg3: -> Script buffer (UTF-8).
;             Arg4: Script length in BYTEs.
; Return:     eax = Lua status code (LUA_OK, LUA_ERRSYNTAX, LUA_ERRRUN, ...) or SEP_NATIVE_EXCEPTION.
;             When SEP_NATIVE_EXCEPTION, SEP_dExcCode and SEP_pExcAddr describe the exception.

if TARGET_BITNESS eq 32
  CreateExceptionHandler SEP_Seh                        ;Catch all exceptions
endif

SEP_ProtectedRun proc SEH_FRAME uses xbx xsi pEngine:POINTER, pLuaState:ptr lua_State, \
                                          pScript:POINTER, dScriptLen:DWORD
  local dResult:DWORD, dErrFunc:DWORD

  mov dResult, SEP_NATIVE_EXCEPTION                     ;Stays so if an exception is caught
  mov xsi, pEngine
  mov xbx, pLuaState

if TARGET_BITNESS eq 32
  .try SEP_Seh
else
  .try
endif
    invoke SEP_SetupState, xbx, [xsi].$Obj(ScriptEngine).pScriptName

    ;Setup the error handler
    invoke lua_pushcclosure, xbx, addr SEP_GlobalErrorHandler, 0
    invoke lua_gettop, xbx
    mov dErrFunc, eax

    ;Setup the call hook
    invoke lua_sethook, xbx, addr SEP_HookProc, LUA_MASKLINE, 0

    ;Load the script
    invoke luaL_loadbufferx, xbx, pScript, dScriptLen, [xsi].$Obj(ScriptEngine).pScriptName, NULL
    .if eax == LUA_OK
      ;Execute the script
      invoke lua_pcallk, xbx, 0, LUA_MULTRET, dErrFunc, 0, NULL  ;Protected call with traceback
    .endif
    mov dResult, eax                                    ;Error message on the stack if != LUA_OK

if TARGET_BITNESS eq 32
  .catch SEP_Seh
    ;eax -> EXCEPTION_RECORD, ecx = exception code
    mov SEP_dExcCode, ecx
    mov ecx, [eax].EXCEPTION_RECORD.ExceptionAddress
    mov SEP_pExcAddr, ecx
  .endcatch SEP_Seh
else
  .catch
    mov eax, ExceptRecord.ExceptionCode
    mov SEP_dExcCode, eax
    mov xax, ExceptRecord.ExceptionAddress
    mov SEP_pExcAddr, xax
    .if SEP_dExcCode == EXCEPTION_STACK_OVERFLOW
      ;Re-arm the stack guard page, otherwise a next overflow ends ADE. _resetstkoflw is
      ;  resolved at runtime, so that ADE does not need to link against the CRT.
      invoke GetModuleHandleA, addr szSepMsvcrt
      .if xax == NULL
        invoke LoadLibraryA, addr szSepMsvcrt
      .endif
      .if xax != NULL
        invoke GetProcAddress, xax, addr szSepResetStkOflw
        .if xax != NULL
          call xax                                      ;int _resetstkoflw(void)
        .endif
      .endif
    .endif
  .endcatch
  .finally
  .endfinally
endif

  mov eax, dResult
  ret
SEP_ProtectedRun endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEP_ShowNativeError
; Purpose:    Report a native exception or a Lua panic that ended a script.
; Arguments:  None.
; Return:     Nothing.

SEP_ShowNativeError proc uses xbx
  local cBuffer[1024]:CHRA

  lea xbx, cBuffer
  invoke StrCopyA, xbx, addr szLuaFatalIntro
  invoke StrCatA, xbx, addr szLuaCRLF
  invoke StrCatA, xbx, addr szLuaCRLF
  .if SEP_dExcCode == SEP_PANIC_EXCEPTION
    invoke StrCatA, xbx, addr szLuaFatalPanic
    invoke StrCatA, xbx, addr SEP_cPanicMsg
  .else
    invoke StrCatA, xbx, addr szLuaFatalCode
    invoke StrEndA, xbx
    invoke dword2hexA, xax, SEP_dExcCode
    invoke StrCatA, xbx, addr szLuaCRLF
    invoke StrCatA, xbx, addr szLuaFatalAddr
    invoke StrEndA, xbx
    invoke xword2hexA, xax, SEP_pExcAddr
  .endif
  invoke StrCatA, xbx, addr szLuaCRLF
  invoke StrCatA, xbx, addr szLuaCRLF
  invoke StrCatA, xbx, addr szLuaFatalHint
  invoke MsgBoxA, $ObjTmpl(Application).hWnd, xbx, addr szLuaFatalTitle, MB_OK or MB_ICONERROR
  ret
SEP_ShowNativeError endp

; --------------------------------------------------------------------------------------------------
; Method:     ScriptEngine.Execute
; Purpose:    Run the loaded script.
; Arguments:  None.
; Return:     eax = EXIT_SUCCESS or EXIT_FAILURE.

Method ScriptEngine.Execute, uses xbx xsi
  local dRetVal:DWORD, dStatus:DWORD
  local pScript:POINTER, dScriptLen:DWORD

;  DbgText "ScriptEngine.Execute"
  SetObject xsi

  ;Scripts pump messages (dialogs, Canvas.WaitEvent), so the user could start a second one.
  ;  Both would share the Canvas, the busy curtain and the undo groups.
  .ifBitSet [xsi].dFlags, SEF_SCRIPT_RUNNING
    invoke MsgBoxA, $ObjTmpl(Application).hWnd, addr szLuaScriptBusy, addr szLuaScriptError, \
                    MB_OK or MB_ICONWARNING
    mov eax, EXIT_FAILURE
    ExitMethod
  .endif
  BitSet [xsi].dFlags, SEF_SCRIPT_RUNNING
  BitClr [xsi].dFlags, SEF_SCRIPT_STOP                  ;A previous Stop request must not abort this run
  mov dRetVal, EXIT_FAILURE

  ;Take the ownership of the script buffer. It is passed to SEM_SCRIPT_FINISHED and released
  ;  in Application.OnLuaFinished. FileLoad can now safely load the next script.
  m2m pScript, [xsi].pScriptBuffer, xax
  m2m dScriptLen, [xsi].dScriptLen, ecx
  mov [xsi].pScriptBuffer, NULL

  ;Create a new interpreter instance. Lua uses setjmp from its first call on.
  xor ebx, ebx
  invoke SEP_InitCrt
  .if eax != FALSE
    mov xbx, $invoke(luaL_newstate)
  .endif
  .if xbx == NULL
    invoke MsgBoxA, $ObjTmpl(Application).hWnd, addr szLuaNoState, addr szLuaScriptError, \
                    MB_OK or MB_ICONERROR
    jmp @@Finish
  .endif
  invoke lua_atpanic, xbx, addr SEP_PanicHandler        ;Never let Lua call abort()

  invoke SEP_ProtectedRun, xsi, xbx, pScript, dScriptLen
  mov dStatus, eax
  .if eax == LUA_OK
    mov dRetVal, EXIT_SUCCESS
  .else
    invoke ScriptBusyEnd                                ;The error message must be visible
    invoke CvsDestroy                                   ;Canvas the script left open
    invoke ScriptOutputEnd                              ;Next output: a new Undo group
    .if dStatus == SEP_NATIVE_EXCEPTION
      invoke SEP_ShowNativeError
      ;The Lua state may be inconsistent (the exception can hit in the middle of a Lua API call).
      ;  Calling lua_close could fault again, so the state is abandoned. Its memory is leaked.
      xor ebx, ebx
    .else
      invoke lua_tolstring, xbx, -1, NULL
      .if xax == NULL
        lea xax, szLuaErrorNoMsg
      .endif
      invoke MsgBoxA, $ObjTmpl(Application).hWnd, xax, addr szLuaScriptError, MB_OK or MB_ICONERROR
      invoke lua_settop, xbx, -2                        ;lua_pop(L, 1) = Remove error message
    .endif
  .endif

@@Finish:
  invoke ScriptBusyEnd                                  ;Busy curtain the script left open
  invoke CvsDestroy                                     ;Canvas the script left open
  invoke ScriptOutputEnd                                ;Next output: a new Undo group
  invoke ScriptUndoEndAll                               ;Close undo groups the script left open
  ;Inform the main Application that the script has finished and pass an result value
  mov xax, [xsi].pOwner
  invoke PostMessage, [xax].$Obj(WinPrimer).hWnd, SEM_SCRIPT_FINISHED, dRetVal, pScript
  .if xbx != NULL
    invoke lua_close, xbx                               ;Shutdown
  .endif
  BitClr [xsi].dFlags, SEF_SCRIPT_RUNNING
  mov eax, dRetVal                                      ;EXIT_FAILURE/EXIT_SUCCESS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScriptEngine.FileLoad
; Purpose:    Load a file into the memory block.
; Arguments:  Arg1: -> WIDE FileName.
; Return:     xax -> MemBuffer or NULL if failed.

Method ScriptEngine.FileLoad, uses xbx xdi xsi, pFileName:PSTRINGW
  local hFile:HANDLE, dBytesRead:DWORD

  SetObject xsi

  ;Free previous script buffer
  mov xbx, [xsi].pScriptBuffer
  .if xbx != NULL
    MemFree xbx
    xor ebx, ebx
  .endif

  ;Store new file name (UTF-8)
  invoke WideToUTF8Size, pFileName
  invoke StrAllocA, eax
  mov xdi, xax
  invoke WideToUTF8, xax, pFileName, -1
  invoke StrReplaceA, addr [xsi].pScriptName, xdi

  ;Open the file
  xor edi, edi
  invoke CreateFileW, pFileName, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, \
                      FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    ;Get a buffer to read in the file, with room to null-terminate
    mov hFile, xax
    invoke GetFileSize, xax, NULL
    .if eax != -1
      mov edi, eax
      inc eax                                           ;ZTC
      MemAlloc eax
      .if xax != NULL
        mov xbx, xax
        invoke ReadFile, hFile, xbx, edi, addr dBytesRead, 0
        .if eax == FALSE || dBytesRead != edi
          MemFree xbx
          xor ebx, ebx
        .else
          m2z BYTE ptr [xbx + xdi]                      ;Set ZTC
        .endif
      .endif
    .endif
    invoke CloseHandle, hFile
  .endif

  mov [xsi].pScriptBuffer, xbx                          ;Store -> script buffer
  mov [xsi].dScriptLen, edi
  mov xax, xbx                                          ;Set return value
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScriptEngine.Start
; Purpose:    Start asynchronious script execution.
; Arguments:  Arg1: None
; Return:     eax = LUA_OK if succeeded, otherwise an LUA error code.

Method ScriptEngine.Start, uses xsi
  DbgText "ScriptEngine.Start"
  ;Warning: the Lua bindings access GUI objects (Editors, caret, dialogs) directly. These objects
  ;  belong to the GUI thread. Only scripts that don't use them may run asynchronously.
  SetObject xsi

  ;Only one script can run at a time
  .if [xsi].hThread != 0
    invoke WaitForSingleObject, [xsi].hThread, 0
    .if eax == WAIT_TIMEOUT
      mov eax, LUA_ERRRUN                               ;A script is still running
      ExitMethod
    .endif
    invoke CloseHandle, [xsi].hThread                   ;Release the HANDLE of the finished thread
    mov [xsi].hThread, 0
  .endif

  mov [xsi].dFlags, 0                                   ;Reset all flags
  invoke CreateThread, NULL, 0, $MethodAddr(xsi::ScriptEngine.Execute), xsi, CREATE_SUSPENDED, NULL
  .if xax != 0
    mov [xsi].hThread, xax
    invoke ResumeThread, xax
    mov eax, LUA_OK
  .else
    mov eax, LUA_ERRRUN                                 ;Thread creation failed
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScriptEngine.Stop
; Purpose:    Stop script execution.
; Arguments:  None.
; Return:     Nothing.

Method ScriptEngine.Stop
  DbgText "ScriptEngine.Stop"
  SetObject xcx
  BitSet [xcx].dFlags, SEF_SCRIPT_STOP
MethodEnd
