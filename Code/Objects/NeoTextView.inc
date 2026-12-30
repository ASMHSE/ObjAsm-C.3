; ==================================================================================================
; Title:      NeoTextView.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoTextView objects: formatted text with links, written as a markup
;             string.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


; Markup specification. It is the one of TextView, lines marked with + are new.
; Identifiers are not case sensitive. Several of them can be separated by commas in one bracket.
;
; Styles: [BOLD, COLOR #FF0000]text[~]. [~] returns to the style before.
;     Verbose             Short   Description
;     ALIGN.LEFT           AL     Left alignment.
;     ALIGN.CENTER         AC     Center alignment.
;     ALIGN.RIGHT          AR     Right alignment.
;     APP 0                       Active area, the parent gets this number after a click.
;     BGCOLOR color        G      Color behind the text.
;     BOLD                 B      Bold.
;     BOX color            X      Color behind the whole line.
;     CANVAS color         N      Color of the control.
;     COLOR color          C      Color of the text.
;     FONT 'Name'          F      Font face.
;     HANGING 0            HI     Indent of the lines after an automatic line break.
;     HEIGHT 0             H      Font size in points. With + or - it is relative.
;     INDENT 0             FI     Indent of the first line.
;     ITALIC               I      Italic.
;     LINK 'address'            + Link with an address, in the link color of the theme.
;     STRIKEOUT            O      Strike out.
;     SUB                  V      Subscript.
;     SUP                  ^      Superscript.
;     TIP 0                       Tooltip, the parent is asked for the text.
;     TIP 'text'                + Tooltip.
;     TXT 0                       The parent is asked for the text to show.
;     UNDERLINE            U      Underlined.
;
; Commands: {TAB}
;     #0                          Character, hex value. {#5B} = [
;     BREAK                B      Line break.
;     COVER 0              C      The parent paints here after the text.
;     DRAW 0               D      The parent paints here before the text.
;     IMAGE 0                   + Image of the image list set with NTVM_SETIMAGES.
;     LINE                 L      Horizontal line.
;     PARA                 P      Paragraph: line break and half a line of space.
;     TAB                  T      Go to the next tab stop.
;     TABL 0, TABC 0, TABR 0      Set a tab stop. The text begins there, is centered or ends there.
;                          TL TC TR
;     TABCLR                      Remove all tab stops.
;     PADDING 0            PA     Space around the text. Single sides: PADDING.LEFT, .TOP, .RIGHT,
;                                 .BOTTOM or PL, PT, PR, PB.
;     SIZE.X 0, SIZE.Y 0   SX SY  Size of the content.
;     AUTOLINEBREAK        ALB    Break long lines between words.
;     ZOOMABLE             Z      The user can zoom.
;
; Colors: #RRGGBB    Fixed color. In dark mode it is made lighter or darker if it would be hard to read.
;         @0         System color COLOR_xxx.
;         $NAME    + Color of the theme: TEXT, GRAY, ACCENT, FACE, WINDOW, BORDER, SELECTION, INFO, SUCCESS,
;                    WARNING, ERROR. The last 4 are strong for text and a light tone behind text.
;
; Text:   [[ and {{ show a single bracket (+). A line break in the string is a line break (+), a tab
;         character has the width of 8 blanks. Markup with an error is shown as text (+).
;
; All sizes in pixels are for 96 DPI and zoom 100 %, the control scales them.


if IMPLEMENT
  CStr szNeoTextViewClass, "OAC_NeoTextView"
else
  externdef szNeoTextViewClass:CHR                      ;Defined in the object library
endif

DEF_NEOTEXTVIEW       textequ <DEF_NEOCONTROL>

;Styles
NTVS_NOFRAME          equ   0001h                       ;No frame, background of the window
NTVS_PLAIN            equ   0002h                       ;The text has no markup
NTVS_NOSELECT         equ   0004h                       ;The user can't select text
NTVS_OWNCOLORS        equ   0008h                       ;Fixed colors are never adjusted in dark mode
NTVS_WRAP             equ   0010h                       ;Like {AUTOLINEBREAK}
NTVS_ZOOMABLE         equ   0020h                       ;Like {ZOOMABLE}

;Notifications (WM_NOTIFY)
NTVN_CLICK            equ   1                           ;NTV_NOTIFY: active area or link was opened
NTVN_HOT              equ   2                           ;NTV_NOTIFY: the mouse is over another one, dID = -1 = none
NTVN_TIP              equ   3                           ;NTV_NOTIFY: set pText for the tooltip
NTVN_TEXT             equ   4                           ;NTV_NOTIFY: set pText for TXT
NTVN_ZOOM             equ   5                           ;NTV_NOTIFY: dID = zoom in percent
NTVN_DRAW             equ   6                           ;NTV_DRAW: DRAW or COVER

;Messages
NTVM_FIND             equ   WM_USER + 230               ;wParam = NTVF_xxx, lParam -> text. Returns TRUE if found
NTVM_GETPLAIN         equ   WM_USER + 231               ;wParam = characters, lParam -> WIDE buffer. Returns the length
NTVM_SETIMAGES        equ   WM_USER + 232               ;lParam = HIMAGELIST. Returns the previous one
NTVM_GETIDEAL         equ   WM_USER + 233               ;wParam = width or 0, lParam -> SIZE_ or NULL. Returns the height
NTVM_UPDATE           equ   WM_USER + 234               ;Ask for the texts of TXT again
NTVM_GETZOOM          equ   WM_USER + 224               ;EM_GETZOOM: wParam, lParam -> DWORD
NTVM_SETZOOM          equ   WM_USER + 225               ;EM_SETZOOM: wParam/lParam, 0 = 100 %

;Flags of NTVM_FIND and FindText
NTVF_MATCHCASE        equ   BIT00
NTVF_BACK             equ   BIT01
NTVF_WRAP             equ   BIT02                       ;Continue at the other end
NTVF_RESTART          equ   BIT03                       ;From the start of the selection, for search while typing

;Colors of the markup
NTVC_RGB              equ   000000000h                  ;COLORREF
NTVC_THEME            equ   001000000h                  ;NTC_xxx
NTVC_KIND             equ   002000000h                  ;NMK_xxx
NTVC_SYSTEM           equ   003000000h                  ;COLOR_xxx
NTVC_NONE             equ   0FF000000h

NTV_NOTIFY struct
  Header      NMHDR     {}
  dID         DWORD     ?                               ;Number of the markup
  dKey        DWORD     ?                               ;NTVN_CLICK: VK_xxx or 0 = mouse
  dIndex      DWORD     ?                               ;Number of the link in the text, from 0
  pLink       PSTRINGW  ?                               ;Address of LINK or NULL
  pText       PSTRING   ?                               ;Answer of the parent, TXT: the text of the markup
  Area        RECT      {}                              ;Client coordinates
NTV_NOTIFY ends
PNTV_NOTIFY typedef ptr NTV_NOTIFY

NTV_DRAW struct
  Header      NMHDR     {}
  dID         DWORD     ?
  hDC         HDC       ?
  Position    POINT     {}                              ;Client coordinates
  dLineHeight DWORD     ?
  Extent      POINT     {}                              ;Size of the content
  Padding     RECT      {}
  dZoom       DWORD     ?                               ;Percent
  dDpi        DWORD     ?
  dTextColor  COLORREF  ?
  dBackColor  COLORREF  ?
  dCover      DWORD     ?                               ;TRUE = COVER
NTV_DRAW ends
PNTV_DRAW typedef ptr NTV_DRAW

NTV_WIDTH_FIRST       equ   20h
NTV_WIDTHS            equ   160h                        ;Latin letters up to 17Fh
NTV_WIDTH_LIMIT       equ   8192                        ;Characters before sdWidths is made, it takes 10 ms

NTV_FONT struct                                         ;Fonts are shared by all styles
  pFace       PSTRINGW  ?
  dSize       DWORD     ?                               ;1/20 point
  dFlags      DWORD     ?                               ;NTVT_BOLD to NTVT_STRIKEOUT
  hFont       HFONT     ?                               ;0 = not made for the present zoom and DPI
  sdAscent    SDWORD    ?
  sdDescent   SDWORD    ?
  sdLeading   SDWORD    ?
  sdSpace     SDWORD    ?                               ;Width of a blank
  dSimple     DWORD     ?                               ;TRUE = a text is as wide as the sum of its characters
  dMeasured   DWORD     ?                               ;Characters measured by Windows, -1 = sdWidths was made
  sdWidths    SWORD     NTV_WIDTHS dup(?)               ;Of the characters from NTV_WIDTH_FIRST on, -1 = unknown
NTV_FONT ends

NTV_STYLE struct
  dFlags      DWORD     ?                               ;NTVT_xxx
  dAlign      DWORD     ?                               ;NTVA_xxx
  dSize       DWORD     ?                               ;1/20 point
  pFace       PSTRINGW  ?
  dText       DWORD     ?                               ;NTVC_xxx
  dBack       DWORD     ?
  dBox        DWORD     ?
  sdIndent    SDWORD    ?                               ;96 DPI
  sdHanging   SDWORD    ?
  dLink       DWORD     ?                               ;Link index + 1 or 0
  dTipID      DWORD     ?
  pTip        PSTRINGW  ?
  dTextID     DWORD     ?
  pFont       POINTER   ?                               ;-> NTV_FONT
NTV_STYLE ends
PNTV_STYLE typedef ptr NTV_STYLE

NTV_LINK struct                                         ;APP or LINK
  dStart      DWORD     ?                               ;Characters of the plain text
  dEnd        DWORD     ?
  dID         DWORD     ?                               ;Number of APP
  pUrl        PSTRINGW  ?                               ;Address of LINK or NULL
NTV_LINK ends

NTV_ITEM struct                                         ;Result of the parser
  dKind       DWORD     ?                               ;NTVK_xxx
  dStart      DWORD     ?
  dLength     DWORD     ?
  sdValue     SDWORD    ?
  pStyle      PNTV_STYLE ?
NTV_ITEM ends

NTV_BOX struct                                          ;Part of a line, in document coordinates
  dKind       DWORD     ?
  dStart      DWORD     ?
  dLength     DWORD     ?
  sdValue     SDWORD    ?
  pStyle      PNTV_STYLE ?
  sdLeft      SDWORD    ?
  sdRight     SDWORD    ?
  dHidden     DWORD     ?                               ;Blanks at the end that are not painted: automatic line break
  sdHidden    SDWORD    ?                               ;Their width
NTV_BOX ends
PNTV_BOX typedef ptr NTV_BOX

NTV_LINE struct
  dStart      DWORD     ?
  dEnd        DWORD     ?                               ;With the line break
  dFirstBox   DWORD     ?
  dBoxes      DWORD     ?
  sdTop       SDWORD    ?
  sdHeight    SDWORD    ?
  sdAscent    SDWORD    ?                               ;Position of the base line
  sdRight     SDWORD    ?                               ;End of the text, without trailing blanks
  dAlign      DWORD     ?
  dBoxColor   DWORD     ?
NTV_LINE ends

NTV_PAINTER struct                                      ;DRAW or COVER
  dKind       DWORD     ?
  dLine       DWORD     ?
  dBox        DWORD     ?
NTV_PAINTER ends

NTV_STOP struct
  sdPos       SDWORD    ?                               ;96 DPI
  dKind       DWORD     ?                               ;NTVK_TABL, NTVK_TABC or NTVK_TABR
NTV_STOP ends

NTV_ENTRY struct                                        ;Identifier and value in the markup
  dTag        DWORD     ?
  dType       DWORD     ?                               ;NTVV_xxx
  dValue      DWORD     ?
  sdSign      SDWORD    ?                               ;-1, 0, 1
  pText       PSTRINGW  ?
  dLength     DWORD     ?
NTV_ENTRY ends

NTV_FLOW struct                                         ;State while the lines are made
  hDC         HDC       ?
  dWrap       DWORD     ?                               ;TRUE = break long lines
  sdWidth     SDWORD    ?                               ;Space between the paddings
  sdX         SDWORD    ?
  sdY         SDWORD    ?
  sdMax       SDWORD    ?                               ;Longest line
  dFirstBox   DWORD     ?                               ;First box of the line
  dLineStart  DWORD     ?
  dNewLine    DWORD     ?                               ;TRUE = the indent is not set
  dWrapped    DWORD     ?                               ;TRUE = use the hanging indent
  dAfterLine  DWORD     ?                               ;TRUE = behind {LINE}
  dBreakItem  DWORD     ?                               ;Last place for a line break
  dBreakPos   DWORD     ?                               ;0 = none
  dBreakBoxes DWORD     ?
  dResumePos  DWORD     ?                               ;-1 = begin of the item
  dTabBox     DWORD     ?                               ;Center or right tab stop in work, -1 = none
  dTabKind    DWORD     ?
  sdTabPos    SDWORD    ?
NTV_FLOW ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoTextView
; Purpose:    Implement a view for formatted text.
; Notes:      - The text is parsed once. It is arranged again if the width, the zoom, the DPI or the font
;               change, and only the visible lines are painted. So the length of the text doesn't matter.
;             - The user selects with the mouse or Shift and the cursor keys and copies with Ctrl+C or the
;               menu of the right button. Tab visits the links, Enter opens them.
;             - The base unit of the vertical scrollbar is a pixel.
;             - The window text is the markup. NTVM_GETPLAIN returns the text without it.
;             - The parent opens the links, the control does not do it.
;             - Dialog resource: CONTROL "[B]Text[~]", ID, "OAC_NeoTextView", WS_TABSTOP, x, y, w, h

Object NeoTextView, NeoTextViewID, NeoScrollView
  RedefineMethod    Done
  RedefineMethod    DoAccess,         DWORD, SDWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    GetExtent
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    GetRowCount
  RedefineMethod    GetRowHeight
  RedefineMethod    Layout
  RedefineMethod    Paint,            PRECT
  RedefineMethod    PaintRows
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    SetTopRow,        SDWORD
  VirtualMethod     CopySel
  VirtualMethod     FindText,         PSTRING, DWORD
  VirtualMethod     GetHeightFor,     SDWORD, PPOINT
  VirtualMethod     GetSel,           PDWORD, PDWORD
  VirtualMethod     OpenLink,         DWORD, DWORD
  VirtualMethod     SetFocusLink,     DWORD
  VirtualMethod     SetMarkup,        PSTRING
  VirtualMethod     SetSel,           DWORD, DWORD
  VirtualMethod     SetZoom,          DWORD
  VirtualMethod     ShowMenu,         SDWORD, SDWORD, DWORD
  VirtualMethod     ShowPos,          DWORD
  RedefineMethod    OnChar,           WPARAM, LPARAM
  RedefineMethod    OnContextMenu,    WPARAM, LPARAM
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnGestureNotify,  WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,     WPARAM, LPARAM
  RedefineMethod    OnMouseLeave,     WPARAM, LPARAM
  RedefineMethod    OnMouseMove,      WPARAM, LPARAM
  RedefineMethod    OnMouseWheel,     WPARAM, LPARAM
  RedefineMethod    OnNeoAccess,      WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM
  RedefineMethod    OnSetText,        WPARAM, LPARAM
  RedefineMethod    OnThemeChanged,   WPARAM, LPARAM
  RedefineMethod    OnVScroll,        WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnCopy,         WM_COPY
  VirtualEvent      OnFind,         NTVM_FIND
  VirtualEvent      OnGesture,      WM_GESTURE
  VirtualEvent      OnGetIdeal,     NTVM_GETIDEAL
  VirtualEvent      OnGetPlain,     NTVM_GETPLAIN
  VirtualEvent      OnGetSel,       EM_GETSEL
  VirtualEvent      OnGetText,      WM_GETTEXT
  VirtualEvent      OnGetTextLen,   WM_GETTEXTLENGTH
  VirtualEvent      OnGetZoom,      NTVM_GETZOOM
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnSetImages,    NTVM_SETIMAGES
  VirtualEvent      OnSetSel,       EM_SETSEL
  VirtualEvent      OnSetZoom,      NTVM_SETZOOM
  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnUpdateText,   NTVM_UPDATE

  Private
  ;Parser
  StaticMethod      AddChars,       PSTRINGW, DWORD
  StaticMethod      AddItem,        DWORD, SDWORD, DWORD
  StaticMethod      AddPlain,       PSTRINGW, DWORD
  StaticMethod      AddStop,        SDWORD, DWORD
  StaticMethod      ApplyCommand,   POINTER
  StaticMethod      ApplyStyle,     POINTER
  StaticMethod      EntryColor,     POINTER
  StaticMethod      GetDefaults
  StaticMethod      NewText,        PSTRINGW, DWORD
  StaticMethod      Parse
  StaticMethod      ParseEntry,     PSTRINGW, POINTER, POINTER
  StaticMethod      ParseGroup,     PSTRINGW, DWORD, DWORD
  StaticMethod      PopStyle
  StaticMethod      PushStyle
  StaticMethod      Reset
  StaticMethod      UseStyle
  ;Lines
  StaticMethod      AddBox,         POINTER, DWORD, DWORD, SDWORD
  StaticMethod      Arrange,        SDWORD, SDWORD
  StaticMethod      BeginBox,       PNTV_STYLE
  StaticMethod      CloseTab
  StaticMethod      EndLine,        DWORD, PNTV_STYLE, DWORD
  StaticMethod      EnsureLines
  StaticMethod      FindBreak,      DWORD, DWORD
  StaticMethod      FlowImage,      POINTER, DWORD
  StaticMethod      FlowTab,        POINTER, DWORD
  StaticMethod      FlowText,       POINTER, DWORD
  StaticMethod      FlushFonts
  StaticMethod      PlaceLines,     SDWORD
  StaticMethod      Rollback
  StaticMethod      SelectStyle,    HDC, PNTV_STYLE
  StaticMethod      Zoomed,         SDWORD
  ;Places
  StaticMethod      BoxPos,         HDC, PNTV_BOX, DWORD
  StaticMethod      GetBoxRect,     DWORD, PNTV_BOX, PRECT
  StaticMethod      GetLinkRect,    DWORD, PRECT
  StaticMethod      GetRefDC
  StaticMethod      MeasureText,   HDC, POINTER, PSTRINGW, DWORD, SDWORD, PDWORD
  StaticMethod      MeasureFont,    HDC, POINTER
  StaticMethod      CharAt,        SDWORD, SDWORD, POINTER
  StaticMethod      LineAt,         SDWORD
  StaticMethod      LineOf,         DWORD
  StaticMethod      MoveSel,        DWORD
  StaticMethod      NextLink,       DWORD, DWORD
  StaticMethod      LineDown,       DWORD, SDWORD
  StaticMethod      GetUnit,        DWORD, DWORD, PDWORD, PDWORD
  StaticMethod      StepPos,        DWORD, DWORD, DWORD
  ;Painting
  StaticMethod      BackIndex
  StaticMethod      FitColor,       COLORREF, COLORREF
  StaticMethod      PaintBacks,     DWORD, DWORD
  StaticMethod      PaintTexts,     DWORD, DWORD
  StaticMethod      GetStyleColors, PNTV_STYLE, DWORD, PDWORD
  StaticMethod      Painters,       DWORD
  StaticMethod      ResolveColor,   DWORD, DWORD, DWORD
  StaticMethod      HideTip
  StaticMethod      UpdateTip,      SDWORD, SDWORD
  PrivateEnd

  Embed             Items,          DataCollection      ;NTV_ITEM
  Embed             Styles,         DataCollection      ;NTV_STYLE
  Embed             StyleStack,     DataCollection      ;NTV_STYLE
  Embed             Fonts,          DataCollection      ;NTV_FONT
  Embed             Texts,          DataCollection      ;Zero terminated WIDE strings
  Embed             Links,          DataCollection      ;NTV_LINK
  Embed             Lines,          DataCollection      ;NTV_LINE
  Embed             Boxes,          DataCollection      ;NTV_BOX
  Embed             PaintList,      DataCollection      ;NTV_PAINTER
  Embed             TabStops,       DataCollection      ;NTV_STOP, sorted
  DefineVariable    pMarkup,        PSTRINGW,   NULL    ;-> Window text
  DefineVariable    dMarkupLen,     DWORD,      0
  DefineVariable    pPlain,         PSTRINGW,   NULL    ;-> Text without markup, zero terminated
  DefineVariable    dChars,         DWORD,      0       ;Number of characters of it
  DefineVariable    dPlainSize,     DWORD,      0       ;Allocated characters
  DefineVariable    Cur,            NTV_STYLE,  {}      ;Style while parsing
  DefineVariable    pCurStyle,      PNTV_STYLE, NULL    ;-> The same in Styles
  DefineVariable    cDefFace,       CHRW,       LF_FACESIZE dup(0)
  DefineVariable    dDefSize,       DWORD,      180     ;1/20 point
  DefineVariable    dCanvas,        DWORD,      NTVC_NONE ;Color of CANVAS
  DefineVariable    Padding,        RECT,       {}      ;96 DPI
  DefineVariable    Fixed,          POINT,      {}      ;SIZE.X and SIZE.Y, 0 = not set
  DefineVariable    dOptions,       DWORD,      0       ;NTVS_WRAP and NTVS_ZOOMABLE of the text
  DefineVariable    dZoom,          DWORD,      100     ;Percent
  DefineVariable    Flow,           NTV_FLOW,   {}
  DefineVariable    Content,        POINT,      {}      ;Size of the arranged text with the paddings
  DefineVariable    sdArranged,     SDWORD,     -1      ;Width the lines were made for, -1 = none
  DefineVariable    sdLineStep,     SDWORD,     16      ;Height of a line of the default font
  DefineVariable    dAnchorPos,     DWORD,      0       ;First visible character, kept after a new arrangement
  DefineVariable    sdAnchorOff,    SDWORD,     0
  DefineVariable    dAnchorTop,     DWORD,      0       ;dTopRow that belongs to it
  DefineVariable    dSelAnchor,     DWORD,      0       ;Selection: fixed end
  DefineVariable    dSelCaret,      DWORD,      0       ;Selection: moving end
  DefineVariable    dSelUnit,       DWORD,      0       ;0 = characters, 1 = words, 2 = lines
  DefineVariable    dUnitStart,     DWORD,      0       ;Word or line of the first click
  DefineVariable    dUnitEnd,       DWORD,      0
  DefineVariable    dClicks,        DWORD,      0
  DefineVariable    dDownTime,      DWORD,      0
  DefineVariable    DownPos,        POINT,      {}
  DefineVariable    MousePos,       POINT,      {}
  DefineVariable    dFocusLink,     DWORD,      -1      ;Link with the keyboard focus
  DefineVariable    dByMouse,       DWORD,      FALSE   ;The link was chosen with the mouse
  DefineVariable    dHotLink,       DWORD,      0       ;Last NTVN_HOT, link index + 1
  DefineVariable    hImages,        HIMAGELIST, 0
  DefineVariable    hRefBmp,        HBITMAP,    0
  DefineVariable    hRefDC,         HDC,        0
  DefineVariable    hTip,           HWND,       0
  DefineVariable    pTipBox,        POINTER,    NULL    ;Box of the shown tooltip
  DefineVariable    cTip,           CHR,        512 dup(0)
  DefineVariable    dZoomDist,      DWORD,      0       ;Distance of the fingers at the start
  DefineVariable    dZoomStart,     DWORD,      0

  RedefineVariable  pClassName,     offset szNeoTextViewClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

;Kinds of items
NTVK_TEXT             equ   0
NTVK_TAB              equ   1                           ;sdValue = TRUE: tab character
NTVK_IMAGE            equ   2
NTVK_BREAK            equ   3
NTVK_PARA             equ   4
NTVK_LINE             equ   5
NTVK_DRAW             equ   6
NTVK_COVER            equ   7
NTVK_TABL             equ   8
NTVK_TABC             equ   9
NTVK_TABR             equ   10
NTVK_TABCLR           equ   11

;Style flags
NTVT_BOLD             equ   BIT00
NTVT_ITALIC           equ   BIT01
NTVT_UNDERLINE        equ   BIT02
NTVT_STRIKEOUT        equ   BIT03
NTVT_FONT             equ   NTVT_BOLD or NTVT_ITALIC or NTVT_UNDERLINE or NTVT_STRIKEOUT
NTVT_SUP              equ   BIT04
NTVT_SUB              equ   BIT05
NTVT_TIP              equ   BIT06                       ;dTipID or pTip is valid
NTVT_TXT              equ   BIT07                       ;dTextID is valid

NTVA_LEFT             equ   0
NTVA_CENTER           equ   1
NTVA_RIGHT            equ   2

;Values in the markup
NTVV_NONE             equ   0
NTVV_HEX              equ   1
NTVV_DEC              equ   2
NTVV_SYSTEM           equ   3
NTVV_THEME            equ   4                           ;dValue = NTVC_xxx
NTVV_TEXT             equ   5

NTV_PART_TEXT         equ   40000000h                   ;Part number of the text, links are 1 to n
NTV_CHAR_PARA         equ   2029h                       ;Paragraph separator
NTV_CHAR_IMAGE        equ   0FFFCh                      ;Object replacement character
NTV_CHUNK             equ   2048                        ;Characters that are measured at once
NTV_ZOOM_MIN          equ   50
NTV_ZOOM_MAX          equ   500
NTV_PADDING           equ   6                           ;Without PADDING, in a frame
NTV_TIMER_ID          equ   1
NTV_TIMER             equ   40                          ;[ms]
NTV_TAB_SPACES        equ   8
NTV_INSET             equ   NEO_VIEW_RING + 1           ;Space around the view

NTVCMD_COPY           equ   1
NTVCMD_COPYLINK       equ   2
NTVCMD_SELECTALL      equ   3
NTVCMD_OPEN           equ   4

;Identifiers
NTVG_CHAR             equ   0
NTVG_POP              equ   1
NTVG_ALIGN_LEFT       equ   2
NTVG_ALIGN_CENTER     equ   3
NTVG_ALIGN_RIGHT      equ   4
NTVG_APP              equ   5
NTVG_BGCOLOR          equ   6
NTVG_BOLD             equ   7
NTVG_BOX              equ   8
NTVG_CANVAS           equ   9
NTVG_COLOR            equ   10
NTVG_FONT             equ   11
NTVG_HANGING          equ   12
NTVG_HEIGHT           equ   13
NTVG_INDENT           equ   14
NTVG_ITALIC           equ   15
NTVG_LINK             equ   16
NTVG_STRIKEOUT        equ   17
NTVG_SUB              equ   18
NTVG_SUP              equ   19
NTVG_TIP              equ   20
NTVG_TXT              equ   21
NTVG_UNDERLINE        equ   22
NTVG_PADDING          equ   40
NTVG_PAD_LEFT         equ   41
NTVG_PAD_TOP          equ   42
NTVG_PAD_RIGHT        equ   43
NTVG_PAD_BOTTOM       equ   44
NTVG_SIZE_X           equ   45
NTVG_SIZE_Y           equ   46
NTVG_WRAP             equ   47
NTVG_ZOOMABLE         equ   48
NTVG_ITEM             equ   100                         ;+ NTVK_xxx

NTV_TAG struct
  pName       PSTRINGW  ?
  dTag        DWORD     ?
NTV_TAG ends

DefNtvTag macro Name, dCode
  local TagName
  TStrW TagName, Name
  NTV_TAG {offset TagName, dCode}
endm

.const
align sizeof(POINTER)
NtvStyleTags label NTV_TAG
  DefNtvTag "~",              NTVG_POP
  DefNtvTag "B",              NTVG_BOLD
  DefNtvTag "BOLD",           NTVG_BOLD
  DefNtvTag "C",              NTVG_COLOR
  DefNtvTag "COLOR",          NTVG_COLOR
  DefNtvTag "I",              NTVG_ITALIC
  DefNtvTag "ITALIC",         NTVG_ITALIC
  DefNtvTag "U",              NTVG_UNDERLINE
  DefNtvTag "UNDERLINE",      NTVG_UNDERLINE
  DefNtvTag "F",              NTVG_FONT
  DefNtvTag "FONT",           NTVG_FONT
  DefNtvTag "H",              NTVG_HEIGHT
  DefNtvTag "HEIGHT",         NTVG_HEIGHT
  DefNtvTag "LINK",           NTVG_LINK
  DefNtvTag "APP",            NTVG_APP
  DefNtvTag "AL",             NTVG_ALIGN_LEFT
  DefNtvTag "AC",             NTVG_ALIGN_CENTER
  DefNtvTag "AR",             NTVG_ALIGN_RIGHT
  DefNtvTag "ALIGN.LEFT",     NTVG_ALIGN_LEFT
  DefNtvTag "ALIGN.CENTER",   NTVG_ALIGN_CENTER
  DefNtvTag "ALIGN.RIGHT",    NTVG_ALIGN_RIGHT
  DefNtvTag "G",              NTVG_BGCOLOR
  DefNtvTag "BGCOLOR",        NTVG_BGCOLOR
  DefNtvTag "X",              NTVG_BOX
  DefNtvTag "BOX",            NTVG_BOX
  DefNtvTag "FI",             NTVG_INDENT
  DefNtvTag "INDENT",         NTVG_INDENT
  DefNtvTag "HI",             NTVG_HANGING
  DefNtvTag "HANGING",        NTVG_HANGING
  DefNtvTag "O",              NTVG_STRIKEOUT
  DefNtvTag "STRIKEOUT",      NTVG_STRIKEOUT
  DefNtvTag "V",              NTVG_SUB
  DefNtvTag "SUB",            NTVG_SUB
  DefNtvTag "^",              NTVG_SUP
  DefNtvTag "SUP",            NTVG_SUP
  DefNtvTag "TIP",            NTVG_TIP
  DefNtvTag "TXT",            NTVG_TXT
  DefNtvTag "N",              NTVG_CANVAS
  DefNtvTag "CANVAS",         NTVG_CANVAS
  NTV_TAG {NULL, 0}

NtvCommandTags label NTV_TAG
  DefNtvTag "B",              NTVG_ITEM + NTVK_BREAK
  DefNtvTag "BREAK",          NTVG_ITEM + NTVK_BREAK
  DefNtvTag "P",              NTVG_ITEM + NTVK_PARA
  DefNtvTag "PARA",           NTVG_ITEM + NTVK_PARA
  DefNtvTag "T",              NTVG_ITEM + NTVK_TAB
  DefNtvTag "TAB",            NTVG_ITEM + NTVK_TAB
  DefNtvTag "L",              NTVG_ITEM + NTVK_LINE
  DefNtvTag "LINE",           NTVG_ITEM + NTVK_LINE
  DefNtvTag "IMAGE",          NTVG_ITEM + NTVK_IMAGE
  DefNtvTag "D",              NTVG_ITEM + NTVK_DRAW
  DefNtvTag "DRAW",           NTVG_ITEM + NTVK_DRAW
  DefNtvTag "C",              NTVG_ITEM + NTVK_COVER
  DefNtvTag "COVER",          NTVG_ITEM + NTVK_COVER
  DefNtvTag "TL",             NTVG_ITEM + NTVK_TABL
  DefNtvTag "TABL",           NTVG_ITEM + NTVK_TABL
  DefNtvTag "TC",             NTVG_ITEM + NTVK_TABC
  DefNtvTag "TABC",           NTVG_ITEM + NTVK_TABC
  DefNtvTag "TR",             NTVG_ITEM + NTVK_TABR
  DefNtvTag "TABR",           NTVG_ITEM + NTVK_TABR
  DefNtvTag "TABCLR",         NTVG_ITEM + NTVK_TABCLR
  DefNtvTag "PA",             NTVG_PADDING
  DefNtvTag "PADDING",        NTVG_PADDING
  DefNtvTag "PL",             NTVG_PAD_LEFT
  DefNtvTag "PADDING.LEFT",   NTVG_PAD_LEFT
  DefNtvTag "PT",             NTVG_PAD_TOP
  DefNtvTag "PADDING.TOP",    NTVG_PAD_TOP
  DefNtvTag "PR",             NTVG_PAD_RIGHT
  DefNtvTag "PADDING.RIGHT",  NTVG_PAD_RIGHT
  DefNtvTag "PB",             NTVG_PAD_BOTTOM
  DefNtvTag "PADDING.BOTTOM", NTVG_PAD_BOTTOM
  DefNtvTag "SX",             NTVG_SIZE_X
  DefNtvTag "SIZE.X",         NTVG_SIZE_X
  DefNtvTag "SY",             NTVG_SIZE_Y
  DefNtvTag "SIZE.Y",         NTVG_SIZE_Y
  DefNtvTag "ALB",            NTVG_WRAP
  DefNtvTag "AUTOLINEBREAK",  NTVG_WRAP
  DefNtvTag "Z",              NTVG_ZOOMABLE
  DefNtvTag "ZOOMABLE",       NTVG_ZOOMABLE
  NTV_TAG {NULL, 0}

NtvColorNames label NTV_TAG
  DefNtvTag "TEXT",           NTVC_THEME + NTC_TEXT
  DefNtvTag "GRAY",           NTVC_THEME + NTC_TEXT_DISABLED
  DefNtvTag "ACCENT",         NTVC_THEME + NTC_ACCENT
  DefNtvTag "FACE",           NTVC_THEME + NTC_FACE
  DefNtvTag "WINDOW",         NTVC_THEME + NTC_WINDOW
  DefNtvTag "BORDER",         NTVC_THEME + NTC_BORDER
  DefNtvTag "SELECTION",      NTVC_THEME + NTC_SELECTION
  DefNtvTag "INFO",           NTVC_KIND + NMK_INFO
  DefNtvTag "SUCCESS",        NTVC_KIND + NMK_SUCCESS
  DefNtvTag "WARNING",        NTVC_KIND + NMK_WARNING
  DefNtvTag "ERROR",          NTVC_KIND + NMK_ERROR
  NTV_TAG {NULL, 0}

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.AddBox
; Purpose:    Add a part to the present line.
; Arguments:  Arg1: -> NTV_ITEM.
;             Arg2: First character.
;             Arg3: Number of characters.
;             Arg4: Width.
; Return:     xax -> NTV_BOX or NULL.

Method NeoTextView.AddBox, uses xbx xdi xsi, pItem:POINTER, dStart:DWORD, dLength:DWORD, sdWidth:SDWORD
  SetObject xsi
  MemAlloc sizeof(NTV_BOX)
  .if xax != NULL
    mov xbx, xax
    mov xdi, pItem
    assume xbx:ptr NTV_BOX
    m2m [xbx].dKind, [xdi].NTV_ITEM.dKind, eax
    m2m [xbx].sdValue, [xdi].NTV_ITEM.sdValue, eax
    m2m [xbx].pStyle, [xdi].NTV_ITEM.pStyle, xax
    m2m [xbx].dStart, dStart, eax
    m2m [xbx].dLength, dLength, eax
    mov eax, [xsi].Flow.sdX
    mov [xbx].sdLeft, eax
    add eax, sdWidth
    mov [xbx].sdRight, eax
    mov [xsi].Flow.sdX, eax
    m2z [xbx].dHidden
    m2z [xbx].sdHidden
    assume xbx:NOTHING
    OCall [xsi].Boxes::DataCollection.Insert, xbx
    mov xax, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.AddChars
; Purpose:    Add text with the present style. For TXT the parent is asked for the text.
; Arguments:  Arg1: -> Characters.
;             Arg2: Number of characters.
; Return:     Nothing.

Method NeoTextView.AddChars, uses xbx xdi xsi, pChars:PSTRINGW, dCount:DWORD
  local Info:NTV_NOTIFY, pText:PSTRINGW, dLen:DWORD, dStart:DWORD, pOwn:POINTER, pOwnW:POINTER

  SetObject xsi
  m2m pText, pChars, xax
  m2m dLen, dCount, eax
  m2z pOwn
  m2z pOwnW
  .if [xsi].Cur.dFlags & NTVT_TXT
    ;The parent gets the text of the markup and can set another one
    invoke MemZero, addr Info, sizeof(NTV_NOTIFY)
    m2m Info.dID, [xsi].Cur.dTextID, eax
    mov ebx, dCount
    lea eax, [2*ebx + 2]
    MemAlloc eax, MEM_INIT_ZERO
    .if xax != NULL
      mov pOwn, xax
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        add ebx, ebx
        invoke MemClone, xax, pChars, ebx
      else
        lea ecx, [2*ebx + 1]
        mov edi, ecx
        invoke WideCharToMultiByte, CP_ACP, 0, pChars, ebx, pOwn, edi, NULL, NULL
      endif
      m2m Info.pText, pOwn, xax
      OCall xsi.SendNotify, addr Info, NTVN_TEXT
      .if Info.pText != NULL
        invoke StrLength, Info.pText
        mov dLen, eax
        mov ebx, eax
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          m2m pText, Info.pText, xax
        else
          m2z dLen
          lea eax, [2*ebx + 2]
          MemAlloc eax
          .if xax != NULL
            mov pOwnW, xax
            mov pText, xax
            mov xdi, xax
            mov dLen, $32($invoke(MultiByteToWideChar, CP_ACP, 0, Info.pText, ebx, xdi, ebx))
          .endif
        endif
      .endif
    .endif
  .endif
  .if dLen != 0
    mov eax, [xsi].dChars
    mov dStart, eax
    OCall xsi.AddPlain, pText, dLen
    ;The last item goes on if the style is the same
    mov ebx, [xsi].Items.dCount
    .if ebx != 0
      dec ebx
      mov xbx, $OCall([xsi].Items::DataCollection.ItemAt, ebx)
      mov xax, [xbx].NTV_ITEM.pStyle
      .if [xbx].NTV_ITEM.dKind == NTVK_TEXT && xax == [xsi].pCurStyle && !([xsi].Cur.dFlags & NTVT_TXT)
        mov eax, dLen
        add [xbx].NTV_ITEM.dLength, eax
        m2z dLen
      .endif
    .endif
    .if dLen != 0
      OCall xsi.AddItem, NTVK_TEXT, 0, 0
      .if xax != NULL
        m2m [xax].NTV_ITEM.dStart, dStart, ecx
        m2m [xax].NTV_ITEM.dLength, dLen, ecx
      .endif
    .endif
  .endif
  .if pOwn != NULL
    MemFree pOwn
  .endif
  .if pOwnW != NULL
    MemFree pOwnW
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.AddItem
; Purpose:    Add an item with the present style.
; Arguments:  Arg1: NTVK_xxx.
;             Arg2: Value.
;             Arg3: Character of the plain text that stands for it, or 0.
; Return:     xax -> NTV_ITEM or NULL.

Method NeoTextView.AddItem, uses xbx xsi, dKind:DWORD, sdValue:SDWORD, dChar:DWORD
  local cChar[2]:CHRW

  SetObject xsi
  MemAlloc sizeof(NTV_ITEM), MEM_INIT_ZERO
  mov xbx, xax
  .if xbx != NULL
    assume xbx:ptr NTV_ITEM
    m2m [xbx].dKind, dKind, eax
    m2m [xbx].sdValue, sdValue, eax
    m2m [xbx].dStart, [xsi].dChars, eax
    m2m [xbx].pStyle, [xsi].pCurStyle, xax
    .if dChar != 0
      mov [xbx].dLength, 1
      mov eax, dChar
      mov cChar[0], ax
      OCall xsi.AddPlain, addr cChar, 1
    .endif
    assume xbx:NOTHING
    OCall [xsi].Items::DataCollection.Insert, xbx
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.AddPlain
; Purpose:    Add characters to the plain text. A link of the present style goes on.
; Arguments:  Arg1: -> Characters.
;             Arg2: Number of characters.
; Return:     Nothing.

Method NeoTextView.AddPlain, uses xbx xdi xsi, pChars:PSTRINGW, dCount:DWORD
  SetObject xsi
  mov ebx, [xsi].dChars
  add ebx, dCount
  .if ebx >= [xsi].dPlainSize
    lea edi, [ebx + ebx + 64]
    lea eax, [2*edi]
    MemAlloc eax
    .if xax == NULL
      ExitMethod
    .endif
    mov [xsi].dPlainSize, edi
    mov xdi, xax
    .if [xsi].pPlain != NULL
      mov eax, [xsi].dChars
      add eax, eax
      invoke MemClone, xdi, [xsi].pPlain, eax
      MemFree [xsi].pPlain
    .endif
    mov [xsi].pPlain, xdi
  .endif
  mov eax, [xsi].dChars
  mov xdi, [xsi].pPlain
  lea xdi, [xdi + 2*xax]
  mov eax, dCount
  add eax, eax
  invoke MemClone, xdi, pChars, eax
  mov [xsi].dChars, ebx
  mov xdi, [xsi].pPlain
  mov CHRW ptr [xdi + 2*xbx], 0
  mov eax, [xsi].Cur.dLink
  .if eax != 0
    dec eax
    OCall [xsi].Links::DataCollection.ItemAt, eax
    mov [xax].NTV_LINK.dEnd, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.AddStop
; Purpose:    Set a tab stop. They are sorted by their position.
; Arguments:  Arg1: Position at 96 DPI.
;             Arg2: NTVK_TABL, NTVK_TABC or NTVK_TABR.
; Return:     Nothing.

Method NeoTextView.AddStop, uses xbx xdi xsi, sdPos:SDWORD, dKind:DWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].TabStops.dCount
    mov xdi, $OCall([xsi].TabStops::DataCollection.ItemAt, ebx)
    mov eax, [xdi].NTV_STOP.sdPos
    .if eax == sdPos
      m2m [xdi].NTV_STOP.dKind, dKind, eax
      ExitMethod
    .endif
    .break .if SDWORD ptr eax > sdPos
    inc ebx
  .endw
  MemAlloc sizeof(NTV_STOP)
  .if xax != NULL
    mov xdi, xax
    m2m [xdi].NTV_STOP.sdPos, sdPos, eax
    m2m [xdi].NTV_STOP.dKind, dKind, eax
    .if ebx < [xsi].TabStops.dCount
      OCall [xsi].TabStops::DataCollection.InsertAt, ebx, xdi
    .else
      OCall [xsi].TabStops::DataCollection.Insert, xdi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ApplyCommand
; Purpose:    Execute a command of the markup.
; Arguments:  Arg1: -> NTV_ENTRY.
; Return:     Nothing.

Method NeoTextView.ApplyCommand, uses xbx xdi xsi, pEntry:POINTER
  local cChars[2]:CHRW

  SetObject xsi
  mov xdi, pEntry
  assume xdi:ptr NTV_ENTRY
  mov eax, [xdi].dTag
  mov ebx, [xdi].dValue
  .if [xdi].sdSign < 0
    xor ebx, ebx
  .endif
  .if ebx > 32767 && eax != NTVG_CHAR
    mov ebx, 32767
  .endif
  .if eax == NTVG_CHAR
    .if ebx > 10FFFFh || ebx == 0 || (ebx >= 0D800h && ebx < 0E000h)
      mov ebx, 0FFFDh                                   ;Replacement character
    .endif
    .if ebx == 10 || ebx == 13
      OCall xsi.AddItem, NTVK_BREAK, 0, 10
    .elseif ebx > 0FFFFh
      sub ebx, 10000h
      mov eax, ebx
      shr eax, 10
      add eax, 0D800h
      mov cChars[0], ax
      and ebx, 3FFh
      add ebx, 0DC00h
      mov cChars[2], bx
      OCall xsi.AddChars, addr cChars, 2
    .else
      mov cChars[0], bx
      OCall xsi.AddChars, addr cChars, 1
    .endif
  .elseif eax == NTVG_PADDING
    mov [xsi].Padding.left, ebx
    mov [xsi].Padding.top, ebx
    mov [xsi].Padding.right, ebx
    mov [xsi].Padding.bottom, ebx
  .elseif eax == NTVG_PAD_LEFT
    mov [xsi].Padding.left, ebx
  .elseif eax == NTVG_PAD_TOP
    mov [xsi].Padding.top, ebx
  .elseif eax == NTVG_PAD_RIGHT
    mov [xsi].Padding.right, ebx
  .elseif eax == NTVG_PAD_BOTTOM
    mov [xsi].Padding.bottom, ebx
  .elseif eax == NTVG_SIZE_X
    mov [xsi].Fixed.x, ebx
  .elseif eax == NTVG_SIZE_Y
    mov [xsi].Fixed.y, ebx
  .elseif eax == NTVG_WRAP
    or [xsi].dOptions, NTVS_WRAP
  .elseif eax == NTVG_ZOOMABLE
    or [xsi].dOptions, NTVS_ZOOMABLE
  .else
    sub eax, NTVG_ITEM
    xor ecx, ecx
    .if eax == NTVK_BREAK
      mov ecx, 10
    .elseif eax == NTVK_PARA
      mov ecx, NTV_CHAR_PARA
    .elseif eax == NTVK_TAB
      mov ecx, 9
      xor ebx, ebx
    .elseif eax == NTVK_IMAGE
      mov ecx, NTV_CHAR_IMAGE
    .endif
    mov edx, eax
    mov edi, ecx
    OCall xsi.AddItem, edx, ebx, edi
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ApplyStyle
; Purpose:    Change the present style.
; Arguments:  Arg1: -> NTV_ENTRY.
; Return:     Nothing.

Method NeoTextView.ApplyStyle, uses xbx xdi xsi, pEntry:POINTER
  SetObject xsi
  mov xdi, pEntry
  assume xdi:ptr NTV_ENTRY
  mov ebx, [xdi].dValue
  .if ebx > 32767
    mov ebx, 32767                                      ;Sizes. Colors use dValue
  .endif
  mov eax, [xdi].dTag
  .if eax == NTVG_BOLD
    or [xsi].Cur.dFlags, NTVT_BOLD
  .elseif eax == NTVG_ITALIC
    or [xsi].Cur.dFlags, NTVT_ITALIC
  .elseif eax == NTVG_UNDERLINE
    or [xsi].Cur.dFlags, NTVT_UNDERLINE
  .elseif eax == NTVG_STRIKEOUT
    or [xsi].Cur.dFlags, NTVT_STRIKEOUT
  .elseif eax == NTVG_SUP
    and [xsi].Cur.dFlags, not NTVT_SUB
    or [xsi].Cur.dFlags, NTVT_SUP
  .elseif eax == NTVG_SUB
    and [xsi].Cur.dFlags, not NTVT_SUP
    or [xsi].Cur.dFlags, NTVT_SUB
  .elseif eax >= NTVG_ALIGN_LEFT && eax <= NTVG_ALIGN_RIGHT
    sub eax, NTVG_ALIGN_LEFT
    mov [xsi].Cur.dAlign, eax
  .elseif eax == NTVG_COLOR
    OCall xsi.EntryColor, xdi
    mov [xsi].Cur.dText, eax
  .elseif eax == NTVG_BGCOLOR
    OCall xsi.EntryColor, xdi
    mov [xsi].Cur.dBack, eax
  .elseif eax == NTVG_BOX
    OCall xsi.EntryColor, xdi
    mov [xsi].Cur.dBox, eax
  .elseif eax == NTVG_CANVAS
    OCall xsi.EntryColor, xdi
    mov [xsi].dCanvas, eax
  .elseif eax == NTVG_HANGING
    mov [xsi].Cur.sdHanging, ebx
  .elseif eax == NTVG_INDENT
    mov [xsi].Cur.sdIndent, ebx
  .elseif eax == NTVG_HEIGHT
    .if [xdi].dType == NTVV_NONE
      m2m [xsi].Cur.dSize, [xsi].dDefSize, eax
    .else
      imul eax, ebx, 20
      .if [xdi].sdSign != 0
        imul eax, [xdi].sdSign
        add eax, [xsi].Cur.dSize
      .endif
      .if SDWORD ptr eax < 20
        mov eax, 20
      .elseif eax > 20000
        mov eax, 20000
      .endif
      mov [xsi].Cur.dSize, eax
    .endif
  .elseif eax == NTVG_FONT
    lea xax, [xsi].cDefFace
    mov [xsi].Cur.pFace, xax
    .if [xdi].dType == NTVV_TEXT && [xdi].dLength != 0
      uMin [xdi].dLength, LF_FACESIZE - 1, eax
      OCall xsi.NewText, [xdi].pText, eax
      .if xax != NULL
        mov [xsi].Cur.pFace, xax
      .endif
    .endif
  .elseif eax == NTVG_TIP
    or [xsi].Cur.dFlags, NTVT_TIP
    m2z [xsi].Cur.pTip
    m2m [xsi].Cur.dTipID, [xdi].dValue, eax
    .if [xdi].dType == NTVV_TEXT
      OCall xsi.NewText, [xdi].pText, [xdi].dLength
      mov [xsi].Cur.pTip, xax
    .endif
  .elseif eax == NTVG_TXT
    or [xsi].Cur.dFlags, NTVT_TXT
    m2m [xsi].Cur.dTextID, [xdi].dValue, eax
  .elseif eax == NTVG_APP || eax == NTVG_LINK
    MemAlloc sizeof(NTV_LINK), MEM_INIT_ZERO
    .if xax != NULL
      mov xbx, xax
      mov eax, [xsi].dChars
      mov [xbx].NTV_LINK.dStart, eax
      mov [xbx].NTV_LINK.dEnd, eax
      m2m [xbx].NTV_LINK.dID, [xdi].dValue, eax
      .if [xdi].dTag == NTVG_LINK
        .if [xdi].dType == NTVV_TEXT
          OCall xsi.NewText, [xdi].pText, [xdi].dLength
          mov [xbx].NTV_LINK.pUrl, xax
        .endif
        or [xsi].Cur.dFlags, NTVT_UNDERLINE
        mov [xsi].Cur.dText, NTVC_THEME + NTC_ACCENT
      .endif
      OCall [xsi].Links::DataCollection.Insert, xbx
      m2m [xsi].Cur.dLink, [xsi].Links.dCount, eax
    .endif
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Arrange
; Purpose:    Make the lines for a width.
; Arguments:  Arg1: Width of the content with the paddings.
;             Arg2: Height that is enough: if the text is longer, the work stops. 0 = no limit.
; Return:     Nothing.

Method NeoTextView.Arrange, uses xbx xdi xsi, sdWidth:SDWORD, sdEnough:SDWORD
  local hPrevFont:HFONT, dStop:DWORD, sdPadY:SDWORD

  SetObject xsi
  OCall [xsi].PaintList::DataCollection.DisposeAll
  OCall [xsi].Lines::DataCollection.DisposeAll
  OCall [xsi].Boxes::DataCollection.DisposeAll
  OCall [xsi].TabStops::DataCollection.DisposeAll
  invoke MemZero, addr [xsi].Flow, sizeof(NTV_FLOW)
  mov [xsi].Flow.dNewLine, TRUE
  mov [xsi].Flow.dResumePos, -1
  mov [xsi].Flow.dTabBox, -1
  mov eax, [xsi].dOptions
  or eax, [xsi].dStyle
  .if eax & NTVS_WRAP
    mov [xsi].Flow.dWrap, TRUE
  .endif
  mov eax, sdWidth
  .if [xsi].Fixed.x != 0
    OCall xsi.Zoomed, [xsi].Fixed.x
  .endif
  mov ebx, eax
  mov eax, [xsi].Padding.left
  add eax, [xsi].Padding.right
  OCall xsi.Zoomed, eax
  sub ebx, eax
  .if SDWORD ptr ebx < 16
    mov ebx, 16
  .endif
  mov [xsi].Flow.sdWidth, ebx
  mov eax, [xsi].Padding.top
  add eax, [xsi].Padding.bottom
  mov sdPadY, $32($OCall(xsi.Zoomed, eax))
  mov [xsi].Flow.hDC, $OCall(xsi.GetRefDC)
  mov hPrevFont, $invoke(GetCurrentObject, [xsi].Flow.hDC, OBJ_FONT)
  m2z dStop

  ;Height of a line of the default font
  OCall [xsi].Styles::DataCollection.ItemAt, 0
  OCall xsi.SelectStyle, 0, xax
  mov ecx, [xax].NTV_FONT.sdAscent
  add ecx, [xax].NTV_FONT.sdDescent
  mov [xsi].sdLineStep, ecx

  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    mov xdi, $OCall([xsi].Items::DataCollection.ItemAt, ebx)
    assume xdi:ptr NTV_ITEM
    mov eax, [xdi].dKind
    .if eax == NTVK_TEXT
      mov ebx, $32($OCall(xsi.FlowText, xdi, ebx))
    .elseif eax == NTVK_TAB
      mov ebx, $32($OCall(xsi.FlowTab, xdi, ebx))
    .elseif eax == NTVK_IMAGE
      mov ebx, $32($OCall(xsi.FlowImage, xdi, ebx))
    .else
      .if eax == NTVK_BREAK || eax == NTVK_PARA
        mov ecx, [xdi].dStart
        inc ecx
        mov edx, ecx
        OCall xsi.EndLine, edx, [xdi].pStyle, eax
        m2z [xsi].Flow.dWrapped
        .if sdEnough != 0
          mov eax, [xsi].Flow.sdY
          add eax, sdPadY
          .if SDWORD ptr eax > sdEnough
            inc dStop
            .break
          .endif
        .endif
      .elseif eax == NTVK_LINE
        OCall xsi.BeginBox, [xdi].pStyle
        xor eax, eax
        .if [xsi].Flow.dWrap != FALSE
          mov eax, [xsi].Flow.sdWidth
          sub eax, [xsi].Flow.sdX
          sMax eax, 0, eax
        .endif
        OCall xsi.AddBox, xdi, [xdi].dStart, 0, eax
        mov [xsi].Flow.dAfterLine, TRUE
      .elseif eax == NTVK_DRAW || eax == NTVK_COVER
        OCall xsi.BeginBox, [xdi].pStyle
        OCall xsi.AddBox, xdi, [xdi].dStart, 0, 0
      .elseif eax == NTVK_TABCLR
        OCall [xsi].TabStops::DataCollection.DisposeAll
      .else
        OCall xsi.AddStop, [xdi].sdValue, [xdi].dKind
      .endif
      inc ebx
    .endif
    assume xdi:NOTHING
  .endw
  .if dStop == 0
    mov eax, [xsi].Boxes.dCount
    .if eax > [xsi].Flow.dFirstBox                      ;The last line has no line break
      OCall xsi.EndLine, [xsi].dChars, [xsi].pCurStyle, NTVK_TEXT
    .endif
    OCall xsi.PlaceLines, sdPadY
  .else
    mov eax, [xsi].Flow.sdY                             ;Only the information that it is too long
    add eax, sdPadY
    mov [xsi].Content.y, eax
    m2m [xsi].Content.x, sdWidth, eax
  .endif
  invoke SelectObject, [xsi].Flow.hDC, hPrevFont
  m2z [xsi].Flow.hDC
  mov eax, sdWidth
  .if dStop != 0
    mov eax, -1
  .endif
  mov [xsi].sdArranged, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.BackIndex
; Purpose:    Return the color index of the background.
; Arguments:  None.
; Return:     eax = NTC_xxx.

Method NeoTextView.BackIndex
  SetObject xcx
  mov eax, NTC_FACE
  .if [xcx].dStyle & NTVS_NOFRAME
    mov eax, [xcx].dBackColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.BeginBox
; Purpose:    Prepare the line for the next part. The first one sets the indent.
; Arguments:  Arg1: -> NTV_STYLE.
; Return:     Nothing.

Method NeoTextView.BeginBox, uses xbx xdi xsi, pStyle:PNTV_STYLE
  SetObject xsi
  .if [xsi].Flow.dNewLine != FALSE
    m2z [xsi].Flow.dNewLine
    mov xdi, pStyle
    mov ebx, $32($OCall(xsi.Zoomed, [xdi].NTV_STYLE.sdIndent))
    .if [xsi].Flow.dWrapped != FALSE
      OCall xsi.Zoomed, [xdi].NTV_STYLE.sdHanging
      mov ecx, [xsi].Flow.sdWidth
      shr ecx, 1
      .if SDWORD ptr eax <= ecx                         ;Not in a very narrow view
        mov ebx, eax
      .endif
    .endif
    mov eax, [xsi].Flow.sdWidth
    .if [xsi].Flow.dWrap != FALSE && SDWORD ptr ebx > eax
      xor ebx, ebx
    .endif
    mov [xsi].Flow.sdX, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.BoxPos
; Purpose:    Find the place of a character in a part of a line.
; Arguments:  Arg1: Device context.
;             Arg2: -> NTV_BOX.
;             Arg3: Character.
; Return:     eax = X position in the content.

Method NeoTextView.BoxPos, uses xbx xdi xsi, hDC:HDC, pBox:PNTV_BOX, dPos:DWORD
  local Extent:POINT

  SetObject xsi
  mov xbx, pBox
  assume xbx:ptr NTV_BOX
  mov edi, dPos
  .if SDWORD ptr edi <= [xbx].dStart
    mov eax, [xbx].sdLeft
  .else
    sub edi, [xbx].dStart
    .if edi >= [xbx].dLength || [xbx].dKind != NTVK_TEXT
      mov eax, [xbx].sdRight
    .else
      OCall xsi.SelectStyle, hDC, [xbx].pStyle
      mov eax, [xbx].dStart
      mov xcx, [xsi].pPlain
      lea xdx, [xcx + 2*xax]
      invoke GetTextExtentPoint32W, hDC, xdx, edi, addr Extent
      mov eax, [xbx].sdLeft
      add eax, Extent.x
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.CharAt
; Purpose:    Find the character at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position.
;             Arg3: -> POINTER that receives the NTV_BOX at this place, or NULL. The argument can be
;             NULL.
; Return:     eax = Character position. It is the nearer side of the character.

Method NeoTextView.CharAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, ppBox:POINTER
  local dLine:DWORD, dStop:DWORD, dPos:DWORD, dInside:DWORD, hDC:HDC, hPrevFont:HFONT, dFit:DWORD
  local Extent:POINT, sdLeft:SDWORD

  SetObject xsi
  OCall xsi.Update
  mov xcx, ppBox
  .if xcx != NULL
    m2z POINTER ptr [xcx]
  .endif
  .if [xsi].Lines.dCount == 0
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xsi].sdLeft
  sub eax, [xsi].View.left
  add sdX, eax
  mov eax, [xsi].dTopRow
  sub eax, [xsi].View.top
  add sdY, eax
  mov dLine, $32($OCall(xsi.LineAt, sdY))
  mov xdi, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
  assume xdi:ptr NTV_LINE
  mov eax, sdY
  sub eax, [xdi].sdTop
  .if SDWORD ptr eax < 0                                ;Over the first line
    xor eax, eax
    ExitMethod
  .endif
  m2z dInside
  .if SDWORD ptr eax < [xdi].sdHeight
    inc dInside
  .else
    mov ecx, dLine
    inc ecx
    .if ecx >= [xsi].Lines.dCount                       ;Below the last line
      mov eax, [xsi].dChars
      ExitMethod
    .endif
  .endif
  m2m dPos, [xdi].dStart, eax
  mov ebx, [xdi].dFirstBox
  mov eax, ebx
  add eax, [xdi].dBoxes
  mov dStop, eax
  assume xdi:ptr NTV_BOX
  .while ebx < dStop
    mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
    mov eax, sdX
    .break .if SDWORD ptr eax < [xdi].sdLeft
    .if SDWORD ptr eax < [xdi].sdRight
      mov xcx, ppBox
      .if xcx != NULL && dInside != FALSE
        mov POINTER ptr [xcx], xdi
      .endif
      sub eax, [xdi].sdLeft
      mov sdLeft, eax
      .if [xdi].dKind == NTVK_TEXT
        mov hDC, $OCall(xsi.GetRefDC)
        mov hPrevFont, $invoke(GetCurrentObject, hDC, OBJ_FONT)
        OCall xsi.SelectStyle, hDC, [xdi].pStyle
        mov eax, [xdi].dStart
        mov xcx, [xsi].pPlain
        lea xbx, [xcx + 2*xax]
        m2z dFit
        invoke GetTextExtentExPointW, hDC, xbx, [xdi].dLength, sdLeft, addr dFit, NULL, addr Extent
        mov eax, dFit
        .if eax < [xdi].dLength
          ;The nearer side
          mov eax, dFit
          mov Extent.y, eax
          m2z Extent.x
          .if eax != 0
            invoke GetTextExtentPoint32W, hDC, xbx, dFit, addr Extent
          .endif
          mov eax, Extent.x
          shl sdLeft, 1
          sub sdLeft, eax
          mov eax, dFit
          add eax, [xdi].dStart
          OCall xsi.StepPos, eax, FALSE, FALSE
          sub eax, [xdi].dStart
          mov Extent.y, eax
          mov dPos, eax
          invoke GetTextExtentPoint32W, hDC, xbx, dPos, addr Extent
          mov eax, Extent.x
          .if SDWORD ptr eax <= sdLeft
            m2m dFit, dPos, eax
          .endif
        .endif
        mov eax, dFit
        add eax, [xdi].dStart
        mov dPos, eax
        invoke SelectObject, hDC, hPrevFont
      .else
        m2m dPos, [xdi].dStart, eax
        mov eax, [xdi].sdRight
        sub eax, [xdi].sdLeft
        shr eax, 1
        .if SDWORD ptr eax <= sdLeft
          mov eax, [xdi].dLength
          add dPos, eax
        .endif
      .endif
      .break
    .endif
    mov eax, [xdi].dStart
    add eax, [xdi].dLength
    mov dPos, eax
    inc ebx
  .endw
  assume xdi:NOTHING
  mov eax, dPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.CloseTab
; Purpose:    Move the text behind a center or a right tab stop to its place.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.CloseTab, uses xbx xdi xsi
  local sdShift:SDWORD

  SetObject xsi
  mov ebx, [xsi].Flow.dTabBox
  .if ebx < [xsi].Boxes.dCount                          ;-1 = none
    mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
    mov eax, [xsi].Flow.sdX
    sub eax, [xdi].NTV_BOX.sdRight                      ;Width of the text
    .if [xsi].Flow.dTabKind == NTVK_TABC
      sar eax, 1
    .endif
    neg eax
    add eax, [xsi].Flow.sdTabPos
    sub eax, [xdi].NTV_BOX.sdRight
    .if SDWORD ptr eax > 0
      mov sdShift, eax
      add [xsi].Flow.sdX, eax
      add [xdi].NTV_BOX.sdRight, eax
      inc ebx
      .while ebx < [xsi].Boxes.dCount
        OCall [xsi].Boxes::DataCollection.ItemAt, ebx
        mov ecx, sdShift
        add [xax].NTV_BOX.sdLeft, ecx
        add [xax].NTV_BOX.sdRight, ecx
        inc ebx
      .endw
    .endif
  .endif
  mov [xsi].Flow.dTabBox, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.CopySel
; Purpose:    Copy the selected text to the clipboard.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method NeoTextView.CopySel, uses xbx xdi xsi
  local dStart:DWORD, dEnd:DWORD, dResult:DWORD, hMem:HANDLE

  SetObject xsi
  m2z dResult
  OCall xsi.GetSel, addr dStart, addr dEnd
  mov ebx, dEnd
  sub ebx, dStart
  .if ebx != 0
    invoke OpenClipboard, [xsi].hWnd
    .if eax != FALSE
      invoke EmptyClipboard
      lea eax, [8*ebx + 2]                              ;A paragraph becomes 2 line breaks
      invoke GlobalAlloc, GMEM_MOVEABLE, eax
      .if xax != 0
        mov hMem, xax
        invoke GlobalLock, hMem
        mov xdi, xax
        mov eax, dStart
        mov xcx, [xsi].pPlain
        lea xcx, [xcx + 2*xax]
        .while ebx != 0
          movzx eax, CHRW ptr [xcx]
          .if eax == 10 || eax == NTV_CHAR_PARA
            mov DWORD ptr [xdi], 000A000Dh
            add xdi, 4
            .if eax == NTV_CHAR_PARA
              mov DWORD ptr [xdi], 000A000Dh
              add xdi, 4
            .endif
          .elseif eax != NTV_CHAR_IMAGE
            mov CHRW ptr [xdi], ax
            add xdi, 2
          .endif
          add xcx, 2
          dec ebx
        .endw
        mov CHRW ptr [xdi], 0
        invoke GlobalUnlock, hMem
        invoke SetClipboardData, CF_UNICODETEXT, hMem   ;Now it belongs to Windows
        .if xax != 0
          mov dResult, TRUE
        .else
          invoke GlobalFree, hMem
        .endif
      .endif
      invoke CloseClipboard
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.DoAccess
; Purpose:    Do an action for a screen reader.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoTextView.DoAccess,, dAction:DWORD, sdValue:SDWORD
  SetObject xcx
  mov edx, sdValue
  mov eax, NAR_INVALID
  .if dAction == NAX_INVOKE && edx != 0 && edx <= [xcx].Links.dCount
    dec edx
    OCall xcx.OpenLink, edx, 0                          ;It can destroy the object
    mov eax, NAR_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.Done, uses xsi
  SetObject xsi
  OCall xsi.Reset
  .if [xsi].hTip != 0
    invoke DestroyWindow, [xsi].hTip
    m2z [xsi].hTip
  .endif
  .if [xsi].hRefDC != 0
    invoke DeleteDC, [xsi].hRefDC
    invoke DeleteObject, [xsi].hRefBmp
    m2z [xsi].hRefDC
  .endif
  .if [xsi].pMarkup != NULL
    MemFree [xsi].pMarkup
    m2z [xsi].pMarkup
  .endif
  OCall [xsi].Items::DataCollection.Done
  OCall [xsi].Styles::DataCollection.Done
  OCall [xsi].StyleStack::DataCollection.Done
  OCall [xsi].Fonts::DataCollection.Done
  OCall [xsi].Texts::DataCollection.Done
  OCall [xsi].Links::DataCollection.Done
  OCall [xsi].Lines::DataCollection.Done
  OCall [xsi].Boxes::DataCollection.Done
  OCall [xsi].PaintList::DataCollection.Done
  OCall [xsi].TabStops::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.EndLine
; Purpose:    Finish the present line: compute its height and its base line.
; Arguments:  Arg1: Character behind the line.
;             Arg2: -> NTV_STYLE for an empty line.
;             Arg3: NTVK_PARA = with half a line of space.
; Return:     Nothing.

Method NeoTextView.EndLine, uses xbx xdi xsi, dEnd:DWORD, pStyle:PNTV_STYLE, dKind:DWORD
  local sdAscent:SDWORD, sdDescent:SDWORD, sdLeading:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD
  local dBoxColor:DWORD, dAlign:DWORD, dTrail:DWORD, Extent:POINT, dIndex:DWORD, pLine:POINTER
  local pFont:POINTER, pText:PSTRINGW

  SetObject xsi
  OCall xsi.CloseTab
  xor eax, eax
  mov sdAscent, eax
  mov sdDescent, eax
  mov sdLeading, eax
  mov dBoxColor, NTVC_NONE
  mov xcx, pStyle
  mov ebx, [xsi].Flow.dFirstBox
  .if ebx >= [xsi].Boxes.dCount
    m2m dBoxColor, [xcx].NTV_STYLE.dBox, eax
    m2m dAlign, [xcx].NTV_STYLE.dAlign, eax
    OCall xsi.SelectStyle, 0, pStyle
    m2m sdAscent, [xax].NTV_FONT.sdAscent, ecx
    m2m sdDescent, [xax].NTV_FONT.sdDescent, ecx
    m2m sdLeading, [xax].NTV_FONT.sdLeading, ecx
  .else
    OCall [xsi].Boxes::DataCollection.ItemAt, ebx
    mov xax, [xax].NTV_BOX.pStyle
    m2m dAlign, [xax].NTV_STYLE.dAlign, ecx
    .while ebx < [xsi].Boxes.dCount
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
      mov xcx, [xdi].NTV_BOX.pStyle
      .if [xcx].NTV_STYLE.dBox != NTVC_NONE
        m2m dBoxColor, [xcx].NTV_STYLE.dBox, eax
      .endif
      mov xdi, xcx
      OCall xsi.SelectStyle, 0, xdi
      mov ecx, [xax].NTV_FONT.sdLeading
      .if SDWORD ptr ecx > sdLeading
        mov sdLeading, ecx
      .endif
      mov ecx, [xax].NTV_FONT.sdAscent
      mov edx, [xax].NTV_FONT.sdDescent
      .if [xdi].NTV_STYLE.dFlags & NTVT_SUP
        mov eax, ecx
        sar eax, 1
        add ecx, eax
        sub edx, eax
      .elseif [xdi].NTV_STYLE.dFlags & NTVT_SUB
        mov eax, ecx
        sar eax, 2
        sub ecx, eax
        add edx, eax
      .endif
      .if SDWORD ptr ecx > sdAscent
        mov sdAscent, ecx
      .endif
      .if SDWORD ptr edx > sdDescent
        mov sdDescent, edx
      .endif
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
      .if [xdi].NTV_BOX.dKind == NTVK_IMAGE && [xsi].hImages != 0
        ;In the middle of the text
        invoke ImageList_GetIconSize, [xsi].hImages, addr Extent.x, addr Extent.y
        mov eax, sdAscent
        add eax, sdDescent
        mov ecx, Extent.y
        sub ecx, eax
        .if SDWORD ptr ecx > 0
          mov eax, ecx
          sar eax, 1
          sub ecx, eax
          add sdAscent, eax
          add sdDescent, ecx
        .endif
      .endif
      inc ebx
    .endw
  .endif

  ;End of the text without blanks
  mov eax, [xsi].Flow.sdX
  .if [xsi].Flow.dNewLine != FALSE
    xor eax, eax
  .endif
  mov sdWidth, eax
  mov ebx, [xsi].Boxes.dCount
  .if ebx > [xsi].Flow.dFirstBox
    dec ebx
    mov dIndex, ebx
    mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
    .if [xdi].NTV_BOX.dKind == NTVK_TEXT
      mov ebx, [xdi].NTV_BOX.dStart
      add ebx, [xdi].NTV_BOX.dLength
      mov xcx, [xsi].pPlain
      m2z dTrail
      .while ebx > [xdi].NTV_BOX.dStart && CHRW ptr [xcx + 2*xbx - 2] == ' '
        dec ebx
        inc dTrail
      .endw
      .if dTrail != 0
        mov pFont, $OCall(xsi.SelectStyle, 0, [xdi].NTV_BOX.pStyle)
        sub ebx, [xdi].NTV_BOX.dStart
        mov eax, [xdi].NTV_BOX.dStart
        mov xcx, [xsi].pPlain
        lea xax, [xcx + 2*xax]
        mov pText, xax
        OCall xsi.MeasureText, [xsi].Flow.hDC, pFont, pText, ebx, 0, NULL
        add eax, [xdi].NTV_BOX.sdLeft
        mov sdWidth, eax
        mov ecx, dEnd
        .if dKind == NTVK_TEXT && ecx < [xsi].dChars    ;Automatic line break
          m2m [xdi].NTV_BOX.dHidden, dTrail, ecx
          mov ecx, [xdi].NTV_BOX.sdRight
          sub ecx, eax
          mov [xdi].NTV_BOX.sdHidden, ecx
        .endif
      .endif
    .endif
  .endif
  mov eax, sdWidth
  .if SDWORD ptr eax > [xsi].Flow.sdMax
    mov [xsi].Flow.sdMax, eax
  .endif

  MemAlloc sizeof(NTV_LINE)
  .if xax != NULL
    mov pLine, xax
    mov xdi, xax
    assume xdi:ptr NTV_LINE
    m2m [xdi].dStart, [xsi].Flow.dLineStart, eax
    m2m [xdi].dEnd, dEnd, eax
    mov eax, [xsi].Flow.dFirstBox
    mov [xdi].dFirstBox, eax
    neg eax
    add eax, [xsi].Boxes.dCount
    mov [xdi].dBoxes, eax
    m2m [xdi].sdTop, [xsi].Flow.sdY, eax
    m2m [xdi].sdAscent, sdAscent, eax
    add eax, sdDescent
    add eax, sdLeading
    mov [xdi].sdHeight, eax
    add [xsi].Flow.sdY, eax
    .if dKind == NTVK_PARA
      shr eax, 1
      add [xsi].Flow.sdY, eax
    .endif
    m2m [xdi].sdRight, sdWidth, eax
    m2m [xdi].dAlign, dAlign, eax
    m2m [xdi].dBoxColor, dBoxColor, eax
    assume xdi:NOTHING
    OCall [xsi].Lines::DataCollection.Insert, xdi
  .endif
  m2m [xsi].Flow.dLineStart, dEnd, eax
  m2m [xsi].Flow.dFirstBox, [xsi].Boxes.dCount, eax
  m2z [xsi].Flow.dBreakPos
  m2z [xsi].Flow.dAfterLine
  m2z [xsi].Flow.sdX
  mov [xsi].Flow.dNewLine, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.EnsureLines
; Purpose:    Make the lines again if the width of the view is another one.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.EnsureLines, uses xbx xdi xsi
  SetObject xsi
  mov ebx, [xsi].View.right
  sub ebx, [xsi].View.left
  .if ebx != [xsi].sdArranged && [xsi].Styles.dCount != 0
    ;Without a scrollbar the first pass can stop as soon as it is clear that one is needed
    xor edi, edi
    mov eax, [xsi].dOptions
    or eax, [xsi].dStyle
    .if [xsi].sdBarWidth == 0 && !([xsi].dNoBars & NVB_NOVERT) && (eax & NTVS_WRAP) && [xsi].dDirty == FALSE
      mov edi, [xsi].View.bottom
      sub edi, [xsi].View.top
      sMax edi, 1, edi
    .endif
    OCall xsi.Arrange, ebx, edi
    ;The same text stays at the top
    .if [xsi].sdArranged != -1
      .if [xsi].dAnchorPos == 0
        xor eax, eax
      .else
        OCall xsi.LineOf, [xsi].dAnchorPos
        OCall [xsi].Lines::DataCollection.ItemAt, eax
        mov ecx, [xsi].sdAnchorOff
        sMin ecx, [xax].NTV_LINE.sdHeight, ecx
        add ecx, [xax].NTV_LINE.sdTop
        mov eax, ecx
      .endif
      mov [xsi].dTopRow, eax
      mov [xsi].dAnchorTop, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.EntryColor
; Purpose:    Convert the value of a style to a color.
; Arguments:  Arg1: -> NTV_ENTRY.
; Return:     eax = NTVC_xxx.

Method NeoTextView.EntryColor,, pEntry:POINTER
  mov xcx, pEntry
  mov eax, [xcx].NTV_ENTRY.dValue
  .if [xcx].NTV_ENTRY.dType == NTVV_HEX
    bswap eax                                           ;RRGGBB => COLORREF
    shr eax, 8
  .elseif [xcx].NTV_ENTRY.dType == NTVV_SYSTEM
    and eax, 0FFh
    or eax, NTVC_SYSTEM
  .elseif [xcx].NTV_ENTRY.dType == NTVV_DEC
    and eax, 0FFFFFFh                                   ;As TextView
    bswap eax
    shr eax, 8
  .elseif [xcx].NTV_ENTRY.dType != NTVV_THEME
    mov eax, NTVC_NONE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FindBreak
; Purpose:    Find the last place where a line can be broken.
; Arguments:  Arg1: First character of the text.
;             Arg2: End of the text.
; Return:     eax = First character of the next line, 0 = none.

Method NeoTextView.FindBreak, uses xbx xdi xsi, dFrom:DWORD, dTo:DWORD
  SetObject xsi
  mov xdi, [xsi].pPlain
  mov ebx, dTo
  .while ebx > dFrom
    movzx eax, CHRW ptr [xdi + 2*xbx - 2]               ;Character before
    movzx ecx, CHRW ptr [xdi + 2*xbx]                   ;Character after
    .if eax == ' ' || eax == 200Bh || eax == 2010h || eax == 2013h || eax == 2014h
      .break .if ecx != ' '
    .elseif eax == '-'
      ;Between words, but not in front of a number and not at the start of -option
      mov edx, ebx
      dec edx
      .if edx != 0
        movzx edx, CHRW ptr [xdi + 2*xdx - 2]
      .endif
      .break .if ecx > '9' && edx > ' ' && edx != '-'
    .elseif eax >= 2E80h && eax < 0D800h && eax != 3008h && eax != 300Ah && eax != 300Ch && \
            eax != 300Eh && eax != 3010h
      ;Chinese, Japanese and Korean: everywhere, but not in front of punctuation marks
      .break .if ecx > ' ' && !(ecx >= 3001h && ecx <= 3002h) && ecx != 3009h && ecx != 300Bh && \
                 ecx != 300Dh && ecx != 300Fh && ecx != 3011h && !(ecx >= 0FF01h && ecx <= 0FF1Fh)
    .elseif ecx >= 3040h && ecx < 0D800h && eax > ' ' && eax != '(' && eax != '"'
      .break
    .endif
    dec ebx
  .endw
  .if ebx <= dFrom
    xor ebx, ebx
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FindText
; Purpose:    Find a text, select it and scroll to it.
; Arguments:  Arg1: -> Text.
;             Arg2: NTVF_xxx.
; Return:     eax = TRUE if it was found.

Method NeoTextView.FindText, uses xbx xdi xsi, pText:PSTRING, dFlags:DWORD
  local dStart:DWORD, dEnd:DWORD, dLen:DWORD, dBegin:DWORD, dLimit:DWORD, dMode:DWORD, dIgnore:DWORD
  local cFind[256]:CHRW

  SetObject xsi
  .if pText == NULL || [xsi].dChars == 0
    xor eax, eax
    ExitMethod
  .endif
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    invoke StrCCopyW, addr cFind, pText, 255
  else
    invoke MultiByteToWideChar, CP_ACP, 0, pText, -1, addr cFind, 255
    mov cFind[2*255], 0
  endif
  mov dLen, $32($invoke(StrLengthW, addr cFind))
  .if eax == 0
    ExitMethod
  .endif
  m2z dIgnore
  .if !(dFlags & NTVF_MATCHCASE)
    inc dIgnore
  .endif
  OCall xsi.GetSel, addr dStart, addr dEnd
  m2z dBegin
  m2m dLimit, [xsi].dChars, eax
  mov dMode, FIND_FROMSTART
  .if dFlags & NTVF_BACK
    mov dMode, FIND_FROMEND
    m2m dLimit, dStart, eax
  .elseif dFlags & NTVF_RESTART
    m2m dBegin, dStart, eax
  .else
    m2m dBegin, dEnd, eax
  .endif
  .while TRUE
    mov ebx, -1
    mov edi, dLimit
    sub edi, dBegin
    .if edi >= dLen && SDWORD ptr edi > 0
      mov eax, dBegin
      mov xcx, [xsi].pPlain
      lea xbx, [xcx + 2*xax]
      invoke FindStringOrdinal, dMode, xbx, edi, addr cFind, dLen, dIgnore
      mov ebx, eax
    .endif
    .break .if ebx != -1 || !(dFlags & NTVF_WRAP)
    and dFlags, not NTVF_WRAP                           ;Once more, now the whole text
    m2z dBegin
    m2m dLimit, [xsi].dChars, eax
  .endw
  .if ebx == -1
    xor eax, eax
  .else
    add ebx, dBegin
    mov edi, ebx
    add edi, dLen
    OCall xsi.SetSel, ebx, edi
    OCall xsi.ShowPos, edi
    OCall xsi.ShowPos, ebx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FitColor
; Purpose:    Make a color readable: mix it with white or black until its contrast is at least 4.5.
; Arguments:  Arg1: Color of the text.
;             Arg2: Color behind it.
; Return:     eax = COLORREF.

Method NeoTextView.FitColor, uses xbx xdi xsi, TextColor:COLORREF, BackColor:COLORREF
  local dBackLight:DWORD, dTarget:DWORD, dStep:DWORD, dResult:DWORD

  ;Luminance with a gamma of 2: 0 to 65025
  SetObject xsi
  mov dStep, -1
  m2m dResult, BackColor, eax
  .while TRUE
    mov ebx, dResult
    movzx eax, bl
    imul eax, eax
    imul edi, eax, 54                                   ;Red
    movzx eax, bh
    imul eax, eax
    imul eax, eax, 183                                  ;Green
    add edi, eax
    shr ebx, 16
    movzx eax, bl
    imul eax, eax
    imul eax, eax, 19                                   ;Blue
    add edi, eax
    shr edi, 8
    add edi, 3251                                       ;+ 0.05
    .if dStep == -1
      mov dBackLight, edi
      mov dTarget, 0FFFFFFh
      .if edi > 14000                                   ;Black is easier to read here
        m2z dTarget
      .endif
      m2m dResult, TextColor, eax
    .else
      mov ecx, dBackLight
      .if edi < ecx
        xchg edi, ecx
      .endif
      add edi, edi                                      ;2*lighter >= 9*darker
      lea ecx, [8*ecx + ecx]
      .break .if edi >= ecx || dStep >= 8
      mov ebx, dStep
      inc ebx
      shl ebx, 5
      mov dResult, $32($OCall([xsi].pTheme::NeoTheme.MixColors, TextColor, dTarget, ebx))
    .endif
    inc dStep
  .endw
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FlowImage
; Purpose:    Add an image to the line.
; Arguments:  Arg1: -> NTV_ITEM.
;             Arg2: Its index.
; Return:     eax = Index of the next item.

Method NeoTextView.FlowImage, uses xbx xdi xsi, pItem:POINTER, dItem:DWORD
  local Extent:POINT

  SetObject xsi
  mov xdi, pItem
  assume xdi:ptr NTV_ITEM
  mov [xsi].Flow.dResumePos, -1
  .if [xsi].Flow.dAfterLine != FALSE
    OCall xsi.EndLine, [xdi].dStart, [xdi].pStyle, NTVK_TEXT
  .endif
  m2z Extent.x
  .if [xsi].hImages != 0
    invoke ImageList_GetIconSize, [xsi].hImages, addr Extent.x, addr Extent.y
  .endif
  OCall xsi.BeginBox, [xdi].pStyle
  mov eax, [xsi].Flow.sdX
  add eax, Extent.x
  mov ecx, [xsi].Boxes.dCount
  .if [xsi].Flow.dWrap != FALSE && SDWORD ptr eax > [xsi].Flow.sdWidth && ecx > [xsi].Flow.dFirstBox
    .if [xsi].Flow.dBreakPos != 0
      OCall xsi.Rollback
      ExitMethod
    .endif
    OCall xsi.EndLine, [xdi].dStart, [xdi].pStyle, NTVK_TEXT
    mov [xsi].Flow.dWrapped, TRUE
    OCall xsi.BeginBox, [xdi].pStyle
  .endif
  OCall xsi.AddBox, xdi, [xdi].dStart, 1, Extent.x
  assume xdi:NOTHING
  mov eax, dItem
  inc eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FlowTab
; Purpose:    Add a tab to the line.
; Arguments:  Arg1: -> NTV_ITEM.
;             Arg2: Its index.
; Return:     eax = Index of the next item.

Method NeoTextView.FlowTab, uses xbx xdi xsi, pItem:POINTER, dItem:DWORD
  local dEmpty:DWORD, sdWidth:SDWORD, pStop:POINTER, sdPos:SDWORD

  SetObject xsi
  mov xdi, pItem
  assume xdi:ptr NTV_ITEM
  mov [xsi].Flow.dResumePos, -1
  .if [xsi].Flow.dAfterLine != FALSE
    OCall xsi.EndLine, [xdi].dStart, [xdi].pStyle, NTVK_TEXT
  .endif
  m2z dEmpty
  .if [xsi].Flow.dNewLine != FALSE
    inc dEmpty
  .endif
  OCall xsi.BeginBox, [xdi].pStyle
  OCall xsi.CloseTab
  m2z pStop
  .if [xdi].sdValue == FALSE
    xor ebx, ebx
    .while ebx < [xsi].TabStops.dCount
      mov pStop, $OCall([xsi].TabStops::DataCollection.ItemAt, ebx)
      OCall xsi.Zoomed, [xax].NTV_STOP.sdPos
      mov sdPos, eax
      .break .if SDWORD ptr eax > [xsi].Flow.sdX || (eax == [xsi].Flow.sdX && dEmpty != 0)
      m2z pStop
      inc ebx
    .endw
  .endif
  mov xcx, pStop
  .if xcx == NULL
    OCall xsi.SelectStyle, 0, [xdi].pStyle
    imul eax, [xax].NTV_FONT.sdSpace, NTV_TAB_SPACES
    mov sdWidth, eax
  .elseif [xcx].NTV_STOP.dKind == NTVK_TABL
    mov eax, sdPos
    sub eax, [xsi].Flow.sdX
    mov sdWidth, eax
  .else
    m2z sdWidth
    m2m [xsi].Flow.dTabBox, [xsi].Boxes.dCount, eax
    m2m [xsi].Flow.dTabKind, [xcx].NTV_STOP.dKind, eax
    m2m [xsi].Flow.sdTabPos, sdPos, eax
  .endif
  OCall xsi.AddBox, xdi, [xdi].dStart, 1, sdWidth
  ;A tab separates words
  mov eax, [xdi].dStart
  inc eax
  mov [xsi].Flow.dBreakPos, eax
  m2m [xsi].Flow.dBreakBoxes, [xsi].Boxes.dCount, eax
  mov eax, dItem
  inc eax
  mov [xsi].Flow.dBreakItem, eax
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FlowText
; Purpose:    Add a text to the line and break it if it is too long.
; Arguments:  Arg1: -> NTV_ITEM.
;             Arg2: Its index.
; Return:     eax = Index of the next item.

Method NeoTextView.FlowText, uses xbx xdi xsi, pItem:POINTER, dItem:DWORD
  local dPos:DWORD, dEnd:DWORD, dCount:DWORD, dFit:DWORD, Extent:POINT, sdSpace:SDWORD, dCut:DWORD
  local pFont:POINTER, pText:PSTRINGW

  SetObject xsi
  mov xdi, pItem
  assume xdi:ptr NTV_ITEM
  mov eax, [xdi].dStart
  mov dPos, eax
  add eax, [xdi].dLength
  mov dEnd, eax
  .if [xsi].Flow.dResumePos != -1
    m2m dPos, [xsi].Flow.dResumePos, eax
    mov [xsi].Flow.dResumePos, -1
  .endif
  mov eax, dPos
  .if [xsi].Flow.dAfterLine != FALSE && eax < dEnd
    OCall xsi.EndLine, dPos, [xdi].pStyle, NTVK_TEXT
  .endif
  .while TRUE
    mov eax, dPos
    .break .if eax >= dEnd
    OCall xsi.BeginBox, [xdi].pStyle
    mov pFont, $OCall(xsi.SelectStyle, 0, [xdi].pStyle)
    mov ebx, dEnd
    sub ebx, dPos
    .if ebx > NTV_CHUNK
      mov ebx, NTV_CHUNK
      mov eax, dPos
      add eax, ebx
      mov xcx, [xsi].pPlain
      movzx eax, CHRW ptr [xcx + 2*xax]
      .if eax >= 0DC00h && eax < 0E000h                 ;Not between the 2 halves of a character
        dec ebx
      .endif
    .endif
    mov dCount, ebx
    mov eax, dPos
    mov xcx, [xsi].pPlain
    lea xbx, [xcx + 2*xax]                              ;xbx -> Text
    .if [xsi].Flow.dWrap == FALSE
      mov Extent.x, $32($OCall(xsi.MeasureText, [xsi].Flow.hDC, pFont, xbx, dCount, 0, NULL))
      OCall xsi.AddBox, xdi, dPos, dCount, Extent.x
      mov eax, dCount
      add dPos, eax
      .continue
    .endif

    mov eax, [xsi].Flow.sdWidth
    sub eax, [xsi].Flow.sdX
    sMax eax, 0, eax
    mov sdSpace, eax
    m2z dFit
    mov Extent.x, $32($OCall(xsi.MeasureText, [xsi].Flow.hDC, pFont, xbx, dCount, sdSpace, addr dFit))
    mov eax, dFit
    .if eax >= dCount
      ;Everything fits. Remember the last place for a line break
      OCall xsi.AddBox, xdi, dPos, dCount, Extent.x
      mov ebx, dPos
      mov eax, dCount
      add dPos, eax
      OCall xsi.FindBreak, ebx, dPos
      .if eax != 0
        mov [xsi].Flow.dBreakPos, eax
        m2m [xsi].Flow.dBreakItem, dItem, eax
        m2m [xsi].Flow.dBreakBoxes, [xsi].Boxes.dCount, eax
      .endif
      .continue
    .endif

    ;Too long: the line ends in this text or before it
    m2z dCut
    mov eax, dPos
    add eax, dFit
    mov xcx, [xsi].pPlain
    .if CHRW ptr [xcx + 2*xax] == ' '                   ;Blanks at the end of the line hang over
      .while eax < dEnd && CHRW ptr [xcx + 2*xax] == ' '
        inc eax
      .endw
      mov dCut, eax
    .else
      mov ebx, eax
      mov dCut, $32($OCall(xsi.FindBreak, dPos, ebx))
    .endif
    .if dCut == 0
      .if [xsi].Flow.dBreakPos != 0
        OCall xsi.Rollback
        ExitMethod
      .endif
      mov eax, [xsi].Boxes.dCount
      .if dFit == 0 && eax > [xsi].Flow.dFirstBox
        OCall xsi.EndLine, dPos, [xdi].pStyle, NTVK_TEXT
        mov [xsi].Flow.dWrapped, TRUE
        .continue
      .endif
      ;A word that is longer than the line
      mov eax, dFit
      .if eax == 0
        inc eax
      .endif
      add eax, dPos
      mov xcx, [xsi].pPlain
      movzx edx, CHRW ptr [xcx + 2*xax]
      .if edx >= 0DC00h && edx < 0E000h                 ;Not between the 2 halves of a character
        dec eax
        .if eax <= dPos
          add eax, 2
        .endif
      .endif
      uMin eax, dEnd, eax
      mov dCut, eax
    .endif

    mov ebx, dCut
    sub ebx, dPos
    mov eax, dPos
    mov xcx, [xsi].pPlain
    lea xax, [xcx + 2*xax]
    mov pText, xax
    mov Extent.x, $32($OCall(xsi.MeasureText, [xsi].Flow.hDC, pFont, pText, ebx, 0, NULL))
    OCall xsi.AddBox, xdi, dPos, ebx, Extent.x
    m2m dPos, dCut, eax
    .if eax == dEnd
      ;The next item begins a new line, if it is not a line break itself
      mov [xsi].Flow.dBreakPos, eax
      m2m [xsi].Flow.dBreakItem, dItem, eax
      m2m [xsi].Flow.dBreakBoxes, [xsi].Boxes.dCount, eax
    .else
      OCall xsi.EndLine, dPos, [xdi].pStyle, NTVK_TEXT
      mov [xsi].Flow.dWrapped, TRUE
    .endif
  .endw
  assume xdi:NOTHING
  mov eax, dItem
  inc eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.FlushFonts
; Purpose:    Delete the fonts of Windows. They are made again when they are needed.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.FlushFonts, uses xbx xdi xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Fonts.dCount
    mov xdi, $OCall([xsi].Fonts::DataCollection.ItemAt, ebx)
    .if [xdi].NTV_FONT.hFont != 0
      invoke DeleteObject, [xdi].NTV_FONT.hFont
      m2z [xdi].NTV_FONT.hFont
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetAccess
; Purpose:    Describe the text and its links for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoTextView.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local dCount:DWORD

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_TextControlTypeId
  m2m [xbx].dParts, [xsi].Links.dCount, eax
  mov edi, [xbx].dPart
  mov ecx, [xsi].dFocusLink
  inc ecx
  .if edi == 0
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT or NAF_NAME           ;The window text contains the markup
    mov [xbx].sdValue, ecx
    .if ecx != 0
      BitClr [xbx].dFlags, NAF_FOCUSED                  ;The link has the focus
    .endif
    .if [xbx].pName != NULL && [xsi].pPlain != NULL
      invoke StrCCopyW, [xbx].pName, [xsi].pPlain, 255
    .endif
  .else
    mov [xbx].dType, UIA_HyperlinkControlTypeId
    mov [xbx].dPatterns, NAP_INVOKE
    .if edi != ecx
      BitClr [xbx].dFlags, NAF_FOCUSED
    .endif
    dec edi
    .if edi < [xsi].Links.dCount
      OCall xsi.Update
      OCall xsi.GetLinkRect, edi, addr [xbx].Bounds
      .if [xbx].pName != NULL
        mov xdi, $OCall([xsi].Links::DataCollection.ItemAt, edi)
        mov ecx, [xdi].NTV_LINK.dEnd
        sub ecx, [xdi].NTV_LINK.dStart
        uMin ecx, 255, ecx
        add ecx, ecx
        mov dCount, ecx
        mov eax, [xdi].NTV_LINK.dStart
        mov xdx, [xsi].pPlain
        lea xdx, [xdx + 2*xax]
        mov xax, [xbx].pName
        mov CHRW ptr [xax + xcx], 0
        .if dCount != 0
          invoke MemClone, xax, xdx, dCount
        .endif
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetBoxRect
; Purpose:    Return the area of a part of a line.
; Arguments:  Arg1: Index of the line.
;             Arg2: -> NTV_BOX.
;             Arg3: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoTextView.GetBoxRect, uses xbx xdi xsi, dLine:DWORD, pBox:PNTV_BOX, pRect:PRECT
  SetObject xsi
  mov xdi, pRect
  assume xdi:ptr RECT
  OCall [xsi].Lines::DataCollection.ItemAt, dLine
  mov ecx, [xax].NTV_LINE.sdTop
  sub ecx, [xsi].dTopRow
  add ecx, [xsi].View.top
  mov [xdi].top, ecx
  add ecx, [xax].NTV_LINE.sdHeight
  mov [xdi].bottom, ecx
  mov xbx, pBox
  mov ecx, [xsi].View.left
  sub ecx, [xsi].sdLeft
  mov eax, [xbx].NTV_BOX.sdLeft
  add eax, ecx
  mov [xdi].left, eax
  add ecx, [xbx].NTV_BOX.sdRight
  mov [xdi].right, ecx
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetDefaults
; Purpose:    Read face and size of the control font.
; Arguments:  None.
; Return:     eax = TRUE if they are other ones.

Method NeoTextView.GetDefaults, uses xbx xdi xsi
  local LF:LOGFONTW

  SetObject xsi
  xor edi, edi
  OCall xsi.OnGetFont, 0, 0
  mov xdx, xax
  invoke GetObjectW, xdx, sizeof(LOGFONTW), addr LF
  .if eax != 0
    mov eax, LF.lfHeight
    .if SDWORD ptr eax < 0
      neg eax
      invoke MulDiv, eax, 1440, [xsi].dDpi
      .if eax != [xsi].dDefSize && eax != 0
        mov [xsi].dDefSize, eax
        inc edi
      .endif
    .endif
    invoke StrICompW, addr LF.lfFaceName, addr [xsi].cDefFace
    .if eax != 0
      invoke StrCCopyW, addr [xsi].cDefFace, addr LF.lfFaceName, LF_FACESIZE - 1
      inc edi
    .endif
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetExtent
; Purpose:    Return the width of the content.
; Arguments:  None.
; Return:     eax = Pixels.

Method NeoTextView.GetExtent, uses xsi
  SetObject xsi
  OCall xsi.EnsureLines
  mov eax, [xsi].Content.x
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetHeightFor
; Purpose:    Compute the size of the control for a width.
; Arguments:  Arg1: Width of the control. 0 = lines are not broken.
;             Arg2: -> POINT that receives the size or NULL.
; Return:     eax = Height of the control.

Method NeoTextView.GetHeightFor, uses xbx xdi xsi, sdWidth:SDWORD, pSize:PPOINT
  SetObject xsi
  mov edi, $32($OCall(xsi.Scale, 2*NTV_INSET))
  mov ebx, sdWidth
  .if ebx == 0
    mov ebx, 7FFFh
  .endif
  sub ebx, edi
  OCall xsi.Arrange, ebx, 0
  mov eax, [xsi].Content.x
  .if sdWidth == 0
    ;The longest line
    mov eax, [xsi].Padding.left
    add eax, [xsi].Padding.right
    OCall xsi.Zoomed, eax
    add eax, [xsi].Flow.sdMax
  .endif
  add eax, edi
  mov ebx, [xsi].Content.y
  add ebx, edi
  mov xcx, pSize
  .if xcx != NULL
    mov [xcx].POINT.x, eax
    mov [xcx].POINT.y, ebx
  .endif
  mov [xsi].sdArranged, -1                              ;The next painting needs the present width
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetIdealSize
; Purpose:    Return the size of the text without line breaks.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoTextView.GetIdealSize,, pSize:PPOINT
  SetObject xcx
  OCall xcx.GetHeightFor, 0, pSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetLinkRect
; Purpose:    Return the area around all parts of a link.
; Arguments:  Arg1: Link index.
;             Arg2: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoTextView.GetLinkRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local dLine:DWORD, dEnd:DWORD, dStop:DWORD, Rct:RECT

  SetObject xsi
  invoke MemZero, pRect, sizeof(RECT)
  mov eax, dIndex
  .if eax < [xsi].Links.dCount && [xsi].Lines.dCount != 0
    OCall [xsi].Links::DataCollection.ItemAt, eax
    m2m dEnd, [xax].NTV_LINK.dEnd, ecx
    mov dLine, $32($OCall(xsi.LineOf, [xax].NTV_LINK.dStart))
    .while TRUE
      mov eax, dLine
      .break .if eax >= [xsi].Lines.dCount
      mov xdi, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
      mov eax, [xdi].NTV_LINE.dStart
      .break .if eax >= dEnd
      mov ebx, [xdi].NTV_LINE.dFirstBox
      mov eax, ebx
      add eax, [xdi].NTV_LINE.dBoxes
      mov dStop, eax
      .while ebx < dStop
        mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
        mov xax, [xdi].NTV_BOX.pStyle
        mov eax, [xax].NTV_STYLE.dLink
        dec eax
        .if eax == dIndex
          OCall xsi.GetBoxRect, dLine, xdi, addr Rct
          invoke UnionRect, pRect, pRect, addr Rct
        .endif
        inc ebx
      .endw
      inc dLine
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetRefDC
; Purpose:    Return the device context that measures the texts. It is of the same kind as the one of
;             the canvas, so that the widths are the ones of the painted text.
; Arguments:  None.
; Return:     xax = Device context.

Method NeoTextView.GetRefDC, uses xsi
  SetObject xsi
  .if [xsi].hRefDC == 0
    mov [xsi].hRefDC, $invoke(CreateCompatibleDC, 0)
    mov [xsi].hRefBmp, $invoke(CreateBitmap, 1, 1, 1, 32, NULL)
    invoke SelectObject, [xsi].hRefDC, xax
  .endif
  mov xax, [xsi].hRefDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetRowCount
; Purpose:    Return the height of the content.
; Arguments:  None.
; Return:     eax = Pixels.

Method NeoTextView.GetRowCount, uses xsi
  SetObject xsi
  OCall xsi.EnsureLines
  mov eax, [xsi].Content.y
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetRowHeight
; Purpose:    The scrollbar counts pixels.
; Arguments:  None.
; Return:     eax = 1.

Method NeoTextView.GetRowHeight
  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetSel
; Purpose:    Return the selection.
; Arguments:  Arg1: -> First character.
;             Arg2: -> Character behind the selection.
; Return:     Nothing.

Method NeoTextView.GetSel,, pStart:PDWORD, pEnd:PDWORD
  SetObject xcx
  mov eax, [xcx].dSelAnchor
  mov edx, [xcx].dSelCaret
  .if eax > edx
    xchg eax, edx
  .endif
  mov xcx, pStart
  mov DWORD ptr [xcx], eax
  mov xcx, pEnd
  mov DWORD ptr [xcx], edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetStyleColors
; Purpose:    Return the colors of a text.
; Arguments:  Arg1: -> NTV_STYLE.
;             Arg2: Color of the line, NTVC_xxx.
;             Arg3: -> COLORREF that receives the color behind it.
; Return:     eax = COLORREF of the text.

Method NeoTextView.GetStyleColors, uses xbx xdi xsi, pStyle:PNTV_STYLE, dLineColor:DWORD, pBack:PDWORD
  local dColor:DWORD, dState:DWORD, dBack:DWORD, dFixed:DWORD

  SetObject xsi
  mov xbx, pStyle
  assume xbx:ptr NTV_STYLE
  mov xcx, [xsi].pTheme
  m2m dState, [xcx].$Obj(NeoTheme).dState, eax
  mov dBack, $32($OCall(xsi.BackIndex))
  m2z dFixed

  ;Color behind the text
  mov edi, [xbx].dBack
  .if edi == NTVC_NONE
    mov edi, dLineColor
    .if edi == NTVC_NONE
      mov edi, [xsi].dCanvas
    .endif
  .endif
  .if edi != NTVC_NONE
    inc dFixed
  .endif
  OCall xsi.ResolveColor, edi, dBack, FALSE
  mov xcx, pBack
  mov DWORD ptr [xcx], eax

  ;Text
  mov edi, NTC_TEXT
  .if [xsi].dStyle & NTVS_NOFRAME
    mov edi, NTC_WINDOWTEXT
  .endif
  .if [xsi].dCtlState & NEOS_DISABLED
    OCall xsi.GetColor, NTC_TEXT_DISABLED
  .else
    mov ecx, [xbx].dText
    mov edx, ecx
    shr edx, 24
    .if edx == NTVC_RGB shr 24 || edx == NTVC_SYSTEM shr 24
      inc dFixed
    .endif
    mov eax, [xsi].dHotPart
    .if [xbx].dLink != 0 && eax == [xbx].dLink && (ecx == NTVC_THEME + NTC_ACCENT || ecx == NTVC_NONE)
      mov ecx, NTVC_THEME + NTC_ACCENT_HOT
    .endif
    mov edx, ecx
    OCall xsi.ResolveColor, edx, edi, TRUE
    mov dColor, eax
    .if (dState & NTS_DARK) && !(dState & NTS_HIGHCONTRAST) && dFixed != 0 && !([xsi].dStyle & NTVS_OWNCOLORS)
      mov xcx, pBack
      mov eax, DWORD ptr [xcx]
      OCall xsi.FitColor, dColor, eax
      mov dColor, eax
    .endif
    mov eax, [xsi].dHotPart
    .if [xbx].dLink != 0 && eax == [xbx].dLink && [xbx].dText != NTVC_THEME + NTC_ACCENT && [xbx].dText != NTVC_NONE
      mov xcx, pBack
      mov eax, DWORD ptr [xcx]
      OCall [xsi].pTheme::NeoTheme.MixColors, dColor, eax, 72
      mov dColor, eax
    .endif
    mov eax, dColor
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.GetUnit
; Purpose:    Find the word or the paragraph around a character.
; Arguments:  Arg1: Character.
;             Arg2: 0 = nothing, 1 = word, 2 = paragraph.
;             Arg3: -> First character.
;             Arg4: -> Character behind it.
; Return:     Nothing.

Method NeoTextView.GetUnit, uses xbx xdi xsi, dPos:DWORD, dUnit:DWORD, pStart:PDWORD, pEnd:PDWORD
  SetObject xsi
  mov ebx, dPos
  mov edi, ebx
  .if dUnit == 1 && ebx < [xsi].dChars
    mov xcx, [xsi].pPlain
    movzx eax, CHRW ptr [xcx + 2*xbx]
    invoke IsCharAlphaNumericW, ax
    .if eax != FALSE
      .while ebx != 0
        mov xcx, [xsi].pPlain
        movzx eax, CHRW ptr [xcx + 2*xbx - 2]
        invoke IsCharAlphaNumericW, ax
        .break .if eax == FALSE
        dec ebx
      .endw
      .while edi < [xsi].dChars
        mov xcx, [xsi].pPlain
        movzx eax, CHRW ptr [xcx + 2*xdi]
        invoke IsCharAlphaNumericW, ax
        .break .if eax == FALSE
        inc edi
      .endw
    .else
      mov edi, $32($OCall(xsi.StepPos, ebx, FALSE, FALSE))
    .endif
  .elseif dUnit == 2
    mov xcx, [xsi].pPlain
    .if xcx != NULL
      .while ebx != 0 && CHRW ptr [xcx + 2*xbx - 2] != 10 && CHRW ptr [xcx + 2*xbx - 2] != NTV_CHAR_PARA
        dec ebx
      .endw
      .while edi < [xsi].dChars && CHRW ptr [xcx + 2*xdi] != 10 && CHRW ptr [xcx + 2*xdi] != NTV_CHAR_PARA
        inc edi
      .endw
    .endif
  .endif
  mov xcx, pStart
  mov DWORD ptr [xcx], ebx
  mov xcx, pEnd
  mov DWORD ptr [xcx], edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.HideTip
; Purpose:    Hide the tooltip.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.HideTip, uses xsi
  local Info:TOOLINFO

  SetObject xsi
  .if [xsi].pTipBox != NULL
    m2z [xsi].pTipBox
    .if [xsi].hTip != 0
      invoke MemZero, addr Info, sizeof(TOOLINFO)
      mov Info.cbSize, sizeof(TOOLINFO)
      m2m Info.hwnd, [xsi].hWnd, xax
      mov Info.uId, 1
      invoke SendMessage, [xsi].hTip, TTM_DELTOOL, 0, addr Info
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Layout
; Purpose:    Compute the area of the text and arrange the scrollbars.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.Layout, uses xsi
  SetObject xsi
  .if [xsi].Styles.dCount != 0                          ;Not before the text is parsed
    ACall xsi.Layout
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.LineAt
; Purpose:    Find the line at a place of the content.
; Arguments:  Arg1: Y position.
; Return:     eax = Index of the line. 0 above the first one.

Method NeoTextView.LineAt, uses xbx xdi xsi, sdPos:SDWORD
  local dMiddle:DWORD

  SetObject xsi
  xor ebx, ebx
  mov edi, [xsi].Lines.dCount
  .if edi != 0
    dec edi
    .while ebx < edi
      lea eax, [ebx + edi + 1]
      shr eax, 1
      mov dMiddle, eax
      OCall [xsi].Lines::DataCollection.ItemAt, eax
      mov ecx, sdPos
      .if SDWORD ptr ecx >= [xax].NTV_LINE.sdTop
        mov ebx, dMiddle
      .else
        mov edi, dMiddle
        dec edi
      .endif
    .endw
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.LineDown
; Purpose:    Find the character some pixels below or above another one.
; Arguments:  Arg1: Character.
;             Arg2: Pixels.
; Return:     eax = Character.

Method NeoTextView.LineDown, uses xbx xdi xsi, dPos:DWORD, sdWay:SDWORD
  local hDC:HDC, hPrevFont:HFONT, sdX:SDWORD, sdY:SDWORD, dLine:DWORD, dStop:DWORD

  SetObject xsi
  .if [xsi].Lines.dCount == 0
    xor eax, eax
    ExitMethod
  .endif
  mov dLine, $32($OCall(xsi.LineOf, dPos))
  mov xdi, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
  assume xdi:ptr NTV_LINE
  mov eax, [xdi].sdHeight
  shr eax, 1
  add eax, [xdi].sdTop
  mov sdY, eax
  .if sdWay == 1 || sdWay == -1                         ;The next line
    mov eax, sdWay
    add eax, dLine
    .if SDWORD ptr eax < 0
      xor eax, eax
      ExitMethod
    .elseif eax >= [xsi].Lines.dCount
      mov eax, [xsi].dChars
      ExitMethod
    .endif
    OCall [xsi].Lines::DataCollection.ItemAt, eax
    mov ecx, [xax].NTV_LINE.sdHeight
    shr ecx, 1
    add ecx, [xax].NTV_LINE.sdTop
    mov sdY, ecx
  .else
    mov eax, sdWay
    add sdY, eax
  .endif
  mov ebx, [xdi].dFirstBox
  mov eax, ebx
  add eax, [xdi].dBoxes
  mov dStop, eax
  assume xdi:NOTHING
  m2z sdX
  .if ebx < dStop
    mov hDC, $OCall(xsi.GetRefDC)
    mov hPrevFont, $invoke(GetCurrentObject, hDC, OBJ_FONT)
    .while ebx < dStop
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
      mov sdX, $32($OCall(xsi.BoxPos, hDC, xdi, dPos))
      mov eax, [xdi].NTV_BOX.dStart
      add eax, [xdi].NTV_BOX.dLength
      .break .if eax > dPos
      inc ebx
    .endw
    invoke SelectObject, hDC, hPrevFont
  .endif
  mov eax, sdX
  sub eax, [xsi].sdLeft
  add eax, [xsi].View.left
  mov edi, sdY
  sub edi, [xsi].dTopRow
  add edi, [xsi].View.top
  OCall xsi.CharAt, eax, edi, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.LineOf
; Purpose:    Find the line of a character.
; Arguments:  Arg1: Character.
; Return:     eax = Index of the line.

Method NeoTextView.LineOf, uses xbx xdi xsi, dPos:DWORD
  local dMiddle:DWORD

  SetObject xsi
  xor ebx, ebx
  mov edi, [xsi].Lines.dCount
  .if edi != 0
    dec edi
    .while ebx < edi
      lea eax, [ebx + edi + 1]
      shr eax, 1
      mov dMiddle, eax
      OCall [xsi].Lines::DataCollection.ItemAt, eax
      mov ecx, dPos
      .if ecx >= [xax].NTV_LINE.dStart
        mov ebx, dMiddle
      .else
        mov edi, dMiddle
        dec edi
      .endif
    .endw
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.MeasureFont
; Purpose:    Read the widths of the characters and check if their sum is the width of a text.
; Arguments:  Arg1: Device context, the font is selected.
;             Arg2: -> NTV_FONT.
; Return:     Nothing.

Method NeoTextView.MeasureFont, uses xbx xdi xsi, hDC:HDC, pFont:POINTER
  local Extent:POINT, sdSum:SDWORD, dWidths[NTV_WIDTHS]:DWORD, cChars[NTV_WIDTHS]:CHRW, wGlyphs[NTV_WIDTHS]:WORD

  mov xbx, pFont
  m2z [xbx].NTV_FONT.dSimple
  xor ecx, ecx
  .while ecx < NTV_WIDTHS
    lea eax, [ecx + NTV_WIDTH_FIRST]
    mov cChars[2*xcx], ax
    inc ecx
  .endw
  invoke GetCharWidth32W, hDC, NTV_WIDTH_FIRST, NTV_WIDTH_FIRST + NTV_WIDTHS - 1, addr dWidths
  .if eax != FALSE
    invoke GetGlyphIndicesW, hDC, addr cChars, NTV_WIDTHS, addr wGlyphs, GGI_MARK_NONEXISTING_GLYPHS
    .if eax == NTV_WIDTHS
      m2z sdSum
      xor ecx, ecx
      .while ecx < NTV_WIDTHS
        mov eax, dWidths[4*xcx]
        .if ecx < 95
          add sdSum, eax
        .endif
        movzx edx, cChars[2*xcx]
        ;Control characters, soft hyphen, characters of another font
        .if (edx >= 7Fh && edx < 0A0h) || edx == 0ADh || wGlyphs[2*xcx] == 0FFFFh || eax > 7FFFh
          mov eax, -1
        .endif
        mov SWORD ptr [xbx + 2*xcx].NTV_FONT.sdWidths, ax
        inc ecx
      .endw
      invoke GetTextExtentPoint32W, hDC, addr cChars, 95, addr Extent
      mov eax, Extent.x
      .if eax == sdSum
        inc [xbx].NTV_FONT.dSimple
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.MeasureText
; Purpose:    Measure a text. Windows is only asked if the widths of the characters are not enough.
; Arguments:  Arg1: Device context.
;             Arg2: -> NTV_FONT.
;             Arg3: -> Text.
;             Arg4: Number of characters.
;             Arg5: Space, only with the next argument.
;             Arg6: -> DWORD that receives the number of characters that fit, or NULL.
; Return:     eax = Width of the text, if all of it fits.

Method NeoTextView.MeasureText, uses xbx xdi xsi, hDC:HDC, pFont:POINTER, pText:PSTRINGW, dCount:DWORD, sdSpace:SDWORD, \
                                 pFit:PDWORD
  local Extent:POINT, dSimple:DWORD

  SetObject xsi
  mov xbx, pFont
  mov xdi, pText
  mov eax, [xbx].NTV_FONT.dMeasured
  .if eax != -1
    add eax, dCount
    mov [xbx].NTV_FONT.dMeasured, eax
    .if eax > NTV_WIDTH_LIMIT
      invoke SelectObject, hDC, [xbx].NTV_FONT.hFont
      OCall xsi.MeasureFont, hDC, xbx
      mov [xbx].NTV_FONT.dMeasured, -1
    .endif
  .endif
  m2m dSimple, [xbx].NTV_FONT.dSimple, eax
  xor edx, edx                                          ;Width
  .if eax != FALSE
    mov esi, dCount
    .if pFit == NULL
      mov sdSpace, 7FFFFFFFh
    .endif
    xor ecx, ecx
    .while ecx < esi
      movzx eax, CHRW ptr [xdi + 2*xcx]
      sub eax, NTV_WIDTH_FIRST
      .if eax >= NTV_WIDTHS
        m2z dSimple
        .break
      .endif
      movsx eax, SWORD ptr [xbx + 2*xax].NTV_FONT.sdWidths
      .if SDWORD ptr eax < 0
        m2z dSimple
        .break
      .endif
      add eax, edx
      .break .if SDWORD ptr eax > sdSpace
      mov edx, eax
      inc ecx
    .endw
  .endif
  .if dSimple != FALSE
    mov xax, pFit
    .if xax != NULL
      mov DWORD ptr [xax], ecx
    .endif
    mov eax, edx
  .else
    m2z Extent.x
    invoke SelectObject, hDC, [xbx].NTV_FONT.hFont
    .if pFit != NULL
      invoke GetTextExtentExPointW, hDC, xdi, dCount, sdSpace, pFit, NULL, addr Extent
    .elseif dCount != 0
      invoke GetTextExtentPoint32W, hDC, xdi, dCount, addr Extent
    .endif
    mov eax, Extent.x
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.MoveSel
; Purpose:    Move the end of the selection while the mouse is pressed. Words and paragraphs are
;             selected completely.
; Arguments:  Arg1: Character.
; Return:     Nothing.

Method NeoTextView.MoveSel, uses xsi, dPos:DWORD
  local dStart:DWORD, dEnd:DWORD

  SetObject xsi
  .if [xsi].dSelUnit == 0
    OCall xsi.SetSel, [xsi].dSelAnchor, dPos
  .else
    OCall xsi.GetUnit, dPos, [xsi].dSelUnit, addr dStart, addr dEnd
    mov eax, dStart
    .if eax < [xsi].dUnitStart
      OCall xsi.SetSel, [xsi].dUnitEnd, eax
    .else
      uMax dEnd, [xsi].dUnitEnd, eax
      OCall xsi.SetSel, [xsi].dUnitStart, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.NewText
; Purpose:    Keep a text of the markup. Equal ones are kept once if they are close to each other.
; Arguments:  Arg1: -> Characters.
;             Arg2: Number of characters.
; Return:     xax -> Zero terminated WIDE string or NULL.

Method NeoTextView.NewText, uses xbx xdi xsi, pChars:PSTRINGW, dCount:DWORD
  SetObject xsi
  mov eax, dCount
  lea eax, [2*eax + 2]
  MemAlloc eax, MEM_INIT_ZERO
  mov xdi, xax
  .if xdi != NULL
    mov eax, dCount
    add eax, eax
    invoke MemClone, xdi, pChars, eax
    mov ebx, [xsi].Texts.dCount
    .while ebx != 0
      mov eax, [xsi].Texts.dCount
      sub eax, ebx
      .break .if eax > 16
      dec ebx
      OCall [xsi].Texts::DataCollection.ItemAt, ebx
      mov xdx, xax
      invoke StrCompW, xdx, xdi
      .if eax == 0
        MemFree xdi
        OCall [xsi].Texts::DataCollection.ItemAt, ebx
        ExitMethod
      .endif
    .endw
    OCall [xsi].Texts::DataCollection.Insert, xdi
  .endif
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.NextLink
; Purpose:    Find the next link with a text.
; Arguments:  Arg1: Link index or -1 = none.
;             Arg2: TRUE = backwards.
; Return:     eax = Link index or -1.

Method NeoTextView.NextLink, uses xbx xsi, dIndex:DWORD, dBack:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if ebx == -1 && dBack != FALSE                       ;The control itself comes before its links
    mov eax, ebx
    ExitMethod
  .endif
  .while TRUE
    .if dBack != FALSE
      dec ebx
    .else
      inc ebx
    .endif
    .if ebx >= [xsi].Links.dCount                       ;Unsigned: -1 ends it too
      mov ebx, -1
      .break
    .endif
    OCall [xsi].Links::DataCollection.ItemAt, ebx
    mov ecx, [xax].NTV_LINK.dEnd
    .continue .if ecx == [xax].NTV_LINK.dStart
    ;The first one that is not above the view
    .break .if dIndex != -1 || ecx > [xsi].dAnchorPos
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnChar,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if wParam == 1 && !([xcx].dStyle & NTVS_NOSELECT)    ;Ctrl+A
    OCall xcx.SetSel, 0, -1
  .elseif wParam == 3                                   ;Ctrl+C
    OCall xcx.CopySel
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message. The parent gets NM_RCLICK first. If it
;             returns TRUE, there is no menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnContextMenu, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Rct:RECT, pBox:POINTER

  SetObject xsi
  OCall xsi.HideTip
  .if [xsi].dStyle & WS_TABSTOP
    invoke SetFocus, [xsi].hWnd
  .endif
  mov ebx, -1
  .if DWORD ptr lParam == -1                            ;Keyboard
    mov ebx, [xsi].dFocusLink
    m2m Pnt.x, [xsi].View.left, eax
    m2m Pnt.y, [xsi].View.top, eax
    .if ebx != -1
      OCall xsi.GetLinkRect, ebx, addr Rct
      m2m Pnt.x, Rct.left, eax
      m2m Pnt.y, Rct.bottom, eax
    .endif
    invoke ClientToScreen, [xsi].hWnd, addr Pnt
  .else
    PntS2Pnt Pnt, lParam
    m2m Rct.left, Pnt.x, eax
    m2m Rct.top, Pnt.y, eax
    invoke ScreenToClient, [xsi].hWnd, addr Rct
    OCall xsi.CharAt, Rct.left, Rct.top, addr pBox
    mov xax, pBox
    .if xax != NULL
      mov xax, [xax].NTV_BOX.pStyle
      mov ebx, [xax].NTV_STYLE.dLink
      dec ebx
    .endif
  .endif
  OCall xsi.SendNotify, NULL, NM_RCLICK
  .if eax == 0
    OCall xsi.ShowMenu, Pnt.x, Pnt.y, ebx               ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnCopy
; Purpose:    Event procedure for WM_COPY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTextView.OnCopy,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CopySel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Items::DataCollection.Init, xsi, 64, 256, COL_MAX_CAPACITY
  OCall [xsi].Styles::DataCollection.Init, xsi, 16, 64, COL_MAX_CAPACITY
  OCall [xsi].StyleStack::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  OCall [xsi].Fonts::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  OCall [xsi].Texts::DataCollection.Init, xsi, 8, 64, COL_MAX_CAPACITY
  OCall [xsi].Links::DataCollection.Init, xsi, 8, 64, COL_MAX_CAPACITY
  OCall [xsi].Lines::DataCollection.Init, xsi, 64, 1024, COL_MAX_CAPACITY
  OCall [xsi].Boxes::DataCollection.Init, xsi, 128, 4096, COL_MAX_CAPACITY
  OCall [xsi].PaintList::DataCollection.Init, xsi, 4, 16, COL_MAX_CAPACITY
  OCall [xsi].TabStops::DataCollection.Init, xsi, 4, 8, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
  OCall xsi.GetDefaults
  mov xax, lParam
  OCall xsi.SetMarkup, [xax].CREATESTRUCT.lpszName
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hTip != 0
    invoke DestroyWindow, [xsi].hTip
    m2z [xsi].hTip
    m2z [xsi].pTipBox
  .endif
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FlushFonts
  mov [xsi].sdArranged, -1
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.GetDefaults
  .if eax != FALSE                                      ;Rounding of the font size
    OCall xsi.Parse
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnFind
; Purpose:    Event procedure for NTVM_FIND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the text was found.

Method NeoTextView.OnFind,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FindText, lParam, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGesture
; Purpose:    Event procedure for WM_GESTURE message. Two fingers change the zoom.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result.

Method NeoTextView.OnGesture, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Info:GESTUREINFO

  SetObject xsi
  invoke MemZero, addr Info, sizeof(GESTUREINFO)
  mov Info.cbSize, sizeof(GESTUREINFO)
  invoke GetGestureInfo, lParam, addr Info
  .if eax != FALSE && Info.dwID == GID_ZOOM
    mov ebx, DWORD ptr Info.ullArguments                ;Distance of the fingers
    .if Info.dwFlags & GF_BEGIN
      mov [xsi].dZoomDist, ebx
      m2m [xsi].dZoomStart, [xsi].dZoom, eax
    .elseif [xsi].dZoomDist != 0
      invoke MulDiv, [xsi].dZoomStart, ebx, [xsi].dZoomDist
      mov ebx, eax
      invoke CloseGestureInfoHandle, lParam
      OCall xsi.SetZoom, ebx                            ;Last call, it can destroy the object
      xor eax, eax
      ExitMethod
    .endif
    invoke CloseGestureInfoHandle, lParam
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_GESTURE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGestureNotify
; Purpose:    Event procedure for WM_GESTURENOTIFY message. Without zoom the finger works like the
;             mouse from the first moment.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result.

Method NeoTextView.OnGestureNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  local GC[5]:GESTURECONFIG

  SetObject xsi
  mov eax, [xsi].dOptions
  or eax, [xsi].dStyle
  .if eax & NTVS_ZOOMABLE
    invoke MemZero, addr GC, sizeof(GC)
    mov GC[0].dwID, GID_ZOOM
    mov GC[0].dwWant, GC_ZOOM
    mov GC[1*sizeof(GESTURECONFIG)].dwID, GID_PAN
    mov GC[1*sizeof(GESTURECONFIG)].dwBlock, GC_PAN
    mov GC[2*sizeof(GESTURECONFIG)].dwID, GID_ROTATE
    mov GC[2*sizeof(GESTURECONFIG)].dwBlock, GC_ROTATE
    mov GC[3*sizeof(GESTURECONFIG)].dwID, GID_TWOFINGERTAP
    mov GC[3*sizeof(GESTURECONFIG)].dwBlock, GC_TWOFINGERTAP
    mov GC[4*sizeof(GESTURECONFIG)].dwID, GID_PRESSANDTAP
    mov GC[4*sizeof(GESTURECONFIG)].dwBlock, GC_PRESSANDTAP
    invoke SetGestureConfig, [xsi].hWnd, 0, 5, addr GC, sizeof(GESTURECONFIG)
    OCall xsi.DefProc, WM_GESTURENOTIFY, wParam, lParam
  .else
    ACall xsi.OnGestureNotify, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Tab goes to the next link first.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoTextView.OnGetDlgCode, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edi, DLGC_WANTARROWS or DLGC_WANTCHARS
  mov xbx, lParam
  .if xbx != NULL && [xbx].MSG.message == WM_KEYDOWN
    .if [xbx].MSG.wParam == VK_TAB
      invoke GetKeyState, VK_SHIFT
      and eax, 8000h
      OCall xsi.NextLink, [xsi].dFocusLink, eax
      .if eax != -1
        or edi, DLGC_WANTMESSAGE
      .endif
    .elseif [xbx].MSG.wParam == VK_RETURN && [xsi].dFocusLink != -1
      or edi, DLGC_WANTMESSAGE
    .endif
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetIdeal
; Purpose:    Event procedure for NTVM_GETIDEAL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height.

Method NeoTextView.OnGetIdeal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetHeightFor, DWORD ptr wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetPlain
; Purpose:    Event procedure for NTVM_GETPLAIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters of the whole text.

Method NeoTextView.OnGetPlain, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if lParam != 0 && DWORD ptr wParam != 0
    mov xcx, lParam
    mov CHRW ptr [xcx], 0
    .if [xsi].pPlain != NULL && DWORD ptr wParam > 1
      mov eax, DWORD ptr wParam
      dec eax
      invoke StrCCopyW, lParam, [xsi].pPlain, eax
    .endif
  .endif
  mov eax, [xsi].dChars
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetSel
; Purpose:    Event procedure for EM_GETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Start and end in 16 bits each, -1 if they are larger.

Method NeoTextView.OnGetSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dStart:DWORD, dEnd:DWORD

  SetObject xsi
  OCall xsi.GetSel, addr dStart, addr dEnd
  mov xcx, wParam
  .if xcx != NULL
    m2m DWORD ptr [xcx], dStart, eax
  .endif
  mov xcx, lParam
  .if xcx != NULL
    m2m DWORD ptr [xcx], dEnd, eax
  .endif
  mov eax, -1
  mov ecx, dEnd
  .if ecx <= 0FFFFh
    mov eax, ecx
    shl eax, 16
    or eax, dStart
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetText
; Purpose:    Event procedure for WM_GETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoTextView.OnGetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx
  .if DWORD ptr wParam != 0
    mov xcx, lParam
    mov CHR ptr [xcx], 0
    .if [xsi].dMarkupLen != 0
      mov ebx, DWORD ptr wParam
      dec ebx
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        uMin ebx, [xsi].dMarkupLen, ebx
        .if ebx != 0
          invoke StrCCopyW, lParam, [xsi].pMarkup, ebx
        .endif
      else
        .if ebx != 0
          invoke WideCharToMultiByte, CP_ACP, 0, [xsi].pMarkup, [xsi].dMarkupLen, lParam, ebx, NULL, NULL
          .if eax != 0                                  ;0 = the buffer is full
            mov ebx, eax
          .endif
          mov xcx, lParam
          mov CHR ptr [xcx + xbx], 0
        .endif
      endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetTextLen
; Purpose:    Event procedure for WM_GETTEXTLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoTextView.OnGetTextLen, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dMarkupLen
  if TARGET_STR_TYPE ne STR_TYPE_WIDE
    .if eax != 0
      invoke WideCharToMultiByte, CP_ACP, 0, [xsi].pMarkup, [xsi].dMarkupLen, NULL, 0, NULL, NULL
    .endif
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnGetZoom
; Purpose:    Event procedure for NTVM_GETZOOM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoTextView.OnGetZoom,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, wParam
  .if xdx != NULL
    m2m DWORD ptr [xdx], [xcx].dZoom, eax
  .endif
  mov xdx, lParam
  .if xdx != NULL
    mov DWORD ptr [xdx], 100
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dShift:DWORD, dCtrl:DWORD, dLine:DWORD, sdPage:SDWORD

  SetObject xsi
  .if [xsi].dByMouse != FALSE
    m2z [xsi].dByMouse
    OCall xsi.Invalidate
  .endif
  OCall xsi.HideTip
  OCall xsi.GetModifiers
  mov ecx, eax
  and ecx, NVK_SHIFT
  mov dShift, ecx
  and eax, NVK_CONTROL
  mov dCtrl, eax
  mov eax, [xsi].View.bottom
  sub eax, [xsi].View.top
  mov ecx, [xsi].sdLineStep
  .if SDWORD ptr ecx < eax
    sub eax, ecx                                        ;One line stays visible
  .endif
  mov sdPage, eax
  mov edi, DWORD ptr wParam

  .if edi == VK_TAB
    OCall xsi.NextLink, [xsi].dFocusLink, dShift
    .if eax != -1
      OCall xsi.SetFocusLink, eax
    .endif
  .elseif (edi == VK_RETURN || edi == VK_SPACE) && [xsi].dFocusLink != -1
    OCall xsi.OpenLink, [xsi].dFocusLink, edi           ;Last call, it can destroy the object
  .elseif edi == VK_INSERT && dCtrl != 0
    OCall xsi.CopySel
  .elseif dCtrl != 0 && (edi == VK_ADD || edi == VK_OEM_PLUS || edi == VK_SUBTRACT || edi == VK_OEM_MINUS || \
                         edi == '0' || edi == VK_NUMPAD0)
    mov eax, [xsi].dOptions
    or eax, [xsi].dStyle
    .if eax & NTVS_ZOOMABLE
      mov eax, 100
      .if edi == VK_ADD || edi == VK_OEM_PLUS
        mov eax, [xsi].dZoom
        add eax, 10
      .elseif edi == VK_SUBTRACT || edi == VK_OEM_MINUS
        mov eax, [xsi].dZoom
        sub eax, 10
      .endif
      OCall xsi.SetZoom, eax                            ;Last call, it can destroy the object
    .endif
  .elseif dShift != 0 && edi != VK_SPACE && !([xsi].dStyle & NTVS_NOSELECT)
    ;Select. Without a selection it starts at the top of the view
    OCall xsi.Update
    mov ebx, [xsi].dSelCaret
    .if ebx == [xsi].dSelAnchor
      mov eax, [xsi].dAnchorPos
      .if ebx < eax
        mov ebx, eax
      .endif
      mov [xsi].dSelAnchor, ebx
      mov [xsi].dSelCaret, ebx
    .endif
    .if edi == VK_LEFT
      OCall xsi.StepPos, ebx, TRUE, dCtrl
    .elseif edi == VK_RIGHT
      OCall xsi.StepPos, ebx, FALSE, dCtrl
    .elseif edi == VK_UP
      OCall xsi.LineDown, ebx, -1
    .elseif edi == VK_DOWN
      OCall xsi.LineDown, ebx, 1
    .elseif edi == VK_PRIOR
      mov eax, sdPage
      neg eax
      OCall xsi.LineDown, ebx, eax
    .elseif edi == VK_NEXT
      OCall xsi.LineDown, ebx, sdPage
    .elseif edi == VK_HOME || edi == VK_END
      .if dCtrl != 0 || [xsi].Lines.dCount == 0
        xor eax, eax
        .if edi == VK_END
          mov eax, [xsi].dChars
        .endif
      .else
        mov dLine, $32($OCall(xsi.LineOf, ebx))
        OCall [xsi].Lines::DataCollection.ItemAt, eax
        .if edi == VK_HOME
          mov eax, [xax].NTV_LINE.dStart
        .else
          mov ebx, [xax].NTV_LINE.dEnd
          mov eax, dLine
          inc eax
          .if eax < [xsi].Lines.dCount && ebx != 0
            dec ebx                                     ;Before the line break
          .endif
          mov eax, ebx
        .endif
      .endif
    .else
      xor eax, eax
      ExitMethod
    .endif
    mov ebx, eax
    OCall xsi.SetSel, [xsi].dSelAnchor, ebx
    OCall xsi.ShowPos, ebx
  .elseif edi == VK_UP || edi == VK_DOWN || edi == VK_PRIOR || edi == VK_NEXT || edi == VK_SPACE
    mov eax, [xsi].sdLineStep
    .if edi == VK_PRIOR || edi == VK_NEXT || edi == VK_SPACE
      mov eax, sdPage
    .endif
    .if edi == VK_UP || edi == VK_PRIOR || (edi == VK_SPACE && dShift != 0)
      neg eax
    .endif
    add eax, [xsi].dTopRow
    OCall xsi.SetTopRow, eax
  .elseif edi == VK_LEFT || edi == VK_RIGHT
    mov ebx, $32($OCall(xsi.Scale, 40))
    .if edi == VK_LEFT
      neg ebx
    .endif
    add ebx, [xsi].sdLeft
    OCall xsi.SetLeft, ebx
  .elseif edi == VK_HOME
    OCall xsi.SetTopRow, 0
    OCall xsi.SetLeft, 0
  .elseif edi == VK_END
    OCall xsi.SetTopRow, 7FFFFFFFh
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnMouseLeave
; Purpose:    Event procedure for WM_MOUSELEAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnMouseLeave, wParam, lParam
  OCall xsi.UpdateTip, -1, -1                           ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  ACall xsi.OnMouseMove, wParam, lParam
  .if [xsi].dPressedPart == NEO_PART_NONE && !([xsi].dCtlState & NEOS_DISABLED)
    OCall xsi.IsTouchInput
    .if eax == FALSE
      PntS2Pnt Pnt, lParam
      OCall xsi.UpdateTip, Pnt.x, Pnt.y                 ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message. With Ctrl it changes the zoom.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dLines:DWORD

  SetObject xsi
  mov eax, [xsi].dOptions
  or eax, [xsi].dStyle
  .if (DWORD ptr wParam & MK_CONTROL) && (eax & NTVS_ZOOMABLE)
    mov eax, DWORD ptr wParam
    mov ecx, 10
    .if SDWORD ptr eax < 0
      mov ecx, -10
    .endif
    mov eax, [xsi].dZoom
    add eax, ecx
    OCall xsi.SetZoom, eax                              ;Last call, it can destroy the object
  .else
    ;The base object counts in rows, here a row is a pixel
    mov dLines, 3
    invoke SystemParametersInfo, SPI_GETWHEELSCROLLLINES, 0, addr dLines, 0
    mov eax, dLines
    .if eax > 100                                       ;WHEEL_PAGESCROLL
      mov eax, [xsi].View.bottom
      sub eax, [xsi].View.top
    .else
      imul eax, [xsi].sdLineStep
    .endif
    mov [xsi].dWheelRows, eax
    ACall xsi.OnMouseWheel, wParam, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnNeoAccess
; Purpose:    Event procedure for WM_NEO_ACCESS message, sent by NeoAccess. Only the links are parts.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = NAR_xxx.

Method NeoTextView.OnNeoAccess, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnNeoAccess, wParam, lParam                 ;It can destroy the object
  .if wParam == NAX_PARTAT
    mov xcx, lParam
    .if [xcx].POINT.x == NTV_PART_TEXT
      m2z [xcx].POINT.x
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message. Hand over a link, beam over text.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoTextView.OnSetCursor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, pBox:POINTER

  SetObject xsi
  movzx eax, lParam.DOUBLEWORD.LoWrd
  mov xcx, wParam
  .if eax == HTCLIENT && xcx == [xsi].hWnd && !([xsi].dCtlState & NEOS_DISABLED)
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    mov xbx, IDC_ARROW
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if eax == NTV_PART_TEXT
      OCall xsi.CharAt, Pnt.x, Pnt.y, addr pBox
      .if pBox != NULL && !([xsi].dStyle & NTVS_NOSELECT)
        mov xbx, IDC_IBEAM
      .endif
    .elseif eax != NEO_PART_NONE
      mov xbx, IDC_HAND
    .endif
    invoke LoadCursor, 0, xbx
    invoke SetCursor, xax
    mov eax, TRUE
  .else
    OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. With the Tab key the control itself is the
;             first stop.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  invoke GetKeyState, VK_TAB
  .if SWORD ptr ax < 0
    m2z [xsi].dByMouse
    OCall xsi.SetFocusLink, -1
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message. It is the font of the text without markup.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.GetDefaults
  .if eax != FALSE
    OCall xsi.Parse
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetImages
; Purpose:    Event procedure for NTVM_SETIMAGES message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list.

Method NeoTextView.OnSetImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hImages
  m2m [xsi].hImages, lParam, xax
  mov [xsi].sdArranged, -1
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetSel
; Purpose:    Event procedure for EM_SETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoTextView.OnSetSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetSel, DWORD ptr wParam, DWORD ptr lParam
  OCall xsi.ShowPos, [xsi].dSelCaret
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoTextView.OnSetText, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetMarkup, PSTRING ptr lParam
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnSetZoom
; Purpose:    Event procedure for NTVM_SETZOOM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoTextView.OnSetZoom, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, 100
  .if DWORD ptr lParam != 0
    invoke MulDiv, DWORD ptr wParam, 100, DWORD ptr lParam
  .endif
  OCall xsi.SetZoom, eax                                ;Last call, it can destroy the object
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnThemeChanged
; Purpose:    Event procedure for WM_THEMECHANGED message. The font can be a new one.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnThemeChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnThemeChanged, wParam, lParam
  OCall xsi.GetDefaults
  .if eax != FALSE
    OCall xsi.Parse
    OCall xsi.Changed
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The mouse is outside while it selects: scroll.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NTV_TIMER_ID
    .if [xsi].dPressedPart != NTV_PART_TEXT
      invoke KillTimer, [xsi].hWnd, NTV_TIMER_ID
    .else
      ;The farther away, the faster
      mov eax, [xsi].MousePos.y
      sub eax, [xsi].View.top
      .if SDWORD ptr eax >= 0
        mov eax, [xsi].MousePos.y
        sub eax, [xsi].View.bottom
        sMax eax, 0, eax
      .endif
      .if eax != 0
        sar eax, 1
        add eax, [xsi].dTopRow
        OCall xsi.SetTopRow, eax
      .endif
      mov eax, [xsi].MousePos.x
      sub eax, [xsi].View.left
      .if SDWORD ptr eax >= 0
        mov eax, [xsi].MousePos.x
        sub eax, [xsi].View.right
        sMax eax, 0, eax
      .endif
      .if eax != 0
        sar eax, 1
        add eax, [xsi].sdLeft
        OCall xsi.SetLeft, eax
      .endif
      OCall xsi.CharAt, [xsi].MousePos.x, [xsi].MousePos.y, NULL
      OCall xsi.MoveSel, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnUpdateText
; Purpose:    Event procedure for NTVM_UPDATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnUpdateText, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Parse
  OCall xsi.Changed
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL message. The arrows of the scrollbar move by a line.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTextView.OnVScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == SB_LINEUP || eax == SB_LINEDOWN
    mov ecx, [xsi].sdLineStep
    .if eax == SB_LINEUP
      neg ecx
    .endif
    add ecx, [xsi].dTopRow
    mov eax, ecx
    OCall xsi.SetTopRow, eax
  .else
    ACall xsi.OnVScroll, wParam, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.OpenLink
; Purpose:    Tell the parent that a link was opened.
; Arguments:  Arg1: Link index.
;             Arg2: Key or 0 = mouse.
; Return:     Nothing.

Method NeoTextView.OpenLink, uses xdi xsi, dIndex:DWORD, dKey:DWORD
  local Info:NTV_NOTIFY

  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Links.dCount
    mov xdi, $OCall([xsi].Links::DataCollection.ItemAt, eax)
    invoke MemZero, addr Info, sizeof(NTV_NOTIFY)
    m2m Info.dID, [xdi].NTV_LINK.dID, eax
    m2m Info.pLink, [xdi].NTV_LINK.pUrl, xax
    m2m Info.dKey, dKey, eax
    m2m Info.dIndex, dIndex, eax
    OCall xsi.GetLinkRect, dIndex, addr Info.Area
    OCall xsi.SendNotify, addr Info, NTVN_CLICK         ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Paint
; Purpose:    Paint the control. Without a frame the text is directly on the window.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoTextView.Paint, uses xbx xsi, pRect:PRECT
  local dBack:DWORD, hPrevFont:HFONT

  SetObject xsi
  mov dBack, $32($OCall(xsi.BackIndex))
  .if [xsi].dCanvas != NTVC_NONE
    OCall xsi.ResolveColor, [xsi].dCanvas, dBack, FALSE
    mov [xsi].dClrBack, eax
  .else
    mov [xsi].dClrBack, NEO_CLR_DEFAULT
  .endif
  .if !([xsi].dStyle & NTVS_NOFRAME)
    ACall xsi.Paint, pRect
  .else
    OCall xsi.PaintFocus, pRect
    .if [xsi].dClrBack != NEO_CLR_DEFAULT
      OCall xsi.FillBox, pRect, 0, [xsi].dClrBack
    .elseif [xsi].dCtlState & NEOS_FOCUSED
      ;Only the ring stays
      .if !([xsi].dCtlState & NEOS_HIDEFOCUS)
        OCall xsi.GetColor, [xsi].dBackColor
        OCall xsi.FillBox, addr [xsi].View, 0, eax
      .endif
    .endif
    OCall [xsi].Canvas::PixelCanvas.PushClip, addr [xsi].View
    .if eax != FALSE
      m2z [xsi].Canvas.Clip.Origin.x
      m2z [xsi].Canvas.Clip.Origin.y
      invoke SaveDC, [xsi].Canvas.hDC
      invoke IntersectClipRect, [xsi].Canvas.hDC, [xsi].View.left, [xsi].View.top, \
                                [xsi].View.right, [xsi].View.bottom
      invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
      OCall xsi.PaintRows
      invoke RestoreDC, [xsi].Canvas.hDC, -1
      invoke GdiFlush
      OCall [xsi].Canvas::PixelCanvas.PopClip
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PaintBacks
; Purpose:    Paint everything behind the text: colors, lines, focus mark and selection.
; Arguments:  Arg1: First line.
;             Arg2: Line behind the last one.
; Return:     Nothing.

Method NeoTextView.PaintBacks, uses xbx xdi xsi, dFirst:DWORD, dLast:DWORD
  local dLine:DWORD, dStop:DWORD, dBox:DWORD, Rct:RECT, Part:RECT, sdOffX:SDWORD, sdOffY:SDWORD
  local dState:DWORD, dSelStart:DWORD, dSelEnd:DWORD, dSelColor:DWORD, dBack:DWORD, dPixel:DWORD
  local dLineEnd:DWORD, dBoxColor:DWORD, hDC:HDC, dColor:DWORD

  SetObject xsi
  m2m hDC, [xsi].Canvas.hDC, xax
  mov eax, [xsi].View.left
  sub eax, [xsi].sdLeft
  mov sdOffX, eax
  mov eax, [xsi].View.top
  sub eax, [xsi].dTopRow
  mov sdOffY, eax
  mov xcx, [xsi].pTheme
  m2m dState, [xcx].$Obj(NeoTheme).dState, eax
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.GetSel, addr dSelStart, addr dSelEnd
  mov eax, NTC_SELECTION
  .if [xsi].dCtlState & NEOS_FOCUSED
    mov eax, NTC_ACCENT
  .endif
  mov dSelColor, $32($OCall(xsi.GetColor, eax))
  mov dBack, $32($OCall(xsi.BackIndex))

  m2m dLine, dFirst, eax
  .while TRUE
    mov eax, dLine
    .break .if eax >= dLast
    mov xbx, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
    assume xbx:ptr NTV_LINE
    mov eax, [xbx].sdTop
    add eax, sdOffY
    mov Rct.top, eax
    add eax, [xbx].sdHeight
    mov Rct.bottom, eax
    m2m dBoxColor, [xbx].dBoxColor, eax
    .if eax != NTVC_NONE && !(dState & NTS_HIGHCONTRAST)
      ;The whole line between the paddings
      mov edi, $32($OCall(xsi.Zoomed, [xsi].Padding.left))
      add eax, sdOffX
      mov Rct.left, eax
      OCall xsi.Zoomed, [xsi].Padding.right
      neg eax
      add eax, [xsi].Content.x
      add eax, sdOffX
      .if [xsi].Fixed.x == 0 && SDWORD ptr eax < [xsi].View.right
        mov eax, [xsi].View.right
        sub eax, edi
      .endif
      mov Rct.right, eax
      OCall xsi.ResolveColor, dBoxColor, dBack, FALSE
      OCall xsi.FillBox, addr Rct, 0, eax
    .endif
    m2m dLineEnd, [xbx].dEnd, eax
    mov eax, [xbx].dFirstBox
    mov dBox, eax
    add eax, [xbx].dBoxes
    mov dStop, eax

    .while TRUE
      mov eax, dBox
      .break .if eax >= dStop
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, eax)
      assume xdi:ptr NTV_BOX
      mov eax, sdOffX
      mov ecx, eax
      add eax, [xdi].sdLeft
      mov Rct.left, eax
      add ecx, [xdi].sdRight
      sub ecx, [xdi].sdHidden
      mov Rct.right, ecx
      mov xcx, [xdi].pStyle
      mov edx, [xdi].dLength
      sub edx, [xdi].dHidden
      .if [xdi].dKind == NTVK_LINE
        CloneRect Part, Rct, xax
        mov eax, Rct.bottom
        sub eax, Rct.top
        sar eax, 1
        add eax, Rct.top
        mov Part.top, eax
        add eax, dPixel
        mov Part.bottom, eax
        mov xax, [xdi].pStyle
        OCall xsi.ResolveColor, [xax].NTV_STYLE.dText, NTC_BORDER, TRUE
        OCall xsi.FillBox, addr Part, 0, eax
      .elseif edx != 0
        .if [xcx].NTV_STYLE.dBack != NTVC_NONE && !(dState & NTS_HIGHCONTRAST) && [xdi].dKind != NTVK_IMAGE
          mov xax, xcx
          OCall xsi.ResolveColor, [xax].NTV_STYLE.dBack, dBack, FALSE
          OCall xsi.FillBox, addr Rct, 0, eax
          mov xcx, [xdi].pStyle
        .endif
        ;Focus mark of a link
        mov eax, [xcx].NTV_STYLE.dLink
        dec eax
        mov edx, [xsi].dCtlState
        and edx, NEOS_FOCUSED or NEOS_HIDEFOCUS
        .if eax == [xsi].dFocusLink && eax != -1 && edx == NEOS_FOCUSED && [xsi].dByMouse == FALSE
          CloneRect Part, Rct, xax
          mov eax, dPixel
          add eax, eax
          sub Part.left, eax
          add Part.right, eax
          OCall xsi.GetFocusColor
          OCall xsi.FillBox, addr Part, 3, eax
          mov eax, dPixel
          add Part.left, eax
          add Part.top, eax
          sub Part.right, eax
          sub Part.bottom, eax
          OCall xsi.GetStyleColors, [xdi].pStyle, dBoxColor, addr dColor
          OCall xsi.FillBox, addr Part, 2, dColor
        .endif
        ;Selection
        mov eax, [xdi].dStart
        mov ecx, eax
        add ecx, [xdi].dLength
        .if eax < dSelEnd && ecx > dSelStart && [xdi].dKind != NTVK_TEXT ;Text: PaintTexts
          mov Part.left, $32($OCall(xsi.BoxPos, hDC, xdi, dSelStart))
          OCall xsi.BoxPos, hDC, xdi, dSelEnd
          add eax, sdOffX
          mov Part.right, eax
          mov eax, sdOffX
          add Part.left, eax
          m2m Part.top, Rct.top, eax
          m2m Part.bottom, Rct.bottom, eax
          OCall xsi.FillBox, addr Part, 0, dSelColor
        .endif
      .endif
      assume xdi:NOTHING
      inc dBox
    .endw

    ;Selected line break
    mov eax, dLineEnd
    .if eax != 0 && eax <= dSelEnd && eax > dSelStart
      mov xcx, [xsi].pPlain
      movzx ecx, CHRW ptr [xcx + 2*xax - 2]
      .if ecx == 10 || ecx == NTV_CHAR_PARA
        mov eax, [xbx].sdRight
        add eax, sdOffX
        mov Rct.left, eax
        add eax, dPixel
        add eax, dPixel
        add eax, dPixel
        add eax, dPixel
        mov Rct.right, eax
        OCall xsi.FillBox, addr Rct, 0, dSelColor
      .endif
    .endif
    assume xbx:NOTHING
    inc dLine
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PaintRows
; Purpose:    Paint the visible lines.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.PaintRows, uses xbx xdi xsi
  local sdBottom:SDWORD, hPrevFont:HFONT

  SetObject xsi
  .if [xsi].Lines.dCount != 0
    mov hPrevFont, $invoke(GetCurrentObject, [xsi].Canvas.hDC, OBJ_FONT)
    mov ebx, $32($OCall(xsi.LineAt, [xsi].dTopRow))
    mov edi, ebx
    mov eax, [xsi].View.bottom
    sub eax, [xsi].View.top
    add eax, [xsi].dTopRow
    mov sdBottom, eax
    .while edi < [xsi].Lines.dCount
      OCall [xsi].Lines::DataCollection.ItemAt, edi
      mov eax, [xax].NTV_LINE.sdTop
      .break .if SDWORD ptr eax >= sdBottom
      inc edi
    .endw
    OCall xsi.PaintBacks, ebx, edi
    OCall xsi.Painters, NTVK_DRAW
    OCall xsi.PaintTexts, ebx, edi
    OCall xsi.Painters, NTVK_COVER
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PaintTexts
; Purpose:    Paint texts and images.
; Arguments:  Arg1: First line.
;             Arg2: Line behind the last one.
; Return:     Nothing.

Method NeoTextView.PaintTexts, uses xbx xdi xsi, dFirst:DWORD, dLast:DWORD
  local dLine:DWORD, dStop:DWORD, dBox:DWORD, sdX:SDWORD, sdY:SDWORD, sdOffX:SDWORD, sdOffY:SDWORD
  local dSelStart:DWORD, dSelEnd:DWORD, dSelColor:DWORD, hDC:HDC, pText:PSTRINGW, dBack:DWORD
  local dBoxColor:DWORD, Clip:RECT, dWay:DWORD, sdBase:SDWORD, Rct:RECT, dFlags:DWORD, dCount:DWORD, pLine:POINTER

  SetObject xsi
  m2m hDC, [xsi].Canvas.hDC, xax
  mov eax, [xsi].View.left
  sub eax, [xsi].sdLeft
  mov sdOffX, eax
  mov eax, [xsi].View.top
  sub eax, [xsi].dTopRow
  mov sdOffY, eax
  OCall xsi.GetSel, addr dSelStart, addr dSelEnd
  mov eax, NTC_TEXT_PRESSED
  .if [xsi].dCtlState & NEOS_FOCUSED
    mov eax, NTC_ACCENT_TEXT
  .endif
  mov dSelColor, $32($OCall(xsi.GetColor, eax))
  m2m dLine, dFirst, eax
  .while TRUE
    mov eax, dLine
    .break .if eax >= dLast
    mov xbx, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
    mov pLine, xbx
    assume xbx:ptr NTV_LINE
    m2m dBoxColor, [xbx].dBoxColor, eax
    mov eax, [xbx].dFirstBox
    mov dBox, eax
    add eax, [xbx].dBoxes
    mov dStop, eax
    .while TRUE
      mov eax, dBox
      .break .if eax >= dStop
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, eax)
      assume xdi:ptr NTV_BOX
      .if [xdi].dKind == NTVK_IMAGE
        OCall xsi.GetBoxRect, dLine, xdi, addr Rct
        mov dFlags, ILD_TRANSPARENT
        mov eax, [xdi].dStart
        .if eax >= dSelStart && eax < dSelEnd
          mov dFlags, ILD_TRANSPARENT or ILD_SELECTED
        .endif
        OCall xsi.PaintImage, [xsi].hImages, [xdi].sdValue, addr Rct, dFlags
      .elseif [xdi].dKind == NTVK_TEXT
        mov eax, sdOffX
        mov ecx, eax
        add ecx, [xdi].sdRight
        add eax, [xdi].sdLeft
        mov sdX, eax
        .if SDWORD ptr ecx > [xsi].View.left && SDWORD ptr eax < [xsi].View.right
          OCall xsi.GetStyleColors, [xdi].pStyle, dBoxColor, addr dBack
          invoke SetTextColor, hDC, eax
          OCall xsi.SelectStyle, hDC, [xdi].pStyle
          mov ecx, [xbx].sdTop
          add ecx, sdOffY
          add ecx, [xbx].sdAscent
          mov sdBase, ecx
          sub ecx, [xax].NTV_FONT.sdAscent
          mov edx, [xax].NTV_FONT.sdAscent
          mov xax, [xdi].pStyle
          .if [xax].NTV_STYLE.dFlags & NTVT_SUP
            sar edx, 1
            sub ecx, edx
          .elseif [xax].NTV_STYLE.dFlags & NTVT_SUB
            sar edx, 2
            add ecx, edx
          .endif
          mov sdY, ecx
          mov eax, [xdi].dStart
          mov xcx, [xsi].pPlain
          lea xax, [xcx + 2*xax]
          mov pText, xax
          mov ebx, [xdi].dLength
          sub ebx, [xdi].dHidden
          invoke TextOutW, hDC, sdX, sdY, pText, ebx
          mov dCount, ebx
          mov xbx, pLine
          ;The selected part once more
          mov eax, [xdi].dStart
          mov ecx, eax
          add ecx, [xdi].dLength
          .if eax < dSelEnd && ecx > dSelStart
            mov Clip.left, $32($OCall(xsi.BoxPos, hDC, xdi, dSelStart))
            OCall xsi.BoxPos, hDC, xdi, dSelEnd
            add eax, sdOffX
            mov Clip.right, eax
            mov eax, sdOffX
            add Clip.left, eax
            mov eax, [xbx].sdTop
            add eax, sdOffY
            mov Clip.top, eax
            add eax, [xbx].sdHeight
            mov Clip.bottom, eax
            invoke GdiFlush
            mov eax, NTC_SELECTION
            .if [xsi].dCtlState & NEOS_FOCUSED
              mov eax, NTC_ACCENT
            .endif
            OCall xsi.GetColor, eax
            OCall xsi.FillBox, addr Clip, 0, eax
            invoke SetTextColor, hDC, dSelColor
            invoke ExtTextOutW, hDC, sdX, sdY, ETO_CLIPPED, addr Clip, pText, dCount, NULL
          .endif
        .endif
      .endif
      assume xdi:NOTHING
      inc dBox
    .endw
    assume xbx:NOTHING
    inc dLine
  .endw
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Painters
; Purpose:    Let the parent paint.
; Arguments:  Arg1: NTVK_DRAW or NTVK_COVER.
; Return:     Nothing.

Method NeoTextView.Painters, uses xbx xdi xsi, dKind:DWORD
  local dIndex:DWORD, Info:NTV_DRAW

  SetObject xsi
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].PaintList.dCount
    mov xbx, $OCall([xsi].PaintList::DataCollection.ItemAt, eax)
    mov eax, [xbx].NTV_PAINTER.dKind
    .if eax == dKind
      invoke MemZero, addr Info, sizeof(NTV_DRAW)
      .if eax == NTVK_COVER
        inc Info.dCover
      .endif
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, [xbx].NTV_PAINTER.dBox)
      m2m Info.dID, [xdi].NTV_BOX.sdValue, eax
      mov eax, [xdi].NTV_BOX.sdLeft
      add eax, [xsi].View.left
      sub eax, [xsi].sdLeft
      mov Info.Position.x, eax
      mov xbx, $OCall([xsi].Lines::DataCollection.ItemAt, [xbx].NTV_PAINTER.dLine)
      m2m Info.dLineHeight, [xbx].NTV_LINE.sdHeight, eax
      mov eax, [xbx].NTV_LINE.sdTop
      add eax, [xsi].View.top
      sub eax, [xsi].dTopRow
      mov Info.Position.y, eax
      m2m Info.Extent.x, [xsi].Content.x, eax
      m2m Info.Extent.y, [xsi].Content.y, eax
      mov Info.Padding.left, $32($OCall(xsi.Zoomed, [xsi].Padding.left))
      mov Info.Padding.top, $32($OCall(xsi.Zoomed, [xsi].Padding.top))
      mov Info.Padding.right, $32($OCall(xsi.Zoomed, [xsi].Padding.right))
      mov Info.Padding.bottom, $32($OCall(xsi.Zoomed, [xsi].Padding.bottom))
      m2m Info.dZoom, [xsi].dZoom, eax
      m2m Info.dDpi, [xsi].dDpi, eax
      mov Info.dTextColor, $32($OCall(xsi.GetStyleColors, [xdi].NTV_BOX.pStyle, [xbx].NTV_LINE.dBoxColor, \
                                      addr Info.dBackColor))
      m2m Info.hDC, [xsi].Canvas.hDC, xax
      OCall xsi.SelectStyle, Info.hDC, [xdi].NTV_BOX.pStyle
      invoke GdiFlush
      invoke SaveDC, Info.hDC
      OCall xsi.SendNotify, addr Info, NTVN_DRAW
      invoke RestoreDC, [xsi].Canvas.hDC, -1
      invoke GdiFlush
    .endif
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Parse
; Purpose:    Split the markup into items, styles and plain text.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.Parse, uses xbx xdi xsi
  local pRun:PSTRINGW

  SetObject xsi
  OCall xsi.Reset
  ;Style without markup
  invoke MemZero, addr [xsi].Cur, sizeof(NTV_STYLE)
  m2m [xsi].Cur.dSize, [xsi].dDefSize, eax
  lea xax, [xsi].cDefFace
  mov [xsi].Cur.pFace, xax
  mov eax, NTVC_NONE
  mov [xsi].Cur.dText, eax
  mov [xsi].Cur.dBack, eax
  mov [xsi].Cur.dBox, eax
  OCall xsi.UseStyle

  mov xbx, [xsi].pMarkup
  .if xbx != NULL
    .while TRUE
      movzx eax, CHRW ptr [xbx]
      .break .if eax == 0
      .if (eax == '[' || eax == '{') && !([xsi].dStyle & NTVS_PLAIN)
        movzx ecx, CHRW ptr [xbx + 2]
        .if ecx == eax                                  ;[[ or {{
          OCall xsi.AddChars, xbx, 1
          add xbx, 4
        .else
          mov edi, eax
          OCall xsi.ParseGroup, xbx, edi, FALSE
          .if xax != NULL                               ;No error
            OCall xsi.ParseGroup, xbx, edi, TRUE
            mov xbx, xax
          .else
            OCall xsi.AddChars, xbx, 1
            add xbx, 2
          .endif
        .endif
      .elseif eax == 13 || eax == 10
        .if eax == 13 && CHRW ptr [xbx + 2] == 10
          add xbx, 2
        .endif
        add xbx, 2
        OCall xsi.AddItem, NTVK_BREAK, 0, 10
      .elseif eax == 9
        add xbx, 2
        OCall xsi.AddItem, NTVK_TAB, TRUE, 9
      .else
        mov pRun, xbx
        .repeat
          add xbx, 2
          movzx eax, CHRW ptr [xbx]
          .break .if eax == 0 || eax == '[' || eax == '{' || eax == 13 || eax == 10 || eax == 9
        .until FALSE
        mov xdi, xbx
        sub xdi, pRun
        shr edi, 1
        OCall xsi.AddChars, pRun, edi
      .endif
    .endw
  .endif
  OCall [xsi].StyleStack::DataCollection.DisposeAll
  ;Selection of an older text
  mov eax, [xsi].dChars
  .if [xsi].dSelAnchor > eax
    mov [xsi].dSelAnchor, eax
  .endif
  .if [xsi].dSelCaret > eax
    mov [xsi].dSelCaret, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ParseEntry
; Purpose:    Read an identifier and its value.
; Arguments:  Arg1: -> Markup.
;             Arg2: -> Table of the identifiers.
;             Arg3: -> NTV_ENTRY.
; Return:     xax -> Markup behind the value and the blanks after it. NULL = error.

Method NeoTextView.ParseEntry, uses xbx xdi xsi, pText:PSTRINGW, pTable:POINTER, pEntry:POINTER
  local cName[20]:CHRW, dCount:DWORD, dQuote:DWORD, dDigits:DWORD

  mov xdi, pEntry
  assume xdi:ptr NTV_ENTRY
  invoke MemZero, xdi, sizeof(NTV_ENTRY)
  mov xbx, pText

  ;Name
  m2z dCount
  .while TRUE
    movzx eax, CHRW ptr [xbx]
    .if !((eax >= 'a' && eax <= 'z') || (eax >= 'A' && eax <= 'Z') || eax == '.' || eax == '^' || eax == '~')
      .break
    .endif
    mov ecx, dCount
    .if ecx >= 18
      xor eax, eax
      ExitMethod
    .endif
    mov cName[2*xcx], ax
    inc dCount
    add xbx, 2
  .endw
  mov ecx, dCount
  mov cName[2*xcx], 0
  .if ecx == 0
    ;Only a character: {#41}
    lea xax, NtvCommandTags
    .if CHRW ptr [xbx] != '#' || xax != pTable
      xor eax, eax
      ExitMethod
    .endif
    mov [xdi].dTag, NTVG_CHAR
  .else
    mov xsi, pTable
    .while [xsi].NTV_TAG.pName != NULL
      invoke StrICompW, addr cName, [xsi].NTV_TAG.pName
      .break .if eax == 0
      add xsi, sizeof(NTV_TAG)
    .endw
    .if [xsi].NTV_TAG.pName == NULL
      xor eax, eax
      ExitMethod
    .endif
    m2m [xdi].dTag, [xsi].NTV_TAG.dTag, eax
  .endif

  ;Value
  .while CHRW ptr [xbx] == ' '
    add xbx, 2
  .endw
  movzx eax, CHRW ptr [xbx]
  m2z dDigits
  .if eax == '#'
    mov [xdi].dType, NTVV_HEX
    .while TRUE
      add xbx, 2
      movzx eax, CHRW ptr [xbx]
      .if eax >= '0' && eax <= '9'
        sub eax, '0'
      .elseif eax >= 'A' && eax <= 'F'
        sub eax, 'A' - 10
      .elseif eax >= 'a' && eax <= 'f'
        sub eax, 'a' - 10
      .else
        .break
      .endif
      shl [xdi].dValue, 4
      or [xdi].dValue, eax
      inc dDigits
    .endw
    .if dDigits == 0 || dDigits > 8
      xor eax, eax
      ExitMethod
    .endif
  .elseif eax == "'" || eax == '"'
    mov dQuote, eax
    mov [xdi].dType, NTVV_TEXT
    add xbx, 2
    mov [xdi].pText, xbx
    .while TRUE
      movzx eax, CHRW ptr [xbx]
      .if eax == 0                                      ;No end
        ExitMethod
      .endif
      add xbx, 2
      .break .if eax == dQuote
      inc [xdi].dLength
    .endw
  .elseif eax == '$'
    mov [xdi].dType, NTVV_THEME
    m2z dCount
    .while TRUE
      add xbx, 2
      movzx eax, CHRW ptr [xbx]
      .break .if !((eax >= 'a' && eax <= 'z') || (eax >= 'A' && eax <= 'Z'))
      mov ecx, dCount
      .if ecx < 18
        mov cName[2*xcx], ax
        inc dCount
      .endif
    .endw
    mov ecx, dCount
    mov cName[2*xcx], 0
    lea xsi, NtvColorNames
    .while [xsi].NTV_TAG.pName != NULL
      invoke StrICompW, addr cName, [xsi].NTV_TAG.pName
      .break .if eax == 0
      add xsi, sizeof(NTV_TAG)
    .endw
    .if [xsi].NTV_TAG.pName == NULL
      xor eax, eax
      ExitMethod
    .endif
    m2m [xdi].dValue, [xsi].NTV_TAG.dTag, eax
  .elseif (eax >= '0' && eax <= '9') || eax == '@' || eax == '+' || eax == '-'
    mov [xdi].dType, NTVV_DEC
    .if eax < '0' || eax == '@'
      .if eax == '@'
        mov [xdi].dType, NTVV_SYSTEM
      .elseif eax == '+'
        mov [xdi].sdSign, 1
      .else
        mov [xdi].sdSign, -1
      .endif
      add xbx, 2
      .while CHRW ptr [xbx] == ' '
        add xbx, 2
      .endw
    .endif
    .while TRUE
      movzx eax, CHRW ptr [xbx]
      .break .if eax < '0' || eax > '9'
      sub eax, '0'
      imul ecx, [xdi].dValue, 10
      add eax, ecx
      mov [xdi].dValue, eax
      add xbx, 2
      inc dDigits
    .endw
    .if dDigits == 0 || dDigits > 9
      xor eax, eax
      ExitMethod
    .endif
  .endif
  .while CHRW ptr [xbx] == ' '
    add xbx, 2
  .endw
  assume xdi:NOTHING
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ParseGroup
; Purpose:    Read the identifiers in a pair of brackets.
; Arguments:  Arg1: -> Opening bracket.
;             Arg2: The bracket.
;             Arg3: FALSE = only check, TRUE = execute.
; Return:     xax -> Markup behind the closing bracket. NULL = error.

Method NeoTextView.ParseGroup, uses xbx xdi xsi, pText:PSTRINGW, dBracket:DWORD, dApply:DWORD
  local Entry:NTV_ENTRY, pTable:POINTER, dClose:DWORD, dCount:DWORD

  SetObject xsi
  lea xax, NtvStyleTags
  mov ecx, ']'
  .if dBracket == '{'
    lea xax, NtvCommandTags
    mov ecx, '}'
  .endif
  mov pTable, xax
  mov dClose, ecx
  m2z dCount
  mov xbx, pText
  add xbx, 2
  .while TRUE
    .while CHRW ptr [xbx] == ' '
      add xbx, 2
    .endw
    mov xbx, $OCall(xsi.ParseEntry, xbx, pTable, addr Entry)
    .break .if xbx == NULL
    .if dApply != FALSE
      .if dBracket == '{'
        OCall xsi.ApplyCommand, addr Entry
      .elseif Entry.dTag == NTVG_POP
        OCall xsi.PopStyle
      .else
        .if dCount == 0
          OCall xsi.PushStyle
        .endif
        inc dCount
        OCall xsi.ApplyStyle, addr Entry
      .endif
    .endif
    movzx eax, CHRW ptr [xbx]
    add xbx, 2
    .if eax == dClose
      .break
    .elseif eax != ','
      xor ebx, ebx
      .break
    .endif
  .endw
  .if dCount != 0
    OCall xsi.UseStyle
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PartAt
; Purpose:    Find the link at a position. A finger does not have to hit it exactly.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position.
; Return:     eax = Link index + 1, NTV_PART_TEXT or NEO_PART_NONE.

Method NeoTextView.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT, pBox:POINTER, sdWay:SDWORD

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  invoke IsPntInRect, addr Pnt, addr [xsi].View
  .if eax == FALSE
    mov eax, NEO_PART_NONE
    ExitMethod
  .endif
  m2z sdWay
  .if [xsi].Links.dCount != 0
    OCall xsi.IsTouchInput
    .if eax != FALSE
      mov sdWay, $32($OCall(xsi.Scale, 10))
    .endif
    xor ebx, ebx
    .repeat
      mov eax, sdX
      mov edi, sdY
      .if ebx == 1
        sub edi, sdWay
      .elseif ebx == 2
        add edi, sdWay
      .elseif ebx == 3
        sub eax, sdWay
      .elseif ebx == 4
        add eax, sdWay
      .endif
      mov Pnt.x, eax
      OCall xsi.CharAt, Pnt.x, edi, addr pBox
      mov xdi, pBox
      .if xdi != NULL
        mov xdi, [xdi].NTV_BOX.pStyle
        mov eax, [xdi].NTV_STYLE.dLink
        .if eax != 0
          ExitMethod
        .endif
      .endif
      inc ebx
    .until ebx > 4 || sdWay == 0
  .endif
  mov eax, NTV_PART_TEXT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PartCancel
; Purpose:    The capture was lost.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.PartCancel
  SetObject xcx
  invoke KillTimer, [xcx].hWnd, NTV_TIMER_ID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PartDrag
; Purpose:    The mouse moves while it is pressed: select, or scroll with the finger.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position.
; Return:     Nothing.

Method NeoTextView.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2m [xsi].MousePos.x, sdX, eax
  m2m [xsi].MousePos.y, sdY, eax
  OCall xsi.IsTouchInput
  .if eax != FALSE
    OCall xsi.PanMove, sdX, sdY
  .elseif [xsi].dPressedPart == NTV_PART_TEXT && !([xsi].dStyle & NTVS_NOSELECT)
    OCall xsi.CharAt, sdX, sdY, NULL
    OCall xsi.MoveSel, eax
    ;Outside of the text it scrolls, also if the mouse doesn't move
    invoke IsPntInRect, addr [xsi].MousePos, addr [xsi].View
    .if eax == FALSE
      invoke SetTimer, [xsi].hWnd, NTV_TIMER_ID, NTV_TIMER, NULL
    .else
      invoke KillTimer, [xsi].hWnd, NTV_TIMER_ID
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PartPress
; Purpose:    A link or the text was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position.
; Return:     Nothing.

Method NeoTextView.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local dStart:DWORD, dEnd:DWORD

  SetObject xsi
  OCall xsi.HideTip
  OCall xsi.PanStart, sdX, sdY
  mov [xsi].dByMouse, TRUE                              ;No focus mark
  mov eax, dPart
  .if eax != NTV_PART_TEXT
    dec eax
    OCall xsi.SetFocusLink, eax
    ExitMethod
  .endif
  OCall xsi.SetFocusLink, -1
  OCall xsi.IsTouchInput
  .if eax == FALSE && !([xsi].dStyle & NTVS_NOSELECT)
    ;Count the clicks at the same place
    mov ebx, $32($invoke(GetMessageTime))
    mov edi, ebx
    sub edi, [xsi].dDownTime
    mov [xsi].dDownTime, ebx
    invoke GetDoubleClickTime
    .if edi > eax
      m2z [xsi].dClicks
    .endif
    mov eax, sdX
    sub eax, [xsi].DownPos.x
    mov ecx, sdY
    sub ecx, [xsi].DownPos.y
    .if SDWORD ptr eax > 4 || SDWORD ptr eax < -4 || SDWORD ptr ecx > 4 || SDWORD ptr ecx < -4
      m2z [xsi].dClicks
    .endif
    m2m [xsi].DownPos.x, sdX, eax
    m2m [xsi].DownPos.y, sdY, eax
    .if [xsi].dClicks >= 3
      m2z [xsi].dClicks
    .endif
    m2m [xsi].dSelUnit, [xsi].dClicks, eax
    inc [xsi].dClicks

    mov ebx, $32($OCall(xsi.CharAt, sdX, sdY, NULL))
    OCall xsi.GetModifiers
    .if eax & NVK_SHIFT
      m2z [xsi].dSelUnit
      OCall xsi.SetSel, [xsi].dSelAnchor, ebx
    .else
      OCall xsi.GetUnit, ebx, [xsi].dSelUnit, addr dStart, addr dEnd
      m2m [xsi].dUnitStart, dStart, eax
      m2m [xsi].dUnitEnd, dEnd, eax
      OCall xsi.SetSel, dStart, dEnd
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PartRelease
; Purpose:    A link was clicked if the mouse is still over it.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = inside of the part.
; Return:     Nothing.

Method NeoTextView.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NTV_TIMER_ID
  .if dInside != FALSE && dPart != NTV_PART_TEXT && [xsi].dPanning == FALSE
    mov eax, dPart
    dec eax
    OCall xsi.OpenLink, eax, 0                          ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PlaceLines
; Purpose:    Align the lines and move them behind the paddings.
; Arguments:  Arg1: Height of both paddings.
; Return:     Nothing.

Method NeoTextView.PlaceLines, uses xbx xdi xsi, sdPadY:SDWORD
  local sdWidth:SDWORD, sdPadLeft:SDWORD, sdPadTop:SDWORD, sdPadX:SDWORD, dLine:DWORD, dBox:DWORD, dEnd:DWORD
  local sdShift:SDWORD

  SetObject xsi
  mov sdPadLeft, $32($OCall(xsi.Zoomed, [xsi].Padding.left))
  mov sdPadTop, $32($OCall(xsi.Zoomed, [xsi].Padding.top))
  mov eax, [xsi].Padding.left
  add eax, [xsi].Padding.right
  mov sdPadX, $32($OCall(xsi.Zoomed, eax))
  sMax [xsi].Flow.sdMax, [xsi].Flow.sdWidth, eax
  mov sdWidth, eax
  .if [xsi].Fixed.x != 0
    mov eax, [xsi].Flow.sdWidth
  .elseif [xsi].Flow.dWrap == FALSE
    mov eax, [xsi].Flow.sdMax                           ;The scrollbar needs the real size
  .endif
  add eax, sdPadX
  mov [xsi].Content.x, eax
  .if [xsi].Fixed.y != 0
    OCall xsi.Zoomed, [xsi].Fixed.y
  .else
    mov eax, [xsi].Flow.sdY
    add eax, sdPadY
  .endif
  mov [xsi].Content.y, eax

  m2z dLine
  .while TRUE
    mov eax, dLine
    .break .if eax >= [xsi].Lines.dCount
    mov xbx, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
    assume xbx:ptr NTV_LINE
    mov eax, sdPadTop
    add [xbx].sdTop, eax
    xor ecx, ecx
    .if [xbx].dAlign != NTVA_LEFT
      mov ecx, sdWidth
      sub ecx, [xbx].sdRight
      .if [xbx].dAlign == NTVA_CENTER
        sar ecx, 1
      .endif
      sMax ecx, 0, ecx
    .endif
    add ecx, sdPadLeft
    mov sdShift, ecx
    add [xbx].sdRight, ecx
    mov eax, [xbx].dFirstBox
    mov dBox, eax
    add eax, [xbx].dBoxes
    mov dEnd, eax
    .while TRUE
      mov eax, dBox
      .break .if eax >= dEnd
      mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, eax)
      assume xdi:ptr NTV_BOX
      mov eax, [xdi].dKind
      .if eax == NTVK_LINE                              ;From the indent to the right side
        mov eax, sdPadLeft
        add [xdi].sdLeft, eax
        add eax, sdWidth
        mov [xdi].sdRight, eax
      .else
        mov ecx, sdShift
        add [xdi].sdLeft, ecx
        add [xdi].sdRight, ecx
        .if eax == NTVK_DRAW || eax == NTVK_COVER
          MemAlloc sizeof(NTV_PAINTER)
          .if xax != NULL
            m2m [xax].NTV_PAINTER.dKind, [xdi].dKind, ecx
            m2m [xax].NTV_PAINTER.dLine, dLine, ecx
            m2m [xax].NTV_PAINTER.dBox, dBox, ecx
            OCall [xsi].PaintList::DataCollection.Insert, xax
          .endif
        .endif
      .endif
      assume xdi:NOTHING
      inc dBox
    .endw
    assume xbx:NOTHING
    inc dLine
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PopStyle
; Purpose:    Return to the style before.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.PopStyle, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].StyleStack.dCount
  .if ebx != 0
    dec ebx
    OCall [xsi].StyleStack::DataCollection.ItemAt, ebx
    invoke MemClone, addr [xsi].Cur, xax, sizeof(NTV_STYLE)
    OCall [xsi].StyleStack::DataCollection.DisposeAt, ebx
    OCall xsi.UseStyle
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.PushStyle
; Purpose:    Keep the present style until [~].
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.PushStyle, uses xbx xsi
  SetObject xsi
  MemAlloc sizeof(NTV_STYLE)
  .if xax != NULL
    mov xbx, xax
    invoke MemClone, xbx, addr [xsi].Cur, sizeof(NTV_STYLE)
    OCall [xsi].StyleStack::DataCollection.Insert, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Reset
; Purpose:    Delete everything that was made from the markup.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.Reset, uses xsi
  SetObject xsi
  OCall xsi.HideTip
  OCall [xsi].PaintList::DataCollection.DisposeAll
  OCall [xsi].Lines::DataCollection.DisposeAll
  OCall [xsi].Boxes::DataCollection.DisposeAll
  OCall [xsi].Items::DataCollection.DisposeAll
  OCall [xsi].StyleStack::DataCollection.DisposeAll
  OCall [xsi].Styles::DataCollection.DisposeAll
  OCall [xsi].Links::DataCollection.DisposeAll
  OCall [xsi].TabStops::DataCollection.DisposeAll
  OCall xsi.FlushFonts
  OCall [xsi].Fonts::DataCollection.DisposeAll
  OCall [xsi].Texts::DataCollection.DisposeAll
  .if [xsi].pPlain != NULL
    MemFree [xsi].pPlain
    m2z [xsi].pPlain
  .endif
  m2z [xsi].dChars
  m2z [xsi].dPlainSize
  m2z [xsi].dOptions
  mov [xsi].dCanvas, NTVC_NONE
  m2z [xsi].Fixed.x
  m2z [xsi].Fixed.y
  mov eax, NTV_PADDING
  .if [xsi].dStyle & NTVS_NOFRAME
    xor eax, eax
  .endif
  mov [xsi].Padding.left, eax
  mov [xsi].Padding.top, eax
  mov [xsi].Padding.right, eax
  mov [xsi].Padding.bottom, eax
  mov [xsi].sdArranged, -1
  mov [xsi].dFocusLink, -1
  m2z [xsi].dHotLink
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ResolveColor
; Purpose:    Convert a color of the markup for the present theme.
; Arguments:  Arg1: NTVC_xxx.
;             Arg2: NTC_xxx that is used if there is none and in high contrast.
;             Arg3: TRUE = for text and lines, FALSE = behind text.
; Return:     eax = COLORREF.

Method NeoTextView.ResolveColor, uses xbx xsi, dColor:DWORD, dDefault:DWORD, dStrong:DWORD
  SetObject xsi
  mov ebx, dColor
  mov ecx, ebx
  and ecx, 0FF000000h
  mov xdx, [xsi].pTheme
  .if ecx == NTVC_NONE || ([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST && (ecx != NTVC_THEME || dStrong == FALSE))
    OCall xsi.GetColor, dDefault
  .elseif ecx == NTVC_THEME
    and ebx, 0FFFFFFh
    .if ebx == NTC_TEXT && [xsi].dStyle & NTVS_NOFRAME
      mov ebx, NTC_WINDOWTEXT
    .endif
    OCall xsi.GetColor, ebx
  .elseif ecx == NTVC_KIND
    and ebx, 0FFFFFFh
    OCall [xsi].pTheme::NeoTheme.GetMessageColor, ebx, dStrong
  .elseif ecx == NTVC_SYSTEM
    and ebx, 0FFFFFFh
    ;The common ones have a color in the theme
    mov eax, -1
    .if ebx == COLOR_WINDOWTEXT || ebx == COLOR_BTNTEXT || ebx == COLOR_INFOTEXT
      mov eax, NTC_TEXT
      .if [xsi].dStyle & NTVS_NOFRAME
        mov eax, NTC_WINDOWTEXT
      .endif
    .elseif ebx == COLOR_WINDOW
      OCall xsi.BackIndex
    .elseif ebx == COLOR_BTNFACE
      mov eax, NTC_WINDOW
    .elseif ebx == COLOR_HOTLIGHT || ebx == COLOR_HIGHLIGHT
      mov eax, NTC_ACCENT
    .elseif ebx == COLOR_HIGHLIGHTTEXT
      mov eax, NTC_ACCENT_TEXT
    .elseif ebx == COLOR_GRAYTEXT
      mov eax, NTC_TEXT_DISABLED
    .endif
    .if eax == -1
      invoke GetSysColor, ebx
    .else
      OCall xsi.GetColor, eax
    .endif
  .else
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Rollback
; Purpose:    End the line at the last place for a line break. Everything behind it comes again.
; Arguments:  None.
; Return:     eax = Index of the next item.

Method NeoTextView.Rollback, uses xbx xdi xsi
  local dBreak:DWORD, pFont:POINTER, pText:PSTRINGW

  SetObject xsi
  m2m dBreak, [xsi].Flow.dBreakPos, eax
  .while TRUE
    mov ebx, [xsi].Boxes.dCount
    .break .if ebx <= [xsi].Flow.dBreakBoxes
    dec ebx
    OCall [xsi].Boxes::DataCollection.DisposeAt, ebx
  .endw
  mov eax, [xsi].Flow.dTabBox
  .if eax >= [xsi].Boxes.dCount
    mov [xsi].Flow.dTabBox, -1
  .endif
  dec ebx
  mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
  assume xdi:ptr NTV_BOX
  mov eax, dBreak
  sub eax, [xdi].dStart
  .if [xdi].dKind == NTVK_TEXT && eax < [xdi].dLength
    mov [xdi].dLength, eax
    mov ebx, eax
    mov pFont, $OCall(xsi.SelectStyle, 0, [xdi].pStyle)
    mov eax, [xdi].dStart
    mov xcx, [xsi].pPlain
    lea xax, [xcx + 2*xax]
    mov pText, xax
    OCall xsi.MeasureText, [xsi].Flow.hDC, pFont, pText, ebx, 0, NULL
    add eax, [xdi].sdLeft
    mov [xdi].sdRight, eax
  .endif
  m2m [xsi].Flow.sdX, [xdi].sdRight, eax
  mov ebx, [xsi].Flow.dBreakItem
  OCall xsi.EndLine, dBreak, [xdi].pStyle, NTVK_TEXT
  assume xdi:NOTHING
  mov [xsi].Flow.dWrapped, TRUE
  m2m [xsi].Flow.dResumePos, dBreak, eax
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.SelectStyle
; Purpose:    Select the font of a style. It is made if it doesn't exist.
; Arguments:  Arg1: Device context. 0 = only make the font.
;             Arg2: -> NTV_STYLE.
; Return:     xax -> NTV_FONT.

Method NeoTextView.SelectStyle, uses xbx xsi, hDC:HDC, pStyle:PNTV_STYLE
  local LF:LOGFONTW, TM:TEXTMETRICW, Extent:POINT

  SetObject xsi
  mov xbx, pStyle
  mov xbx, [xbx].NTV_STYLE.pFont
  assume xbx:ptr NTV_FONT
  .if [xbx].hFont == 0
    .if hDC == 0
      mov hDC, $OCall(xsi.GetRefDC)
    .endif
    invoke MemZero, addr LF, sizeof(LOGFONTW)
    mov eax, [xsi].dDpi
    imul eax, [xsi].dZoom
    invoke MulDiv, [xbx].dSize, eax, 144000             ;1/20 point, percent
    .if eax == 0
      inc eax
    .endif
    neg eax
    mov LF.lfHeight, eax
    mov LF.lfWeight, FW_NORMAL
    .if [xbx].dFlags & NTVT_BOLD
      mov LF.lfWeight, FW_BOLD
    .endif
    .if [xbx].dFlags & NTVT_ITALIC
      mov LF.lfItalic, TRUE
    .endif
    .if [xbx].dFlags & NTVT_UNDERLINE
      mov LF.lfUnderline, TRUE
    .endif
    .if [xbx].dFlags & NTVT_STRIKEOUT
      mov LF.lfStrikeOut, TRUE
    .endif
    mov LF.lfCharSet, DEFAULT_CHARSET
    mov LF.lfQuality, CLEARTYPE_QUALITY
    invoke StrCCopyW, addr LF.lfFaceName, [xbx].pFace, LF_FACESIZE - 1
    mov [xbx].hFont, $invoke(CreateFontIndirectW, addr LF)
    invoke SelectObject, hDC, xax
    invoke GetTextMetricsW, hDC, addr TM
    m2m [xbx].sdAscent, TM.tmAscent, eax
    m2m [xbx].sdDescent, TM.tmDescent, eax
    m2m [xbx].sdLeading, TM.tmExternalLeading, eax
    invoke GetTextExtentPoint32W, hDC, $OfsCStrW(" "), 1, addr Extent
    m2m [xbx].sdSpace, Extent.x, eax
    m2z [xbx].dSimple                                   ;The widths are only read for long texts
    m2z [xbx].dMeasured
  .elseif hDC != 0
    invoke SelectObject, hDC, [xbx].hFont
  .endif
  assume xbx:NOTHING
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.SetFocusLink
; Purpose:    Move the keyboard focus to a link.
; Arguments:  Arg1: Link index or -1 = to the control.
; Return:     Nothing.

Method NeoTextView.SetFocusLink, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if ebx != [xsi].dFocusLink
    mov [xsi].dFocusLink, ebx
    OCall xsi.Invalidate
    .if ebx < [xsi].Links.dCount
      .if [xsi].dByMouse == FALSE
        OCall [xsi].Links::DataCollection.ItemAt, ebx
        OCall xsi.ShowPos, [xax].NTV_LINK.dStart
      .endif
      .if [xsi].dCtlState & NEOS_FOCUSED
        inc ebx
        invoke NotifyWinEvent, EVENT_OBJECT_FOCUS, [xsi].hWnd, OBJID_CLIENT, ebx
        DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, TRUE
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.SetMarkup
; Purpose:    Set the text.
; Arguments:  Arg1: -> Markup or NULL.
; Return:     Nothing.

Method NeoTextView.SetMarkup, uses xbx xdi xsi, pText:PSTRING
  SetObject xsi
  ;The new text can be a part of the old one
  xor ebx, ebx
  xor edi, edi
  .if pText != NULL
    mov ebx, $32($invoke(StrLength, pText))
    lea eax, [2*ebx + 2]
    MemAlloc eax, MEM_INIT_ZERO
    mov xdi, xax
    .if xdi != NULL
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        lea eax, [2*ebx]
        invoke MemClone, xdi, pText, eax
      else
        invoke MultiByteToWideChar, CP_ACP, 0, pText, ebx, xdi, ebx
        mov ebx, eax
      endif
    .else
      xor ebx, ebx
    .endif
  .endif
  .if [xsi].pMarkup != NULL
    MemFree [xsi].pMarkup
  .endif
  mov [xsi].pMarkup, xdi
  mov [xsi].dMarkupLen, ebx
  m2z [xsi].dSelAnchor
  m2z [xsi].dSelCaret
  m2z [xsi].dAnchorPos
  m2z [xsi].sdAnchorOff
  m2z [xsi].dAnchorTop
  m2z [xsi].dTopRow
  m2z [xsi].sdLeft
  OCall xsi.Parse
  OCall xsi.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.SetSel
; Purpose:    Set the selection.
; Arguments:  Arg1: Fixed end.
;             Arg2: Moving end. -1 = end of the text.
; Return:     Nothing.

Method NeoTextView.SetSel, uses xsi, dAnchor:DWORD, dCaret:DWORD
  SetObject xsi
  uMin dAnchor, [xsi].dChars, eax
  uMin dCaret, [xsi].dChars, edx
  .if eax != [xsi].dSelAnchor || edx != [xsi].dSelCaret
    mov [xsi].dSelAnchor, eax
    mov [xsi].dSelCaret, edx
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.SetTopRow
; Purpose:    Scroll. The first visible character is kept for a later arrangement of the lines.
; Arguments:  Arg1: Y position of the content. The value is limited.
; Return:     Nothing.

Method NeoTextView.SetTopRow, uses xbx xsi, sdRow:SDWORD
  SetObject xsi
  ACall xsi.SetTopRow, sdRow
  mov ebx, [xsi].dTopRow
  .if ebx != [xsi].dAnchorTop && [xsi].sdArranged != -1
    mov [xsi].dAnchorTop, ebx
    m2z [xsi].dAnchorPos
    m2z [xsi].sdAnchorOff
    .if ebx != 0
      OCall xsi.LineAt, ebx
      OCall [xsi].Lines::DataCollection.ItemAt, eax
      m2m [xsi].dAnchorPos, [xax].NTV_LINE.dStart, ecx
      sub ebx, [xax].NTV_LINE.sdTop
      mov [xsi].sdAnchorOff, ebx
    .endif
    OCall xsi.HideTip
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.SetZoom
; Purpose:    Set the size of everything.
; Arguments:  Arg1: Percent, 50 to 500.
; Return:     Nothing.

Method NeoTextView.SetZoom, uses xsi, dPercent:DWORD
  local Info:NTV_NOTIFY

  SetObject xsi
  mov eax, dPercent
  .if SDWORD ptr eax < NTV_ZOOM_MIN
    mov eax, NTV_ZOOM_MIN
  .elseif eax > NTV_ZOOM_MAX
    mov eax, NTV_ZOOM_MAX
  .endif
  .if eax != [xsi].dZoom
    mov [xsi].dZoom, eax
    OCall xsi.FlushFonts
    mov [xsi].sdArranged, -1
    OCall xsi.Changed
    invoke MemZero, addr Info, sizeof(NTV_NOTIFY)
    m2m Info.dID, [xsi].dZoom, eax
    OCall xsi.SendNotify, addr Info, NTVN_ZOOM          ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ShowMenu
; Purpose:    Show the menu of the right mouse button.
; Arguments:  Arg1: X position in screen coordinates.
;             Arg2: Y position.
;             Arg3: Link index or -1.
; Return:     Nothing.

Method NeoTextView.ShowMenu, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, dLink:DWORD
  local pUrl:PSTRINGW, hMem:HANDLE, dSize:DWORD

  SetObject xsi
  m2z pUrl
  mov xdi, $invoke(CreatePopupMenu)
  .if xax != 0
    mov eax, dLink
    .if eax < [xsi].Links.dCount
      OCall [xsi].Links::DataCollection.ItemAt, eax
      m2m pUrl, [xax].NTV_LINK.pUrl, xcx
      invoke AppendMenu, xdi, MF_ENABLED, NTVCMD_OPEN, $OfsCStr("&Open link")
      .if pUrl != NULL
        invoke AppendMenu, xdi, MF_ENABLED, NTVCMD_COPYLINK, $OfsCStr("Copy &link")
      .endif
      invoke AppendMenu, xdi, MF_SEPARATOR, 0, NULL
    .endif
    mov ebx, MF_ENABLED
    mov eax, [xsi].dSelAnchor
    .if eax == [xsi].dSelCaret
      mov ebx, MF_GRAYED
    .endif
    invoke AppendMenu, xdi, ebx, NTVCMD_COPY, $OfsCStr("&Copy")
    mov ebx, MF_ENABLED
    .if [xsi].dChars == 0 || ([xsi].dStyle & NTVS_NOSELECT)
      mov ebx, MF_GRAYED
    .endif
    invoke AppendMenu, xdi, ebx, NTVCMD_SELECTALL, $OfsCStr("Select &all")
    mov ebx, $32($DCall([xsi].hWnd::NeoPopupMenu.Track, [xsi].pTheme, xdi, sdX, sdY))
    invoke DestroyMenu, xdi
    .if ebx == NTVCMD_COPY
      OCall xsi.CopySel
    .elseif ebx == NTVCMD_SELECTALL
      OCall xsi.SetSel, 0, -1
    .elseif ebx == NTVCMD_COPYLINK
      invoke OpenClipboard, [xsi].hWnd
      .if eax != FALSE
        invoke EmptyClipboard
        invoke StrLengthW, pUrl
        lea eax, [2*eax + 2]
        mov dSize, eax
        mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE, dSize)
        .if xax != 0
          invoke GlobalLock, hMem
          invoke MemClone, xax, pUrl, dSize
          invoke GlobalUnlock, hMem
          invoke SetClipboardData, CF_UNICODETEXT, hMem
          .if xax == 0
            invoke GlobalFree, hMem
          .endif
        .endif
        invoke CloseClipboard
      .endif
    .elseif ebx == NTVCMD_OPEN
      OCall xsi.OpenLink, dLink, 0                      ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.ShowPos
; Purpose:    Scroll until a character is visible.
; Arguments:  Arg1: Character.
; Return:     Nothing.

Method NeoTextView.ShowPos, uses xbx xdi xsi, dPos:DWORD
  local hDC:HDC, hPrevFont:HFONT, dStop:DWORD, sdX:SDWORD, sdHeight:SDWORD

  SetObject xsi
  OCall xsi.Update
  .if [xsi].Lines.dCount != 0
    mov ebx, $32($OCall(xsi.LineOf, dPos))
    mov xdi, $OCall([xsi].Lines::DataCollection.ItemAt, eax)
    assume xdi:ptr NTV_LINE
    mov eax, [xsi].View.bottom
    sub eax, [xsi].View.top
    mov sdHeight, eax
    mov eax, [xdi].sdTop
    mov ecx, eax
    add ecx, [xdi].sdHeight
    .if ebx == 0                                        ;With the upper padding
      xor eax, eax
    .endif
    inc ebx
    .if ebx == [xsi].Lines.dCount                       ;With the lower one
      mov ecx, [xsi].Content.y
    .endif
    sub ecx, sdHeight
    .if SDWORD ptr eax < [xsi].dTopRow
      OCall xsi.SetTopRow, eax
    .elseif SDWORD ptr ecx > [xsi].dTopRow
      mov edx, ecx
      OCall xsi.SetTopRow, edx
    .endif
    .if [xsi].sdBarHeight != 0
      mov ebx, [xdi].dFirstBox
      mov eax, ebx
      add eax, [xdi].dBoxes
      mov dStop, eax
      m2z sdX
      mov hDC, $OCall(xsi.GetRefDC)
      mov hPrevFont, $invoke(GetCurrentObject, hDC, OBJ_FONT)
      assume xdi:ptr NTV_BOX
      .while ebx < dStop
        mov xdi, $OCall([xsi].Boxes::DataCollection.ItemAt, ebx)
        mov sdX, $32($OCall(xsi.BoxPos, hDC, xdi, dPos))
        mov eax, [xdi].dStart
        add eax, [xdi].dLength
        .break .if eax > dPos
        inc ebx
      .endw
      invoke SelectObject, hDC, hPrevFont
      mov ebx, $32($OCall(xsi.Scale, 24))
      mov eax, sdX
      sub eax, ebx
      add ebx, sdX
      add ebx, [xsi].View.left
      sub ebx, [xsi].View.right
      .if SDWORD ptr eax < [xsi].sdLeft
        OCall xsi.SetLeft, eax
      .elseif SDWORD ptr ebx > [xsi].sdLeft
        OCall xsi.SetLeft, ebx
      .endif
    .endif
    assume xdi:NOTHING
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.StepPos
; Purpose:    Return the position of the next character or word.
; Arguments:  Arg1: Character.
;             Arg2: TRUE = backwards.
;             Arg3: TRUE = word.
; Return:     eax = Character.

Method NeoTextView.StepPos, uses xbx xdi xsi, dPos:DWORD, dBack:DWORD, dByWord:DWORD
  SetObject xsi
  mov ebx, dPos
  mov xdi, [xsi].pPlain
  .if xdi != NULL
    .if dBack == FALSE
      .if dByWord == FALSE
        .if ebx < [xsi].dChars
          inc ebx
          movzx eax, CHRW ptr [xdi + 2*xbx]
          .if eax >= 0DC00h && eax < 0E000h             ;2nd half of a character
            inc ebx
          .endif
        .endif
      .else
        .while ebx < [xsi].dChars && CHRW ptr [xdi + 2*xbx] > ' ' && CHRW ptr [xdi + 2*xbx] != NTV_CHAR_PARA
          inc ebx
        .endw
        .while ebx < [xsi].dChars && (CHRW ptr [xdi + 2*xbx] <= ' ' || CHRW ptr [xdi + 2*xbx] == NTV_CHAR_PARA)
          inc ebx
        .endw
      .endif
    .else
      .if dByWord == FALSE
        .if ebx != 0
          dec ebx
          movzx eax, CHRW ptr [xdi + 2*xbx]
          .if eax >= 0DC00h && eax < 0E000h && ebx != 0
            dec ebx
          .endif
        .endif
      .else
        .while ebx != 0 && (CHRW ptr [xdi + 2*xbx - 2] <= ' ' || CHRW ptr [xdi + 2*xbx - 2] == NTV_CHAR_PARA)
          dec ebx
        .endw
        .while ebx != 0 && CHRW ptr [xdi + 2*xbx - 2] > ' ' && CHRW ptr [xdi + 2*xbx - 2] != NTV_CHAR_PARA
          dec ebx
        .endw
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.UpdateTip
; Purpose:    The mouse has moved: tell the parent about another link and show the tooltip of the
;             text.
; Arguments:  Arg1: X position in client coordinates or -1.
;             Arg2: Y position.
; Return:     Nothing.

Method NeoTextView.UpdateTip, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local pBox:POINTER, Info:TOOLINFO, Msg:MSG, Notify:NTV_NOTIFY, dLink:DWORD

  SetObject xsi
  m2z pBox
  m2z dLink
  .if sdX != -1 || sdY != -1
    OCall xsi.PartAt, sdX, sdY
    .if eax != NEO_PART_NONE
      .if eax != NTV_PART_TEXT
        mov dLink, eax
      .endif
      OCall xsi.CharAt, sdX, sdY, addr pBox
    .endif
  .endif

  ;Tooltip
  mov xdi, pBox
  .if xdi != NULL
    mov xbx, [xdi].NTV_BOX.pStyle
    .if !([xbx].NTV_STYLE.dFlags & NTVT_TIP)
      xor edi, edi
    .endif
  .endif
  .if xdi != [xsi].pTipBox
    OCall xsi.HideTip
    .if xdi != NULL
      mov [xsi].pTipBox, xdi
      mov [xsi].cTip, 0
      .if [xbx].NTV_STYLE.pTip != NULL
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          invoke StrCCopyW, addr [xsi].cTip, [xbx].NTV_STYLE.pTip, 511
        else
          invoke WideCharToMultiByte, CP_ACP, 0, [xbx].NTV_STYLE.pTip, -1, addr [xsi].cTip, 511, NULL, NULL
          mov [xsi].cTip[511], 0
        endif
      .else
        invoke MemZero, addr Notify, sizeof(NTV_NOTIFY)
        m2m Notify.dID, [xbx].NTV_STYLE.dTipID, eax
        OCall xsi.SendNotify, addr Notify, NTVN_TIP
        .if Notify.pText != NULL
          invoke StrCCopy, addr [xsi].cTip, Notify.pText, 511
        .endif
      .endif
      .if [xsi].cTip != 0
        .if [xsi].hTip == 0
          invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("OAC_NeoTooltip"), NULL, WS_POPUP or TTS_NOPREFIX, \
                                 0, 0, 0, 0, [xsi].hWnd, 0, hInstance, NULL
          mov [xsi].hTip, xax
          .if xax != 0
            mov ebx, $32($OCall(xsi.Scale, 400))
            invoke SendMessage, [xsi].hTip, TTM_SETMAXTIPWIDTH, 0, ebx
          .endif
        .endif
        .if [xsi].hTip != 0
          invoke MemZero, addr Info, sizeof(TOOLINFO)
          mov Info.cbSize, sizeof(TOOLINFO)
          m2m Info.hwnd, [xsi].hWnd, xax
          mov Info.uId, 1
          lea xax, [xsi].cTip
          mov Info.lpszText, xax
          ;Area of this part of the line
          mov eax, sdY
          sub eax, [xsi].View.top
          add eax, [xsi].dTopRow
          mov ebx, $32($OCall(xsi.LineAt, eax))
          OCall xsi.GetBoxRect, ebx, xdi, addr Info.rect
          invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Info
        .endif
      .endif
    .endif
  .endif
  .if xdi != NULL && [xsi].hTip != 0
    invoke MemZero, addr Msg, sizeof(MSG)
    m2m Msg.hwnd, [xsi].hWnd, xax
    mov Msg.message, WM_MOUSEMOVE
    movzx ecx, WORD ptr sdX
    mov eax, sdY
    shl eax, 16
    or eax, ecx
    mov Msg.lParam, xax
    invoke SendMessage, [xsi].hTip, TTM_RELAYEVENT, 0, addr Msg
  .endif

  mov eax, dLink
  .if eax != [xsi].dHotLink
    mov [xsi].dHotLink, eax
    invoke MemZero, addr Notify, sizeof(NTV_NOTIFY)
    mov eax, dLink
    dec eax
    mov Notify.dIndex, eax
    mov Notify.dID, -1
    .if eax < [xsi].Links.dCount
      mov xdi, $OCall([xsi].Links::DataCollection.ItemAt, eax)
      m2m Notify.dID, [xdi].NTV_LINK.dID, eax
      m2m Notify.pLink, [xdi].NTV_LINK.pUrl, xax
      OCall xsi.GetLinkRect, Notify.dIndex, addr Notify.Area
    .endif
    OCall xsi.SendNotify, addr Notify, NTVN_HOT         ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.UseStyle
; Purpose:    Find the present style in Styles or add it. Its font is found or added too.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.UseStyle, uses xbx xdi xsi
  local dSize:DWORD, dFlags:DWORD

  SetObject xsi
  ;Font
  m2z [xsi].Cur.pFont
  mov eax, [xsi].Cur.dFlags
  mov ecx, eax
  and ecx, NTVT_FONT
  mov dFlags, ecx
  mov ecx, eax
  mov eax, [xsi].Cur.dSize
  .if ecx & (NTVT_SUP or NTVT_SUB)
    imul eax, 171                                       ;2/3
    shr eax, 8
  .endif
  mov dSize, eax
  xor ebx, ebx
  .while ebx < [xsi].Fonts.dCount
    mov xdi, $OCall([xsi].Fonts::DataCollection.ItemAt, ebx)
    mov eax, [xdi].NTV_FONT.dSize
    mov ecx, [xdi].NTV_FONT.dFlags
    .if eax == dSize && ecx == dFlags
      mov xax, [xdi].NTV_FONT.pFace
      .if xax == [xsi].Cur.pFace
        mov [xsi].Cur.pFont, xdi
        .break
      .endif
      invoke StrICompW, xax, [xsi].Cur.pFace
      .if eax == 0
        mov [xsi].Cur.pFont, xdi
        .break
      .endif
    .endif
    inc ebx
  .endw
  .if [xsi].Cur.pFont == NULL
    MemAlloc sizeof(NTV_FONT), MEM_INIT_ZERO
    mov xdi, xax
    m2m [xdi].NTV_FONT.pFace, [xsi].Cur.pFace, xax
    m2m [xdi].NTV_FONT.dSize, dSize, eax
    m2m [xdi].NTV_FONT.dFlags, dFlags, eax
    mov [xsi].Cur.pFont, xdi
    OCall [xsi].Fonts::DataCollection.Insert, xdi
  .endif

  ;Style. Only the last ones are compared, more would be slow in a text with many links
  mov ebx, [xsi].Styles.dCount
  .while ebx != 0
    mov eax, [xsi].Styles.dCount
    sub eax, ebx
    .break .if eax >= 32
    dec ebx
    mov xdi, $OCall([xsi].Styles::DataCollection.ItemAt, ebx)
    invoke MemComp, xdi, addr [xsi].Cur, sizeof(NTV_STYLE)
    .if eax == 0
      mov [xsi].pCurStyle, xdi
      ExitMethod
    .endif
  .endw
  MemAlloc sizeof(NTV_STYLE)
  .if xax != NULL
    mov xdi, xax
    invoke MemClone, xdi, addr [xsi].Cur, sizeof(NTV_STYLE)
    OCall [xsi].Styles::DataCollection.Insert, xdi
    mov [xsi].pCurStyle, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Zoomed
; Purpose:    Convert a size of the markup to pixels.
; Arguments:  Arg1: Size at 96 DPI and zoom 100 %.
; Return:     eax = Pixels.

Method NeoTextView.Zoomed,, sdValue:SDWORD
  SetObject xcx
  mov eax, [xcx].dDpi
  imul eax, [xcx].dZoom
  invoke MulDiv, sdValue, eax, 9600
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoTextView.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoTextViewClass, $MethodAddr(NeoTextView.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTextView.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoTextView.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoTextViewID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
