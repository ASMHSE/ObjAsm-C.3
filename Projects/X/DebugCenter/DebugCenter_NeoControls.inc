; ==================================================================================================
; Title:      DebugCenter_NeoControls.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter: bars of the main window, made of NeoUX controls.
; Notes:      - Taken from ADE_NeoControls.inc.
;             - The Neo controls understand the messages of the Windows controls. The objects here add
;               what DebugCenter needs in addition.
; ==================================================================================================


DcControlID        equ   0

DC_BAND_GRIP       equ   16                            ;Gripper and borders of a rebar band, 96 DPI
DC_BAND_CHEVRON    equ   16                            ;Chevron button of a rebar band, 96 DPI
DC_SB_GRIP         equ   17                            ;Size grip of the statusbar
DC_SB_SUBCLASS_ID  equ   1

SBT_SUNKEN          equ   0                             ;Default style of a statusbar part

DEF_TOOLBAR struc
  xCtlID        XWORD     ?   ;Control ID
  dStyle        DWORD     ?   ;Style
  dExStyle      DWORD     ?   ;Extended style
  pTitle        PSTRING   ?   ;-> Window caption
  union
    rect        RECT      {}
    struct
      sdPosX    SDWORD    ?   ;X position
      sdPosY    SDWORD    ?   ;Y position
      dWidth    DWORD     ?   ;Width
      dHeight   DWORD     ?   ;Height
    ends
  ends
  dCount        DWORD     ?   ;Button count
DEF_TOOLBAR ends
PDEF_TOOLBAR typedef ptr DEF_TOOLBAR

DEF_STATUSBAR struc
  xCtlID        XWORD     ?   ;Control ID
  dStyle        DWORD     ?   ;Style
  dExStyle      DWORD     ?   ;Extended style
  dCount        DWORD     ?   ;Part count
DEF_STATUSBAR ends
PDEF_STATUSBAR typedef ptr DEF_STATUSBAR

DEF_STATUSBAR_PART struc
  dMaxWidth     DWORD     ?   ;Maximal width of the part in pixel
  dMinWidth     DWORD     ?   ;-2 => disappears; +2 => minimal width
  dPriority     DWORD     ?   ;Shrink/Expansion order (0 is the first that shrinks)
  dStyle        DWORD     ?   ;SBT_SUNKEN, SBT_NOBORDERS, SBT_POPOUT, SBT_OWNERDRAW
  pTipText      PSTRING   ?   ;-> Tooltip string or NULL
DEF_STATUSBAR_PART ends
PDEF_STATUSBAR_PART typedef ptr DEF_STATUSBAR_PART

; --------------------------------------------------------------------------------------------------

Object DcStatusbar, DcControlID, WinPrimer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, PDEF_STATUSBAR
  StaticMethod      SetPartText,    DWORD, PSTRING, DWORD
  StaticMethod      SetPartWidths

  DefineVariable    pDefStruc,      PDEF_STATUSBAR, NULL
  DefineVariable    pDataArray,     POINTER,        NULL    ;Part widths and positions
ObjectEnd

Object DcToolbar, DcControlID, WinPrimer
  RedefineMethod    Done
  StaticMethod      HandleNotify,   POINTER                 ;-> NMHDR
  RedefineMethod    Init,           POINTER, HWND, PDEF_TOOLBAR, $ObjPtr(MaskedImageList)
  StaticMethod      ResetButtons
  StaticMethod      SetBtnText,     DWORD, PSTRING          ;Command ID, -> Text

  DefineVariable    pDefStruc,      PDEF_TOOLBAR,   NULL    ;-> Initial button definition
  DefineVariable    pBtnTexts,      POINTER,        NULL    ;-> Array of button text PSTRINGs
ObjectEnd

Object DcRebar, DcControlID, WinPrimer
  StaticMethod      ChevronMenu,    POINTER                 ;-> NMREBARCHEVRON
  StaticMethod      GetBandIndex,   HWND                    ;Child window
  StaticMethod      HandleNotify,   POINTER                 ;-> NMHDR
  RedefineMethod    Init,           POINTER, HWND
  StaticMethod      InsertBand,     HWND                    ;Toolbar
  StaticMethod      UpdateBand,     HWND                    ;Toolbar
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     DcMdiButtons
; Purpose:    Minimize, restore and close button of a maximized MDI child. Windows shows them in the
;             menu bar of the frame window, but the menu of DebugCenter is in the caption. See MdiButtonsPlace.

DC_MDIBTN_WIDTH    equ   40                            ;Width of a button, 96 DPI
DC_MDIBTN_COUNT    equ   3                             ;Parts: 1 = minimize, 2 = restore, 3 = close

CStr szDcMdiButtonsClass, "OAC_DcMdiButtons"

Object DcMdiButtons, DcControlID, NeoControl
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  VirtualMethod     GetPartRect,    DWORD, PRECT
  RedefineMethod    Init,           POINTER, HWND, PDEF_NEOCONTROL
  VirtualMethod     PaintLine,      SDWORD, SDWORD, SDWORD, SDWORD, COLORREF
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  VirtualMethod     UpdateTips
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  Embed             Tip,            NeoTooltip

  RedefineVariable  pClassName,     offset szDcMdiButtonsClass
ObjectEnd

DcStatusbarProc    proto :HWND, :DWORD, :WPARAM, :LPARAM, :UINT_PTR, :DWORD_PTR

