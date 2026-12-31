; ==================================================================================================
; Title:      RibbonApp_Keys.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application: keyboard shortcuts.
; Notes:      - Table KeyDefs is the only place where the shortcuts are defined. It is used for the
;               accelerators and for the titles of the tooltips.
;             - The edit keys are handled by the control that has the focus: the text or an edit field
;               of the ribbon. They are only shown in the tooltips.
; ==================================================================================================


KEY_NATIVE                    equ   0FFh                ;No accelerator

KEY_DEF struct
  pTitle      PSTRINGW  NULL                            ;Tooltip title, NULL = additional key
  dCommandID  DWORD     0
  wKey        WORD      0                               ;VK_xxx or uppercase letter
  wFlags      WORD      0                               ;FCONTROL, FSHIFT, ... or KEY_NATIVE
KEY_DEF ends

.const
CStrW wKeyNew,        "New (Ctrl+N)"
CStrW wKeyOpen,       "Open (Ctrl+O)"
CStrW wKeySave,       "Save (Ctrl+S)"
CStrW wKeySaveAs,     "Save as (F12)"
CStrW wKeyPrint,      "Print (Ctrl+P)"
CStrW wKeyCut,        "Cut (Ctrl+X)"
CStrW wKeyCopy,       "Copy (Ctrl+C)"
CStrW wKeyPaste,      "Paste (Ctrl+V)"
CStrW wKeySelectAll,  "Select all (Ctrl+A)"
CStrW wKeyDelete,     "Delete (Del)"
CStrW wKeyUndo,       "Undo (Ctrl+Z)"
CStrW wKeyRedo,       "Redo (Ctrl+Y)"
CStrW wKeyBullets,    "Bullets (Ctrl+Shift+L)"
CStrW wKeyLeft,       "Align left (Ctrl+L)"
CStrW wKeyCenter,     "Center (Ctrl+E)"
CStrW wKeyRight,      "Align right (Ctrl+R)"
CStrW wKeyIndent,     "Increase indent (Ctrl+M)"
CStrW wKeyOutdent,    "Decrease indent (Ctrl+Shift+M)"
CStrW wKeyZoomIn,     "Zoom in (Ctrl++)"
CStrW wKeyZoomOut,    "Zoom out (Ctrl+-)"
CStrW wKeyDrawing,    "Drawing (Ctrl+D)"
CStrW wKeyHelp,       "Help (F1)"

align @WordSize
KeyDefs KEY_DEF {offset wKeyNew,       IDM_NEW,        "N",             FCONTROL}
        KEY_DEF {offset wKeyOpen,      IDM_OPEN,       "O",             FCONTROL}
        KEY_DEF {offset wKeySave,      IDM_SAVE,       "S",             FCONTROL}
        KEY_DEF {offset wKeySaveAs,    IDM_SAVEAS,     VK_F12,          0}
        KEY_DEF {offset wKeyPrint,     IDM_PRINT,      "P",             FCONTROL}
        KEY_DEF {offset wKeyCut,       IDM_CUT,        "X",             KEY_NATIVE}
        KEY_DEF {offset wKeyCopy,      IDM_COPY,       "C",             KEY_NATIVE}
        KEY_DEF {offset wKeyPaste,     IDM_PASTE,      "V",             KEY_NATIVE}
        KEY_DEF {offset wKeySelectAll, IDM_SELECTALL,  "A",             KEY_NATIVE}
        KEY_DEF {offset wKeyDelete,    IDM_DELETE,     VK_DELETE,       KEY_NATIVE}
        KEY_DEF {offset wKeyUndo,      IDM_UNDO,       "Z",             KEY_NATIVE}
        KEY_DEF {offset wKeyRedo,      IDM_REDO,       "Y",             KEY_NATIVE}
        KEY_DEF {offset wKeyBullets,   IDM_BULLETS,    "L",             FCONTROL or FSHIFT}
        KEY_DEF {offset wKeyLeft,      IDM_LEFT,       "L",             FCONTROL}
        KEY_DEF {offset wKeyCenter,    IDM_CENTER,     "E",             FCONTROL}
        KEY_DEF {offset wKeyRight,     IDM_RIGHT,      "R",             FCONTROL}
        KEY_DEF {offset wKeyIndent,    IDM_INDENT,     "M",             FCONTROL}
        KEY_DEF {offset wKeyOutdent,   IDM_OUTDENT,    "M",             FCONTROL or FSHIFT}
        KEY_DEF {offset wKeyZoomIn,    IDM_ZOOMIN,     VK_ADD,          FCONTROL}
        KEY_DEF {NULL,                 IDM_ZOOMIN,     VK_OEM_PLUS,     FCONTROL}
        KEY_DEF {offset wKeyZoomOut,   IDM_ZOOMOUT,    VK_SUBTRACT,     FCONTROL}
        KEY_DEF {NULL,                 IDM_ZOOMOUT,    VK_OEM_MINUS,    FCONTROL}
        KEY_DEF {offset wKeyDrawing,   IDM_DRAWING,    "D",             FCONTROL}
        KEY_DEF {offset wKeyHelp,      IDM_HELP,       VK_F1,           0}
KEY_COUNT equ ($ - offset KeyDefs)/sizeof(KEY_DEF)

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.KeysCreate
; Purpose:    Create the accelerator table. It is used by the message loop, see SdiApp.Run.
; Arguments:  None.
; Return:     Nothing.

Method Application.KeysCreate, uses xsi
  local Accels[KEY_COUNT]:ACCEL

  SetObject xsi
  lea xcx, KeyDefs
  lea xdx, Accels
  mov eax, KEY_COUNT
  .repeat
    .if [xcx].KEY_DEF.wFlags != KEY_NATIVE
      push xax
      mov ax, [xcx].KEY_DEF.wFlags
      or al, FVIRTKEY
      mov [xdx].ACCEL.fVirt, al
      mov ax, [xcx].KEY_DEF.wKey
      mov [xdx].ACCEL.key, ax
      mov eax, [xcx].KEY_DEF.dCommandID
      mov [xdx].ACCEL.cmd, ax
      pop xax
      add xdx, sizeof(ACCEL)
    .endif
    add xcx, sizeof(KEY_DEF)
    dec eax
  .until ZERO?
  lea xax, Accels
  sub xdx, xax
  mov eax, edx
  xor edx, edx
  mov ecx, sizeof(ACCEL)
  div ecx
  mov [xsi].hAccelerators, $invoke(CreateAcceleratorTable, addr Accels, eax)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.KeysGetTitle
; Purpose:    Return the tooltip title of a command, that contains its shortcut.
; Arguments:  Arg1: Command ID.
; Return:     xax -> WIDE title or NULL if the command has no shortcut.

Method Application.KeysGetTitle,, dCommandID:DWORD
  lea xcx, KeyDefs
  mov edx, KEY_COUNT
  .repeat
    mov eax, dCommandID
    .if eax == [xcx].KEY_DEF.dCommandID
      mov xax, [xcx].KEY_DEF.pTitle
      ExitMethod
    .endif
    add xcx, sizeof(KEY_DEF)
    dec edx
  .until ZERO?
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.KeysShow
; Purpose:    Let the ribbon ask for the tooltip titles of all commands with a shortcut.
; Arguments:  None.
; Return:     Nothing.

Method Application.KeysShow, uses xbx xdi xsi
  SetObject xsi
  lea xbx, KeyDefs
  mov edi, KEY_COUNT
  .repeat
    OCall xsi.Invalidate, [xbx].KEY_DEF.dCommandID, UI_INVALIDATIONS_PROPERTY, \
                          offset UI_PKEY_TooltipTitle
    add xbx, sizeof(KEY_DEF)
    dec edi
  .until ZERO?
MethodEnd
