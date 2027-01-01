; ==================================================================================================
; Title:      ADE_Keys.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - key manager: customizable shortcuts.
; Notes:      - The defaults are the HOTKEYS accelerator table of ADE.rc. [Keys] of ADE.ini only
;               holds the commands whose keys differ from the defaults:
;                 File.Save=Ctrl+S           several keys are separated by ","
;                 Edit.Comment=              empty: no key
;             - KeyInit builds the accelerator table at startup, KeyApply after the Setup dialog
;               (it takes effect immediately). The shortcut texts of the menus are set when a popup
;               is opened (KeyUpdatePopup, WM_INITMENUPOPUP). Only the texts of changed commands are
;               replaced, the others keep the text of ADE.rc (e.g. Ctrl+C, handled by the editor).
;             - Ctrl+0..Ctrl+9 also work with the digits of the numeric keypad (KeyApply), unless the
;               keypad key (Ctrl+Num0..Ctrl+Num9) is assigned itself.
;             - Setup > Keys (KeysPage) edits a working copy (KeyEdit), applied with OK.
; ==================================================================================================


KEY_MAX             equ   256                           ;Max. key bindings

KEYCMD struct
  pName             PSTRING   ?                         ;Key in [Keys] of ADE.ini
  pText             PSTRING   ?                         ;Shown in the Setup dialog
  pFixed            PSTRING   ?                         ;Key handled by the editor itself or NULL
  dID               DWORD     ?                         ;Command ID
  dFlags            DWORD     ?                         ;KCF_xxx
KEYCMD ends

KCF_CUSTOM          equ   BIT00                         ;The keys differ from the defaults
KCF_SHOWN           equ   BIT01                         ;The menu text was set by KeyUpdatePopup
PKEYCMD typedef ptr KEYCMD

KEYBIND struct
  dCmd              DWORD     ?                         ;Command ID
  dVirt             DWORD     ?                         ;ACCEL.fVirt (FVIRTKEY, FCONTROL, ...)
  dKey              DWORD     ?                         ;ACCEL.key (virtual key)
KEYBIND ends
PKEYBIND typedef ptr KEYBIND

KEYNAME struct
  dVK               DWORD     ?
  dReserved         DWORD     ?
  pName             PSTRING   ?
KEYNAME ends

KeyCmd macro ID:req, Name:req, Text:req, Fixed:req
  POINTER   offset Name
  POINTER   offset Text
  ifidni <Fixed>, <NULL>
    POINTER   0
  else
    POINTER   offset Fixed
  endif
  DWORD     ID
  DWORD     0
endm

KeyName macro VK:req, Name:req
  DWORD     VK
  DWORD     0
  POINTER   offset Name
endm

.const
CStr szKeysSection,     "Keys"
CStr szKeyCtrl,         "Ctrl"
CStr szKeyShift,        "Shift"
CStr szKeyAlt,          "Alt"
CStr szKnIns,           "Ins"
CStr szKnDel,           "Del"
CStr szKnHome,          "Home"
CStr szKnEnd,           "End"
CStr szKnPgUp,          "PgUp"
CStr szKnPgDn,          "PgDn"
CStr szKnLeft,          "Left"
CStr szKnRight,         "Right"
CStr szKnUp,            "Up"
CStr szKnDown,          "Down"
CStr szKnTab,           "Tab"
CStr szKnEnter,         "Enter"
CStr szKnEsc,           "Esc"
CStr szKnSpace,         "Space"
CStr szKnBack,          "Backspace"
CStr szKnPause,         "Pause"
CStr szKnNumAdd,        "NumAdd"
CStr szKnNumSub,        "NumSub"
CStr szKnNumMul,        "NumMul"
CStr szKnNumDiv,        "NumDiv"
CStr szKnNumDec,        "NumDec"
CStr szKnPlus,          "Plus"
CStr szKnMinus,         "Minus"
CStr szKnComma,         "Comma"
CStr szKnPeriod,        "Period"
CStr szKeyFixCut,       "Ctrl+X"
CStr szKeyFixCopy,      "Ctrl+C"
CStr szKeyFixPaste,     "Ctrl+V"
CStr szKeyFixDel,       "Del"
CStr szKeyFixExit,      "Alt+F4"
CStr szKeyNone,         "none"
CStr szKeyDefault,      "Default: "
CStr szKeyEditor,       "   Handled by the editor: "
CStr szKeyCaption,      "Keys"
CStr szKeyColCmd,       "Command"
CStr szKeyColKeys,      "Keys"

align ALIGN_DATA
KeyNames label KEYNAME
  KeyName VK_INSERT,    szKnIns
  KeyName VK_DELETE,    szKnDel
  KeyName VK_HOME,      szKnHome
  KeyName VK_END,       szKnEnd
  KeyName VK_PRIOR,     szKnPgUp
  KeyName VK_NEXT,      szKnPgDn
  KeyName VK_LEFT,      szKnLeft
  KeyName VK_RIGHT,     szKnRight
  KeyName VK_UP,        szKnUp
  KeyName VK_DOWN,      szKnDown
  KeyName VK_TAB,       szKnTab
  KeyName VK_RETURN,    szKnEnter
  KeyName VK_ESCAPE,    szKnEsc
  KeyName VK_SPACE,     szKnSpace
  KeyName VK_BACK,      szKnBack
  KeyName VK_PAUSE,     szKnPause
  KeyName VK_ADD,       szKnNumAdd
  KeyName VK_SUBTRACT,  szKnNumSub
  KeyName VK_MULTIPLY,  szKnNumMul
  KeyName VK_DIVIDE,    szKnNumDiv
  KeyName VK_DECIMAL,   szKnNumDec
  KeyName VK_OEM_PLUS,  szKnPlus
  KeyName VK_OEM_MINUS, szKnMinus
  KeyName VK_OEM_COMMA, szKnComma
  KeyName VK_OEM_PERIOD, szKnPeriod
KEY_NAME_COUNT      equ   ($ - KeyNames)/sizeof(KEYNAME)


;Commands that can get keys (writable: dFlags)
CStr szKcND0, "Debug.Start"
CStr szKcTD0, "Debug: Start / Continue"
CStr szKcND1, "Debug.Break"
CStr szKcTD1, "Debug: Break"
CStr szKcND2, "Debug.Stop"
CStr szKcTD2, "Debug: Stop"
CStr szKcND3, "Debug.StepOver"
CStr szKcTD3, "Debug: Step over"
CStr szKcND4, "Debug.StepInto"
CStr szKcTD4, "Debug: Step into"
CStr szKcND5, "Debug.StepOut"
CStr szKcTD5, "Debug: Step out"
CStr szKcND6, "Debug.RunToCursor"
CStr szKcTD6, "Debug: Run to cursor"
CStr szKcND7, "Debug.Breakpoint"
CStr szKcTD7, "Debug: Toggle breakpoint"
CStr szKcND8, "Debug.ClearBreakpoints"
CStr szKcTD8, "Debug: Delete all breakpoints"
CStr szKcND9, "Debug.Command"
CStr szKcTD9, "Debug: Debugger command"
CStr szKcND11, "Debug.PreviousBreakpoint"
CStr szKcTD11, "Debug: Previous breakpoint"
CStr szKcND12, "Debug.NextBreakpoint"
CStr szKcTD12, "Debug: Next breakpoint"
CStr szKcND10, "Debug.Window"
CStr szKcTD10, "Debug: Debugger window"
CStr szKcN00, "File.New"
CStr szKcT00, "File: New"
CStr szKcN01, "File.Open"
CStr szKcT01, "File: Open"
CStr szKcN02, "File.Save"
CStr szKcT02, "File: Save"
CStr szKcN03, "File.SaveAs"
CStr szKcT03, "File: Save as"
CStr szKcN04, "File.SaveAll"
CStr szKcT04, "File: Save all"
CStr szKcN05, "File.Close"
CStr szKcT05, "File: Close"
CStr szKcN06, "File.CloseAll"
CStr szKcT06, "File: Close all"
CStr szKcN07, "File.PageSetup"
CStr szKcT07, "File: Page setup"
CStr szKcN08, "File.PrinterSetup"
CStr szKcT08, "File: Printer setup"
CStr szKcN09, "File.Print"
CStr szKcT09, "File: Print"
CStr szKcN10, "File.PrintPreview"
CStr szKcT10, "File: Print preview"
CStr szKcN11, "File.Pin"
CStr szKcT11, "File: Pin window"
CStr szKcN12, "File.Setup"
CStr szKcT12, "File: Setup"
CStr szKcN13, "File.Exit"
CStr szKcT13, "File: Exit"
CStr szKcN14, "Workspace.Load"
CStr szKcT14, "Workspace: Load"
CStr szKcN15, "Workspace.Save"
CStr szKcT15, "Workspace: Save"
CStr szKcN16, "Workspace.SaveAs"
CStr szKcT16, "Workspace: Save as"
CStr szKcN17, "Workspace.Close"
CStr szKcT17, "Workspace: Close"
CStr szKcN18, "Solution.New"
CStr szKcT18, "Solution: New"
CStr szKcN19, "Solution.Open"
CStr szKcT19, "Solution: Open"
CStr szKcN20, "Solution.Save"
CStr szKcT20, "Solution: Save"
CStr szKcN21, "Solution.SaveAs"
CStr szKcT21, "Solution: Save as"
CStr szKcN22, "Solution.Edit"
CStr szKcT22, "Solution: Edit"
CStr szKcN23, "Solution.Build"
CStr szKcT23, "Solution: Build"
CStr szKcN24, "Solution.Close"
CStr szKcT24, "Solution: Close"
CStr szKcN25, "Project.New"
CStr szKcT25, "Project: New"
CStr szKcN26, "Project.Open"
CStr szKcT26, "Project: Add existing"
CStr szKcN27, "Project.Save"
CStr szKcT27, "Project: Save"
CStr szKcN28, "Project.SaveAs"
CStr szKcT28, "Project: Save as"
CStr szKcN29, "Project.Edit"
CStr szKcT29, "Project: Edit"
CStr szKcN30, "Project.NewGroup"
CStr szKcT30, "Project: New group"
CStr szKcN31, "Project.Remove"
CStr szKcT31, "Project: Remove"
CStr szKcN32, "Edit.Undo"
CStr szKcT32, "Edit: Undo"
CStr szKcN33, "Edit.Redo"
CStr szKcT33, "Edit: Redo"
CStr szKcN34, "Edit.Cut"
CStr szKcT34, "Edit: Cut"
CStr szKcN35, "Edit.Copy"
CStr szKcT35, "Edit: Copy"
CStr szKcN36, "Edit.Paste"
CStr szKcT36, "Edit: Paste"
CStr szKcN37, "Edit.Delete"
CStr szKcT37, "Edit: Delete"
CStr szKcN38, "Edit.SelectAll"
CStr szKcT38, "Edit: Select all"
CStr szKcN39, "Edit.Find"
CStr szKcT39, "Edit: Find"
CStr szKcN40, "Edit.Indent"
CStr szKcT40, "Edit: Indent"
CStr szKcN41, "Edit.Outdent"
CStr szKcT41, "Edit: Outdent"
CStr szKcN42, "Edit.Comment"
CStr szKcT42, "Edit: Comment"
CStr szKcN43, "Edit.Uncomment"
CStr szKcT43, "Edit: Uncomment"
CStr szKcN44, "Edit.GoogleSearch"
CStr szKcT44, "Edit: Google search"
CStr szKcN45, "Edit.DeepLSearch"
CStr szKcT45, "Edit: DeepL search"
CStr szKcN46, "Edit.Bookmarks"
CStr szKcT46, "Edit: Bookmarks"
CStr szKcN47, "Edit.BookmarkPrev"
CStr szKcT47, "Edit: Previous bookmark"
CStr szKcN48, "Edit.BookmarkNext"
CStr szKcT48, "Edit: Next bookmark"
CStr szKcN49, "Edit.DeleteHistory"
CStr szKcT49, "Edit: Delete history"
CStr szKcN50, "Window.Cascade"
CStr szKcT50, "Window: Cascade"
CStr szKcN51, "Window.TileHorizontal"
CStr szKcT51, "Window: Tile horizontally"
CStr szKcN52, "Window.TileVertical"
CStr szKcT52, "Window: Tile vertically"
CStr szKcN53, "Window.Arrange"
CStr szKcT53, "Window: Arrange icons"
CStr szKcN54, "Window.Next"
CStr szKcT54, "Window: Next"
CStr szKcN55, "Window.Previous"
CStr szKcT55, "Window: Previous"
CStr szKcN56, "Window.ZoomIn"
CStr szKcT56, "Window: Zoom in"
CStr szKcN57, "Window.ZoomOut"
CStr szKcT57, "Window: Zoom out"
CStr szKcNZr, "Window.ZoomReset"
CStr szKcTZr, "Window: Reset zoom (100%)"
CStr szKcN58, "Help.Help"
CStr szKcT58, "Help: Manual"
CStr szKcN59, "Help.About"
CStr szKcNGt, "Edit.GotoLine"
CStr szKcTGt, "Edit: Go to line"
CStr szKcT59, "Help: About"
CStr szKcNSi, "Help.SysInfo"
CStr szKcTSi, "Help: System information"
CStr szKcNOp, "Window.Output"
CStr szKcTOp, "Window: Output pane"
CStr szKcNV0, "View.ToolbarFile"
CStr szKcTV0, "View: File toolbar"
CStr szKcNV1, "View.ToolbarEdit"
CStr szKcTV1, "View: Edit toolbar"
CStr szKcNV2, "View.ToolbarWindow"
CStr szKcTV2, "View: Window toolbar"
CStr szKcNV3, "View.ToolbarOutput"
CStr szKcTV3, "View: Output toolbar"
CStr szKcNVD, "View.ToolbarDebug"
CStr szKcTVD, "View: Debug toolbar"
CStr szKcNV4, "View.SolutionManager"
CStr szKcTV4, "View: Solution Manager"
CStr szKcNV5, "View.OutputPane"
CStr szKcTV5, "View: Output pane (show/close)"
CStr szKcNV6, "View.StatusBar"
CStr szKcTV6, "View: Status bar"
CStr szKcNV7, "Output.Clear"
CStr szKcTV7, "Output: Clear the output pane"
CStr szKcNV8, "Output.Save"
CStr szKcTV8, "Output: Save the output pane"
CStr szKcNV9, "View.WordWrap"
CStr szKcTV9, "View: Word wrap"


.data
align ALIGN_DATA
KeyCmds label KEYCMD
  KeyCmd IDM_FILE_NEW          , szKcN00, szKcT00, NULL
  KeyCmd IDM_FILE_OPEN         , szKcN01, szKcT01, NULL
  KeyCmd IDM_FILE_SAVE         , szKcN02, szKcT02, NULL
  KeyCmd IDM_FILE_SAVEAS       , szKcN03, szKcT03, NULL
  KeyCmd IDM_FILE_SAVEALL      , szKcN04, szKcT04, NULL
  KeyCmd IDM_FILE_CLOSE        , szKcN05, szKcT05, NULL
  KeyCmd IDM_FILE_CLOSEALL     , szKcN06, szKcT06, NULL
  KeyCmd IDM_FILE_PAGESETUP    , szKcN07, szKcT07, NULL
  KeyCmd IDM_FILE_PRINTERSETUP , szKcN08, szKcT08, NULL
  KeyCmd IDM_FILE_PRINT        , szKcN09, szKcT09, NULL
  KeyCmd IDM_FILE_PRINTPREVIEW , szKcN10, szKcT10, NULL
  KeyCmd IDM_FILE_PIN          , szKcN11, szKcT11, NULL
  KeyCmd IDM_FILE_SETUP        , szKcN12, szKcT12, NULL
  KeyCmd IDM_FILE_EXIT         , szKcN13, szKcT13, szKeyFixExit
  KeyCmd IDM_WSP_LOAD          , szKcN14, szKcT14, NULL
  KeyCmd IDM_WSP_SAVE          , szKcN15, szKcT15, NULL
  KeyCmd IDM_WSP_SAVEAS        , szKcN16, szKcT16, NULL
  KeyCmd IDM_WSP_CLOSE         , szKcN17, szKcT17, NULL
  KeyCmd IDM_SLN_NEW           , szKcN18, szKcT18, NULL
  KeyCmd IDM_SLN_OPEN          , szKcN19, szKcT19, NULL
  KeyCmd IDM_SLN_SAVE          , szKcN20, szKcT20, NULL
  KeyCmd IDM_SLN_SAVEAS        , szKcN21, szKcT21, NULL
  KeyCmd IDM_SLN_PROPERTIES    , szKcN22, szKcT22, NULL
  KeyCmd IDM_SLN_BUILD         , szKcN23, szKcT23, NULL
  KeyCmd IDM_SLN_CLOSE         , szKcN24, szKcT24, NULL
  KeyCmd IDM_PROJ_NEW          , szKcN25, szKcT25, NULL
  KeyCmd IDM_PROJ_OPEN         , szKcN26, szKcT26, NULL
  KeyCmd IDM_PROJ_SAVE         , szKcN27, szKcT27, NULL
  KeyCmd IDM_PROJ_SAVEAS       , szKcN28, szKcT28, NULL
  KeyCmd IDM_PROJ_EDIT         , szKcN29, szKcT29, NULL
  KeyCmd IDM_PROJ_NEWGROUP     , szKcN30, szKcT30, NULL
  KeyCmd IDM_PROJ_REMOVE       , szKcN31, szKcT31, NULL
  KeyCmd IDM_EDIT_UNDO         , szKcN32, szKcT32, NULL
  KeyCmd IDM_EDIT_REDO         , szKcN33, szKcT33, NULL
  KeyCmd IDM_EDIT_CUT          , szKcN34, szKcT34, szKeyFixCut
  KeyCmd IDM_EDIT_COPY         , szKcN35, szKcT35, szKeyFixCopy
  KeyCmd IDM_EDIT_PASTE        , szKcN36, szKcT36, szKeyFixPaste
  KeyCmd IDM_EDIT_DELETE       , szKcN37, szKcT37, szKeyFixDel
  KeyCmd IDM_EDIT_SELECTALL    , szKcN38, szKcT38, NULL
  KeyCmd IDM_EDIT_FIND         , szKcN39, szKcT39, NULL
  KeyCmd IDM_EDIT_INDENT       , szKcN40, szKcT40, NULL
  KeyCmd IDM_EDIT_OUTDENT      , szKcN41, szKcT41, NULL
  KeyCmd IDM_EDIT_COMMENT      , szKcN42, szKcT42, NULL
  KeyCmd IDM_EDIT_UNCOMMENT    , szKcN43, szKcT43, NULL
  KeyCmd IDM_EDIT_INETSEARCH   , szKcN44, szKcT44, NULL
  KeyCmd IDM_EDIT_DEEPLWRITE   , szKcN45, szKcT45, NULL
  KeyCmd IDM_EDIT_BOOKMARKS    , szKcN46, szKcT46, NULL
  KeyCmd IDM_EDIT_GOTOLINE     , szKcNGt, szKcTGt, NULL
  KeyCmd IDM_BM_PREV           , szKcN47, szKcT47, NULL
  KeyCmd IDM_BM_NEXT           , szKcN48, szKcT48, NULL
  KeyCmd IDM_EDIT_DELHIST      , szKcN49, szKcT49, NULL
  KeyCmd IDM_WINDOW_CASCADE    , szKcN50, szKcT50, NULL
  KeyCmd IDM_WINDOW_TILE_HOR   , szKcN51, szKcT51, NULL
  KeyCmd IDM_WINDOW_TILE_VER   , szKcN52, szKcT52, NULL
  KeyCmd IDM_WINDOW_ARRANGE    , szKcN53, szKcT53, NULL
  KeyCmd IDM_WINDOW_NEXT       , szKcN54, szKcT54, NULL
  KeyCmd IDM_WINDOW_PREV       , szKcN55, szKcT55, NULL
  KeyCmd IDM_WINDOW_ZOOMIN     , szKcN56, szKcT56, NULL
  KeyCmd IDM_WINDOW_ZOOMOUT    , szKcN57, szKcT57, NULL
  KeyCmd IDM_WINDOW_ZOOMRESET  , szKcNZr, szKcTZr, NULL
  KeyCmd IDM_WINDOW_OUTPUT     , szKcNOp, szKcTOp, NULL
  KeyCmd IDM_VIEW_TB_FILE      , szKcNV0, szKcTV0, NULL
  KeyCmd IDM_VIEW_TB_EDIT      , szKcNV1, szKcTV1, NULL
  KeyCmd IDM_VIEW_TB_WINDOW    , szKcNV2, szKcTV2, NULL
  KeyCmd IDM_VIEW_TB_OUTPUT    , szKcNV3, szKcTV3, NULL
  KeyCmd IDM_VIEW_TB_DEBUG     , szKcNVD, szKcTVD, NULL
  KeyCmd IDM_VIEW_SLNMGR       , szKcNV4, szKcTV4, NULL
  KeyCmd IDM_VIEW_OUTPUT       , szKcNV5, szKcTV5, NULL
  KeyCmd IDM_VIEW_STATUSBAR    , szKcNV6, szKcTV6, NULL
  KeyCmd IDM_VIEW_WORDWRAP     , szKcNV9, szKcTV9, NULL
  KeyCmd IDM_OUTPUT_CLEAR      , szKcNV7, szKcTV7, NULL
  KeyCmd IDM_OUTPUT_SAVE       , szKcNV8, szKcTV8, NULL
  KeyCmd IDM_DBG_START        , szKcND0, szKcTD0, NULL
  KeyCmd IDM_DBG_BREAK        , szKcND1, szKcTD1, NULL
  KeyCmd IDM_DBG_STOP         , szKcND2, szKcTD2, NULL
  KeyCmd IDM_DBG_STEPOVER     , szKcND3, szKcTD3, NULL
  KeyCmd IDM_DBG_STEPINTO     , szKcND4, szKcTD4, NULL
  KeyCmd IDM_DBG_STEPOUT      , szKcND5, szKcTD5, NULL
  KeyCmd IDM_DBG_TOLINE       , szKcND6, szKcTD6, NULL
  KeyCmd IDM_DBG_BPTOGGLE     , szKcND7, szKcTD7, NULL
  KeyCmd IDM_DBG_BPPREV       , szKcND11, szKcTD11, NULL
  KeyCmd IDM_DBG_BPNEXT       , szKcND12, szKcTD12, NULL
  KeyCmd IDM_DBG_BPCLEAR      , szKcND8, szKcTD8, NULL
  KeyCmd IDM_DBG_COMMAND      , szKcND9, szKcTD9, NULL
  KeyCmd IDM_DBG_WINDOW       , szKcND10, szKcTD10, NULL
  KeyCmd IDM_HELP_HELP         , szKcN58, szKcT58, NULL
  KeyCmd IDM_HELP_ABOUT        , szKcN59, szKcT59, NULL
  KeyCmd IDM_HELP_SYSINFO      , szKcNSi, szKcTSi, NULL
KEY_CMD_COUNT equ ($ - KeyCmds)/sizeof(KEYCMD)

.data?
KeyDefaults         KEYBIND   KEY_MAX dup(<>)           ;HOTKEYS of ADE.rc
dKeyDefCount        DWORD     ?
KeyBinds            KEYBIND   KEY_MAX dup(<>)           ;Active bindings
dKeyCount           DWORD     ?
KeyEdit             KEYBIND   KEY_MAX dup(<>)           ;Working copy of Setup > Keys
dKeyEditCount       DWORD     ?
hKeyAccel           HACCEL    ?                         ;Accelerator table created by KeyApply
dKpHotKeySet        DWORD     ?                         ;Value set into the hotkey control
KEY_ITEM_MAX        equ   IDM_ITEMKEY_LAST - IDM_ITEMKEY_FIRST + 1
KeyItemKeys         DWORD     KEY_ITEM_MAX dup(?)       ;Different keys of the Solution Manager items
dKeyItemCount       DWORD     ?
GsKeys              DWORD     GS_MAX dup(?)             ;Keys of the global scripts (0 = none)

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyFindCmd
; Purpose:    Find a command of KeyCmds.
; Arguments:  Arg1: Command ID.
; Return:     xax -> KEYCMD or NULL.

KeyFindCmd proc dID:DWORD
  lea xax, KeyCmds
  mov ecx, KEY_CMD_COUNT
  mov edx, dID
  .while ecx != 0
    .if [xax].KEYCMD.dID == edx
      ret
    .endif
    add xax, sizeof(KEYCMD)
    dec ecx
  .endw
  xor eax, eax
  ret
KeyFindCmd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyHexDigit
; Purpose:    Convert the low nibble of a value to a hexadecimal digit.
; Arguments:  Arg1: Value.
; Return:     eax = Char.

KeyHexDigit proc dValue:DWORD
  mov eax, dValue
  and eax, 0Fh
  add eax, "0"
  .if eax > "9"
    add eax, "A" - "9" - 1
  .endif
  ret
KeyHexDigit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyToText
; Purpose:    Write the name of a key combination, e.g. "Ctrl+Shift+F4".
; Arguments:  Arg1: -> Destination (at least 32 CHRs).
;             Arg2: ACCEL.fVirt.
;             Arg3: Virtual key.
; Return:     xax -> ZTC.

KeyToText proc uses xbx xdi pDest:PSTRING, dVirt:DWORD, dKey:DWORD
  local dCount:DWORD

  mov xdi, pDest
  mov CHR ptr [xdi], 0
  .ifBitSet dVirt, FCONTROL
    invoke StrECopy, xdi, addr szKeyCtrl
    mov CHR ptr [xax], "+"
    lea xdi, [xax + sizeof(CHR)]
  .endif
  .ifBitSet dVirt, FSHIFT
    invoke StrECopy, xdi, addr szKeyShift
    mov CHR ptr [xax], "+"
    lea xdi, [xax + sizeof(CHR)]
  .endif
  .ifBitSet dVirt, FALT
    invoke StrECopy, xdi, addr szKeyAlt
    mov CHR ptr [xax], "+"
    lea xdi, [xax + sizeof(CHR)]
  .endif
  mov CHR ptr [xdi], 0

  mov eax, dKey
  .if (eax >= "A" && eax <= "Z") || (eax >= "0" && eax <= "9")
    mov CHR ptr [xdi], 0                                ;Clear the CHR (wide: high byte)
    mov BYTE ptr [xdi], al
    mov CHR ptr [xdi + sizeof(CHR)], 0
    lea xax, [xdi + sizeof(CHR)]
    ret
  .endif

  .if (eax >= VK_F1 && eax <= VK_F24) || (eax >= VK_NUMPAD0 && eax <= VK_NUMPAD9)
    .if eax >= VK_F1
      sub eax, VK_F1 - 1                                ;1..24
      mov CHR ptr [xdi], "F"
      add xdi, sizeof(CHR)
    .else
      sub eax, VK_NUMPAD0                               ;0..9
      mov CHR ptr [xdi], "N"
      mov CHR ptr [xdi + sizeof(CHR)], "u"
      mov CHR ptr [xdi + 2*sizeof(CHR)], "m"
      add xdi, 3*sizeof(CHR)
    .endif
    .if eax >= 10
      xor edx, edx
      mov ecx, 10
      div ecx                                           ;eax = tens, edx = units
      add eax, "0"
      mov CHR ptr [xdi], 0
      mov BYTE ptr [xdi], al
      add xdi, sizeof(CHR)
      mov eax, edx
    .endif
    add eax, "0"
    mov CHR ptr [xdi], 0
    mov BYTE ptr [xdi], al
    mov CHR ptr [xdi + sizeof(CHR)], 0
    lea xax, [xdi + sizeof(CHR)]
    ret
  .endif

  lea xbx, KeyNames
  mov dCount, KEY_NAME_COUNT
  .while dCount != 0
    mov eax, dKey
    .if [xbx].KEYNAME.dVK == eax
      invoke StrECopy, xdi, [xbx].KEYNAME.pName
      ret
    .endif
    add xbx, sizeof(KEYNAME)
    dec dCount
  .endw

  ;Other keys: "#XX" (hexadecimal virtual key)
  mov CHR ptr [xdi], "#"
  mov eax, dKey
  shr eax, 4
  invoke KeyHexDigit, eax
  mov CHR ptr [xdi + sizeof(CHR)], 0
  mov BYTE ptr [xdi + sizeof(CHR)], al
  invoke KeyHexDigit, dKey
  mov CHR ptr [xdi + 2*sizeof(CHR)], 0
  mov BYTE ptr [xdi + 2*sizeof(CHR)], al
  mov CHR ptr [xdi + 3*sizeof(CHR)], 0
  lea xax, [xdi + 3*sizeof(CHR)]
  ret
KeyToText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyFromText
; Purpose:    Read a key combination, e.g. "Ctrl+Shift+F4" (case insensitive, blanks allowed).
; Arguments:  Arg1: -> String (it is modified).
; Return:     eax = ACCEL.fVirt or 0 if invalid, ecx = Virtual key.

KeyFromText proc uses xbx xdi xsi pStr:PSTRING
  local dVirt:DWORD, dKey:DWORD, pToken:PSTRING, dCount:DWORD

  mov dVirt, FVIRTKEY or FNOINVERT
  mov dKey, 0
  mov xsi, pStr
  .while CHR ptr [xsi] != 0
    ;Next token => pToken (the "+" is replaced by a ZTC)
    mov pToken, xsi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "+"
      add xsi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == "+"
      mov CHR ptr [xsi], 0
      add xsi, sizeof(CHR)
    .endif
    invoke StrLRTrim, pToken, pToken
    mov xdi, pToken
    .continue .if CHR ptr [xdi] == 0

    ;Modifiers
    invoke StrIComp, xdi, addr szKeyCtrl
    .if eax == 0
      or dVirt, FCONTROL
      .continue
    .endif
    invoke StrIComp, xdi, addr szKeyShift
    .if eax == 0
      or dVirt, FSHIFT
      .continue
    .endif
    invoke StrIComp, xdi, addr szKeyAlt
    .if eax == 0
      or dVirt, FALT
      .continue
    .endif

    ;Key
    mov dKey, 0
    movzx eax, CHR ptr [xdi]
    movzx ecx, CHR ptr [xdi + sizeof(CHR)]
    .if eax >= "a" && eax <= "z"
      sub eax, "a" - "A"
    .endif
    .if ecx == 0 && ((eax >= "A" && eax <= "Z") || (eax >= "0" && eax <= "9"))
      mov dKey, eax                                     ;A..Z, 0..9
      .continue
    .endif

    .if eax == "#"                                      ;Hexadecimal virtual key
      xor ebx, ebx
      lea xdx, [xdi + sizeof(CHR)]
      .while TRUE
        movzx eax, CHR ptr [xdx]
        .break .if eax == 0
        .if eax >= "0" && eax <= "9"
          sub eax, "0"
        .elseif eax >= "A" && eax <= "F"
          sub eax, "A" - 10
        .elseif eax >= "a" && eax <= "f"
          sub eax, "a" - 10
        .else
          .break
        .endif
        shl ebx, 4
        add ebx, eax
        add xdx, sizeof(CHR)
      .endw
      and ebx, 0FFh
      mov dKey, ebx
      .continue
    .endif

    .if eax == "F" && ecx >= "0" && ecx <= "9"          ;F1..F24
      lea xax, [xdi + sizeof(CHR)]
      invoke SupParseNum, xax
      .if CHR ptr [xdx] == 0 && eax >= 1 && eax <= 24
        add eax, VK_F1 - 1
        mov dKey, eax
        .continue
      .endif
    .endif

    ;Named keys
    lea xbx, KeyNames
    mov dCount, KEY_NAME_COUNT
    .while dCount != 0
      invoke StrIComp, xdi, [xbx].KEYNAME.pName
      .if eax == 0
        m2m dKey, [xbx].KEYNAME.dVK, eax
        .break
      .endif
      add xbx, sizeof(KEYNAME)
      dec dCount
    .endw
    .continue .if dKey != 0

    ;"Num0".."Num9"
    movzx eax, CHR ptr [xdi]
    .if (eax == "N" || eax == "n") && CHR ptr [xdi + 4*sizeof(CHR)] == 0
      movzx eax, CHR ptr [xdi + 3*sizeof(CHR)]
      .if eax >= "0" && eax <= "9"
        sub eax, "0"
        add eax, VK_NUMPAD0
        mov dKey, eax
      .endif
    .endif
  .endw

  mov ecx, dKey
  xor eax, eax
  .if ecx != 0
    mov eax, dVirt
  .endif
  ret
KeyFromText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyListText
; Purpose:    Write the keys of a command of a binding list, separated by ", ".
; Arguments:  Arg1: -> Destination (at least 256 CHRs).
;             Arg2: -> KEYBIND array.
;             Arg3: Number of bindings.
;             Arg4: Command ID.
;             Arg5: TRUE for the first key only (menus).
; Return:     Nothing. The destination is empty if the command has no key.

KeyListText proc uses xbx xdi xsi pDest:PSTRING, pBinds:POINTER, dCount:DWORD, dCmd:DWORD, \
                 dFirstOnly:DWORD
  mov xdi, pDest
  mov CHR ptr [xdi], 0
  mov xsi, pBinds
  xor ebx, ebx
  .while ebx < dCount
    mov eax, dCmd
    .if [xsi].KEYBIND.dCmd == eax
      .if xdi != pDest
        .break .if dFirstOnly != FALSE
        mov CHR ptr [xdi], ","
        mov CHR ptr [xdi + sizeof(CHR)], " "
        add xdi, 2*sizeof(CHR)
      .endif
      invoke KeyToText, xdi, [xsi].KEYBIND.dVirt, [xsi].KEYBIND.dKey
      mov xdi, xax
    .endif
    add xsi, sizeof(KEYBIND)
    inc ebx
  .endw
  ret
KeyListText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyRemove
; Purpose:    Remove bindings of a list.
; Arguments:  Arg1: -> KEYBIND array.
;             Arg2: -> Number of bindings.
;             Arg3: Command ID or -1 for all commands.
;             Arg4: ACCEL.fVirt or -1 for all keys of the command.
;             Arg5: Virtual key (ignored if Arg4 is -1).
; Return:     eax = Number of removed bindings.

KeyRemove proc uses xbx xdi xsi pBinds:POINTER, pCount:POINTER, dCmd:DWORD, dVirt:DWORD, dKey:DWORD
  local dNew:DWORD, dLeft:DWORD

  mov xsi, pBinds                                       ;Read
  mov xdi, pBinds                                       ;Write
  mov xcx, pCount
  m2m dLeft, DWORD ptr [xcx], eax
  mov dNew, 0
  .while dLeft != 0
    ;ebx = TRUE if the binding is removed
    xor ebx, ebx
    mov eax, dCmd
    .if eax == -1 || eax == [xsi].KEYBIND.dCmd
      .if dVirt == -1
        inc ebx
      .else
        mov eax, [xsi].KEYBIND.dVirt
        xor eax, dVirt
        and eax, FCONTROL or FSHIFT or FALT             ;Only the modifiers are compared
        .if eax == 0
          mov eax, dKey
          .if eax == [xsi].KEYBIND.dKey
            inc ebx
          .endif
        .endif
      .endif
    .endif
    .if ebx == 0
      .if xdi != xsi
        mov eax, [xsi].KEYBIND.dCmd
        mov [xdi].KEYBIND.dCmd, eax
        mov eax, [xsi].KEYBIND.dVirt
        mov [xdi].KEYBIND.dVirt, eax
        mov eax, [xsi].KEYBIND.dKey
        mov [xdi].KEYBIND.dKey, eax
      .endif
      add xdi, sizeof(KEYBIND)
      inc dNew
    .endif
    add xsi, sizeof(KEYBIND)
    dec dLeft
  .endw
  mov xcx, pCount
  mov edx, dNew
  mov eax, [xcx]
  sub eax, edx
  mov [xcx], edx
  ret
KeyRemove endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyAdd
; Purpose:    Add a binding.
; Arguments:  Arg1: -> KEYBIND array.
;             Arg2: -> Number of bindings.
;             Arg3: Command ID.
;             Arg4: ACCEL.fVirt.
;             Arg5: Virtual key.
; Return:     eax = TRUE if added.

KeyAdd proc pBinds:POINTER, pCount:POINTER, dCmd:DWORD, dVirt:DWORD, dKey:DWORD
  mov xcx, pCount
  mov eax, [xcx]
  .if eax >= KEY_MAX
    xor eax, eax
    ret
  .endif
  inc DWORD ptr [xcx]
  imul eax, sizeof(KEYBIND)
  add xax, pBinds
  m2m [xax].KEYBIND.dCmd, dCmd, ecx
  mov ecx, dVirt
  and ecx, not FNOINVERT
  or ecx, FVIRTKEY
  mov [xax].KEYBIND.dVirt, ecx
  m2m [xax].KEYBIND.dKey, dKey, ecx
  mov eax, TRUE
  ret
KeyAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyFindBinding
; Purpose:    Find the binding of a key combination.
; Arguments:  Arg1: -> KEYBIND array.
;             Arg2: Number of bindings.
;             Arg3: ACCEL.fVirt (FCONTROL, FSHIFT and FALT are compared).
;             Arg4: Virtual key.
; Return:     xax -> KEYBIND or NULL.

KeyFindBinding proc uses xbx pBinds:POINTER, dCount:DWORD, dVirt:DWORD, dKey:DWORD
  mov xax, pBinds
  mov ecx, dCount
  mov ebx, dVirt
  and ebx, FCONTROL or FSHIFT or FALT
  .while ecx != 0
    mov edx, [xax].KEYBIND.dVirt
    and edx, FCONTROL or FSHIFT or FALT
    .if edx == ebx
      mov edx, dKey
      .if [xax].KEYBIND.dKey == edx
        ret
      .endif
    .endif
    add xax, sizeof(KEYBIND)
    dec ecx
  .endw
  xor eax, eax
  ret
KeyFindBinding endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyCopy
; Purpose:    Copy a binding list.
; Arguments:  Arg1: -> Destination KEYBIND array.
;             Arg2: -> Destination count.
;             Arg3: -> Source KEYBIND array.
;             Arg4: Source count.
; Return:     Nothing.

KeyCopy proc pDest:POINTER, pDestCount:POINTER, pSrc:POINTER, dCount:DWORD
  mov eax, dCount
  mov xcx, pDestCount
  mov [xcx], eax
  .if eax != 0
    imul eax, sizeof(KEYBIND)
    invoke MemClone, pDest, pSrc, eax
  .endif
  ret
KeyCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyIsCustom
; Purpose:    Check if the keys of a command differ from the defaults.
; Arguments:  Arg1: -> KEYBIND array.
;             Arg2: Number of bindings.
;             Arg3: Command ID.
; Return:     eax = TRUE if they differ.

KeyIsCustom proc pBinds:POINTER, dCount:DWORD, dCmd:DWORD
  local cNew[256]:CHR, cDef[256]:CHR

  invoke KeyListText, addr cNew, pBinds, dCount, dCmd, FALSE
  invoke KeyListText, addr cDef, addr KeyDefaults, dKeyDefCount, dCmd, FALSE
  invoke StrComp, addr cNew, addr cDef
  .if eax != 0
    mov eax, TRUE
  .endif
  ret
KeyIsCustom endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyLoadIni
; Purpose:    Build KeyBinds: the defaults, where [Keys] of ADE.ini replaces the keys of a command.
; Arguments:  None.
; Return:     Nothing.

KeyLoadIni proc uses xbx xsi
  local cValue[256]:CHR, pIni:PSTRING, dIndex:DWORD, pToken:PSTRING, dVirt:DWORD, dKey:DWORD

  invoke KeyCopy, addr KeyBinds, addr dKeyCount, addr KeyDefaults, dKeyDefCount
  mov pIni, $invoke(SupIniFile)
  lea xbx, KeyCmds
  mov dIndex, KEY_CMD_COUNT
  .while dIndex != 0
    ;"\1" as default value: the key is not present => default keys
    invoke GetPrivateProfileString, addr szKeysSection, [xbx].KEYCMD.pName, $OfsCStr(1), \
                                    addr cValue, lengthof cValue, pIni
    .if cValue != 1
      invoke KeyRemove, addr KeyBinds, addr dKeyCount, [xbx].KEYCMD.dID, -1, 0
      ;"Key1, Key2, ..."
      lea xsi, cValue
      .while CHR ptr [xsi] != 0
        mov pToken, xsi
        .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
          add xsi, sizeof(CHR)
        .endw
        .if CHR ptr [xsi] == ","
          mov CHR ptr [xsi], 0
          add xsi, sizeof(CHR)
        .endif
        invoke KeyFromText, pToken
        .if eax != 0
          mov dVirt, eax
          mov dKey, ecx
          ;A key belongs to one command: the last one wins
          invoke KeyRemove, addr KeyBinds, addr dKeyCount, -1, dVirt, dKey
          invoke KeyAdd, addr KeyBinds, addr dKeyCount, [xbx].KEYCMD.dID, dVirt, dKey
        .endif
      .endw
    .endif
    add xbx, sizeof(KEYCMD)
    dec dIndex
  .endw
  ret
KeyLoadIni endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeySaveIni
; Purpose:    Write [Keys] of ADE.ini: the commands whose keys differ from the defaults. The keys
;             of the other commands are removed.
; Arguments:  None.
; Return:     Nothing.

KeySaveIni proc uses xbx
  local cNew[256]:CHR, pIni:PSTRING, dIndex:DWORD

  mov pIni, $invoke(SupIniFile)
  lea xbx, KeyCmds
  mov dIndex, KEY_CMD_COUNT
  .while dIndex != 0
    invoke KeyIsCustom, addr KeyBinds, dKeyCount, [xbx].KEYCMD.dID
    .if eax != FALSE
      invoke KeyListText, addr cNew, addr KeyBinds, dKeyCount, [xbx].KEYCMD.dID, FALSE
      invoke WritePrivateProfileString, addr szKeysSection, [xbx].KEYCMD.pName, addr cNew, pIni
    .else
      invoke WritePrivateProfileString, addr szKeysSection, [xbx].KEYCMD.pName, NULL, pIni
    .endif
    add xbx, sizeof(KEYCMD)
    dec dIndex
  .endw
  ret
KeySaveIni endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyApply
; Purpose:    Create the accelerator table of KeyBinds and use it in the message loop. Mark the
;             changed commands for the menus.
; Arguments:  None.
; Return:     Nothing.

KeyApply proc uses xbx xdi
  local pAccel:POINTER, hOld:HACCEL, dIndex:DWORD, dTotal:DWORD

  ;Changed commands
  lea xbx, KeyCmds
  mov dIndex, KEY_CMD_COUNT
  .while dIndex != 0
    BitClr [xbx].KEYCMD.dFlags, KCF_CUSTOM
    invoke KeyIsCustom, addr KeyBinds, dKeyCount, [xbx].KEYCMD.dID
    .if eax != FALSE
      BitSet [xbx].KEYCMD.dFlags, KCF_CUSTOM
    .endif
    add xbx, sizeof(KEYCMD)
    dec dIndex
  .endw

  ;Accelerator table: commands first (they have priority), then the keys of the items of the
  ;  Solution Manager, then the keys of the global scripts and at last the keypad digits. At least
  ;  one entry is allocated.
  mov eax, dKeyCount
  add eax, dKeyItemCount
  mov dTotal, eax                                       ;The global scripts are added below
  add eax, GS_MAX + 1
  imul eax, 2*sizeof(ACCEL)                             ;2*: keypad digits
  MemAlloc eax
  .if xax == NULL
    ret
  .endif
  mov pAccel, xax
  mov xdi, xax
  lea xbx, KeyBinds
  mov dIndex, 0
  mov eax, dIndex
  .while eax < dKeyCount
    mov eax, [xbx].KEYBIND.dVirt
    or eax, FVIRTKEY or FNOINVERT
    mov [xdi].ACCEL.fVirt, al
    mov eax, [xbx].KEYBIND.dKey
    mov [xdi].ACCEL.key, ax
    mov eax, [xbx].KEYBIND.dCmd
    mov [xdi].ACCEL.cmd, ax
    add xbx, sizeof(KEYBIND)
    add xdi, sizeof(ACCEL)
    inc dIndex
    mov eax, dIndex
  .endw
  lea xbx, KeyItemKeys
  mov dIndex, 0
  mov eax, dIndex
  .while eax < dKeyItemCount
    mov eax, [xbx]
    shr eax, 16
    or eax, FVIRTKEY or FNOINVERT
    mov [xdi].ACCEL.fVirt, al
    mov eax, [xbx]
    mov [xdi].ACCEL.key, ax
    mov eax, dIndex
    add eax, IDM_ITEMKEY_FIRST
    mov [xdi].ACCEL.cmd, ax
    add xbx, sizeof(DWORD)
    add xdi, sizeof(ACCEL)
    inc dIndex
    mov eax, dIndex
  .endw
  lea xbx, GsKeys
  mov dIndex, 0
  .while dIndex < GS_MAX
    mov eax, [xbx]
    .if eax != 0
      shr eax, 16
      or eax, FVIRTKEY or FNOINVERT
      mov [xdi].ACCEL.fVirt, al
      mov eax, [xbx]
      mov [xdi].ACCEL.key, ax
      mov eax, dIndex
      add eax, IDM_GS_FIRST
      mov [xdi].ACCEL.cmd, ax
      add xdi, sizeof(ACCEL)
      inc dTotal
    .endif
    add xbx, sizeof(DWORD)
    inc dIndex
  .endw

  ;Ctrl+digit: the same command for the digit of the numeric keypad, which has its own virtual key.
  ;  These entries are the last ones, so that a key assigned to Ctrl+Num0..Ctrl+Num9 has priority.
  ;  Not with <SHIFT> (the keypad sends Ins, End, ...) or <ALT> (Alt+Num enters a char code).
  mov xbx, pAccel
  m2m dIndex, dTotal, eax
  .while dIndex != 0
    movzx eax, [xbx].ACCEL.key
    movzx ecx, [xbx].ACCEL.fVirt
    mov edx, ecx
    and edx, FCONTROL or FSHIFT or FALT
    .if edx == FCONTROL && eax >= "0" && eax <= "9"
      add eax, VK_NUMPAD0 - "0"
      mov [xdi].ACCEL.key, ax
      mov [xdi].ACCEL.fVirt, cl
      movzx eax, [xbx].ACCEL.cmd
      mov [xdi].ACCEL.cmd, ax
      add xdi, sizeof(ACCEL)
      inc dTotal
    .endif
    add xbx, sizeof(ACCEL)
    dec dIndex
  .endw

  m2m hOld, hKeyAccel, xax
  xor eax, eax
  .if dTotal != 0
    invoke CreateAcceleratorTable, pAccel, dTotal
  .endif
  .if xax != 0 || dTotal == 0                           ;No key: no table
    mov hKeyAccel, xax
    mov $ObjTmpl(Application).hAccelerators, xax        ;Used by the message loop
    .if hOld != 0
      invoke DestroyAcceleratorTable, hOld              ;The HOTKEYS resource is not destroyed
    .endif
  .endif
  MemFree pAccel
  ret
KeyApply endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyInit
; Purpose:    Read the default keys (HOTKEYS of ADE.rc), apply [Keys] of ADE.ini and create the
;             accelerator table.
; Arguments:  Arg1: HOTKEYS accelerator table HANDLE (resource).
; Return:     Nothing.

KeyInit proc uses xbx xdi hDefault:HACCEL
  local pAccel:POINTER, dCount:DWORD, dIndex:DWORD

  mov dKeyDefCount, 0
  .if hDefault != 0
    invoke CopyAcceleratorTable, hDefault, NULL, 0
    .if eax > KEY_MAX
      mov eax, KEY_MAX
    .endif
    mov dCount, eax
    .if eax != 0
      imul eax, sizeof(ACCEL)
      MemAlloc eax
      .if xax != NULL
        mov pAccel, xax
        invoke CopyAcceleratorTable, hDefault, pAccel, dCount
        mov xdi, pAccel
        lea xbx, KeyDefaults
        mov dIndex, 0
        mov eax, dIndex
        .while eax < dCount
          movzx eax, [xdi].ACCEL.fVirt
          and eax, not FNOINVERT
          mov [xbx].KEYBIND.dVirt, eax
          movzx eax, [xdi].ACCEL.key
          mov [xbx].KEYBIND.dKey, eax
          movzx eax, [xdi].ACCEL.cmd
          mov [xbx].KEYBIND.dCmd, eax
          add xdi, sizeof(ACCEL)
          add xbx, sizeof(KEYBIND)
          inc dIndex
          mov eax, dIndex
        .endw
        m2m dKeyDefCount, dCount, eax
        MemFree pAccel
      .endif
    .endif
  .endif
  invoke KeyLoadIni
  invoke GsKeysLoad                                     ;Global scripts (ADE_GlobalScripts.inc)
  invoke KeyApply
  ret
KeyInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyUpdatePopup
; Purpose:    Show the current keys in the items of a popup menu (NeoMenuItem.pSCutStr). Only the
;             changed commands (and the ones changed before) are touched, the others keep the text
;             of ADE.rc.
; Arguments:  Arg1: Popup menu HANDLE.
; Return:     Nothing.

KeyUpdatePopup proc uses xbx xdi hPopup:HMENU
  local MII:MENUITEMINFO, dIndex:DWORD, cText[64]:CHR

  invoke GetMenuItemCount, hPopup
  .if SDWORD ptr eax <= 0
    ret
  .endif
  mov dIndex, eax
  .while dIndex != 0
    dec dIndex
    mov MII.cbSize, sizeof(MENUITEMINFO)
    mov MII.fMask, MIIM_DATA or MIIM_ID or MIIM_SUBMENU or MIIM_FTYPE
    mov MII.dwItemData, 0
    mov MII.hSubMenu, 0
    invoke GetMenuItemInfo, hPopup, dIndex, TRUE, addr MII
    .continue .if eax == FALSE || MII.hSubMenu != 0 || MII.dwItemData == 0
    .continue .if !(MII.fType & MFT_OWNERDRAW)          ;Not (yet) an NeoMenu item
    invoke KeyFindCmd, MII.wID
    .continue .if xax == NULL
    mov xdi, xax                                        ;xdi -> KEYCMD
    mov eax, [xdi].KEYCMD.dFlags
    .continue .if !(eax & (KCF_CUSTOM or KCF_SHOWN))
    mov xbx, MII.dwItemData                             ;xbx -> NeoMenuItem
    mov eax, MII.wID
    .continue .if [xbx].$Obj(NeoMenuItem).dID != eax

    ;Text: first key, default key or the key of the editor
    .ifBitSet [xdi].KEYCMD.dFlags, KCF_CUSTOM
      invoke KeyListText, addr cText, addr KeyBinds, dKeyCount, MII.wID, TRUE
    .else
      invoke KeyListText, addr cText, addr KeyDefaults, dKeyDefCount, MII.wID, TRUE
    .endif
    .if cText == 0 && [xdi].KEYCMD.pFixed != NULL
      invoke StrCopy, addr cText, [xdi].KEYCMD.pFixed
    .endif
    BitSet [xdi].KEYCMD.dFlags, KCF_SHOWN

    mov xax, [xbx].$Obj(NeoMenuItem).pSCutStr
    .if xax != NULL
      mov xcx, xax
      invoke StrComp, xcx, addr cText
      .continue .if eax == 0                            ;Unchanged
    .else
      .continue .if cText == 0
    .endif
    invoke StrDispose, [xbx].$Obj(NeoMenuItem).pSCutStr
    mov [xbx].$Obj(NeoMenuItem).pSCutStr, NULL
    .if cText != 0
      mov [xbx].$Obj(NeoMenuItem).pSCutStr, $invoke(StrNew, addr cText)
    .endif
    ;Measure the item again (WM_MEASUREITEM)
    mov MII.fMask, MIIM_FTYPE
    invoke SetMenuItemInfo, hPopup, dIndex, TRUE, addr MII
  .endw
  ret
KeyUpdatePopup endp



; ==================================================================================================
;    KeysPage implementation (Setup > Keys)
; ==================================================================================================

IDC_KEYS_LIST       equ   1601
IDC_KEYS_HOTKEY     equ   1602
IDC_KEYS_ASSIGN     equ   1603
IDC_KEYS_REMOVE     equ   1604
IDC_KEYS_DEFAULT    equ   1605
IDC_KEYS_ALLDEF     equ   1606
IDC_KEYS_INFO       equ   1607

; --------------------------------------------------------------------------------------------------
; Procedure:  KpSelected
; Purpose:    Get the selected command.
; Arguments:  Arg1: List view HANDLE.
; Return:     xax -> KEYCMD or NULL, ecx = Index.

KpSelected proc hList:HWND
  invoke SendMessage, hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED
  .if SDWORD ptr eax < 0 || eax >= KEY_CMD_COUNT
    xor eax, eax
    mov ecx, -1
    ret
  .endif
  mov ecx, eax
  imul eax, sizeof(KEYCMD)
  lea xdx, KeyCmds
  add xax, xdx
  ret
KpSelected endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpRowSet
; Purpose:    Show the keys of a command (KeyEdit) in the list view.
; Arguments:  Arg1: List view HANDLE.
;             Arg2: Row index = index in KeyCmds.
; Return:     Nothing.

KpRowSet proc hList:HWND, dIndex:DWORD
  local LVI:LVITEM, cText[256]:CHR

  mov eax, dIndex
  imul eax, sizeof(KEYCMD)
  lea xcx, KeyCmds
  add xax, xcx
  invoke KeyListText, addr cText, addr KeyEdit, dKeyEditCount, [xax].KEYCMD.dID, FALSE
  mov LVI.iSubItem, 1
  lea xax, cText
  mov LVI.pszText, xax
  invoke SendMessage, hList, LVM_SETITEMTEXT, dIndex, addr LVI
  ret
KpRowSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpRowsSet
; Purpose:    Show the keys of all commands.
; Arguments:  Arg1: List view HANDLE.
; Return:     Nothing.

KpRowsSet proc uses xbx hList:HWND
  xor ebx, ebx
  .while ebx < KEY_CMD_COUNT
    invoke KpRowSet, hList, ebx
    inc ebx
  .endw
  ret
KpRowsSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpRowOfCmd
; Purpose:    Show the keys of a command given by its ID.
; Arguments:  Arg1: List view HANDLE.
;             Arg2: Command ID.
; Return:     Nothing.

KpRowOfCmd proc hList:HWND, dCmd:DWORD
  invoke KeyFindCmd, dCmd
  .if xax != NULL
    lea xcx, KeyCmds
    sub xax, xcx
    xor edx, edx
    mov ecx, sizeof(KEYCMD)
    div ecx
    invoke KpRowSet, hList, eax
  .endif
  ret
KpRowOfCmd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpIsExtKey
; Purpose:    Check if a key is an extended key (HOTKEYF_EXT of the hotkey control).
; Arguments:  Arg1: Virtual key.
; Return:     eax = HOTKEYF_EXT or 0.

KpIsExtKey proc dKey:DWORD
  mov ecx, dKey
  xor eax, eax
  .if (ecx >= VK_PRIOR && ecx <= VK_DOWN) || ecx == VK_INSERT || ecx == VK_DELETE || \
      ecx == VK_DIVIDE
    mov eax, HOTKEYF_EXT
  .endif
  ret
KpIsExtKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpSelChanged
; Purpose:    Update the controls for the selected command: hotkey control (first key), buttons
;             and the default keys.
; Arguments:  Arg1: Page dialog HANDLE.
; Return:     Nothing.

KpSelChanged proc uses xbx xdi hDlg:HWND
  local cText[384]:CHR, dHotKey:DWORD, hList:HWND

  mov hList, $invoke(GetDlgItem, hDlg, IDC_KEYS_LIST)
  invoke KpSelected, hList
  mov xbx, xax                                          ;xbx -> KEYCMD or NULL
  xor edi, edi
  .if xbx != NULL
    inc edi
  .endif
  invoke GetDlgItem, hDlg, IDC_KEYS_HOTKEY
  invoke EnableWindow, xax, edi
  invoke GetDlgItem, hDlg, IDC_KEYS_ASSIGN
  invoke EnableWindow, xax, edi
  invoke GetDlgItem, hDlg, IDC_KEYS_REMOVE
  invoke EnableWindow, xax, edi
  invoke GetDlgItem, hDlg, IDC_KEYS_DEFAULT
  invoke EnableWindow, xax, edi
  .if xbx == NULL
    invoke SendDlgItemMessage, hDlg, IDC_KEYS_HOTKEY, HKM_SETHOTKEY, 0, 0
    mov dKpHotKeySet, 0
    invoke SetDlgItemText, hDlg, IDC_KEYS_INFO, NULL
    ret
  .endif

  ;First key of the command => hotkey control
  mov dHotKey, 0
  lea xdi, KeyEdit
  xor ecx, ecx
  .while ecx < dKeyEditCount
    mov eax, [xbx].KEYCMD.dID
    .if [xdi].KEYBIND.dCmd == eax
      invoke KpIsExtKey, [xdi].KEYBIND.dKey            ;ecx (counter) is not needed after .break
      mov ecx, [xdi].KEYBIND.dVirt
      .ifBitSet ecx, FSHIFT
        or eax, HOTKEYF_SHIFT
      .endif
      .ifBitSet ecx, FCONTROL
        or eax, HOTKEYF_CONTROL
      .endif
      .ifBitSet ecx, FALT
        or eax, HOTKEYF_ALT
      .endif
      shl eax, 8
      or eax, [xdi].KEYBIND.dKey
      mov dHotKey, eax
      .break
    .endif
    add xdi, sizeof(KEYBIND)
    inc ecx
  .endw
  invoke SendDlgItemMessage, hDlg, IDC_KEYS_HOTKEY, HKM_SETHOTKEY, dHotKey, 0
  m2m dKpHotKeySet, dHotKey, eax

  ;"Default: Ctrl+S   Handled by the editor: Ctrl+X"
  invoke AppTrStr, addr szKeyDefault
  invoke StrECopy, addr cText, xax
  mov xdi, xax
  invoke KeyListText, xdi, addr KeyDefaults, dKeyDefCount, [xbx].KEYCMD.dID, FALSE
  .if CHR ptr [xdi] == 0
    invoke AppTrStr, addr szKeyNone
    invoke StrCopy, xdi, xax
  .endif
  .if [xbx].KEYCMD.pFixed != NULL
    invoke StrLength, xdi
    lea xdi, [xdi + sizeof(CHR)*xax]
    invoke AppTrStr, addr szKeyEditor
    invoke StrECopy, xdi, xax
    invoke StrCopy, xax, [xbx].KEYCMD.pFixed
  .endif
  invoke SetDlgItemText, hDlg, IDC_KEYS_INFO, addr cText
  ret
KpSelChanged endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpAssign
; Purpose:    Assign the key of the hotkey control to a command. If it belongs to another
;             command, the user is asked.
; Arguments:  Arg1: Page dialog HANDLE.
;             Arg2: Row index = index in KeyCmds.
;             Arg3: TRUE: only if the hotkey control was changed by the user (pending key).
; Return:     Nothing.

KpAssign proc uses xbx xdi hDlg:HWND, dIndex:DWORD, dPendingOnly:DWORD
  local cKey[64]:CHR, hList:HWND, dVirt:DWORD, dKey:DWORD

  .if dIndex >= KEY_CMD_COUNT
    ret
  .endif
  mov hList, $invoke(GetDlgItem, hDlg, IDC_KEYS_LIST)
  mov eax, dIndex
  imul eax, sizeof(KEYCMD)
  lea xbx, KeyCmds
  add xbx, xax                                          ;xbx -> KEYCMD

  invoke SendDlgItemMessage, hDlg, IDC_KEYS_HOTKEY, HKM_GETHOTKEY, 0, 0
  and eax, 0FFFFh
  .if dPendingOnly != FALSE
    .if eax == dKpHotKeySet || al == 0
      ret                                               ;Not changed or no key
    .endif
  .endif
  mov dKpHotKeySet, eax                                 ;Assigned once
  movzx ecx, al                                         ;Virtual key
  movzx edx, ah                                         ;HOTKEYF_xxx
  .if ecx == 0
    invoke MessageBeep, MB_ICONWARNING
    ret
  .endif
  mov dKey, ecx
  mov dVirt, FVIRTKEY
  .if edx & HOTKEYF_SHIFT
    or dVirt, FSHIFT
  .endif
  .if edx & HOTKEYF_CONTROL
    or dVirt, FCONTROL
  .endif
  .if edx & HOTKEYF_ALT
    or dVirt, FALT
  .endif

  invoke KeyFindBinding, addr KeyEdit, dKeyEditCount, dVirt, dKey
  .if xax != NULL
    mov ecx, [xax].KEYBIND.dCmd
    .if ecx == [xbx].KEYCMD.dID
      ret                                               ;Already assigned to this command
    .endif
    ;Used by another command
    invoke KeyFindCmd, ecx
    mov xdi, xax                                        ;xdi -> other KEYCMD or NULL
    invoke KeyToText, addr cKey, dVirt, dKey
    .if xdi != NULL
      invoke AppMsgBoxF, hDlg, MB_YESNO or MB_ICONQUESTION, MSG_KEY_ASSIGNED, \
                        addr cKey, [xdi].KEYCMD.pText, [xbx].KEYCMD.pText
    .else
      invoke AppMsgBoxF, hDlg, MB_YESNO or MB_ICONQUESTION, MSG_KEY_ASSIGNED_OTHER, \
                        addr cKey, [xbx].KEYCMD.pText, NULL
    .endif
    .if eax != IDYES
      ret
    .endif
    invoke KeyRemove, addr KeyEdit, addr dKeyEditCount, -1, dVirt, dKey
    .if xdi != NULL
      invoke KpRowOfCmd, hList, [xdi].KEYCMD.dID
    .endif
  .endif

  invoke KeyAdd, addr KeyEdit, addr dKeyEditCount, [xbx].KEYCMD.dID, dVirt, dKey
  .if eax == FALSE
    invoke MessageBeep, MB_ICONWARNING                  ;KEY_MAX reached
  .endif
  invoke KpRowOfCmd, hList, [xbx].KEYCMD.dID
  ret
KpAssign endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KpDefault
; Purpose:    Restore the default keys of the selected command. Other commands using them lose
;             these keys.
; Arguments:  Arg1: Page dialog HANDLE.
; Return:     Nothing.

KpDefault proc uses xbx xdi hDlg:HWND
  local hList:HWND, dIndex:DWORD

  mov hList, $invoke(GetDlgItem, hDlg, IDC_KEYS_LIST)
  invoke KpSelected, hList
  .if xax == NULL
    ret
  .endif
  mov xbx, xax                                          ;xbx -> KEYCMD
  invoke KeyRemove, addr KeyEdit, addr dKeyEditCount, [xbx].KEYCMD.dID, -1, 0
  lea xdi, KeyDefaults
  mov dIndex, 0
  mov eax, dIndex
  .while eax < dKeyDefCount
    mov eax, [xbx].KEYCMD.dID
    .if [xdi].KEYBIND.dCmd == eax
      invoke KeyRemove, addr KeyEdit, addr dKeyEditCount, -1, [xdi].KEYBIND.dVirt, \
                        [xdi].KEYBIND.dKey
      invoke KeyAdd, addr KeyEdit, addr dKeyEditCount, [xdi].KEYBIND.dCmd, \
                     [xdi].KEYBIND.dVirt, [xdi].KEYBIND.dKey
    .endif
    add xdi, sizeof(KEYBIND)
    inc dIndex
    mov eax, dIndex
  .endw
  invoke KpRowsSet, hList
  ret
KpDefault endp

; --------------------------------------------------------------------------------------------------
; Method:     KeysPage.CtlsGet
; Purpose:    Apply the keys: KeyEdit => KeyBinds, [Keys] of ADE.ini and the accelerator table.
; Arguments:  None.
; Return:     eax = TRUE.

Method KeysPage.CtlsGet, uses xsi
  local dIndex:DWORD

  SetObject xsi
  .if [xsi].hWnd != 0
    ;A key entered without Assign is assigned too
    invoke GetDlgItem, [xsi].hWnd, IDC_KEYS_LIST
    invoke KpSelected, xax
    mov dIndex, ecx
    invoke KpAssign, [xsi].hWnd, dIndex, TRUE
    invoke KeyCopy, addr KeyBinds, addr dKeyCount, addr KeyEdit, dKeyEditCount
    invoke KeySaveIni
    invoke KeyApply
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     KeysPage.CtlsSet
; Purpose:    Fill the list view with the commands and their keys (working copy KeyEdit).
; Arguments:  None.
; Return:     eax = TRUE.

Method KeysPage.CtlsSet, uses xbx xdi xsi
  local LVC:LVCOLUMN, LVI:LVITEM, Rect:RECT, hList:HWND, dIndex:DWORD

  SetObject xsi
  invoke KeyCopy, addr KeyEdit, addr dKeyEditCount, addr KeyBinds, dKeyCount
  mov hList, $invoke(GetDlgItem, [xsi].hWnd, IDC_KEYS_LIST)
  invoke SendMessage, hList, LVM_SETEXTENDEDLISTVIEWSTYLE, \
                      LVS_EX_FULLROWSELECT or LVS_EX_GRIDLINES, \
                      LVS_EX_FULLROWSELECT or LVS_EX_GRIDLINES
  invoke SendMessage, hList, LVM_DELETEALLITEMS, 0, 0

  ;Columns: Command 50%, Keys the rest
  invoke SendMessage, hList, LVM_DELETECOLUMN, 1, 0
  invoke SendMessage, hList, LVM_DELETECOLUMN, 0, 0
  invoke GetClientRect, hList, addr Rect
  invoke AdeMetric, SM_CXVSCROLL
  mov ecx, Rect.right
  sub ecx, eax
  mov ebx, ecx
  shr ecx, 1
  sub ebx, ecx
  mov LVC.mask_, LVCF_TEXT or LVCF_WIDTH
  mov LVC.cx_, ecx
  invoke AppTrStr, addr szKeyColCmd
  mov LVC.pszText, xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, 0, addr LVC
  mov LVC.cx_, ebx
  invoke AppTrStr, addr szKeyColKeys
  mov LVC.pszText, xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, 1, addr LVC

  ;Rows in the order of KeyCmds
  lea xdi, KeyCmds
  mov dIndex, 0
  .while dIndex < KEY_CMD_COUNT
    mov LVI.mask_, LVIF_TEXT
    m2m LVI.iItem, dIndex, eax
    mov LVI.iSubItem, 0
    invoke AppTrStr, [xdi].KEYCMD.pText
    mov LVI.pszText, xax
    invoke SendMessage, hList, LVM_INSERTITEM, 0, addr LVI
    invoke KpRowSet, hList, dIndex
    add xdi, sizeof(KEYCMD)
    inc dIndex
  .endw

  ;Select the first row
  mov LVI.stateMask, LVIS_SELECTED or LVIS_FOCUSED
  mov LVI.state, LVIS_SELECTED or LVIS_FOCUSED
  invoke SendMessage, hList, LVM_SETITEMSTATE, 0, addr LVI
  invoke KpSelChanged, [xsi].hWnd
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     KeysPage.OnCommand
; Purpose:    Event procedure for WM_COMMAND message: Assign, Remove, Default and All defaults.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method KeysPage.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD

  ANNOTATION use:lParam

  SetObject xsi
  mov eax, DWORD ptr wParam
  shr eax, 16
  .if eax != BN_CLICKED
    mov eax, 1
    ExitMethod
  .endif
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_KEYS_LIST)
  movzx eax, WORD ptr wParam
  .if eax == IDC_KEYS_ASSIGN
    invoke KpSelected, xbx
    mov dIndex, ecx
    invoke KpAssign, [xsi].hWnd, dIndex, FALSE
  .elseif eax == IDC_KEYS_REMOVE
    invoke KpSelected, xbx
    .if xax != NULL
      mov dIndex, ecx
      invoke KeyRemove, addr KeyEdit, addr dKeyEditCount, [xax].KEYCMD.dID, -1, 0
      invoke KpRowSet, xbx, dIndex
      invoke SendDlgItemMessage, [xsi].hWnd, IDC_KEYS_HOTKEY, HKM_SETHOTKEY, 0, 0
    .endif
  .elseif eax == IDC_KEYS_DEFAULT
    invoke KpDefault, [xsi].hWnd
    invoke KpSelChanged, [xsi].hWnd
  .elseif eax == IDC_KEYS_ALLDEF
    invoke KeyCopy, addr KeyEdit, addr dKeyEditCount, addr KeyDefaults, dKeyDefCount
    invoke KpRowsSet, xbx
    invoke KpSelChanged, [xsi].hWnd
  .else
    mov eax, 1
    ExitMethod
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     KeysPage.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message: selection of the list view. A double click
;             moves the focus to the hotkey control.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> NMHDR).
; Return:     eax = Zero.

Method KeysPage.OnNotify, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam

  SetObject xsi
  mov xbx, lParam
  .if [xbx].NMHDR.idFrom == IDC_KEYS_LIST
    .if [xbx].NMHDR.code == LVN_ITEMCHANGED
      .ifBitSet [xbx].NMLISTVIEW.uChanged, LVIF_STATE
        mov eax, [xbx].NMLISTVIEW.uNewState
        xor eax, [xbx].NMLISTVIEW.uOldState
        .ifBitSet eax, LVIS_SELECTED
          .ifBitSet [xbx].NMLISTVIEW.uOldState, LVIS_SELECTED
            ;The row is left: a key entered without Assign is assigned to it
            invoke KpAssign, [xsi].hWnd, [xbx].NMLISTVIEW.iItem, TRUE
          .endif
          invoke KpSelChanged, [xsi].hWnd
        .endif
      .endif
    .elseif [xbx].NMHDR.code == NM_DBLCLK
      invoke GetDlgItem, [xsi].hWnd, IDC_KEYS_HOTKEY
      invoke SetFocus, xax
    .endif
  .endif
  xor eax, eax
MethodEnd



; ==================================================================================================
;    Keys of the Solution Manager items (files, commands and scripts)
;    An item key is stored in PROJECTITEM.dItemKey as (ACCEL.fVirt modifiers << 16) | virtual key
;    and in the project or solution file as "Key":"Ctrl+Alt+M". Each different key gets the
;    command IDM_ITEMKEY_FIRST + n. When it is pressed, an item with this key is launched like a
;    double click (KeyItemByCmd): the one of the active project, else the one of the project of
;    the selected item, else the first one of the tree. A key used by a command of Setup > Keys
;    has priority. A key is unique within a project (or within the items of the solution that are
;    not in a project), different projects can use the same key.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemToText
; Purpose:    Write the name of an item key, e.g. "Ctrl+Alt+M".
; Arguments:  Arg1: -> Destination (at least 32 CHRs).
;             Arg2: Item key.
; Return:     Nothing.

KeyItemToText proc pDest:PSTRING, dKey:DWORD
  local dVirt:DWORD, dVK:DWORD

  mov eax, dKey
  shr eax, 16
  mov dVirt, eax
  movzx eax, WORD ptr dKey
  mov dVK, eax
  invoke KeyToText, pDest, dVirt, dVK
  ret
KeyItemToText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemFromHotKey
; Purpose:    Convert the value of a hotkey control (HKM_GETHOTKEY) to an item key.
; Arguments:  Arg1: Hotkey control value.
; Return:     eax = Item key or 0.

KeyItemFromHotKey proc dHotKey:DWORD
  movzx ecx, BYTE ptr dHotKey                           ;Virtual key
  movzx edx, BYTE ptr dHotKey[1]                        ;HOTKEYF_xxx
  xor eax, eax
  .if ecx != 0
    .if edx & HOTKEYF_SHIFT
      or eax, FSHIFT
    .endif
    .if edx & HOTKEYF_CONTROL
      or eax, FCONTROL
    .endif
    .if edx & HOTKEYF_ALT
      or eax, FALT
    .endif
    shl eax, 16
    or eax, ecx
  .endif
  ret
KeyItemFromHotKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemToHotKey
; Purpose:    Convert an item key to the value of a hotkey control (HKM_SETHOTKEY).
; Arguments:  Arg1: Item key.
; Return:     eax = Hotkey control value or 0.

KeyItemToHotKey proc uses xbx dKey:DWORD
  movzx ebx, WORD ptr dKey
  .if ebx == 0
    xor eax, eax
    ret
  .endif
  invoke KpIsExtKey, ebx
  mov ecx, dKey
  shr ecx, 16
  .if ecx & FSHIFT
    or eax, HOTKEYF_SHIFT
  .endif
  .if ecx & FCONTROL
    or eax, HOTKEYF_CONTROL
  .endif
  .if ecx & FALT
    or eax, HOTKEYF_ALT
  .endif
  shl eax, 8
  or eax, ebx
  ret
KeyItemToHotKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemLoad
; Purpose:    Read "Key" of a file entry of a project or solution file into a new item.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM of the new item (0 => nothing is done).
;             Arg3: -> Json object.
;             Arg4: -> JSON_PROPERTY of the file entry.
; Return:     Nothing.

KeyItemLoad proc uses xbx xsi pSlnMgr:POINTER, hItem:HTREEITEM, pJson:POINTER, pEntry:POINTER
  local cText[64]:CHR, pItem:POINTER, pValue:PSTRING

  .if hItem == 0
    ret
  .endif
  mov xsi, pSlnMgr
  mov xbx, pJson
  OCall xsi::SolutionManager.GetItemData, hItem
  .if xax == NULL
    ret
  .endif
  mov pItem, xax
  JsonValue pEntry, addr szKey                          ;Uses xbx -> Json
  .if xax != NULL
    mov pValue, xax
    invoke StrCCopy, addr cText, pValue, lengthof cText - 1 ;KeyFromText changes the string
    invoke KeyFromText, addr cText
    .if eax != 0
      and eax, FCONTROL or FSHIFT or FALT
      shl eax, 16
      or eax, ecx
      mov xcx, pItem
      mov [xcx].PROJECTITEM.dItemKey, eax
    .endif
  .endif
  ret
KeyItemLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyTreeFind
; Purpose:    Find the first item of a branch with a key (recursive).
; Arguments:  Arg1: TreeView HANDLE.
;             Arg2: HTREEITEM of the branch.
;             Arg3: Item key.
;             Arg4: HTREEITEM that is skipped or 0.
;             Arg5: TRUE: the projects are not searched (items of the solution only).
; Return:     xax = HTREEITEM or 0.

KeyTreeFind proc uses xbx hTView:HWND, hParent:HTREEITEM, dKey:DWORD, hSkip:HTREEITEM, \
                          dNoProjects:DWORD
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
    .if xcx != NULL
      mov edx, [xcx].PROJECTITEM.dType
      .if xbx != hSkip && (edx == PIT_FILE || edx == PIT_COMMAND || edx == PIT_SCRIPT)
        mov eax, dKey
        .if eax == [xcx].PROJECTITEM.dItemKey
          mov xax, xbx
          ret
        .endif
      .endif
    .else
      mov edx, -1
    .endif
    .if dNoProjects == FALSE || edx != PIT_PROJECT
      invoke KeyTreeFind, hTView, xbx, dKey, hSkip, dNoProjects
      .if xax != 0
        ret
      .endif
    .endif
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  ret
KeyTreeFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyTreeCollect
; Purpose:    Add the different keys of the items of a branch to an array (recursive).
; Arguments:  Arg1: TreeView HANDLE.
;             Arg2: HTREEITEM of the branch.
;             Arg3: -> DWORD array (KEY_ITEM_MAX entries).
;             Arg4: -> Number of entries.
; Return:     Nothing.

KeyTreeCollect proc uses xbx xdi hTView:HWND, hParent:HTREEITEM, pKeys:POINTER, pCount:POINTER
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
    .if xcx != NULL
      mov edx, [xcx].PROJECTITEM.dItemKey
      mov eax, [xcx].PROJECTITEM.dType
      .if edx != 0 && (eax == PIT_FILE || eax == PIT_COMMAND || eax == PIT_SCRIPT)
        ;Already in the array?
        mov xdi, pKeys
        mov xax, pCount
        mov ecx, [xax]
        .while ecx != 0
          .break .if [xdi] == edx
          add xdi, sizeof(DWORD)
          dec ecx
        .endw
        .if ecx == 0                                    ;Not found
          mov xax, pCount
          .if DWORD ptr [xax] < KEY_ITEM_MAX
            mov [xdi], edx
            inc DWORD ptr [xax]
          .endif
        .endif
      .endif
    .endif
    invoke KeyTreeCollect, hTView, xbx, pKeys, pCount
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  ret
KeyTreeCollect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemsUpdate
; Purpose:    Collect the keys of the Solution Manager items. If they changed, the accelerator
;             table is created again.
; Arguments:  None.
; Return:     Nothing.

KeyItemsUpdate proc uses xbx
  local NewKeys[KEY_ITEM_MAX]:DWORD, dNewCount:DWORD, dBytes:DWORD

  mov dNewCount, 0
  lea xbx, $ObjTmpl(Application).SlnMgr
  .if [xbx].$Obj(SolutionManager).TView.hWnd != 0
    invoke KeyTreeCollect, [xbx].$Obj(SolutionManager).TView.hWnd, TVI_ROOT, addr NewKeys, \
                           addr dNewCount
  .endif
  ;Changed?
  mov eax, dNewCount
  .if eax == dKeyItemCount
    shl eax, 2
    mov dBytes, eax
    invoke MemComp, addr NewKeys, addr KeyItemKeys, dBytes
    .if eax == 0
      ret
    .endif
  .endif
  mov eax, dNewCount
  mov dKeyItemCount, eax
  .if eax != 0
    shl eax, 2
    invoke MemClone, addr KeyItemKeys, addr NewKeys, eax
  .endif
  invoke KeyApply
  ret
KeyItemsUpdate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemByCmd
; Purpose:    Find the item that belongs to a command IDM_ITEMKEY_FIRST + n. Several projects can
;             use the same key. The item of the active project is used, else the one of the
;             project of the selected item, else the first one of the tree.
; Arguments:  Arg1: Command ID.
; Return:     xax = HTREEITEM or 0 (a beep is given), ecx = PIT_xxx.

KeyItemByCmd proc uses xbx dCmd:DWORD
  local Item:TVITEM, dKey:DWORD, hTView:HWND, hFound:HTREEITEM

  mov eax, dCmd
  sub eax, IDM_ITEMKEY_FIRST
  .if eax < dKeyItemCount
    lea xbx, $ObjTmpl(Application).SlnMgr
    lea xcx, KeyItemKeys
    mov eax, DWORD ptr [xcx + sizeof(DWORD)*xax]
    mov dKey, eax
    m2m hTView, [xbx].$Obj(SolutionManager).TView.hWnd, xax
    mov hFound, 0
    ;1. Active project
    .if hSlnActiveProj != 0
      invoke KeyTreeFind, hTView, hSlnActiveProj, dKey, 0, FALSE
      mov hFound, xax
    .endif
    ;2. Project of the selected item
    .if hFound == 0
      invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_CARET, 0
      OCall xbx::SolutionManager.GetProjectOf, xax
      .if xax != 0 && xax != hSlnActiveProj
        invoke KeyTreeFind, hTView, xax, dKey, 0, FALSE
        mov hFound, xax
      .endif
    .endif
    ;3. First item of the tree
    .if hFound == 0
      invoke KeyTreeFind, hTView, TVI_ROOT, dKey, 0, FALSE
      mov hFound, xax
    .endif
    mov xax, hFound
    .if xax != 0
      mov Item.hItem, xax
      mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
      mov Item.lParam, 0
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
      mov xcx, Item.lParam
      mov ecx, [xcx].PROJECTITEM.dType
      mov xax, Item.hItem
      ret
    .endif
  .endif
  invoke MessageBeep, MB_ICONWARNING                    ;The item no longer exists
  xor eax, eax
  xor ecx, ecx
  ret
KeyItemByCmd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyItemCheck
; Purpose:    Check the key of an item before it is set (item properties dialog).
;             - Used by a command (Setup > Keys): the user is told, the key is refused.
;             - Used by another item of the same project (or, for an item of the solution that is
;               not in a project, by another such item): the user is asked if it should move to
;               this item. If yes, the other item loses it and its project (or the solution)
;               becomes dirty. Other projects can use the same key (see KeyItemByCmd).
; Arguments:  Arg1: Dialog HANDLE (owner of the messages).
;             Arg2: HTREEITEM of the item.
;             Arg3: Item key.
; Return:     eax = TRUE if the key can be set.

KeyItemCheck proc uses xbx xdi xsi hDlg:HWND, hItem:HTREEITEM, dKey:DWORD
  local cKey[64]:CHR, dVirt:DWORD, dVK:DWORD, hOther:HTREEITEM

  .if dKey == 0
    mov eax, TRUE
    ret
  .endif
  invoke KeyItemToText, addr cKey, dKey
  mov eax, dKey
  shr eax, 16
  mov dVirt, eax
  movzx eax, WORD ptr dKey
  mov dVK, eax

  ;Command?
  invoke KeyFindBinding, addr KeyBinds, dKeyCount, dVirt, dVK
  .if xax != NULL
    invoke KeyFindCmd, [xax].KEYBIND.dCmd
    mov xdi, xax
    .if xdi != NULL
      invoke AppMsgBoxF, hDlg, MB_OK or MB_ICONWARNING, MSG_KEY_USED_CMD, \
                        addr cKey, [xdi].KEYCMD.pText, NULL
    .else
      invoke AppMsgBoxF, hDlg, MB_OK or MB_ICONWARNING, MSG_KEY_USED_CMD, \
                        addr cKey, $OfsCStr("?"), NULL
    .endif
    xor eax, eax
    ret
  .endif

  ;Other item of the same project?
  lea xbx, $ObjTmpl(Application).SlnMgr
  OCall xbx::SolutionManager.GetProjectOf, hItem
  .if xax != 0
    invoke KeyTreeFind, [xbx].$Obj(SolutionManager).TView.hWnd, xax, dKey, hItem, FALSE
  .else                                                 ;Item of the solution
    invoke KeyTreeFind, [xbx].$Obj(SolutionManager).TView.hWnd, TVI_ROOT, dKey, hItem, TRUE
  .endif
  .if xax != 0
    mov hOther, xax
    OCall xbx::SolutionManager.GetItemData, hOther
    mov xdi, xax
    invoke AppMsgBoxF, hDlg, MB_YESNO or MB_ICONQUESTION, MSG_KEY_USED_ITEM, \
                      addr cKey, [xdi].PROJECTITEM.pDispName, NULL
    .if eax != IDYES
      xor eax, eax
      ret
    .endif
    mov [xdi].PROJECTITEM.dItemKey, 0
    OCall xbx::SolutionManager.MarkDirty, hOther        ;Its project or the solution
  .endif
  mov eax, TRUE
  ret
KeyItemCheck endp
