; ==================================================================================================
; Title:      ADE_DocTabs.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - PROTOTYPE: row of document tabs (NeoDocTab)
;             above the MDI client.
; Notes:      - One tab per visible MDI child, xData = child HWND. The MDI children stay as they are:
;               the row only shows them and selects them, so everything that works with
;               MDI children still works, also with windows that are not maximized.
;             - DocTabsSync compares the tabs with the children: new and closed windows, names,
;               unsaved changes, active window. A timer calls it, ChildWnd.OnMdiActivate at once.
;             - Close button, middle mouse button or Del: closes the window. "+": new Assembler file.
;             - The windows are maximized, also when ADE opens a new one. If the user restores a
;               window, they stay free until one is maximized again.
;             - View > Document tabs, VWH_DOCTABS in Application.dViewHide (stored in the workspace).
;             - The row has its own light NeoTheme: the shared one follows the debugger window.
; ==================================================================================================


IDC_DOCTABS         equ   108
DTB_TIMER           equ   1
DTB_PERIOD          equ   250                           ;[ms]
DTB_HEIGHT          equ   34                            ;[px at 96 dpi]

.data
align ALIGN_DATA
hDocTabs            HWND      0
dDocTabsMax         DWORD     TRUE                      ;The active window is or should be maximized
hDocTabsLast        HWND      0                         ;Active window and number of tabs of the last DocTabsSync
dDocTabsCount       DWORD     0
dDocTabsBusy        DWORD     FALSE

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsTimer
; Purpose:    Timer procedure.

DocTabsTimer proc hWnd:HWND, uMsg:DWORD, xID:XWORD, dTime:DWORD
  invoke DocTabsSync
  ret
DocTabsTimer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsCreate
; Purpose:    Create the row (hidden).
; Arguments:  Arg1: Main window HANDLE.
; Return:     Nothing.

DocTabsCreate proc hParentWnd:HWND
  invoke CreateWindowEx, 0, offset szNeoDocTabClass, NULL, WS_CHILD or WS_CLIPSIBLINGS or NDTS_ADD, \
                         0, 0, 100, 30, hParentWnd, IDC_DOCTABS, hInstance, NULL
  mov hDocTabs, xax
  .if xax != 0
    invoke SetTimer, hDocTabs, DTB_TIMER, DTB_PERIOD, offset DocTabsTimer
  .endif
  ret
DocTabsCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsDone
; Purpose:    Destroy the row and its theme (before the main window is destroyed).

DocTabsDone proc
  .if hDocTabs != 0
    invoke KillTimer, hDocTabs, DTB_TIMER
    invoke DestroyWindow, hDocTabs
    mov hDocTabs, 0
  .endif
  ret
DocTabsDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsPlace
; Purpose:    Place the row above the MDI client.
; Arguments:  Arg1: Left side.
;             Arg2: Top.
;             Arg3: Width.
; Return:     eax = Height, 0 = hidden.

DocTabsPlace proc dLeft:DWORD, dTop:DWORD, dWidth:DWORD
  local dHeight:DWORD

  mov dHeight, 0
  .if hDocTabs != 0
    .ifBitClr $ObjTmpl(Application).dViewHide, VWH_DOCTABS
      mov dHeight, $32($invoke(AdeScale, DTB_HEIGHT))
      invoke SetWindowPos, hDocTabs, 0, dLeft, dTop, dWidth, dHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
    .else
      invoke ShowWindow, hDocTabs, SW_HIDE
      mov dDocTabsMax, TRUE                             ;Maximize again when it is shown
      mov dDocTabsCount, 0
    .endif
  .endif
  mov eax, dHeight
  ret
DocTabsPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsFind
; Purpose:    Find the tab of an MDI child.
; Arguments:  Arg1: Child HWND.
; Return:     eax = Index or -1.

DocTabsFind proc uses xbx hChild:HWND
  local Item:TCITEMW, dCount:DWORD

  mov dCount, $32($invoke(SendMessage, hDocTabs, TCM_GETITEMCOUNT, 0, 0))
  xor ebx, ebx
  .while ebx < dCount
    mov Item.mask_, TCIF_PARAM
    invoke SendMessage, hDocTabs, TCM_GETITEMW, ebx, addr Item
    mov xax, Item.lParam
    .if xax == hChild
      mov eax, ebx
      ret
    .endif
    inc ebx
  .endw
  mov eax, -1
  ret
DocTabsFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsText
; Purpose:    Text and state of the tab of an MDI child.
; Arguments:  Arg1: Child HWND.
;             Arg2: -> Buffer of MAX_PATH characters.
; Return:     eax = NDTI_xxx.

DocTabsText proc uses xbx xdi hChild:HWND, pBuffer:PSTRINGW
  local cText[MAX_PATH]:CHRW

  mov cText[0], 0
  invoke GetWindowTextW, hChild, addr cText, MAX_PATH
  mov xbx, $invoke(PathFindFileNameW, addr cText)
  invoke SendMessage, hChild, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL && (xax == pGitDiffWnd || xax == pGitHistWnd)
    lea xbx, cText                                      ;ADE_GitHub.inc: not a file name
  .endif
  invoke StrCCopyW, pBuffer, xbx, MAX_PATH - 1
  xor edi, edi
  invoke SendMessage, hChild, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xbx
    .if eax == ADE_EditorID
      .if [xbx].$Obj(Editor).FileTypeInfo.dContentType != ECT_OUT
        .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY
          or edi, NDTI_MODIFIED
        .endif
      .endif
    .endif
  .endif
  mov eax, edi
  ret
DocTabsText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsSync
; Purpose:    Make the tabs match the MDI children.
; Arguments:  None.
; Return:     Nothing.

DocTabsSync proc uses xbx xdi xsi
  local Item:TCITEMW, cText[MAX_PATH]:CHRW, cOld[MAX_PATH]:CHRW, hClient:HWND, dState:DWORD, dMaximized:DWORD

  .if hDocTabs == 0 || dDocTabsBusy != FALSE || $ObjTmpl(Application).pClientWnd == NULL
    ret
  .endif
  .ifBitSet $ObjTmpl(Application).dViewHide, VWH_DOCTABS
    ret
  .endif
  invoke GetCapture
  .if xax == hDocTabs                                   ;A tab is being moved
    ret
  .endif
  mov xcx, $ObjTmpl(Application).pClientWnd
  .if [xcx].$Obj(ClientWnd).dFreezeCount != 0           ;In the middle of a change, e.g. a search
    ret
  .endif
  m2m hClient, [xcx].$Obj(ClientWnd).hWnd, xax
  mov dDocTabsBusy, TRUE

  ;Closed or hidden windows
  mov ebx, $32($invoke(SendMessage, hDocTabs, TCM_GETITEMCOUNT, 0, 0))
  .while ebx != 0
    dec ebx
    mov Item.mask_, TCIF_PARAM
    invoke SendMessage, hDocTabs, TCM_GETITEMW, ebx, addr Item
    mov xdi, Item.lParam
    xor esi, esi
    invoke GetParent, xdi                               ;0 if it is destroyed
    .if xax == hClient
      invoke GetWindowLongPtr, xdi, GWL_STYLE
      .if eax & WS_VISIBLE
        inc esi
      .endif
    .endif
    .if esi == 0
      invoke SendMessage, hDocTabs, TCM_DELETEITEM, ebx, 0
    .endif
  .endw

  ;New windows, names, states. From the bottom of the Z order: the oldest one first
  invoke GetWindow, hClient, GW_CHILD
  .if xax != 0
    mov xcx, xax
    invoke GetWindow, xcx, GW_HWNDLAST
  .endif
  mov xsi, xax
  .while xsi != 0
    invoke GetWindowLongPtr, xsi, GWL_STYLE
    mov edi, eax
    invoke GetWindow, xsi, GW_OWNER                     ;Titles of minimized windows
    .if xax == 0 && (edi & WS_VISIBLE)
      mov dState, $32($invoke(DocTabsText, xsi, addr cText))
      mov ebx, $32($invoke(DocTabsFind, xsi))
      .if ebx == -1
        mov ebx, $32($invoke(SendMessage, hDocTabs, TCM_GETITEMCOUNT, 0, 0))
        mov Item.mask_, TCIF_TEXT or TCIF_PARAM
        lea xax, cText
        mov Item.pszText, xax
        mov Item.lParam, xsi
        mov ebx, $32($invoke(SendMessage, hDocTabs, TCM_INSERTITEMW, ebx, addr Item))
      .else
        mov Item.mask_, TCIF_TEXT
        lea xax, cOld
        mov Item.pszText, xax
        mov Item.cchTextMax, MAX_PATH
        mov cOld[0], 0
        invoke SendMessage, hDocTabs, TCM_GETITEMW, ebx, addr Item
        invoke lstrcmpW, addr cText, Item.pszText
        .if eax != 0
          mov Item.mask_, TCIF_TEXT
          lea xax, cText
          mov Item.pszText, xax
          invoke SendMessage, hDocTabs, TCM_SETITEMW, ebx, addr Item
        .endif
      .endif
      invoke SendMessage, hDocTabs, NDTM_GETSTATE, ebx, 0
      .if eax != dState
        invoke SendMessage, hDocTabs, NDTM_SETSTATE, ebx, dState
      .endif
    .endif
    mov xsi, $invoke(GetWindow, xsi, GW_HWNDPREV)
  .endw

  ;Active window
  mov dMaximized, FALSE
  mov xsi, $invoke(SendMessage, hClient, WM_MDIGETACTIVE, 0, addr dMaximized)
  .if xsi != 0
    mov ebx, $32($invoke(DocTabsFind, xsi))
    .if ebx != -1
      invoke SendMessage, hDocTabs, TCM_GETCURSEL, 0, 0
      .if eax != ebx
        invoke SendMessage, hDocTabs, TCM_SETCURSEL, ebx, 0
      .endif
      ;The windows stay maximized. ADE opens some of them, e.g. the output pane, at an own position,
      ;  which restores all others: then the number or the active window has changed. If the user
      ;  restores a window, both are the same
      mov edi, $32($invoke(SendMessage, hDocTabs, TCM_GETITEMCOUNT, 0, 0))
      .if dMaximized == FALSE && dDocTabsMax != FALSE
        .if xsi != hDocTabsLast || edi != dDocTabsCount
          invoke SendMessage, hClient, WM_MDIMAXIMIZE, xsi, 0
          invoke ShowScrollBar, hClient, SB_BOTH, FALSE ;They can stay from the smaller windows
          mov dMaximized, TRUE
        .endif
      .endif
      .if dMaximized != FALSE && xsi != hDocTabsLast
        ;Main window caption "ADE - [File]": a new maximized window can leave the previous name
        invoke GetWindowTextW, $ObjTmpl(Application).hWnd, addr cOld, MAX_PATH
        invoke StrStrW, addr cOld, $OfsCStrW(" - [")
        .if xax != NULL
          mov CHRW ptr [xax], 0
          invoke SetWindowTextW, $ObjTmpl(Application).hWnd, addr cOld  ;DefFrameProc adds the name
        .endif
      .endif
      m2m dDocTabsMax, dMaximized, eax
      mov hDocTabsLast, xsi
      mov dDocTabsCount, edi
    .endif
  .endif
  mov dDocTabsBusy, FALSE
  ret
DocTabsSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DocTabsNotify
; Purpose:    WM_NOTIFY of the row.
; Arguments:  Arg1: -> NMHDR.
; Return:     xax = Result of the message.

DocTabsNotify proc uses xbx xdi pHdr:POINTER
  local Item:TCITEMW, dIndex:DWORD

  mov xbx, pHdr
  mov xcx, $ObjTmpl(Application).pClientWnd
  .if xcx == NULL
    xor eax, eax
    ret
  .endif
  mov xdi, [xcx].$Obj(ClientWnd).hWnd
  mov Item.lParam, 0
  mov Item.mask_, TCIF_PARAM
  mov eax, [xbx].NMHDR.code
  .if eax == TCN_SELCHANGE || eax == NM_CLICK
    mov dIndex, $32($invoke(SendMessage, hDocTabs, TCM_GETCURSEL, 0, 0))
    .if eax != -1
      invoke SendMessage, hDocTabs, TCM_GETITEMW, dIndex, addr Item
      .if Item.lParam != 0
        mov dDocTabsBusy, TRUE                          ;The active window changes step by step
        invoke SendMessage, xdi, WM_MDIGETACTIVE, 0, 0
        .if xax != Item.lParam
          invoke IsIconic, Item.lParam
          .if eax != FALSE
            invoke SendMessage, xdi, WM_MDIRESTORE, Item.lParam, 0
          .endif
          invoke SendMessage, xdi, WM_MDIACTIVATE, Item.lParam, 0
        .endif
        mov dDocTabsBusy, FALSE
        invoke SetFocus, Item.lParam                    ;The keyboard goes to the text
      .endif
    .endif
  .elseif eax == NDTN_CLOSE
    ;The window asks for unsaved changes. DocTabsSync removes the tab if it was closed
    invoke SendMessage, hDocTabs, TCM_GETITEMW, [xbx].NEO_DTAB_NOTIFY.dIndex, addr Item
    .if Item.lParam != 0
      invoke PostMessage, Item.lParam, WM_CLOSE, 0, 0
    .endif
    mov eax, TRUE
    ret
  .elseif eax == NDTN_ADD
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, IDM_FILE_NEW_MASM, 0
  .endif
  xor eax, eax
  ret
DocTabsNotify endp
