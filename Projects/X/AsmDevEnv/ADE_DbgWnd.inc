; ==================================================================================================
; Title:      ADE_DbgWnd.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - debugger window: registers, variables, call
;             stack and memory of the stopped program.
; Notes:      - Tool window owned by the main window. It has four
;               panes (child windows with a scroll bar). The panes are in a NeoDock: the user moves them
;               by their tabs, also into floating windows, and sizes them. Buttons and filter are
;               NeoButtons and a NeoEdit. The content comes
;               from the engine thread (DBG_ROWS, ADE_Debugger.inc).
;             - The window is a NeoWindow: its caption shows the name of the program and has the
;               buttons of the Debug toolbar. The row below it shows the location
;               (function, file, line, source text).
;             - While a pane is drawn, its clickable areas are recorded (DBG_HOT). A click looks for
;               the last recorded area at its position.
;             - Values that have changed since the previous stop are red.
;             - Registers: buttons for the register sets and for the elements of the vectors. Click on
;               a flag: change it. Click on a register: show the memory it points to.
;             - Variables: click on a name with an arrow: expand or collapse. Click on a pointer: show
;               the memory. Filter and "Changed only" reduce the list.
;             - Double click on a value or <ENTER>: change it (decimal, 0x1F or 1Fh, expressions).
;               <ENTER> accepts, <ESC> cancels. In a vector register one element is changed.
;             - Call stack: click = source line and local variables of that function.
;             - Memory: double click on the title = enter an address or expression.
;             - It is shown when the program stops and hidden at the end of the session. Closing it
;               keeps it hidden until Debug > Debugger window (Ctrl+Alt+D).
;             - ADE.ini [Debugger]: Position=left,top,width,height, Layout (NDKM_SAVE), Registers,
;               VectorFormat, Dark.
; ==================================================================================================


;Panes. DBGP_FRAME is the window itself (title bar).
DBGP_REGISTERS      equ   0
DBGP_VARIABLES      equ   1
DBGP_STACK          equ   2
DBGP_MEMORY         equ   3
DBGP_FRAME          equ   4
DBGP_COUNT          equ   5

;Sizes [px at 96 dpi]
DBGW_BAR            equ   34                            ;Button bar of a pane
DBGW_HEAD           equ   24                            ;Column titles
DBGW_ROW            equ   21
DBGW_BUTTON         equ   21                            ;Drawn button
DBGW_CONTROL        equ   29                            ;NeoButton, NeoEdit with the space for the focus
DBGW_PAD            equ   8
DBGW_WHERE          equ   24                            ;Location below the caption
DBGW_FONT           equ   13
DBGW_NAMECOL        equ   50                            ;Register names

IDC_DBG_FILTER      equ   200
IDC_DBG_DOCK        equ   201
IDC_DBG_PANE        equ   210                           ;+ DBGP_xxx, saved in the layout: don't change
IDC_DBG_BUTTON      equ   220                           ;+ DBGB_xxx

;Buttons
DBGB_SET            equ   0                             ;+ bit of the register set
DBGB_CHANGED        equ   7
DBGB_COUNT          equ   8

DBGY_COUNT          equ   7                             ;Commands of the caption, IDM_DBG_START + index
IDC_DBG_CAPBAR      equ   232                           ;Toolbar in the caption
IDC_DBG_WHERE       equ   231                           ;Location

;Clickable areas
DBGH_NONE           equ   0
DBGH_VALUE          equ   1                             ;dList, dIndex, dCell: change, follow a pointer
DBGH_EXPAND         equ   2                             ;dList, dIndex
DBGH_SECTION        equ   3                             ;dList
DBGH_FORMAT         equ   5                             ;dIndex = DBGV_xxx
DBGH_FLAG           equ   6                             ;dIndex = row, dCell = bit
DBGH_FRAME          equ   7                             ;dIndex = stack frame
DBGH_MEMADDR        equ   11
DBGH_ROW            equ   12                            ;dList, dIndex: only select

DBG_HOT struct
  Area              RECT      <>
  dCmd              DWORD     ?
  dList             DWORD     ?
  dIndex            DWORD     ?
  dCell             DWORD     ?
DBG_HOT ends

DBG_HOT_MAX         equ   900                           ;Per pane

DBG_COLORS struct
  Bk                DWORD     ?
  Alt               DWORD     ?                         ;Every second row
  Head              DWORD     ?
  Line              DWORD     ?
  Text              DWORD     ?
  Dim               DWORD     ?
  Zero              DWORD     ?                         ;Leading zeros
  Name_             DWORD     ?
  Changed           DWORD     ?
  ChangedBk         DWORD     ?
  Pressed           DWORD     ?                         ;Border of a button that is on
  Border            DWORD     ?                         ;Border of the other buttons
  Type_             DWORD     ?
  Current           DWORD     ?                         ;Selected stack frame
  Select            DWORD     ?                         ;Selected variable
DBG_COLORS ends

.const
CStr szDbgwClass,         "ADE_DebuggerWnd"
CStr szDbgwPaneClass,     "ADE_DebuggerPane"
CStr szDbgwSection,       "Debugger"
CStr szDbgwKeyPos,        "Position"
CStr szDbgwKeySets,       "Registers"
CStr szDbgwKeyFormat,     "VectorFormat"
CStr szDbgwKeyLayout,     "Layout"
CStr szDbgwKeyCol1,       "ColValue"                      ;Columns of the variables, 1/10000 of the width
CStr szDbgwKeyCol2,       "ColBefore"
CStr szDbgwKeyCol3,       "ColType"
CStr szDbgwFilter,        "Filter"
CStr szDbgwLocals,        "Local variables"
CStr szDbgwGlobals,       "Global variables"
CStr szDbgwName,          "Name"
CStr szDbgwValue,         "Value"
CStr szDbgwType,          "Type"
CStr szDbgwOnlyChanged,   "Changed only"
CStr szDbgwBefore,        "Before"
CStr szDbgwRegisters,     "Registers"
CStr szDbgwVariables,     "Variables"
CStr szDbgwStack,         "Call stack"
CStr szDbgwFunction,      "Function"
CStr szDbgwLine,          "Line"
CStr szDbgwMemory,        "Memory"
CStr szDbgwFollow,        "Click a pointer to follow it"
;Register sets (DBGS_SET_xxx)
CStr szDbgwSet0,          "General"
CStr szDbgwSet1,          "Segment"
CStr szDbgwSet2,          "FPU"
CStr szDbgwSet3,          "MMX"
CStr szDbgwSet4,          "SSE"
CStr szDbgwSet5,          "AVX"
CStr szDbgwSet6,          "Debug"
;Elements of the vectors (DBGV_xxx)
CStr szDbgwFmt0,          "float"
CStr szDbgwFmt1,          "double"
CStr szDbgwFmt2,          "int32"
CStr szDbgwFmt3,          "int64"
CStr szDbgwFmt4,          "hex"
CStr szDbgwFlag0,         "CF"
CStr szDbgwFlag1,         "PF"
CStr szDbgwFlag2,         "AF"
CStr szDbgwFlag3,         "ZF"
CStr szDbgwFlag4,         "SF"
CStr szDbgwFlag5,         "IF"
CStr szDbgwFlag6,         "DF"
CStr szDbgwFlag7,         "OF"
align @WordSize
pDbgwTabs           POINTER   offset szDbgwRegisters, offset szDbgwVariables, offset szDbgwStack, offset szDbgwMemory
pDbgwSets           POINTER   offset szDbgwSet0, offset szDbgwSet1, offset szDbgwSet2, offset szDbgwSet3
                    POINTER   offset szDbgwSet4, offset szDbgwSet5, offset szDbgwSet6
pDbgwFormats        POINTER   offset szDbgwFmt0, offset szDbgwFmt1, offset szDbgwFmt2, offset szDbgwFmt3
                    POINTER   offset szDbgwFmt4
pDbgwFlags          POINTER   offset szDbgwFlag0, offset szDbgwFlag1, offset szDbgwFlag2, offset szDbgwFlag3
                    POINTER   offset szDbgwFlag4, offset szDbgwFlag5, offset szDbgwFlag6, offset szDbgwFlag7
bDbgwFlagBits       BYTE      0, 2, 4, 6, 7, 9, 10, 11

align 4
DbgLightColors      DBG_COLORS {0FFFFFFh, 0F9F7F6h, 0EFEBE9h, 0D9D1CDh, 01D1816h, 070615Ah, 08C827Ch, 0785F1Bh, \
                                01818C0h, 0E6E6FDh, 0B45F1Ah, 0FFFFFFh, 0104B8Ah, 0B8F0FFh, 0F7E4CFh}
DbgDarkColors       DBG_COLORS {029201Eh, 0352926h, 041332Fh, 050403Bh, 0F0EAE8h, 0BAA9A2h, 0A6948Dh, 0D6C47Fh, \
                                07A7AFFh, 030264Ah, 0C46F2Fh, 0FFFFFFh, 070A8E0h, 0123D4Ah, 063482Ah}


.data
align ALIGN_DATA
pDbgWindow          POINTER   NULL                      ;-> NeoWindow
hDbgCapBar          HWND      0                         ;Toolbar in the caption
hDbgWhere           HWND      0                         ;Location
hDbgWin             HWND      0
hDbgPane            HWND      DBGP_COUNT dup(0)         ;The last one = hDbgWin
hDbgFilter          HWND      0
hDbgDock            HWND      0
hDbgKeyHook         HANDLE    0                         ;See DbgKeyHook
hDbgButton          HWND      DBGB_COUNT dup(0)
hDbgEdit            HWND      0                         ;Edit control while a value is changed
pDbgRows            POINTER   DBGL_COUNT dup(NULL)      ;-> DBG_ROWS shown now
pDbgBase            POINTER   DBGL_COUNT dup(NULL)      ;-> DBG_ROWS of the previous stop
hDbgWinFont         HFONT     0                         ;Fixed pitch
hDbgWinBold         HFONT     0
hDbgSmallFont       HFONT     0                         ;Long vector elements
hDbgTextFont        HFONT     0                         ;Titles and buttons
hDbgTextBold        HFONT     0
hDbgBkBrush         HBRUSH    0                         ;Edit controls
dDbgScroll          DWORD     DBGP_COUNT dup(0)         ;First visible pixel of the content
dDbgContent         DWORD     DBGP_COUNT dup(0)         ;Height of the content
dDbgHotCount        DWORD     DBGP_COUNT dup(0)
dDbgEditList        DWORD     0
dDbgEditIndex       DWORD     0
dDbgEditCell        DWORD     -1
dDbgWinClosed       DWORD     FALSE                     ;Closed by the user: not shown automatically
dDbgBtnAvail        DWORD     -1                        ;dDbgRegAvail of the last layout
dDbgOnlyChanged     DWORD     FALSE
dDbgCollapsed       DWORD     0                         ;Bit = DBGL_xxx: section collapsed
dDbgSelList         DWORD     -1                        ;Selected variable
dDbgSelIndex        DWORD     0
dDbgSelTop          DWORD     -1                        ;Its position in the content, -1 = not visible
dDbgColPos          DWORD     3200, 6000, 7600          ;Start of value, before and type, 1/10000 of the width
dDbgColStart        DWORD     3 dup(0)                  ;The same when dragging was started
dDbgColWidth        DWORD     1                         ;Width of the pane
dDbgColDrag         DWORD     -1                        ;Border that is dragged
dDbgColGrip         DWORD     0                         ;Mouse position on the border
dDbgVisCount        DWORD     0                         ;Entries of dDbgVis
dDbgSelReveal       DWORD     FALSE                     ;Scroll to the selected variable
cDbgWhere           CHR       200 dup(0)                ;"file line n:  source text"
cDbgMemName         CHR       100 dup(0)                ;Origin of the address
cDbgFilter          CHRA      64 dup(0)

.data?
align ALIGN_DATA
DbgClr              DBG_COLORS <>                       ;Active colors
DbgHots             DBG_HOT   DBGP_COUNT*DBG_HOT_MAX dup(<>)
dDbgVis             DWORD     2*DBG_ROW_MAX dup(?)      ;Visible variables: (list << 16) + index
;Drawing (only valid during WM_PAINT)
hDbgDC              HDC       ?
dPntPane            DWORD     ?
dPntWidth           DWORD     ?
dPntHeight          DWORD     ?
dPntTop             DWORD     ?                         ;Areas above are not recorded (fixed titles)
dPntChar            DWORD     ?                         ;Width of a character of hDbgWinFont
dPntRow             DWORD     ?
dPntPad             DWORD     ?

.code
DbgHexValue           proto :POINTER
DbgWinKeyPass         proto :HWND, :DWORD, :WPARAM, :LPARAM
DbgTextWidth          proto :PSTRING, :HFONT
DbgWinIniNum          proto :PSTRING, :DWORD
DbgEditClose          proto :DWORD

; ==================================================================================================
;    Drawing
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  PntFill
; Purpose:    Fill a rectangle.

PntFill proc dX1:DWORD, dY1:DWORD, dX2:DWORD, dY2:DWORD, dColor:DWORD
  local Area:RECT

  m2m Area.left, dX1, eax
  m2m Area.top, dY1, eax
  m2m Area.right, dX2, eax
  m2m Area.bottom, dY2, eax
  invoke SetDCBrushColor, hDbgDC, dColor
  invoke GetStockObject, DC_BRUSH
  invoke FillRect, hDbgDC, addr Area, xax
  ret
PntFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntText
; Purpose:    Draw a text, vertically centered. dFlags: DT_LEFT, DT_CENTER, DT_RIGHT.

PntText proc dX1:DWORD, dY1:DWORD, dX2:DWORD, dY2:DWORD, pText:PSTRING, dColor:DWORD, dFlags:DWORD, hFont:HFONT
  local Area:RECT

  mov eax, dX2
  .if SDWORD ptr eax > SDWORD ptr dX1
    m2m Area.left, dX1, eax
    m2m Area.top, dY1, eax
    m2m Area.right, dX2, eax
    m2m Area.bottom, dY2, eax
    invoke SelectObject, hDbgDC, hFont
    invoke SetTextColor, hDbgDC, dColor
    or dFlags, DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
    invoke DrawText, hDbgDC, pText, -1, addr Area, dFlags
  .endif
  ret
PntText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntTextA
; Purpose:    Same for an ANSI text (rows of the engine).

PntTextA proc dX1:DWORD, dY1:DWORD, dX2:DWORD, dY2:DWORD, pText:POINTER, dColor:DWORD, dFlags:DWORD, hFont:HFONT
  local cText[256]:CHR

  invoke MultiByteToWideChar, CP_ACP, 0, pText, -1, addr cText, 255
  mov cText[255*sizeof(CHR)], 0
  invoke PntText, dX1, dY1, dX2, dY2, addr cText, dColor, dFlags, hFont
  ret
PntTextA endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntHot
; Purpose:    Record a clickable area.

PntHot proc uses xbx dX1:DWORD, dY1:DWORD, dX2:DWORD, dY2:DWORD, dCmd:DWORD, dList:DWORD, dIndex:DWORD, dCell:DWORD
  mov eax, dY2
  .if SDWORD ptr eax <= SDWORD ptr dPntTop || SDWORD ptr eax <= 0
    ret
  .endif
  mov eax, dY1
  .if SDWORD ptr eax >= SDWORD ptr dPntHeight
    ret
  .endif
  .if SDWORD ptr eax < SDWORD ptr dPntTop
    m2m dY1, dPntTop, eax
  .endif
  mov edx, dPntPane
  lea xcx, dDbgHotCount
  mov eax, [xcx + 4*xdx]
  .if eax < DBG_HOT_MAX
    inc DWORD ptr [xcx + 4*xdx]
    imul edx, edx, DBG_HOT_MAX
    add edx, eax
    imul edx, edx, sizeof(DBG_HOT)
    lea xbx, DbgHots
    add xbx, xdx
    m2m [xbx].DBG_HOT.Area.left, dX1, eax
    m2m [xbx].DBG_HOT.Area.top, dY1, eax
    m2m [xbx].DBG_HOT.Area.right, dX2, eax
    m2m [xbx].DBG_HOT.Area.bottom, dY2, eax
    m2m [xbx].DBG_HOT.dCmd, dCmd, eax
    m2m [xbx].DBG_HOT.dList, dList, eax
    m2m [xbx].DBG_HOT.dIndex, dIndex, eax
    m2m [xbx].DBG_HOT.dCell, dCell, eax
  .endif
  ret
PntHot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntTextWidth
; Purpose:    Width of a text.
; Return:     eax = Pixels.

PntTextWidth proc pText:PSTRING, hFont:HFONT
  local Size_:SIZE_, dChars:DWORD

  invoke SelectObject, hDbgDC, hFont
  invoke StrLength, pText
  mov dChars, eax
  invoke GetTextExtentPoint32, hDbgDC, pText, dChars, addr Size_
  mov eax, Size_.cx_
  ret
PntTextWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntButton
; Purpose:    Draw a button and record its area.
; Arguments:  Arg1: Left side.
;             Arg2: Top of the bar.
;             Arg3: Height of the bar.
;             Arg4: Width or 0 = width of the text.
;             Arg5: -> Text (already translated).
;             Arg6: TRUE = pressed.
;             Arg7: DBGH_xxx.
;             Arg8: DBG_HOT.dIndex.
;             Arg9: DBG_HOT.dCell.
; Return:     eax = Left side of the next button.

PntButton proc uses xbx xdi dXPos:DWORD, dY:DWORD, dBarHeight:DWORD, dWidth:DWORD, pText:PSTRING, dPressed:DWORD, \
                            dCmd:DWORD, dIndex:DWORD, dCell:DWORD
  local dX2:DWORD, dY2:DWORD, dBorder:DWORD, hPen:HPEN, hPrevPen:HPEN, hFont:HFONT

  .if dWidth == 0
    invoke PntTextWidth, pText, hDbgTextFont
    mov ebx, eax
    invoke AdeScale, 16
    add eax, ebx
    mov dWidth, eax
  .endif
  invoke AdeScale, DBGW_BUTTON
  mov edi, eax
  mov eax, dBarHeight
  sub eax, edi
  shr eax, 1
  add dY, eax
  mov eax, dY
  add eax, edi
  mov dY2, eax
  mov eax, dXPos
  add eax, dWidth
  mov dX2, eax
  ;Same look as a NeoButton
  mov edi, 1
  m2m dBorder, DbgClr.Border, eax
  m2m hFont, hDbgTextFont, xax
  .if dPressed != FALSE
    inc edi
    m2m dBorder, DbgClr.Pressed, eax
    m2m hFont, hDbgTextBold, xax
  .endif
  mov hPen, $invoke(CreatePen, PS_INSIDEFRAME, edi, dBorder)
  mov hPrevPen, $invoke(SelectObject, hDbgDC, hPen)
  invoke SetDCBrushColor, hDbgDC, DbgClr.Bk
  invoke GetStockObject, DC_BRUSH
  invoke SelectObject, hDbgDC, xax
  invoke AdeScale, 8
  mov edi, eax
  invoke RoundRect, hDbgDC, dXPos, dY, dX2, dY2, edi, edi
  invoke SelectObject, hDbgDC, hPrevPen
  invoke DeleteObject, hPen
  invoke PntText, dXPos, dY, dX2, dY2, pText, DbgClr.Text, DT_CENTER, hFont
  invoke PntHot, dXPos, dY, dX2, dY2, dCmd, 0, dIndex, dCell
  invoke AdeScale, 5
  add eax, dX2
  ret
PntButton endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntHead
; Purpose:    Background of a title line.

PntHead proc dY:DWORD, dHeight:DWORD
  mov eax, dY
  add eax, dHeight
  mov ecx, eax
  mov dHeight, ecx
  invoke PntFill, 0, dY, dPntWidth, dHeight, DbgClr.Head
  ret
PntHead endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinRow
; Purpose:    Row data.
; Arguments:  Arg1: DBGL_xxx.
;             Arg2: Index.
; Return:     xax -> DBG_ROW or NULL.

DbgWinRow proc dList:DWORD, dIndex:DWORD
  mov eax, dList
  lea xcx, pDbgRows
  mov xcx, [xcx + sizeof(POINTER)*xax]
  xor eax, eax
  .if xcx != NULL
    mov edx, dIndex
    .if edx < [xcx].DBG_ROWS.dCount
      imul eax, edx, sizeof(DBG_ROW)
      lea xax, [xcx + xax].DBG_ROWS.Rows
    .endif
  .endif
  ret
DbgWinRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntRegister
; Purpose:    Draw a register in a column: name and hexadecimal value with dimmed leading zeros.
; Arguments:  Arg1: -> DBG_ROW.
;             Arg2: Row index.
;             Arg3: Left side of the column.
;             Arg4: Right side of the column.
;             Arg5: Top.
;             Arg6: Background color.
; Return:     Nothing.

PntRegister proc uses xbx xdi xsi pRow:POINTER, dIndex:DWORD, dX1:DWORD, dX2:DWORD, dY:DWORD, dBk:DWORD
  local dY2:DWORD, dXPos:DWORD, dZeroX:DWORD, dColor:DWORD, hFont:HFONT, cZeros[24]:CHRA

  mov xbx, pRow
  mov eax, dY
  add eax, dPntRow
  mov dY2, eax
  m2m dColor, DbgClr.Text, eax
  m2m hFont, hDbgWinFont, xax
  .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
    m2m dBk, DbgClr.ChangedBk, eax
    m2m dColor, DbgClr.Changed, eax
    m2m hFont, hDbgWinBold, xax
  .endif
  invoke PntFill, dX1, dY, dX2, dY2, dBk
  mov eax, dX1
  add eax, dPntPad
  mov dXPos, eax
  invoke PntTextA, dXPos, dY, dX2, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Name_, DT_LEFT, hDbgWinFont
  invoke AdeScale, DBGW_NAMECOL
  add dXPos, eax
  lea xdi, [xbx].DBG_ROW.cValue
  .if WORD ptr [xdi] == "x0"
    add xdi, 2
    xor esi, esi
    .while BYTE ptr [xdi + xsi] == "0" && BYTE ptr [xdi + xsi + 1] != 0 && esi < 20
      mov cZeros[xsi], "0"
      inc esi
    .endw
    mov cZeros[xsi], 0
    invoke PntTextA, dXPos, dY, dX2, dY2, addr cZeros, DbgClr.Zero, DT_LEFT, hDbgWinFont
    mov eax, esi
    mul dPntChar
    add eax, dXPos
    mov dZeroX, eax
    add xdi, xsi
    invoke PntTextA, dZeroX, dY, dX2, dY2, xdi, dColor, DT_LEFT, hFont
  .else
    invoke PntTextA, dXPos, dY, dX2, dY2, xdi, dColor, DT_LEFT, hFont
  .endif
  invoke PntHot, dXPos, dY, dX2, dY2, DBGH_VALUE, DBGL_REGISTERS, dIndex, -1
  ret
PntRegister endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgRegClass
; Purpose:    Presentation of a register by its name.
; Arguments:  Arg1: -> DBG_ROW.
; Return:     eax = DBGK_xxx.

DBGK_GENERAL        equ   0                             ;Two columns
DBGK_IP             equ   1
DBGK_FLAGS          equ   2
DBGK_SEGMENT        equ   3                             ;Three columns
DBGK_DEBUG          equ   4                             ;Two columns
DBGK_FPUCTRL        equ   5                             ;Three columns
DBGK_ST             equ   6
DBGK_MM             equ   7
DBGK_XMM            equ   8
DBGK_YMM            equ   9
DBGK_MXCSR          equ   10

DbgRegClass proc pRow:POINTER
  mov xcx, pRow
  movzx eax, [xcx].DBG_ROW.cName[0]
  movzx edx, [xcx].DBG_ROW.cName[1]
  .if [xcx].DBG_ROW.cName[2] == 0
    .if (eax == "r")                                    ;r8, r9
      mov eax, DBGK_GENERAL
    .else
      mov eax, DBGK_SEGMENT
    .endif
  .elseif (eax == "r" || eax == "e") && edx == "i" && [xcx].DBG_ROW.cName[2] == "p"
    mov eax, DBGK_IP
  .elseif eax == "e" && edx == "f"
    mov eax, DBGK_FLAGS
  .elseif eax == "s" && edx == "t"
    mov eax, DBGK_ST
  .elseif eax == "f"
    mov eax, DBGK_FPUCTRL
  .elseif eax == "d"
    mov eax, DBGK_DEBUG
  .elseif eax == "m" && edx == "m"
    mov eax, DBGK_MM
  .elseif eax == "m"
    mov eax, DBGK_MXCSR
  .elseif eax == "x"
    mov eax, DBGK_XMM
  .elseif eax == "y"
    mov eax, DBGK_YMM
  .else
    mov eax, DBGK_GENERAL
  .endif
  ret
DbgRegClass endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntVector
; Purpose:    Draw a vector register: one column per element, highest element first.
; Arguments:  Arg1: -> DBG_ROW.
;             Arg2: Row index.
;             Arg3: Top.
;             Arg4: Background color.
; Return:     Nothing.

PntVector proc uses xbx xdi xsi pRow:POINTER, dIndex:DWORD, dY:DWORD, dBk:DWORD
  local dY2:DWORD, dLeft:DWORD, dCells:DWORD, dDigits:DWORD, dX1:DWORD, dX2:DWORD, dXT:DWORD, dColor:DWORD
  local hFont:HFONT, cItem[256]:CHRA, dChg:DWORD, dXR:DWORD

  mov xbx, pRow
  mov eax, dY
  add eax, dPntRow
  mov dY2, eax
  invoke PntFill, 0, dY, dPntWidth, dY2, dBk
  invoke PntTextA, dPntPad, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Name_, DT_LEFT, hDbgWinFont
  invoke AdeScale, DBGW_NAMECOL
  add eax, dPntPad
  mov dLeft, eax

  ;Elements and hexadecimal digits per element
  mov dCells, 0
  lea xdi, [xbx].DBG_ROW.cType
  .while TRUE
    invoke DbgWordNext, xdi, addr cItem
    .break .if xax == NULL
    mov xdi, xax
    inc dCells
  .endw
  .if dCells == 0
    invoke PntTextA, dLeft, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cValue, DbgClr.Dim, DT_LEFT, hDbgWinFont
    ret
  .endif
  invoke lstrlenA, addr [xbx].DBG_ROW.cValue
  sub eax, 2
  xor edx, edx
  div dCells
  mov dDigits, eax

  lea xdi, [xbx].DBG_ROW.cType
  xor esi, esi
  .while esi < dCells
    invoke DbgWordNext, xdi, addr cItem
    .break .if xax == NULL
    mov xdi, xax
    mov eax, dPntWidth
    sub eax, dLeft
    mul esi
    div dCells
    add eax, dLeft
    mov dX1, eax
    mov eax, dPntWidth
    sub eax, dLeft
    lea ecx, [esi + 1]
    mul ecx
    div dCells
    add eax, dLeft
    mov dX2, eax

    ;Only the changed elements are red: compare their digits
    mov dChg, FALSE
    .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
      mov eax, dDigits
      mul esi
      add eax, 2
      xor ecx, ecx
      .while ecx < dDigits
        mov dl, [xbx].DBG_ROW.cValue[xax]
        .if dl != [xbx].DBG_ROW.cBefore[xax]
          mov dChg, TRUE
        .endif
        inc eax
        inc ecx
      .endw
    .endif
    m2m dColor, DbgClr.Text, eax
    m2m hFont, hDbgWinFont, xax
    .if cItem[0] == "0"
      lea xcx, cItem
      .while BYTE ptr [xcx] == "0"
        inc xcx
      .endw
      .if BYTE ptr [xcx] == 0
        m2m dColor, DbgClr.Zero, eax
      .endif
    .endif
    .if dChg != FALSE
      m2m dColor, DbgClr.Changed, eax
      m2m hFont, hDbgWinBold, xax
      invoke PntFill, dX1, dY, dX2, dY2, DbgClr.ChangedBk
    .endif
    mov eax, dX1
    inc eax
    mov dXT, eax
    invoke PntFill, dX1, dY, dXT, dY2, DbgClr.Line
    ;A long element gets the small font
    invoke SelectObject, hDbgDC, hFont
    invoke lstrlenA, addr cItem
    mul dPntChar
    mov ecx, dX2
    sub ecx, 6
    mov edx, ecx
    mov dXR, edx
    sub ecx, dXT
    .if eax > ecx
      m2m hFont, hDbgSmallFont, xax
    .endif
    invoke PntTextA, dXT, dY, dXR, dY2, addr cItem, dColor, DT_RIGHT, hFont
    invoke PntHot, dX1, dY, dX2, dY2, DBGH_VALUE, DBGL_REGISTERS, dIndex, esi
    inc esi
  .endw
  ret
PntVector endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntRegisters
; Purpose:    Draw the register pane.

PntRegisters proc uses xbx xdi xsi
  local dY:DWORD, dY2:DWORD, dBar:DWORD, dClass:DWORD, dPrev:DWORD, dCol:DWORD, dCols:DWORD, dLine:DWORD
  local dHalf:DWORD, dStart:DWORD, dTopY:DWORD, dXPos:DWORD, dX2:DWORD, dBk:DWORD, dFmtDone:DWORD, dWidth:DWORD
  local dBit:DWORD, dValue:DWORD, dColor:DWORD, hFont:HFONT

  invoke AdeScale, DBGW_BAR
  mov dBar, eax
  mov dPntTop, eax
  sub eax, dDbgScroll[DBGP_REGISTERS*4]
  mov dY, eax
  mov dPrev, -1
  mov dCol, 0
  mov dCols, 1
  mov dLine, 0
  mov dFmtDone, FALSE
  xor esi, esi
  .while TRUE
    invoke DbgWinRow, DBGL_REGISTERS, esi
    .break .if xax == NULL
    mov xbx, xax
    mov dClass, $32($invoke(DbgRegClass, xbx))
    .if eax != dPrev
      .if dCol != 0                                     ;Unfinished line
        mov eax, dPntRow
        add dY, eax
        mov dCol, 0
      .endif
      mov dLine, 0
      mov eax, dClass
      mov dCols, 1
      .if eax == DBGK_GENERAL || eax == DBGK_DEBUG
        mov dCols, 2
      .elseif eax == DBGK_SEGMENT || eax == DBGK_FPUCTRL
        mov dCols, 3
      .endif

      ;Rows of the two column block
      mov dStart, esi
      m2m dTopY, dY, eax
      mov dHalf, 0
      .if dClass == DBGK_GENERAL
        mov edi, esi
        .while TRUE
          invoke DbgWinRow, DBGL_REGISTERS, edi
          .break .if xax == NULL
          invoke DbgRegClass, xax
          .break .if eax != DBGK_GENERAL
          inc edi
        .endw
        sub edi, esi
        inc edi
        shr edi, 1
        mov dHalf, edi
      .endif

      .if dClass == DBGK_MM || dClass == DBGK_XMM || dClass == DBGK_YMM
        ;Title with the formats
        invoke PntHead, dY, dBar
        mov eax, dY
        add eax, dBar
        mov dY2, eax
        lea xdi, szDbgwSet3
        .if dClass == DBGK_XMM
          lea xdi, szDbgwSet4
        .elseif dClass == DBGK_YMM
          lea xdi, szDbgwSet5
        .endif
        invoke PntText, dPntPad, dY, dPntWidth, dY2, xdi, DbgClr.Text, DT_LEFT, hDbgTextBold
        .if dFmtDone == FALSE
          mov dFmtDone, TRUE
          ;Right aligned: measure first
          mov dWidth, 0
          xor edi, edi
          .while edi <= DBGV_HEX
            lea xcx, pDbgwFormats
            invoke PntTextWidth, [xcx + sizeof(POINTER)*xdi], hDbgTextFont
            add dWidth, eax
            invoke AdeScale, 21
            add dWidth, eax
            inc edi
          .endw
          mov eax, dPntWidth
          sub eax, dWidth
          mov dXPos, eax
          xor edi, edi
          .while edi <= DBGV_HEX
            xor edx, edx
            .if edi == dDbgVecFormat
              inc edx
            .endif
            mov dBit, edx
            lea xcx, pDbgwFormats
            mov xax, [xcx + sizeof(POINTER)*xdi]
            invoke PntButton, dXPos, dY, dBar, 0, xax, dBit, DBGH_FORMAT, edi, 0
            mov dXPos, eax
            inc edi
          .endw
        .endif
        m2m dY, dY2, eax
      .elseif dClass == DBGK_ST
        invoke AdeScale, DBGW_HEAD
        mov edi, eax
        invoke PntHead, dY, edi
        mov eax, dY
        add eax, edi
        mov dY2, eax
        invoke PntText, dPntPad, dY, dPntWidth, dY2, addr szDbgwSet2, DbgClr.Text, DT_LEFT, hDbgTextBold
        invoke AdeScale, DBGW_NAMECOL
        add eax, dPntPad
        mov dXPos, eax
        invoke AppTrStr, addr szDbgwValue
        invoke PntText, dXPos, dY, dPntWidth, dY2, xax, DbgClr.Text, DT_LEFT, hDbgTextBold
        m2m dY, dY2, eax
      .elseif esi != 0
        mov eax, dY                                     ;Thin line
        inc eax
        mov dY2, eax
        invoke PntFill, 0, dY, dPntWidth, dY2, DbgClr.Line
        inc dY
        inc dTopY
      .endif
      m2m dPrev, dClass, eax
    .endif

    m2m dBk, DbgClr.Bk, eax
    mov eax, dClass
    .if eax == DBGK_GENERAL
      ;Column by column
      mov eax, esi
      sub eax, dStart
      xor edx, edx
      div dHalf
      mov dCol, eax
      mov dLine, edx
      mov eax, edx
      mul dPntRow
      add eax, dTopY
      mov dY, eax
      .if dLine & 1
        m2m dBk, DbgClr.Alt, eax
      .endif
      mov eax, dPntWidth
      shr eax, 1
      mul dCol
      mov dXPos, eax
      mov eax, dPntWidth
      .if dCol == 0
        shr eax, 1
      .endif
      mov dX2, eax
      invoke PntRegister, xbx, esi, dXPos, dX2, dY, dBk
      mov dCol, 1                                       ;The next class starts below
    .elseif eax == DBGK_FLAGS
      mov eax, dY
      add eax, dBar
      mov dY2, eax
      invoke PntTextA, dPntPad, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Name_, DT_LEFT, hDbgWinFont
      invoke DbgHexValue, addr [xbx].DBG_ROW.cValue
      mov dValue, eax
      invoke AdeScale, DBGW_NAMECOL
      add eax, dPntPad
      mov dXPos, eax
      mov ecx, dPntWidth
      sub ecx, eax
      shr ecx, 3
      sub ecx, 6
      mov dWidth, ecx
      xor edi, edi
      .while edi < 8
        lea xcx, bDbgwFlagBits
        movzx eax, BYTE ptr [xcx + xdi]
        mov dBit, eax
        mov ecx, eax
        mov eax, dValue
        shr eax, cl
        and eax, 1
        mov dX2, eax
        lea xcx, pDbgwFlags
        mov xax, [xcx + sizeof(POINTER)*xdi]
        invoke PntButton, dXPos, dY, dBar, dWidth, xax, dX2, DBGH_FLAG, esi, dBit
        ;A changed flag: red line below
        .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
          invoke DbgHexValue, addr [xbx].DBG_ROW.cBefore
          xor eax, dValue
          mov ecx, dBit
          shr eax, cl
          .if eax & 1
            mov eax, dXPos
            add eax, dWidth
            mov dX2, eax
            mov eax, dY2
            sub eax, 3
            mov ecx, dY2
            dec ecx
            mov dColor, ecx
            invoke PntFill, dXPos, eax, dX2, dColor, DbgClr.Changed
          .endif
        .endif
        mov eax, dWidth
        add eax, 5
        add dXPos, eax
        inc edi
      .endw
      m2m dY, dY2, eax
    .elseif eax == DBGK_IP
      invoke PntRegister, xbx, esi, 0, dPntWidth, dY, dBk
      mov eax, dY
      add eax, dPntRow
      mov dY2, eax
      invoke lstrlenA, addr [xbx].DBG_ROW.cValue
      mul dPntChar
      add eax, dPntPad
      mov edi, eax
      invoke AdeScale, DBGW_NAMECOL
      add edi, eax
      invoke PntTextA, edi, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cType, DbgClr.Text, DT_LEFT, hDbgWinFont
      m2m dY, dY2, eax
    .elseif eax == DBGK_ST
      .if dLine & 1
        m2m dBk, DbgClr.Alt, eax
      .endif
      m2m dColor, DbgClr.Text, eax
      m2m hFont, hDbgWinFont, xax
      .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
        m2m dBk, DbgClr.ChangedBk, eax
        m2m dColor, DbgClr.Changed, eax
        m2m hFont, hDbgWinBold, xax
      .endif
      mov eax, dY
      add eax, dPntRow
      mov dY2, eax
      invoke PntFill, 0, dY, dPntWidth, dY2, dBk
      invoke PntTextA, dPntPad, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Name_, DT_LEFT, hDbgWinFont
      invoke AdeScale, DBGW_NAMECOL
      add eax, dPntPad
      mov dXPos, eax
      mov eax, dPntChar
      imul eax, eax, 24
      mov ecx, dPntWidth
      sub ecx, eax
      mov dX2, ecx
      invoke PntTextA, dXPos, dY, dX2, dY2, addr [xbx].DBG_ROW.cValue, dColor, DT_LEFT, hFont
      invoke PntHot, dXPos, dY, dX2, dY2, DBGH_VALUE, DBGL_REGISTERS, esi, -1
      invoke PntTextA, dX2, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cType, DbgClr.Dim, DT_LEFT, hDbgWinFont
      m2m dY, dY2, eax
    .elseif eax == DBGK_MM || eax == DBGK_XMM || eax == DBGK_YMM
      .if dLine & 1
        m2m dBk, DbgClr.Alt, eax
      .endif
      invoke PntVector, xbx, esi, dY, dBk
      mov eax, dPntRow
      add dY, eax
    .else
      ;Line by line
      mov eax, dPntWidth
      mul dCol
      div dCols
      mov dXPos, eax
      mov eax, dCol
      inc eax
      mul dPntWidth
      div dCols
      mov dX2, eax
      invoke PntRegister, xbx, esi, dXPos, dX2, dY, dBk
      inc dCol
      mov eax, dCol
      .if eax >= dCols
        mov dCol, 0
        mov eax, dPntRow
        add dY, eax
      .endif
    .endif
    inc dLine
    inc esi
  .endw
  .if dCol != 0
    mov eax, dPntRow
    add dY, eax
  .endif
  mov eax, dY
  add eax, dDbgScroll[DBGP_REGISTERS*4]
  mov dDbgContent[DBGP_REGISTERS*4], eax

  ;Bar with the buttons of the register sets (DbgPaneLayout)
  mov dPntTop, 0
  invoke PntFill, 0, 0, dPntWidth, dBar, DbgClr.Bk
  mov ecx, dBar
  dec ecx
  mov dY, ecx
  invoke PntFill, 0, dY, dPntWidth, dBar, DbgClr.Line
  ret
PntRegisters endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgVisBuild
; Purpose:    Collect the visible variables: sections, filter, "Changed only". The current selection
;             is kept by list and index.

DbgVisBuild proc uses xbx xdi xsi
  local dList:DWORD, dShow:DWORD

  mov dDbgVisCount, 0
  lea xdi, dDbgVis
  mov dList, DBGL_LOCALS
  .while dList <= DBGL_GLOBALS
    mov eax, dList
    shl eax, 16
    or eax, 0FFFFh                                      ;Section
    mov [xdi], eax
    add xdi, 4
    inc dDbgVisCount
    mov eax, dList
    bt dDbgCollapsed, eax
    .if !CARRY?
      xor esi, esi
      .while TRUE
        invoke DbgWinRow, dList, esi
        .break .if xax == NULL
        .break .if dDbgVisCount >= 2*DBG_ROW_MAX - 2
        mov xbx, xax
        mov dShow, TRUE
        .if dDbgOnlyChanged != FALSE
          .ifBitClr [xbx].DBG_ROW.dFlags, DBGR_CHANGED
            mov dShow, FALSE
          .endif
        .endif
        .if cDbgFilter[0] != 0 && dShow != FALSE
          invoke StrStrIA, addr [xbx].DBG_ROW.cName, addr cDbgFilter
          .if xax == NULL
            mov dShow, FALSE
          .endif
        .endif
        .if dShow != FALSE
          mov eax, dList
          shl eax, 16
          or eax, esi
          mov [xdi], eax
          add xdi, 4
          inc dDbgVisCount
        .endif
        inc esi
      .endw
    .endif
    inc dList
  .endw
  ret
DbgVisBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntChevron
; Purpose:    Draw the arrow of a node that can be expanded.

PntChevron proc uses xbx dXPos:DWORD, dY:DWORD, dOpen:DWORD, dColor:DWORD
  local Pts[3]:POINT, dSize:DWORD, hPen:HPEN

  invoke AdeScale, 4
  mov dSize, eax
  mov eax, dPntRow
  shr eax, 1
  add eax, dY
  mov ebx, eax                                          ;Middle
  .if dOpen != FALSE
    mov edx, dSize
    shr edx, 1
    mov ecx, dXPos
    mov Pts[0].x, ecx
    mov eax, ebx
    sub eax, edx
    mov Pts[0].y, eax
    mov Pts[8].y, eax
    add ecx, dSize
    mov Pts[16].x, ecx
    add ecx, dSize
    mov Pts[8].x, ecx
    add eax, dSize
    mov Pts[16].y, eax
  .else
    mov ecx, dXPos
    inc ecx
    mov Pts[0].x, ecx
    mov Pts[8].x, ecx
    mov eax, ebx
    sub eax, dSize
    mov Pts[0].y, eax
    mov eax, ebx
    add eax, dSize
    mov Pts[8].y, eax
    mov Pts[16].y, ebx
    add ecx, dSize
    mov Pts[16].x, ecx
  .endif
  invoke SetDCBrushColor, hDbgDC, dColor
  invoke SetDCPenColor, hDbgDC, dColor
  invoke GetStockObject, DC_BRUSH
  invoke SelectObject, hDbgDC, xax
  invoke GetStockObject, DC_PEN
  invoke SelectObject, hDbgDC, xax
  invoke Polygon, hDbgDC, addr Pts, 3
  ret
PntChevron endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgColPixel
; Purpose:    Left side of a column of the variables.
; Arguments:  Arg1: 0 = value, 1 = before, 2 = type.
; Return:     eax = Pixels.

DBG_COL_LINE        equ   5                             ;The line is so far left of the text
DBG_COL_MIN         equ   30                            ;Smallest column at 96 DPI

DbgColPixel proc dCol:DWORD
  local dValue:DWORD

  mov eax, dCol
  lea xcx, dDbgColPos
  mov eax, [xcx + 4*xax]
  mov dValue, eax
  invoke MulDiv, dDbgColWidth, dValue, 10000
  ret
DbgColPixel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgColSet
; Purpose:    Move the left side of a column. Every column keeps a smallest width, the columns at the
;             right are pushed away.
; Arguments:  Arg1: 0 = value, 1 = before, 2 = type.
;             Arg2: Pixels.
; Return:     Nothing.

DbgColSet proc uses xbx xdi dCol:DWORD, sdPos:SDWORD
  local dMin:DWORD, dValue:DWORD

  invoke AdeScale, DBG_COL_MIN
  mov dMin, eax
  mov ebx, dCol
  mov edi, sdPos

  ;Not over the column at the left
  mov eax, dMin
  .if ebx != 0
    lea ecx, [ebx - 1]
    mov dValue, ecx
    invoke DbgColPixel, dValue
    add eax, dMin
  .endif
  .if SDWORD ptr edi < SDWORD ptr eax
    mov edi, eax
  .endif

  .while ebx < 3
    ;Space for the columns at the right
    mov eax, 3
    sub eax, ebx
    mul dMin
    mov ecx, dDbgColWidth
    sub ecx, eax
    .if SDWORD ptr edi > SDWORD ptr ecx
      mov edi, ecx
    .endif
    .break .if SDWORD ptr edi <= 0                      ;Pane too narrow
    invoke MulDiv, edi, 10000, dDbgColWidth
    lea xcx, dDbgColPos
    mov [xcx + 4*xbx], eax
    inc ebx
    .break .if ebx == 3
    add edi, dMin
    invoke DbgColPixel, ebx
    .break .if SDWORD ptr eax >= SDWORD ptr edi
  .endw
  ret
DbgColSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgColHit
; Purpose:    Find the border between two column titles at a position of the variables pane.
; Arguments:  Arg1: X.
;             Arg2: Y.
; Return:     eax = Index of the column at the right of the border, -1 = none.

DbgColHit proc uses xbx xdi sdX:SDWORD, sdY:SDWORD
  invoke AdeScale, DBGW_BAR
  mov edi, eax
  .if SDWORD ptr eax <= sdY
    invoke AdeScale, DBGW_HEAD
    add eax, edi
    .if SDWORD ptr eax > sdY
      invoke AdeScale, 5
      mov edi, eax
      mov ebx, 3
      .while ebx != 0
        dec ebx
        invoke DbgColPixel, ebx
        sub eax, DBG_COL_LINE
        sub eax, sdX
        .if SDWORD ptr eax < 0
          neg eax
        .endif
        .if eax <= edi
          mov eax, ebx
          ret
        .endif
      .endw
    .endif
  .endif
  mov eax, -1
  ret
DbgColHit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgColFit
; Purpose:    Double click on a border: the column at its left gets the width of its longest text.
; Arguments:  Arg1: Index of the column at the right of the border.
; Return:     Nothing.

DbgColFit proc uses xbx xdi xsi dCol:DWORD
  local dList:DWORD, dMax:DWORD, dOffset:DWORD, dIndent:DWORD, hFont:HFONT, cText[256]:CHR

  invoke AdeScale, 16
  mov dIndent, eax
  mov dMax, 0
  xor esi, esi
  .while esi < dDbgVisCount
    lea xcx, dDbgVis
    mov eax, [xcx + 4*xsi]
    inc esi
    movzx edi, ax
    shr eax, 16
    mov dList, eax
    .continue .if edi == 0FFFFh                         ;Section
    invoke DbgWinRow, dList, edi
    .break .if xax == NULL
    mov xbx, xax
    mov dOffset, 0
    m2m hFont, hDbgWinFont, xax
    .if dCol == 0
      mov eax, [xbx].DBG_ROW.dLevel                     ;As in PntVariables
      add eax, 2
      mul dIndent
      mov ecx, dIndent
      shr ecx, 1
      sub eax, ecx
      add eax, dPntPad
      mov dOffset, eax
      lea xdi, [xbx].DBG_ROW.cName
    .elseif dCol == 1
      lea xdi, [xbx].DBG_ROW.cValue
      .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
        m2m hFont, hDbgWinBold, xax
      .endif
    .else
      .continue .if !([xbx].DBG_ROW.dFlags & DBGR_CHANGED)
      lea xdi, [xbx].DBG_ROW.cBefore
    .endif
    invoke MultiByteToWideChar, CP_ACP, 0, xdi, -1, addr cText, 255
    mov cText[255*sizeof(CHR)], 0
    invoke DbgTextWidth, addr cText, hFont
    add eax, dOffset
    .if eax > dMax
      mov dMax, eax
    .endif
  .endw
  .if dMax != 0
    mov edi, dMax
    add edi, DBG_COL_LINE + 5
    .if dCol != 0
      mov ebx, dCol
      dec ebx
      invoke DbgColPixel, ebx
      add edi, eax
    .endif
    invoke DbgColSet, dCol, edi
  .endif
  ret
DbgColFit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgColSave
; Purpose:    Store the columns in ADE.ini.
; Arguments:  None.
; Return:     Nothing.

DbgColSave proc
  invoke DbgWinIniNum, addr szDbgwKeyCol1, dDbgColPos[0]
  invoke DbgWinIniNum, addr szDbgwKeyCol2, dDbgColPos[4]
  invoke DbgWinIniNum, addr szDbgwKeyCol3, dDbgColPos[8]
  ret
DbgColSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntVariables
; Purpose:    Draw the variables.

PntVariables proc uses xbx xdi xsi
  local dY:DWORD, dY2:DWORD, dBar:DWORD, dHead:DWORD, dColValue:DWORD, dColBefore:DWORD, dColType:DWORD, dBk:DWORD
  local dColor:DWORD, hFont:HFONT, dXPos:DWORD, dList:DWORD, dIndex:DWORD, dIndent:DWORD, dEnd:DWORD, dNameX:DWORD

  invoke AdeScale, DBGW_BAR
  mov dBar, eax
  invoke AdeScale, DBGW_HEAD
  mov dHead, eax
  add eax, dBar
  mov dPntTop, eax
  sub eax, dDbgScroll[DBGP_VARIABLES*4]
  mov dY, eax
  invoke AdeScale, 16
  mov dIndent, eax
  ;Columns, see DbgColSet
  m2m dDbgColWidth, dPntWidth, eax
  invoke DbgColPixel, 0
  mov dColValue, eax
  invoke DbgColPixel, 1
  mov dColBefore, eax
  invoke DbgColPixel, 2
  mov dColType, eax

  mov dDbgSelTop, -1
  xor esi, esi
  .while esi < dDbgVisCount
    lea xcx, dDbgVis
    mov eax, [xcx + 4*xsi]
    movzx edx, ax
    shr eax, 16
    mov dList, eax
    mov dIndex, edx
    mov eax, dY
    add eax, dPntRow
    mov dY2, eax
    mov eax, dList
    .if eax == dDbgSelList
      mov eax, dIndex
      .if eax == dDbgSelIndex
        mov eax, dY
        add eax, dDbgScroll[DBGP_VARIABLES*4]
        mov dDbgSelTop, eax
      .endif
    .endif
    mov eax, dY2
    mov ecx, dY
    .if SDWORD ptr eax > 0 && SDWORD ptr ecx < SDWORD ptr dPntHeight
      .if dIndex == 0FFFFh
        ;Section
        m2m dBk, DbgClr.Head, eax
        mov eax, dList
        .if eax == dDbgSelList && dDbgSelIndex == 0FFFFh
          m2m dBk, DbgClr.Select, eax
        .endif
        invoke PntFill, 0, dY, dPntWidth, dY2, dBk
        xor edx, edx
        mov eax, dList
        bt dDbgCollapsed, eax
        .if !CARRY?
          inc edx
        .endif
        mov edi, edx
        invoke PntChevron, dPntPad, dY, edi, DbgClr.Text
        mov eax, dPntPad
        add eax, dIndent
        mov dXPos, eax
        lea xax, szDbgwLocals
        .if dList == DBGL_GLOBALS
          lea xax, szDbgwGlobals
        .endif
        invoke AppTrStr, xax
        invoke PntText, dXPos, dY, dPntWidth, dY2, xax, DbgClr.Text, DT_LEFT, hDbgTextBold
        invoke PntHot, 0, dY, dPntWidth, dY2, DBGH_SECTION, dList, 0FFFFh, 0
      .else
        invoke DbgWinRow, dList, dIndex
        .break .if xax == NULL
        mov xbx, xax
        m2m dBk, DbgClr.Bk, eax
        .if esi & 1
          m2m dBk, DbgClr.Alt, eax
        .endif
        m2m dColor, DbgClr.Text, eax
        m2m hFont, hDbgWinFont, xax
        .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
          m2m dBk, DbgClr.ChangedBk, eax
          m2m dColor, DbgClr.Changed, eax
          m2m hFont, hDbgWinBold, xax
        .endif
        mov eax, dList
        mov ecx, dIndex
        .if eax == dDbgSelList && ecx == dDbgSelIndex
          m2m dBk, DbgClr.Select, eax
        .endif
        invoke PntFill, 0, dY, dPntWidth, dY2, dBk

        ;Name
        mov eax, [xbx].DBG_ROW.dLevel
        inc eax
        mul dIndent
        mov ecx, dIndent
        shr ecx, 1
        sub eax, ecx
        add eax, dPntPad
        mov dXPos, eax
        add eax, dIndent
        mov dNameX, eax
        .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_EXPANDABLE
          xor edx, edx
          .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_EXPANDED
            inc edx
          .endif
          mov edi, edx
          invoke PntChevron, dXPos, dY, edi, DbgClr.Name_
        .endif
        mov edi, dColValue
        sub edi, 4
        invoke PntTextA, dNameX, dY, edi, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Name_, DT_LEFT, hDbgWinFont
        invoke PntHot, 0, dY, dPntWidth, dY2, DBGH_ROW, dList, dIndex, -1
        .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_EXPANDABLE
          invoke PntHot, 0, dY, dColValue, dY2, DBGH_EXPAND, dList, dIndex, -1
        .endif

        ;Value, previous value, type
        mov edi, dColBefore
        sub edi, 4
        .if [xbx].DBG_ROW.cValue[0] != 0
          invoke PntTextA, dColValue, dY, edi, dY2, addr [xbx].DBG_ROW.cValue, dColor, DT_LEFT, hFont
          invoke PntHot, dColValue, dY, dColBefore, dY2, DBGH_VALUE, dList, dIndex, -1
        .endif
        .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
          mov edi, dColType
          sub edi, 4
          invoke PntTextA, dColBefore, dY, edi, dY2, addr [xbx].DBG_ROW.cBefore, DbgClr.Dim, DT_LEFT, hDbgWinFont
        .endif
        invoke PntTextA, dColType, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cType, DbgClr.Type_, DT_LEFT, hDbgWinFont
      .endif
    .endif
    m2m dY, dY2, eax
    inc esi
  .endw
  mov eax, dY
  add eax, dDbgScroll[DBGP_VARIABLES*4]
  mov dDbgContent[DBGP_VARIABLES*4], eax

  ;Filter bar: the controls are placed by DbgPaneLayout
  mov dPntTop, 0
  invoke PntFill, 0, 0, dPntWidth, dBar, DbgClr.Bk
  mov ecx, dBar
  dec ecx
  mov dY, ecx
  invoke PntFill, 0, dY, dPntWidth, dBar, DbgClr.Line
  invoke AppTrStr, addr szDbgwFilter
  invoke PntText, dPntPad, 0, dPntWidth, dY, xax, DbgClr.Dim, DT_LEFT, hDbgTextFont

  ;Column titles
  invoke PntHead, dBar, dHead
  mov eax, dBar
  add eax, dHead
  mov dY2, eax
  invoke AppTrStr, addr szDbgwName
  mov edi, dColValue
  sub edi, DBG_COL_LINE + 1
  invoke PntText, dPntPad, dBar, edi, dY2, xax, DbgClr.Text, DT_LEFT, hDbgTextBold
  invoke AppTrStr, addr szDbgwValue
  mov edi, dColBefore
  sub edi, DBG_COL_LINE + 1
  invoke PntText, dColValue, dBar, edi, dY2, xax, DbgClr.Text, DT_LEFT, hDbgTextBold
  invoke AppTrStr, addr szDbgwBefore
  mov edi, dColType
  sub edi, DBG_COL_LINE + 1
  invoke PntText, dColBefore, dBar, edi, dY2, xax, DbgClr.Text, DT_LEFT, hDbgTextBold
  invoke AppTrStr, addr szDbgwType
  invoke PntText, dColType, dBar, dPntWidth, dY2, xax, DbgClr.Text, DT_LEFT, hDbgTextBold

  ;Borders that can be moved
  invoke AdeScale, 5
  add dBar, eax
  sub dY2, eax
  xor ebx, ebx
  .while ebx < 3
    invoke DbgColPixel, ebx
    sub eax, DBG_COL_LINE
    mov edi, eax
    lea eax, [edi + 1]
    mov dXPos, eax
    invoke PntFill, edi, dBar, dXPos, dY2, DbgClr.Dim
    inc ebx
  .endw
  ret
PntVariables endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntStack
; Purpose:    Draw the call stack.

PntStack proc uses xbx xdi xsi
  local dY:DWORD, dY2:DWORD, dHead:DWORD, dXPos:DWORD, dBk:DWORD, dFrame:DWORD, dRight:DWORD, dLineX:DWORD

  invoke AdeScale, DBGW_HEAD
  mov dHead, eax
  mov dPntTop, eax
  sub eax, dDbgScroll[DBGP_STACK*4]
  mov dY, eax
  mov dFrame, -1
  mov xcx, pDbgRows[DBGL_STACK*sizeof(POINTER)]
  .if xcx != NULL
    m2m dFrame, [xcx].DBG_ROWS.dFrame, eax
  .endif
  mov eax, dPntWidth
  sub eax, dPntPad
  mov dRight, eax
  mov eax, dPntChar
  imul eax, eax, 7
  mov ecx, dRight
  sub ecx, eax
  mov dLineX, ecx
  invoke AdeScale, 16
  add eax, dPntPad
  mov dXPos, eax
  xor esi, esi
  .while TRUE
    invoke DbgWinRow, DBGL_STACK, esi
    .break .if xax == NULL
    mov xbx, xax
    mov eax, dY
    add eax, dPntRow
    mov dY2, eax
    m2m dBk, DbgClr.Bk, eax
    .if esi == dFrame
      m2m dBk, DbgClr.Current, eax
    .endif
    invoke PntFill, 0, dY, dPntWidth, dY2, dBk
    .if esi == dFrame
      invoke PntChevron, dPntPad, dY, FALSE, DbgClr.Type_
    .endif
    invoke PntTextA, dXPos, dY, dLineX, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Text, DT_LEFT, hDbgWinFont
    invoke PntTextA, dLineX, dY, dRight, dY2, addr [xbx].DBG_ROW.cValue, DbgClr.Dim, DT_RIGHT, hDbgWinFont
    invoke PntHot, 0, dY, dPntWidth, dY2, DBGH_FRAME, DBGL_STACK, esi, 0
    m2m dY, dY2, eax
    inc esi
  .endw
  mov eax, dY
  add eax, dDbgScroll[DBGP_STACK*4]
  mov dDbgContent[DBGP_STACK*4], eax

  mov dPntTop, 0
  invoke PntHead, 0, dHead
  invoke AppTrStr, addr szDbgwFunction
  invoke PntText, dPntPad, 0, dLineX, dHead, xax, DbgClr.Text, DT_LEFT, hDbgTextBold
  invoke AppTrStr, addr szDbgwLine
  invoke PntText, dLineX, 0, dRight, dHead, xax, DbgClr.Text, DT_RIGHT, hDbgTextBold
  ret
PntStack endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PntMemory
; Purpose:    Draw the memory: 16 bytes per line if there is enough space, otherwise 8.

PntMemory proc uses xbx xdi xsi
  local dY:DWORD, dY2:DWORD, dHead:DWORD, dHexX:DWORD, dTextX:DWORD, dBk:DWORD, dPer:DWORD, dPart:DWORD
  local dXPos:DWORD, dX2:DWORD, dByte:DWORD, cItem[4]:CHRA, dLine:DWORD, cTitle[200]:CHR, dTitleEnd:DWORD, dColor:DWORD

  invoke AdeScale, DBGW_HEAD
  mov dHead, eax
  mov dPntTop, eax
  sub eax, dDbgScroll[DBGP_MEMORY*4]
  mov dY, eax
  ;Address (12), hexadecimal, characters
  mov eax, dPntChar
  imul eax, eax, 14
  add eax, dPntPad
  mov dHexX, eax
  mov dPer, 1                                           ;Rows of 8 bytes per line
  mov eax, dPntChar
  imul eax, eax, 49 + 17
  add eax, dHexX
  .if SDWORD ptr eax <= SDWORD ptr dPntWidth
    mov dPer, 2
  .endif
  mov eax, dPer
  imul eax, eax, 24
  inc eax
  mul dPntChar
  add eax, dHexX
  mov dTextX, eax

  mov dLine, 0
  xor esi, esi
  .while TRUE
    invoke DbgWinRow, DBGL_MEMORY, esi
    .break .if xax == NULL
    mov xbx, xax
    mov eax, dY
    add eax, dPntRow
    mov dY2, eax
    m2m dBk, DbgClr.Bk, eax
    .if dLine & 1
      m2m dBk, DbgClr.Alt, eax
    .endif
    invoke PntFill, 0, dY, dPntWidth, dY2, dBk
    invoke PntTextA, dPntPad, dY, dHexX, dY2, addr [xbx].DBG_ROW.cName, DbgClr.Dim, DT_LEFT, hDbgWinFont
    mov dPart, 0
    .while TRUE
      ;Bytes, the changed ones are red
      mov dByte, 0
      .while dByte < 8
        mov eax, dByte
        lea ecx, [eax + 2*eax]
        movzx edx, WORD ptr [xbx].DBG_ROW.cValue[xcx]
        mov DWORD ptr cItem, edx
        m2m dColor, DbgClr.Text, eax
        .ifBitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
          .if dx != WORD ptr [xbx].DBG_ROW.cBefore[xcx]
            m2m dColor, DbgClr.Changed, eax
          .endif
        .endif
        mov eax, dPart
        lea eax, [8*eax]
        add eax, dByte
        lea eax, [eax + 2*eax]
        mul dPntChar
        add eax, dHexX
        mov dXPos, eax
        mov ecx, dPntChar
        lea ecx, [ecx + 2*ecx]
        add eax, ecx
        mov dX2, eax
        invoke PntTextA, dXPos, dY, dX2, dY2, addr cItem, dColor, DT_LEFT, hDbgWinFont
        inc dByte
      .endw
      mov eax, dPart
      shl eax, 3
      mul dPntChar
      add eax, dTextX
      mov dXPos, eax
      invoke PntTextA, dXPos, dY, dPntWidth, dY2, addr [xbx].DBG_ROW.cType, DbgClr.Dim, DT_LEFT, hDbgWinFont
      inc esi
      inc dPart
      mov eax, dPart
      .break .if eax >= dPer
      invoke DbgWinRow, DBGL_MEMORY, esi
      .break .if xax == NULL
      mov xbx, xax
    .endw
    m2m dY, dY2, eax
    inc dLine
  .endw
  mov eax, dY
  add eax, dDbgScroll[DBGP_MEMORY*4]
  mov dDbgContent[DBGP_MEMORY*4], eax

  mov dPntTop, 0
  invoke PntHead, 0, dHead
  invoke AppTrStr, addr szDbgwMemory
  invoke StrCCopy, addr cTitle, xax, 60
  .if cDbgMemName[0] != 0
    invoke StrCatW, addr cTitle, $OfsCStrW(": ")
    invoke StrCatW, addr cTitle, addr cDbgMemName
  .endif
  invoke PntTextWidth, addr cTitle, hDbgTextBold
  add eax, dPntPad
  add eax, dPntPad
  add eax, dPntPad
  mov dTitleEnd, eax
  invoke PntText, dPntPad, 0, dPntWidth, dHead, addr cTitle, DbgClr.Text, DT_LEFT, hDbgTextBold
  mov eax, dPntWidth
  sub eax, dPntPad
  mov dX2, eax
  invoke AppTrStr, addr szDbgwFollow
  invoke PntText, dTitleEnd, 0, dX2, dHead, xax, DbgClr.Dim, DT_RIGHT, hDbgTextFont
  invoke PntHot, 0, 0, dPntWidth, dHead, DBGH_MEMADDR, 0, 0, 0
  ret
PntMemory endp


; ==================================================================================================
;    Window
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgHexValue
; Purpose:    Value of "0x..." (backticks are skipped).
; Return:     xax = Value, 0 = not hexadecimal (32 bit code: or more than 32 bits).

DbgHexValue proc pText:POINTER
  mov xcx, pText
  xor eax, eax
  .if WORD ptr [xcx] == "x0"
    add xcx, 2
    .while TRUE
      movzx edx, BYTE ptr [xcx]
      .if edx >= "0" && edx <= "9"
        sub edx, "0"
      .elseif edx >= "a" && edx <= "f"
        sub edx, "a" - 10
      .elseif edx >= "A" && edx <= "F"
        sub edx, "A" - 10
      .elseif edx == "`"
        inc xcx
        .continue
      .else
        .break
      .endif
if TARGET_BITNESS eq 32
      .if eax >= 10000000h                              ;More than 32 bits
        xor eax, eax
        .break
      .endif
endif
      shl xax, 4
      or xax, xdx
      inc xcx
    .endw
  .endif
  ret
DbgHexValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinRedraw
; Purpose:    Draw everything again.

DbgWinRedraw proc uses xbx
  xor ebx, ebx
  .while ebx < DBGP_COUNT
    lea xcx, hDbgPane
    invoke InvalidateRect, [xcx + sizeof(HWND)*xbx], NULL, FALSE
    inc ebx
  .endw
  ret
DbgWinRedraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgTextWidth
; Purpose:    Width of a text outside of WM_PAINT.
; Return:     eax = Pixels.

DbgTextWidth proc pText:PSTRING, hFont:HFONT
  local hDC:HDC, hPrevDC:HDC, hPrevFont:HFONT, dWidth:DWORD

  m2m hPrevDC, hDbgDC, xax
  mov hDC, $invoke(GetDC, hDbgWin)
  mov hDbgDC, xax
  mov hPrevFont, $invoke(SelectObject, hDC, hFont)
  mov dWidth, $32($invoke(PntTextWidth, pText, hFont))
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, hDbgWin, hDC
  m2m hDbgDC, hPrevDC, xax
  mov eax, dWidth
  ret
DbgTextWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgButtonPlace
; Purpose:    Place a button in a bar.
; Arguments:  Arg1: DBGB_xxx.
;             Arg2: Left side, or right side if Arg4 = TRUE.
;             Arg3: Height of the bar.
;             Arg4: TRUE = right aligned.
; Return:     eax = Position of the next button.

DbgButtonPlace proc uses xbx xdi dButton:DWORD, dXPos:DWORD, dBarHeight:DWORD, dRight:DWORD
  local cText[80]:CHR, dWidth:DWORD, dHeight:DWORD, hButton:HWND

  mov eax, dButton
  lea xcx, hDbgButton
  mov xax, [xcx + sizeof(HWND)*xax]
  mov hButton, xax
  invoke GetWindowText, hButton, addr cText, lengthof cText
  mov ebx, $32($invoke(DbgTextWidth, addr cText, hDbgTextFont))
  invoke AdeScale, 26
  add eax, ebx
  mov dWidth, eax
  mov dHeight, $32($invoke(AdeScale, DBGW_CONTROL))
  mov ecx, dBarHeight
  sub ecx, eax
  shr ecx, 1
  mov edi, ecx
  mov eax, dXPos
  .if dRight != FALSE
    sub eax, dWidth
    mov dXPos, eax
  .endif
  invoke SetWindowPos, hButton, 0, dXPos, edi, dWidth, dHeight, SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
  xor eax, eax                                          ;The controls contain their distance
  .if dRight != FALSE
    mov ecx, dXPos
    sub ecx, eax
    mov eax, ecx
  .else
    add eax, dXPos
    add eax, dWidth
  .endif
  ret
DbgButtonPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgPaneLayout
; Purpose:    Place the controls in the bar of a pane.
; Arguments:  Arg1: DBGP_xxx.

DbgPaneLayout proc uses xbx xdi xsi dPane:DWORD
  local Client:RECT, dBar:DWORD, dPad:DWORD, dHeight:DWORD, dTop:DWORD

  mov dBar, $32($invoke(AdeScale, DBGW_BAR))
  mov dPad, $32($invoke(AdeScale, DBGW_PAD))
  .if dPane == DBGP_REGISTERS
    m2m dDbgBtnAvail, dDbgRegAvail, eax
    mov edi, dPad
    xor ebx, ebx
    .while ebx < DBGS_SET_COUNT
      bt dDbgRegAvail, ebx                              ;Only what this CPU and program have
      .if CARRY?
        mov edi, $32($invoke(DbgButtonPlace, ebx, edi, dBar, FALSE))
      .else
        lea xcx, hDbgButton
        invoke ShowWindow, [xcx + sizeof(HWND)*xbx], SW_HIDE
      .endif
      inc ebx
    .endw
  .elseif dPane == DBGP_VARIABLES
    invoke GetClientRect, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], addr Client
    mov eax, Client.right
    sub eax, dPad
    mov esi, $32($invoke(DbgButtonPlace, DBGB_CHANGED, eax, dBar, TRUE))
    invoke AppTrStr, addr szDbgwFilter
    mov edi, $32($invoke(DbgTextWidth, xax, hDbgTextFont))
    add edi, dPad
    add edi, dPad
    sub esi, edi
    .if SDWORD ptr esi < 20
      xor esi, esi
    .endif
    mov dHeight, $32($invoke(AdeScale, DBGW_CONTROL))
    mov ecx, dBar
    sub ecx, eax
    shr ecx, 1
    mov dTop, ecx
    invoke SetWindowPos, hDbgFilter, 0, edi, dTop, esi, dHeight, SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  ret
DbgPaneLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinLayout
; Purpose:    Place the location and the dock below the caption.

DbgWinLayout proc
  local Client:RECT, dTop:DWORD, dPad:DWORD, dHeight:DWORD

  invoke GetClientRect, hDbgWin, addr Client
  OCall pDbgWindow::NeoWindow.GetWorkRect, addr Client
  mov dPad, $32($invoke(AdeScale, DBGW_PAD))
  mov dHeight, $32($invoke(AdeScale, DBGW_WHERE))
  mov eax, Client.right
  sub eax, dPad
  sub eax, dPad
  invoke MoveWindow, hDbgWhere, dPad, Client.top, eax, dHeight, TRUE
  mov eax, Client.top
  add eax, dHeight
  mov dTop, eax
  mov eax, Client.bottom
  sub eax, dTop
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov Client.bottom, eax
  invoke MoveWindow, hDbgDock, 0, dTop, Client.right, Client.bottom, TRUE
  ret
DbgWinLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinTexts
; Purpose:    Set the translated texts of the buttons and tabs.

DbgWinTexts proc uses xbx
  local cText[80]:CHR, pTitle:PSTRING

  xor ebx, ebx
  .while ebx < DBGB_COUNT
    .if ebx < DBGB_CHANGED
      lea xcx, pDbgwSets
      mov xax, [xcx + sizeof(POINTER)*xbx]
    .else
      lea xax, szDbgwOnlyChanged
    .endif
    invoke AppTrStr, xax
    invoke StrCCopy, addr cText, xax, 60
    lea xcx, hDbgButton
    invoke SetWindowText, [xcx + sizeof(HWND)*xbx], addr cText
    inc ebx
  .endw
  xor ebx, ebx
  .while ebx < DBGP_FRAME
    lea xcx, pDbgwTabs
    invoke AppTrStr, [xcx + sizeof(POINTER)*xbx]
    mov pTitle, xax
    lea xcx, hDbgPane
    mov xax, [xcx + sizeof(HWND)*xbx]
    invoke SendMessage, hDbgDock, NDKM_SETTEXT, xax, pTitle
    invoke DbgPaneLayout, ebx
    inc ebx
  .endw
  invoke DbgWinLayout
  ret
DbgWinTexts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinChecks
; Purpose:    Show the state of the buttons that are on or off.

DbgWinChecks proc uses xbx xdi
  xor ebx, ebx
  .while ebx <= DBGB_CHANGED
    xor edi, edi
    .if ebx == DBGB_CHANGED
      mov edi, dDbgOnlyChanged
    .else
      bt dDbgRegSets, ebx
      adc edi, 0
    .endif
    lea xcx, hDbgButton
    invoke SendMessage, [xcx + sizeof(HWND)*xbx], BM_SETCHECK, xdi, 0
    inc ebx
  .endw
  ret
DbgWinChecks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinOwns
; Purpose:    Check if a window belongs to the debugger window, also in a floating pane.
; Arguments:  Arg1: Window HANDLE.
; Return:     eax = TRUE if it belongs to it.

DbgWinOwns proc uses xbx hWindow:HWND
  .if hWindow != 0 && hDbgWin != 0
    invoke GetAncestor, hWindow, GA_ROOT
    .if xax == hDbgWin
      mov eax, TRUE
      ret
    .endif
    mov xbx, xax
    invoke GetWindow, xbx, GW_OWNER
    .if xax != 0 && xax == hDbgWin
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
DbgWinOwns endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinFloats
; Purpose:    Show or hide the floating windows. Windows does it only when the owner is minimized.
; Arguments:  Arg1: SW_xxx.

DbgWinFloats proc uses xbx xdi dShow:DWORD
  xor ebx, ebx
  .while ebx < DBGP_FRAME
    lea xcx, hDbgPane
    mov xdi, [xcx + sizeof(HWND)*xbx]
    invoke GetAncestor, xdi, GA_ROOT
    .if xax != 0 && xax != hDbgWin && xax != xdi
      mov xcx, xax
      invoke ShowWindow, xcx, dShow
    .endif
    inc ebx
  .endw
  ret
DbgWinFloats endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgKeyHook
; Purpose:    WH_MSGFILTER hook while the debugger window or one of its floating windows is active.
;             IsDialogMessage calls it before it looks at a key, so the function keys work whichever
;             control has the focus, also the tabs of the dock.

DbgKeyHook proc uses xbx dCode:SDWORD, wParam:WPARAM, lParam:LPARAM
  .if dCode == MSGF_DIALOGBOX
    mov xbx, lParam
    .if [xbx].MSG.message == WM_KEYDOWN || [xbx].MSG.message == WM_SYSKEYDOWN
      invoke DbgWinKeyPass, [xbx].MSG.hwnd, [xbx].MSG.message, [xbx].MSG.wParam, [xbx].MSG.lParam
      .if eax != 0
        mov eax, TRUE                                   ;The key was used
        ret
      .endif
    .endif
  .endif
  invoke CallNextHookEx, hDbgKeyHook, dCode, wParam, lParam
  ret
DbgKeyHook endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinActivate
; Purpose:    WM_ACTIVATE of the debugger window and its floating windows: IsDialogMessage before the
;             accelerators.

DbgWinActivate proc hWnd:HWND, wParam:WPARAM
  local dThread:DWORD

  .if WORD ptr wParam != WA_INACTIVE
    m2m $ObjTmpl(Application).hActiveMlsDlg, hWnd, xax
    .if hDbgKeyHook == 0
      invoke GetCurrentThreadId
      mov dThread, eax
      invoke SetWindowsHookEx, WH_MSGFILTER, offset DbgKeyHook, 0, dThread
      mov hDbgKeyHook, xax
    .endif
  .else
    mov xax, hWnd
    .if xax == $ObjTmpl(Application).hActiveMlsDlg
      m2z $ObjTmpl(Application).hActiveMlsDlg
      .if hDbgKeyHook != 0
        invoke UnhookWindowsHookEx, hDbgKeyHook
        mov hDbgKeyHook, 0
      .endif
    .endif
  .endif
  ret
DbgWinActivate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgFloatProc
; Purpose:    Subclass procedure of a floating window of the dock.

DbgFloatProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, uIDSubclass:XWORD, dwRefData:XWORD
  .if uMsg == WM_ACTIVATE
    invoke DbgWinActivate, hWnd, wParam
  .elseif uMsg == WM_NCDESTROY
    invoke DbgWinActivate, hWnd, WA_INACTIVE
    invoke RemoveWindowSubclass, hWnd, offset DbgFloatProc, 1
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
DbgFloatProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinScroll
; Purpose:    Set the scroll position of a pane.
; Arguments:  Arg1: DBGP_xxx.
;             Arg2: New position (it is limited to the content).

DbgWinScroll proc uses xbx xdi dPane:DWORD, sdPos:SDWORD
  local Client:RECT, Info:SCROLLINFO, hPane:HWND

  mov ebx, dPane
  lea xcx, hDbgPane
  mov xax, [xcx + sizeof(HWND)*xbx]
  mov hPane, xax
  invoke GetClientRect, hPane, addr Client
  lea xcx, dDbgContent
  mov eax, [xcx + 4*xbx]
  sub eax, Client.bottom
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov ecx, sdPos
  .if SDWORD ptr ecx > SDWORD ptr eax
    mov ecx, eax
  .endif
  .if SDWORD ptr ecx < 0
    xor ecx, ecx
  .endif
  mov edi, ecx
  lea xcx, dDbgScroll
  .if edi != [xcx + 4*xbx]
    mov [xcx + 4*xbx], edi
    invoke DbgEditClose, FALSE
    invoke InvalidateRect, hPane, NULL, FALSE
  .endif
  mov Info.cbSize, sizeof(SCROLLINFO)
  mov Info.fMask, SIF_ALL
  mov Info.nMin, 0
  lea xcx, dDbgContent
  mov eax, [xcx + 4*xbx]
  dec eax
  mov Info.nMax, eax
  m2m Info.nPage, Client.bottom, eax
  mov Info.nPos, edi
  mov Info.nTrackPos, 0
  invoke SetScrollInfo, hPane, SB_VERT, addr Info, TRUE
  ret
DbgWinScroll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinPaint
; Purpose:    WM_PAINT of a pane, double buffered.

DbgWinPaint proc uses xbx xdi hWnd:HWND, dPane:DWORD
  local PS:PAINTSTRUCT, Client:RECT, hMemDC:HDC, hBmp:HBITMAP, hPrevBmp:HBITMAP, Metric:TEXTMETRIC, hPrevFont:HFONT
  local hPrevBrush:HBRUSH, hPrevPen:HPEN

  invoke BeginPaint, hWnd, addr PS
  invoke GetClientRect, hWnd, addr Client
  mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
  mov hBmp, $invoke(CreateCompatibleBitmap, PS.hdc, Client.right, Client.bottom)
  mov hPrevBmp, $invoke(SelectObject, hMemDC, hBmp)
  m2m hDbgDC, hMemDC, xax
  m2m dPntPane, dPane, eax
  m2m dPntWidth, Client.right, eax
  m2m dPntHeight, Client.bottom, eax
  invoke SetBkMode, hMemDC, TRANSPARENT
  mov hPrevFont, $invoke(SelectObject, hMemDC, hDbgWinFont)
  invoke GetStockObject, DC_BRUSH
  mov hPrevBrush, $invoke(SelectObject, hMemDC, xax)
  invoke GetStockObject, DC_PEN
  mov hPrevPen, $invoke(SelectObject, hMemDC, xax)
  invoke GetTextMetrics, hMemDC, addr Metric
  m2m dPntChar, Metric.tmAveCharWidth, eax
  mov dPntRow, $32($invoke(AdeScale, DBGW_ROW))
  mov dPntPad, $32($invoke(AdeScale, DBGW_PAD))
  mov eax, dPane
  lea xcx, dDbgHotCount
  mov DWORD ptr [xcx + 4*xax], 0
  invoke PntFill, 0, 0, dPntWidth, dPntHeight, DbgClr.Bk
  .if dPane == DBGP_REGISTERS
    invoke PntRegisters
  .elseif dPane == DBGP_VARIABLES
    invoke PntVariables
  .elseif dPane == DBGP_STACK
    invoke PntStack
  .elseif dPane == DBGP_MEMORY
    invoke PntMemory
  .endif
  invoke BitBlt, PS.hdc, 0, 0, Client.right, Client.bottom, hMemDC, 0, 0, SRCCOPY
  invoke SelectObject, hMemDC, hPrevFont
  invoke SelectObject, hMemDC, hPrevBrush
  invoke SelectObject, hMemDC, hPrevPen
  invoke SelectObject, hMemDC, hPrevBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hMemDC
  invoke EndPaint, hWnd, addr PS

  ;The content may have a new height
  .if dPane != DBGP_FRAME
    mov ebx, dPane
    lea xcx, dDbgScroll
    mov eax, [xcx + 4*xbx]
    .if ebx == DBGP_VARIABLES && dDbgSelReveal != FALSE
      mov dDbgSelReveal, FALSE
      .if dDbgSelTop != -1
        ;dDbgSelTop contains the fixed titles
        invoke AdeScale, DBGW_BAR
        mov edi, eax
        invoke AdeScale, DBGW_HEAD
        add edi, eax
        mov ecx, dDbgSelTop
        sub ecx, edi
        mov eax, dDbgScroll[DBGP_VARIABLES*4]
        .if SDWORD ptr ecx < SDWORD ptr eax
          mov eax, ecx
        .else
          mov ecx, dDbgSelTop
          add ecx, dPntRow
          sub ecx, Client.bottom
          .if SDWORD ptr ecx > SDWORD ptr eax
            mov eax, ecx
          .endif
        .endif
      .else
        mov eax, dDbgScroll[DBGP_VARIABLES*4]
      .endif
    .endif
    invoke DbgWinScroll, ebx, eax
  .endif
  ret
DbgWinPaint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinIniNum
; Purpose:    Save a number in ADE.ini.

DbgWinIniNum proc pKey:PSTRING, dValue:DWORD
  local cNum[16]:CHR

  .if $ObjTmpl(Application).pIniFile != NULL
    invoke wsprintf, addr cNum, $OfsCStr("%d"), dValue
    invoke WritePrivateProfileString, addr szDbgwSection, pKey, addr cNum, $ObjTmpl(Application).pIniFile
  .endif
  ret
DbgWinIniNum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinTheme
; Purpose:    Set the colors: panes, edit controls, scroll bars, title bar of the window.

DbgWinTheme proc uses xbx xdi
  local pSetAttribute:PAppDwmSetAttrProc, dValue:DWORD

  lea xax, DbgLightColors
  .if dAdeDark != FALSE
    lea xax, DbgDarkColors
  .endif
  invoke MemClone, addr DbgClr, xax, sizeof(DBG_COLORS)
  ;The panes take the colors of the shared theme (AppThemeApply)
  mov DbgClr.Bk, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_WINDOW))
  mov ebx, eax
  mov DbgClr.Alt, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.MixColors, ebx, DbgClr.Head, 128))
  mov DbgClr.Text, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_WINDOWTEXT))
  mov DbgClr.Pressed, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_ACCENT))
  mov DbgClr.Border, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_BORDER))
  .if hDbgBkBrush != 0
    invoke DeleteObject, hDbgBkBrush
  .endif
  mov hDbgBkBrush, $invoke(CreateSolidBrush, DbgClr.Bk)
  xor ebx, ebx
  .while ebx < DBGP_FRAME
    lea xcx, hDbgPane
    mov xcx, [xcx + sizeof(HWND)*xbx]
    .if dAdeDark != FALSE
      invoke SetWindowTheme, xcx, $OfsCStrW("DarkMode_Explorer"), NULL
    .else
      invoke SetWindowTheme, xcx, $OfsCStrW("Explorer"), NULL
    .endif
    inc ebx
  .endw
  invoke LoadLibrary, $OfsCStr("dwmapi.dll")
  .if xax != 0
    mov xbx, xax
    invoke GetProcAddress, xbx, $OfsCStrA("DwmSetWindowAttribute")
    .if xax != NULL
      mov pSetAttribute, xax
      m2m dValue, dAdeDark, eax
      invoke pSetAttribute, hDbgWin, 20, addr dValue, sizeof(DWORD) ;DWMWA_USE_IMMERSIVE_DARK_MODE
    .endif
    invoke FreeLibrary, xbx
  .endif
  invoke DbgWinRedraw
  invoke InvalidateRect, hDbgWhere, NULL, TRUE
  ret
DbgWinTheme endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinCaption
; Purpose:    Show the name of the program in the caption and below it the location of the
;             selected stack frame.

DbgWinCaption proc uses xdi
  local cWhere[320]:CHR, cTitle[MAX_PATH + 16]:CHR

  .if hDbgWin != 0
    invoke StrCopyW, addr cTitle, $OfsCStrW("Debug")
    .if cDbgExe[0] != 0
      invoke StrCatW, addr cTitle, $OfsCStrW(" - ")
      invoke PathFindFileNameA, addr cDbgExe
      mov xdi, xax
      invoke StrLengthW, addr cTitle
      lea xax, cTitle[sizeof(CHR)*xax]
      invoke MultiByteToWideChar, CP_ACP, 0, xdi, -1, xax, MAX_PATH
    .endif
    invoke SetWindowText, hDbgWin, addr cTitle

    mov cWhere[0], 0
    xor edi, edi
    mov xcx, pDbgRows[DBGL_STACK*sizeof(POINTER)]
    .if xcx != NULL
      mov edi, [xcx].DBG_ROWS.dFrame
    .endif
    invoke DbgWinRow, DBGL_STACK, edi
    .if xax != NULL
      mov xdi, xax
      invoke MultiByteToWideChar, CP_ACP, 0, addr [xdi].DBG_ROW.cName, -1, addr cWhere, 96
      .if cDbgWhere[0] != 0
        invoke StrCatW, addr cWhere, $OfsCStrW(", ")
        invoke StrCatW, addr cWhere, addr cDbgWhere
      .endif
    .endif
    invoke SetWindowText, hDbgWhere, addr cWhere
  .endif
  ret
DbgWinCaption endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgCapImages
; Purpose:    Give the toolbar of the caption the icons of the application (new DPI: new image list).
; Arguments:  None.
; Return:     Nothing.

DbgCapImages proc
  .if hDbgCapBar != 0
    invoke SendMessage, hDbgCapBar, TB_SETIMAGELIST, 0, $ObjTmpl(Application).IconImageList.hImageList
    invoke SendMessage, hDbgCapBar, TB_AUTOSIZE, 0, 0
    OCall pDbgWindow::NeoWindow.SetCaptionBar, hDbgCapBar
  .endif
  ret
DbgCapImages endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgCapButtons
; Purpose:    Create the toolbar in the caption: the first buttons of the Debug toolbar, with the same
;             icons and states (DbgTbUpdate). The tooltips are the texts of the Debug menu.

DbgCapButtons proc uses xbx xdi xsi
  local cText[256]:CHR, cTip[256]:CHR, BtnInfo:TBBUTTONINFO, dID:DWORD

  .if hDbgCapBar == 0
    invoke CreateWindowEx, 0, offset szNeoToolbarClass, NULL, \
                           WS_CHILD or WS_VISIBLE or TBSTYLE_TOOLTIPS or TBSTYLE_FLAT or TBSTYLE_LIST or \
                           CCS_NORESIZE or CCS_NOPARENTALIGN or CCS_NODIVIDER, \
                           0, 0, 0, 0, hDbgWin, IDC_DBG_CAPBAR, hInstance, NULL
    mov hDbgCapBar, xax
    invoke GetWindowLongPtr, hDbgCapBar, GWLP_USERDATA
    .if xax != 0
      mov [xax].$Obj(NeoToolbar).dMinSize, 24           ;As AdeToolbar
      mov [xax].$Obj(NeoToolbar).Padding.x, 4
    .endif
    invoke SendMessage, hDbgCapBar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS
    invoke SendMessage, hDbgCapBar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0
    invoke SendMessage, hDbgCapBar, TB_SETIMAGELIST, 0, $ObjTmpl(Application).IconImageList.hImageList
    invoke SendMessage, hDbgCapBar, TB_ADDBUTTONS, DBGY_COUNT + 1, \
                        offset ToolbarDebug + sizeof(DEF_TOOLBAR)  ;With the separator
    OCall pDbgWindow::NeoWindow.SetCaptionBar, hDbgCapBar
  .endif

  xor ebx, ebx
  .while ebx < DBGY_COUNT
    lea eax, [ebx + 81]
    add eax, $ObjTmpl(Application).dLangID
    mov edi, eax
    invoke LoadString, hInstance, edi, addr cText, lengthof cText
    ;"Step &over~F10|Help text" => "Step over (F10)"
    lea xsi, cText
    lea xdi, cTip
    xor edx, edx
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "|"
      mov ax, [xsi]
      add xsi, sizeof(CHR)
      .continue .if ax == "&"
      .if ax == "~"
        inc edx
        mov CHR ptr [xdi], " "
        add xdi, sizeof(CHR)
        mov ax, "("
      .endif
      mov [xdi], ax
      add xdi, sizeof(CHR)
    .endw
    .if edx != 0
      mov CHR ptr [xdi], ")"
      add xdi, sizeof(CHR)
    .endif
    mov CHR ptr [xdi], 0
    lea eax, [ebx + IDM_DBG_START]
    mov dID, eax
    invoke MemZero, addr BtnInfo, sizeof(BtnInfo)
    mov BtnInfo.cbSize, sizeof(BtnInfo)
    mov BtnInfo.dwMask, TBIF_TEXT
    lea xax, cTip
    mov BtnInfo.pszText, xax
    invoke SendMessage, hDbgCapBar, TB_SETBUTTONINFO, dID, addr BtnInfo
    inc ebx
  .endw
  OCall pDbgWindow::NeoWindow.SetCaptionBar, hDbgCapBar
  invoke DbgTbUpdate
  ret
DbgCapButtons endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinWhere
; Purpose:    Remember the source line that is shown now for the title bar.
; Arguments:  Arg1: -> Full file name or NULL.
;             Arg2: Line number.
;             Arg3: -> Source text.

DbgWinWhere proc uses xbx xdi pFile:POINTER, dLine:DWORD, pText:POINTER
  mov cDbgWhere[0], 0
  .if pFile != NULL
    mov xbx, $invoke(PathFindFileNameW, pFile)
    invoke StrCCopyW, addr cDbgWhere, xbx, 80
    invoke StrLengthW, addr cDbgWhere
    lea xcx, cDbgWhere
    lea xdi, [xcx + sizeof(CHRW)*xax]
    invoke AppTrStr, addr szDbgwLine
    invoke wsprintfW, xdi, $OfsCStrW(" (%s %d)"), xax, dLine
    .if pText != NULL
      mov xbx, pText
      .while CHRW ptr [xbx] == " " || CHRW ptr [xbx] == 9
        add xbx, sizeof(CHRW)
      .endw
      .if CHRW ptr [xbx] != 0
        invoke StrCatW, addr cDbgWhere, $OfsCStrW(":  ")
        invoke StrLengthW, addr cDbgWhere
        lea xcx, cDbgWhere
        lea xdi, [xcx + sizeof(CHRW)*xax]
        xor ecx, ecx
        .while ecx < 80                                 ;Runs of blanks => one blank
          mov ax, [xbx]
          add xbx, sizeof(CHRW)
          .break .if ax == 0
          .if ax == 9
            mov ax, " "
          .endif
          .if ax == " " && CHRW ptr [xdi - sizeof(CHRW)] == " "
            .continue
          .endif
          mov [xdi], ax
          add xdi, sizeof(CHRW)
          inc ecx
        .endw
        mov CHRW ptr [xdi], 0
      .endif
    .endif
  .endif
  invoke DbgWinCaption
  ret
DbgWinWhere endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinFollow
; Purpose:    Show the memory a value points to.
; Arguments:  Arg1: DBGL_xxx.
;             Arg2: Index.
; Return:     Nothing.

DbgWinFollow proc uses xbx dList:DWORD, dIndex:DWORD
  local qValue:QWORD

  .if dDbgState == DBGS_STOPPED
    invoke DbgWinRow, dList, dIndex
    .if xax != NULL
      mov xbx, xax
      invoke DbgHexValue, addr [xbx].DBG_ROW.cValue
      QwZero qValue
      mov XWORD ptr qValue, xax
      .if xax >= 10000h
        invoke MultiByteToWideChar, CP_ACP, 0, addr [xbx].DBG_ROW.cName, -1, addr cDbgMemName, 100
        invoke wsprintfA, addr cDbgSetValue, $OfsCStrA("0x%X%08X"), DWORD ptr qValue[4], DWORD ptr qValue
        mov dDbgScroll[DBGP_MEMORY*4], 0
        mov dDbgSetList, DBGL_MEMORY
        mov dDbgSetIndex, 0
        mov dDbgSetCell, -1
        invoke DbgSend, DBGC_SETVALUE
      .endif
    .endif
  .endif
  ret
DbgWinFollow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgEditClose
; Purpose:    End the change of a value.
; Arguments:  Arg1: TRUE = send the new value to the program.
; Return:     Nothing.

DbgEditClose proc uses xbx xdi dAccept:DWORD
  local cText[256]:CHR

  .if hDbgEdit != 0
    mov xbx, hDbgEdit
    mov hDbgEdit, 0                                     ;WM_KILLFOCUS comes back here
    mov xdi, $invoke(GetParent, xbx)
    .if dAccept != FALSE
      invoke GetWindowText, xbx, addr cText, lengthof cText
      .if eax != 0 && dDbgState == DBGS_STOPPED
        .if dDbgEditList == DBGL_MEMORY
          invoke StrCCopy, addr cDbgMemName, addr cText, 60
          mov dDbgScroll[DBGP_MEMORY*4], 0
        .endif
        invoke WideCharToMultiByte, CP_ACP, 0, addr cText, -1, addr cDbgSetValue, 256, NULL, NULL
        m2m dDbgSetList, dDbgEditList, eax
        m2m dDbgSetIndex, dDbgEditIndex, eax
        m2m dDbgSetCell, dDbgEditCell, eax
        invoke DbgSend, DBGC_SETVALUE
      .endif
    .endif
    invoke GetFocus
    .if xax == xbx
      invoke SetFocus, xdi
    .endif
    invoke DestroyWindow, xbx
  .endif
  ret
DbgEditClose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinStepped
; Purpose:    After a command given in this window: if the program runs now, the window becomes active
;             again at the next stop (DbgShowStop).
; Arguments:  Arg1: Window that gets the focus.

DbgWinStepped proc hFocusWnd:HWND
  .if dDbgState == DBGS_RUNNING
    m2m hDbgStepFocus, hFocusWnd, xax
  .endif
  ret
DbgWinStepped endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinKeyPass
; Purpose:    The window is handled like a modeless dialog, so the accelerators of ADE don't reach
;             the source text while it is active. The function keys (run, step, ...) and Ctrl+Alt+D
;             are passed on here.
; Return:     eax = TRUE if the key was used.

DbgWinKeyPass proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local Msg:MSG, dPass:DWORD

  mov dPass, FALSE
  .if wParam >= VK_F1 && wParam <= VK_F24
    mov dPass, TRUE
  .elseif wParam == "D"
    invoke GetKeyState, VK_CONTROL
    .if eax & 8000h
      invoke GetKeyState, VK_MENU
      .if eax & 8000h
        mov dPass, TRUE
      .endif
    .endif
  .endif
  xor eax, eax
  .if dPass != FALSE
    invoke MemZero, addr Msg, sizeof(MSG)
    m2m Msg.hwnd, hWnd, xax
    m2m Msg.message, uMsg, eax
    m2m Msg.wParam, wParam, xax
    m2m Msg.lParam, lParam, xax
    invoke TranslateAccelerator, $ObjTmpl(Application).hWnd, $ObjTmpl(Application).hAccelerators, addr Msg
    mov dPass, eax
    invoke DbgWinStepped, hWnd
    mov eax, dPass
  .endif
  ret
DbgWinKeyPass endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgEditProc
; Purpose:    Subclass procedure of the edit control that changes a value.

DbgEditProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, uIDSubclass:XWORD, dwRefData:XWORD
  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset DbgEditProc, 1
  .else
    .if uMsg == WM_GETDLGCODE
      mov eax, DLGC_WANTALLKEYS
      ret
    .elseif uMsg == WM_KEYDOWN
      .if wParam == VK_RETURN
        invoke DbgEditClose, TRUE
        xor eax, eax
        ret
      .elseif wParam == VK_ESCAPE
        invoke DbgEditClose, FALSE
        xor eax, eax
        ret
      .endif
    .elseif uMsg == WM_CHAR
      .if wParam == VK_RETURN || wParam == VK_ESCAPE    ;No beep
        xor eax, eax
        ret
      .endif
    .elseif uMsg == WM_KILLFOCUS
      invoke DbgEditClose, FALSE
      xor eax, eax
      ret
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
DbgEditProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgEditOpen
; Purpose:    Change a value in place.
; Arguments:  Arg1: DBGP_xxx.
;             Arg2: -> DBG_HOT of the value.
; Return:     Nothing.

DbgEditOpen proc uses xbx xdi xsi dPane:DWORD, pHot:POINTER
  local Hot:DBG_HOT, cText[256]:CHR, cValue[256]:CHRA, dWidth:DWORD, dHeight:DWORD, dItem:DWORD

  .if dDbgState != DBGS_STOPPED
    ret
  .endif
  mov xax, pHot
  invoke MemClone, addr Hot, xax, sizeof(DBG_HOT)
  invoke DbgEditClose, FALSE
  .if Hot.dCmd == DBGH_MEMADDR
    mov Hot.dList, DBGL_MEMORY
    mov Hot.dCell, -1
    mov cValue[0], 0
    invoke DbgWinRow, DBGL_MEMORY, 0
    .if xax != NULL
      mov xdi, xax
      invoke lstrcpyA, addr cValue, $OfsCStrA("0x")
      invoke lstrcatA, addr cValue, addr [xdi].DBG_ROW.cName
    .endif
  .else
    invoke DbgWinRow, Hot.dList, Hot.dIndex
    .if xax == NULL
      ret
    .endif
    mov xdi, xax
    .if [xdi].DBG_ROW.cValue[0] == 0
      ret                                               ;Structure: only its members have values
    .endif
    invoke lstrcpynA, addr cValue, addr [xdi].DBG_ROW.cValue, 200
    .if Hot.dCell != -1                                 ;Element of a vector
      lea xsi, [xdi].DBG_ROW.cType
      mov dItem, 0
      .while TRUE
        invoke DbgWordNext, xsi, addr cValue
        .break .if xax == NULL
        mov xsi, xax
        mov eax, dItem
        .break .if eax == Hot.dCell
        inc dItem
      .endw
    .endif
  .endif
  m2m dDbgEditList, Hot.dList, eax
  m2m dDbgEditIndex, Hot.dIndex, eax
  m2m dDbgEditCell, Hot.dCell, eax
  mov eax, Hot.Area.right
  sub eax, Hot.Area.left
  mov dWidth, eax
  mov eax, Hot.Area.bottom
  sub eax, Hot.Area.top
  mov dHeight, eax
  mov eax, dPane
  lea xcx, hDbgPane
  mov xbx, [xcx + sizeof(HWND)*xax]
  invoke CreateWindowEx, 0, $OfsCStr("EDIT"), NULL, WS_CHILD or WS_VISIBLE or WS_BORDER or ES_AUTOHSCROLL, \
                         Hot.Area.left, Hot.Area.top, dWidth, dHeight, xbx, 0, hInstance, NULL
  .if xax != 0
    mov xbx, xax
    invoke SendMessage, xbx, WM_SETFONT, hDbgWinFont, FALSE
    invoke MultiByteToWideChar, CP_ACP, 0, addr cValue, -1, addr cText, lengthof cText
    invoke SetWindowText, xbx, addr cText
    invoke SendMessage, xbx, EM_SETSEL, 0, -1
    invoke SetWindowSubclass, xbx, offset DbgEditProc, 1, 0
    invoke SetFocus, xbx
    mov hDbgEdit, xbx
  .endif
  ret
DbgEditOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinExpand
; Purpose:    Expand or collapse a variable or a section.
; Arguments:  Arg1: DBGL_xxx.
;             Arg2: Index, 0FFFFh = section.
; Return:     eax = TRUE if the item can be expanded.

DbgWinExpand proc dList:DWORD, dIndex:DWORD
  .if dIndex == 0FFFFh
    mov eax, dDbgCollapsed
    mov ecx, dList
    btc eax, ecx
    mov dDbgCollapsed, eax
    invoke DbgVisBuild
    invoke InvalidateRect, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], NULL, FALSE
    mov eax, TRUE
    ret
  .endif
  .if dDbgState == DBGS_STOPPED
    invoke DbgWinRow, dList, dIndex
    .if xax != NULL
      .ifBitSet [xax].DBG_ROW.dFlags, DBGR_EXPANDABLE
        m2m dDbgSetList, dList, eax
        m2m dDbgSetIndex, dIndex, eax
        invoke DbgSend, DBGC_EXPAND
        mov eax, TRUE
        ret
      .endif
    .endif
  .endif
  xor eax, eax
  ret
DbgWinExpand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinClick
; Purpose:    Click or double click in a pane.
; Arguments:  Arg1: DBGP_xxx.
;             Arg2: Mouse position.
;             Arg3: Mouse position.
;             Arg4: TRUE = double click.
; Return:     eax = TRUE if there is a clickable area.

DbgWinClick proc uses xbx xdi xsi dPane:DWORD, sdX:SDWORD, sdY:SDWORD, dDouble:DWORD
  local dValue:DWORD

  ;The last recorded area at this position
  mov eax, dPane
  lea xcx, dDbgHotCount
  mov esi, [xcx + 4*xax]
  imul eax, eax, DBG_HOT_MAX
  add eax, esi
  imul eax, eax, sizeof(DBG_HOT)
  lea xbx, DbgHots
  add xbx, xax
  xor edi, edi
  .while esi != 0
    dec esi
    sub xbx, sizeof(DBG_HOT)
    mov eax, sdX
    mov ecx, sdY
    .if SDWORD ptr eax >= SDWORD ptr [xbx].DBG_HOT.Area.left && SDWORD ptr eax < SDWORD ptr [xbx].DBG_HOT.Area.right && \
        SDWORD ptr ecx >= SDWORD ptr [xbx].DBG_HOT.Area.top && SDWORD ptr ecx < SDWORD ptr [xbx].DBG_HOT.Area.bottom
      inc edi
      .break
    .endif
  .endw
  .if edi == 0
    xor eax, eax
    ret
  .endif

  mov edi, [xbx].DBG_HOT.dCmd
  .if dPane == DBGP_VARIABLES
    m2m dDbgSelList, [xbx].DBG_HOT.dList, eax
    m2m dDbgSelIndex, [xbx].DBG_HOT.dIndex, eax
    invoke InvalidateRect, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], NULL, FALSE
  .endif

  .if edi == DBGH_VALUE
    .if dDouble != FALSE
      invoke DbgEditOpen, dPane, xbx
    .elseif [xbx].DBG_HOT.dCell == -1
      invoke DbgWinFollow, [xbx].DBG_HOT.dList, [xbx].DBG_HOT.dIndex
    .endif
  .elseif edi == DBGH_EXPAND || edi == DBGH_SECTION
    invoke DbgWinExpand, [xbx].DBG_HOT.dList, [xbx].DBG_HOT.dIndex
  .elseif edi == DBGH_FORMAT
    m2m dDbgVecFormat, [xbx].DBG_HOT.dIndex, eax
    invoke DbgWinIniNum, addr szDbgwKeyFormat, eax
    invoke DbgSend, DBGC_REFRESH
    invoke DbgWinRedraw
  .elseif edi == DBGH_FLAG
    .if dDbgState == DBGS_STOPPED
      invoke DbgWinRow, DBGL_REGISTERS, [xbx].DBG_HOT.dIndex
      .if xax != NULL
        invoke DbgHexValue, addr [xax].DBG_ROW.cValue
        mov ecx, [xbx].DBG_HOT.dCell
        btc eax, ecx
        mov dValue, eax
        invoke wsprintfA, addr cDbgSetValue, $OfsCStrA("0x%X"), dValue
        mov dDbgSetList, DBGL_REGISTERS
        m2m dDbgSetIndex, [xbx].DBG_HOT.dIndex, eax
        mov dDbgSetCell, -1
        invoke DbgSend, DBGC_SETVALUE
      .endif
    .endif
  .elseif edi == DBGH_FRAME
    .if dDbgState == DBGS_STOPPED && dDouble == FALSE
      mov esi, [xbx].DBG_HOT.dIndex
      mov dDbgSetIndex, esi
      invoke DbgSend, DBGC_FRAME
      invoke DbgWinRow, DBGL_STACK, esi
      .if xax != NULL
        invoke DbgShowFrame, xax
      .endif
    .endif
  .elseif edi == DBGH_MEMADDR
    .if dDouble != FALSE
      invoke DbgEditOpen, dPane, xbx
    .endif
  .endif
  mov eax, TRUE
  ret
DbgWinClick endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinCommand
; Purpose:    Click on a button.
; Arguments:  Arg1: DBGB_xxx.
; Return:     Nothing.

DbgWinCommand proc dButton:DWORD
  mov ecx, dButton
  .if ecx < DBGB_CHANGED
    mov eax, dDbgRegSets
    btc eax, ecx
    ;xmm are the lower halves of ymm: only one of them
    .if ecx == 4 && (eax & DBGS_SET_SSE)
      and eax, not DBGS_SET_AVX
    .elseif ecx == 5 && (eax & DBGS_SET_AVX)
      and eax, not DBGS_SET_SSE
    .endif
    .if eax == 0
      mov eax, DBGS_SET_GENERAL                         ;The pane is never empty
    .endif
    mov dDbgRegSets, eax
    invoke DbgWinIniNum, addr szDbgwKeySets, eax
    invoke DbgWinChecks
    invoke DbgSend, DBGC_REFRESH
  .elseif ecx == DBGB_CHANGED
    xor dDbgOnlyChanged, TRUE
    invoke DbgWinChecks
    invoke DbgVisBuild
    invoke InvalidateRect, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], NULL, FALSE
  .endif
  ret
DbgWinCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgVarKey
; Purpose:    Keyboard of the variables: Up, Down, Left, Right, Enter.
; Return:     eax = TRUE if the key was used.

DbgVarKey proc uses xbx xdi dKey:DWORD
  local dVis:DWORD, dOpen:DWORD

  ;Position of the selection
  mov dVis, -1
  xor ebx, ebx
  .while ebx < dDbgVisCount
    lea xcx, dDbgVis
    mov eax, [xcx + 4*xbx]
    movzx edx, ax
    shr eax, 16
    .if eax == dDbgSelList && edx == dDbgSelIndex
      mov dVis, ebx
      .break
    .endif
    inc ebx
  .endw

  .if dKey == VK_UP || dKey == VK_DOWN
    mov eax, dVis
    .if dKey == VK_DOWN || SDWORD ptr eax <= 0
      .if dKey == VK_DOWN
        inc eax
      .else
        xor eax, eax
      .endif
    .else
      dec eax
    .endif
    .if eax < dDbgVisCount
      lea xcx, dDbgVis
      mov eax, [xcx + 4*xax]
      movzx edx, ax
      shr eax, 16
      mov dDbgSelList, eax
      mov dDbgSelIndex, edx
      mov dDbgSelReveal, TRUE
      invoke InvalidateRect, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], NULL, FALSE
    .endif
    mov eax, TRUE
    ret
  .elseif dVis != -1
    .if dKey == VK_LEFT || dKey == VK_RIGHT
      mov dOpen, FALSE
      .if dDbgSelIndex == 0FFFFh
        mov eax, dDbgSelList
        bt dDbgCollapsed, eax
        .if !CARRY?
          mov dOpen, TRUE
        .endif
      .else
        invoke DbgWinRow, dDbgSelList, dDbgSelIndex
        .if xax != NULL
          .ifBitSet [xax].DBG_ROW.dFlags, DBGR_EXPANDED
            mov dOpen, TRUE
          .endif
        .endif
      .endif
      .if (dKey == VK_LEFT && dOpen != FALSE) || (dKey == VK_RIGHT && dOpen == FALSE)
        invoke DbgWinExpand, dDbgSelList, dDbgSelIndex
      .endif
      mov eax, TRUE
      ret
    .elseif dKey == VK_RETURN
      ;The recorded area of the value
      mov ebx, dDbgHotCount[DBGP_VARIABLES*4]
      lea xdi, DbgHots[DBGP_VARIABLES*DBG_HOT_MAX*sizeof(DBG_HOT)]
      .while ebx != 0
        mov eax, [xdi].DBG_HOT.dList
        mov ecx, [xdi].DBG_HOT.dIndex
        .if [xdi].DBG_HOT.dCmd == DBGH_VALUE && eax == dDbgSelList && ecx == dDbgSelIndex
          invoke DbgEditOpen, DBGP_VARIABLES, xdi
          mov eax, TRUE
          ret
        .endif
        add xdi, sizeof(DBG_HOT)
        dec ebx
      .endw
      invoke DbgWinExpand, dDbgSelList, dDbgSelIndex    ;Structure, section
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
DbgVarKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgPaneProc
; Purpose:    Window procedure of the panes. GWLP_USERDATA = DBGP_xxx.

DbgPaneProc proc uses xbx xdi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local Client:RECT, sdDelta:SDWORD, Info:SCROLLINFO, dDouble:DWORD, cText[64]:CHR
  local Mouse:POINT

  invoke GetWindowLongPtr, hWnd, GWLP_USERDATA
  mov ebx, eax
  mov edi, uMsg
  .if edi == WM_PAINT
    invoke DbgWinPaint, hWnd, ebx
    xor eax, eax
    ret
  .elseif edi == WM_ERASEBKGND
    mov eax, TRUE
    ret
  .elseif edi == WM_SIZE
    .if hDbgWin != 0
      invoke DbgPaneLayout, ebx
      invoke InvalidateRect, hWnd, NULL, FALSE
    .endif
  .elseif edi == WM_WINDOWPOSCHANGED
    ;In a floating window: it needs the same key handling
    invoke GetAncestor, hWnd, GA_ROOT
    .if hDbgWin != 0 && xax != hDbgWin
      mov xcx, xax
      invoke SetWindowSubclass, xcx, offset DbgFloatProc, 1, 0
    .endif
  .elseif edi == WM_COMMAND
    movzx eax, WORD ptr wParam
    .if eax == IDC_DBG_FILTER
      .if WORD ptr wParam[2] == EN_CHANGE
        invoke GetWindowText, hDbgFilter, addr cText, 60
        invoke WideCharToMultiByte, CP_ACP, 0, addr cText, -1, addr cDbgFilter, 64, NULL, NULL
        mov dDbgScroll[DBGP_VARIABLES*4], 0
        invoke DbgVisBuild
        invoke InvalidateRect, hWnd, NULL, FALSE
      .endif
    .elseif eax >= IDC_DBG_BUTTON && eax < IDC_DBG_BUTTON + DBGB_COUNT && WORD ptr wParam[2] == BN_CLICKED
      sub eax, IDC_DBG_BUTTON
      invoke DbgWinCommand, eax
    .endif
    xor eax, eax
    ret
  .elseif edi == WM_LBUTTONDOWN || edi == WM_LBUTTONDBLCLK
    invoke SetFocus, hWnd
    mov dDouble, FALSE
    .if edi == WM_LBUTTONDBLCLK
      mov dDouble, TRUE
    .endif
    movsx eax, WORD ptr lParam
    movsx ecx, WORD ptr lParam[2]
    mov sdDelta, ecx
    mov edi, eax
    .if ebx == DBGP_VARIABLES                           ;Border of a column title?
      invoke DbgColHit, edi, sdDelta
      .if eax != -1
        mov ebx, eax
        .if dDouble != FALSE
          invoke DbgColFit, ebx
          invoke DbgColSave
          invoke InvalidateRect, hWnd, NULL, FALSE
        .else
          invoke MemClone, addr dDbgColStart, addr dDbgColPos, sizeof(dDbgColStart)
          mov dDbgColDrag, ebx
          invoke DbgColPixel, ebx
          sub edi, eax
          mov dDbgColGrip, edi
          invoke SetCapture, hWnd
        .endif
        xor eax, eax
        ret
      .endif
    .endif
    invoke DbgWinClick, ebx, edi, sdDelta, dDouble
    xor eax, eax
    ret
  .elseif edi == WM_MOUSEMOVE && ebx == DBGP_VARIABLES && dDbgColDrag != -1
    ;Always from the start, so pushed columns come back
    invoke MemClone, addr dDbgColPos, addr dDbgColStart, sizeof(dDbgColStart)
    movsx edi, WORD ptr lParam
    sub edi, dDbgColGrip
    invoke DbgColSet, dDbgColDrag, edi
    invoke InvalidateRect, hWnd, NULL, FALSE
    xor eax, eax
    ret
  .elseif edi == WM_LBUTTONUP && ebx == DBGP_VARIABLES && dDbgColDrag != -1
    invoke ReleaseCapture
    xor eax, eax
    ret
  .elseif edi == WM_CAPTURECHANGED && ebx == DBGP_VARIABLES && dDbgColDrag != -1
    mov dDbgColDrag, -1
    invoke DbgColSave
    xor eax, eax
    ret
  .elseif edi == WM_SETCURSOR && ebx == DBGP_VARIABLES && WORD ptr lParam == HTCLIENT
    mov xax, wParam
    .if xax == hWnd
      invoke GetCursorPos, addr Mouse
      invoke ScreenToClient, hWnd, addr Mouse
      invoke DbgColHit, Mouse.x, Mouse.y
      .if eax != -1 || dDbgColDrag != -1
        invoke LoadCursor, 0, IDC_SIZEWE
        invoke SetCursor, xax
        mov eax, TRUE
        ret
      .endif
    .endif
  .elseif edi == WM_CTLCOLOREDIT
    invoke SetTextColor, wParam, DbgClr.Text
    invoke SetBkColor, wParam, DbgClr.Bk
    mov xax, hDbgBkBrush
    ret
  .elseif edi == WM_GETDLGCODE
    mov eax, DLGC_WANTARROWS
    .if ebx == DBGP_VARIABLES && wParam == VK_RETURN
      or eax, DLGC_WANTMESSAGE
    .endif
    ret
  .elseif edi == WM_KEYDOWN
    .if edi == WM_KEYDOWN
      .if ebx == DBGP_VARIABLES
        invoke DbgVarKey, DWORD ptr wParam
        .if eax != 0
          xor eax, eax
          ret
        .endif
      .endif
      invoke GetClientRect, hWnd, addr Client
      invoke AdeScale, DBGW_ROW
      mov sdDelta, 0
      mov ecx, Client.bottom
      sub ecx, eax
      sub ecx, eax
      sub ecx, eax
      .if wParam == VK_UP
        neg eax
        mov sdDelta, eax
      .elseif wParam == VK_DOWN
        mov sdDelta, eax
      .elseif wParam == VK_PRIOR
        neg ecx
        mov sdDelta, ecx
      .elseif wParam == VK_NEXT
        mov sdDelta, ecx
      .elseif wParam == VK_HOME
        mov sdDelta, -100000
      .elseif wParam == VK_END
        mov sdDelta, 100000
      .endif
      .if sdDelta != 0
        lea xcx, dDbgScroll
        mov eax, [xcx + 4*xbx]
        add eax, sdDelta
        invoke DbgWinScroll, ebx, eax
        xor eax, eax
        ret
      .endif
    .endif
  .elseif edi == WM_MOUSEWHEEL
    invoke AdeScale, 3*DBGW_ROW
    movsx ecx, WORD ptr wParam[2]
    imul eax, ecx
    cdq
    mov ecx, -120
    idiv ecx
    lea xcx, dDbgScroll
    add eax, [xcx + 4*xbx]
    invoke DbgWinScroll, ebx, eax
    xor eax, eax
    ret
  .elseif edi == WM_VSCROLL
    invoke GetClientRect, hWnd, addr Client
    invoke AdeScale, DBGW_ROW
    mov edi, eax
    lea xcx, dDbgScroll
    mov eax, [xcx + 4*xbx]
    movzx edx, WORD ptr wParam
    .if edx == SB_LINEUP
      sub eax, edi
    .elseif edx == SB_LINEDOWN
      add eax, edi
    .elseif edx == SB_PAGEUP
      sub eax, Client.bottom
      lea eax, [eax + 4*edi]
    .elseif edx == SB_PAGEDOWN
      add eax, Client.bottom
      shl edi, 2
      sub eax, edi
    .elseif edx == SB_THUMBTRACK
      mov Info.cbSize, sizeof(SCROLLINFO)
      mov Info.fMask, SIF_TRACKPOS
      invoke GetScrollInfo, hWnd, SB_VERT, addr Info
      mov eax, Info.nTrackPos
    .elseif edx == SB_TOP
      xor eax, eax
    .elseif edx == SB_BOTTOM
      mov eax, 100000
    .endif
    invoke DbgWinScroll, ebx, eax
    xor eax, eax
    ret
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
DbgPaneProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinIniLoad
; Purpose:    Read the settings from ADE.ini.
; Arguments:  None.
; Return:     Nothing.

DbgWinIniLoad proc uses xbx xdi
  invoke GetPrivateProfileInt, addr szDbgwSection, addr szDbgwKeySets, DBGS_SET_GENERAL, $ObjTmpl(Application).pIniFile
  and eax, DBGS_SET_MASK
  .if eax == 0
    mov eax, DBGS_SET_GENERAL
  .endif
  mov dDbgRegSets, eax
  invoke GetPrivateProfileInt, addr szDbgwSection, addr szDbgwKeyFormat, DBGV_FLOAT, $ObjTmpl(Application).pIniFile
  .if eax > DBGV_HEX
    mov eax, DBGV_FLOAT
  .endif
  mov dDbgVecFormat, eax

  ;Columns of the variables: increasing, else the default ones
  invoke GetPrivateProfileInt, addr szDbgwSection, addr szDbgwKeyCol1, 0, $ObjTmpl(Application).pIniFile
  mov ebx, eax
  invoke GetPrivateProfileInt, addr szDbgwSection, addr szDbgwKeyCol2, 0, $ObjTmpl(Application).pIniFile
  mov edi, eax
  invoke GetPrivateProfileInt, addr szDbgwSection, addr szDbgwKeyCol3, 0, $ObjTmpl(Application).pIniFile
  .if ebx > 0 && edi > ebx && eax > edi && eax < 10000
    mov dDbgColPos[0], ebx
    mov dDbgColPos[4], edi
    mov dDbgColPos[8], eax
  .endif
  ret
DbgWinIniLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinProc
; Purpose:    Window procedure of the debugger window.

DbgWinProc proc uses xbx xdi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_SIZE
    .if hDbgWin != 0
      invoke DbgEditClose, FALSE
      DCall hWnd::NeoWindow.WndProc, uMsg, wParam, lParam ;Caption
      invoke DbgWinLayout
      xor eax, eax
      ret
    .endif

  .elseif uMsg == WM_GETMINMAXINFO
    invoke AdeScale, 640
    mov xcx, lParam
    mov [xcx].MINMAXINFO.ptMinTrackSize.x, eax
    invoke AdeScale, 360
    mov xcx, lParam
    mov [xcx].MINMAXINFO.ptMinTrackSize.y, eax
    xor eax, eax
    ret

  .elseif uMsg == WM_CTLCOLORSTATIC                     ;Location
    OCall pDbgWindow::NeoWindow.GetColor, NTC_WINDOWTEXT
    invoke SetTextColor, wParam, eax
    OCall pDbgWindow::NeoWindow.GetColor, NTC_WINDOW
    mov ebx, eax
    invoke SetBkColor, wParam, ebx
    invoke SetDCBrushColor, wParam, ebx
    invoke GetStockObject, DC_BRUSH
    ret

  .elseif uMsg == WM_CTLCOLOREDIT
    invoke SetTextColor, wParam, DbgClr.Text
    invoke SetBkColor, wParam, DbgClr.Bk
    mov xax, hDbgBkBrush
    ret

  .elseif uMsg == WM_ACTIVATE
    invoke DbgWinActivate, hWnd, wParam

  .elseif uMsg == WM_SETFOCUS
    mov xax, hDbgPane[DBGP_VARIABLES*sizeof(HWND)]
    .if xax != 0
      invoke SetFocus, xax
    .endif
    xor eax, eax
    ret

  .elseif uMsg == WM_COMMAND
    .if WORD ptr wParam >= IDM_DBG_START && WORD ptr wParam < IDM_DBG_START + DBGY_COUNT ;Toolbar
      movzx eax, WORD ptr wParam
      invoke SendMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, xax, 0
      invoke DbgWinStepped, hDbgPane[DBGP_VARIABLES*sizeof(HWND)]
    .elseif WORD ptr wParam >= IDC_DBG_BUTTON && WORD ptr wParam < IDC_DBG_BUTTON + DBGB_COUNT && WORD ptr wParam[2] == BN_CLICKED
      movzx eax, WORD ptr wParam
      sub eax, IDC_DBG_BUTTON
      invoke DbgWinCommand, eax
    .elseif WORD ptr wParam == IDCANCEL                 ;Esc: back to the source
      invoke SetFocus, $ObjTmpl(Application).hWnd
    .endif
    xor eax, eax
    ret

  .elseif uMsg == WM_CLOSE
    mov dDbgWinClosed, TRUE
    invoke DbgWinHide
    xor eax, eax
    ret
  .endif
  DCall hWnd::NeoWindow.WndProc, uMsg, wParam, lParam   ;Caption, background
  ret
DbgWinProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinFont
; Purpose:    Create a font.
; Return:     xax = HFONT.

DbgWinFont proc dSize:DWORD, dWeight:DWORD, dPitch:DWORD, pName:PSTRING
  invoke AdeScale, dSize
  neg eax
  mov dSize, eax
  invoke CreateFont, dSize, 0, 0, 0, dWeight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, dPitch, pName
  ret
DbgWinFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinCreate
; Purpose:    Create the window (hidden).
; Arguments:  None.
; Return:     Nothing.

DbgWinCreate proc uses xbx xdi xsi
  local WC:WNDCLASSEX, WinRect:RECT, MainRect:RECT, cText[128]:CHR, cNum[16]:CHR
  local Place:NEO_DOCK_PLACE, cLayout[512]:CHR, hParentWnd:HWND, dStyle:DWORD

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  lea xax, DbgWinProc
  mov WC.lpfnWndProc, xax
  m2m WC.hInstance, hInstance, xax
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  lea xax, szDbgwClass
  mov WC.lpszClassName, xax
  invoke RegisterClassEx, addr WC
  mov WC.style, CS_DBLCLKS
  lea xax, DbgPaneProc
  mov WC.lpfnWndProc, xax
  lea xax, szDbgwPaneClass
  mov WC.lpszClassName, xax
  invoke RegisterClassEx, addr WC

  ;Position: ADE.ini or at the right side of the main window
  invoke GetWindowRect, $ObjTmpl(Application).hWnd, addr MainRect
  invoke AdeScale, 1120
  mov ebx, eax
  invoke AdeScale, 750
  mov edi, eax
  mov eax, MainRect.right                               ;Not larger than the main window
  sub eax, MainRect.left
  sub eax, 60
  .if SDWORD ptr ebx > SDWORD ptr eax
    mov ebx, eax
  .endif
  mov eax, MainRect.bottom
  sub eax, MainRect.top
  sub eax, 80
  .if SDWORD ptr edi > SDWORD ptr eax
    mov edi, eax
  .endif
  mov WinRect.right, ebx                                ;Width, height
  mov WinRect.bottom, edi
  mov eax, MainRect.right
  sub eax, ebx
  sub eax, 30
  mov WinRect.left, eax
  mov eax, MainRect.bottom
  sub eax, edi
  sub eax, 50
  mov WinRect.top, eax
  invoke GetPrivateProfileString, addr szDbgwSection, addr szDbgwKeyPos, $OfsCStr(" "), addr cText, \
                                  lengthof cText, $ObjTmpl(Application).pIniFile
  .if eax != 0
    ;Four numbers
    lea xdi, cText
    xor ebx, ebx
    .while ebx < 4
      lea xcx, cNum
      xor edx, edx
      .while CHR ptr [xdi] != 0 && CHR ptr [xdi] != "," && edx < 14
        mov ax, CHR ptr [xdi]
        mov CHR ptr [xcx + sizeof(CHR)*xdx], ax
        add xdi, sizeof(CHR)
        inc edx
      .endw
      mov CHR ptr [xcx + sizeof(CHR)*xdx], 0
      .break .if edx == 0
      invoke StrToInt, addr cNum
      lea xcx, MainRect
      mov DWORD ptr [xcx + 4*xbx], eax
      .if CHR ptr [xdi] == ","
        add xdi, sizeof(CHR)
      .endif
      inc ebx
    .endw
    .if ebx == 4 && SDWORD ptr MainRect.right > 100 && SDWORD ptr MainRect.bottom > 100
      invoke CopyRect, addr WinRect, addr MainRect
      mov eax, MainRect.left
      add MainRect.right, eax
      mov eax, MainRect.top
      add MainRect.bottom, eax
      invoke MonitorFromRect, addr MainRect, MONITOR_DEFAULTTONULL
      .if xax == 0                                      ;That monitor is missing now
        mov WinRect.left, 50
        mov WinRect.top, 50
      .endif
    .endif
  .endif

  mov pDbgWindow, $New(NeoWindow)
  OCall xax::NeoWindow.Init, NULL, 0
  invoke CreateWindowEx, WS_EX_TOOLWINDOW, addr szDbgwClass, $OfsCStr("Debugger"), \
                         WS_POPUP or WS_CAPTION or WS_SYSMENU or WS_THICKFRAME or WS_CLIPCHILDREN, \
                         WinRect.left, WinRect.top, WinRect.right, WinRect.bottom, \
                         $ObjTmpl(Application).hWnd, 0, hInstance, pDbgWindow
  .if xax == 0
    ret
  .endif
  mov xbx, xax
  mov hDbgWinFont, $invoke(DbgWinFont, DBGW_FONT, FW_NORMAL, FIXED_PITCH or FF_MODERN, $OfsCStr("Consolas"))
  mov hDbgWinBold, $invoke(DbgWinFont, DBGW_FONT, FW_BOLD, FIXED_PITCH or FF_MODERN, $OfsCStr("Consolas"))
  mov hDbgSmallFont, $invoke(DbgWinFont, 10, FW_NORMAL, FIXED_PITCH or FF_MODERN, $OfsCStr("Consolas"))
  mov hDbgTextFont, $invoke(DbgWinFont, 12, FW_NORMAL, FF_SWISS, $OfsCStr("Segoe UI"))
  mov hDbgTextBold, $invoke(DbgWinFont, 12, FW_SEMIBOLD, FF_SWISS, $OfsCStr("Segoe UI"))

  mov hDbgWin, xbx
  mov hDbgPane[DBGP_FRAME*sizeof(HWND)], xbx
  invoke CreateWindowEx, WS_EX_CONTROLPARENT, offset szNeoDockClass, NULL, WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN, \
                         0, 0, 100, 100, xbx, IDC_DBG_DOCK, hInstance, NULL
  mov hDbgDock, xax
  invoke CreateWindowEx, 0, $OfsCStr("STATIC"), NULL, \
                         WS_CHILD or WS_VISIBLE or SS_LEFT or SS_NOPREFIX or SS_CENTERIMAGE or SS_ENDELLIPSIS, \
                         0, 0, 100, 20, xbx, IDC_DBG_WHERE, hInstance, NULL
  mov hDbgWhere, xax
  invoke SendMessage, hDbgWhere, WM_SETFONT, hDbgWinFont, FALSE

  ;Panes. First arrangement: registers | variables, below them call stack | memory
  xor edi, edi
  .while edi < DBGP_FRAME
    lea esi, [edi + IDC_DBG_PANE]
    invoke CreateWindowEx, WS_EX_CONTROLPARENT, addr szDbgwPaneClass, NULL, \
                           WS_CHILD or WS_TABSTOP or WS_CLIPCHILDREN or WS_CLIPSIBLINGS, \
                           0, 0, 10, 10, hDbgDock, xsi, hInstance, NULL
    lea xcx, hDbgPane
    mov [xcx + sizeof(HWND)*xdi], xax
    invoke SetWindowLongPtr, xax, GWLP_USERDATA, xdi
    invoke MemZero, addr Place, sizeof(NEO_DOCK_PLACE)
    lea xcx, pDbgwTabs
    mov xax, [xcx + sizeof(POINTER)*xdi]
    mov Place.pText, xax
    mov Place.dState, NDTI_NOCLOSE
    .if edi == DBGP_REGISTERS
      mov Place.dWhere, NDKW_TAB
    .elseif edi == DBGP_VARIABLES
      m2m Place.hTarget, hDbgPane[DBGP_REGISTERS*sizeof(HWND)], xax
      mov Place.dWhere, NDKW_RIGHT
      mov Place.dShare, 55
    .else
      m2m Place.hTarget, hDbgPane[DBGP_REGISTERS*sizeof(HWND)], xax
      .if edi == DBGP_MEMORY
        m2m Place.hTarget, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], xax
      .endif
      mov Place.dWhere, NDKW_BOTTOM
      mov Place.dShare, 30
    .endif
    lea xcx, hDbgPane
    mov xsi, [xcx + sizeof(HWND)*xdi]
    invoke SendMessage, hDbgDock, NDKM_ADD, xsi, addr Place
    inc edi
  .endw

  ;Controls
  xor edi, edi
  .while edi < DBGB_COUNT
    mov eax, BS_CHECKBOX or BS_PUSHLIKE or WS_CHILD or WS_TABSTOP
    m2m hParentWnd, hDbgPane[DBGP_REGISTERS*sizeof(HWND)], xcx
    .if edi == DBGB_CHANGED
      m2m hParentWnd, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], xcx
    .endif
    mov dStyle, eax
    lea esi, [edi + IDC_DBG_BUTTON]
    invoke CreateWindowEx, 0, offset szNeoButtonClass, NULL, dStyle, 0, 0, 10, 10, hParentWnd, xsi, hInstance, NULL
    lea xcx, hDbgButton
    mov [xcx + sizeof(HWND)*xdi], xax
    mov xsi, xax
    invoke SendMessage, xsi, WM_SETFONT, hDbgTextFont, FALSE
    inc edi
  .endw
  invoke CreateWindowEx, 0, offset szNeoEditClass, NULL, WS_CHILD or WS_VISIBLE or WS_TABSTOP or ES_AUTOHSCROLL, \
                         0, 0, 10, 10, hDbgPane[DBGP_VARIABLES*sizeof(HWND)], IDC_DBG_FILTER, hInstance, NULL
  mov hDbgFilter, xax
  invoke SendMessage, hDbgFilter, WM_SETFONT, hDbgWinFont, FALSE
  invoke SendMessage, hDbgFilter, EM_LIMITTEXT, 50, 0

  invoke DbgVisBuild
  invoke DbgWinTheme
  invoke DbgWinChecks
  invoke GetPrivateProfileString, addr szDbgwSection, addr szDbgwKeyLayout, $OfsCStr(" "), addr cLayout, \
                                  lengthof cLayout, $ObjTmpl(Application).pIniFile
  .if eax != 0
    invoke SendMessage, hDbgDock, NDKM_LOAD, 0, addr cLayout
  .endif
  ret
DbgWinCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinShow
; Purpose:    Show the window without activating it, unless the user has closed it.
; Arguments:  None.
; Return:     Nothing.

DbgWinShow proc
  .if dDbgWinClosed == FALSE && dDbgWinShown == FALSE
    .if hDbgWin == 0
      invoke DbgWinCreate
    .endif
    .if hDbgWin != 0
      invoke DbgCapButtons                              ;The language may have changed
      invoke DbgWinTexts
      invoke ShowWindow, hDbgWin, SW_SHOWNOACTIVATE
      invoke DbgWinFloats, SW_SHOWNOACTIVATE
      mov dDbgWinShown, TRUE
    .endif
  .endif
  ret
DbgWinShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinHide
; Purpose:    Hide the window and save its position.
; Arguments:  None.
; Return:     Nothing.

DbgWinHide proc
  local WinRect:RECT, cText[128]:CHR, cLayout[512]:CHR

  .if dDbgWinShown != FALSE
    mov dDbgWinShown, FALSE
    invoke DbgEditClose, FALSE
    invoke GetWindowRect, hDbgWin, addr WinRect
    mov cLayout[0], 0
    invoke SendMessage, hDbgDock, NDKM_SAVE, lengthof cLayout, addr cLayout
    invoke DbgWinFloats, SW_HIDE
    invoke ShowWindow, hDbgWin, SW_HIDE
    mov eax, WinRect.left
    sub WinRect.right, eax
    mov eax, WinRect.top
    sub WinRect.bottom, eax
    .if $ObjTmpl(Application).pIniFile != NULL
      invoke wsprintf, addr cText, $OfsCStr("%d,%d,%d,%d"), WinRect.left, WinRect.top, WinRect.right, WinRect.bottom
      invoke WritePrivateProfileString, addr szDbgwSection, addr szDbgwKeyPos, addr cText, $ObjTmpl(Application).pIniFile
      .if cLayout[0] != 0
        invoke WritePrivateProfileString, addr szDbgwSection, addr szDbgwKeyLayout, addr cLayout, $ObjTmpl(Application).pIniFile
      .endif
    .endif
  .endif
  ret
DbgWinHide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinToggle
; Purpose:    Debug > Debugger window.
; Arguments:  None.
; Return:     Nothing.

DbgWinToggle proc
  .if dDbgWinShown != FALSE
    mov dDbgWinClosed, TRUE
    invoke DbgWinHide
  .else
    mov dDbgWinClosed, FALSE
    invoke DbgWinShow
  .endif
  ret
DbgWinToggle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinRows
; Purpose:    Show the new content of a list. The values are compared with those of the previous
;             stop (pDbgBase), so a refresh at the same stop keeps the marks.
; Arguments:  Arg1: -> DBG_ROWS (kept until the next call).
; Return:     Nothing.

DbgWinRows proc uses xbx xdi xsi pNew:POINTER
  local pBase:POINTER, dList:DWORD, dOldPos:DWORD, dPos:DWORD, pRow:POINTER

  .if hDbgWin == 0
    invoke DbgWinCreate
    .if hDbgWin == 0
      MemFree pNew
      ret
    .endif
  .endif
  mov xsi, pNew
  mov eax, [xsi].DBG_ROWS.dList
  mov dList, eax
  .if hDbgEdit != 0
    mov ecx, dDbgEditList
    .if eax == ecx
      invoke DbgEditClose, FALSE
    .endif
  .endif

  mov ebx, dList
  lea xcx, pDbgRows
  mov xdi, [xcx + sizeof(POINTER)*xbx]
  mov [xcx + sizeof(POINTER)*xbx], xsi
  .if [xsi].DBG_ROWS.dNewStop != FALSE
    lea xcx, pDbgBase
    mov xax, [xcx + sizeof(POINTER)*xbx]
    mov [xcx + sizeof(POINTER)*xbx], xdi                ;The last content is the previous stop now
    .if xax != NULL
      MemFree xax
    .endif
  .elseif xdi != NULL
    MemFree xdi
  .endif

  ;Variables of different functions are not comparable
  lea xcx, pDbgBase
  mov xax, [xcx + sizeof(POINTER)*xbx]
  .if xax != NULL && dList == DBGL_LOCALS
    .if [xsi].DBG_ROWS.dFrame != 0 || [xax].DBG_ROWS.dFrame != 0
      xor eax, eax
    .endif
  .elseif dList == DBGL_STACK
    xor eax, eax
  .endif
  mov pBase, xax

  ;Both lists have the same order
  mov dOldPos, 0
  .if pBase != NULL
    lea xbx, [xsi].DBG_ROWS.Rows
    xor edi, edi
    .while edi < [xsi].DBG_ROWS.dCount
      m2m dPos, dOldPos, eax
      .while TRUE
        mov xcx, pBase
        mov eax, dPos
        .break .if eax >= [xcx].DBG_ROWS.dCount
        imul eax, eax, sizeof(DBG_ROW)
        lea xax, [xcx + xax].DBG_ROWS.Rows
        mov ecx, [xax].DBG_ROW.dLevel
        .if ecx == [xbx].DBG_ROW.dLevel
          mov pRow, xax
          mov xcx, xax
          invoke lstrcmpA, addr [xcx].DBG_ROW.cName, addr [xbx].DBG_ROW.cName
          .if eax == 0
            mov xcx, pRow
            invoke lstrcmpA, addr [xcx].DBG_ROW.cValue, addr [xbx].DBG_ROW.cValue
            .if eax != 0
              BitSet [xbx].DBG_ROW.dFlags, DBGR_CHANGED
              mov xax, pRow
              lea xax, [xax].DBG_ROW.cValue
              invoke lstrcpyA, addr [xbx].DBG_ROW.cBefore, xax
            .endif
            mov eax, dPos
            inc eax
            mov dOldPos, eax
            .break
          .endif
        .endif
        inc dPos
      .endw
      add xbx, sizeof(DBG_ROW)
      inc edi
    .endw
  .endif

  mov eax, dList
  .if eax == DBGL_REGISTERS
    mov ecx, dDbgRegAvail
    .if ecx != dDbgBtnAvail
      invoke DbgPaneLayout, DBGP_REGISTERS
    .endif
    mov ecx, DBGP_REGISTERS
  .elseif eax == DBGL_STACK
    mov ecx, DBGP_STACK
    invoke DbgWinCaption                                ;Location
    mov ecx, DBGP_STACK
  .elseif eax == DBGL_MEMORY
    .if [xsi].DBG_ROWS.dCount == 0                      ;Invalid address or expression
      mov cDbgMemName[0], 0
    .endif
    mov ecx, DBGP_MEMORY
  .else
    invoke DbgVisBuild
    mov ecx, DBGP_VARIABLES
  .endif
  lea xdx, hDbgPane
  invoke InvalidateRect, [xdx + sizeof(HWND)*xcx], NULL, FALSE
  ret
DbgWinRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinClear
; Purpose:    Empty the panes (end of the session).
; Arguments:  None.
; Return:     Nothing.

DbgWinClear proc uses xbx
  .if hDbgWin != 0
    invoke DbgEditClose, FALSE
    xor ebx, ebx
    .while ebx < 2*DBGL_COUNT                           ;pDbgRows, pDbgBase
      lea xcx, pDbgRows
      .if ebx >= DBGL_COUNT
        lea xcx, pDbgBase[-DBGL_COUNT*sizeof(POINTER)]
      .endif
      mov xax, [xcx + sizeof(POINTER)*xbx]
      .if xax != NULL
        m2z POINTER ptr [xcx + sizeof(POINTER)*xbx]
        MemFree xax
      .endif
      inc ebx
    .endw
    mov cDbgMemName[0], 0
    mov cDbgWhere[0], 0
    invoke DbgWinCaption
    mov dDbgSelList, -1
    invoke DbgVisBuild
    invoke DbgWinRedraw
  .endif
  ret
DbgWinClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgWinDone
; Purpose:    ADE ends: save the position and release the resources.
; Arguments:  None.
; Return:     Nothing.

DbgWinDone proc
  .if hDbgWin != 0
    invoke DbgWinClear
    invoke IsWindow, hDbgWin                            ;Destroyed together with the main window
    .if eax != FALSE
      invoke DbgWinHide
      invoke DestroyWindow, hDbgWin
    .endif
    mov hDbgWin, 0
    mov hDbgCapBar, 0
    Destroy pDbgWindow
    mov pDbgWindow, NULL
    invoke DeleteObject, hDbgWinFont
    invoke DeleteObject, hDbgWinBold
    invoke DeleteObject, hDbgSmallFont
    invoke DeleteObject, hDbgTextFont
    invoke DeleteObject, hDbgTextBold
    invoke DeleteObject, hDbgBkBrush
  .endif
  ret
DbgWinDone endp
