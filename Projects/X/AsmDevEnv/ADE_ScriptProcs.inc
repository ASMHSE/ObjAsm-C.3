; ==================================================================================================
; Title:      ADE_ScriptProcs.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; ==================================================================================================
; Script Application implementation
; ==================================================================================================

CStrA szOutOfMemory,          "Out of memory"
CStrA szInvalidEditorHandle,  "Invalid editor handle"
CStrA szInvalidLineNumber,    "Invalid line number = %d"
CStrA szInvalidCharIndex,     "Invalid character index = %d"
CStrA szInvalidDisplayIndex,  "Invalid display index = %d"

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationDbgPrint
; Purpose:    Echo a string to DebugCenter.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.DbgPrint("Output", "Hello World")

ApplicationDbgPrint proc uses xbx xdi xsi pLuaState:ptr lua_State
  local pText:POINTER

if DEBUGGING
  invoke luaL_checklstring, pLuaState, 1, NULL          ;Get first stack argument and check for str
  mov xsi, xax
  invoke luaL_checklstring, pLuaState, 2, NULL          ;Check all arguments before allocating memory
  mov pText, xax
  invoke UTF8ToWideSize, xsi
  mov edi, eax
  MemAlloc eax
  .if xax != NULL
    mov xbx, xax
    invoke UTF8ToWide, xbx, xsi, edi
    invoke DbgOutTextA, pText, $RGB(0,0,0), DbgColorBackground, DBG_EFFECT_NORMAL, xbx
    MemFree xbx
    xor eax, eax
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
else
  ret
endif
ApplicationDbgPrint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationDbgPrintLn
; Purpose:    Echo a string and a CRLF to DebugCenter.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.DbgPrintLn("Output", "Hello World")

ApplicationDbgPrintLn proc uses xbx xdi xsi pLuaState:ptr lua_State
  local pText:POINTER

if DEBUGGING
  invoke luaL_checklstring, pLuaState, 1, NULL          ;Get first stack argument and check for str
  mov xsi, xax
  invoke luaL_checklstring, pLuaState, 2, NULL          ;Check all arguments before allocating memory
  mov pText, xax
  invoke UTF8ToWideSize, xsi
  mov edi, eax
  MemAlloc eax
  .if xax != NULL
    mov xbx, xax
    invoke UTF8ToWide, xbx, xsi, edi
    invoke DbgOutTextA, pText, $RGB(0,0,0), DbgColorBackground, DBG_EFFECT_NEWLINE, xbx
    MemFree xbx
    xor eax, eax
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
else
  ret
endif
ApplicationDbgPrintLn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationFreezeUI
; Purpose:    Freeze the Application UI.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.FreezeUI()

ApplicationFreezeUI proc pLuaState:ptr lua_State
  ANNOTATION use:pLuaState
  invoke SendMessage, $ObjTmpl(Application).hWnd, WM_SETREDRAW, FALSE, 0
  xor eax, eax
  ret
ApplicationFreezeUI endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationGetActiveEditor
; Purpose:    Return the current active Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   hEdit = Application.GetActiveEditor()  --nil if no active editor

ApplicationGetActiveEditor proc pLuaState:ptr lua_State
  OCall $ObjTmpl(Application)::Application.GetActiveEditor
  .if xax != NULL
    invoke lua_pushinteger, pLuaState, [xax].$Obj(Editor).hWnd   ;Return the Editor window HANDLE
  .else
    invoke lua_pushnil, pLuaState
  .endif
  mov eax, 1
  ret
ApplicationGetActiveEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationInpBox
; Purpose:    Display a Input Box with custom text and caption.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Result = Application.InpBox("Repeat operation", "Question")
;             Result is nil if the user pressed Cancel.

ApplicationInpBox proc uses xdi xsi pLuaState:ptr lua_State
  local InpDlg:$Obj(SimpleInputDialog)

  invoke luaL_checklstring, pLuaState, 1, NULL          ;Get first stack argument and check for str
  mov xsi, xax
  invoke luaL_checklstring, pLuaState, 2, NULL          ;Get second stack argument and check for str
  mov xdi, xax
  New InpDlg::SimpleInputDialog
  OCall InpDlg::SimpleInputDialog.Init, addr $ObjTmpl(Application), $ObjTmpl(Application).hWnd, xsi, xdi
  OCall InpDlg::SimpleInputDialog.Show
  .if eax == IDCANCEL
    invoke lua_pushnil, pLuaState                       ;Cancel => nil
  .else
    invoke StrLengthA, InpDlg.pResult
    invoke lua_pushlstring, pLuaState, InpDlg.pResult, eax  ;Return the MessageBox return value
  .endif
  OCall InpDlg::SimpleInputDialog.Done
  mov eax, 1
  ret
ApplicationInpBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationWizardBox
; Purpose:    Input box for a step of a wizard: preset text, "< Back" and a custom OK button text.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sText, sAction = Application.WizardBox("Prompt", "Title" [, "Default" [, bBack
;                                                     [, "Next >"]]])
;             sAction is "next" (OK button) or "back" ("< Back", shown if bBack is true).
;             Both are nil if the user pressed Cancel.

ApplicationWizardBox proc uses xbx xdi xsi pLuaState:ptr lua_State
  local InpDlg:$Obj(SimpleInputDialog), dRet:DWORD

  invoke luaL_checklstring, pLuaState, 1, NULL          ;Prompt
  mov xsi, xax
  invoke luaL_checklstring, pLuaState, 2, NULL          ;Title
  mov xdi, xax
  New InpDlg::SimpleInputDialog
  OCall InpDlg::SimpleInputDialog.Init, addr $ObjTmpl(Application), $ObjTmpl(Application).hWnd, xsi, xdi
  invoke luaL_optlstring, pLuaState, 3, NULL, NULL      ;Default text
  .if xax != NULL
    mov InpDlg.pDefault, $invoke(StrNewA, xax)
  .endif
  invoke lua_toboolean, pLuaState, 4                    ;Back button
  mov InpDlg.dBack, eax
  invoke luaL_optlstring, pLuaState, 5, NULL, NULL      ;OK button text
  .if xax != NULL
    mov InpDlg.pOkText, $invoke(StrNewA, xax)
  .endif
  OCall InpDlg::SimpleInputDialog.Show
  mov dRet, eax
  .if (eax == IDOK || eax == IDC_BTN_BACK) && InpDlg.pResult != NULL
    invoke StrLengthA, InpDlg.pResult
    invoke lua_pushlstring, pLuaState, InpDlg.pResult, eax
    .if dRet == IDC_BTN_BACK
      invoke lua_pushlstring, pLuaState, $OfsCStrA("back"), 4
    .else
      invoke lua_pushlstring, pLuaState, $OfsCStrA("next"), 4
    .endif
  .else
    invoke lua_pushnil, pLuaState                       ;Cancel
    invoke lua_pushnil, pLuaState
  .endif
  OCall InpDlg::SimpleInputDialog.Done
  mov eax, 2
  ret
ApplicationWizardBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationGetSolution
; Purpose:    Get the file names of the solution and of the current project (Solution Manager).
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sSolution, sProject = Application.GetSolution()
;             "" for an untitled solution or project, or if there is none. The current project is
;             the "active" project (focused Editor or last run command/script, see MarkOpenFiles),
;             otherwise the project of the selected item, otherwise the first project.

ApplicationGetSolution proc uses xbx xsi pLuaState:ptr lua_State
  lea xsi, $ObjTmpl(Application).SlnMgr
  xor ebx, ebx
  .ifBitClr [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax != 0
      OCall xsi::SolutionManager.GetItemData, xax
      .if xax != NULL
        mov xbx, [xax].PROJECTITEM.pFileName
      .endif
    .endif
  .endif
  invoke ScriptPushWide, pLuaState, xbx                 ;NULL => ""
  xor ebx, ebx
  .ifBitClr [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    mov xax, hSlnActiveProj
    .if xax == 0
      OCall xsi::SolutionManager.GetCaretProject
    .endif
    .if xax != 0
      OCall xsi::SolutionManager.GetItemData, xax
      .if xax != NULL
        mov xbx, [xax].PROJECTITEM.pFileName
      .endif
    .endif
  .endif
  invoke ScriptPushWide, pLuaState, xbx
  mov eax, 2
  ret
ApplicationGetSolution endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationOpenSolution
; Purpose:    Open a solution (.adesln) or a project (.adeprj, in a new untitled solution), like
;             Solution > Open. Changes of the current solution are asked for first.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bSuccess = Application.OpenSolution("C:\\Projects\\App\\App.adesln")

ApplicationOpenSolution proc uses xbx xdi xsi pLuaState:ptr lua_State
  local dOk:DWORD

  invoke ScriptGetWide, pLuaState, 1
  mov xdi, xax
  mov dOk, FALSE
  lea xsi, $ObjTmpl(Application)
  mov dQOp, QOP_OPENSLN
  OCall xsi::Application.SolutionQuerySave
  mov dQOp, QOP_NONE
  .if eax != FALSE
    invoke WspDetach, xsi                               ;The workspace keeps its solution
    invoke PathFindExtension, xdi
    invoke StrIComp, xax, $OfsCStr(".adeprj")
    .if eax == 0
      OCall [xsi].$Obj(Application).SlnMgr::SolutionManager.SolutionClose
      OCall [xsi].$Obj(Application).SlnMgr::SolutionManager.ProjectLoadFrom, xdi, 0
      .if xax != 0
        mov dOk, TRUE
        invoke MruAdd, xsi, MRU_PRJ, xdi
      .endif
    .else
      OCall [xsi].$Obj(Application).SlnMgr::SolutionManager.SolutionLoadFrom, xdi
      .if eax != FALSE
        mov dOk, TRUE
        invoke MruAdd, xsi, MRU_SLN, xdi
      .endif
    .endif
  .endif
  MemFree xdi
  invoke lua_pushboolean, pLuaState, dOk
  mov eax, 1
  ret
ApplicationOpenSolution endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationMsgBox
; Purpose:    Display a Message Box with custom text and caption.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Result = Application.MsgBox("Repeat operation", "Question", 3)
; Note:       Frequent used flags:
;             MB_OK                = 00000000h
;             MB_OKCANCEL          = 00000001h
;             MB_ABORTRETRYIGNORE  = 00000002h
;             MB_YESNOCANCEL       = 00000003h
;             MB_YESNO             = 00000004h
;             MB_RETRYCANCEL       = 00000005h
;             MB_CANCELTRYCONTINUE = 00000006h
;             MB_ICONHAND          = 00000010h
;             MB_ICONQUESTION      = 00000020h
;             MB_ICONEXCLAMATION   = 00000030h
;             MB_ICONASTERISK      = 00000040h

ApplicationMsgBox proc uses xbx xdi xsi pLuaState:ptr lua_State
  local pTextW:POINTER, pCaptionW:POINTER, dType:DWORD, dSize:DWORD

  ;Check all arguments before allocating memory (luaL_xxx may not return)
  invoke luaL_checklstring, pLuaState, 1, NULL          ;Get first stack argument and check for str
  mov xsi, xax
  invoke luaL_checklstring, pLuaState, 2, NULL          ;Get second stack argument and check for str
  mov xdi, xax
  invoke luaL_checkinteger, pLuaState, 3                ;Get third stack argument and check
  mov dType, eax

  ;Lua strings are UTF-8 => convert them to WIDE
  invoke UTF8ToWideSize, xsi
  mov dSize, eax
  MemAlloc eax
  .if xax != NULL
    mov pTextW, xax
    invoke UTF8ToWide, pTextW, xsi, dSize
    invoke UTF8ToWideSize, xdi
    mov dSize, eax
    MemAlloc eax
    .if xax != NULL
      mov pCaptionW, xax
      invoke UTF8ToWide, pCaptionW, xdi, dSize
      invoke MsgBoxW, $ObjTmpl(Application).hWnd, pTextW, pCaptionW, dType
      mov ebx, eax
      MemFree pCaptionW
      MemFree pTextW
      invoke lua_pushinteger, pLuaState, xbx            ;Return the MessageBox return value
      mov eax, 1
      ret
    .endif
    MemFree pTextW
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
  ret
ApplicationMsgBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationNewEditor
; Purpose:    Creates a new Editor or opens a running instance.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   hEditor = Application.NewEditor("MyFile.txt")
; Note:       If the method fails, it returns 0.

ApplicationNewEditor proc uses xbx xdi xsi pLuaState:ptr lua_State
  invoke luaL_checklstring, pLuaState, 1, NULL          ;Get first stack argument and check for str
  mov xsi, xax
  invoke UTF8ToWideSize, xsi
  mov edi, eax
  MemAlloc eax
  .if xax != NULL
    mov xbx, xax
    invoke UTF8ToWide, xbx, xsi, edi
    OCall $ObjTmpl(Application)::Application.LaunchEditor, xbx, SW_HIDE
    .if xax != NULL
      mov xax, [xax].$Obj(Editor).hWnd
    .endif
    invoke lua_pushinteger, pLuaState, xax              ;Return the Editor window HANDLE
    MemFree xbx
    mov eax, 1
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
ApplicationNewEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationUnfreezeUI
; Purpose:    Unfreeze the application UI.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.UnfreezeUI()

ApplicationUnfreezeUI proc pLuaState:ptr lua_State
  ANNOTATION use:pLuaState
  invoke SendMessage, $ObjTmpl(Application).hWnd, WM_SETREDRAW, TRUE, 0
  ;WM_SETREDRAW TRUE doesn't repaint what changed while frozen
  invoke RedrawWindow, $ObjTmpl(Application).hWnd, NULL, 0, \
                       RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN
  xor eax, eax
  ret
ApplicationUnfreezeUI endp

; --------------------------------------------------------------------------------------------------
; Busy indicator for scripts: the same curtain as when a workspace is loaded (snapshot of the main
; window with a spinner and a text). The main window is frozen (cloaked) until BusyStop, so all
; changes of the script appear at once. It is stopped automatically when the script ends.

.data
dScriptBusy         DWORD     FALSE                     ;TRUE while BusyStart is active
;Script output (Application.Output/OutputLn): see ScriptOutputText
pScriptOutEditor    POINTER   NULL                      ;Cached output Editor
hScriptOutWnd       HWND      0                         ;  its window (validity check)
pScriptOutState     POINTER   NULL                      ;  its frame (NC_THEME, NULL = normal), kept
                                                        ;  when the pane is closed and reopened
dScriptOutGroup     DWORD     0                         ;Undo group of the running script (0 = none)
dScriptOutTick      DWORD     0                         ;Last immediate repaint (GetTickCount)
dScriptOutWritten   DWORD     FALSE                     ;Output changed since the last save
dScriptOutRun       DWORD     FALSE                     ;The running script wrote to the output pane
cScriptOutPath      CHRW      MAX_PATH dup(0)           ;File of the cached output Editor
cScriptOutOverride  CHRW      MAX_PATH dup(0)           ;Application.SetOutputFile ("" = OutputLocation)
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationBusyStart
; Purpose:    Show the busy curtain with a spinner and a text. If it is already shown, only the
;             text is changed (e.g. progress messages).
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.BusyStart(["Text"])   --Default text: "Please wait..." (UI language)

ApplicationBusyStart proc uses xbx pLuaState:ptr lua_State
  local cText[256]:CHR

  xor ebx, ebx
  invoke lua_type, pLuaState, 1
  .if eax == LUA_TSTRING
    invoke ScriptGetWide, pLuaState, 1                  ;MemAlloc, freed below
    mov xbx, xax
    invoke AppCurtainSetText, xbx
  .else
    invoke AppStrLoad, MSG_PLEASE_WAIT, addr cText, lengthof cText
    invoke AppCurtainSetText, addr cText
  .endif
  .if dScriptBusy == FALSE
    mov dScriptBusy, TRUE
    invoke AppFreeze, addr $ObjTmpl(Application)
  .endif
  .if xbx != NULL
    MemFree xbx
  .endif
  xor eax, eax
  ret
ApplicationBusyStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptBusyEnd
; Purpose:    Remove the busy curtain of a script (if shown). Also called when a script ends.
; Arguments:  None.
; Return:     Nothing.

ScriptBusyEnd proc
  .if dScriptBusy != FALSE
    mov dScriptBusy, FALSE
    invoke AppThaw, addr $ObjTmpl(Application)
  .endif
  invoke AppCurtainSetText, NULL                        ;Default text for the workspace load
  ret
ScriptBusyEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationBusyStop
; Purpose:    Remove the busy curtain. Everything the script changed is drawn at once.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.BusyStop()

ApplicationBusyStop proc pLuaState:ptr lua_State
  ANNOTATION use:pLuaState
  invoke ScriptBusyEnd
  xor eax, eax
  ret
ApplicationBusyStop endp

; --------------------------------------------------------------------------------------------------
; Script list box (Application.ListBox): a resizable dialog with a column list. Each row can have
; its own text color. Double-click, Enter or OK returns the row number, Esc or Cancel returns nil.
; The dialog is built from an in-memory template, the controls are created in WM_INITDIALOG.
; Note: no Lua error may be raised while the dialog runs (it would jump over the dialog code), so
;       the arguments are checked before it is shown and only non-raising Lua functions are used.

SLB_IDC_LIST        equ   100
SLB_MAX_COLS        equ   32
SLB_NO_COLOR        equ   -1                            ;Row without own text color

SLB_INFO struct
  pLuaState         POINTER   ?
  pTitle            POINTER   ?                         ;WIDE title (MemAlloc)
  dColCount         DWORD     ?
  dRowCount         DWORD     ?
  dHasColors        DWORD     ?                         ;Argument 4 is a table
  hFont             HFONT     ?
  dDpi              DWORD     ?
SLB_INFO ends
PSLB_INFO typedef ptr SLB_INFO

.data
align 4
SlbTemplate         DWORD     WS_POPUP or WS_CAPTION or WS_SYSMENU or WS_THICKFRAME or \
                              DS_MODALFRAME or WS_CLIPCHILDREN   ;style
                    DWORD     0                         ;dwExtendedStyle
                    WORD      0, 0, 0, 300, 150         ;cdit, x, y, cx, cy (resized later)
                    WORD      0, 0, 0                   ;No menu, default class, empty title
                    WORD      0                         ;Alignment
.code

CStrA szSlbArgError,  "ListBox: arguments are (title, {columns}, {rows} [, {colors}])"
CStrA szSlbEmpty,     ""

; --------------------------------------------------------------------------------------------------
; Procedure:  SlbWideTop
; Purpose:    Convert the Lua value on top of the stack (string or number) to a new WIDE string.
; Arguments:  Arg1: -> lua_State
; Return:     xax -> WIDE string (MemFree) or NULL. Never raises a Lua error.

SlbWideTop proc uses xbx xdi pLuaState:ptr lua_State
  local dSize:DWORD

  invoke lua_tolstring, pLuaState, -1, NULL             ;Numbers are converted, others => NULL
  .if xax == NULL
    lea xax, szSlbEmpty
  .endif
  mov xbx, xax
  invoke UTF8ToWideSize, xbx
  mov dSize, eax
  MemAlloc eax
  .if xax != NULL
    mov xdi, xax
    invoke UTF8ToWide, xdi, xbx, dSize
    mov xax, xdi
  .endif
  ret
SlbWideTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlbLayout
; Purpose:    Place the list and the buttons in the client area of the dialog.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     Nothing.

SlbLayout proc uses xbx xsi hDlg:HWND
  local Rct:RECT, dMargin:DWORD, dBtnW:DWORD, dBtnH:DWORD, sdPosX:SDWORD, sdPosY:SDWORD
  local dListW:SDWORD, dListH:SDWORD, hCtl:HWND

  invoke GetWindowLongPtr, hDlg, DWLP_USER
  .if xax == NULL
    ret
  .endif
  mov xsi, xax
  mov dMargin, $32($invoke(MulDiv, 8, [xsi].SLB_INFO.dDpi, 96))
  mov dBtnW, $32($invoke(MulDiv, 88, [xsi].SLB_INFO.dDpi, 96))
  mov dBtnH, $32($invoke(MulDiv, 26, [xsi].SLB_INFO.dDpi, 96))
  invoke GetClientRect, hDlg, addr Rct

  ;List: everything above the buttons
  mov eax, Rct.right
  sub eax, dMargin
  sub eax, dMargin
  mov dListW, eax
  mov eax, Rct.bottom
  sub eax, dBtnH
  sub eax, dMargin
  sub eax, dMargin
  sub eax, dMargin
  mov dListH, eax
  mov hCtl, $invoke(GetDlgItem, hDlg, SLB_IDC_LIST)    ;No xax as invoke argument (x64)
  invoke SetWindowPos, hCtl, 0, dMargin, dMargin, dListW, dListH, SWP_NOZORDER or SWP_NOACTIVATE

  ;Buttons at the bottom right: OK, Cancel
  mov eax, Rct.bottom
  sub eax, dBtnH
  sub eax, dMargin
  mov sdPosY, eax
  mov eax, Rct.right
  sub eax, dMargin
  sub eax, dBtnW
  mov sdPosX, eax
  mov hCtl, $invoke(GetDlgItem, hDlg, IDCANCEL)
  invoke SetWindowPos, hCtl, 0, sdPosX, sdPosY, dBtnW, dBtnH, SWP_NOZORDER or SWP_NOACTIVATE
  mov eax, sdPosX
  sub eax, dBtnW
  mov ecx, dMargin
  shr ecx, 1
  sub eax, ecx
  mov sdPosX, eax
  mov hCtl, $invoke(GetDlgItem, hDlg, IDOK)
  invoke SetWindowPos, hCtl, 0, sdPosX, sdPosY, dBtnW, dBtnH, SWP_NOZORDER or SWP_NOACTIVATE
  invoke InvalidateRect, hDlg, NULL, TRUE
  ret
SlbLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlbInit
; Purpose:    WM_INITDIALOG of the script list box: controls, columns, rows, size and position.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SLB_INFO.
; Return:     Nothing.

SlbInit proc uses xbx xdi xsi hDlg:HWND, pInfo:PSLB_INFO
  local NCM:NONCLIENTMETRICS, LVC:LVCOLUMN, LVI:LVITEM, hList:HWND, hBtn:HWND
  local dCol:DWORD, dRow:DWORD, xIndex:XWORD, pText:POINTER, xColor:XWORD, dColor:DWORD
  local OwnRect:RECT, dTotalW:DWORD, dWidth:DWORD, dHeight:DWORD, sdPosX:SDWORD, sdPosY:SDWORD
  local cCancel[64]:CHR

  mov xsi, pInfo
  mov xbx, [xsi].SLB_INFO.pLuaState
  invoke SetWindowLongPtr, hDlg, DWLP_USER, xsi
  invoke SetWindowText, hDlg, [xsi].SLB_INFO.pTitle

  ;DPI of ADE and the message font of the system for it (ADE_Dpi.inc)
  m2m [xsi].SLB_INFO.dDpi, dAdeDpi, eax
  invoke AdeGetNCM, addr NCM
  mov [xsi].SLB_INFO.hFont, $invoke(CreateFontIndirect, addr NCM.lfMessageFont)

  ;Controls
  invoke CreateWindowEx, WS_EX_CLIENTEDGE, $OfsCStr("SysListView32"), NULL, \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or LVS_REPORT or LVS_SINGLESEL or \
                         LVS_SHOWSELALWAYS, 0, 0, 10, 10, hDlg, SLB_IDC_LIST, hInstance, NULL
  mov hList, xax
  invoke SendMessage, hList, WM_SETFONT, [xsi].SLB_INFO.hFont, FALSE
  invoke SendMessage, hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, \
                      LVS_EX_FULLROWSELECT or LVS_EX_GRIDLINES or LVS_EX_DOUBLEBUFFER
  invoke CreateWindowEx, 0, $OfsCStr("Button"), $OfsCStr("OK"), \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or BS_DEFPUSHBUTTON, \
                         0, 0, 10, 10, hDlg, IDOK, hInstance, NULL
  mov hBtn, xax                                         ;No xax as invoke argument (x64)
  invoke SendMessage, hBtn, WM_SETFONT, [xsi].SLB_INFO.hFont, FALSE
  invoke AppStrLoad, MSG_BTN_CANCEL, addr cCancel, lengthof cCancel
  invoke CreateWindowEx, 0, $OfsCStr("Button"), addr cCancel, \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or BS_PUSHBUTTON, \
                         0, 0, 10, 10, hDlg, IDCANCEL, hInstance, NULL
  mov hBtn, xax
  invoke SendMessage, hBtn, WM_SETFONT, [xsi].SLB_INFO.hFont, FALSE

  ;Columns (argument 2)
  mov dCol, 0
  .while TRUE
    mov eax, dCol
    .break .if eax >= [xsi].SLB_INFO.dColCount
    inc eax
    mov xIndex, xax
    invoke lua_rawgeti, xbx, 2, xIndex
    invoke SlbWideTop, xbx
    mov pText, xax
    invoke lua_settop, xbx, -2                          ;Pop
    mov LVC.mask_, LVCF_TEXT or LVCF_WIDTH or LVCF_SUBITEM
    m2m LVC.pszText, pText, xax
    mov LVC.cx_, 50
    m2m LVC.iSubItem, dCol, eax
    invoke SendMessage, hList, LVM_INSERTCOLUMN, dCol, addr LVC
    .if pText != NULL
      MemFree pText
    .endif
    inc dCol
  .endw

  ;Rows (argument 3), colors (argument 4)
  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= [xsi].SLB_INFO.dRowCount
    inc eax
    mov xIndex, xax

    ;Text color of the row: 0xRRGGBB => COLORREF (0x00BBGGRR)
    mov dColor, SLB_NO_COLOR
    .if [xsi].SLB_INFO.dHasColors != FALSE
      invoke lua_rawgeti, xbx, 4, xIndex
      .if eax == LUA_TNUMBER
        invoke lua_tointegerx, xbx, -1, NULL
        mov ecx, eax
        and eax, 0000FF00h                              ;G stays
        mov edx, ecx
        shr edx, 16
        and edx, 0FFh                                   ;R => low byte
        or eax, edx
        and ecx, 0FFh
        shl ecx, 16                                     ;B => high byte
        or eax, ecx
        mov dColor, eax
      .endif
      invoke lua_settop, xbx, -2
    .endif

    invoke lua_rawgeti, xbx, 3, xIndex                  ;Row table
    .if eax == LUA_TTABLE
      mov dCol, 0
      .while TRUE
        mov eax, dCol
        .break .if eax >= [xsi].SLB_INFO.dColCount
        inc eax
        mov xIndex, xax
        invoke lua_rawgeti, xbx, -1, xIndex
        invoke SlbWideTop, xbx
        mov pText, xax
        invoke lua_settop, xbx, -2
        m2m LVI.pszText, pText, xax
        m2m LVI.iItem, dRow, eax
        m2m LVI.iSubItem, dCol, eax
        .if dCol == 0
          mov LVI.mask_, LVIF_TEXT or LVIF_PARAM
          mov eax, dColor                               ;Low DWORD is compared in NM_CUSTOMDRAW
          mov LVI.lParam, xax
          invoke SendMessage, hList, LVM_INSERTITEM, 0, addr LVI
        .else
          mov LVI.mask_, LVIF_TEXT
          invoke SendMessage, hList, LVM_SETITEMTEXT, dRow, addr LVI
        .endif
        .if pText != NULL
          MemFree pText
        .endif
        inc dCol
      .endw
    .endif
    invoke lua_settop, xbx, -2                          ;Pop the row
    inc dRow
  .endw

  ;Column widths: content or header, whatever is wider
  mov dTotalW, 0
  mov dCol, 0
  .while TRUE
    mov eax, dCol
    .break .if eax >= [xsi].SLB_INFO.dColCount
    invoke SendMessage, hList, LVM_SETCOLUMNWIDTH, dCol, LVSCW_AUTOSIZE_USEHEADER
    invoke SendMessage, hList, LVM_GETCOLUMNWIDTH, dCol, 0
    add dTotalW, eax
    inc dCol
  .endw

  ;First row selected
  mov LVI.stateMask, LVIS_SELECTED or LVIS_FOCUSED
  mov LVI.state, LVIS_SELECTED or LVIS_FOCUSED
  invoke SendMessage, hList, LVM_SETITEMSTATE, 0, addr LVI

  ;Size: the columns (at most 90 % of the main window), half of the main window high;
  ;  centered on the main window
  invoke GetWindowRect, $ObjTmpl(Application).hWnd, addr OwnRect
  mov eax, $32($invoke(MulDiv, 60, [xsi].SLB_INFO.dDpi, 96))   ;Borders, scroll bar
  add dTotalW, eax
  mov eax, OwnRect.right
  sub eax, OwnRect.left
  mov ecx, 9
  mul ecx
  mov ecx, 10
  div ecx
  .if dTotalW > eax
    mov dTotalW, eax
  .endif
  mov eax, $32($invoke(MulDiv, 400, [xsi].SLB_INFO.dDpi, 96))  ;Minimum width
  .if dTotalW < eax
    mov dTotalW, eax
  .endif
  m2m dWidth, dTotalW, eax
  mov eax, OwnRect.bottom
  sub eax, OwnRect.top
  shr eax, 1
  mov dHeight, eax
  mov eax, OwnRect.right
  sub eax, OwnRect.left
  sub eax, dWidth
  sar eax, 1
  add eax, OwnRect.left
  mov sdPosX, eax
  mov eax, OwnRect.bottom
  sub eax, OwnRect.top
  sub eax, dHeight
  sar eax, 1
  add eax, OwnRect.top
  mov sdPosY, eax
  invoke SetWindowPos, hDlg, 0, sdPosX, sdPosY, dWidth, dHeight, SWP_NOZORDER or SWP_NOACTIVATE
  invoke SlbLayout, hDlg
  invoke SetFocus, hList
  ret
SlbInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlbDlgProc
; Purpose:    Dialog procedure of the script list box.
; Arguments:  Dialog procedure arguments.
; Return:     Depends on the message.

SlbDlgProc proc uses xbx xsi hDlg:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local xResult:XWORD

  .if uMsg == WM_INITDIALOG
    invoke SlbInit, hDlg, lParam
    xor eax, eax                                        ;The focus was set
    ret

  .elseif uMsg == WM_SIZE
    invoke SlbLayout, hDlg
    mov eax, TRUE
    ret

  .elseif uMsg == WM_GETMINMAXINFO
    mov xax, lParam
    mov [xax].MINMAXINFO.ptMinTrackSize.x, 360
    mov [xax].MINMAXINFO.ptMinTrackSize.y, 200
    mov eax, TRUE
    ret

  .elseif uMsg == WM_NOTIFY
    mov xbx, lParam
    .if [xbx].NMHDR.idFrom == SLB_IDC_LIST
      .if [xbx].NMHDR.code == NM_DBLCLK
        mov eax, [xbx].NMITEMACTIVATE.iItem
        .if SDWORD ptr eax >= 0
          inc eax
          mov xResult, xax
          invoke EndDialog, hDlg, xResult
        .endif
        mov eax, TRUE
        ret
      .elseif [xbx].NMHDR.code == NM_CUSTOMDRAW
        mov eax, [xbx].NMCUSTOMDRAW.dwDrawStage
        .if eax == CDDS_PREPAINT
          mov xResult, CDRF_NOTIFYITEMDRAW
        .elseif eax == CDDS_ITEMPREPAINT
          mov xResult, CDRF_DODEFAULT
          mov xax, [xbx].NMCUSTOMDRAW.lItemlParam
          .if eax != SLB_NO_COLOR
            mov [xbx].NMLVCUSTOMDRAW.clrText, eax
            mov xResult, CDRF_NEWFONT
          .endif
        .else
          mov xResult, CDRF_DODEFAULT
        .endif
        invoke SetWindowLongPtr, hDlg, DWLP_MSGRESULT, xResult
        mov eax, TRUE
        ret
      .endif
    .endif

  .elseif uMsg == WM_COMMAND
    mov xax, wParam
    .if ax == IDOK
      mov xbx, $invoke(GetDlgItem, hDlg, SLB_IDC_LIST)
      invoke SendMessage, xbx, LVM_GETNEXTITEM, -1, LVNI_SELECTED
      inc eax                                           ;-1 (none) => 0
      mov xResult, xax
      invoke EndDialog, hDlg, xResult
      mov eax, TRUE
      ret
    .elseif ax == IDCANCEL
      invoke EndDialog, hDlg, 0
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
SlbDlgProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationListBox
; Purpose:    Show a list of rows with columns and let the user choose one.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   n = Application.ListBox("Title", {"Col1", "Col2", ...},
;                                     {{"a1", "a2", ...}, {"b1", "b2", ...}, ...}
;                                     [, {0xRRGGBB, 0xRRGGBB, ...}])
;             n = chosen row number (1 based) or nil if cancelled. The optional 4th table holds
;             a text color per row (0xRRGGBB, a missing entry => default color). Numbers in the
;             rows are shown as text. Double-click, Enter or OK choose the row.

ApplicationListBox proc uses xbx xsi pLuaState:ptr lua_State
  local Info:SLB_INFO

  mov xbx, pLuaState
  ;Check the arguments now: no Lua error may be raised while the dialog is shown
  invoke ScriptGetWide, xbx, 1                          ;Title (raises an error if not a string)
  mov Info.pTitle, xax
  invoke lua_type, xbx, 2
  mov esi, eax
  invoke lua_type, xbx, 3
  .if esi != LUA_TTABLE || eax != LUA_TTABLE
    MemFree Info.pTitle
    invoke luaL_error, xbx, addr szSlbArgError          ;This proc does not return
  .endif
  mov Info.pLuaState, xbx
  invoke lua_rawlen, xbx, 2
  .if eax > SLB_MAX_COLS
    mov eax, SLB_MAX_COLS
  .endif
  mov Info.dColCount, eax
  invoke lua_rawlen, xbx, 3
  mov Info.dRowCount, eax
  mov Info.dHasColors, FALSE
  invoke lua_type, xbx, 4
  .if eax == LUA_TTABLE
    mov Info.dHasColors, TRUE
  .endif
  mov Info.hFont, 0
  mov Info.dDpi, 96

  .if Info.dRowCount == 0 || Info.dColCount == 0
    xor eax, eax                                        ;Nothing to choose
  .else
    invoke DialogBoxIndirectParam, hInstance, offset SlbTemplate, $ObjTmpl(Application).hWnd, \
                                   offset SlbDlgProc, addr Info
  .endif
  mov xsi, xax
  MemFree Info.pTitle
  .if Info.hFont != 0
    invoke DeleteObject, Info.hFont
  .endif
  .if SDWORD ptr esi > 0
    invoke lua_pushinteger, xbx, xsi
  .else
    invoke lua_pushnil, xbx
  .endif
  mov eax, 1
  ret
ApplicationListBox endp



; ==================================================================================================
; Script Editor implementation
; ==================================================================================================
; Conventions: line numbers are 1 based, char indices are 0 based, display indices are 0 based.

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptGetEditor
; Purpose:    Get the Editor from the window HANDLE passed as first Lua argument.
; Arguments:  Arg1: -> lua_State
; Return:     xax -> Editor. If the HANDLE is not a valid Editor, a Lua error is raised.

ScriptGetEditor proc uses xbx pLuaState:ptr lua_State
  local dProcessID:DWORD

  invoke luaL_checkinteger, pLuaState, 1                ;Get first stack argument and check for int
  .if xax != 0
    mov xbx, xax
    invoke IsWindow, xbx
    .if eax != FALSE
      ;Only windows of this process can provide an object instance
      mov dProcessID, 0
      invoke GetWindowThreadProcessId, xbx, addr dProcessID
      invoke GetCurrentProcessId
      .if eax == dProcessID
        invoke SendMessage, xbx, WM_GETOBJECTINSTANCE, 0, 0
        .if xax != NULL
          mov xbx, xax
          invoke GetObjectID, xax
          .if eax == ADE_EditorID
            mov xax, xbx
            ret
          .endif
        .endif
      .endif
    .endif
  .endif
  invoke luaL_error, pLuaState, addr szInvalidEditorHandle   ;This proc does not return
  xor eax, eax
  ret
ScriptGetEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptGetLineIndex
; Purpose:    Get and check a line number passed as Lua argument.
; Arguments:  Arg1: -> lua_State
;             Arg2: -> Editor.
;             Arg3: Lua argument index.
;             Arg4: 0: the line must exist, 1: LineCount + 1 is allowed too (append).
; Return:     eax = Line index (0 based). If the line number is invalid, a Lua error is raised.

ScriptGetLineIndex proc pLuaState:ptr lua_State, pEditor:POINTER, dArgIndex:DWORD, dExtra:DWORD
  invoke luaL_checkinteger, pLuaState, dArgIndex
  mov xcx, pEditor
  mov edx, [xcx].$Obj(Editor).Lines.dCount
  add edx, dExtra
  .if SDWORD ptr eax > 0 && eax <= edx
    dec eax                                             ;Line number => line index
    ret
  .endif
  invoke luaL_error, pLuaState, addr szInvalidLineNumber, eax  ;This proc does not return
  xor eax, eax
  ret
ScriptGetLineIndex endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptRedrawEditor
; Purpose:    Redraw an Editor and all its child windows.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

ScriptRedrawEditor proc pEditor:POINTER
  mov xax, pEditor
  invoke RedrawWindow, [xax].$Obj(Editor).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  ret
ScriptRedrawEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorClose
; Purpose:    Close the Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.Close(hEditor)
; Note:       If the content was modified, the user is asked to save it.

EditorClose proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  invoke SendMessage, [xax].$Obj(Editor).hWnd, WM_CLOSE, 0, 0
  xor eax, eax
  ret
EditorClose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorDelLine
; Purpose:    Delete an exiting editor line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.DelLine(hEditor, dLineNumber)
; Note:       The last remaining line is not deleted, only emptied.

EditorDelLine proc uses xbx xdi xsi pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 0
  mov edi, eax                                          ;edi = LineIndex
  invoke ScriptActionGroup, xbx             ;BeginUndo group or a new one
  mov esi, eax                                          ;esi = ActionGroup
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
  .if xax != NULL
    .if [xbx].$Obj(Editor).Lines.dCount > 1
      OCall xax::EditorLine.LineDelete, edi, esi        ;Informs the EditorDisplays too
    .else
      OCall xax::EditorLine.CharDelete, 0, -1, edi, esi
    .endif

    ;Keep the caret inside the existing lines
    mov xcx, [xbx].$Obj(Editor).pFocusedView
    .if xcx != NULL
      mov eax, [xbx].$Obj(Editor).Lines.dCount
      dec eax
      .if [xcx].$Obj(EditorView).CaretLocation.dLineIndex > eax
        mov [xcx].$Obj(EditorView).CaretLocation.dLineIndex, eax
      .endif
    .endif
    OCall xbx::Editor.ManageEditCmds
    invoke ScriptRedrawEditor, xbx
  .endif
  xor eax, eax
  ret
EditorDelLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetCaretPos
; Purpose:    Get editor caret position.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   CharIndex, LineNumber = Editor.GetCaretPos(hEditor)

EditorGetCaretPos proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, [xax].$Obj(Editor).pFocusedView
  .if xbx != NULL
    mov eax, [xbx].$Obj(EditorView).CaretLocation.dCharIndex
    invoke lua_pushinteger, pLuaState, xax
    mov eax, [xbx].$Obj(EditorView).CaretLocation.dLineIndex
    inc eax                                             ;Line index => line number
    invoke lua_pushinteger, pLuaState, xax
  .else
    invoke lua_pushnil, pLuaState
    invoke lua_pushnil, pLuaState
  .endif
  mov eax, 2
  ret
EditorGetCaretPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetDisplayCount
; Purpose:    Retrieve the number of Displays of an Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   DisplayCount = Editor.GetDisplayCount(hEditor)

EditorGetDisplayCount proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov eax, [xax].$Obj(Editor).Displays.dCount
  invoke lua_pushinteger, pLuaState, xax
  mov eax, 1
  ret
EditorGetDisplayCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetLineAttr
; Purpose:    Retrieve the attributes of a specific Editor line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Attr = Editor.GetLineAttr(hEditor, dLineNumber)

EditorGetLineAttr proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 0
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
  mov eax, [xax].$Obj(EditorLine).dFlags
  invoke lua_pushinteger, pLuaState, xax
  mov eax, 1
  ret
EditorGetLineAttr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetLineCount
; Purpose:    Retrieve the number of lines in this Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   LineCount = Editor.GetLineCount(hEditor)

EditorGetLineCount proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov eax, [xax].$Obj(Editor).Lines.dCount
  invoke lua_pushinteger, pLuaState, xax
  mov eax, 1
  ret
EditorGetLineCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetLineSelRange
; Purpose:    Retrieve the selected char range of a line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   BegIndex, EndIndex = Editor.GetLineSelRange(hEditor, LineNumber)
;             EndIndex = -1 means selected up to the line end.

EditorGetLineSelRange proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 0
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
if TARGET_BITNESS eq 32
  mov ebx, [xax].$Obj(EditorLine).Selection.dEndIndex
  mov eax, [xax].$Obj(EditorLine).Selection.dBegIndex
else
  movsxd rbx, [xax].$Obj(EditorLine).Selection.dEndIndex
  movsxd rax, [xax].$Obj(EditorLine).Selection.dBegIndex
endif
  invoke lua_pushinteger, pLuaState, xax
  invoke lua_pushinteger, pLuaState, xbx
  mov eax, 2
  ret
EditorGetLineSelRange endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetLineText
; Purpose:    Retrieve the text content of a specific line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sLineBuffer = Editor.GetLineText(hEditor, dLineNumber)

EditorGetLineText proc uses xbx xdi xsi pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 0
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
  mov xbx, xax
  mov xcx, [xbx].$Obj(EditorLine).pBuffer
  .if xcx == NULL
    invoke lua_pushlstring, pLuaState, NULL, 0
    mov eax, 1
    ret
  .endif
  invoke WideToUTF8Size, xcx
  mov edi, eax                                          ;edi includes the space for the ZTC
  MemAlloc eax
  .if xax != NULL
    mov xsi, xax
    invoke WideToUTF8, xsi, [xbx].$Obj(EditorLine).pBuffer, edi
    lea eax, [edi - 1]                                  ;Remove ZTC count
    invoke lua_pushlstring, pLuaState, xsi, eax         ;Lua makes an internal copy
    MemFree xsi                                         ;This buffer can be disposed now
    mov eax, 1
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
  ret
EditorGetLineText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetSelLineRange
; Purpose:    Retrieve the selected line number range in this Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   dFirstLineNumber, dLastLineNumber = Editor.GetSelLineRange(hEditor)
;             If nothing is selected, it returns 0,0.

EditorGetSelLineRange proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xcx, [xax].$Obj(Editor).SelectionRange.pBegSelInfo
  mov xdx, [xax].$Obj(Editor).SelectionRange.pEndSelInfo
  .if xcx != NULL && xdx != NULL
    mov eax, [xcx].LOCATION.dLineIndex
    mov ebx, [xdx].LOCATION.dLineIndex
    inc eax
    inc ebx
  .else
    xor eax, eax
    xor ebx, ebx
  .endif
  invoke lua_pushinteger, pLuaState, xax
  invoke lua_pushinteger, pLuaState, xbx
  mov eax, 2
  ret
EditorGetSelLineRange endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetViewLocation
; Purpose:    Retrieve the current Display Location.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   CharIndex, LineNumber = Editor.GetViewLocation(hEditor, DisplayIndex)

EditorGetViewLocation proc uses xbx xdi pLuaState:ptr lua_State
  local dCharIndex:DWORD, dLineNumber:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke luaL_checkinteger, pLuaState, 2                ;Get second stack argument and check for int
  mov edi, eax                                          ;edi = Display index
  .if edi < [xbx].$Obj(Editor).Displays.dCount
    OCall [xbx].$Obj(Editor).Displays::Collection.ItemAt, edi
    m2m dCharIndex, [xax].$Obj(EditorDisplay).View.FirstVisChar.dCharIndex, ecx
    mov edx, [xax].$Obj(EditorDisplay).View.FirstVisChar.dLineIndex
    inc edx                                             ;Line index => line number
    mov dLineNumber, edx
    mov eax, dCharIndex
    invoke lua_pushinteger, pLuaState, xax
    mov eax, dLineNumber
    invoke lua_pushinteger, pLuaState, xax
    mov eax, 2
    ret
  .endif
  invoke luaL_error, pLuaState, addr szInvalidDisplayIndex, edi  ;This proc does not return
  ret
EditorGetViewLocation endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorHide
; Purpose:    Hide the Editor window.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.Hide(hEditor)

EditorHide proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  invoke ShowWindow, [xax].$Obj(Editor).hWnd, SW_HIDE
  xor eax, eax
  ret
EditorHide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorHideCaret
; Purpose:    Hide the editor caret.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.HideCaret(hEditor)

EditorHideCaret proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xcx, [xax].$Obj(Editor).pFocusedView
  .if xcx != NULL
    OCall xcx::EditorView.CaretHide
  .endif
  xor eax, eax
  ret
EditorHideCaret endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorMaximize
; Purpose:    Maximize the Editor window.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.Maximize(hEditor)

EditorMaximize proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  invoke ShowWindow, [xax].$Obj(Editor).hWnd, SW_MAXIMIZE
  xor eax, eax
  ret
EditorMaximize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorMinimize
; Purpose:    Minimize the Editor window.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.Minimize(hEditor)

EditorMinimize proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  invoke ShowWindow, [xax].$Obj(Editor).hWnd, SW_MINIMIZE
  xor eax, eax
  ret
EditorMinimize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorNewLine
; Purpose:    Insert a new editor line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.NewLine(hEditor, dLineNumber)
; Note:       dLineNumber = LineCount + 1 appends a line.

EditorNewLine proc uses xbx xdi pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 1
  mov edi, eax                                          ;edi = LineIndex
  invoke ScriptActionGroup, xbx             ;BeginUndo group or a new one
  OCall xbx::Editor.LineNew, 0, edi, eax
  .if xax != NULL
    OCall xax::EditorLine.SetDirty
    inc [xbx].$Obj(Editor).dVisLineCount                ;LineNew doesn't count the new line
    OCall xbx::Editor.InformInsertionOf, edi
    OCall xbx::Editor.ManageEditCmds
    invoke ScriptRedrawEditor, xbx
    xor eax, eax
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
  ret
EditorNewLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorRestore
; Purpose:    Restore the Editor window.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.Restore(hEditor)

EditorRestore proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  invoke ShowWindow, [xax].$Obj(Editor).hWnd, SW_RESTORE
  xor eax, eax
  ret
EditorRestore endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSave
; Purpose:    Save the Editor content to its file.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bSuccess = Editor.Save(hEditor)
; Note:       No asking. A new (unnamed) file opens the "Save as" dialog.

EditorSave proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
    OCall xbx::Editor.SaveAs
  .else
    OCall xbx::Editor.SaveTo, [xbx].$Obj(Editor).pFullFileName
  .endif
  invoke lua_pushboolean, pLuaState, eax
  mov eax, 1
  ret
EditorSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSaveAs
; Purpose:    Save the Editor content to a file chosen by the user.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bSuccess = Editor.SaveAs(hEditor)

EditorSaveAs proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  OCall xax::Editor.SaveAs
  invoke lua_pushboolean, pLuaState, eax
  mov eax, 1
  ret
EditorSaveAs endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSaveTo
; Purpose:    Save the Editor content to a given file.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bSuccess = Editor.SaveTo(hEditor, "C:\Path\File.asm")
; Note:       No asking if it should replace the file. The content is always written.
;             Saving to another file (a copy) does not change the "modified" state of the Editor.

EditorSaveTo proc uses xbx xdi xsi pLuaState:ptr lua_State
  local dSize:DWORD, dPrevFlags:DWORD, dResult:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke luaL_checklstring, pLuaState, 2, NULL          ;Get second stack argument and check for str
  mov xsi, xax
  invoke UTF8ToWideSize, xsi
  mov dSize, eax
  MemAlloc eax
  .if xax != NULL
    mov xdi, xax
    invoke UTF8ToWide, xdi, xsi, dSize
    mov edx, [xbx].$Obj(Editor).dFlags
    and edx, EDF_DIRTY or EDF_NEW_FILE
    mov dPrevFlags, edx
    BitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY         ;Force the save operation
    OCall xbx::Editor.SaveTo, xdi
    mov dResult, eax
    invoke StrIComp, xdi, [xbx].$Obj(Editor).pFullFileName
    .if eax != 0                                        ;A copy was saved => restore the state
      BitClr [xbx].$Obj(Editor).dFlags, EDF_DIRTY or EDF_NEW_FILE
      mov eax, dPrevFlags
      or [xbx].$Obj(Editor).dFlags, eax
    .endif
    MemFree xdi
    invoke lua_pushboolean, pLuaState, dResult
    mov eax, 1
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
  ret
EditorSaveTo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSelSet
; Purpose:    Set selection in this Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SelSet(hEditor, dCharIndex1, dLineNumber1, dCharIndex2, dLineNumber2)
; Note:       A char index of -1 means up to the line end.

EditorSelSet proc uses xbx pLuaState:ptr lua_State
  local dChar1:DWORD, dLine1:DWORD, dChar2:DWORD, dLine2:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax

  ;Check all arguments before changing anything
  invoke luaL_checkinteger, pLuaState, 2                ;Get second stack argument and check for int
  .if SDWORD ptr eax < -1
    invoke luaL_error, pLuaState, addr szInvalidCharIndex, eax  ;This proc does not return
  .endif
  mov dChar1, eax
  invoke ScriptGetLineIndex, pLuaState, xbx, 3, 0
  mov dLine1, eax
  invoke luaL_checkinteger, pLuaState, 4                ;Get fourth stack argument and check for int
  .if SDWORD ptr eax < -1
    invoke luaL_error, pLuaState, addr szInvalidCharIndex, eax  ;This proc does not return
  .endif
  mov dChar2, eax
  invoke ScriptGetLineIndex, pLuaState, xbx, 5, 0
  mov dLine2, eax

  OCall xbx::Editor.SelectionResetLines                 ;Reset selection
  m2m [xbx].$Obj(Editor).SelectionFst.dCharIndex, dChar1, eax
  m2m [xbx].$Obj(Editor).SelectionFst.dLineIndex, dLine1, eax
  m2m [xbx].$Obj(Editor).SelectionLst.dCharIndex, dChar2, eax
  m2m [xbx].$Obj(Editor).SelectionLst.dLineIndex, dLine2, eax
  OCall xbx::Editor.SelectionSet
  invoke ScriptRedrawEditor, xbx
  xor eax, eax
  ret
EditorSelSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSelReset
; Purpose:    Reset selection in this Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SelReset(hEditor)

EditorSelReset proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  OCall xbx::Editor.SelectionResetAll
  invoke ScriptRedrawEditor, xbx
  xor eax, eax
  ret
EditorSelReset endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSetCaretPos
; Purpose:    Set editor caret position.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SetCaretPos(hEditor, CharIndex, LineNumber)

EditorSetCaretPos proc uses xbx xdi pLuaState:ptr lua_State
  local dCharIndex:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke luaL_checkinteger, pLuaState, 2                ;Get second stack argument and check for int
  .if SDWORD ptr eax < 0
    invoke luaL_error, pLuaState, addr szInvalidCharIndex, eax  ;This proc does not return
  .endif
  mov dCharIndex, eax
  invoke ScriptGetLineIndex, pLuaState, xbx, 3, 0
  mov edi, eax
  mov xcx, [xbx].$Obj(Editor).pFocusedView
  .if xcx != NULL
    m2m [xcx].$Obj(EditorView).CaretLocation.dCharIndex, dCharIndex, eax
    mov [xcx].$Obj(EditorView).CaretLocation.dLineIndex, edi
    mov [xcx].$Obj(EditorView).dLockedCharIndex, -1
    OCall xcx::EditorView.CaretSet
  .endif
  xor eax, eax
  ret
EditorSetCaretPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSetViewLocation
; Purpose:    Set the Display Location.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SetViewLocation(hEditor, DisplayIndex, CharIndex, LineNumber)

EditorSetViewLocation proc uses xbx xdi xsi pLuaState:ptr lua_State
  local dCharIndex:DWORD, dLineIndex:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xsi, xax                                          ;xsi -> Editor
  invoke luaL_checkinteger, pLuaState, 2                ;Get second stack argument and check for int
  mov edi, eax                                          ;edi = Display index
  .if edi >= [xsi].$Obj(Editor).Displays.dCount
    invoke luaL_error, pLuaState, addr szInvalidDisplayIndex, edi  ;This proc does not return
  .endif
  invoke luaL_checkinteger, pLuaState, 3                ;Get third stack argument and check for int
  .if SDWORD ptr eax < 0
    invoke luaL_error, pLuaState, addr szInvalidCharIndex, eax  ;This proc does not return
  .endif
  .if eax > [xsi].$Obj(Editor).dMaxLineCharCount
    mov eax, [xsi].$Obj(Editor).dMaxLineCharCount       ;Clamp to the horizontal scroll range
  .endif
  mov dCharIndex, eax
  invoke ScriptGetLineIndex, pLuaState, xsi, 4, 0
  mov dLineIndex, eax

  OCall [xsi].$Obj(Editor).Displays::Collection.ItemAt, edi
  mov xdi, xax                                          ;xdi -> EditorDisplay
  m2m [xdi].$Obj(EditorDisplay).View.FirstVisChar.dCharIndex, dCharIndex, eax
  m2m [xdi].$Obj(EditorDisplay).View.FirstVisChar.dLineIndex, dLineIndex, eax
  mov [xdi].$Obj(EditorDisplay).View.dWrapRowLine, -1   ;Word wrap: first row of the line
  OCall [xdi].$Obj(EditorDisplay).View::EditorView.GetCodeData, dLineIndex  ;Update visible line counters
  OCall [xdi].$Obj(EditorDisplay).View::EditorView.SetGuiLayout
  OCall [xdi].$Obj(EditorDisplay).View::EditorView.CaretSet
  invoke RedrawWindow, [xdi].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  xor eax, eax
  ret
EditorSetViewLocation endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSetLineAttr
; Purpose:    Set the attributes of a specific Editor line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SetLineAttr(hEditor, dLineNumber, Attr)

EditorSetLineAttr proc uses xbx xdi pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 0
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
  mov xdi, xax
  invoke luaL_checkinteger, pLuaState, 3                ;Get third stack argument and check for int

  ;Keep the visible line count consistent if ELF_HIDDEN changes
  mov ecx, [xdi].$Obj(EditorLine).dFlags
  xor ecx, eax
  .ifBitSet ecx, ELF_HIDDEN
    .ifBitSet eax, ELF_HIDDEN
      dec [xbx].$Obj(Editor).dVisLineCount
    .else
      inc [xbx].$Obj(Editor).dVisLineCount
    .endif
  .endif
  mov [xdi].$Obj(EditorLine).dFlags, eax
  invoke ScriptRedrawEditor, xbx
  xor eax, eax
  ret
EditorSetLineAttr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSetLineText
; Purpose:    Set the text content of a specific line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SetLineText(hEditor, dLineNumber, sText)

EditorSetLineText proc uses xbx xdi xsi pLuaState:ptr lua_State
  local dSize:DWORD, pEditor:POINTER, dLineIndex:DWORD, dActionGroup:DWORD

  invoke ScriptGetEditor, pLuaState
  mov pEditor, xax
  invoke ScriptGetLineIndex, pLuaState, pEditor, 2, 0
  mov dLineIndex, eax
  invoke luaL_checklstring, pLuaState, 3, NULL          ;Get third stack argument and check for str
  mov xbx, xax
  invoke UTF8ToWideSize, xbx
  mov dSize, eax
  MemAlloc eax
  .if xax != NULL
    mov xsi, xax
    invoke UTF8ToWide, xsi, xbx, dSize
    mov xax, pEditor
    OCall [xax].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
    mov xbx, xax
    mov xax, pEditor
    mov dActionGroup, $32($invoke(ScriptActionGroup, xax))  ;BeginUndo group or a new one
    OCall xbx::EditorLine.CharDelete, 0, -1, dLineIndex, dActionGroup
    mov eax, dSize
    shr eax, 1                                          ;Convert to chars
    dec eax                                             ;Remove the ZTC
    .if SDWORD ptr eax > 0
      OCall xbx::EditorLine.CharInsert, 0, eax, xsi, dLineIndex, dActionGroup
    .endif
    MemFree xsi
    OCall pEditor::Editor.ManageEditCmds
    invoke ScriptRedrawEditor, pEditor
    xor eax, eax
    ret
  .endif
  invoke luaL_error, pLuaState, addr szOutOfMemory      ;This proc does not return
  ret
EditorSetLineText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorShow
; Purpose:    Display the Editor window.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.Show(hEditor)

EditorShow proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  invoke ShowWindow, [xax].$Obj(Editor).hWnd, SW_SHOW
  xor eax, eax
  ret
EditorShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorShowCaret
; Purpose:    Show the editor caret.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.ShowCaret(hEditor)

EditorShowCaret proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xcx, [xax].$Obj(Editor).pFocusedView
  .if xcx != NULL
    OCall xcx::EditorView.CaretShow
  .endif
  xor eax, eax
  ret
EditorShowCaret endp



; ==================================================================================================
; Script Editor bindings, part 2: text in bulk, undo grouping and file information
; ==================================================================================================
; Texts are exchanged as UTF-8 Lua strings, lines are separated by LF (CR LF and CR are accepted
; when text is inserted).

SCRIPT_UNDO_MAX     equ   16                            ;Editors in an open BeginUndo at the same time

.data?
ScriptUndoEditors   POINTER   SCRIPT_UNDO_MAX dup(?)    ;Editors with an open BeginUndo
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptActionGroup
; Purpose:    Get the undo group for a change made by a script: the group of an open BeginUndo,
;             otherwise a new one (each call is then an own undo step).
; Arguments:  Arg1: -> Editor.
; Return:     eax = Action group.

ScriptActionGroup proc uses xbx pEditor:POINTER
  mov xbx, pEditor
  mov eax, [xbx].$Obj(Editor).dScriptActionGroup
  .if eax == 0
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup
  .endif
  ret
ScriptActionGroup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptUndoEndAll
; Purpose:    Close every open BeginUndo. Called when a script ends, so an Editor never keeps a
;             group a script forgot to close.
; Arguments:  None.
; Return:     Nothing.

ScriptUndoEndAll proc uses xbx xdi
  lea xdi, ScriptUndoEditors
  xor ebx, ebx
  .while ebx < SCRIPT_UNDO_MAX
    mov xax, [xdi + sizeof(POINTER)*xbx]
    .if xax != NULL
      invoke IsWindow, [xax].$Obj(Editor).hWnd           ;The Editor may have been closed
      .if eax != FALSE
        mov xax, [xdi + sizeof(POINTER)*xbx]
        mov [xax].$Obj(Editor).dScriptActionGroup, 0
      .endif
      mov POINTER ptr [xdi + sizeof(POINTER)*xbx], NULL
    .endif
    inc ebx
  .endw
  ret
ScriptUndoEndAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptPushWide
; Purpose:    Push a WIDE string as UTF-8 Lua string.
; Arguments:  Arg1: -> lua_State
;             Arg2: -> WIDE string or NULL (=> "").
; Return:     Nothing. Raises a Lua error if out of memory.

ScriptPushWide proc uses xbx xdi pLuaState:ptr lua_State, pTextW:PSTRINGW
  .if pTextW == NULL
    invoke lua_pushlstring, pLuaState, NULL, 0
    ret
  .endif
  invoke WideToUTF8Size, pTextW
  mov edi, eax                                          ;Includes the ZTC
  MemAlloc eax
  .if xax == NULL
    invoke luaL_error, pLuaState, addr szOutOfMemory    ;This proc does not return
    ret
  .endif
  mov xbx, xax
  invoke WideToUTF8, xbx, pTextW, edi
  lea eax, [edi - 1]
  invoke lua_pushlstring, pLuaState, xbx, eax           ;Lua makes an internal copy
  MemFree xbx
  ret
ScriptPushWide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptGetWide
; Purpose:    Get a Lua string argument as new WIDE string.
; Arguments:  Arg1: -> lua_State
;             Arg2: Lua argument index.
; Return:     xax -> WIDE string, release it with MemFree. Raises a Lua error on failure.

ScriptGetWide proc uses xbx xdi pLuaState:ptr lua_State, dArgIndex:DWORD
  local dSize:DWORD

  invoke luaL_checklstring, pLuaState, dArgIndex, NULL
  mov xbx, xax
  invoke UTF8ToWideSize, xbx
  mov dSize, eax
  MemAlloc eax
  .if xax == NULL
    invoke luaL_error, pLuaState, addr szOutOfMemory    ;This proc does not return
    xor eax, eax
    ret
  .endif
  mov xdi, xax
  invoke UTF8ToWide, xdi, xbx, dSize
  mov xax, xdi
  ret
ScriptGetWide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptGetView
; Purpose:    Get the EditorView that holds the caret of an Editor.
; Arguments:  Arg1: -> Editor.
; Return:     xax -> EditorView or NULL.

ScriptGetView proc pEditor:POINTER
  mov xcx, pEditor
  mov xax, [xcx].$Obj(Editor).pFocusedView
  .if xax == NULL
    OCall [xcx].$Obj(Editor).Displays::Collection.ItemAt, 0
    .if xax != NULL
      lea xax, [xax].$Obj(EditorDisplay).View
    .endif
  .endif
  ret
ScriptGetView endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptInsertText
; Purpose:    Replace the selection (if any) with a text, or insert it at the caret. Line breaks
;             (CR LF, LF or CR) create new lines, the inserted lines keep their own indentation.
;             The caret ends behind the inserted text.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> WIDE text.
;             Arg3: Action group.
; Return:     Nothing.

ScriptInsertText proc uses xbx xdi xsi pEditor:POINTER, pTextW:PSTRINGW, dActionGroup:DWORD
  local pView:POINTER, pLine:POINTER, dCharIndex:DWORD, dLineIndex:DWORD, dBreakChar:DWORD
  local dCount:DWORD, RefLoc:LOCATION

  mov xsi, pEditor
  invoke ScriptGetView, xsi
  .if xax == NULL
    ret
  .endif
  mov pView, xax

  ;Remove the selection first (same steps as a paste)
  OCall xsi::Editor.CreateSelAction, dActionGroup
  .if [xsi].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
      [xsi].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
    OCall pView::EditorView.CaretLocationSave, addr RefLoc, [xsi].$Obj(Editor).SelectionRange.pBegSelInfo
    OCall xsi::Editor.SelectionDelete, dActionGroup
    OCall pView::EditorView.CaretLocationLoad, addr RefLoc
  .endif

  mov xax, pView
  m2m dCharIndex, [xax].$Obj(EditorView).CaretLocation.dCharIndex, ecx
  m2m dLineIndex, [xax].$Obj(EditorView).CaretLocation.dLineIndex, edx
  mov edx, dLineIndex
  .if edx >= [xsi].$Obj(Editor).Lines.dCount
    ret
  .endif
  OCall [xsi].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
  mov pLine, xax
  ;The caret may stand behind the line end (virtual space)
  mov ecx, [xax].$Obj(EditorLine).dLength
  .if dCharIndex > ecx
    sub dCharIndex, ecx
    m2m dCount, dCharIndex, eax
    OCall pLine::EditorLine.SpaceFill, dCount, dLineIndex, dActionGroup
    mov xax, pLine
    m2m dCharIndex, [xax].$Obj(EditorLine).dLength, ecx
  .endif

  mov xdi, pTextW
  xor ebx, ebx                                          ;ebx = chars of the current piece
  .repeat
    movzx edx, CHR ptr [xdi + sizeof(CHR)*xbx]
    .break .if edx == 0
    .if edx != CR && edx != LF
      inc ebx
    .else
      mov dBreakChar, edx
      .if ebx != 0
        OCall pLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
      .endif
      mov edx, dCharIndex
      add edx, ebx
      mov dCount, edx
      OCall pLine::EditorLine.LineBreak, dCount, dLineIndex, dActionGroup
      .break .if xax == NULL
      mov pLine, xax                                    ;New line
      inc dLineIndex
      mov dCount, ecx                                   ;ecx = auto indentation of LineBreak
      .if ecx != 0
        OCall pLine::EditorLine.CharDelete, 0, dCount, dLineIndex, dActionGroup
      .endif
      lea xdi, [xdi + sizeof(CHR)*xbx + sizeof(CHR)]
      .if dBreakChar == CR && CHR ptr [xdi] == LF
        add xdi, sizeof(CHR)                            ;CR LF
      .endif
      mov dCharIndex, 0
      xor ebx, ebx
    .endif
  .until FALSE
  .if ebx != 0
    OCall pLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
    add dCharIndex, ebx
  .endif

  ;Caret behind the inserted text
  mov xax, pView
  m2m [xax].$Obj(EditorView).CaretLocation.dCharIndex, dCharIndex, ecx
  m2m [xax].$Obj(EditorView).CaretLocation.dLineIndex, dLineIndex, edx
  OCall pView::EditorView.CaretSet
  OCall pView::EditorView.ScrollCaretInViewBottom
  OCall xsi::Editor.HilitedWordReset
  ;Menu and toolbar states only depend on the active Editor (e.g. not on the output Editor)
  mov xax, $ObjTmpl(Application).pClientWnd
  invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax == [xsi].$Obj(Editor).hWnd
    OCall xsi::Editor.ManageEditCmds
  .endif
  ret
ScriptInsertText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptLineRangeText
; Purpose:    Build the text of a range of lines (whole lines or the selected parts) as WIDE
;             string, lines separated by LF.
; Arguments:  Arg1: -> Editor.
;             Arg2: First line index.
;             Arg3: Last line index.
;             Arg4: TRUE: only the selected part of each line.
; Return:     xax -> WIDE string (MemFree) or NULL if out of memory.

ScriptLineRangeText proc uses xbx xdi xsi pEditor:POINTER, dFirst:DWORD, dLast:DWORD, dSelOnly:DWORD
  local dChars:DWORD, dIndex:DWORD, dBeg:DWORD, dEnd:DWORD, pBuffer:POINTER

  mov xsi, pEditor
  ;1st pass: size
  mov dChars, 1                                         ;ZTC
  m2m dIndex, dFirst, eax
  .while TRUE
    mov eax, dIndex
    .break .if eax > dLast || eax >= [xsi].$Obj(Editor).Lines.dCount
    OCall [xsi].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    mov ecx, [xax].$Obj(EditorLine).dLength
    add ecx, 1                                          ;LF
    add dChars, ecx
    inc dIndex
  .endw
  mov eax, dChars
  shl eax, 1                                            ;sizeof(CHRW)
  MemAlloc eax
  .if xax == NULL
    ret
  .endif
  mov pBuffer, xax
  mov xdi, xax

  ;2nd pass: copy
  m2m dIndex, dFirst, eax
  .while TRUE
    mov eax, dIndex
    .break .if eax > dLast || eax >= [xsi].$Obj(Editor).Lines.dCount
    OCall [xsi].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    mov xbx, xax
    mov dBeg, 0
    m2m dEnd, [xbx].$Obj(EditorLine).dLength, eax
    .if dSelOnly != FALSE
      mov eax, [xbx].$Obj(EditorLine).Selection.dBegIndex
      mov ecx, [xbx].$Obj(EditorLine).Selection.dEndIndex
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      .if SDWORD ptr ecx < 0 || ecx > dEnd
        mov ecx, dEnd                                   ;-1 = up to the line end
      .endif
      .if eax > ecx
        mov eax, ecx
      .endif
      mov dBeg, eax
      mov dEnd, ecx
    .endif
    mov ecx, dEnd
    sub ecx, dBeg
    .if ecx != 0 && [xbx].$Obj(EditorLine).pBuffer != NULL
      mov eax, dBeg
      mov xdx, [xbx].$Obj(EditorLine).pBuffer
      lea xdx, [xdx + sizeof(CHRW)*xax]
      shl ecx, 1
      mov dBeg, ecx                                     ;Reused: bytes
      invoke MemClone, xdi, xdx, dBeg
      mov eax, dBeg
      add xdi, xax
    .endif
    mov eax, dIndex
    .if eax != dLast
      mov CHRW ptr [xdi], LF                            ;No LF behind the last line
      add xdi, sizeof(CHRW)
    .endif
    inc dIndex
  .endw
  mov CHRW ptr [xdi], 0
  mov xax, pBuffer
  ret
ScriptLineRangeText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorBeginUndo
; Purpose:    Start an undo group: all following changes of the script to this Editor are undone
;             with a single Undo, until EndUndo or the end of the script.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.BeginUndo(hEditor)

EditorBeginUndo proc uses xbx xdi pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  .if [xbx].$Obj(Editor).dScriptActionGroup == 0
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup
    mov [xbx].$Obj(Editor).dScriptActionGroup, eax
    ;Remember the Editor, so the group is closed at the end of the script
    lea xdi, ScriptUndoEditors
    xor ecx, ecx
    .while ecx < SCRIPT_UNDO_MAX
      .if POINTER ptr [xdi + sizeof(POINTER)*xcx] == NULL
        mov [xdi + sizeof(POINTER)*xcx], xbx
        .break
      .endif
      inc ecx
    .endw
  .endif
  xor eax, eax
  ret
EditorBeginUndo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorEndUndo
; Purpose:    Close the undo group started with BeginUndo.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.EndUndo(hEditor)

EditorEndUndo proc uses xbx xdi pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  mov [xbx].$Obj(Editor).dScriptActionGroup, 0
  lea xdi, ScriptUndoEditors
  xor ecx, ecx
  .while ecx < SCRIPT_UNDO_MAX
    .if [xdi + sizeof(POINTER)*xcx] == xbx
      mov POINTER ptr [xdi + sizeof(POINTER)*xcx], NULL
    .endif
    inc ecx
  .endw
  xor eax, eax
  ret
EditorEndUndo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetContentType
; Purpose:    Get the content type of an Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sType = Editor.GetContentType(hEditor)     --"ASM", "RES", "TXT" or "OUT"

EditorGetContentType proc pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov eax, [xax].$Obj(Editor).FileTypeInfo.dContentType
  .if eax == ECT_ASM
    mov xax, $OfsCStrA("ASM")
  .elseif eax == ECT_RES
    mov xax, $OfsCStrA("RES")
  .elseif eax == ECT_OUT
    mov xax, $OfsCStrA("OUT")
  .else
    mov xax, $OfsCStrA("TXT")
  .endif
  invoke lua_pushlstring, pLuaState, xax, 3
  mov eax, 1
  ret
EditorGetContentType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetFileName
; Purpose:    Get the full file name of an Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sFile = Editor.GetFileName(hEditor)        --"" for a new file that was never saved

EditorGetFileName proc uses xbx pLuaState:ptr lua_State
  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
    invoke lua_pushlstring, pLuaState, NULL, 0
  .else
    invoke ScriptPushWide, pLuaState, [xbx].$Obj(Editor).pFullFileName
  .endif
  mov eax, 1
  ret
EditorGetFileName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetSelText
; Purpose:    Get the selected text.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sText = Editor.GetSelText(hEditor)         --"" if nothing is selected

EditorGetSelText proc uses xbx xdi pLuaState:ptr lua_State
  local dFirst:DWORD, dLast:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
  mov xdx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
  .if xcx == NULL || xdx == NULL
    invoke lua_pushlstring, pLuaState, NULL, 0
    mov eax, 1
    ret
  .endif
  m2m dFirst, [xcx].LOCATION.dLineIndex, eax
  m2m dLast, [xdx].LOCATION.dLineIndex, eax
  invoke ScriptLineRangeText, xbx, dFirst, dLast, TRUE
  .if xax == NULL
    invoke luaL_error, pLuaState, addr szOutOfMemory    ;This proc does not return
  .endif
  mov xdi, xax
  invoke ScriptPushWide, pLuaState, xdi
  MemFree xdi
  mov eax, 1
  ret
EditorGetSelText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGetText
; Purpose:    Get the whole text of an Editor.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sText = Editor.GetText(hEditor)            --Lines separated by "\n"

EditorGetText proc uses xbx xdi pLuaState:ptr lua_State
  local dLast:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  .if eax == 0
    invoke lua_pushlstring, pLuaState, NULL, 0
    mov eax, 1
    ret
  .endif
  dec eax
  mov dLast, eax
  invoke ScriptLineRangeText, xbx, 0, dLast, FALSE
  .if xax == NULL
    invoke luaL_error, pLuaState, addr szOutOfMemory    ;This proc does not return
  .endif
  mov xdi, xax
  invoke ScriptPushWide, pLuaState, xdi
  MemFree xdi
  mov eax, 1
  ret
EditorGetText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGotoLine
; Purpose:    Show a line and place the caret on it (like Ctrl+G).
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.GotoLine(hEditor, dLineNumber [, dCharIndex])   --char index 0 based
; Note:       Named EditorGotoLineLua, EditorGotoLine is the procedure of the Application.

EditorGotoLineLua proc uses xbx pLuaState:ptr lua_State
  local dLine:DWORD, dChar:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetLineIndex, pLuaState, xbx, 2, 0
  mov dLine, eax
  invoke luaL_optinteger, pLuaState, 3, 0
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dChar, eax
  invoke EditorGotoLine, xbx, dLine, dChar
  xor eax, eax
  ret
EditorGotoLineLua endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorInsertText
; Purpose:    Insert a text at the caret. A selection is replaced.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.InsertText(hEditor, sText)          --Same as Editor.ReplaceSel

EditorInsertText proc uses xbx xdi pLuaState:ptr lua_State
  local dGroup:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetWide, pLuaState, 2
  mov xdi, xax
  invoke ScriptActionGroup, xbx
  mov dGroup, eax
  invoke ScriptInsertText, xbx, xdi, dGroup
  MemFree xdi
  invoke ScriptRedrawEditor, xbx
  xor eax, eax
  ret
EditorInsertText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorIsDirty
; Purpose:    Check if the Editor content was changed since it was loaded or saved.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bDirty = Editor.IsDirty(hEditor)

EditorIsDirty proc pLuaState:ptr lua_State
  local dDirty:DWORD

  invoke ScriptGetEditor, pLuaState
  mov dDirty, FALSE
  .ifBitSet [xax].$Obj(Editor).dFlags, EDF_DIRTY
    mov dDirty, TRUE
  .endif
  invoke lua_pushboolean, pLuaState, dDirty
  mov eax, 1
  ret
EditorIsDirty endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSetText
; Purpose:    Replace the whole text of an Editor (one undo step).
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SetText(hEditor, sText)

EditorSetText proc uses xbx xdi pLuaState:ptr lua_State
  local dGroup:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke ScriptGetWide, pLuaState, 2
  mov xdi, xax
  invoke ScriptActionGroup, xbx
  mov dGroup, eax
  OCall xbx::Editor.SelectAll
  invoke ScriptInsertText, xbx, xdi, dGroup
  MemFree xdi
  invoke ScriptRedrawEditor, xbx
  xor eax, eax
  ret
EditorSetText endp



; ==================================================================================================
; Script Application bindings, part 2: editors, files, clipboard, output and external commands
; ==================================================================================================

SCRIPT_STOP_FLAG    equ   BIT00                         ;= SEF_SCRIPT_STOP (ADE_ScriptEngine.inc)

SCRIPTENUM struct
  pLuaState         POINTER   ?
  dCount            DWORD     ?
SCRIPTENUM ends

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptEnumEditorProc
; Purpose:    EnumChildWindows callback of Application.GetEditors: add each Editor to the Lua table
;             on top of the stack.
; Arguments:  Arg1: Child window HANDLE.
;             Arg2: -> SCRIPTENUM.
; Return:     eax = TRUE to continue.

ScriptEnumEditorProc proc uses xbx xdi hWnd:HWND, lParam:LPARAM
  mov xdi, lParam
  invoke GetParent, hWnd
  mov xcx, $ObjTmpl(Application).pClientWnd
  .if xax == [xcx].$Obj(ClientWnd).hWnd                 ;Only the MDI children
    invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      .if eax == ADE_EditorID
        inc [xdi].SCRIPTENUM.dCount
        invoke lua_pushinteger, [xdi].SCRIPTENUM.pLuaState, hWnd
        mov eax, [xdi].SCRIPTENUM.dCount
        invoke lua_rawseti, [xdi].SCRIPTENUM.pLuaState, -2, xax
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
ScriptEnumEditorProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationGetEditors
; Purpose:    List the open Editors.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   tEditors = Application.GetEditors()   --{hEditor1, hEditor2, ...}

ApplicationGetEditors proc pLuaState:ptr lua_State
  local EnumInfo:SCRIPTENUM

  invoke lua_createtable, pLuaState, 0, 0
  m2m EnumInfo.pLuaState, pLuaState, xax
  mov EnumInfo.dCount, 0
  mov xax, $ObjTmpl(Application).pClientWnd
  mov xcx, xax
  invoke EnumChildWindows, [xcx].$Obj(ClientWnd).hWnd, offset ScriptEnumEditorProc, addr EnumInfo
  mov eax, 1
  ret
ApplicationGetEditors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptSaveEditorProc
; Purpose:    EnumChildWindows callback of ApplicationSaveAll: save a changed Editor that has a
;             file name, without a question. New (untitled) files and the output pane are skipped.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> DWORD result, set to FALSE if a file could not be saved.
; Return:     eax = TRUE (continue the enumeration).

ScriptSaveEditorProc proc uses xbx hWnd:HWND, lParam:XWORD
  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL && xax != pScriptOutEditor
    mov xbx, xax
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY
        .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
          .if [xbx].$Obj(Editor).pFullFileName != NULL
            OCall xbx::Editor.SaveTo, [xbx].$Obj(Editor).pFullFileName
            .if eax == FALSE
              mov xcx, lParam
              mov DWORD ptr [xcx], FALSE
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
ScriptSaveEditorProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationSaveAll
; Purpose:    Save all changes without questions: changed files that have a name, the projects
;             and the solution. New (untitled) files and an untitled solution are not saved.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bSuccess = Application.SaveAll()

ApplicationSaveAll proc pLuaState:ptr lua_State
  local dOk:DWORD

  mov dOk, TRUE
  mov xax, $ObjTmpl(Application).pClientWnd
  mov xcx, xax
  invoke EnumChildWindows, [xcx].$Obj(ClientWnd).hWnd, offset ScriptSaveEditorProc, addr dOk
  lea xax, $ObjTmpl(Application).SlnMgr
  OCall xax::SolutionManager.IsDirty
  .if eax != FALSE
    lea xax, $ObjTmpl(Application).SlnMgr
    OCall xax::SolutionManager.SolutionSave             ;Projects and solution
    .if eax == FALSE
      mov dOk, FALSE
    .endif
  .endif
  ;A script runs on the UI thread: without this, the saved state (change markers, "*" marks,
  ;  toolbar and menus) would only be painted when the script ends, e.g. after a build.
  invoke RedrawWindow, $ObjTmpl(Application).hWnd, NULL, 0, \
                       RDW_INVALIDATE or RDW_FRAME or RDW_ALLCHILDREN or RDW_UPDATENOW
  invoke lua_pushboolean, pLuaState, dOk
  mov eax, 1
  ret
ApplicationSaveAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationOpenFile
; Purpose:    Open a file in an Editor (or activate it) and optionally go to a line.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   hEditor = Application.OpenFile("C:\\Path\\File.asm" [, dLineNumber [, dCharIndex]])
;             Returns nil if the file can not be opened.

ApplicationOpenFile proc uses xbx xdi pLuaState:ptr lua_State
  local dLine:DWORD, dChar:DWORD

  invoke luaL_optinteger, pLuaState, 2, 0
  mov dLine, eax
  invoke luaL_optinteger, pLuaState, 3, 0
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dChar, eax
  invoke ScriptGetWide, pLuaState, 1
  mov xdi, xax
  OCall $ObjTmpl(Application)::Application.LaunchEditor, xdi, SW_SHOW
  mov xbx, xax
  MemFree xdi
  .if xbx == NULL
    invoke lua_pushnil, pLuaState
  .else
    .if SDWORD ptr dLine > 0
      dec dLine
      invoke EditorGotoLine, xbx, dLine, dChar
    .endif
    invoke lua_pushinteger, pLuaState, [xbx].$Obj(Editor).hWnd
  .endif
  mov eax, 1
  ret
ApplicationOpenFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationGetClipboard
; Purpose:    Get the text of the clipboard.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   sText = Application.GetClipboard()   --"" if the clipboard holds no text

ApplicationGetClipboard proc uses xbx xdi pLuaState:ptr lua_State
  xor edi, edi                                          ;TRUE once a string was pushed
  invoke OpenClipboard, $ObjTmpl(Application).hWnd
  .if eax != FALSE
    invoke GetClipboardData, CF_UNICODETEXT
    .if xax != NULL
      mov xbx, xax
      invoke GlobalLock, xbx
      .if xax != NULL
        invoke ScriptPushWide, pLuaState, xax
        inc edi
        invoke GlobalUnlock, xbx
      .endif
    .endif
    invoke CloseClipboard
  .endif
  .if edi == 0
    invoke lua_pushlstring, pLuaState, NULL, 0
  .endif
  mov eax, 1
  ret
ApplicationGetClipboard endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationSetClipboard
; Purpose:    Put a text on the clipboard.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   bSuccess = Application.SetClipboard(sText)

ApplicationSetClipboard proc uses xbx xdi xsi pLuaState:ptr lua_State
  local dResult:DWORD

  mov dResult, FALSE
  invoke ScriptGetWide, pLuaState, 1
  mov xsi, xax
  invoke StrLength, xsi
  lea eax, [2*eax + 2]                                  ;Bytes incl. ZTC
  mov edi, eax
  invoke GlobalAlloc, GMEM_MOVEABLE, edi
  .if xax != NULL
    mov xbx, xax
    invoke GlobalLock, xbx
    .if xax != NULL
      invoke MemClone, xax, xsi, edi
      invoke GlobalUnlock, xbx
      invoke OpenClipboard, $ObjTmpl(Application).hWnd
      .if eax != FALSE
        invoke EmptyClipboard
        invoke SetClipboardData, CF_UNICODETEXT, xbx
        .if xax != NULL
          mov dResult, TRUE                             ;The clipboard owns the memory now
          xor ebx, ebx
        .endif
        invoke CloseClipboard
      .endif
    .endif
    .if xbx != NULL
      invoke GlobalFree, xbx
    .endif
  .endif
  MemFree xsi
  invoke lua_pushboolean, pLuaState, dResult
  mov eax, 1
  ret
ApplicationSetClipboard endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputPath
; Purpose:    Get the file of the output pane (OutputLocation of [Application] in ADE.ini):
;             Project:  <Project>.adeout next to the .adeprj of the current project
;             Solution: <Solution>.adeout next to the .adesln
;             Temp:     %TEMP%\ADE_Output.adeout (also without a saved solution or project)
;             A file set by Application.SetOutputFile is used instead, until another one is set.
; Arguments:  Arg1: -> Buffer (MAX_PATH WIDE chars).
; Return:     Nothing.

ScriptOutputPath proc uses xbx xdi xsi pBuffer:POINTER
  local dLocation:DWORD

  mov xdi, pBuffer
  mov CHRW ptr [xdi], 0
  ;A file set by a script (Application.SetOutputFile) has priority
  .if cScriptOutOverride != 0
    invoke StrCCopy, xdi, offset cScriptOutOverride, MAX_PATH - 1
    ret
  .endif
  lea xsi, $ObjTmpl(Application).SlnMgr
  m2m dLocation, $ObjTmpl(Application).dOutputLocation, eax
  .ifBitClr [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    xor ebx, ebx
    .if dLocation == OUTLOC_PROJECT
      OCall xsi::SolutionManager.GetCaretProject
      mov xbx, xax
    .endif
    .if xbx == 0 && dLocation != OUTLOC_TEMP
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
      mov xbx, xax                                      ;No project => solution
    .endif
    .if xbx != 0
      OCall xsi::SolutionManager.GetItemData, xbx
      .if xax != NULL
        mov xax, [xax].PROJECTITEM.pFileName            ;Full name of the .adeprj or .adesln
        .if xax != NULL
          invoke StrCCopy, xdi, xax, MAX_PATH - 8
          ;Replace the extension
          invoke StrRScan, xdi, '.'
          mov xbx, xax
          invoke StrRScan, xdi, '\'
          .if xbx != NULL && xbx > xax
            mov CHRW ptr [xbx], 0
          .endif
          invoke StrCat, xdi, $OfsCStrW(".adeout")
          ret
        .endif
      .endif
    .endif
  .endif
  invoke GetTempPathW, MAX_PATH - 20, xdi
  invoke StrCat, xdi, $OfsCStrW("ADE_Output.adeout")
  ret
ScriptOutputPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptChangeMarks
; Purpose:    Set the change markers (selection bar) of a range of Editor lines.
; Arguments:  Arg1: -> Editor.
;             Arg2: First line index.
;             Arg3: Last line index (-1 = last line).
;             Arg4: CHM_NONE, CHM_CHANGED (yellow) or CHM_SAVED (green).
; Return:     Nothing.

CHM_NONE            equ   0
CHM_CHANGED         equ   1
CHM_SAVED           equ   2

ScriptChangeMarks proc uses xbx xdi pEditor:POINTER, dFirst:DWORD, dLast:DWORD, dState:DWORD
  local dIndex:DWORD, dSet:DWORD

  mov xbx, pEditor
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  .if eax == 0
    ret
  .endif
  dec eax
  .if dLast > eax                                       ;Also -1
    mov dLast, eax
  .endif
  mov dSet, 0
  .if dState == CHM_CHANGED
    mov dSet, ELF_DIRTY_LINE_CURR
  .elseif dState == CHM_SAVED
    mov dSet, ELF_DIRTY_LINE_CURR or ELF_SAVED_LINE_CURR
  .endif
  m2m dIndex, dFirst, eax
  .while TRUE
    mov eax, dIndex
    .break .if eax > dLast
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    .if xax != NULL
      mov ecx, [xax].$Obj(EditorLine).dFlags
      and ecx, not ELF_CHANGE_MASK
      or ecx, dSet
      mov [xax].$Obj(EditorLine).dFlags, ecx
    .endif
    inc dIndex
  .endw
  invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  ret
ScriptChangeMarks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputFlush
; Purpose:    Save the output pane to its file if the output changed (end of a script, before the
;             output pane changes its file). The output is kept for the next start of ADE.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputFlush proc uses xbx
  .if dScriptOutWritten != FALSE && hScriptOutWnd != 0
    mov dScriptOutWritten, FALSE
    invoke IsWindow, hScriptOutWnd
    .if eax != FALSE
      invoke SendMessage, hScriptOutWnd, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL && xax == pScriptOutEditor
        mov xbx, xax
        .if [xbx].$Obj(Editor).pFullFileName != NULL
          BitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY   ;SaveTo only writes a changed Editor
          OCall xbx::Editor.SaveTo, [xbx].$Obj(Editor).pFullFileName
          BitClr [xbx].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING
          invoke ScriptChangeMarks, xbx, 0, -1, CHM_NONE  ;The output is complete: no markers
        .endif
      .endif
    .endif
  .endif
  invoke AppOutputTbRequest                             ;Nothing left to save
  ret
ScriptOutputFlush endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputEditor
; Purpose:    Get the Editor of the script output (see ScriptOutputPath), open it if necessary.
;             If the file changes (other solution or project), the previous output pane is saved
;             and closed.
; Arguments:  None.
; Return:     xax -> Editor or NULL.

ScriptOutputEditor proc uses xbx
  local cPath[MAX_PATH]:CHRW

  invoke ScriptOutputPath, addr cPath

  ;Cached Editor: still the same window, object and file?
  .if hScriptOutWnd != 0
    invoke IsWindow, hScriptOutWnd
    .if eax != FALSE
      invoke SendMessage, hScriptOutWnd, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL && xax == pScriptOutEditor
        mov xbx, xax
        invoke StrIComp, addr cPath, offset cScriptOutPath
        .if eax == 0
          mov xax, xbx
          ret
        .endif
        ;Another file: save and close the previous output pane. Its frame state does not
        ;  belong to the new file.
        mov pScriptOutState, NULL
        invoke ScriptOutputFlush
        BitClr [xbx].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING   ;No question
        invoke SendMessage, hScriptOutWnd, WM_CLOSE, 0, 0
      .endif
    .endif
    mov hScriptOutWnd, 0
    mov pScriptOutEditor, NULL
    mov dScriptOutGroup, 0
    mov dScriptOutWritten, FALSE
  .endif

  ;An output pane of an older ADE (ADE_Output.txt, content type TXT) is closed
  invoke GetTempPathW, lengthof cPath - 20, addr cPath
  invoke StrCat, addr cPath, $OfsCStrW("ADE_Output.txt")
  OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
  .if xax != NULL
    BitClr [xax].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING   ;No question
    invoke SendMessage, [xax].$Obj(Editor).hWnd, WM_CLOSE, 0, 0
  .endif
  invoke DeleteFileW, addr cPath

  invoke ScriptOutputPath, addr cPath
  ;The file must exist to be opened. An existing file keeps the output of the last run.
  ;  The file is hidden, also an existing one of an older ADE.
  invoke CreateFileW, addr cPath, GENERIC_WRITE, FILE_SHARE_READ or FILE_SHARE_WRITE, NULL, \
                      OPEN_ALWAYS, FILE_ATTRIBUTE_HIDDEN, NULL
  .if xax != INVALID_HANDLE_VALUE
    invoke CloseHandle, xax
  .endif
  invoke GetFileAttributesW, addr cPath
  .if eax != INVALID_FILE_ATTRIBUTES
    .ifBitClr eax, FILE_ATTRIBUTE_HIDDEN
      or eax, FILE_ATTRIBUTE_HIDDEN
      and eax, not FILE_ATTRIBUTE_NORMAL
      invoke SetFileAttributesW, addr cPath, eax
    .endif
  .endif
  OCall $ObjTmpl(Application)::Application.LaunchEditor, addr cPath, SW_SHOWNOACTIVATE
  .if xax != NULL
    mov pScriptOutEditor, xax
    m2m hScriptOutWnd, [xax].$Obj(Editor).hWnd, xcx
    mov dScriptOutGroup, 0
    invoke StrCCopy, offset cScriptOutPath, addr cPath, MAX_PATH - 1
    invoke AppOutputTbRequest                           ;Pane opened
    .if pScriptOutState != NULL                         ;Reopened: error/warning frame again
      invoke ScriptOutputSetState, pScriptOutState
    .endif
    mov xax, pScriptOutEditor
  .endif
  ret
ScriptOutputEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputShow
; Purpose:    Window > Output: show the output pane. It is opened with its current file (last
;             Application.SetOutputFile or OutputLocation of ADE.ini) if it is closed, restored if
;             it is minimized and activated.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputShow proc uses xbx
  invoke ScriptOutputEditor
  .if xax != NULL
    mov xbx, [xax].$Obj(Editor).hWnd
    invoke IsIconic, xbx
    .if eax != FALSE
      invoke ShowWindow, xbx, SW_RESTORE
    .endif
    mov xax, $ObjTmpl(Application).pClientWnd
    invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, xbx, 0
  .endif
  ret
ScriptOutputShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputIsOpen
; Purpose:    Check if the output pane is open (View > Output pane check mark).
; Arguments:  None.
; Return:     eax = TRUE if open, otherwise FALSE.

ScriptOutputIsOpen proc
  .if hScriptOutWnd != 0
    invoke IsWindow, hScriptOutWnd
    .if eax != FALSE
      invoke SendMessage, hScriptOutWnd, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL && xax == pScriptOutEditor
        mov eax, TRUE
        ret
      .endif
    .endif
  .endif
  xor eax, eax
  ret
ScriptOutputIsOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputToggle
; Purpose:    View > Output pane: close the output pane if it is open (its content is saved to its
;             file first), otherwise open and show it.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputToggle proc
  invoke ScriptOutputIsOpen
  .if eax != FALSE
    mov dScriptOutWritten, TRUE                         ;Save also a content changed by the user
    invoke ScriptOutputFlush
    mov xax, pScriptOutEditor
    BitClr [xax].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING   ;No question
    invoke SendMessage, hScriptOutWnd, WM_CLOSE, 0, 0
    mov hScriptOutWnd, 0
    mov pScriptOutEditor, NULL
    mov dScriptOutGroup, 0
    invoke AppOutputTbRequest                           ;Pane closed
  .else
    invoke ScriptOutputShow
  .endif
  ret
ScriptOutputToggle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputClear
; Purpose:    Clear the output pane (Application.OutputClear, Output toolbar). The pane is opened if
;             necessary, the frame becomes normal again.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputClear proc uses xbx
  local dGroup:DWORD, cEmpty:CHRW

  invoke ScriptOutputEditor
  .if xax != NULL
    mov xbx, xax
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup
    mov dGroup, eax
    OCall xbx::Editor.SelectAll
    mov cEmpty, 0
    invoke ScriptInsertText, xbx, addr cEmpty, dGroup
    BitClr [xbx].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING
    mov dScriptOutGroup, 0                              ;Following output: a new Undo group
    mov dScriptOutWritten, TRUE
    invoke ScriptOutputSetState, NULL                   ;New output: normal frame
    invoke ScriptRedrawEditor, xbx
    invoke AppOutputTbRequest                           ;Empty, but not saved yet
  .endif
  ret
ScriptOutputClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputSave
; Purpose:    Save the open output pane to its file (Output toolbar), also after changes made by
;             the user. A closed pane was already saved when it was closed.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputSave proc
  invoke ScriptOutputIsOpen
  .if eax != FALSE
    mov dScriptOutWritten, TRUE
    invoke ScriptOutputFlush
  .endif
  ret
ScriptOutputSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputTbUpdate
; Purpose:    Enable the Clear and Save buttons of the Output toolbar (Application.OnOutputTb).
;             Clear: the output pane is open and not empty.
;             Save:  the output pane is open and has changes that are not saved to its file (output
;                    of a running script or changes made by the user).
;             Both need a solution or project, since the file is stored next to it.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputTbUpdate proc uses xbx
  local dCanClear:DWORD, dCanSave:DWORD

  xor eax, eax
  mov dCanClear, eax
  mov dCanSave, eax
  lea xbx, $ObjTmpl(Application).SlnMgr
  .ifBitClr [xbx].$Obj(SolutionManager).dFlags, SMF_EMPTY
    invoke ScriptOutputIsOpen
    .if eax != FALSE
      mov xbx, pScriptOutEditor
      mov eax, [xbx].$Obj(Editor).Lines.dCount
      .if eax > 1
        mov dCanClear, TRUE
      .elseif eax == 1
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, 0
        .if xax != NULL
          .if [xax].$Obj(EditorLine).dLength != 0
            mov dCanClear, TRUE
          .endif
        .endif
      .endif
      .if dScriptOutWritten != FALSE
        mov dCanSave, TRUE
      .else
        test [xbx].$Obj(Editor).dFlags, EDF_DIRTY
        .if !ZERO?
          mov dCanSave, TRUE
        .endif
      .endif
    .endif
  .endif
  invoke SendMessage, $ObjTmpl(Application).TbOutput.hWnd, TB_ENABLEBUTTON, IDM_OUTPUT_CLEAR, dCanClear
  invoke SendMessage, $ObjTmpl(Application).TbOutput.hWnd, TB_ENABLEBUTTON, IDM_OUTPUT_SAVE, dCanSave
  ret
ScriptOutputTbUpdate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputSetState
; Purpose:    Set the frame of the output pane: error, warning or normal (NC themes).
; Arguments:  Arg1: -> NC_THEME (NCErrorTheme, NCWarningTheme) or NULL = normal frame.
; Return:     Nothing.

ScriptOutputSetState proc uses xbx pTheme:POINTER
  local cPath[MAX_PATH]:CHRW

  m2m pScriptOutState, pTheme, xax                      ;Kept for a reopened pane (ScriptOutputEditor)
  ;A pane opened by the workspace is not cached yet: look for the Editor of the output file
  xor eax, eax
  .if hScriptOutWnd != 0
    invoke IsWindow, hScriptOutWnd
  .endif
  .if eax == FALSE
    invoke ScriptOutputPath, addr cPath
    OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
    .if xax == NULL
      ret                                               ;Applied when the pane is opened
    .endif
    mov pScriptOutEditor, xax
    m2m hScriptOutWnd, [xax].$Obj(Editor).hWnd, xcx
    mov dScriptOutGroup, 0
    invoke StrCCopy, offset cScriptOutPath, addr cPath, MAX_PATH - 1
  .endif
  invoke SendMessage, hScriptOutWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax == NULL || xax != pScriptOutEditor
    ret
  .endif
  mov xbx, xax
  mov xax, pTheme
  .if xax == [xbx].$Obj(Editor).pNcTheme
    ret                                                 ;No change
  .endif
  mov [xbx].$Obj(Editor).pNcTheme, xax
  .if xax == NULL
    lea xax, NcMdiChildTheme
  .endif
  invoke AdeNcTheme, xax                                ;High contrast: NULL (ADE_Contrast.inc)
  OCall xbx::Editor.SetNCTheme, xax
  invoke AppFrameThemeRequest                           ;Maximized output pane: frame too
  ret
ScriptOutputSetState endp

; --------------------------------------------------------------------------------------------------
; Procedures: ScriptOutputGetStateCode, ScriptOutputSetStateCode
; Purpose:    Frame state of the output pane as a number for the workspace:
;             0 = normal, 1 = warning, 2 = error.
; Arguments:  ScriptOutputSetStateCode: Arg1: State code.
; Return:     ScriptOutputGetStateCode: eax = State code.

ScriptOutputGetStateCode proc
  mov xax, pScriptOutState
  lea xcx, NCErrorTheme
  lea xdx, NCWarningTheme
  .if xax == xcx
    mov eax, 2
  .elseif xax == xdx
    mov eax, 1
  .else
    xor eax, eax
  .endif
  ret
ScriptOutputGetStateCode endp

ScriptOutputSetStateCode proc dCode:DWORD
  .if dCode == 2
    invoke ScriptOutputSetState, offset NCErrorTheme
  .elseif dCode == 1
    invoke ScriptOutputSetState, offset NCWarningTheme
  .else
    invoke ScriptOutputSetState, NULL
  .endif
  ret
ScriptOutputSetStateCode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputEnd
; Purpose:    Called when a script ends: the output is saved to its file and the next script
;             output starts a new Undo group. If the script wrote to the output pane, the pane is
;             activated and gets the keyboard focus.
; Arguments:  None.
; Return:     Nothing.

ScriptOutputEnd proc
  invoke ScriptOutputFlush
  mov dScriptOutGroup, 0
  .if dScriptOutRun != FALSE
    mov dScriptOutRun, FALSE
    invoke ScriptOutputIsOpen
    .if eax != FALSE
      invoke ScriptOutputShow                           ;Restore and activate
      invoke SetFocus, hScriptOutWnd
    .endif
  .endif
  ret
ScriptOutputEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptAppendCrLf
; Purpose:    Return a copy of a WIDE string with CR LF appended.
; Arguments:  Arg1: -> WIDE string.
; Return:     xax -> New string (MemFree) or NULL if out of memory.

ScriptAppendCrLf proc uses xbx xdi pTextW:PSTRINGW
  invoke StrLengthW, pTextW
  mov ebx, eax
  lea eax, [eax*sizeof(CHRW) + 3*sizeof(CHRW)]
  MemAlloc eax
  .if xax != NULL
    mov xdi, xax
    lea eax, [ebx*sizeof(CHRW)]
    invoke MemClone, xdi, pTextW, eax                   ;Bytes
    lea xcx, [xdi + sizeof(CHRW)*xbx]
    mov CHRW ptr [xcx], CR
    mov CHRW ptr [xcx + sizeof(CHRW)], LF
    mov CHRW ptr [xcx + 2*sizeof(CHRW)], 0
    mov xax, xdi
  .endif
  ret
ScriptAppendCrLf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptOutputText
; Purpose:    Append a text to the output Editor. It stays "unchanged", closing it asks nothing.
; Arguments:  Arg1: -> lua_State
;             Arg2: TRUE to append a line break.
; Return:     Nothing.

ScriptOutputText proc uses xbx xdi pLuaState:ptr lua_State, dNewLine:DWORD
  local dLast:DWORD, dGroup:DWORD

  invoke ScriptGetWide, pLuaState, 1
  mov xdi, xax
  invoke ScriptOutputEditor
  .if xax != NULL
    mov xbx, xax
    OCall xbx::Editor.SelectionResetAll
    mov eax, [xbx].$Obj(Editor).Lines.dCount
    .if eax != 0
      dec eax
      mov dLast, eax
      invoke EditorGotoLine, xbx, dLast, -1             ;End of the last line (limited)
    .endif
    ;All output of a script run is one Undo group (fewer and cheaper Undo records)
    .if dScriptOutGroup == 0
      OCall [xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup
      mov dScriptOutGroup, eax
    .endif
    m2m dGroup, dScriptOutGroup, eax
    .if dNewLine != FALSE
      invoke ScriptAppendCrLf, xdi                      ;Text and line break in one insert
      .if xax != NULL
        xchg xdi, xax                                   ;MemFree changes xax (its return value)
        MemFree xax                                     ;The text without the line break
        invoke ScriptInsertText, xbx, xdi, dGroup
      .else
        invoke ScriptInsertText, xbx, xdi, dGroup
        invoke ScriptInsertText, xbx, $OfsCStrW(CR, LF), dGroup
      .endif
    .else
      invoke ScriptInsertText, xbx, xdi, dGroup
    .endif
    mov dScriptOutWritten, TRUE                         ;Saved at the end of the script
    mov dScriptOutRun, TRUE                             ;Shown and focused at the end of the script
    BitClr [xbx].$Obj(Editor).dFlags, EDF_DIRTY or EDF_BACKUP_PENDING
    invoke AppOutputTbRequest                           ;Not empty, not saved (handled once)
    ;A script runs on the UI thread: streamed text would only show at its end. The Editor is
    ;  painted at once at most every 50 ms, the rest is painted when the script returns.
    invoke GetTickCount
    mov ecx, eax
    sub ecx, dScriptOutTick
    .if ecx >= 50
      mov dScriptOutTick, eax
      invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, \
                           RDW_ALLCHILDREN or RDW_INVALIDATE or RDW_UPDATENOW
    .else
      invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
    .endif
  .endif
  MemFree xdi
  ret
ScriptOutputText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationOutput / ApplicationOutputLn / ApplicationOutputClear
; Purpose:    Write to the output Editor (ADE_Output.adeout in the temporary folder).
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.Output("Text")
;             Application.OutputLn("Text with line break")
;             Application.OutputClear()

ApplicationOutput proc pLuaState:ptr lua_State
  invoke ScriptOutputText, pLuaState, FALSE
  xor eax, eax
  ret
ApplicationOutput endp

ApplicationOutputLn proc pLuaState:ptr lua_State
  invoke ScriptOutputText, pLuaState, TRUE
  xor eax, eax
  ret
ApplicationOutputLn endp

ApplicationOutputClear proc pLuaState:ptr lua_State
  ANNOTATION use:pLuaState
  invoke ScriptOutputClear
  mov dScriptOutRun, TRUE                               ;Shown and focused at the end of the script
  xor eax, eax
  ret
ApplicationOutputClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationOutputState
; Purpose:    Set the frame of the output pane (NC theme): "error", "warning" or "ok" (normal).
;             The frame is kept until the next call or Application.OutputClear.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.OutputState("error" | "warning" | "ok")

ApplicationOutputState proc uses xbx pLuaState:ptr lua_State
  invoke luaL_optlstring, pLuaState, 1, $OfsCStrA("ok"), NULL
  mov xbx, xax
  invoke ScriptOutputEditor                             ;Opened if necessary
  invoke StrICompA, xbx, $OfsCStrA("error")
  .if eax == 0
    invoke ScriptOutputSetState, offset NCErrorTheme
  .else
    invoke StrICompA, xbx, $OfsCStrA("warning")
    .if eax == 0
      invoke ScriptOutputSetState, offset NCWarningTheme
    .else
      invoke ScriptOutputSetState, NULL
    .endif
  .endif
  xor eax, eax
  ret
ApplicationOutputState endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationSetOutputFile
; Purpose:    Set the file of the output pane (e.g. "<Project>.adeout" of the project being built).
;             It is used by the following output, also of other scripts, until another file is
;             set. nil or "" => OutputLocation of ADE.ini again. The previous output pane is saved
;             and closed when the next output goes to another file.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Application.SetOutputFile("C:\\Projects\\App\\App.adeout" | nil)

ApplicationSetOutputFile proc uses xbx pLuaState:ptr lua_State
  mov cScriptOutOverride, 0
  invoke lua_type, pLuaState, 1
  .if eax == LUA_TSTRING
    invoke ScriptGetWide, pLuaState, 1
    mov xbx, xax
    .if xbx != NULL
      invoke StrCCopy, offset cScriptOutOverride, xbx, MAX_PATH - 1
      MemFree xbx
    .endif
  .endif
  xor eax, eax
  ret
ApplicationSetOutputFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorSetChangeMarks
; Purpose:    Set the change markers of the selection bar.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   Editor.SetChangeMarks(hEditor, "none" | "changed" | "saved" [, dFirstLine [, dLastLine]])
;             Without lines: all lines. Line numbers are 1 based, dLastLine defaults to dFirstLine.
;             "changed" = yellow, "saved" = green (colors: ChangeColors of ADE.ini).

EditorSetChangeMarks proc uses xbx xdi pLuaState:ptr lua_State
  local dFirst:DWORD, dLast:DWORD, dState:DWORD

  invoke ScriptGetEditor, pLuaState
  mov xbx, xax
  invoke luaL_checklstring, pLuaState, 2, NULL
  mov xdi, xax
  mov dState, CHM_NONE
  invoke StrICompA, xdi, $OfsCStrA("changed")
  .if eax == 0
    mov dState, CHM_CHANGED
  .else
    invoke StrICompA, xdi, $OfsCStrA("saved")
    .if eax == 0
      mov dState, CHM_SAVED
    .endif
  .endif
  mov dFirst, 0
  mov dLast, -1
  invoke lua_type, pLuaState, 3
  .if eax == LUA_TNUMBER
    invoke luaL_checkinteger, pLuaState, 3
    .if SDWORD ptr eax > 0
      dec eax
    .else
      xor eax, eax
    .endif
    mov dFirst, eax
    mov dLast, eax
    invoke lua_type, pLuaState, 4
    .if eax == LUA_TNUMBER
      invoke luaL_checkinteger, pLuaState, 4
      .if SDWORD ptr eax > 0
        dec eax
        .if eax < dFirst
          mov eax, dFirst
        .endif
        mov dLast, eax
      .endif
    .endif
  .endif
  invoke ScriptChangeMarks, xbx, dFirst, dLast, dState
  xor eax, eax
  ret
EditorSetChangeMarks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationRunCommand
; Purpose:    Run a command line (through cmd.exe, without a window) and capture its output.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   dExitCode, sOutput, bAborted = Application.RunCommand("Make.cmd NOPAUSE" [, "C:\\Dir" [, dTimeoutMs]])
;             stdout and stderr are both captured, decoded from the OEM code page. dExitCode is -1
;             if the command could not be started, on timeout or if the script was stopped.
;             Esc (ADE in the foreground) aborts the command: the command and all processes it
;             started are ended (job object), dExitCode is -1 and bAborted is true.

ApplicationRunCommand proc uses xbx xdi xsi pLuaState:ptr lua_State
  local SA:SECURITY_ATTRIBUTES, SUI:STARTUPINFOW, ProcInfo:PROCESS_INFORMATION
  local hRead:HANDLE, hWrite:HANDLE, pCmdW:POINTER, pDirW:POINTER, pLine:POINTER
  local pOut:POINTER, dOutSize:DWORD, dOutUsed:DWORD, dAvail:DWORD, dRead:DWORD
  local dExit:DWORD, dTimeout:DWORD, dStart:DWORD, dChars:DWORD, pWide:POINTER
  local cComSpec[MAX_PATH]:CHRW, dStopNow:DWORD, hJob:HANDLE, dAborted:DWORD
  local JobLimit:JOBOBJECT_BASIC_LIMIT_INFORMATION

  ;Arguments
  invoke ScriptGetWide, pLuaState, 1
  mov pCmdW, xax
  mov pDirW, NULL
  invoke lua_type, pLuaState, 2
  .if SDWORD ptr eax > 0                                ;Not none or nil
    invoke ScriptGetWide, pLuaState, 2
    mov pDirW, xax
  .endif
  invoke luaL_optinteger, pLuaState, 3, 0
  mov dTimeout, eax                                     ;0 = no timeout
  mov dExit, -1
  mov hJob, 0
  mov dAborted, FALSE
  invoke FindAbortStart                                 ;Esc aborts the command
  mov pOut, NULL
  mov dOutUsed, 0

  ;"cmd.exe /D /S /C "<command>""
  invoke GetEnvironmentVariableW, $OfsCStrW("ComSpec"), addr cComSpec, lengthof cComSpec
  .if eax == 0 || eax >= lengthof cComSpec
    invoke StrCopy, addr cComSpec, $OfsCStrW("cmd.exe")
  .endif
  invoke StrLength, pCmdW
  add eax, MAX_PATH + 32
  shl eax, 1
  MemAlloc eax
  mov pLine, xax
  .if xax == NULL
    jmp @@Done
  .endif
  invoke StrCopy, pLine, $OfsCStrW('"')
  invoke StrCat, pLine, addr cComSpec
  invoke StrCat, pLine, $OfsCStrW('" /D /S /C "')
  invoke StrCat, pLine, pCmdW
  invoke StrCat, pLine, $OfsCStrW('"')

  ;Pipe for stdout and stderr
  mov SA.nLength, sizeof(SECURITY_ATTRIBUTES)
  mov SA.lpSecurityDescriptor, NULL
  mov SA.bInheritHandle, TRUE
  invoke CreatePipe, addr hRead, addr hWrite, addr SA, 0
  .if eax == FALSE
    jmp @@Done
  .endif
  invoke SetHandleInformation, hRead, HANDLE_FLAG_INHERIT, 0   ;Only the write end is inherited

  invoke MemZero, addr SUI, sizeof(STARTUPINFOW)
  mov SUI.cb, sizeof(STARTUPINFOW)
  ;STARTF_FORCEOFFFEEDBACK: no "app starting" cursor (arrow with busy circle) for the tool
  mov SUI.dwFlags, STARTF_USESTDHANDLES or STARTF_USESHOWWINDOW or STARTF_FORCEOFFFEEDBACK
  mov SUI.wShowWindow, SW_HIDE
  invoke GetStdHandle, STD_INPUT_HANDLE
  mov SUI.hStdInput, xax
  m2m SUI.hStdOutput, hWrite, xax
  m2m SUI.hStdError, hWrite, xax
  ;The process starts suspended and is put into a job object first, so that an abort can end
  ;  the whole process tree (cmd.exe => assembler, linker, ...). No KILL_ON_JOB_CLOSE: programs
  ;  the command starts on purpose (e.g. "start MyApp.exe") keep running when it ends.
  invoke CreateProcessW, NULL, pLine, NULL, NULL, TRUE, CREATE_NO_WINDOW or CREATE_SUSPENDED, \
                         NULL, pDirW, addr SUI, addr ProcInfo
  mov ebx, eax
  invoke CloseHandle, hWrite                            ;Else ReadFile never sees the end
  .if ebx == FALSE
    invoke CloseHandle, hRead
    jmp @@Done
  .endif
  invoke CreateJobObjectW, NULL, NULL
  mov hJob, xax
  .if xax != 0
    ;Processes of the job may leave it on request (CREATE_BREAKAWAY_FROM_JOB). Otherwise such a
    ;  CreateProcess fails, e.g. a program started with "start" that opens the Debug Center
    ;  (DbgOpenWnd). The others stay in the job and are ended by an abort.
    invoke MemZero, addr JobLimit, sizeof(JOBOBJECT_BASIC_LIMIT_INFORMATION)
    mov JobLimit.LimitFlags, JOB_OBJECT_LIMIT_BREAKAWAY_OK
    invoke SetInformationJobObject, hJob, JobObjectBasicLimitInformation, addr JobLimit, \
                                    sizeof(JOBOBJECT_BASIC_LIMIT_INFORMATION)
    invoke AssignProcessToJobObject, hJob, ProcInfo.hProcess
    .if eax == FALSE
      invoke CloseHandle, hJob                          ;Not possible => TerminateProcess only
      mov hJob, 0
    .endif
  .endif
  invoke ResumeThread, ProcInfo.hThread

  ;Read until the process ends and the pipe is empty
  mov dOutSize, 4096
  MemAlloc 4096
  mov pOut, xax
  invoke GetTickCount
  mov dStart, eax
  .while TRUE
    mov dAvail, 0
    invoke PeekNamedPipe, hRead, NULL, 0, NULL, addr dAvail, NULL
    mov ebx, eax                                        ;FALSE: pipe closed (process ended)
    .if dAvail != 0
      .break .if pOut == NULL                           ;Out of memory
      ;Grow the buffer
      mov eax, dOutUsed
      add eax, dAvail
      .if eax > dOutSize
        add eax, 4096
        mov dOutSize, eax
        MemReAlloc pOut, eax
        .if xax == NULL
          .break
        .endif
        mov pOut, xax
      .endif
      mov edi, dOutUsed
      add xdi, pOut
      invoke ReadFile, hRead, xdi, dAvail, addr dRead, NULL
      mov eax, dRead
      add dOutUsed, eax
      invoke FindAbortCheck                             ;Also while output streams in
      .continue .if eax == FALSE
    .endif
    .break .if ebx == FALSE
    invoke WaitForSingleObject, ProcInfo.hProcess, 20
    .if eax == WAIT_OBJECT_0
      ;Ended: one more round empties the pipe, then PeekNamedPipe fails
      mov dAvail, 0
      invoke PeekNamedPipe, hRead, NULL, 0, NULL, addr dAvail, NULL
      .break .if dAvail == 0
      .continue
    .endif
    ;Stop button, Esc or timeout => end the process
    mov eax, $ObjTmpl(Application).ScriptHost.dFlags
    and eax, SCRIPT_STOP_FLAG
    mov dStopNow, eax
    invoke FindAbortCheck
    .if eax != FALSE
      mov dAborted, TRUE
      mov dStopNow, TRUE
    .endif
    .if dTimeout != 0
      invoke GetTickCount
      sub eax, dStart
      .if eax > dTimeout
        mov dStopNow, TRUE
      .endif
    .endif
    .if dStopNow != 0
      .if hJob != 0
        invoke TerminateJobObject, hJob, -1             ;The whole process tree
      .else
        invoke TerminateProcess, ProcInfo.hProcess, -1
      .endif
      invoke WaitForSingleObject, ProcInfo.hProcess, 1000
      .break
    .endif
  .endw
  invoke GetExitCodeProcess, ProcInfo.hProcess, addr dRead
  .if eax != FALSE && dRead != STILL_ACTIVE
    m2m dExit, dRead, eax
  .endif
  .if dAborted != FALSE
    mov dExit, -1
  .endif
  invoke CloseHandle, ProcInfo.hThread
  invoke CloseHandle, ProcInfo.hProcess
  invoke CloseHandle, hRead
  .if hJob != 0
    invoke CloseHandle, hJob
  .endif

@@Done:
if TARGET_BITNESS eq 32
  mov eax, dExit
else
  movsxd rax, dExit
endif
  invoke lua_pushinteger, pLuaState, xax
  ;Output: OEM code page => WIDE => UTF-8
  .if pOut != NULL && dOutUsed != 0
    invoke MultiByteToWideChar, CP_OEMCP, 0, pOut, dOutUsed, NULL, 0
    mov dChars, eax
    inc eax
    shl eax, 1
    MemAlloc eax
    mov pWide, xax
    .if xax != NULL
      invoke MultiByteToWideChar, CP_OEMCP, 0, pOut, dOutUsed, pWide, dChars
      mov ecx, eax
      mov xax, pWide
      mov CHRW ptr [xax + sizeof(CHRW)*xcx], 0
      invoke ScriptPushWide, pLuaState, pWide
      MemFree pWide
    .else
      invoke lua_pushlstring, pLuaState, NULL, 0
    .endif
  .else
    invoke lua_pushlstring, pLuaState, NULL, 0
  .endif
  .if pOut != NULL
    MemFree pOut
  .endif
  .if pLine != NULL
    MemFree pLine
  .endif
  .if pDirW != NULL
    MemFree pDirW
  .endif
  MemFree pCmdW
  invoke lua_pushboolean, pLuaState, dAborted
  mov eax, 3
  ret
ApplicationRunCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScriptTreeFiles
; Purpose:    Add the full names of the file items of a branch to the Lua table on top of the
;             stack (recursive).
; Arguments:  Arg1: -> lua_State
;             Arg2: TreeView HANDLE.
;             Arg3: HTREEITEM of the branch (TVI_ROOT = whole tree).
;             Arg4: -> DWORD counter.
; Return:     Nothing.

ScriptTreeFiles proc uses xbx xdi pLuaState:ptr lua_State, hTView:HWND, hParent:HTREEITEM, pCount:POINTER
  local Item:TVITEM

  .if hParent == TVI_ROOT
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .else
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .endif
  .while xax != 0
    mov xbx, xax
    mov Item.hItem, xbx
    mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
    mov Item.lParam, 0
    invoke SendMessage, hTView, TVM_GETITEM, 0, addr Item
    mov xcx, Item.lParam
    .if xcx != NULL && [xcx].PROJECTITEM.dType == PIT_FILE
      lea xax, $ObjTmpl(Application).SlnMgr
      OCall xax::SolutionManager.GetItemFullFileName, xbx
      .if xax != NULL
        mov xdi, xax
        invoke ScriptPushWide, pLuaState, xdi
        invoke StrDispose, xdi
        mov xcx, pCount
        inc DWORD ptr [xcx]
        mov eax, [xcx]
        invoke lua_rawseti, pLuaState, -2, xax
      .endif
    .endif
    invoke ScriptTreeFiles, pLuaState, hTView, xbx, pCount
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  ret
ScriptTreeFiles endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApplicationGetSolutionFiles
; Purpose:    List the full names of all files of the solution and its projects.
; Arguments:  Arg1: -> lua_State
; Return:     eax = Number of arguments returned on the lua stack.
; Lua call:   tFiles = Application.GetSolutionFiles()   --{"C:\\...\\A.asm", ...}, commands and
;                                                         --  scripts are not included

ApplicationGetSolutionFiles proc pLuaState:ptr lua_State
  local dCount:DWORD

  invoke lua_createtable, pLuaState, 0, 0
  mov dCount, 0
  .if $ObjTmpl(Application).SlnMgr.TView.hWnd != 0
    invoke ScriptTreeFiles, pLuaState, $ObjTmpl(Application).SlnMgr.TView.hWnd, TVI_ROOT, addr dCount
  .endif
  mov eax, 1
  ret
ApplicationGetSolutionFiles endp
