; ==================================================================================================
; Title:      ADE_Debugger.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - debugger, based on the Microsoft Debugger
;             Engine (dbgeng.dll, interfaces: ADE_DbgEng.inc).
; Notes:      - The engine runs in its own thread (DbgThread): all calls of the engine must come from
;               the thread that created it and waiting for the program must not block ADE.
;               The only exception is IDebugControl.SetInterrupt (DbgInterrupt).
;             - ADE => thread: DbgResume, DbgCommand, DbgStop set dDbgCmd and signal hDbgCmdEvent.
;               Thread => ADE: WM_ADE_DEBUG (Application.OnDebug), lParam -> memory that the
;               receiver frees.
;             - Breakpoints belong to the EditorLine (dDbgMark, DBGM_BREAKPOINT), so they move with
;               the text. ADE_Breakpoints.inc keeps them for closed files and saves them in the
;               projects. DbgBpCollect copies them to DbgBps for the thread, protected by DbgLock.
;             - A breakpoint changed while the program runs: the program is interrupted, the
;               breakpoints are set again and the program continues (dDbgSilent).
;             - The program needs a PDB: SysSetup ..., DEBUG(...).
;             - dbgeng.dll: Debugging Tools of the Windows SDK if installed, otherwise of Windows.
;               It is loaded once and never released.
;             - A 32 bit ADE uses the 32 bit engine: it can debug 32 bit programs only.
;             - The engine passes addresses as QWORDs in both bitnesses. "mov QWORD, 0" clears only the
;               lower half in 32 bit code: use the macros QwZero, QwCopy, QwAdd and QwSub. ICall passes
;               a constant as DWORD: use qDbgNull for a QWORD argument.
;             - Started by the script ADE_DebugStart.lua => Application.DebugStart(sExe, sArgs, dPID).
; ==================================================================================================


DBG_BP_MAX          equ   256                           ;Max. breakpoints
DBG_TEXT_MAX        equ   32768                         ;Bytes of a report
DBG_LINE_MAX        equ   1024                          ;wsprintfA limit
DBG_ARGS_MAX        equ   2048                          ;Arguments of the program

;EditorLine.dDbgMark
DBGM_BREAKPOINT     equ   BIT00
DBGM_CURRENT        equ   BIT01                         ;The program is stopped here

;dDbgState
DBGS_NONE           equ   0                             ;No program
DBGS_RUNNING        equ   1                             ;Also while it is started
DBGS_STOPPED        equ   2

;dDbgCmd
DBGC_NONE           equ   0
DBGC_GO             equ   1
DBGC_STEPOVER       equ   2
DBGC_STEPINTO       equ   3
DBGC_STEPOUT        equ   4
DBGC_TOLINE         equ   5                             ;DbgToLine
DBGC_EXECUTE        equ   6                             ;cDbgCommand
DBGC_STOP           equ   7
DBGC_SETVALUE       equ   8                             ;dDbgSetList, dDbgSetIndex, cDbgSetValue
DBGC_REFRESH        equ   10                            ;Fill the lists again
DBGC_FRAME          equ   11                            ;dDbgSetIndex: show the locals of this stack frame
DBGC_EXPAND         equ   9                             ;dDbgSetList, dDbgSetIndex: expand or collapse

;wParam of WM_ADE_DEBUG
DBGE_TEXT           equ   0                             ;lParam -> ANSI text for the output pane
DBGE_STOPPED        equ   1                             ;lParam -> DBG_STOP
DBGE_ENDED          equ   2                             ;lParam = 0
DBGE_ROWS           equ   3                             ;lParam -> DBG_ROWS: content of a list

DBG_CLR_BP          equ   $RGB(255, 45, 45)             ;Breakpoint = color of the toolbar icon
DBG_CLR_CURRENT     equ   $RGB(255, 204, 51)            ;Current line
DBG_CLR_CURR_LIGHT  equ   $RGB(122, 91, 0)
DBG_CLR_TINT        equ   $RGB(255, 225, 0)
DBG_TINT_ALPHA      equ   96                            ;Tint of the current line

DBG_BP struct
  dLine             DWORD     ?                         ;Line number (1 based)
  dReserved         DWORD     ?
  cFile             CHRA      MAX_PATH dup(?)
DBG_BP ends

;Lists of the debugger window (ADE_DbgWnd.inc)
DBGL_REGISTERS      equ   0
DBGL_LOCALS         equ   1
DBGL_GLOBALS        equ   2
DBGL_STACK          equ   3                             ;Function, line, file
DBGL_MEMORY         equ   4                             ;Address, bytes, characters
DBGL_COUNT          equ   5

DBG_FRAME_MAX       equ   32                            ;Stack frames
DBG_MEM_LINES       equ   128                           ;Memory: rows of 8 bytes

DBG_ROW_MAX         equ   400                           ;Rows per list
DBG_GLOBAL_MAX      equ   300                           ;Global variables
DBG_EXPAND_MAX      equ   64                            ;Expanded variables
DBG_PATH_CHARS      equ   256

;DBG_ROW.dFlags
DBGR_EXPANDABLE     equ   BIT00
DBGR_EXPANDED       equ   BIT01
DBGR_CHANGED        equ   BIT02                         ;Set by DbgWinRows

DBG_ROW struct
  dFlags            DWORD     ?                         ;DBGR_xxx
  dLevel            DWORD     ?                         ;Indentation
  cName             CHRA      96 dup(?)
  cValue            CHRA      200 dup(?)
  cType             CHRA      160 dup(?)                ;Registers: decimal value, flags, instruction
  cBefore           CHRA      200 dup(?)                ;DBGR_CHANGED: value at the previous stop
DBG_ROW ends

DBG_ROWS struct
  dList             DWORD     ?                         ;DBGL_xxx
  dCount            DWORD     ?
  dNewStop          DWORD     ?                         ;TRUE = the program has stopped again
  dFrame            DWORD     ?                         ;Selected stack frame
  Rows              DBG_ROW   DBG_ROW_MAX dup(<>)
DBG_ROWS ends

;Register sets of the register list (dDbgRegSets), order of pDbgRegSets64
DBGS_SET_GENERAL    equ   BIT00
DBGS_SET_SEGMENT    equ   BIT01
DBGS_SET_FPU        equ   BIT02
DBGS_SET_MMX        equ   BIT03
DBGS_SET_SSE        equ   BIT04
DBGS_SET_AVX        equ   BIT05
DBGS_SET_DEBUG      equ   BIT06
DBGS_SET_MASK       equ   07Fh
DBGS_SET_COUNT      equ   7

;Elements of the vector registers (dDbgVecFormat)
DBGV_FLOAT          equ   0
DBGV_DOUBLE         equ   1
DBGV_INT32          equ   2
DBGV_INT64          equ   3
DBGV_HEX            equ   4                             ;64 bit, hexadecimal

DBG_XSTATE_AVX      equ   BIT02                         ;XSTATE_MASK_AVX

if TARGET_BITNESS eq 32
  DBG_PEB_IMAGEBASE equ   08h                           ;PEB.ImageBaseAddress
else
  DBG_PEB_IMAGEBASE equ   10h
endif

;QWORD operations for both bitnesses. Arguments: memory, for QwAdd and QwSub a constant
QwZero macro Dst:req
  mov DWORD ptr Dst, 0
  mov DWORD ptr Dst[4], 0
endm

QwCopy macro Dst:req, Src:req                           ;;Uses eax
  mov eax, DWORD ptr Src
  mov DWORD ptr Dst, eax
  mov eax, DWORD ptr Src[4]
  mov DWORD ptr Dst[4], eax
endm

QwAdd macro Dst:req, Value:req
  add DWORD ptr Dst, Value
  adc DWORD ptr Dst[4], 0
endm

QwSub macro Dst:req, Value:req
  sub DWORD ptr Dst, Value
  sbb DWORD ptr Dst[4], 0
endm

DBG_STOP struct
  dLine             DWORD     ?                         ;0 = no source line
  cFile             CHRA      MAX_PATH dup(?)
DBG_STOP ends

.const
DefGUID IID_IDebugClient_ADE,       %sIID_IDebugClient
DefGUID IID_IDebugControl_ADE,      %sIID_IDebugControl
DefGUID IID_IDebugRegisters_ADE,    %sIID_IDebugRegisters
DefGUID IID_IDebugSymbols_ADE,      %sIID_IDebugSymbols
DefGUID IID_IDebugDataSpaces_ADE,   %sIID_IDebugDataSpaces
DefGUID IID_IDebugSysObjects_ADE,   %sIID_IDebugSystemObjects
DefGUID IID_IDebugSymGroup2_ADE,    %sIID_IDebugSymbolGroup2
DefGUID IID_IDebugOutputCb_ADE,     %sIID_IDebugOutputCallbacks

CStrA szDbgRegs64,        "rax rbx rcx rdx rsi rdi rbp rsp r8 r9 r10 r11 r12 r13 r14 r15 rip efl"
CStrA szDbgRegsApx,       "rax rbx rcx rdx rsi rdi rbp rsp r8 r9 r10 r11 r12 r13 r14 r15 r16 r17 r18 r19 r20 r21 r22 r23 r24 r25 r26 r27 r28 r29 r30 r31 rip efl"
CStrA szDbgRegs32,        "eax ebx ecx edx esi edi ebp esp eip efl"
CStrA szDbgRegsSeg,       "cs ds es fs gs ss"
CStrA szDbgRegsFpu,       "fpcw fpsw fptw st0 st1 st2 st3 st4 st5 st6 st7"
CStrA szDbgRegsMmx,       "mm0 mm1 mm2 mm3 mm4 mm5 mm6 mm7"
CStrA szDbgRegsSse64,     "mxcsr xmm0 xmm1 xmm2 xmm3 xmm4 xmm5 xmm6 xmm7 xmm8 xmm9 xmm10 xmm11 xmm12 xmm13 xmm14 xmm15"
CStrA szDbgRegsSse32,     "mxcsr xmm0 xmm1 xmm2 xmm3 xmm4 xmm5 xmm6 xmm7"
CStrA szDbgRegsAvx64,     "ymm0 ymm1 ymm2 ymm3 ymm4 ymm5 ymm6 ymm7 ymm8 ymm9 ymm10 ymm11 ymm12 ymm13 ymm14 ymm15"
CStrA szDbgRegsNone,      ""
CStrA szDbgRegsDbg,       "dr0 dr1 dr2 dr3 dr6 dr7"
align @WordSize
pDbgRegSets64       POINTER   offset szDbgRegs64, offset szDbgRegsSeg, offset szDbgRegsFpu, offset szDbgRegsMmx
                    POINTER   offset szDbgRegsSse64, offset szDbgRegsAvx64, offset szDbgRegsDbg
pDbgRegSets32       POINTER   offset szDbgRegs32, offset szDbgRegsSeg, offset szDbgRegsFpu, offset szDbgRegsMmx
                    POINTER   offset szDbgRegsSse32, offset szDbgRegsNone, offset szDbgRegsDbg
qDbgNull            QWORD     0                         ;QWORD argument of ICall
r8DbgSmall          REAL8     0.0001
r8DbgLarge          REAL8     10000000000.0
;Variables of the ObjAsm runtime (DEBUG mode), not shown: beginnings of names
CStrA szDbgHidden,        "?? $ DbgColor DbgPlot DbgHighContrast DbgCritSect pDbgIpStr wDbgIpPort hDbgInternet hDbgDev pObjErrTable dObjErrTable pObjIDTable dObjIDTable _"
CStr szDbgStartScript,    "ADE_DebugStart.lua"

.data
align ALIGN_DATA
dDbgState           DWORD     DBGS_NONE
dDbgCmd             DWORD     DBGC_NONE
dDbgSilent          DWORD     FALSE                     ;Interrupted to set the breakpoints again
dDbgBpDirty         DWORD     FALSE
dDbgBpCount         DWORD     0
dDbgLockInit        DWORD     FALSE
dDbgCapture         DWORD     FALSE                     ;Engine output => pDbgText
dDbgTextLen         DWORD     0
hDbgThread          HANDLE    0
hDbgCmdEvent        HANDLE    0
hDbgWnd             HWND      0                         ;Receiver of WM_ADE_DEBUG
hDbgLib             HANDLE    0
pDbgBps             POINTER   NULL                      ;-> DBG_BP[DBG_BP_MAX]
pDbgText            POINTER   NULL                      ;-> Report
pDbgClient          POINTER   NULL                      ;Only for the thread
pDbgControl         POINTER   NULL                      ;Shared: use DbgLock
pDbgRegs            POINTER   NULL
pDbgSymbols         POINTER   NULL
pDbgData            POINTER   NULL
pDbgSysObj          POINTER   NULL
pDbgGlobals         POINTER   NULL                      ;-> DBG_GLOBAL_MAX names of DBG_PATH_CHARS
dDbgGlobalCount     DWORD     0
dDbgExpandCount     DWORD     0
dDbgSetList         DWORD     0                         ;DBGC_SETVALUE, DBGC_EXPAND
dDbgSetIndex        DWORD     0
dDbgSetCell         DWORD     -1                        ;Element of a vector register, highest = 0
dDbgFrame           DWORD     0                         ;Selected stack frame, 0 = innermost
dDbgNewStop         DWORD     FALSE
align @WordSize
hDbgStepFocus       HWND      0                         ;Focus at the next stop, see DbgWinStepped
qDbgMemory          QWORD     0                         ;Address of the memory pane, 0 = none
dDbgRegSets         DWORD     DBGS_SET_GENERAL          ;ADE.ini [Debugger] Registers
dDbgRegAvail        DWORD     DBGS_SET_MASK             ;Register sets of this CPU and program
dDbgRegApx          DWORD     FALSE                     ;r16..r31 exist
dDbgVecFormat       DWORD     DBGV_FLOAT                ;ADE.ini [Debugger] VectorFormat
dDbgWinShown        DWORD     FALSE                     ;The debugger window is visible
hDbgNumFont         HFONT     0                         ;Line number font of hDbgBoldFont
hDbgBoldFont        HFONT     0
hDbgMarkDC          HDC       0                         ;1x1 pixel source of the line tint
szDbgPattern        BYTE      "%s", 33, "*", 0          ;33 = exclamation mark (macro escape character)
DbgOutVtbl          POINTER   DbgOutQueryInterface, DbgOutAddRef, DbgOutAddRef, DbgOutOutput
DbgOut              POINTER   DbgOutVtbl                ;IDebugOutputCallbacks instance

.data?
DbgLock             CRITICAL_SECTION <>
DbgToLine           DBG_BP    <>                        ;Target of "Run to cursor"
cDbgCommand         CHRA      DBG_LINE_MAX dup(?)
cDbgExe             CHRA      MAX_PATH dup(?)
cDbgArgs            CHRA      DBG_ARGS_MAX dup(?)       ;Arguments of the program
dDbgConPID          DWORD     ?                         ;Process whose console the program uses or 0
hDbgConProc         HANDLE    ?                         ;Its HANDLE: ended after the debug session
cDbgSetValue        CHRA      256 dup(?)
DbgFrames           DEBUG_STACK_FRAME DBG_FRAME_MAX dup(<>)
dDbgFrameCount      DWORD     ?
cDbgExpand          CHRA      DBG_EXPAND_MAX*DBG_PATH_CHARS dup(?)    ;Paths "1:pSelf.Area"

.code

; ==================================================================================================
;    Engine thread
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgAdd
; Purpose:    Append a text to the report.
; Arguments:  Arg1: -> ANSI text.
; Return:     Nothing.

DbgAdd proc uses xbx xdi pText:POINTER
  invoke StrLengthA, pText
  mov ebx, eax
  mov ecx, DBG_TEXT_MAX - 1
  sub ecx, dDbgTextLen
  .if ebx > ecx
    mov ebx, ecx
  .endif
  .if ebx != 0 && pDbgText != NULL
    mov xdi, pDbgText
    mov eax, dDbgTextLen
    add xdi, xax
    invoke MemClone, xdi, pText, ebx
    add dDbgTextLen, ebx
    mov BYTE ptr [xdi + xbx], 0
  .endif
  ret
DbgAdd endp

DbgAddF macro Fmt:req, Args:vararg
  invoke wsprintfA, addr cLine, Fmt, Args
  invoke DbgAdd, addr cLine
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgPostText
; Purpose:    Send a text to the output pane.
; Arguments:  Arg1: -> ANSI text.
; Return:     Nothing.

DbgPostText proc uses xbx xdi pText:POINTER
  invoke StrLengthA, pText
  .if eax != 0
    lea ebx, [eax + 1]
    MemAlloc ebx
    .if xax != NULL
      mov xdi, xax
      invoke MemClone, xdi, pText, ebx
      invoke PostMessage, hDbgWnd, WM_ADE_DEBUG, DBGE_TEXT, xdi
      .if eax == FALSE
        MemFree xdi
      .endif
    .endif
  .endif
  ret
DbgPostText endp

DbgReportSend proc                                      ;Send the report and start a new one
  .if dDbgTextLen != 0
    invoke DbgPostText, pDbgText
    mov dDbgTextLen, 0
  .endif
  ret
DbgReportSend endp

; --------------------------------------------------------------------------------------------------
; IDebugOutputCallbacks

DbgGuidEqual proc uses xbx pGuid1:POINTER, pGuid2:POINTER     ;eax = TRUE if equal
  mov xcx, pGuid1
  mov xdx, pGuid2
  xor ebx, ebx
  .while ebx < sizeof(GUID)
    mov eax, [xcx + xbx]
    .if eax != [xdx + xbx]
      xor eax, eax
      ret
    .endif
    add ebx, sizeof(DWORD)
  .endw
  mov eax, TRUE
  ret
DbgGuidEqual endp

DbgOutQueryInterface proc uses xbx pThis:POINTER, pIID:POINTER, ppObj:POINTER
  ;Only these interfaces: the engine asks for newer ones (IDebugOutputCallbacks2, ...Wide) and
  ;  would call methods that DbgOutVtbl does not have
  invoke DbgGuidEqual, pIID, addr IID_IUnknown
  mov ebx, eax
  invoke DbgGuidEqual, pIID, addr IID_IDebugOutputCb_ADE
  or ebx, eax
  mov xdx, ppObj
  .if ebx != FALSE
    m2m POINTER ptr [xdx], pThis, xax
    xor eax, eax                                        ;S_OK
  .else
    m2z POINTER ptr [xdx]
    mov eax, E_NOINTERFACE
  .endif
  ret
DbgOutQueryInterface endp

DbgOutAddRef proc pThis:POINTER                         ;Also Release: static instance
  mov eax, 1
  ret
DbgOutAddRef endp

DbgOutOutput proc pThis:POINTER, dMask:DWORD, pText:POINTER
  .ifBitSet dMask, DEBUG_OUTPUT_DEBUGGEE
    invoke DbgPostText, pText                           ;OutputDebugString of the program
  .elseif dDbgCapture != FALSE
    invoke DbgAdd, pText
  .endif
  xor eax, eax
  ret
DbgOutOutput endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgExecute
; Purpose:    Execute an engine command, its output is added to the report.
; Arguments:  Arg1: -> ANSI command (WinDbg syntax).
; Return:     eax = HRESULT.

DbgExecute proc uses xbx pCommand:POINTER
  mov dDbgCapture, TRUE
  ICall pDbgControl::IDebugControl.Execute, DEBUG_OUTCTL_THIS_CLIENT, pCommand, DEBUG_EXECUTE_DEFAULT
  mov ebx, eax
  mov dDbgCapture, FALSE
  mov eax, ebx
  ret
DbgExecute endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgLineOffset
; Purpose:    Address of a source line.
; Arguments:  Arg1: -> DBG_BP.
;             Arg2: -> QWORD, receives the address.
; Return:     eax = HRESULT.

DbgLineOffset proc uses xbx xdi pBP:POINTER, pOffset:POINTER
  mov xbx, pBP
  ICall pDbgSymbols::IDebugSymbols.GetOffsetByLine, [xbx].DBG_BP.dLine, addr [xbx].DBG_BP.cFile, pOffset
  .if eax != S_OK
    ;The PDB may hold another spelling of the folder: only the file name
    lea xdi, [xbx].DBG_BP.cFile
    mov xcx, xdi
    .while BYTE ptr [xcx] != 0
      .if BYTE ptr [xcx] == "\"
        lea xdi, [xcx + 1]
      .endif
      inc xcx
    .endw
    ICall pDbgSymbols::IDebugSymbols.GetOffsetByLine, [xbx].DBG_BP.dLine, xdi, pOffset
  .endif
  ret
DbgLineOffset endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgBpAdd
; Purpose:    Set a breakpoint in the program.
; Arguments:  Arg1: Address.
;             Arg2: Additional flags (DEBUG_BREAKPOINT_ONE_SHOT) or 0.
; Return:     eax = HRESULT.

DbgBpAdd proc qOffset:QWORD, dFlags:DWORD
  local pBP:POINTER

  ICall pDbgControl::IDebugControl.AddBreakpoint, DEBUG_BREAKPOINT_CODE, DEBUG_ANY_ID, addr pBP
  .if eax == S_OK
    ICall pBP::IDebugBreakpoint.SetOffset, qOffset
    .if eax == S_OK
      mov eax, dFlags
      or eax, DEBUG_BREAKPOINT_ENABLED
      ICall pBP::IDebugBreakpoint.AddFlags, eax
    .endif
  .endif
  ret
DbgBpAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgBpSync
; Purpose:    Set all breakpoints of ADE again if they have changed. The program must be stopped.
;             Lines without code are reported.
; Arguments:  None.
; Return:     Nothing.

DbgBpSync proc uses xbx xdi
  local dCount:DWORD, pBP:POINTER, qOffset:QWORD, cLine[DBG_LINE_MAX]:CHRA

  .if dDbgBpDirty == FALSE
    ret
  .endif
  .while TRUE
    mov dCount, 0
    ICall pDbgControl::IDebugControl.GetNumberBreakpoints, addr dCount
    .break .if dCount == 0
    ICall pDbgControl::IDebugControl.GetBreakpointByIndex, 0, addr pBP
    .break .if eax != S_OK
    ICall pDbgControl::IDebugControl.RemoveBreakpoint, pBP
    .break .if eax != S_OK
  .endw

  invoke EnterCriticalSection, addr DbgLock
  mov dDbgBpDirty, FALSE
  xor edi, edi
  mov xbx, pDbgBps
  .while edi < dDbgBpCount
    invoke DbgLineOffset, xbx, addr qOffset
    .if eax == S_OK
      invoke DbgBpAdd, qOffset, 0
    .endif
    .if eax != S_OK
      DbgAddF $OfsCStrA("!! No breakpoint possible: %s(%d)", 13, 10), addr [xbx].DBG_BP.cFile, \
              [xbx].DBG_BP.dLine
    .endif
    add xbx, sizeof(DBG_BP)
    inc edi
  .endw
  invoke LeaveCriticalSection, addr DbgLock
  invoke DbgReportSend
  ret
DbgBpSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgEngineLoad
; Purpose:    Load dbgeng.dll (once) and create the interfaces.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

DbgFnCreate         typedef proto :POINTER, :POINTER
PDbgFnCreate        typedef ptr DbgFnCreate

DbgEngineLoad proc uses xbx
  local cPath[2*MAX_PATH]:CHRA, dSize:DWORD, hKey:HKEY, pControl:POINTER, pCreate:PDbgFnCreate

  .if hDbgLib == 0
    ;Windows SDK: KitsRoot10 = "C:\Program Files (x86)\Windows Kits\10\"
    mov cPath[0], 0
    invoke RegOpenKeyExA, HKEY_LOCAL_MACHINE, \
                          $OfsCStrA("SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots"), \
                          0, KEY_READ, addr hKey
    .if eax == ERROR_SUCCESS
      mov dSize, MAX_PATH
      invoke RegQueryValueExA, hKey, $OfsCStrA("KitsRoot10"), NULL, NULL, addr cPath, addr dSize
      mov ebx, eax
      invoke RegCloseKey, hKey
      .if ebx == ERROR_SUCCESS
if TARGET_BITNESS eq 32
        invoke lstrcatA, addr cPath, $OfsCStrA("Debuggers\x86\dbgeng.dll")
else
        invoke lstrcatA, addr cPath, $OfsCStrA("Debuggers\x64\dbgeng.dll")
endif
        ;The engine must find its own dbghelp.dll
        invoke LoadLibraryExA, addr cPath, 0, LOAD_WITH_ALTERED_SEARCH_PATH
        mov hDbgLib, xax
      .endif
    .endif
    .if hDbgLib == 0
      mov hDbgLib, $invoke(LoadLibraryA, $OfsCStrA("dbgeng.dll"))
    .endif
  .endif
  .if hDbgLib != 0
    invoke GetProcAddress, hDbgLib, $OfsCStrA("DebugCreate")
    .if xax != NULL
      mov pCreate, xax
      invoke pCreate, addr IID_IDebugClient_ADE, addr pDbgClient
      .if eax == S_OK
        m2z pControl
        ICall pDbgClient::IDebugClient.QueryInterface, addr IID_IDebugControl_ADE, addr pControl
        mov ebx, eax
        ICall pDbgClient::IDebugClient.QueryInterface, addr IID_IDebugRegisters_ADE, addr pDbgRegs
        or ebx, eax
        ICall pDbgClient::IDebugClient.QueryInterface, addr IID_IDebugSymbols_ADE, addr pDbgSymbols
        or ebx, eax
        ICall pDbgClient::IDebugClient.QueryInterface, addr IID_IDebugDataSpaces_ADE, addr pDbgData
        or ebx, eax
        ICall pDbgClient::IDebugClient.QueryInterface, addr IID_IDebugSysObjects_ADE, addr pDbgSysObj
        or ebx, eax
        invoke EnterCriticalSection, addr DbgLock
        m2m pDbgControl, pControl, xax
        invoke LeaveCriticalSection, addr DbgLock
        .if ebx == S_OK
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  ret
DbgEngineLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgEngineFree
; Purpose:    End the session and release the interfaces.
; Arguments:  None.
; Return:     Nothing.

DbgItfRelease macro pItf:req
  .if pItf != NULL
    ICall pItf::IUnknown.Release
    m2z pItf
  .endif
endm

DbgEngineFree proc
  .if pDbgClient != NULL
    ICall pDbgClient::IDebugClient.TerminateProcesses   ;Nothing to do after a normal end
    ICall pDbgClient::IDebugClient.EndSession, DEBUG_END_PASSIVE
    ICall pDbgClient::IDebugClient.SetOutputCallbacks, NULL
  .endif
  DbgItfRelease pDbgSymbols
  DbgItfRelease pDbgSysObj
  DbgItfRelease pDbgData
  DbgItfRelease pDbgRegs
  invoke EnterCriticalSection, addr DbgLock             ;See DbgInterrupt
  DbgItfRelease pDbgControl
  invoke LeaveCriticalSection, addr DbgLock
  DbgItfRelease pDbgClient
  ret
DbgEngineFree endp

; ==================================================================================================
;    Content of the debugger window (engine thread)
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWordNext
; Purpose:    Get the next word of a list separated by blanks.
; Arguments:  Arg1: -> Position in the list.
;             Arg2: -> Buffer of 32 characters.
; Return:     xax -> Next position or NULL if there are no more words.

DbgWordNext proc pPos:POINTER, pWord:POINTER
  mov xax, pPos
  mov xdx, pWord
  .while BYTE ptr [xax] == " "
    inc xax
  .endw
  .if BYTE ptr [xax] == 0
    xor eax, eax
    ret
  .endif
  .while BYTE ptr [xax] != 0 && BYTE ptr [xax] != " "
    mov cl, [xax]
    mov [xdx], cl
    inc xax
    inc xdx
  .endw
  mov BYTE ptr [xdx], 0
  ret
DbgWordNext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgGlobalsFind
; Purpose:    Collect the names of the global variables of the program: symbols with a type in
;             writable sections. Variables of the ObjAsm runtime are skipped (szDbgHidden).
; Arguments:  None.
; Return:     Nothing.

DbgGlobalsFind proc uses xbx xdi xsi
  local qBase:QWORD, qPeb:QWORD, qMod:QWORD, qOffset:QWORD, qHandle:QWORD, qTypeMod:QWORD
  local dIndex:DWORD, dUsed:DWORD, dSections:DWORD, dTypeID:DWORD, dHide:DWORD
  local cModule[128]:CHRA, cPattern[160]:CHRA, cSymbol[DBG_PATH_CHARS]:CHRA, cWord[32]:CHRA
  local Header[4096]:BYTE

  mov dDbgGlobalCount, 0
  .if pDbgGlobals == NULL
    ret
  .endif
  ;Base address of the executable: PEB.ImageBaseAddress
  ICall pDbgSysObj::IDebugSystemObjects.GetCurrentProcessPeb, addr qPeb
  .if eax != S_OK
    ret
  .endif
  QwAdd qPeb, DBG_PEB_IMAGEBASE
  QwZero qBase
  ICall pDbgData::IDebugDataSpaces.ReadVirtual, qPeb, addr qBase, sizeof(POINTER), addr dUsed
  .if eax != S_OK
    ret
  .endif
  ICall pDbgSymbols::IDebugSymbols.GetModuleByOffset, qBase, 0, addr dIndex, addr qMod
  .if eax != S_OK
    ret
  .endif
  mov cModule[0], 0
  ICall pDbgSymbols::IDebugSymbols.GetModuleNames, dIndex, qDbgNull, NULL, 0, NULL, addr cModule, 128, \
                                   addr dUsed, NULL, 0, NULL
  ;PE header: section table
  invoke MemZero, addr Header, sizeof Header
  ICall pDbgData::IDebugDataSpaces.ReadVirtual, qBase, addr Header, sizeof Header, addr dUsed
  lea xsi, Header
  mov eax, [xsi].IMAGE_DOS_HEADER.e_lfanew
  .if eax > 3000
    ret
  .endif
  add xsi, xax                                          ;xsi -> IMAGE_NT_HEADERS
  movzx eax, WORD ptr [xsi + 6]                         ;FileHeader.NumberOfSections
  .if eax > 20
    mov eax, 20
  .endif
  mov dSections, eax
  movzx eax, WORD ptr [xsi + 20]                        ;FileHeader.SizeOfOptionalHeader
  lea xsi, [xsi + xax + 24]                             ;xsi -> IMAGE_SECTION_HEADER[]

  invoke wsprintfA, addr cPattern, addr szDbgPattern, addr cModule
  ICall pDbgSymbols::IDebugSymbols.StartSymbolMatch, addr cPattern, addr qHandle
  .if eax != S_OK
    ret
  .endif
  .while dDbgGlobalCount < DBG_GLOBAL_MAX
    ICall pDbgSymbols::IDebugSymbols.GetNextSymbolMatch, qHandle, addr cSymbol, DBG_PATH_CHARS, \
                                     addr dUsed, addr qOffset
    .break .if eax != S_OK

    ;In a writable section?
    mov eax, DWORD ptr qOffset
    sub eax, DWORD ptr qBase                            ;RVA
    xor edx, edx
    mov xcx, xsi
    mov ebx, dSections
    .while ebx != 0
      mov edi, eax
      sub edi, [xcx].IMAGE_SECTION_HEADER.VirtualAddress
      .if !CARRY? && edi < [xcx].IMAGE_SECTION_HEADER.Misc.VirtualSize
        .if [xcx].IMAGE_SECTION_HEADER.Characteristics & IMAGE_SCN_MEM_WRITE
          inc edx
        .endif
        .break
      .endif
      add xcx, sizeof(IMAGE_SECTION_HEADER)
      dec ebx
    .endw
    .continue .if edx == 0

    ;Name without the module
    lea xdi, cSymbol
    mov xcx, xdi
    .while BYTE ptr [xcx] != 0
      .if BYTE ptr [xcx] == "!"
        lea xdi, [xcx + 1]
        .break
      .endif
      inc xcx
    .endw
    mov dHide, FALSE
    lea xbx, szDbgHidden
    .while TRUE
      invoke DbgWordNext, xbx, addr cWord
      .break .if xax == NULL
      mov xbx, xax
      lea xcx, cWord
      mov xdx, xdi
      .while BYTE ptr [xcx] != 0
        mov al, [xcx]
        .break .if al != BYTE ptr [xdx]
        inc xcx
        inc xdx
      .endw
      .if BYTE ptr [xcx] == 0                           ;The name begins with this word
        mov dHide, TRUE
        .break
      .endif
    .endw
    .continue .if dHide != FALSE

    ICall pDbgSymbols::IDebugSymbols.GetSymbolTypeId, addr cSymbol, addr dTypeID, addr qTypeMod
    .continue .if eax != S_OK

    ;Known already? (public symbol of the same variable). Insert sorted by name.
    xor ebx, ebx
    .while ebx < dDbgGlobalCount
      mov eax, ebx
      imul eax, eax, DBG_PATH_CHARS
      add xax, pDbgGlobals
      invoke lstrcmpiA, addr cSymbol, xax
      .break .if SDWORD ptr eax <= 0
      inc ebx
    .endw
    .if ebx < dDbgGlobalCount
      mov eax, ebx
      imul eax, eax, DBG_PATH_CHARS
      add xax, pDbgGlobals
      invoke lstrcmpA, addr cSymbol, xax
      .continue .if eax == 0
      mov edi, dDbgGlobalCount
      .while edi > ebx
        mov eax, edi
        imul eax, eax, DBG_PATH_CHARS
        add xax, pDbgGlobals
        lea xdx, [xax - DBG_PATH_CHARS]
        invoke lstrcpyA, xax, xdx
        dec edi
      .endw
    .endif
    mov eax, ebx
    imul eax, eax, DBG_PATH_CHARS
    add xax, pDbgGlobals
    mov xcx, xax
    invoke lstrcpyA, xcx, addr cSymbol
    inc dDbgGlobalCount
  .endw
  ICall pDbgSymbols::IDebugSymbols.EndSymbolMatch, qHandle
  ret
DbgGlobalsFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgGroupPath
; Purpose:    Path of a symbol in its group, e.g. "1:pSelf.Area". It identifies expanded variables.
; Arguments:  Arg1: -> IDebugSymbolGroup2.
;             Arg2: DBGL_xxx.
;             Arg3: Index in the group.
;             Arg4: -> Buffer of DBG_PATH_CHARS characters.
; Return:     Nothing.

DbgGroupPath proc uses xbx pGroup:POINTER, dList:DWORD, dIndex:DWORD, pBuffer:POINTER
  local cPath[DBG_PATH_CHARS]:CHRA, cName[DBG_PATH_CHARS]:CHRA, dUsed:DWORD, dDepth:DWORD, dLength:DWORD
  local Param:DEBUG_SYMBOL_PARAMETERS

  mov cPath[0], 0
  mov dDepth, 0
  mov ebx, dIndex
  .while ebx != DEBUG_ANY_ID && dDepth < 16
    mov cName[0], 0
    ICall pGroup::IDebugSymbolGroup2.GetSymbolName, ebx, addr cName, DBG_PATH_CHARS/2, addr dUsed
    invoke lstrlenA, addr cName
    mov dLength, eax
    invoke lstrlenA, addr cPath
    add eax, dLength
    .break .if eax > DBG_PATH_CHARS - 8
    .if dDepth != 0
      invoke lstrcatA, addr cName, $OfsCStrA(".")
    .endif
    invoke lstrcatA, addr cName, addr cPath
    invoke lstrcpyA, addr cPath, addr cName
    mov Param.ParentSymbol, DEBUG_ANY_ID
    ICall pGroup::IDebugSymbolGroup2.GetSymbolParameters, ebx, 1, addr Param
    .break .if eax != S_OK
    mov ebx, Param.ParentSymbol
    inc dDepth
  .endw
  invoke wsprintfA, pBuffer, $OfsCStrA("%d:%s"), dList, addr cPath
  ret
DbgGroupPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgExpandFind
; Purpose:    Find a path in the table of the expanded variables.
; Arguments:  Arg1: -> Path (DbgGroupPath).
; Return:     xax -> Entry or NULL.

DbgExpandFind proc uses xbx xdi pPath:POINTER
  lea xdi, cDbgExpand
  xor ebx, ebx
  .while ebx < dDbgExpandCount
    invoke lstrcmpA, xdi, pPath
    .if eax == 0
      mov xax, xdi
      ret
    .endif
    add xdi, DBG_PATH_CHARS
    inc ebx
  .endw
  xor eax, eax
  ret
DbgExpandFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgGroupOpen
; Purpose:    Symbol group of the local or global variables with the expanded members. As long as
;             the program is stopped, the order of the symbols is always the same.
; Arguments:  Arg1: DBGL_LOCALS or DBGL_GLOBALS.
; Return:     xax -> IDebugSymbolGroup2 (to be released) or NULL.

DbgGroupOpen proc uses xbx xdi dList:DWORD
  local pGroup:POINTER, pGroup2:POINTER, dIndex:DWORD, dCount:DWORD, cPath[DBG_PATH_CHARS]:CHRA

  m2z pGroup
  m2z pGroup2
  .if dList == DBGL_LOCALS
    ICall pDbgSymbols::IDebugSymbols.GetScopeSymbolGroup, DEBUG_SCOPE_GROUP_ALL, NULL, addr pGroup
  .else
    ICall pDbgSymbols::IDebugSymbols.CreateSymbolGroup, addr pGroup
  .endif
  .if eax != S_OK || pGroup == NULL
    xor eax, eax
    ret
  .endif
  ICall pGroup::IDebugSymbolGroup.QueryInterface, addr IID_IDebugSymGroup2_ADE, addr pGroup2
  ICall pGroup::IDebugSymbolGroup.Release
  .if pGroup2 == NULL
    xor eax, eax
    ret
  .endif

  .if dList == DBGL_GLOBALS
    xor ebx, ebx
    mov xdi, pDbgGlobals
    .while ebx < dDbgGlobalCount
      mov dIndex, DEBUG_ANY_ID                          ;Append
      ICall pGroup2::IDebugSymbolGroup2.AddSymbol, xdi, addr dIndex
      add xdi, DBG_PATH_CHARS
      inc ebx
    .endw
  .endif

  ;Members are inserted behind their parent, so they are visited too
  .if dDbgExpandCount != 0
    xor ebx, ebx
    .while ebx < DBG_ROW_MAX
      mov dCount, 0
      ICall pGroup2::IDebugSymbolGroup2.GetNumberSymbols, addr dCount
      .break .if ebx >= dCount
      invoke DbgGroupPath, pGroup2, dList, ebx, addr cPath
      invoke DbgExpandFind, addr cPath
      .if xax != NULL
        ICall pGroup2::IDebugSymbolGroup2.ExpandSymbol, ebx, TRUE
      .endif
      inc ebx
    .endw
  .endif
  mov xax, pGroup2
  ret
DbgGroupOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgExpandToggle
; Purpose:    Expand or collapse a variable (dDbgSetList, dDbgSetIndex).
; Arguments:  None.
; Return:     Nothing.

DbgExpandToggle proc uses xbx xdi
  local pGroup:POINTER, cPath[DBG_PATH_CHARS]:CHRA

  .if dDbgSetList == DBGL_REGISTERS
    ret
  .endif
  invoke DbgGroupOpen, dDbgSetList
  .if xax == NULL
    ret
  .endif
  mov pGroup, xax
  invoke DbgGroupPath, pGroup, dDbgSetList, dDbgSetIndex, addr cPath
  ICall pGroup::IDebugSymbolGroup2.Release
  invoke DbgExpandFind, addr cPath
  .if xax != NULL
    ;Remove: the last entry takes its place
    mov xdi, xax
    dec dDbgExpandCount
    mov eax, dDbgExpandCount
    imul eax, eax, DBG_PATH_CHARS
    lea xcx, cDbgExpand
    add xax, xcx
    .if xax != xdi
      invoke lstrcpyA, xdi, xax
    .endif
  .elseif dDbgExpandCount < DBG_EXPAND_MAX
    mov eax, dDbgExpandCount
    imul eax, eax, DBG_PATH_CHARS
    lea xcx, cDbgExpand
    add xax, xcx
    mov xcx, xax
    invoke lstrcpyA, xcx, addr cPath
    inc dDbgExpandCount
  .endif
  ret
DbgExpandToggle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRegDetect
; Purpose:    Find the registers that exist: CPU, operating system and bitness of the program. Sets
;             dDbgRegAvail and dDbgRegApx.
; Arguments:  None.
; Return:     Nothing.

DbgRegDetect proc uses xbx xdi xsi
  local dProcessor:DWORD, dXcr0:DWORD, dMaxLeaf:DWORD, dIndex:DWORD, dSets:DWORD

  mov dProcessor, 8664h
  ICall pDbgControl::IDebugControl.GetEffectiveProcessorType, addr dProcessor
  mov dSets, DBGS_SET_MASK and (not DBGS_SET_AVX)
  mov dDbgRegApx, FALSE
  .if dProcessor != 14Ch                                ;64 bit program
    xor eax, eax
    cpuid
    mov dMaxLeaf, eax
    mov eax, 1
    xor ecx, ecx
    cpuid
    and ecx, 18000000h                                  ;OSXSAVE, AVX
    .if ecx == 18000000h
      xor ecx, ecx
      xgetbv
      mov dXcr0, eax
      and eax, 6                                        ;Windows saves xmm and ymm
      .if eax == 6
        or dSets, DBGS_SET_AVX
      .endif
      .if dMaxLeaf >= 7 && (dXcr0 & 80000h)             ;Windows saves r16..r31
        mov eax, 7
        xor ecx, ecx
        cpuid
        .if eax >= 1                                    ;Highest subleaf
          mov eax, 7
          mov ecx, 1
          cpuid
          .if edx & 200000h                             ;APX_F
            ICall pDbgRegs::IDebugRegisters.GetIndexByName, $OfsCStrA("r16"), addr dIndex
            .if eax == S_OK                             ;Known by the engine
              mov dDbgRegApx, TRUE
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif
  m2m dDbgRegAvail, dSets, eax
  ret
DbgRegDetect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRegName
; Purpose:    Name of a register of the list. The list consists of the register sets selected in
;             dDbgRegSets.
; Arguments:  Arg1: Index.
;             Arg2: -> Buffer (32 characters).
; Return:     eax = TRUE if the index is valid.

DbgRegName proc uses xbx xdi xsi dIndex:DWORD, pName:POINTER
  local dProcessor:DWORD, dSets:DWORD

  mov dProcessor, 8664h
  ICall pDbgControl::IDebugControl.GetEffectiveProcessorType, addr dProcessor
  mov eax, dDbgRegSets
  and eax, dDbgRegAvail
  .if eax == 0
    mov eax, DBGS_SET_GENERAL
  .endif
  mov dSets, eax
  lea xsi, pDbgRegSets64
  .if dProcessor == 14Ch                                ;32 bit program
    lea xsi, pDbgRegSets32
  .endif
  xor ebx, ebx                                          ;Current index
  .while dSets != 0
    shr dSets, 1
    .if CARRY?
      mov xdi, [xsi]
      lea xax, szDbgRegs64
      .if xdi == xax && dDbgRegApx != FALSE
        lea xdi, szDbgRegsApx
      .endif
      .while TRUE
        invoke DbgWordNext, xdi, pName
        .break .if xax == NULL
        mov xdi, xax
        .if ebx == dIndex
          mov eax, TRUE
          ret
        .endif
        inc ebx
      .endw
    .endif
    add xsi, sizeof(POINTER)
  .endw
  xor eax, eax
  ret
DbgRegName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRegKind
; Purpose:    Kind of a register by its name.
; Arguments:  Arg1: -> Name.
; Return:     eax = Size in bytes of a vector register (8, 16, 32), 10 for st0..st7, otherwise 0.

DbgRegKind proc pName:POINTER
  mov xcx, pName
  movzx edx, WORD ptr [xcx]
  xor eax, eax
  .if edx == "ts"                                       ;Little endian: "st"
    mov eax, 10
  .elseif edx == "mm"
    mov eax, 8
  .elseif edx == "mx"                                   ;"xm"
    mov eax, 16
  .elseif edx == "my"                                   ;"ym"
    mov eax, 32
  .endif
  ret
DbgRegKind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgHexText
; Purpose:    Hexadecimal text of a little endian value, highest byte first.
; Arguments:  Arg1: -> Destination.
;             Arg2: -> Source.
;             Arg3: Bytes.
; Return:     Nothing.

DbgHexText proc uses xbx xdi xsi pDest:POINTER, pSource:POINTER, dBytes:DWORD
  mov xdi, pDest
  mov xsi, pSource
  mov ebx, dBytes
  mov WORD ptr [xdi], "x0"
  add xdi, 2
  .while ebx != 0
    dec ebx
    movzx eax, BYTE ptr [xsi + xbx]
    invoke wsprintfA, xdi, $OfsCStrA("%02X"), eax
    add xdi, 2
  .endw
  ret
DbgHexText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgFloatText
; Purpose:    Append the number in st(0) to a text and remove it from the FPU stack.
; Arguments:  Arg1: -> Destination.
;             Arg2: Decimals.
; Return:     Nothing.

DbgFloatText proc uses xbx xdi pDest:POINTER, dDecimals:DWORD
  local dFormat:DWORD, wPrevCW:WORD, wFullCW:WORD

  fnstcw wPrevCW
  mov wFullCW, 037Fh                                    ;64 bit precision, no exceptions
  fldcw wFullCW
  invoke lstrlenA, pDest
  add xax, pDest
  mov xdi, xax
  fxam
  fnstsw ax
  movzx ebx, ah
  mov eax, ebx
  and eax, 45h                                          ;C0 = 1, C2 = 4, C3 = 40h, sign C1 = 2
  .if eax == 1
    fstp st(0)
    invoke lstrcpyA, xdi, $OfsCStrA("NaN")
  .elseif eax == 5
    fstp st(0)
    .if ebx & 2
      invoke lstrcpyA, xdi, $OfsCStrA("-Inf")
    .else
      invoke lstrcpyA, xdi, $OfsCStrA("Inf")
    .endif
  .elseif eax == 40h || eax == 41h                      ;Zero, empty
    fstp st(0)
    invoke lstrcpyA, xdi, $OfsCStrA("0")
  .else
    mov dFormat, f_SCI or f_TRIM
    fld st(0)
    fabs
    fcom r8DbgSmall
    fnstsw ax
    .if !(ah & 1)                                       ;|x| >= 0.0001
      fcom r8DbgLarge
      fnstsw ax
      .if ah & 1                                        ;|x| < 10000000
        mov dFormat, f_NOR or f_TRIM
      .endif
    .endif
    fstp st(0)
    invoke St0ToStrA, xdi, 0, dDecimals, dFormat
    fstp st(0)
    ;"-1.50000E-0010" => "-1.5E-10"
    mov xcx, xdi
    .while BYTE ptr [xcx] != 0 && BYTE ptr [xcx] != "E"
      inc xcx
    .endw
    .if BYTE ptr [xcx] != 0
      mov xdx, xcx                                      ;xdx -> Destination, xcx -> Exponent
      .while xdx > xdi && BYTE ptr [xdx - 1] == "0"
        dec xdx
      .endw
      .if xdx > xdi && BYTE ptr [xdx - 1] == "."
        dec xdx
      .endif
      mov BYTE ptr [xdx], "E"
      inc xdx
      inc xcx
      .if BYTE ptr [xcx] == "-"
        mov BYTE ptr [xdx], "-"
        inc xdx
      .endif
      .if BYTE ptr [xcx] == "-" || BYTE ptr [xcx] == "+"
        inc xcx
      .endif
      .while BYTE ptr [xcx] == "0" && BYTE ptr [xcx + 1] != 0
        inc xcx
      .endw
      .while TRUE
        mov al, [xcx]
        mov [xdx], al
        inc xcx
        inc xdx
        .break .if al == 0
      .endw
    .endif
    invoke lstrlenA, xdi                                ;"2." => "2"
    .if eax != 0 && BYTE ptr [xdi + xax - 1] == "."
      mov BYTE ptr [xdi + xax - 1], 0
    .endif
  .endif
  fnclex
  fldcw wPrevCW
  ret
DbgFloatText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgStrToSt0
; Purpose:    StrToSt0A with the full precision of the FPU.
; Arguments:  Arg1: -> Text.
; Return:     eax = f_OK or f_ERROR.

DbgStrToSt0 proc uses xbx pText:POINTER
  local wPrevCW:WORD, wFullCW:WORD

  fnstcw wPrevCW
  mov wFullCW, 037Fh
  fldcw wFullCW
  invoke StrToSt0A, pText
  mov ebx, eax
  fldcw wPrevCW
  mov eax, ebx
  ret
DbgStrToSt0 endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgVectorText
; Purpose:    Elements of a vector register in the format dDbgVecFormat, highest element first
;             (same order as the hexadecimal value).
; Arguments:  Arg1: -> Destination (160 characters).
;             Arg2: -> Source.
;             Arg3: Bytes.
; Return:     Nothing.

DbgVectorText proc uses xbx xdi xsi pDest:POINTER, pSource:POINTER, dBytes:DWORD
  local cItem[32]:CHRA

  mov xdi, pDest
  mov BYTE ptr [xdi], 0
  mov xsi, pSource
  mov ebx, dBytes
  .while ebx != 0
    .if BYTE ptr [xdi] != 0
      invoke lstrcatA, xdi, $OfsCStrA(" ")
    .endif
    .if dDbgVecFormat == DBGV_FLOAT
      sub ebx, 4
      fld REAL4 ptr [xsi + xbx]
      invoke DbgFloatText, xdi, 6
    .elseif dDbgVecFormat == DBGV_DOUBLE
      sub ebx, 8
      fld REAL8 ptr [xsi + xbx]
      invoke DbgFloatText, xdi, 12
    .elseif dDbgVecFormat == DBGV_INT32
      sub ebx, 4
      mov eax, DWORD ptr [xsi + xbx]
      invoke wsprintfA, addr cItem, $OfsCStrA("%d"), eax
      invoke lstrcatA, xdi, addr cItem
    .elseif dDbgVecFormat == DBGV_HEX
      sub ebx, 8
      invoke wsprintfA, addr cItem, $OfsCStrA("%08X%08X"), DWORD ptr [xsi + xbx + 4], DWORD ptr [xsi + xbx]
      invoke lstrcatA, xdi, addr cItem
    .else
      sub ebx, 8
      invoke wsprintfA, addr cItem, $OfsCStrA("%I64d"), QWORD ptr [xsi + xbx]
      invoke lstrcatA, xdi, addr cItem
    .endif
  .endw
  ret
DbgVectorText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgHexParse
; Purpose:    Convert "0x..." of any length to a little endian value.
; Arguments:  Arg1: -> Text.
;             Arg2: -> Destination.
;             Arg3: Bytes.
; Return:     eax = TRUE if the text is a hexadecimal number that fits.

DbgHexParse proc uses xbx xdi xsi pText:POINTER, pDest:POINTER, dBytes:DWORD
  mov xsi, pText
  .if WORD ptr [xsi] != "x0" && WORD ptr [xsi] != "X0"
    xor eax, eax
    ret
  .endif
  add xsi, 2
  invoke lstrlenA, xsi
  .if eax == 0
    ret                                                 ;eax = FALSE
  .endif
  mov ebx, eax
  invoke MemZero, pDest, dBytes
  mov xdi, pDest
  xor ecx, ecx                                          ;Digit, lowest first
  .while ebx != 0
    dec ebx
    movzx eax, BYTE ptr [xsi + xbx]
    .if eax >= "0" && eax <= "9"
      sub eax, "0"
    .else
      or eax, 20h
      .if eax < "a" || eax > "f"
        xor eax, eax
        ret
      .endif
      sub eax, "a" - 10
    .endif
    mov edx, ecx
    shr edx, 1
    .if edx >= dBytes
      xor eax, eax
      ret
    .endif
    .if ecx & 1
      shl eax, 4
    .endif
    or BYTE ptr [xdi + xdx], al
    inc ecx
  .endw
  mov eax, TRUE
  ret
DbgHexParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgVectorParse
; Purpose:    Value of a vector register: "0x..." or all elements in the format dDbgVecFormat,
;             separated by blanks, highest element first.
; Arguments:  Arg1: -> Text.
;             Arg2: -> Destination.
;             Arg3: Bytes.
; Return:     eax = TRUE if succeeded.

DbgVectorParse proc uses xbx xdi pText:POINTER, pDest:POINTER, dBytes:DWORD
  local dSize:DWORD, dUsed:DWORD, Value:DEBUG_VALUE, cItem[256]:CHRA

  invoke DbgHexParse, pText, pDest, dBytes
  .if eax != FALSE
    ret
  .endif
  mov dSize, 4
  .if dDbgVecFormat == DBGV_DOUBLE || dDbgVecFormat == DBGV_INT64 || dDbgVecFormat == DBGV_HEX
    mov dSize, 8
  .endif
  mov xdi, pText
  mov ebx, dBytes
  .while ebx != 0
    invoke DbgWordNext, xdi, addr cItem
    .if xax == NULL
      ret                                               ;Elements are missing
    .endif
    mov xdi, xax
    sub ebx, dSize
    .if dDbgVecFormat == DBGV_FLOAT || dDbgVecFormat == DBGV_DOUBLE
      invoke DbgStrToSt0, addr cItem
      .if eax != f_OK
        xor eax, eax
        ret
      .endif
      mov xcx, pDest
      .if dSize == 4
        fstp REAL4 ptr [xcx + xbx]
      .else
        fstp REAL8 ptr [xcx + xbx]
      .endif
    .else
      ICall pDbgControl::IDebugControl.Evaluate, addr cItem, DEBUG_VALUE_INT64, addr Value, addr dUsed
      .if eax != S_OK
        xor eax, eax
        ret
      .endif
      mov xcx, pDest
      mov eax, DWORD ptr Value.I64
      mov DWORD ptr [xcx + xbx], eax
      .if dSize == 8
        mov eax, DWORD ptr Value.I64[4]
        mov DWORD ptr [xcx + xbx + 4], eax
      .endif
    .endif
  .endw
  invoke DbgWordNext, xdi, addr cItem
  .if xax != NULL                                       ;Too many
    xor eax, eax
    ret
  .endif
  mov eax, TRUE
  ret
DbgVectorParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgYmmHigh
; Purpose:    Read or write bits 128..255 of a YMM register of the current thread. A register value
;             of the engine has room for 24 bytes only, so they are taken from the XSTATE part of
;             the thread context (Windows 7 SP1 or later).
; Arguments:  Arg1: Register number.
;             Arg2: -> 16 bytes.
;             Arg3: TRUE = write.
; Return:     eax = TRUE if succeeded.

DbgFnInitContext    typedef proto :POINTER, :DWORD, :POINTER, :POINTER
DbgFnLocateFeature  typedef proto :POINTER, :DWORD, :POINTER
DbgFnSetMask        typedef proto :POINTER, :QWORD
DbgFnGetMask        typedef proto :POINTER, :POINTER
PDbgFnInitContext   typedef ptr DbgFnInitContext
PDbgFnLocateFeature typedef ptr DbgFnLocateFeature
PDbgFnSetMask       typedef ptr DbgFnSetMask
PDbgFnGetMask       typedef ptr DbgFnGetMask

DbgYmmHigh proc uses xbx xdi dNumber:DWORD, pData:POINTER, dWrite:DWORD
  local pInitContext:PDbgFnInitContext, pLocateFeature:PDbgFnLocateFeature, pSetMask:PDbgFnSetMask
  local pGetMask:PDbgFnGetMask, hKernel:HANDLE, pBuffer:POINTER, pContext:POINTER, dLength:DWORD
  local qMask:QWORD, qThread:QWORD, dResult:DWORD

  mov dResult, FALSE
  mov hKernel, $invoke(GetModuleHandle, $OfsCStr("kernel32.dll"))
  mov pInitContext, $invoke(GetProcAddress, hKernel, $OfsCStrA("InitializeContext"))
  mov pLocateFeature, $invoke(GetProcAddress, hKernel, $OfsCStrA("LocateXStateFeature"))
  mov pSetMask, $invoke(GetProcAddress, hKernel, $OfsCStrA("SetXStateFeaturesMask"))
  mov pGetMask, $invoke(GetProcAddress, hKernel, $OfsCStrA("GetXStateFeaturesMask"))
  .if pInitContext == NULL || pLocateFeature == NULL || pSetMask == NULL || pGetMask == NULL
    xor eax, eax
    ret
  .endif
  QwZero qThread
  ICall pDbgSysObj::IDebugSystemObjects.GetCurrentThreadHandle, addr qThread
  .if eax != S_OK
    xor eax, eax
    ret
  .endif
  mov dLength, 0
  invoke pInitContext, NULL, CONTEXT_XSTATE, NULL, addr dLength
  .if dLength == 0
    xor eax, eax
    ret
  .endif
  mov pBuffer, $MemAlloc(dLength)
  .if xax == NULL
    ret
  .endif
  invoke pInitContext, pBuffer, CONTEXT_XSTATE, addr pContext, addr dLength
  .if eax != FALSE
    invoke pSetMask, pContext, DBG_XSTATE_AVX
    invoke GetThreadContext, XWORD ptr qThread, pContext
    .if eax != FALSE
      QwZero qMask
      invoke pGetMask, pContext, addr qMask
      invoke pLocateFeature, pContext, 2, NULL          ;XSTATE_AVX
      .if xax != NULL
        mov xbx, xax                                    ;xbx -> 16 upper halves
        .if !(DWORD ptr qMask & DBG_XSTATE_AVX)         ;Initial state
          invoke MemZero, xbx, 256
        .endif
        mov eax, dNumber
        shl eax, 4
        lea xdi, [xbx + xax]
        .if dWrite == FALSE
          invoke MemClone, pData, xdi, 16
          mov dResult, TRUE
        .else
          invoke MemClone, xdi, pData, 16
          invoke pSetMask, pContext, DBG_XSTATE_AVX
          invoke SetThreadContext, XWORD ptr qThread, pContext
          mov dResult, eax
        .endif
      .endif
    .endif
  .endif
  MemFree pBuffer
  mov eax, dResult
  ret
DbgYmmHigh endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRegExtended
; Purpose:    Read or write an extended register (st0..st7, mm0..mm7, xmm0.., ymm0..).
; Arguments:  Arg1: -> Name.
;             Arg2: Size (DbgRegKind).
;             Arg3: -> Data (32 bytes).
;             Arg4: TRUE = write.
; Return:     eax = TRUE if succeeded.

DbgRegExtended proc uses xbx pName:POINTER, dSize:DWORD, pData:POINTER, dWrite:DWORD
  local Value:DEBUG_VALUE, dIndex:DWORD, dNumber:DWORD, cName[32]:CHRA

  invoke lstrcpynA, addr cName, pName, 32
  mov ebx, dSize
  .if ebx == 32
    mov cName[0], "x"                                   ;Lower half = xmm
    movzx eax, cName[3]
    sub eax, "0"
    .if cName[4] != 0
      imul eax, eax, 10
      movzx ecx, cName[4]
      lea eax, [eax + ecx - "0"]
    .endif
    mov dNumber, eax
    mov xax, pData
    add xax, 16
    invoke DbgYmmHigh, dNumber, xax, dWrite
    .if eax == FALSE
      ret
    .endif
    mov ebx, 16
  .endif
  ICall pDbgRegs::IDebugRegisters.GetIndexByName, addr cName, addr dIndex
  .if eax != S_OK
    xor eax, eax
    ret
  .endif
  invoke MemZero, addr Value, sizeof(DEBUG_VALUE)
  .if dWrite == FALSE
    ICall pDbgRegs::IDebugRegisters.GetValue, dIndex, addr Value
    .if eax != S_OK
      xor eax, eax
      ret
    .endif
    invoke MemClone, pData, addr Value, ebx
  .else
    invoke MemClone, addr Value, pData, ebx
    mov eax, DEBUG_VALUE_VECTOR128
    .if ebx == 8
      mov eax, DEBUG_VALUE_VECTOR64
    .elseif ebx == 10
      mov eax, DEBUG_VALUE_FLOAT80
    .endif
    mov Value.dType, eax
    ICall pDbgRegs::IDebugRegisters.SetValue, dIndex, addr Value
    .if eax != S_OK
      xor eax, eax
      ret
    .endif
  .endif
  mov eax, TRUE
  ret
DbgRegExtended endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgInstrText
; Purpose:    Instruction at an address without its address and code bytes.
; Arguments:  Arg1: Address.
;             Arg2: -> Destination (100 characters).
; Return:     Nothing.

DbgInstrText proc uses xbx xdi qOffset:QWORD, pDest:POINTER
  local cText[512]:CHRA, dUsed:DWORD, qEnd:QWORD

  mov cText[0], 0
  ICall pDbgControl::IDebugControl.Disassemble, qOffset, 0, addr cText, 500, addr dUsed, addr qEnd
  lea xbx, cText
  mov edi, 2
  .while edi != 0
    .while BYTE ptr [xbx] == " "
      inc xbx
    .endw
    .while BYTE ptr [xbx] > " "
      inc xbx
    .endw
    dec edi
  .endw
  .while BYTE ptr [xbx] == " "
    inc xbx
  .endw
  mov xcx, pDest
  xor edx, edx
  .while edx < 99
    mov al, [xbx]
    .break .if al == 0 || al == 13 || al == 10
    .if al == " " && BYTE ptr [xbx + 1] == " "          ;One blank is enough
      inc xbx
      .continue
    .endif
    mov [xcx + xdx], al
    inc xbx
    inc edx
  .endw
  mov BYTE ptr [xcx + xdx], 0
  ret
DbgInstrText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRowsStack
; Purpose:    Fill the rows of the call stack.
; Arguments:  Arg1: -> DBG_ROWS.
; Return:     Nothing.

DbgRowsStack proc uses xbx xdi xsi pRows:POINTER
  local cName[DBG_PATH_CHARS]:CHRA, cFile[MAX_PATH]:CHRA, dLine:DWORD, dUsed:DWORD, qDisp:QWORD
  local qOffset:QWORD

  mov dDbgFrameCount, 0
  ICall pDbgControl::IDebugControl.GetStackTrace, qDbgNull, qDbgNull, qDbgNull, addr DbgFrames, DBG_FRAME_MAX, addr dDbgFrameCount
  mov xdi, pRows
  lea xbx, [xdi].DBG_ROWS.Rows
  lea xsi, DbgFrames
  .while TRUE
    mov eax, [xdi].DBG_ROWS.dCount
    .break .if eax >= dDbgFrameCount || eax >= DBG_FRAME_MAX
    QwCopy qOffset, [xsi].DEBUG_STACK_FRAME.InstructionOffset
    .if [xdi].DBG_ROWS.dCount != 0
      QwSub qOffset, 1                                  ;Return address => the call itself
    .endif
    mov cName[0], 0
    ICall pDbgSymbols::IDebugSymbols.GetNameByOffset, qOffset, addr cName, DBG_PATH_CHARS, addr dUsed, addr qDisp
    lea xcx, cName                                      ;Without "Module!"
    mov xdx, xcx
    .while BYTE ptr [xcx] != 0
      .if BYTE ptr [xcx] == "!"
        lea xdx, [xcx + 1]
        .break
      .endif
      inc xcx
    .endw
    .if cName[0] != 0
      invoke lstrcpynA, addr [xbx].DBG_ROW.cName, xdx, 96
    .else
      invoke wsprintfA, addr [xbx].DBG_ROW.cName, $OfsCStrA("0x%08X%08X"), DWORD ptr qOffset[4], DWORD ptr qOffset
    .endif
    mov cFile[0], 0
    mov dLine, 0
    ICall pDbgSymbols::IDebugSymbols.GetLineByOffset, qOffset, addr dLine, addr cFile, MAX_PATH, addr dUsed, addr qDisp
    .if eax == S_OK && dLine != 0
      invoke wsprintfA, addr [xbx].DBG_ROW.cValue, $OfsCStrA("%d"), dLine
      invoke lstrlenA, addr cFile
      .if eax < 160
        invoke lstrcpyA, addr [xbx].DBG_ROW.cType, addr cFile
      .endif
    .endif
    add xsi, sizeof(DEBUG_STACK_FRAME)
    add xbx, sizeof(DBG_ROW)
    inc [xdi].DBG_ROWS.dCount
  .endw
  ret
DbgRowsStack endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRowsMemory
; Purpose:    Fill the rows of the memory pane (qDbgMemory).
; Arguments:  Arg1: -> DBG_ROWS.
; Return:     Nothing.

DbgRowsMemory proc uses xbx xdi xsi pRows:POINTER
  local qAddr:QWORD, bData[16]:BYTE, dRead:DWORD, pText:POINTER

  .if DWORD ptr qDbgMemory == 0 && DWORD ptr qDbgMemory[4] == 0
    ret
  .endif
  QwCopy qAddr, qDbgMemory
  mov xdi, pRows
  lea xbx, [xdi].DBG_ROWS.Rows
  .while [xdi].DBG_ROWS.dCount < DBG_MEM_LINES
    .if DWORD ptr qAddr[4] == 0
      invoke wsprintfA, addr [xbx].DBG_ROW.cName, $OfsCStrA("%08X"), DWORD ptr qAddr
    .else
      invoke wsprintfA, addr [xbx].DBG_ROW.cName, $OfsCStrA("%X%08X"), DWORD ptr qAddr[4], DWORD ptr qAddr
    .endif
    mov dRead, 0
    ICall pDbgData::IDebugDataSpaces.ReadVirtual, qAddr, addr bData, 8, addr dRead
    .if eax != S_OK
      mov dRead, 0
    .endif
    lea xax, [xbx].DBG_ROW.cValue
    mov pText, xax
    xor esi, esi
    .while esi < 8
      .if esi < dRead
        movzx eax, bData[xsi]
        .if eax >= 32 && eax < 127
          mov [xbx].DBG_ROW.cType[xsi], al
        .else
          mov [xbx].DBG_ROW.cType[xsi], "."
        .endif
        invoke wsprintfA, pText, $OfsCStrA("%02X "), eax
      .else
        mov [xbx].DBG_ROW.cType[xsi], " "
        invoke lstrcpyA, pText, $OfsCStrA("?? ")
      .endif
      add pText, 3
      inc esi
    .endw
    QwAdd qAddr, 8
    add xbx, sizeof(DBG_ROW)
    inc [xdi].DBG_ROWS.dCount
  .endw
  ret
DbgRowsMemory endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRowsRegisters
; Purpose:    Fill the rows of the register list.
; Arguments:  Arg1: -> DBG_ROWS.
; Return:     Nothing.

DbgFlagText macro Bits:req, Text:req
  .if DWORD ptr Value.I64 & Bits
    invoke lstrcatA, addr [xbx].DBG_ROW.cType, $OfsCStrA(Text)
  .endif
endm

DbgRowsRegisters proc uses xbx xdi pRows:POINTER
  local Value:DEBUG_VALUE, dHigh:DWORD, dLow:DWORD, dIndex:DWORD, dUsed:DWORD, qDisp:QWORD, cName[DBG_PATH_CHARS]:CHRA
  local bData[32]:BYTE, dSize:DWORD

  invoke DbgRegDetect
  mov xdi, pRows
  lea xbx, [xdi].DBG_ROWS.Rows
  .while TRUE
    invoke DbgRegName, [xdi].DBG_ROWS.dCount, addr [xbx].DBG_ROW.cName
    .break .if eax == FALSE || [xdi].DBG_ROWS.dCount >= DBG_ROW_MAX
    mov dSize, $32($invoke(DbgRegKind, addr [xbx].DBG_ROW.cName))
    .if eax != 0
      invoke DbgRegExtended, addr [xbx].DBG_ROW.cName, dSize, addr bData, FALSE
      .if eax == FALSE
        invoke lstrcpyA, addr [xbx].DBG_ROW.cValue, $OfsCStrA("-")
      .elseif dSize == 10                               ;FPU: number, hexadecimal value
        fld TBYTE ptr bData
        invoke DbgFloatText, addr [xbx].DBG_ROW.cValue, 14
        invoke DbgHexText, addr [xbx].DBG_ROW.cType, addr bData, dSize
      .else
        invoke DbgHexText, addr [xbx].DBG_ROW.cValue, addr bData, dSize
        invoke DbgVectorText, addr [xbx].DBG_ROW.cType, addr bData, dSize
      .endif
      add xbx, sizeof(DBG_ROW)
      inc [xdi].DBG_ROWS.dCount
      .continue
    .endif
    QwZero Value.I64
    ICall pDbgRegs::IDebugRegisters.GetIndexByName, addr [xbx].DBG_ROW.cName, addr dIndex
    .if eax == S_OK
      ICall pDbgRegs::IDebugRegisters.GetValue, dIndex, addr Value
    .endif
    .if [xbx].DBG_ROW.cName[0] == "r" || [xbx].DBG_ROW.cName[0] == "d" && [xbx].DBG_ROW.cName[1] == "r"
      m2m dHigh, DWORD ptr Value.I64[4], eax
      m2m dLow, DWORD ptr Value.I64, eax
      invoke wsprintfA, addr [xbx].DBG_ROW.cValue, $OfsCStrA("0x%08X%08X"), dHigh, dLow
    .elseif [xbx].DBG_ROW.cName[2] == 0 || [xbx].DBG_ROW.cName[0] == "f"    ;cs, fpcw
      movzx eax, WORD ptr Value.I64
      mov DWORD ptr Value.I64, eax
      mov DWORD ptr Value.I64[4], 0
      invoke wsprintfA, addr [xbx].DBG_ROW.cValue, $OfsCStrA("0x%04X"), DWORD ptr Value.I64
    .else
      invoke wsprintfA, addr [xbx].DBG_ROW.cValue, $OfsCStrA("0x%08X"), DWORD ptr Value.I64
    .endif
    .if [xbx].DBG_ROW.cName[0] == "e" && [xbx].DBG_ROW.cName[1] == "f"      ;efl
      DbgFlagText 001h, "CF "
      DbgFlagText 004h, "PF "
      DbgFlagText 010h, "AF "
      DbgFlagText 040h, "ZF "
      DbgFlagText 080h, "SF "
      DbgFlagText 400h, "DF "
      DbgFlagText 800h, "OF "
    .elseif [xbx].DBG_ROW.cName[1] == "i" && [xbx].DBG_ROW.cName[2] == "p"
      invoke DbgInstrText, Value.I64, addr [xbx].DBG_ROW.cType
    .else
      .if [xbx].DBG_ROW.cName[0] == "e"
        mov eax, DWORD ptr Value.I64
        cdq
        mov DWORD ptr Value.I64[4], edx
      .endif
      invoke wsprintfA, addr [xbx].DBG_ROW.cType, $OfsCStrA("%I64d"), Value.I64
    .endif
    add xbx, sizeof(DBG_ROW)
    inc [xdi].DBG_ROWS.dCount
  .endw
  ret
DbgRowsRegisters endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRowsVariables
; Purpose:    Fill the rows of the local or global variables. Row index = index in the group.
; Arguments:  Arg1: -> DBG_ROWS.
; Return:     Nothing.

DbgRowsVariables proc uses xbx xdi xsi pRows:POINTER
  local pGroup:POINTER, dCount:DWORD, dUsed:DWORD, Param:DEBUG_SYMBOL_PARAMETERS
  local cText[512]:CHRA, cPath[DBG_PATH_CHARS]:CHRA

  mov xdi, pRows
  invoke DbgGroupOpen, [xdi].DBG_ROWS.dList
  .if xax == NULL
    ret
  .endif
  mov pGroup, xax
  mov dCount, 0
  ICall pGroup::IDebugSymbolGroup2.GetNumberSymbols, addr dCount
  .if dCount > DBG_ROW_MAX
    mov dCount, DBG_ROW_MAX
  .endif
  lea xbx, [xdi].DBG_ROWS.Rows
  xor esi, esi
  .while esi < dCount
    mov cText[0], 0
    ICall pGroup::IDebugSymbolGroup2.GetSymbolName, esi, addr cText, 512, addr dUsed
    lea xcx, cText                                      ;Without "Module!"
    mov xdx, xcx
    .while BYTE ptr [xcx] != 0
      .if BYTE ptr [xcx] == "!"
        lea xdx, [xcx + 1]
        .break
      .endif
      inc xcx
    .endw
    invoke lstrcpynA, addr [xbx].DBG_ROW.cName, xdx, 96
    mov cText[0], 0
    ICall pGroup::IDebugSymbolGroup2.GetSymbolTypeName, esi, addr cText, 512, addr dUsed
    invoke lstrcpynA, addr [xbx].DBG_ROW.cType, addr cText, 96
    mov cText[0], 0
    ICall pGroup::IDebugSymbolGroup2.GetSymbolValueText, esi, addr cText, 512, addr dUsed
    invoke lstrcpynA, addr [xbx].DBG_ROW.cValue, addr cText, 200
    invoke MemZero, addr Param, sizeof(DEBUG_SYMBOL_PARAMETERS)
    ICall pGroup::IDebugSymbolGroup2.GetSymbolParameters, esi, 1, addr Param
    mov eax, Param.Flags
    and eax, 0Fh                                        ;DEBUG_SYMBOL_EXPANSION_LEVEL_MASK
    mov [xbx].DBG_ROW.dLevel, eax
    .if Param.SubElements != 0
      BitSet [xbx].DBG_ROW.dFlags, DBGR_EXPANDABLE
      invoke DbgGroupPath, pGroup, [xdi].DBG_ROWS.dList, esi, addr cPath
      invoke DbgExpandFind, addr cPath
      .if xax != NULL
        BitSet [xbx].DBG_ROW.dFlags, DBGR_EXPANDED
      .endif
    .endif
    add xbx, sizeof(DBG_ROW)
    inc esi
  .endw
  mov [xdi].DBG_ROWS.dCount, esi
  ICall pGroup::IDebugSymbolGroup2.Release
  ret
DbgRowsVariables endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRowsSend
; Purpose:    Send the content of the lists to the debugger window.
; Arguments:  None.
; Return:     Nothing.

DbgRowsSend proc uses xbx xdi
  xor ebx, ebx
  .while ebx < DBGL_COUNT
    MemAlloc sizeof(DBG_ROWS), MEM_INIT_ZERO
    .break .if xax == NULL
    mov xdi, xax
    mov [xdi].DBG_ROWS.dList, ebx
    m2m [xdi].DBG_ROWS.dNewStop, dDbgNewStop, eax
    m2m [xdi].DBG_ROWS.dFrame, dDbgFrame, eax
    .if ebx == DBGL_REGISTERS
      invoke DbgRowsRegisters, xdi
    .elseif ebx == DBGL_STACK
      invoke DbgRowsStack, xdi
    .elseif ebx == DBGL_MEMORY
      invoke DbgRowsMemory, xdi
    .else
      invoke DbgRowsVariables, xdi
    .endif
    invoke PostMessage, hDbgWnd, WM_ADE_DEBUG, DBGE_ROWS, xdi
    .if eax == FALSE
      MemFree xdi
    .endif
    inc ebx
  .endw
  mov dDbgNewStop, FALSE
  ret
DbgRowsSend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgSetValue
; Purpose:    Change a register or a variable (dDbgSetList, dDbgSetIndex, cDbgSetValue). Numbers are
;             decimal; hexadecimal as 0x1F or 1Fh. Expressions are allowed (rax+8, dStep*2).
; Arguments:  None.
; Return:     Nothing.

DbgSetValue proc uses xbx
  local Value:DEBUG_VALUE, dUsed:DWORD, dIndex:DWORD, pGroup:POINTER, dRadix:DWORD
  local dHigh:DWORD, dLow:DWORD
  local cName[32]:CHRA, cHex[64]:CHRA, cLine[DBG_LINE_MAX]:CHRA, bData[32]:BYTE, dSize:DWORD

  mov dRadix, 16
  ICall pDbgControl::IDebugControl.GetRadix, addr dRadix
  ICall pDbgControl::IDebugControl.SetRadix, 10
  invoke MemZero, addr Value, sizeof(DEBUG_VALUE)
  ICall pDbgControl::IDebugControl.Evaluate, addr cDbgSetValue, DEBUG_VALUE_INT64, addr Value, addr dUsed
  mov ebx, eax

  ;FPU, MMX, SSE, AVX (the radix 10 is used for integer elements)
  mov dSize, 0
  .if dDbgSetList == DBGL_REGISTERS
    invoke DbgRegName, dDbgSetIndex, addr cName
    .if eax != FALSE
      mov dSize, $32($invoke(DbgRegKind, addr cName))
      .if eax != 0
        .if eax == 10
          invoke DbgHexParse, addr cDbgSetValue, addr bData, dSize
          .if eax == FALSE
            invoke DbgStrToSt0, addr cDbgSetValue
            .if eax == f_OK
              fstp TBYTE ptr bData
              mov eax, TRUE
            .else
              xor eax, eax
            .endif
          .endif
        .elseif dDbgSetCell != -1                       ;One element, the others stay exactly as they are
          invoke DbgRegExtended, addr cName, dSize, addr bData, FALSE
          .if eax != FALSE
            mov ecx, 4
            .if dDbgVecFormat == DBGV_DOUBLE || dDbgVecFormat == DBGV_INT64 || dDbgVecFormat == DBGV_HEX
              mov ecx, 8
            .endif
            mov dIndex, ecx
            mov eax, dDbgSetCell
            inc eax
            imul eax, ecx
            mov edx, dSize
            sub edx, eax
            .if SDWORD ptr edx >= 0
              lea xax, bData
              add xax, xdx
              invoke DbgVectorParse, addr cDbgSetValue, xax, dIndex
            .else
              xor eax, eax
            .endif
          .endif
        .else
          invoke DbgVectorParse, addr cDbgSetValue, addr bData, dSize
        .endif
        mov ebx, E_INVALIDARG
        .if eax != FALSE
          invoke DbgRegExtended, addr cName, dSize, addr bData, TRUE
          .if eax != FALSE
            xor ebx, ebx
          .endif
        .endif
      .endif
    .endif
  .endif
  ICall pDbgControl::IDebugControl.SetRadix, dRadix

  .if dSize != 0
    ;Done
  .elseif dDbgSetList == DBGL_MEMORY                    ;Address of the memory pane
    .if ebx == S_OK
      QwCopy qDbgMemory, Value.I64
    .else
      QwZero qDbgMemory
    .endif
  .elseif dDbgSetList == DBGL_REGISTERS
    .if ebx == S_OK
      mov ebx, E_FAIL
      invoke DbgRegName, dDbgSetIndex, addr cName
      .if eax != FALSE
        ICall pDbgRegs::IDebugRegisters.GetIndexByName, addr cName, addr dIndex
        mov ebx, eax
        .if ebx == S_OK
          ICall pDbgRegs::IDebugRegisters.SetValue, dIndex, addr Value
          mov ebx, eax
        .endif
      .endif
    .endif
  .else
    ;Floating point values and names are passed as they are
    invoke lstrcpynA, addr cHex, addr cDbgSetValue, 64
    lea xcx, cDbgSetValue
    .while BYTE ptr [xcx] != 0 && BYTE ptr [xcx] != "."
      inc xcx
    .endw
    .if ebx == S_OK && BYTE ptr [xcx] == 0
      m2m dHigh, DWORD ptr Value.I64[4], eax
      m2m dLow, DWORD ptr Value.I64, eax
      invoke wsprintfA, addr cHex, $OfsCStrA("0x%X%08X"), dHigh, dLow
    .endif
    mov ebx, E_FAIL
    invoke DbgGroupOpen, dDbgSetList
    .if xax != NULL
      mov pGroup, xax
      ICall pGroup::IDebugSymbolGroup2.WriteSymbol, dDbgSetIndex, addr cHex
      mov ebx, eax
      ICall pGroup::IDebugSymbolGroup2.Release
    .endif
  .endif
  .if ebx != S_OK
    DbgAddF $OfsCStrA("!! The value can not be set: %s   (%08Xh)", 13, 10), addr cDbgSetValue, ebx
  .endif
  ret
DbgSetValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgCreateProcess
; Purpose:    Start the program (cDbgExe, cDbgArgs) in its folder, stopped before its first
;             instruction, and load its symbols.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

DbgCreateProcess proc uses xbx xdi
  local cDir[MAX_PATH]:CHRA, cPrevDir[MAX_PATH]:CHRA
  local cCmd[2*MAX_PATH + DBG_ARGS_MAX]:CHRA
  local dAttached:DWORD, dFlags:DWORD, hStdIn:HANDLE, hStdOut:HANDLE, hStdErr:HANDLE

  invoke lstrcpyA, addr cDir, addr cDbgExe
  lea xax, cDir
  mov xbx, xax                                          ;xbx -> Last backslash
  .while BYTE ptr [xax] != 0
    .if BYTE ptr [xax] == "\"
      mov xbx, xax
    .endif
    inc xax
  .endw
  mov BYTE ptr [xbx], 0

  ICall pDbgClient::IDebugClient.SetOutputCallbacks, addr DbgOut
  ICall pDbgControl::IDebugControl.AddEngineOptions, DEBUG_ENGOPT_INITIAL_BREAK or DEBUG_ENGOPT_FINAL_BREAK
  ICall pDbgSymbols::IDebugSymbols.AddSymbolOptions, 10h      ;SYMOPT_LOAD_LINES
  ICall pDbgSymbols::IDebugSymbols.SetSymbolPath, addr cDir

  ;The program inherits the current folder of ADE
  mov cPrevDir[0], 0
  invoke GetCurrentDirectoryA, MAX_PATH, addr cPrevDir
  invoke SetCurrentDirectoryA, addr cDir
  invoke wsprintfA, addr cCmd, $OfsCStrA('"%s"'), addr cDbgExe
  .if cDbgArgs[0] != 0
    invoke lstrcatA, addr cCmd, $OfsCStrA(" ")
    invoke lstrcatA, addr cCmd, addr cDbgArgs           ;May exceed the limit of wsprintfA
  .endif
  ;Console of another process (Windows Terminal): the program inherits it from ADE, which has none
  ;  of its own and is attached to it only until the program has started
  mov dAttached, FALSE
  mov dFlags, DEBUG_ONLY_THIS_PROCESS or CREATE_NEW_CONSOLE
  .if dDbgConPID != 0
    mov hStdIn, $invoke(GetStdHandle, STD_INPUT_HANDLE)
    mov hStdOut, $invoke(GetStdHandle, STD_OUTPUT_HANDLE)
    mov hStdErr, $invoke(GetStdHandle, STD_ERROR_HANDLE)
    invoke AttachConsole, dDbgConPID
    .if eax != FALSE
      mov dAttached, TRUE
      mov dFlags, DEBUG_ONLY_THIS_PROCESS
    .endif
  .endif
  ICall pDbgClient::IDebugClient.CreateProcess, qDbgNull, addr cCmd, dFlags
  mov edi, eax
  .if cPrevDir[0] != 0
    invoke SetCurrentDirectoryA, addr cPrevDir
  .endif
  .if edi == S_OK
    ICall pDbgControl::IDebugControl.WaitForEvent, 0, 30000
    mov edi, eax
  .endif
  .if dAttached != FALSE
    invoke FreeConsole
    invoke SetStdHandle, STD_INPUT_HANDLE, hStdIn
    invoke SetStdHandle, STD_OUTPUT_HANDLE, hStdOut
    invoke SetStdHandle, STD_ERROR_HANDLE, hStdErr
  .endif
  .if edi == S_OK
    lea xdi, cDbgExe                                  ;File name
    mov xcx, xdi
    .while BYTE ptr [xcx] != 0
      .if BYTE ptr [xcx] == "\"
        lea xdi, [xcx + 1]
      .endif
      inc xcx
    .endw
    invoke wsprintfA, addr cCmd, $OfsCStrA("/f %s"), xdi
    ICall pDbgSymbols::IDebugSymbols.Reload, addr cCmd
    invoke DbgGlobalsFind
    ICall pDbgControl::IDebugControl.SetCodeLevel, DEBUG_LEVEL_SOURCE
    mov eax, TRUE
    ret
  .endif
  xor eax, eax
  ret
DbgCreateProcess endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgReportStop
; Purpose:    The program has stopped: send its state (location, registers, variables, call stack).
; Arguments:  Arg1: -> Description of the event (ANSI) or empty string.
; Return:     Nothing.

DbgReportStop proc uses xbx xdi pEvent:POINTER
  local qIP:QWORD, qDisp:QWORD, qEnd:QWORD, dUsed:DWORD, cLine[DBG_LINE_MAX]:CHRA
  local cText[512]:CHRA, cName[256]:CHRA

  QwZero qIP
  ICall pDbgRegs::IDebugRegisters.GetInstructionOffset, addr qIP
  MemAlloc sizeof(DBG_STOP), MEM_INIT_ZERO
  .if xax == NULL
    ret
  .endif
  mov xbx, xax
  ICall pDbgSymbols::IDebugSymbols.GetLineByOffset, qIP, addr [xbx].DBG_STOP.dLine, \
                                   addr [xbx].DBG_STOP.cFile, MAX_PATH, addr dUsed, addr qDisp
  .if eax != S_OK
    mov [xbx].DBG_STOP.dLine, 0
  .endif
  mov cName[0], 0
  ICall pDbgSymbols::IDebugSymbols.GetNameByOffset, qIP, addr cName, 256, addr dUsed, addr qDisp

  .if [xbx].DBG_STOP.dLine != 0
    DbgAddF $OfsCStrA(13, 10, "> %s   %s(%d)", 13, 10), addr cName, addr [xbx].DBG_STOP.cFile, \
            [xbx].DBG_STOP.dLine
  .else
    DbgAddF $OfsCStrA(13, 10, "> %s   (no source)", 13, 10), addr cName
  .endif
  mov xax, pEvent
  .if BYTE ptr [xax] != 0
    invoke DbgAdd, xax
    invoke DbgAdd, $OfsCStrA(13, 10)
  .endif
  mov cText[0], 0
  ICall pDbgControl::IDebugControl.Disassemble, qIP, 0, addr cText, 500, addr dUsed, addr qEnd
  invoke DbgAdd, addr cText
  .if dDbgWinShown == FALSE                             ;Otherwise shown there
    invoke DbgAdd, $OfsCStrA(13, 10, "Registers", 13, 10)
    invoke DbgExecute, $OfsCStrA("r")
    invoke DbgAdd, $OfsCStrA(13, 10, "Arguments and local variables", 13, 10)
    invoke DbgExecute, $OfsCStrA("dv /t")
  .endif
  .if dDbgWinShown == FALSE
    invoke DbgAdd, $OfsCStrA(13, 10, "Call stack", 13, 10)
    invoke DbgExecute, $OfsCStrA("kn 10")
  .endif
  invoke DbgReportSend

  mov dDbgFrame, 0
  mov dDbgNewStop, TRUE
  invoke DbgRowsSend
  invoke PostMessage, hDbgWnd, WM_ADE_DEBUG, DBGE_STOPPED, xbx
  .if eax == FALSE
    MemFree xbx
  .endif
  ret
DbgReportStop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWaitCommand
; Purpose:    The program is stopped: wait for a command of ADE. Engine commands are executed here.
; Arguments:  None.
; Return:     eax = DBGC_xxx that lets the program run or DBGC_STOP.

DbgWaitCommand proc uses xbx
  local cLine[DBG_LINE_MAX + 16]:CHRA, dStatus:DWORD

  .while TRUE
    invoke WaitForSingleObject, hDbgCmdEvent, INFINITE
    invoke EnterCriticalSection, addr DbgLock
    mov ebx, dDbgCmd
    .if ebx != DBGC_STOP
      mov dDbgCmd, DBGC_NONE
    .endif
    invoke LeaveCriticalSection, addr DbgLock
    .if ebx == DBGC_EXECUTE
      invoke lstrcpyA, addr cLine, $OfsCStrA(13, 10, "!! ")
      invoke lstrcatA, addr cLine, addr cDbgCommand
      invoke lstrcatA, addr cLine, $OfsCStrA(13, 10)
      invoke DbgAdd, addr cLine
      invoke DbgExecute, addr cDbgCommand
      invoke DbgReportSend
      ;A command like "g" or "p" has changed the state: continue with it
      mov dStatus, DEBUG_STATUS_BREAK
      ICall pDbgControl::IDebugControl.GetExecutionStatus, addr dStatus
      .if dStatus != DEBUG_STATUS_BREAK
        mov dDbgState, DBGS_RUNNING
        mov eax, DBGC_NONE
        ret
      .endif
      invoke DbgRowsSend                                ;The command may have changed values
    .elseif ebx == DBGC_SETVALUE
      invoke DbgSetValue
      invoke DbgReportSend
      invoke DbgRowsSend
    .elseif ebx == DBGC_EXPAND
      invoke DbgExpandToggle
      invoke DbgRowsSend
    .elseif ebx == DBGC_REFRESH
      invoke DbgRowsSend
    .elseif ebx == DBGC_FRAME
      mov eax, dDbgSetIndex
      .if eax < dDbgFrameCount
        mov dDbgFrame, eax
        imul eax, eax, sizeof(DEBUG_STACK_FRAME)
        lea xbx, DbgFrames
        add xbx, xax
        ICall pDbgSymbols::IDebugSymbols.SetScope, [xbx].DEBUG_STACK_FRAME.InstructionOffset, xbx, NULL, 0
        invoke DbgRowsSend
      .endif
    .elseif ebx != DBGC_NONE
      mov eax, ebx
      ret
    .endif
  .endw
DbgWaitCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRun
; Purpose:    Let the program run until its end or until DBGC_STOP.
; Arguments:  None.
; Return:     Nothing.

DbgRun proc uses xbx xdi
  local dType:DWORD, dPID:DWORD, dTID:DWORD, dUsed:DWORD, dExtra:DWORD, Extra[256]:BYTE
  local cEvent[512]:CHRA, cLine[DBG_LINE_MAX]:CHRA, qOffset:QWORD

  mov dDbgBpDirty, TRUE
  mov ebx, DBGC_GO                                      ;The program is stopped at its start
  .while TRUE
    ;Resume
    invoke DbgBpSync
    .if ebx == DBGC_TOLINE
      invoke DbgLineOffset, addr DbgToLine, addr qOffset
      .if eax == S_OK
        invoke DbgBpAdd, qOffset, DEBUG_BREAKPOINT_ONE_SHOT
      .endif
      mov ebx, DBGC_GO
    .endif
    .if ebx == DBGC_STEPOVER
      ICall pDbgControl::IDebugControl.SetExecutionStatus, DEBUG_STATUS_STEP_OVER
    .elseif ebx == DBGC_STEPINTO
      ICall pDbgControl::IDebugControl.SetExecutionStatus, DEBUG_STATUS_STEP_INTO
    .elseif ebx == DBGC_STEPOUT
      invoke DbgExecute, $OfsCStrA("gu")
    .elseif ebx == DBGC_GO
      ICall pDbgControl::IDebugControl.SetExecutionStatus, DEBUG_STATUS_GO
    .endif

@@Wait:
    ICall pDbgControl::IDebugControl.WaitForEvent, 0, INFINITE
    mov edi, eax
    .break .if dDbgCmd == DBGC_STOP
    .if edi != S_OK
      DbgAddF $OfsCStrA("!! The debugger engine reports an error: %08Xh", 13, 10), edi
      .break
    .endif
    mov dType, 0
    mov cEvent[0], 0
    m2z DWORD ptr Extra
    ICall pDbgControl::IDebugControl.GetLastEventInformation, addr dType, addr dPID, addr dTID, \
                                     addr Extra, sizeof Extra, addr dExtra, addr cEvent, 500, addr dUsed
    .if dType == DEBUG_EVENT_EXIT_PROCESS
      DbgAddF $OfsCStrA(13, 10, "= The program has ended. Exit code: %d", 13, 10), DWORD ptr Extra
      .break
    .endif

    ;Interrupted only to set the breakpoints again. If the program stopped for another reason at
    ;  the same time (breakpoint), that one is reported.
    mov ecx, dDbgSilent
    mov dDbgSilent, FALSE
    .if ecx != FALSE && dType != DEBUG_EVENT_BREAKPOINT
      mov ebx, DBGC_GO
      .continue
    .endif

    mov dDbgState, DBGS_STOPPED
    invoke DbgReportStop, addr cEvent
    invoke DbgWaitCommand
    mov ebx, eax
    .break .if ebx == DBGC_STOP
  .endw
  invoke DbgReportSend
  ret
DbgRun endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgConsoleFree
; Purpose:    End the process that holds the console window of the program (see ADE_BuildLib.lua,
;             DebugProgram). The window then waits for a key.
; Arguments:  None.
; Return:     Nothing.

DbgConsoleFree proc
  .if hDbgConProc != 0
    invoke TerminateProcess, hDbgConProc, 0
    invoke CloseHandle, hDbgConProc
    mov hDbgConProc, 0
  .endif
  mov dDbgConPID, 0
  ret
DbgConsoleFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgThread
; Purpose:    Thread procedure: one debug session.
; Arguments:  Arg1: Not used.
; Return:     eax = 0.

DbgThread proc pParam:POINTER
  local cLine[DBG_LINE_MAX]:CHRA

  mov dDbgTextLen, 0
  invoke DbgEngineLoad
  .if eax == FALSE
    invoke DbgAdd, $OfsCStrA("= FAILED   The debugger engine (dbgeng.dll) could not be loaded.", 13, 10)
  .else
    invoke DbgCreateProcess
    .if eax == FALSE
      invoke DbgAdd, $OfsCStrA("= FAILED   The program could not be started.", 13, 10)
    .else
      invoke DbgRun
      .if dDbgCmd == DBGC_STOP
        invoke DbgAdd, $OfsCStrA(13, 10, "= Debugging stopped.", 13, 10)
      .endif
    .endif
  .endif
  invoke DbgEngineFree
  invoke DbgConsoleFree
  invoke DbgReportSend
  invoke PostMessage, hDbgWnd, WM_ADE_DEBUG, DBGE_ENDED, 0
  xor eax, eax
  ret
DbgThread endp

; ==================================================================================================
;    ADE (main thread)
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgInterrupt
; Purpose:    Stop the running program (DebugBreakProcess).
; Arguments:  None.
; Return:     Nothing.

DbgInterrupt proc
  invoke EnterCriticalSection, addr DbgLock
  .if pDbgControl != NULL
    ICall pDbgControl::IDebugControl.SetInterrupt, 0    ;DEBUG_INTERRUPT_ACTIVE
  .endif
  invoke LeaveCriticalSection, addr DbgLock
  ret
DbgInterrupt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRedraw
; Purpose:    Redraw an Editor after a change of its marks.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

DbgRedraw proc pEditor:POINTER
  mov xax, pEditor
  invoke RedrawWindow, [xax].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  ret
DbgRedraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgMarksClear
; Purpose:    Remove a mark from all lines of all Editors.
; Arguments:  Arg1: DBGM_xxx.
; Return:     Nothing.

DbgMarksClear proc uses xbx xdi xsi dMark:DWORD
  local hPrev:HWND, dChanged:DWORD

  mov hPrev, 0
  .while TRUE
    invoke BmNextEditor, addr $ObjTmpl(Application).SlnMgr, hPrev
    .break .if xax == NULL
    mov hPrev, xcx
    mov xbx, xax
    mov dChanged, FALSE
    xor edi, edi
    .while edi < [xbx].$Obj(Editor).Lines.dCount
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
      mov ecx, dMark
      .if [xax].$Obj(EditorLine).dDbgMark & ecx
        not ecx
        and [xax].$Obj(EditorLine).dDbgMark, ecx
        mov dChanged, TRUE
      .endif
      inc edi
    .endw
    .if dChanged != FALSE
      invoke DbgRedraw, xbx
    .endif
  .endw
  ret
DbgMarksClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgBpCollect
; Purpose:    Copy the breakpoints (open and closed files) to pDbgBps.
; Arguments:  None.
; Return:     Nothing.

DbgBpCollect proc uses xbx xdi xsi
  .if pDbgBps == NULL
    ret
  .endif
  invoke BrkSync, addr $ObjTmpl(Application).SlnMgr     ;pBrkTable = current state
  invoke EnterCriticalSection, addr DbgLock
  mov dDbgBpCount, 0
  mov xsi, pDbgBps
  xor edi, edi
  .while edi < dBrkCount
    mov eax, edi
    imul eax, eax, sizeof(BRK_ENTRY)
    add xax, pBrkTable
    mov xbx, xax
    invoke PathFileExists, [xbx].BRK_ENTRY.pFileName
    .if eax != FALSE
      mov ecx, [xbx].BRK_ENTRY.dLineIndex
      inc ecx
      mov [xsi].DBG_BP.dLine, ecx
      invoke WideCharToMultiByte, CP_ACP, 0, [xbx].BRK_ENTRY.pFileName, -1, \
                                  addr [xsi].DBG_BP.cFile, MAX_PATH, NULL, NULL
      add xsi, sizeof(DBG_BP)
      inc dDbgBpCount
    .endif
    inc edi
  .endw
  mov dDbgBpDirty, TRUE
  invoke LeaveCriticalSection, addr DbgLock
  ret
DbgBpCollect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgBpChanged
; Purpose:    Breakpoints were changed: inform a running program.
; Arguments:  None.
; Return:     Nothing.

DbgBpChanged proc
  .if dDbgState != DBGS_NONE
    invoke DbgBpCollect
    .if dDbgState == DBGS_RUNNING
      mov dDbgSilent, TRUE
      invoke DbgInterrupt
    .endif
  .endif
  ret
DbgBpChanged endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgBpToggle
; Purpose:    Set or remove the breakpoint of a line.
; Arguments:  Arg1: -> Editor.
;             Arg2: Line index.
; Return:     Nothing.

DbgBpToggle proc uses xbx pEditor:POINTER, dLineIndex:DWORD
  mov xbx, pEditor
  mov eax, dLineIndex
  .if eax < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
    xor [xax].$Obj(EditorLine).dDbgMark, DBGM_BREAKPOINT
    invoke DbgRedraw, xbx
    invoke BrkSync, addr $ObjTmpl(Application).SlnMgr   ;The project is changed
    invoke DbgBpChanged
  .endif
  ret
DbgBpToggle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgTbUpdate
; Purpose:    Enable the buttons of the Debug toolbar and of the debugger window that can be used now.
; Arguments:  None.
; Return:     Nothing.

DBG_TB_TIMER        equ   103                           ;Timer of the main window with a callback
DBG_TB_DELAY        equ   200                           ;A short step does not let the buttons flicker

DbgTbUpdate proc uses xbx xdi
  DbgTbButton macro Command:req
    invoke SendMessage, xbx, TB_ENABLEBUTTON, Command, edi
    .if hDbgCapBar != 0
      invoke SendMessage, hDbgCapBar, TB_ENABLEBUTTON, Command, edi
    .endif
  endm

  mov xbx, $ObjTmpl(Application).TbDebug.hWnd
  .if xbx != 0
    invoke KillTimer, $ObjTmpl(Application).hWnd, DBG_TB_TIMER
    xor edi, edi
    .if dDbgState != DBGS_RUNNING
      inc edi
    .endif
    DbgTbButton IDM_DBG_START
    xor edi, 1
    DbgTbButton IDM_DBG_BREAK
    xor edi, edi
    .if dDbgState != DBGS_NONE
      inc edi
    .endif
    DbgTbButton IDM_DBG_STOP
    xor edi, edi
    .if dDbgState == DBGS_STOPPED
      inc edi
    .endif
    DbgTbButton IDM_DBG_STEPOVER
    DbgTbButton IDM_DBG_STEPINTO
    DbgTbButton IDM_DBG_STEPOUT
    DbgTbButton IDM_DBG_TOLINE
    DbgTbButton IDM_DBG_COMMAND
  .endif
  ret
DbgTbUpdate endp

DbgTbTimer proc hWnd:HWND, uMsg:DWORD, dTimerID:XWORD, dTime:DWORD
  invoke DbgTbUpdate
  ret
DbgTbTimer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgTbRequest
; Purpose:    Update the toolbar if the program does not stop again soon.
; Arguments:  None.
; Return:     Nothing.

DbgTbRequest proc
  invoke SetTimer, $ObjTmpl(Application).hWnd, DBG_TB_TIMER, DBG_TB_DELAY, offset DbgTbTimer
  ret
DbgTbRequest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgStart
; Purpose:    Start a debug session.
; Arguments:  Arg1: -> Full name of the executable (WIDE).
;             Arg2: -> Arguments of the program (WIDE) or NULL.
;             Arg3: PID of the process whose console a console program uses, 0 = new console window.
;                   The process is ended after the debug session.
; Return:     eax = TRUE if the session was started. Too long arguments: FALSE.

DbgStart proc uses xbx pExeName:PSTRINGW, pArgs:PSTRINGW, dConPID:DWORD
  local dThreadID:DWORD

  .if dDbgState != DBGS_NONE
    xor eax, eax
    ret
  .endif
  .if dDbgLockInit == FALSE
    invoke InitializeCriticalSection, addr DbgLock
    mov dDbgLockInit, TRUE
    invoke DbgWinIniLoad
    mov hDbgCmdEvent, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
    mov pDbgBps, $MemAlloc(DBG_BP_MAX*sizeof(DBG_BP))
    mov pDbgText, $MemAlloc(DBG_TEXT_MAX)
    mov pDbgGlobals, $MemAlloc(DBG_GLOBAL_MAX*DBG_PATH_CHARS)
  .endif
  .if hDbgThread != 0                                   ;Previous session
    invoke WaitForSingleObject, hDbgThread, INFINITE
    invoke CloseHandle, hDbgThread
    mov hDbgThread, 0
  .endif
  invoke WideCharToMultiByte, CP_ACP, 0, pExeName, -1, addr cDbgExe, MAX_PATH, NULL, NULL
  mov cDbgArgs[0], 0
  .if pArgs != NULL
    invoke WideCharToMultiByte, CP_ACP, 0, pArgs, -1, addr cDbgArgs, DBG_ARGS_MAX, NULL, NULL
    .if eax == 0                                        ;Too long
      ret
    .endif
  .endif
  mov dDbgConPID, 0
  mov hDbgConProc, 0
  .if dConPID != 0
    mov hDbgConProc, $invoke(OpenProcess, PROCESS_TERMINATE, FALSE, dConPID)
    .if xax != 0
      m2m dDbgConPID, dConPID, eax
    .endif
  .endif
  m2m hDbgWnd, $ObjTmpl(Application).hWnd, xax
  invoke ResetEvent, hDbgCmdEvent
  mov dDbgCmd, DBGC_NONE
  mov dDbgSilent, FALSE
  invoke DbgBpCollect
  mov dDbgState, DBGS_RUNNING
  invoke CreateThread, NULL, 0, offset DbgThread, NULL, 0, addr dThreadID
  mov hDbgThread, xax
  .if xax == 0
    mov dDbgState, DBGS_NONE
    invoke DbgConsoleFree
    xor eax, eax
    ret
  .endif
  invoke DbgTbUpdate
  mov eax, TRUE
  ret
DbgStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgSend
; Purpose:    Send a command to the stopped program.
; Arguments:  Arg1: DBGC_xxx.
; Return:     Nothing.

DbgSend proc dCommand:DWORD
  .if dDbgState == DBGS_STOPPED
    invoke EnterCriticalSection, addr DbgLock
    m2m dDbgCmd, dCommand, eax
    invoke LeaveCriticalSection, addr DbgLock
    .if dCommand != DBGC_EXECUTE && dCommand != DBGC_SETVALUE && dCommand != DBGC_EXPAND && \
        dCommand != DBGC_REFRESH && dCommand != DBGC_FRAME
      mov dDbgState, DBGS_RUNNING
      invoke DbgMarksClear, DBGM_CURRENT
    .endif
    invoke SetEvent, hDbgCmdEvent
    invoke DbgTbRequest
  .endif
  ret
DbgSend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgStop
; Purpose:    End the program and the debug session.
; Arguments:  None.
; Return:     Nothing.

DbgStop proc uses xbx
  .if dDbgState != DBGS_NONE
    mov ebx, dDbgState
    mov dDbgCmd, DBGC_STOP
    invoke SetEvent, hDbgCmdEvent
    .if ebx == DBGS_RUNNING
      invoke DbgInterrupt
    .endif
  .endif
  ret
DbgStop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgShutdown
; Purpose:    ADE ends: end the debug session.
; Arguments:  None.
; Return:     Nothing.

DbgShutdown proc
  .if hDbgThread != 0
    invoke DbgStop
    invoke WaitForSingleObject, hDbgThread, 5000
    invoke CloseHandle, hDbgThread
    mov hDbgThread, 0
  .endif
  invoke DbgWinDone
  invoke DocTabsDone
  .if hDbgBoldFont != 0
    invoke DeleteObject, hDbgBoldFont
    mov hDbgBoldFont, 0
    mov hDbgNumFont, 0
  .endif
  .if hDbgMarkDC != 0
    invoke DeleteDC, hDbgMarkDC
    mov hDbgMarkDC, 0
  .endif
  ret
DbgShutdown endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgShowText
; Purpose:    Append a text to the output pane.
; Arguments:  Arg1: -> ANSI text.
; Return:     Nothing.

DbgShowText proc uses xbx xdi pText:POINTER
  local dGroup:DWORD, dLast:DWORD

  invoke MultiByteToWideChar, CP_ACP, 0, pText, -1, NULL, 0
  mov ebx, eax
  shl eax, 1
  MemAlloc eax
  .if xax == NULL
    ret
  .endif
  mov xdi, xax
  invoke MultiByteToWideChar, CP_ACP, 0, pText, -1, xdi, ebx
  invoke ScriptOutputEditor
  .if xax != NULL
    mov xbx, xax
    OCall xbx::Editor.SelectionResetAll
    mov eax, [xbx].$Obj(Editor).Lines.dCount
    .if eax != 0
      dec eax
      mov dLast, eax
      invoke EditorGotoLine, xbx, dLast, -1             ;End of the last line
    .endif
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup
    mov dGroup, eax
    invoke ScriptInsertText, xbx, xdi, dGroup
    BitClr [xbx].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING
    invoke AppOutputTbRequest
    invoke DbgRedraw, xbx
    ;The insertion has shown the caret position of the output pane in the statusbar
    OCall $ObjTmpl(Application)::Application.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.UpdateStatusbar
    .endif
  .endif
  MemFree xdi
  ret
DbgShowText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgShowStop
; Purpose:    Show the source line where the program has stopped.
; Arguments:  Arg1: -> DBG_STOP.
; Return:     Nothing.

DbgShowStop proc uses xbx xdi pStop:POINTER
  local cFile[MAX_PATH]:CHRW, cFull[MAX_PATH]:CHRW, pPart:POINTER, hPrevFocus:HWND, dLineNo:DWORD

  ;Stepping from the debugger window: it stays active
  m2m hPrevFocus, hDbgStepFocus, xax
  mov hDbgStepFocus, 0
  invoke DbgMarksClear, DBGM_CURRENT
  invoke DbgWinWhere, NULL, 0, NULL
  mov xdi, pStop
  .if [xdi].DBG_STOP.dLine != 0
    invoke MultiByteToWideChar, CP_ACP, 0, addr [xdi].DBG_STOP.cFile, -1, addr cFile, MAX_PATH
    invoke GetFullPathNameW, addr cFile, MAX_PATH, addr cFull, addr pPart     ;Removes "..", "\\"
    invoke GetFileAttributesW, addr cFull
    .if eax != INVALID_FILE_ATTRIBUTES
      OCall $ObjTmpl(Application)::Application.LaunchEditor, addr cFull, SW_SHOW
      .if xax != NULL
        mov xbx, xax
        dec [xdi].DBG_STOP.dLine                        ;=> Line index
        mov eax, [xdi].DBG_STOP.dLine
        .if eax < [xbx].$Obj(Editor).Lines.dCount
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].DBG_STOP.dLine
          BitSet [xax].$Obj(EditorLine).dDbgMark, DBGM_CURRENT
          mov xax, [xax].$Obj(EditorLine).pBuffer
          mov pPart, xax
          mov eax, [xdi].DBG_STOP.dLine
          inc eax
          mov dLineNo, eax
          invoke DbgWinWhere, addr cFull, dLineNo, pPart
          invoke EditorGotoLine, xbx, [xdi].DBG_STOP.dLine, 0
          invoke DbgRedraw, xbx
        .endif
      .endif
    .endif
  .endif
  .if hPrevFocus != 0
    invoke GetAncestor, hPrevFocus, GA_ROOT             ;Also a floating pane
    mov xcx, xax
    invoke SetActiveWindow, xcx
    invoke SetFocus, hPrevFocus
  .else
    invoke SetForegroundWindow, $ObjTmpl(Application).hWnd
  .endif
  ret
DbgShowStop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgShowFrame
; Purpose:    Show the source line of a stack frame. The debugger window stays active.
; Arguments:  Arg1: -> DBG_ROW of the list DBGL_STACK.
; Return:     Nothing.

DbgShowFrame proc uses xbx xdi pRow:POINTER
  local cFile[MAX_PATH]:CHRW, cFull[MAX_PATH]:CHRW, pPart:POINTER, dLineNo:DWORD

  invoke DbgWinWhere, NULL, 0, NULL
  mov xdi, pRow
  .if [xdi].DBG_ROW.cType[0] != 0
    invoke MultiByteToWideChar, CP_ACP, 0, addr [xdi].DBG_ROW.cType, -1, addr cFile, MAX_PATH
    invoke GetFullPathNameW, addr cFile, MAX_PATH, addr cFull, addr pPart
    invoke GetFileAttributesW, addr cFull
    .if eax != INVALID_FILE_ATTRIBUTES
      OCall $ObjTmpl(Application)::Application.LaunchEditor, addr cFull, SW_SHOW
      .if xax != NULL
        mov xbx, xax
        invoke StrToIntA, addr [xdi].DBG_ROW.cValue
        .if eax != 0 && eax <= [xbx].$Obj(Editor).Lines.dCount
          dec eax
          mov edi, eax
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
          mov xax, [xax].$Obj(EditorLine).pBuffer
          mov pPart, xax
          lea eax, [edi + 1]
          mov dLineNo, eax
          invoke DbgWinWhere, addr cFull, dLineNo, pPart
          invoke EditorGotoLine, xbx, edi, 0
          invoke DbgRedraw, xbx
        .endif
      .endif
    .endif
  .endif
  invoke GetAncestor, hDbgPane[DBGP_STACK*sizeof(HWND)], GA_ROOT
  mov xcx, xax
  invoke SetActiveWindow, xcx
  invoke SetFocus, hDbgPane[DBGP_STACK*sizeof(HWND)]
  ret
DbgShowFrame endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDebug
; Purpose:    Event procedure for WM_ADE_DEBUG (engine thread).
; Arguments:  Arg1: DBGE_xxx.
;             Arg2: See DBGE_xxx.
; Return:     eax = Zero.

Method Application.OnDebug, uses xsi, wParam:WPARAM, lParam:LPARAM
  local hPrevActive:HWND, hPrevFocus:HWND

  SetObject xsi
  mov xax, wParam
  .if eax == DBGE_TEXT
    invoke GetActiveWindow
    mov hPrevActive, xax
    invoke GetFocus
    mov hPrevFocus, xax
    invoke DbgShowText, lParam
    invoke DbgWinOwns, hPrevActive
    .if eax != FALSE                                    ;The debugger window stays active
      invoke SetActiveWindow, hPrevActive
      invoke SetFocus, hPrevFocus
    .endif
    MemFree lParam
  .elseif eax == DBGE_STOPPED
    .if dDbgState == DBGS_STOPPED
      invoke DbgTbUpdate
      invoke DbgWinShow
      invoke DbgShowStop, lParam
    .endif
    MemFree lParam
  .elseif eax == DBGE_ENDED
    mov dDbgState, DBGS_NONE
    invoke DbgMarksClear, DBGM_CURRENT
    invoke DbgTbUpdate
    invoke DbgWinHide
    invoke DbgWinClear
  .elseif eax == DBGE_ROWS
    invoke DbgWinRows, lParam                           ;Keeps or frees the memory
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgMenuCommand
; Purpose:    Execute a command of the Debug menu.
; Arguments:  Arg1: -> Application.
;             Arg2: IDM_DBG_xxx.
; Return:     Nothing.

DbgMenuCommand proc uses xbx xdi xsi pApp:POINTER, dCommand:DWORD
  local InpDlg:$Obj(SimpleInputDialog), pView:POINTER

  mov xsi, pApp
  mov ebx, dCommand
  .if ebx == IDM_DBG_START
    .if dDbgState == DBGS_NONE
      invoke TouchRunScript, xsi, addr szDbgStartScript
    .else
      invoke DbgSend, DBGC_GO
    .endif
  .elseif ebx == IDM_DBG_BREAK
    .if dDbgState == DBGS_RUNNING
      mov dDbgSilent, FALSE
      invoke DbgInterrupt
    .endif
  .elseif ebx == IDM_DBG_STOP
    invoke DbgStop
  .elseif ebx == IDM_DBG_STEPOVER
    invoke DbgSend, DBGC_STEPOVER
  .elseif ebx == IDM_DBG_STEPINTO
    invoke DbgSend, DBGC_STEPINTO
  .elseif ebx == IDM_DBG_STEPOUT
    invoke DbgSend, DBGC_STEPOUT
  .elseif ebx == IDM_DBG_BPCLEAR
    invoke BrkClearAll, addr $ObjTmpl(Application).SlnMgr, TRUE
  .elseif ebx == IDM_DBG_BPTOGGLE || ebx == IDM_DBG_TOLINE
    OCall xsi::Application.GetActiveEditor
    .if xax != NULL
      mov xdi, xax
      mov xcx, [xdi].$Obj(Editor).pFocusedView
      .if xcx != NULL
        mov edx, [xcx].$Obj(EditorView).CaretLocation.dLineIndex
        .if ebx == IDM_DBG_BPTOGGLE
          invoke DbgBpToggle, xdi, edx
        .elseif dDbgState == DBGS_STOPPED && [xdi].$Obj(Editor).pFullFileName != NULL
          inc edx
          mov DbgToLine.dLine, edx
          invoke WideCharToMultiByte, CP_ACP, 0, [xdi].$Obj(Editor).pFullFileName, -1, \
                                      addr DbgToLine.cFile, MAX_PATH, NULL, NULL
          invoke DbgSend, DBGC_TOLINE
        .endif
      .endif
    .endif
  .elseif ebx == IDM_DBG_WINDOW
    invoke DbgWinToggle
  .elseif ebx == IDM_DBG_COMMAND
    .if dDbgState == DBGS_STOPPED
      New InpDlg::SimpleInputDialog
      OCall InpDlg::SimpleInputDialog.Init, xsi, [xsi].$Obj(Application).hWnd, \
            $OfsCStrA("r rbx=5   ed dSum 0n10   ?? pSelf   dt pSelf   db rsp   u"), \
            $OfsCStrA("Debugger command")
      OCall InpDlg::SimpleInputDialog.Show
      .if eax != IDCANCEL && InpDlg.pResult != NULL && dDbgState == DBGS_STOPPED
        invoke lstrcpynA, addr cDbgCommand, InpDlg.pResult, DBG_LINE_MAX - 8
        .if cDbgCommand[0] != 0
          invoke DbgSend, DBGC_EXECUTE
        .endif
      .endif
      OCall InpDlg::SimpleInputDialog.Done
    .endif
  .endif
  ret
DbgMenuCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationDebugStart
; Purpose:    Start a program in the debugger of ADE.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bStarted = Application.DebugStart("C:\\Path\\App.exe" [, "Arguments" [, dPID]])
;             dPID: process whose console is used (see DbgStart).
;             false if a program is already being debugged.

ApplicationDebugStart proc uses xbx xdi xsi pLuaState:ptr lua_State
  local dConPID:DWORD

  invoke ScriptGetWide, pLuaState, 1
  mov xdi, xax
  xor esi, esi
  invoke lua_type, pLuaState, 2
  .if SDWORD ptr eax > 0                                ;Not none or nil
    invoke ScriptGetWide, pLuaState, 2
    mov xsi, xax
  .endif
  invoke luaL_optinteger, pLuaState, 3, 0
  mov dConPID, eax
  xor ebx, ebx
  .if xdi != NULL
    invoke DbgStart, xdi, xsi, dConPID
    mov ebx, eax
    MemFree xdi
  .endif
  .if xsi != NULL
    MemFree xsi
  .endif
  invoke lua_pushboolean, pLuaState, ebx
  mov eax, 1
  ret
ApplicationDebugStart endp

; ==================================================================================================
;    Drawing (called by EditorView)
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgDrawNumber
; Purpose:    Prepare the line number field of a marked line: red marker at the left edge of the
;             selection bar (size of a change marker) = breakpoint, amber bold number = the program is stopped here.
; Arguments:  Arg1: Device context HANDLE.
;             Arg2: -> RECT of the breakpoint marker.
;             Arg3: EditorLine.dDbgMark (not 0).
;             Arg4: Background color of the selection bar.
;             Arg5: Font of the line numbers.
; Return:     eax = Text color or CLR_INVALID to keep the regular color and font. The caller
;             selects the regular font again.

DbgDrawNumber proc uses xbx xdi hDC:HDC, pRect:PRECT, dMark:DWORD, dBackColor:COLORREF, hFont:HFONT
  local LogFnt:LOGFONT

  ;Dark or light selection bar?
  invoke AdeContrastText, dBackColor
  xor edi, edi
  .if eax == 0
    inc edi                                             ;Light: darker colors
  .endif
  .ifBitSet dMark, DBGM_BREAKPOINT
    invoke SetDCBrushColor, hDC, DBG_CLR_BP
    invoke GetStockObject, DC_BRUSH
    invoke FillRect, hDC, pRect, xax
  .endif
  .ifBitClr dMark, DBGM_CURRENT
    mov eax, CLR_INVALID
    ret
  .endif

  ;Bold variant of the font. It is created again when the font changes (zoom, DPI).
  mov xax, hFont
  .if xax != hDbgNumFont
    mov hDbgNumFont, xax
    .if hDbgBoldFont != 0
      invoke DeleteObject, hDbgBoldFont
      mov hDbgBoldFont, 0
    .endif
    invoke GetObject, hFont, sizeof(LOGFONT), addr LogFnt
    .if eax != 0
      mov LogFnt.lfWeight, FW_BOLD
      mov hDbgBoldFont, $invoke(CreateFontIndirect, addr LogFnt)
    .endif
  .endif
  .if hDbgBoldFont != 0
    invoke SelectObject, hDC, hDbgBoldFont
  .endif
  mov eax, DBG_CLR_CURRENT
  .if edi != 0
    mov eax, DBG_CLR_CURR_LIGHT
  .endif
  ret
DbgDrawNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgDrawLine
; Purpose:    Tint the text line where the program is stopped.
; Arguments:  Arg1: Device context HANDLE.
;             Arg2: -> Line RECT.
; Return:     Nothing.

DbgDrawLine proc uses xbx hDC:HDC, pRect:PRECT
  local Blend:BLENDFUNCTION, sdWidth:SDWORD, sdHeight:SDWORD

  .if hDbgMarkDC == 0
    mov hDbgMarkDC, $invoke(CreateCompatibleDC, hDC)
    invoke CreateCompatibleBitmap, hDC, 1, 1
    invoke SelectObject, hDbgMarkDC, xax                ;Released with the process
  .endif
  invoke SetPixelV, hDbgMarkDC, 0, 0, DBG_CLR_TINT
  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, DBG_TINT_ALPHA
  mov Blend.AlphaFormat, 0
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov sdWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov sdHeight, eax
  .if SDWORD ptr sdWidth > 0 && SDWORD ptr sdHeight > 0
    invoke AlphaBlend, hDC, [xbx].RECT.left, [xbx].RECT.top, sdWidth, sdHeight, \
                       hDbgMarkDC, 0, 0, 1, 1, Blend
  .endif
  ret
DbgDrawLine endp
