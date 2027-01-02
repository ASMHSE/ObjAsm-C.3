; ==================================================================================================
; Title:      ADE_Main.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


CLSSTYLE  equ   CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT or CS_VREDRAW or CS_HREDRAW

TBSTYLE   equ   WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN or TBSTYLE_TOOLTIPS or \
                CCS_NORESIZE or CCS_NOPARENTALIGN or CCS_NODIVIDER or CCS_ADJUSTABLE or TBSTYLE_FLAT or TBSTYLE_LIST

SBSTYLE   equ   WS_CHILD or WS_VISIBLE or SBARS_SIZEGRIP

STSTYLE   equ   WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN or WS_TABSTOP or TCS_TABS or TCS_FOCUSNEVER;or TCS_HOTTRACK

.const
ToolbarFile DEF_TOOLBAR {IDC_TOOLBARFILE, TBSTYLE, TBSTYLE_EX_MIXEDBUTTONS or TBSTYLE_EX_DRAWDDARROWS, \
                         $OfsTStr("File operations"), {<0,0,0,0>}, 11}
  TBBUTTON {IDB_FILE_NEW,         IDM_FILE_NEW,         TBSTATE_ENABLED, TBSTYLE_BUTTON or TBSTYLE_DROPDOWN}
  TBBUTTON {IDB_FILE_OPEN,        IDM_FILE_OPEN,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_FILE_SAVE,        IDM_FILE_SAVE,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_FILE_SAVEAS,      IDM_FILE_SAVEAS,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_FILE_SAVEALL,     IDM_FILE_SAVEALL,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_FILE_CLOSE,       IDM_FILE_CLOSE,       TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_FILE_CLOSEALL,    IDM_FILE_CLOSEALL,    TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -1,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_FILE_PRINT,       IDM_FILE_PRINT,       TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -2,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_FILE_PIN,         IDM_FILE_PIN,         TBSTATE_ENABLED, TBSTYLE_BUTTON or \
                                                                         TBSTYLE_CHECK}

ToolbarEdit DEF_TOOLBAR {IDC_TOOLBAREDIT, TBSTYLE, TBSTYLE_EX_MIXEDBUTTONS, \
                         $OfsTStr("Edit operations"), {<0,0,0,0>}, 16}
  TBBUTTON {IDB_EDIT_CUT,         IDM_EDIT_CUT,         TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_COPY,        IDM_EDIT_COPY,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_PASTE,       IDM_EDIT_PASTE,       TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_DELETE,      IDM_EDIT_DELETE,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -3,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_EDIT_UNDO,        IDM_EDIT_UNDO,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_REDO,        IDM_EDIT_REDO,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -3,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_EDIT_INDENT,      IDM_EDIT_INDENT,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_OUTDENT,     IDM_EDIT_OUTDENT,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -3,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_EDIT_COMMENT,     IDM_EDIT_COMMENT,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_UNCOMMENT,   IDM_EDIT_UNCOMMENT,   TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -3,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_EDIT_FIND,        IDM_EDIT_FIND,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_BOOKMARKS,   IDM_EDIT_BOOKMARKS,   TBSTATE_ENABLED, TBSTYLE_BUTTON}

ToolbarWindow DEF_TOOLBAR {IDC_TOOLBARWINDOW, TBSTYLE, TBSTYLE_EX_MIXEDBUTTONS, \
                           $OfsTStr("Window operations"), {<0,0,0,0>}, 7}
  TBBUTTON {IDB_WINDOW_CASCADE,   IDM_WINDOW_CASCADE,   TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_WINDOW_TILE_HOR,  IDM_WINDOW_TILE_HOR,  TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_WINDOW_TILE_VER,  IDM_WINDOW_TILE_VER,  TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_WINDOW_ARRANGE,   IDM_WINDOW_ARRANGE,   TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -4,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_WINDOW_ZOOMIN,    IDM_WINDOW_ZOOMIN,    TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_WINDOW_ZOOMOUT,   IDM_WINDOW_ZOOMOUT,   TBSTATE_ENABLED, TBSTYLE_BUTTON}

ToolbarOutput DEF_TOOLBAR {IDC_TOOLBAROUTPUT, TBSTYLE, TBSTYLE_EX_MIXEDBUTTONS, \
                           $OfsTStr("Output"), {<0,0,0,0>}, 3}
  TBBUTTON {IDB_VIEW_OUTPUT,      IDM_WINDOW_OUTPUT,    TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_EDIT_DELETE,      IDM_OUTPUT_CLEAR,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_FILE_SAVE,        IDM_OUTPUT_SAVE,      TBSTATE_ENABLED, TBSTYLE_BUTTON}

ToolbarDebug DEF_TOOLBAR {IDC_TOOLBARDEBUG, TBSTYLE, TBSTYLE_EX_MIXEDBUTTONS, \
                          $OfsTStr("Debug"), {<0,0,0,0>}, 13}
  TBBUTTON {IDB_DBG_START,        IDM_DBG_START,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_BREAK,        IDM_DBG_BREAK,        TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_STOP,         IDM_DBG_STOP,         TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -5,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_DBG_STEPOVER,     IDM_DBG_STEPOVER,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_STEPINTO,     IDM_DBG_STEPINTO,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_STEPOUT,      IDM_DBG_STEPOUT,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_TOLINE,       IDM_DBG_TOLINE,       TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {0,                    -5,                   TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_DBG_BPTOGGLE,     IDM_DBG_BPTOGGLE,     TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_BPCLEAR,      IDM_DBG_BPCLEAR,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_COMMAND,      IDM_DBG_COMMAND,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_DBG_WINDOW,       IDM_DBG_WINDOW,       TBSTATE_ENABLED, TBSTYLE_BUTTON}

ToolbarGitHub DEF_TOOLBAR {IDC_TOOLBARGITHUB, TBSTYLE, TBSTYLE_EX_MIXEDBUTTONS, \
                           $OfsTStr("GitHub"), {<0,0,0,0>}, 4}
  TBBUTTON {IDB_GIT_CHANGES,      IDM_GIT_CHANGES,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_GIT_HISTORY,      IDM_GIT_HISTORY,      TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_GIT_PULL,         IDM_GIT_PULL,         TBSTATE_ENABLED, TBSTYLE_BUTTON}
  TBBUTTON {IDB_GIT_PUSH,         IDM_GIT_PUSH,         TBSTATE_ENABLED, TBSTYLE_BUTTON}

APP_SB_PARTS  equ   6                                   ;Parts of AppStatusbar
AppStatusbar DEF_STATUSBAR {IDC_STATUSBAR, SBSTYLE, 0, APP_SB_PARTS}  ;96 dpi, see AppStatusbarScale
  DEF_STATUSBAR_PART {280, 100, 1, SBT_NOBORDERS, NULL} ;Help text, shrinks after the spring
  DEF_STATUSBAR_PART {120,  20, 5, SBT_SUNKEN,    NULL} ;Caret position, shrinks last
  DEF_STATUSBAR_PART {100,  20, 2, SBT_SUNKEN,    NULL} ;Line count
  DEF_STATUSBAR_PART {120,  -2, 0, SBT_SUNKEN,    NULL} ;Spring (selection)
  DEF_STATUSBAR_PART {060,  20, 3, SBT_SUNKEN,    NULL} ;Content type
  DEF_STATUSBAR_PART {120,  20, 4, SBT_SUNKEN,    NULL} ;File format + line termination

CStr szApplicationClassName,    "OAC_Application"
CStrW szEditorClassName,        "OAC_Editor"
CStr szEditorDisplayClassName,  "OAC_EditorDisplay"
CStr szEditorViewClassName,     "OAC_EditorView"

; --------------------------------------------------------------------------------------------------

FONT_DEF struct
  dInitPointSize    DWORD     ?
  dCurrPointSize    DWORD     ?
  LogFont           LOGFONT   {}
FONT_DEF ends
PFONT_DEF typedef ptr FONT_DEF

COLORSET struct
  Color             COLORREF  ?
  hBrush            HBRUSH    ?
COLORSET ends

POPUP_COLORS struct                                     ;"[xxx Popups]" of ADE.ini
  dBack             COLORREF  ?                         ;Background
  dBorder           COLORREF  ?                         ;Border
  dText             COLORREF  ?                         ;Text: names
  dDim              COLORREF  ?                         ;Dim: labels, separators, numbers
  dType             COLORREF  ?                         ;Type: member and argument types
  dAccent           COLORREF  ?                         ;Accent: IID
  dMatch            COLORREF  ?                         ;Match: typed prefix
  dSelText          COLORREF  ?                         ;Select: selected row, current argument
  dSelBack          COLORREF  ?
  dSecText          COLORREF  ?                         ;Section: interface sections
  dSecBack          COLORREF  ?
  dFootText         COLORREF  ?                         ;Footer
  dFootBack         COLORREF  ?
  dBadgeIfc         COLORREF  ?                         ;Badges: interface, pointer
  dBadgeInh         COLORREF  ?                         ;  inherited method, field
  dBadgeOwn         COLORREF  ?                         ;  own method
  dBadgeApi         COLORREF  ?                         ;  Windows API, array
  dBadgeProc        COLORREF  ?                         ;  proc/proto, union
  dBadgeStruct      COLORREF  ?                         ;  structure
  dBadgeText        COLORREF  ?                         ;  letter
POPUP_COLORS ends

FGBG_ATTR struc
  ForeColor         COLORREF  ?
  Background        COLORSET  {}
FGBG_ATTR ends
PFGBG_ATTR typedef ptr FGBG_ATTR

DRAW_ATTR struc
                    FGBG_ATTR {}
                    FONT_DEF  {}
  dFlags            DWORD     0
  FontMetric        POINT     {}            ;Metric of the 'X' character
  hFont             HFONT     ?
DRAW_ATTR ends
PDRAW_ATTR typedef ptr DRAW_ATTR

RANGE struct
  dBegIndex         DWORD     ?
  dEndIndex         DWORD     ?
RANGE ends
PRANGE typedef ptr RANGE

FINDDLGCHOICES struct
  dScope            DWORD     ?
  dOptions          DWORD     ?
  dDirection        DWORD     ?
FINDDLGCHOICES ends
PFINDDLGCHOICES typedef ptr FINDDLGCHOICES

PIT_PROJECT         equ     0
PIT_GROUP           equ     1
PIT_FILE            equ     2
PIT_COMMAND         equ     3
PIT_SCRIPT          equ     4
PIT_SOLUTION        equ     5                           ;Root item, its children are PIT_PROJECT

PIF_EXPANDED        equ     BIT00

PRF_DIRTY           equ     BIT00                       ;Project changed, not saved
PRF_MISSING         equ     BIT01                       ;Project file could not be loaded
PRF_ACTIVE_FILE     equ     BIT08                       ;Files: file of the active Editor (blue)
PRF_DRAG_EXPANDED   equ     BIT09                       ;Projects: expanded before a file drag
PRF_SHOWN_DIRTY     equ     BIT10                       ;Solution/projects: drawn with a dot (unsaved)
PRF_DIRTY_FILE      equ     BIT11                       ;Files: unsaved changes in an Editor (dot)

PLF_FROM_SOLUTION   equ     BIT00                       ;ProjectLoadFrom: called by SolutionLoadFrom

PROJECTITEM struct
  dType             DWORD     ?
  pDispName         PSTRINGW  ?
  union
    struct                                  ;Files
      pFileName     PSTRINGW  ?
      hEditor       HANDLE    ?             ;Associated Editor window handle
    ends
    struct
      union                                 ;Groups
        dFlags      DWORD     ?             ;For regular Groups only: PIF_XXX
      ends
    ends
  ends
  ;Projects and solution: pFileName = project or solution file name (full path)
  pDirPath          PSTRINGW  ?             ;Projects only: project directory path
  pDescription      PSTRINGW  ?             ;Projects only
  dItemFlags        DWORD     ?             ;PRF_XXX (projects; files: PRF_ACTIVE_FILE, PRF_DIRTY_FILE)
  dItemKey          DWORD     ?             ;Files, commands, scripts: key (KeyItemXxx) or 0
  pDotRes           POINTER   ?             ;Files with PRF_DIRTY_FILE: EditorResources of the Editor
PROJECTITEM ends
PPROJECTITEM typedef ptr PROJECTITEM

;BLOCK struct
;  pParent       PBLOCK    ?
;BLOCK ends
;PBLOCK typedef ptr BLOCK

KEYWORDGROUP struc
                    DRAW_ATTR {}
  pKeyWords         POINTER   ?             ;List of Keywords
  dDescLength       DWORD     ?             ;Description length
  pDescription      PSTRING   ?
  dCfgFore          COLORREF  ?             ;Colors of ADE.ini, kept while high contrast is on
  dCfgBack          COLORREF  ?             ;  (ADE_Contrast.inc, EditorResources.HcApply)
KEYWORDGROUP ends
PKEYWORDGROUP typedef ptr KEYWORDGROUP

KWF_CASE_SENSITIVE  equ   BIT00             ;Only if the case match
KWF_CASE_CONVERT    equ   BIT01             ;Convert word to the Keyword case

KEYWORD struc
  pGroup            PKEYWORDGROUP ?
  dFlags            DWORD     ?             ;KWF_XXX
  dLength           DWORD     ?
  pString           PSTRING   ?
KEYWORD ends
PKEYWORD typedef ptr KEYWORD

; --------------------------------------------------------------------------------------------------
; Object:     IDropTarget
; Purpose:    Implement IDropTarget COM interface.

Object IDropTarget, ADE_IDropTargetID, IUnknown
  RedefineMethod    Init,           POINTER, HWND

  InterfaceMethod   DragEnter,      POINTER, DWORD, POINTL, POINTER
  InterfaceMethod   DragOver,       DWORD, POINTL, POINTER
  InterfaceMethod   DragLeave
  InterfaceMethod   Drop,           POINTER, DWORD, POINTL, POINTER

  RedefineVariable  pIID,           offset IID_IDropTarget

  DefineVariable    dEffect,        DWORD,              DROPEFFECT_NONE
  DefineVariable    hTreeView,      HWND,               0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     KeywordGroupCollection
; Purpose:    Implement a collection of keyword groups.

Object KeywordGroupCollection, ADE_KeywordGroupListID, DataCollection
  RedefineMethod    DestroyItem,        PKEYWORDGROUP
;  RedefineMethod    Insert,             PKEYWORDGROUP, DWORD, DWORD, PSTRING
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     KeywordCollection
; Purpose:    Implement a collection of UNICODE keywords and their properties.
;             KeywordCollections are a series of keywords preceeded by a flags (KEYWORD_FLAG) DWORD.
;             Each keyword may have a prefix character in the input list with the following meaning:
;               ^  Keyword is case sensitive.
;               ~  Word must be converted to the keyword case.

Object KeywordCollection, ADE_KeywordListID, SortedDataCollection
  RedefineMethod    Compare,              PKEYWORD, PKEYWORD
  StaticMethod      Find,                 PSTRING, DWORD                ;-> Word, Length
  RedefineMethod    Insert,               PKEYWORDGROUP, DWORD, DWORD, PSTRING
ObjectEnd

; --------------------------------------------------------------------------------------------------

FILETYPEINFO struc
  dFileFormat       DWORD     ?           ;EFF_XXX
  dContentType      DWORD     ?           ;ECT_XXX
FILETYPEINFO ends
PFILETYPEINFO typedef ptr FILETYPEINFO

FILETYPEINFOEX struc
                    FILETYPEINFO          {}
  pExtension        PSTRINGW  ?
FILETYPEINFOEX ends
PFILETYPEINFOEX typedef ptr FILETYPEINFOEX

; --------------------------------------------------------------------------------------------------
; Object:     FileTypeCollection
; Purpose:    Implement a collection of FILETYPEINFOEX entries.

Object FileTypeCollection, ADE_FileTypeCollectionID, SortedDataCollection
  RedefineMethod    Compare,              PSTRINGW, PSTRINGW
  RedefineMethod    DestroyItem,          PFILETYPEINFOEX
  StaticMethod      GetFileTypeInfo,      PSTRINGW
  RedefineMethod    Insert,               PSTRING, DWORD, DWORD
  RedefineMethod    KeyOf,                PFILETYPEINFOEX

  DefineVariable    PerceivedTextType,    FILETYPEINFOEX, {}
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     EditorSharedResources
; Purpose:    Editor shared resource manager

Object EditorSharedResources, ADE_EditorSharedResourcesID, Primer
  StaticMethod      DpiApply
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER

  ;Cursors:
  DefineVariable    hCursorArrow,         HCURSOR,      0
  DefineVariable    hCursorIBeam,         HCURSOR,      0
  DefineVariable    hCursorSelect,        HCURSOR,      0
  DefineVariable    hCursorHand,          HCURSOR,      0

  ;Bitmaps:
  DefineVariable    hBmpStatusIndRed,     HBITMAP,      0
  DefineVariable    hBmpStatusIndYellow,  HBITMAP,      0
  DefineVariable    hBmpStatusIndGreen,   HBITMAP,      0

  ;Brushes
  DefineVariable    hBrushLineIndRed,     HBRUSH,       0
  DefineVariable    hBrushLineIndYellow,  HBRUSH,       0
  DefineVariable    hBrushLineIndGreen,   HBRUSH,       0

ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     EditorResources
; Purpose:    Editor resource manager

;Line marks ("[xxx Line Marks]" of ADE.ini, e.g. errors and warnings in the output pane)
LINEMARK_MAX        equ     16
LINEMARK_CHARS      equ     32

LINEMARK struct
  cText             CHR       LINEMARK_CHARS dup(?)    ;Text the line must contain (case sensitive)
  dLength           DWORD     ?                         ;  its length in chars
  dTint             COLORREF  ?                         ;Line color (blended over the line)
  dAlpha            DWORD     ?                         ;  opacity 0..255, 0 = no line color
  hStripeBrush      HBRUSH    ?                         ;Selection bar stripe or 0
  dAlphaCfg         DWORD     ?                         ;dAlpha of ADE.ini (high contrast: dAlpha = 0)
LINEMARK ends
PLINEMARK typedef ptr LINEMARK

;Colors of ADE.ini, kept while high contrast replaces them (ADE_Contrast.inc)
ER_HC_ATTRS         equ     10                          ;DRAW_ATTRs in the order of ErAttrAt

ER_CFGCOLORS struct
  dEditorBG         COLORREF  ?
  dAttrFore         COLORREF  ER_HC_ATTRS dup(?)
  dAttrBack         COLORREF  ER_HC_ATTRS dup(?)
  dBookmarkFore     COLORREF  ?
  dBookmarkBack     COLORREF  ?
  dBookmarkLine     COLORREF  ?
  dChangeDirty      COLORREF  ?
  dChangeSaved      COLORREF  ?
  dAlignLines       COLORREF  ?
  Popup             POPUP_COLORS {}
ER_CFGCOLORS ends

Object EditorResources, ADE_EditorResourcesID, Primer
  StaticMethod      ColorsReload,         PSTRING, PSTRING, HDC   ;Colors only (Setup > OK)
  StaticMethod      ConfigLoad,           PSTRING, PSTRING, HDC
  StaticMethod      HcApply                             ;High contrast on/off (ADE_Contrast.inc)
  StaticMethod      ProjectSave
  RedefineMethod    Done
  StaticMethod      DpiApply
  RedefineMethod    Init,                 POINTER, $ObjPtr(EditorSharedResources)
  StaticMethod      Zoom,                 DWORD
  StaticMethod      AlignColFind,         DWORD
  StaticMethod      AlignColAdd,          DWORD
  StaticMethod      AlignColDelete,       DWORD

  DefineVariable    dFlags,               DWORD,        0

  ;Colors:
  DefineVariable    EditorBG,             COLORSET,     {DefaultEditorBG}

  ;Code Text Draw attributes:
  DefineVariable    EditorTextRegular,    DRAW_ATTR,    {{DefaultEditorTextRegularFG,  {DefaultEditorTextRegularBG}}}
  DefineVariable    EditorTextSelect,     DRAW_ATTR,    {{DefaultEditorTextSelectFG,   {DefaultEditorTextSelectBG}}}
  DefineVariable    EditorTextHighlight,  DRAW_ATTR,    {{DefaultEditorTextHilightFG,  {DefaultEditorTextHilightBG}}}
  DefineVariable    EditorTextQuote,      DRAW_ATTR,    {{DefaultEditorTextQuoteFG,    {DefaultEditorTextQuoteBG}}}
  DefineVariable    EditorTextComment,    DRAW_ATTR,    {{DefaultEditorTextCommentFG,  {DefaultEditorTextCommentBG}}}
  DefineVariable    EditorTextNumber,     DRAW_ATTR,    {{DefaultEditorTextNumberFG,   {DefaultEditorTextNumberBG}}}
  DefineVariable    EditorTextOperator,   DRAW_ATTR,    {{DefaultEditorTextOperatorFG, {DefaultEditorTextOperatorBG}}}

  ;Control Draw attributes:
  DefineVariable    SelBarTextRegular,    DRAW_ATTR,    {{DefaultSelBarTextRegFG,      {DefaultSelBarTextRegBG}}}
  DefineVariable    SelBarTextSelect,     DRAW_ATTR,    {{DefaultSelBarTextSelFG,      {DefaultSelBarTextSelBG}}}
  DefineVariable    StatusPanelText,      DRAW_ATTR,    {{DefaultStatusPanelTextFG,    {DefaultStatusPanelTextBG}}}

  ;Bookmark markers (BookmarkColors of the editor section)
  DefineVariable    dBookmarkForeColor,   COLORREF,     DefaultBookmarkFG
  DefineVariable    dBookmarkBackColor,   COLORREF,     DefaultBookmarkBG
  DefineVariable    dBookmarkLineColor,   COLORREF,     DefaultBookmarkLN
  DefineVariable    hBookmarkBrush,       HBRUSH,       0
  DefineVariable    hBookmarkPen,         HPEN,         0

  ;Change markers (ChangeColors of the selection bar section). 0 = state not shown.
  DefineVariable    hBrushChangeDirty,    HBRUSH,       0         ;Changed, not saved
  DefineVariable    hBrushChangeSaved,    HBRUSH,       0         ;Changed and saved
  DefineVariable    dClrChangeDirty,      COLORREF,     DefaultChangeDirty  ;Their colors (status panel,
  DefineVariable    dClrChangeSaved,      COLORREF,     DefaultChangeSaved  ;  Solution Manager dots)

  ;Line marks (Line Marks section)
  DefineVariable    pLineMarks,           POINTER,      NULL      ;-> LINEMARK[LINEMARK_MAX]
  DefineVariable    dLineMarkCount,       DWORD,        0
  DefineVariable    hMarkDC,              HDC,          0         ;1x1 pixel source of AlphaBlend
  DefineVariable    hMarkBmp,             HBITMAP,      0
  DefineVariable    hMarkPrvBmp,          HBITMAP,      0

  ;Metrics:
  DefineVariable    dCodeLineSpace,       DWORD,        DefaultLineSpace  ;Vertical separation between lines
  DefineVariable    dLineHeight,          DWORD,        12                ;CodeFontMetric.Y + Linespacing
  DefineVariable    dTabWidth,            DWORD,        DefaultTabWidth   ;TAB in spaces
  DefineVariable    dAlignLinesColor,     COLORREF,     DefaultAlignLinesColor  ;Guides and blanks
  DefineVariable    PopupColors,          POPUP_COLORS, {}                ;"[xxx Popups]" (tips, member list)
  DefineVariable    CfgColors,            ER_CFGCOLORS, {}                ;Colors of ADE.ini (high contrast)
  DefineVariable    AlignCols,            ALIGNCOLS,    {}                ;AlignmentLines columns
  DefineVariable    dLineFoldingWidth,    DWORD,        35                ;Width reserved for line folding management
  DefineVariable    dLineIndicatorWidth,  DWORD,        3                 ;Width reserved for line indication
  DefineVariable    dSelBarWidthMin,      DWORD,        60
  DefineVariable    ScrollBarMetric,      POINT,        {17,17}
  DefineVariable    CaretBmpOffset,       POINT,        {0,0} ;Offset to the logical caret, set by CaretNew
  DefineVariable    dZoomFactor,          DWORD,        ZOOM_FACTOR_INIT
  DefineVariable    dInitZoomFactor,      DWORD,        ZOOM_FACTOR_INIT  ;Temp storage
  DefineVariable    dLineTermination,     DWORD,        ELT_CRLF

  Embed     KeywordGroups,      KeywordGroupCollection
  Embed     Keywords,           KeywordCollection

  Embed     FoldingRules,       DataCollection              ;Collection of FOLDINGRULE structures
  Embed     AutocompleteRules,  DataCollection              ;Collection of AUTOCOMPLETERULE structures

  ;Shared resources: these resources are managed by EditorSharedResources
  ;Cursors:
  DefineVariable    hCursorArrow,         HCURSOR,      0
  DefineVariable    hCursorIBeam,         HCURSOR,      0
  DefineVariable    hCursorSelect,        HCURSOR,      0
  DefineVariable    hCursorHand,          HCURSOR,      0

  ;Bitmaps:
  DefineVariable    hBmpStatusIndRed,     HBITMAP,      0
  DefineVariable    hBmpStatusIndYellow,  HBITMAP,      0
  DefineVariable    hBmpStatusIndGreen,   HBITMAP,      0

  ;Brushes
  DefineVariable    hBrushLineIndRed,     HBRUSH,       0
  DefineVariable    hBrushLineIndYellow,  HBRUSH,       0
  DefineVariable    hBrushLineIndGreen,   HBRUSH,       0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     EditorLine
; Purpose:    Implement a text line for the Editor.
; Owner:      Editor

Object EditorLine, ADE_EditorLineID, Primer
  StaticMethod      CharDelete,           DWORD, DWORD, DWORD, DWORD
  StaticMethod      CharInsert,           DWORD, DWORD, POINTER, DWORD, DWORD
  StaticMethod      CharReplace,          DWORD, DWORD, POINTER, DWORD, DWORD
  StaticMethod      BufferResize,         DWORD
  RedefineMethod    Done
  StaticMethod      Draw,                 POINTER, PRECT, DWORD
  StaticMethod      Col2Index,            DWORD, DWORD
  StaticMethod      GetColumnCount
  StaticMethod      GetIndentation
  StaticMethod      Index2Col,            DWORD
  RedefineMethod    Init,                 POINTER
  StaticMethod      LineBreak,            DWORD, DWORD, DWORD
  StaticMethod      LineDelete,           DWORD, DWORD
  StaticMethod      LineJoinNext,         DWORD, DWORD
  StaticMethod      LineReinsert,         DWORD
  StaticMethod      Redo,                 POINTER                 ;PACTION
  StaticMethod      ScanMultilineComment, DWORD
  StaticMethod      SelectionReset
  StaticMethod      SetDirty
  StaticMethod      SpaceFill,            DWORD, DWORD, DWORD
  StaticMethod      Undo,                 POINTER                 ;PACTION

  DefineVariable    pBuffer,              POINTER,      NULL      ;Memory holding wide chars and an ending ZTC
  DefineVariable    dCharCapacity,        DWORD,        0         ;In characters not including the ZTC
  DefineVariable    dLength,              DWORD,        0         ;In characters not including the ZTC
  ;Selection: [0..dLength] 0 means before the 1st & dLength includes the ZTC
  DefineVariable    Selection,            RANGE,        {0,0}     ;In characters
  DefineVariable    dBookmark,            DWORD,        0         ;Bookmark key char or 0
  DefineVariable    dDbgMark,             DWORD,        0         ;DBGM_xxx (ADE_Debugger.inc)
  DefineVariable    dFlags,               DWORD,        0         ;ELF_xxx
  DefineVariable    dFoldEnd,             DWORD,        -1        ;Fold head: last hidden line index
  DefineVariable    dVisIndex,            DWORD,        0         ;Visible lines before this line
                                                                  ;  (see EditorVisCountsUpdate)
  DefineVariable    dCommentIn,           DWORD,        0         ;ML comment exit char at the line
                                                                  ;  begin (set by FoldingUpdate)
ObjectEnd

; --------------------------------------------------------------------------------------------------

LOCATION struct
  dCharIndex        DWORD     ?
  dLineIndex        DWORD     ?
LOCATION ends
PLOCATION typedef ptr LOCATION

;Multiple text insertion cursors
MC_MAX              equ   64                            ;Max. number of additional cursors
MCO_INSERT          equ   0                             ;Insert the same text at each cursor
MCO_LINES           equ   1                             ;Insert line n of the text at cursor n
MCO_BACK            equ   2                             ;Delete the char before each cursor
MCO_DELETE          equ   3                             ;Delete the char at each cursor
MCO_TAB             equ   4                             ;Blanks up to the next TAB stop at each cursor

MCURSOR struct                                          ;Working entry of EditorView.MultiEdit
  Loc         LOCATION  <>
  dPrimary    DWORD     ?                               ;TRUE for the caret (CaretLocation)
  sdOwn       SDWORD    ?                               ;Position change of this cursor
  sdShift     SDWORD    ?                               ;Position change of the following cursors
  dTextLen    DWORD     ?                               ;Chars to insert
  pText       POINTER   ?                               ;-> Chars to insert
MCURSOR ends

;Most recently used solutions, projects and files (ADE_MRU.inc)
MRU_SLN             equ   0
MRU_PRJ             equ   1
MRU_FILE            equ   2
MRU_WSP             equ   3
MRU_KINDS           equ   4

MRU_MAX             equ   98                            ;Index 99 of each range is the "empty" item
MRU_DEFAULT_SIZE    equ   10

;Command IDs: IDM_MRU_FIRST + 100*Kind + Index, Index 99 = "(empty)" item
IDM_MRU_FIRST       equ   3000
IDM_MRU_LAST        equ   3399

;Bookmarks group of the Editor context menu (ADE_Bookmarks.inc)
IDM_BM_FIRST        equ   3400                          ;Command = IDM_BM_FIRST + key index
IDM_BM_LAST         equ   IDM_BM_FIRST + 34             ;BOOKMARK_COUNT - 1

;Setup dialog result: open ADE.ini (ADE_SetupDialog.inc, SetupJump)
IDC_SETUP_JUMP      equ   1003

;Context menus, "Add to project" (ADE_AddToProject.inc)
IDM_ATP_FIRST       equ   3500                          ;Command = IDM_ATP_FIRST + group index
IDM_ATP_LAST        equ   3699

;Editor context menu: temporary alignment lines (not stored in ADE.ini)
IDM_ITEMKEY_FIRST   equ   3700                          ;Keys of Solution Manager items (ADE_Keys.inc)
IDM_ITEMKEY_LAST    equ   3763                          ;  = 64 different keys
MRU_EMPTY_INDEX     equ   99

;Global scripts (ADE_GlobalScripts.inc)
GS_MAX              equ   60                            ;Max. entries of [Global Scripts]
IDM_GS_FIRST        equ   3800                          ;Command = IDM_GS_FIRST + entry number - 1
IDM_GS_LAST         equ   IDM_GS_FIRST + GS_MAX - 1
IDM_GS_EDIT         equ   3898                          ;Open the section in ADE.ini

;Popup IDs of the Recent submenus: see ADE_Shared.inc (shared with ADE.rc)

;String resources (+ language offset)
MRU_STR_EMPTY       equ   166                           ;"(empty)"

;Workspace file (ADE_Workspace.inc)
;Path buffers: file and directory names (wide APIs allow more than MAX_PATH)
ADE_PATH_CHARS      equ   1024                          ;Characters including the ZTC

;Printing (ADE_Print.inc)

PRINTJOB struct
  pEditor           POINTER   ?                         ;-> Editor
  dFirstLine        DWORD     ?                         ;First line index to print
  dLineCount        DWORD     ?                         ;Number of lines to print
  dSelection        DWORD     ?                         ;TRUE: selected lines only
  dLinesPerPage     DWORD     ?
  dPageCount        DWORD     ?
  PageSize          POINT     <>                        ;Physical page size [printer px]
  PageOffset        POINT     <>                        ;Physical offset of the printable area
  BodyRect          RECT      <>                        ;Text area (page coordinates)
  dHeaderY          DWORD     ?                         ;Top of the header line
  dLineHeight       DWORD     ?
  dCharWidth        DWORD     ?
  dTabPixels        DWORD     ?                         ;TAB stop distance
  dNumWidth         DWORD     ?                         ;Line number column incl. gap
  dPenWidth         DWORD     ?                         ;Header separator line
  hFont             HFONT     ?
  hFontBold         HFONT     ?
PRINTJOB ends
PPRINTJOB typedef ptr PRINTJOB

WSP_MAGIC           equ   50535741h                     ;"AWSP"
WSP_VERSION         equ   2                             ;1 + frame state of the output pane

;Automatic backups (ADE_Backup.inc)
IDT_BACKUP          equ   100                           ;Application timer ID (every minute)
IDT_HCFRAMES        equ   101                           ;Frames after a high contrast switch (ADE_Contrast.inc)
                                                        ;  (Load: IDM_WSP_LOAD, Save: IDM_WSP_SAVE)

;Split of an Editor into panes (ADE_EditorSplit.inc)
SPD_X               equ   BIT00                         ;Vertical splitter (moves in x)
SPD_Y               equ   BIT01                         ;Horizontal splitter (moves in y)
SPP_RIGHT           equ   BIT00                         ;Pane code: right column
SPP_BOTTOM          equ   BIT01                         ;Pane code: bottom row
SPLIT_DRAG_MIN      equ   4                             ;Pixels to move before a drag acts

SELRANGE struct                         ;Topological order
  pBegSelInfo       PLOCATION ?
  pEndSelInfo       PLOCATION ?
SELRANGE ends
PSELRANGE typedef ptr SELRANGE

FILESTAMP struct                        ;Identifies a file version on disk
  ftLastWrite       FILETIME  {}
  dSizeLow          DWORD     ?
  dSizeHigh         DWORD     ?
FILESTAMP ends
PFILESTAMP typedef ptr FILESTAMP

; --------------------------------------------------------------------------------------------------
; Object:     EditorView
; Purpose:    Implement a view of the Editor.
; Owner:      EditorDisplay
;
; EditorView Layout:
; -----------------
;
;      |<--------->| dSelBarWidth
;      |       |<> | dLineFoldingWidth
;      |       | <>| dLineIndicatorWidth
;       -------------------------------------------
;      | 1)xxx | | | Line N       |                |
;      | xxxxx | | |------------------------       |
;      | xxxxx |[-]| Line N+1               |      |
;      | xxxxx | | |---------------------------    |  xxxxxxx = line numbers
;      | xxxxx | | | Line N+2                  |   |  1) Selection bar
;      | xxxxx | | |---------------------------    |
;      | xxxxx | |-| Line N+3              |       |
;      | xxxxx | | |-----------------------        |
;      | xxxxx | | |        ...                    |
;       -------------------------------------------
;      |           |                       |   |   |
;      |SelBarWidth|<----- Line width ---->|   |   |
;      |<--------->|<------ Branch width ----->|   |
;      |<--------------- EditorView width -------->|


Object EditorView, ADE_EditorViewID, Window
  StaticMethod      CaretAdjustHorz,      DWORD
  StaticMethod      CaretColumn
  StaticMethod      CaretDestroy
  StaticMethod      CaretHide
  StaticMethod      CaretMoveDown,        DWORD
  StaticMethod      CaretMoveUp,          DWORD
  StaticMethod      CaretMoveWordBeg
  StaticMethod      CaretMoveWordEnd
  StaticMethod      CaretNew
  StaticMethod      CaretLocationSave,    PLOCATION, PLOCATION
  StaticMethod      CaretLocationLoad,    PLOCATION
  StaticMethod      CaretSet
  StaticMethod      CaretShow
  StaticMethod      CaretVertIndex
  StaticMethod      ClpBrdDelete
  StaticMethod      ClpBrdCopy
  StaticMethod      ClpBrdCut
  StaticMethod      ClpBrdPaste
  StaticMethod      ClientPos2TextIndex,  PPOINT, PPOINT
  StaticMethod      CursorsAlloc
  StaticMethod      CursorsColumn,        PPOINT
  StaticMethod      CursorsKeyStep,       DWORD
  StaticMethod      ModeToggle,           DWORD
  StaticMethod      CursorsReset
  StaticMethod      CursorToggle,         PLOCATION
  StaticMethod      DrawEditorLines,      PRECT
  StaticMethod      DrawSelectionBar
  RedefineMethod    Done
  StaticMethod      GetCodeData,          DWORD
  StaticMethod      MultiEdit,            DWORD, POINTER, DWORD
  StaticMethod      MultiPaste
  RedefineMethod    Init,                 POINTER, PRECT, $ObjPtr(EditorResources)
  RedefineMethod    OnLButtonUp,          WPARAM, LPARAM
  RedefineMethod    OnMouseMove,          WPARAM, LPARAM
  RedefineMethod    OnSize,               WPARAM, LPARAM
  StaticMethod      ScrollCaretInViewBottom
  StaticMethod      ScrollCaretInViewLeft
  StaticMethod      ScrollCaretInViewRight
  StaticMethod      ScrollCaretInViewTop
  StaticMethod      ScrollContent,        SDWORD, SDWORD
  StaticMethod      ScrollLineLeft
  StaticMethod      ScrollLineRight
  StaticMethod      ScrollPageLeft,       DWORD
  StaticMethod      ScrollPageRight,      DWORD
  StaticMethod      ScrollVisLineDown
  StaticMethod      ScrollVisLineUp
  StaticMethod      ScrollVisPageDown,    DWORD
  StaticMethod      ScrollVisPageUp,      DWORD
  StaticMethod      SelBarHitTest,        PPOINT
  StaticMethod      SelectBeginAtCaretLocation
  StaticMethod      SelectUpToCaretLocation
  StaticMethod      SetGuiLayout
  StaticMethod      Startup
  StaticMethod      StatusInfoUpdate,     DWORD
  StaticMethod      UpdateStatusPanel
  StaticMethod      VertIndex2EditorLine, DWORD
  StaticMethod      WorkspaceLoad,        $ObjPtr(Stream)
  StaticMethod      WorkspaceStore,       $ObjPtr(Stream)
  RedefineMethod    WndProc,              DWORD, WPARAM, LPARAM

  ;Events
  StaticEvent       OnChar,               WM_CHAR
  StaticEvent       OnContextMenu,        WM_CONTEXTMENU
  StaticEvent       OnCreate,             WM_CREATE
  StaticEvent       OnGesture,            WM_GESTURE
  StaticEvent       OnGestureNotify,      WM_GESTURENOTIFY  ;ADE_Touch.inc
  StaticEvent       OnKeyDown,            WM_KEYDOWN
  StaticEvent       OnKeyUp,              WM_KEYUP
  StaticEvent       OnKillFocus,          WM_KILLFOCUS
  StaticEvent       OnLButtonDblClk,      WM_LBUTTONDBLCLK
  StaticEvent       OnLButtonDown,        WM_LBUTTONDOWN
  StaticEvent       OnMouseWheel,         WM_MOUSEWHEEL
  StaticEvent       OnMouseHWheel,        WM_MOUSEHWHEEL
  StaticEvent       OnPaint,              WM_PAINT
  StaticEvent       OnRButtonDown,        WM_RBUTTONDOWN
  StaticEvent       OnSetCursor,          WM_SETCURSOR
  StaticEvent       OnSetFocus,           WM_SETFOCUS
  StaticEvent       OnScrollTimer,        WM_TIMER
  StaticEvent       OnSysKeyDown,         WM_SYSKEYDOWN
  StaticEvent       OnSysKeyUp,           WM_SYSKEYUP

  ;Management
  DefineVariable    dFlags,               DWORD,        0
  DefineVariable    FirstVisChar,         LOCATION,     {0, 0}  ;First visisble char in View
  DefineVariable    dFirstVisLineCount,   DWORD,        0       ;Count of visible lines up to FirstVisChar
  DefineVariable    CaretLocation,        LOCATION,     {0, 0}  ;LineIndex, CharIndex
  DefineVariable    sdLineNumberOffset,   SDWORD,       0       ;SelBar left-Click
  DefineVariable    dLockedCharIndex,     DWORD,        -1      ;Persistant caret COLUMN when moving vertically (-1 = none)
  DefineVariable    pCursors,             POINTER,      NULL    ;-> LOCATION[MC_MAX] additional cursors
  DefineVariable    dCursorCount,         DWORD,        0       ;Number of additional cursors
  DefineVariable    dAltAnchorLine,       DWORD,        0       ;<ALT>+Drag: line of the button down
  DefineVariable    dAltLastLine,         DWORD,        0       ;<ALT>+Drag: last mouse line
  DefineVariable    dAltLastCol,          DWORD,        0       ;<ALT>+Drag: last mouse column
  DefineVariable    dAltBaseCount,        DWORD,        0       ;<ALT>+Drag: cursors kept from before the drag
  DefineVariable    dAltKeyCol,           DWORD,        -1      ;<ALT>+<UP>/<DOWN>: kept column (-1 = none)
  DefineVariable    dAltKeyAnchor,        DWORD,        0       ;<ALT>+<UP>/<DOWN>: line of the first step
  DefineVariable    dAltKeyLine,          DWORD,        0       ;<ALT>+<UP>/<DOWN>: caret after the last step
  DefineVariable    dAltKeyChar,          DWORD,        0
  DefineVariable    dAltKeyCount,         DWORD,        0       ;<ALT>+<UP>/<DOWN>: cursors after the last step
  DefineVariable    TextDragPt,           POINT,        {0, 0}  ;Text drag: button down position
  DefineVariable    TextDragClick,        LOCATION,     {0, 0}  ;Text drag: clicked location
  DefineVariable    TextDragDrop,         LOCATION,     {0, 0}  ;Text drag: drop location
  DefineVariable    dTextDragCopy,        DWORD,        FALSE   ;Text drag: CONTROL => copy
  DefineVariable    dDblClkTime,          DWORD,        0       ;Triple click: time of the double click
  DefineVariable    DblClkPt,             POINT,        {0, 0}  ;Triple click: double click position
  ;Status bar information shown last (avoid needless updates)
  DefineVariable    dStatusValid,         DWORD,        FALSE
  DefineVariable    StatusCaret,          LOCATION,     {0, 0}
  DefineVariable    dStatusHasSel,        DWORD,        FALSE
  DefineVariable    StatusSelBeg,         LOCATION,     {0, 0}
  DefineVariable    StatusSelEnd,         LOCATION,     {0, 0}
  DefineVariable    dStatusLines,         DWORD,        0       ;Line count shown last
  DefineVariable    pResources,           $ObjPtr(EditorResources), NULL
  DefineVariable    pEditor,              POINTER,      NULL

  ;Backbuffering => flickerfree display
  DefineVariable    hViewDC,              HDC,          0       ;Memory DC for back buffer drawing
  DefineVariable    hViewBmp,             HBITMAP,      0       ;Back buffer bitmap
  DefineVariable    hPrvViewBmp,          HBITMAP,      0       ;Original MemDC bitmap
  DefineVariable    ViewBmpSize,          POINT,        {0, 0}  ;Size of hViewBmp
  DefineVariable    dPaintedSelBarWidth,  DWORD,        0       ;dSelBarWidth of the last paint
  DefineVariable    sdWheelAccum,         SDWORD,       0       ;Wheel delta * lines not yet scrolled

  ;Metrics
  DefineVariable    dSelBarWidth,         DWORD,        0
  DefineVariable    dMarkWidth,           DWORD,        0       ;Change, breakpoint and line marks (SetGuiLayout)
  DefineVariable    dMarkDpi,             DWORD,        0       ;dAdeDpi of dMarkWidth
  DefineVariable    dFoldColWidth,        DWORD,        0       ;Folding column (scales with zoom)
  DefineVariable    dBookmarkColWidth,    DWORD,        0       ;Bookmark column (scales with zoom)
  DefineVariable    dBoxSize,             DWORD,        5       ;Fold/bookmark box size
  DefineVariable    dBoxGap,              DWORD,        2       ;Space between the selbar elements

  ;UI elements
  DefineVariable    SelBarRect,           RECT,         {0,0,0,0} ;Selectionbar
  DefineVariable    TextRect,             RECT,         {0,0,0,0} ;RECT containing all visible Lines
  DefineVariable    dCharMaxFullVis,      DWORD,        0       ;Number of horiz. fully shown characters
  DefineVariable    dCharMaxPartVis,      DWORD,        0       ;Number of horiz. partially shown characters
  DefineVariable    dLineMaxFullVis,      DWORD,        0       ;Number of vert. fully shown lines
  DefineVariable    dLineMaxPartVis,      DWORD,        0       ;Number of vert. partially shown lines

  ;Touch support
  DefineVariable    dGestureZoomFirst,    DWORD,        0
  DefineVariable    dGestureZoomLast,     DWORD,        0
  DefineVariable    GesturePanPos,        POINT,        {}
  DefineVariable    sdPanAccX,            SDWORD,       0       ;Pan not yet scrolled [px]
  DefineVariable    sdPanAccY,            SDWORD,       0
  DefineVariable    sdPanTotX,            SDWORD,       0       ;Pan since the begin [px]
  DefineVariable    sdPanTotY,            SDWORD,       0
  DefineVariable    dPanAxis,             DWORD,        0       ;TPA_xxx (ADE_Touch.inc)
  DefineVariable    dZoomAnchorVis,       DWORD,        0       ;Zoom: visible line under the fingers
  DefineVariable    dZoomAnchorY,         DWORD,        0       ;Zoom: its distance to the top [px]
  DefineVariable    sdHandleDy,           SDWORD,       0       ;Selection handle center to its line

  ;Word wrap (ADE_WordWrap.inc)
  DefineVariable    pWrapTab,             POINTER,      NULL    ;-> WRAP_LINE of each line, NULL = not wrapped
  DefineVariable    dWrapCount,           DWORD,        0       ;Lines in the table
  DefineVariable    dWrapLimit,           DWORD,        0       ;Allocated entries
  DefineVariable    dWrapCols,            DWORD,        0       ;Row width in columns
  DefineVariable    dWrapBarRest,         DWORD,        0       ;Selection bar without line number chars [px]
  DefineVariable    dWrapTabWidth,        DWORD,        0       ;TAB width of the table
  DefineVariable    dWrapTotal,           DWORD,        0       ;Rows of all visible lines
  DefineVariable    dWrapTop,             DWORD,        0       ;Top row of the View
  DefineVariable    dWrapFirstRow,        DWORD,        0       ;Top row inside the first visible line
  DefineVariable    dWrapRowLine,         DWORD,        -1      ;Line index that dWrapFirstRow belongs to
  DefineVariable    dWrapAnchor,          DWORD,        0       ;First char of the top row
  DefineVariable    dWrapRowBeg,          DWORD,        0       ;EditorLine.Draw: chars of the drawn row,
  DefineVariable    dWrapRowEnd,          DWORD,        -1      ;  0 and -1 = whole line
  DefineVariable    dWrapZoomLine,        DWORD,        0       ;Touch zoom: text under the fingers
  DefineVariable    dWrapZoomChar,        DWORD,        0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  EditorDisplay
; Purpose: Implement a Display of the Editor.
; Owner:   Editor
;
; EditorDisplay Layout:
; --------------------
;
;       ---------------------------------------
;      |                                    |V |
;      |                                    |e |
;      |   EditorView                       |r |
;      |                                    |t |
;      |                                    |. |
;      |                                    |S |
;      |                                    |B |
;      |                                    |a |
;      |                                    |r |
;      |---------------------------------------|
;      |StatusPanel| Horizontal Scrollbar   |# | Splitter
;       ---------------------------------------
;      |                                       |
;      |<--------- EditorDisplay width ------->|


Object EditorDisplay, ADE_EditorDisplayID, Window
  RedefineMethod    Done
  StaticMethod      InformDeletionOf,     DWORD
  StaticMethod      InformInsertionOf,    DWORD
  RedefineMethod    Init,                 POINTER, PRECT, $ObjPtr(EditorResources)
  StaticMethod      DrawStatusPanel
  StaticMethod      ModeMenu,             PPOINT
  RedefineMethod    OnSize,               WPARAM, LPARAM
  StaticMethod      SetGuiLayout
  StaticMethod      SetupScrollBarHorz
  StaticMethod      SetupScrollBarVert
  StaticMethod      Startup

  VirtualEvent      OnCreate,             WM_CREATE
  VirtualEvent      OnScrollHorz,         WM_HSCROLL
  VirtualEvent      OnPaint,              WM_PAINT
  VirtualEvent      OnSetFocus,           WM_SETFOCUS
  VirtualEvent      OnScrollVert,         WM_VSCROLL
  VirtualEvent      OnSetCursor,          WM_SETCURSOR
  VirtualEvent      OnLButtonDown,        WM_LBUTTONDOWN
  VirtualEvent      OnLButtonDblClk,      WM_LBUTTONDBLCLK
  VirtualEvent      OnRButtonUp,          WM_RBUTTONUP
  VirtualEvent      OnTimer,              WM_TIMER          ;EDD_TIMER_PANELCLICK

  DefineVariable    pResources,           $ObjPtr(EditorResources), NULL
  DefineVariable    dPane,                DWORD,          0   ;SPP_xxx position in the Editor

  ;UI elements
  Embed             View,                 EditorView
  Embed             ScrollBarVert,        WinPrimer                   ;NeoScrollBar
  Embed             ScrollBarHorz,        WinPrimer                   ;NeoScrollBar

  DefineVariable    PosIndDirty,          POINT,          {04,3}
  DefineVariable    PosInd2,              POINT,          {24,3}
  DefineVariable    PosInd3,              POINT,          {44,3}
  DefineVariable    StatusPanelRect,      RECT,           {0,0,0,0}
  DefineVariable    SplitterRect,         RECT,           {0,0,0,0}
  DefineVariable    ScrollPage,           POINT,          {10,10} ;CharPage and LinePage to scroll
  DefineVariable    dThumbTracking,       DWORD,          FALSE   ;A scrollbar thumb is being dragged
  DefineVariable    dPanelToggle,         DWORD,          0       ;Mode to switch when the panel click is single
  DefineVariable    pScrollMarks,         POINTER,        NULL    ;-> SBM_DATA (ADE_ScrollMap.inc)

  ;Backbuffering => flickerfree display
  DefineVariable    hPanelDC,             HDC,            0   ;Memory DC for back buffer drawing
  DefineVariable    hPanelBmp,            HBITMAP,        0   ;Back buffer bitmap
  DefineVariable    hPrvPanelBmp,         HBITMAP,        0   ;Original MemDC bitmap

ObjectEnd

; --------------------------------------------------------------------------------------------------

Object ChildWnd, ADE_ChildWndID, MdiChildWnd            ;MDI child window.
  VirtualAbstract   ClpBrdDelete
  VirtualAbstract   ClpBrdCopy
  VirtualAbstract   ClpBrdCut
  VirtualAbstract   ClpBrdPaste
  VirtualAbstract   ManageEditCmds
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER
  RedefineMethod    OnMdiActivate,        WPARAM, LPARAM
  RedefineMethod    OnNcCalcSize,         WPARAM, LPARAM
  RedefineMethod    OnWindowPosChanged,   WPARAM, LPARAM
  VirtualAbstract   Print
  VirtualAbstract   Save
  RedefineMethod    UpdateNC
  VirtualAbstract   UpdateStatusbar

  StaticEvent       OnSysCommand,         WM_SYSCOMMAND
  StaticEvent       OnEnterSizeMove,      WM_ENTERSIZEMOVE  ;ADE_Touch.inc (snap by touch)
  StaticEvent       OnExitSizeMove,       WM_EXITSIZEMOVE

  DefineVariable    pFullFileName,        PSTRINGW,     NULL
  DefineVariable    FileTypeInfo,         FILETYPEINFO, {EFF_UNKNOWN, ECT_TXT}
  DefineVariable    pNcTheme,             POINTER,      NULL    ;Frame theme, NULL = NcMdiChildTheme
  DefineVariable    dTouchMove,           DWORD,        FALSE   ;The window is moved by touch

  Embed   Snapper,  Magnetism
ObjectEnd

; --------------------------------------------------------------------------------------------------

AAT_DELETECHARS     equ     0
AAT_DELETELINE      equ     1
AAT_INSERTCHARS     equ     2
AAT_INSERTLINE      equ     3
AAT_SELECTION       equ     4

ACTION struct
  dAction     DWORD         ?
  dGroup      DWORD         ?
  union
    struct
      pEditorLine $ObjPtr(EditorLine) ?
      dLineIndex  DWORD     ?
      dPosIndex   DWORD     ?
      dChrCount   DWORD     ?
      pChars      PSTRING   ?
      dOwnsLine   DWORD     ?                   ;AAT_xxxLINE: TRUE if pEditorLine is not in the
                                                ;  Editor and must be destroyed with the ACTION
      dFlags      DWORD     ?                   ;pEditorLine.dFlags before the action (Undo)
      dPrevFlags  DWORD     ?                   ;AAT_DELETELINE: dFlags of the previous line
      dNextFlags  DWORD     ?                   ;AAT_DELETELINE: dFlags of the next line
      dSaveCount  DWORD     ?                   ;Editor.dSaveCount when the action was recorded
    ends
    struct
      SelBegLocation  LOCATION  {}
      SelEndLocation  LOCATION  {}
    ends
  ends
ACTION ends
PACTION typedef ptr ACTION

;Store the change indicator state of an EditorLine in a new ACTION (used by Undo).
;  ActReg -> ACTION, LineReg -> EditorLine. Uses ecx. ActReg and LineReg must not be xcx.
SetActionState macro ActReg:req, LineReg:req
  mov ecx, [LineReg].$Obj(EditorLine).dFlags
  mov [ActReg].ACTION.dFlags, ecx
  mov [ActReg].ACTION.dPrevFlags, 0
  mov [ActReg].ACTION.dNextFlags, 0
  mov xcx, [LineReg].$Obj(EditorLine).pOwner
  mov ecx, [xcx].$Obj(Editor).dSaveCount
  mov [ActReg].ACTION.dSaveCount, ecx
endm

; --------------------------------------------------------------------------------------------------
; Object:     ActionCollection
; Purpose:    Implement a DataCollection of ACTIONs.

Object ActionCollection, ADE_ActionCollectionID, DataCollection
  RedefineMethod    DestroyItem,          PACTION
  RedefineMethod    Insert,               PACTION

  StaticMethod      DisposeHistory
  StaticMethod      GetRedoAction,        DWORD
  StaticMethod      GetUndoAction,        DWORD
  StaticMethod      GetNewActionGroup
  StaticMethod      ShowActions

  DefineVariable    dActionIndex,         DWORD,        0   ;Sort of stack pointer
  DefineVariable    dActionGroup,         DWORD,        0   ;Grouping ID
  DefineVariable    dSaveIndex,           DWORD,        0   ;dActionIndex matching the file content
                                                            ;  or -1 if it can't be reached anymore
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     EditorCaption
; Purpose:    Caption of an Editor with a toolbar (ADE_EditorCaption.inc).

EditorCaptionID     equ     0                           ;Not streamed
EC_BORDER           equ     3                           ;Border of an Editor [96 dpi pixels]

Object EditorCaption, EditorCaptionID, NeoWindow
  StaticMethod      BarCreate
  StaticMethod      BarFit
  StaticMethod      BarImages
  StaticMethod      BarState
  StaticMethod      BarTexts
  StaticMethod      BarUpdate
  StaticMethod      Create,               POINTER           ;-> Editor
  StaticMethod      DropMenu,             DWORD
  RedefineMethod    Layout
  RedefineMethod    PaintCaption,         PRECT
  StaticMethod      SetActive,            DWORD
  StaticMethod      Startup
  StaticMethod      SystemMenu,           SDWORD, SDWORD

  StaticEvent       OnCommand,            WM_COMMAND
  StaticEvent       OnGetText,            WM_GETTEXT
  StaticEvent       OnMouseActivate,      WM_MOUSEACTIVATE
  StaticEvent       OnNotify,             WM_NOTIFY
  RedefineMethod    OnContextMenu,        WPARAM, LPARAM
  RedefineMethod    OnNcCalcSize,         WPARAM, LPARAM
  RedefineMethod    OnNcHitTest,          WPARAM, LPARAM
  RedefineMethod    OnNcLButtonDbl,       WPARAM, LPARAM
  RedefineMethod    OnNcLButtonDown,      WPARAM, LPARAM
  RedefineMethod    OnNeoLayout,          WPARAM, LPARAM
  RedefineMethod    OnSize,               WPARAM, LPARAM
  RedefineMethod    OnSysCommand,         WPARAM, LPARAM

  DefineVariable    hEditor,              HWND,         0
  DefineVariable    hBar,                 HWND,         0       ;Toolbar, created on demand
  DefineVariable    dBarLang,             DWORD,        -1      ;Language of its texts
  DefineVariable    dShowBar,             DWORD,        FALSE   ;TRUE = active Editor
  DefineVariable    dNoTitle,             DWORD,        FALSE   ;TRUE = NeoWindow finds no title
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     Editor
; Purpose:    Implement an general purpose Editor.
; Note:       Caret blink timeout is set by SPI_SETCARETTIMEOUT.

Object Editor, ADE_EditorID, ChildWnd
  StaticMethod      CapFrameTheme                       ;ADE_EditorCaption.inc
  StaticMethod      CapPlace,             DWORD
  RedefineMethod    SetNCTheme,           PNC_THEME
  RedefineMethod    OnMdiActivate,        WPARAM, LPARAM
  RedefineMethod    OnNcActivate,         WPARAM, LPARAM
  RedefineMethod    OnNcCalcSize,         WPARAM, LPARAM
  RedefineMethod    OnNcLButtonDown,      WPARAM, LPARAM
  RedefineMethod    OnNcMouseMove,        WPARAM, LPARAM
  RedefineMethod    OnSetText,            WPARAM, LPARAM
  RedefineMethod    ClpBrdDelete
  RedefineMethod    ClpBrdCopy
  RedefineMethod    ClpBrdCut
  RedefineMethod    ClpBrdPaste
  StaticMethod      CreateSelAction,      DWORD
  StaticMethod      CursorsResetAll
  RedefineMethod    Done
  StaticMethod      FileCheckChanged
  StaticMethod      FileStampUpdate
  StaticMethod      FindStr,              PSTRING, PLOCATION, PLOCATION, PFINDDLGCHOICES
  StaticMethod      FoldAll,              DWORD
  StaticMethod      FoldingApplyHidden
  StaticMethod      FoldReveal,           DWORD
  StaticMethod      FoldingUpdate
  StaticMethod      FoldMark,             DWORD, DWORD, DWORD
  StaticMethod      FoldToggle,           DWORD
  StaticMethod      FoldToggleTree,       DWORD
  StaticMethod      HilitedWordReset
  StaticMethod      InformDeletionOf,     DWORD
  StaticMethod      InformInsertionOf,    DWORD
  StaticMethod      InternetSearch
  StaticMethod      DeepLWrite
  RedefineMethod    Init,                 POINTER, $ObjPtr(EditorResources), PSTRINGW
  StaticMethod      LineNew,              DWORD, DWORD, DWORD
  RedefineMethod    Load,                 $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    ManageEditCmds
  StaticMethod      Open,                 PSTRINGW
  RedefineMethod    OnSize,               WPARAM, LPARAM
  RedefineMethod    Print
  StaticMethod      Redo
  StaticMethod      Reload
  RedefineMethod    Save
  StaticMethod      SaveAs
  StaticMethod      SaveTo,               PSTRINGW
  StaticMethod      SelectAll
  StaticMethod      SelectionComment
  StaticMethod      SelectionDelete,      DWORD
  StaticMethod      SelectionIndent
  StaticMethod      SelectionOutdent
  StaticMethod      SelectionReplace,     PSTRING, DWORD
  StaticMethod      SelectionResetInfo
  StaticMethod      SelectionResetAll
  StaticMethod      SelectionResetLines                 ;Reset selection on lines only
  StaticMethod      SelectionSet
  StaticMethod      SelectionUncomment
  StaticMethod      SetDirty,             DWORD
  StaticMethod      SplitDragStart,       DWORD
  StaticMethod      SplitInit
  StaticMethod      SplitDrop
  StaticMethod      SplitLayout
  StaticMethod      SplitOverlayBegin
  StaticMethod      SplitOverlayEnd
  StaticMethod      SplitOverlayMove,     SDWORD, SDWORD
  StaticMethod      SplitRemoveAll,       POINTER
  StaticMethod      SplitTrack,           SDWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    Store,                $ObjPtr(Stream)
  StaticMethod      Undo
  RedefineMethod    UpdateStatusbar
  StaticMethod      WorkspaceLoad,        $ObjPtr(Stream)
  StaticMethod      WorkspaceStore,       $ObjPtr(Stream)
  RedefineMethod    WndProc,              DWORD, WPARAM, LPARAM

  DefineVariable    dFlags,               DWORD,        0
  DefineVariable    pResources,           $ObjPtr(EditorResources), NULL
  DefineVariable    dVisLineCount,        DWORD,        0
  DefineVariable    dMaxLineCharCount,    DWORD,        0       ;Longest line in columns (TABs expanded)
  DefineVariable    pHilitedWord,         PSTRING,      NULL
  DefineVariable    dHilitedLen,          DWORD,        0
  DefineVariable    dLineTermination,     DWORD,        ELT_CRLF  ;ELT_xxx, detected on load
  DefineVariable    dSaveCount,           DWORD,        0         ;Incremented on each successful save
  DefineVariable    dBackupTick,          DWORD,        0         ;GetTickCount of the last backup or
                                                                    ;  of becoming dirty, 0 = not dirty
  DefineVariable    dFoldsDirty,          DWORD,        TRUE      ;Fold info must be rebuilt
  DefineVariable    dVisCountsDirty,      DWORD,        TRUE      ;Line count or hidden state changed
  DefineVariable    FileStamp,            FILESTAMP,    {}        ;File on disk when loaded/saved
  DefineVariable    dStampValid,          DWORD,        FALSE     ;FileStamp holds valid data

  ;Selection variables
  DefineVariable    SelectionFst,         LOCATION,     {0, 0}  ;First selected location
  DefineVariable    SelectionLst,         LOCATION,     {0, 0}  ;Last selected location
  DefineVariable    SelectionRange,       SELRANGE,     {NULL, NULL}  ;-> LOCATION; Set by SelectionSet
  DefineVariable    dSelectionVisLineCnt, DWORD,        0             ;Set by SelectionSet

  DefineVariable    pFocusedView,         $ObjPtr(EditorView), NULL
  DefineVariable    dScriptActionGroup,   DWORD,        0       ;Undo group of Editor.BeginUndo (Lua)
  ;Split into panes (ADE_EditorSplit.inc)
  DefineVariable    sdSplitX,             SDWORD,       0       ;Left edge of the vertical bar, 0 = none
  DefineVariable    sdSplitY,             SDWORD,       0       ;Top edge of the horizontal bar, 0 = none
  DefineVariable    dSplitDrag,           DWORD,        0       ;SPD_xxx while dragging
  DefineVariable    dSplitMoved,          DWORD,        FALSE   ;The drag has started to act
  DefineVariable    dSplitOverlay,        DWORD,        FALSE   ;Bars float above the Editor
  DefineVariable    SplitDragPos,         POINT,        {0, 0}  ;Mouse position at the drag start

  StaticEvent       OnClose,              WM_CLOSE
  StaticEvent       OnCreate,             WM_CREATE
;  StaticEvent       OnEnterSizeMove,      WM_ENTERSIZEMOVE
;  StaticEvent       OnExitSizeMove,       WM_EXITSIZEMOVE
  StaticEvent       OnSetFocus,           WM_SETFOCUS
  RedefineMethod    OnMouseMove,          WPARAM, LPARAM
  RedefineMethod    OnLButtonUp,          WPARAM, LPARAM
  StaticEvent       OnCaptureChanged,     WM_CAPTURECHANGED
  StaticEvent       OnNotify,             WM_NOTIFY       ;Splitter bars

  Embed     Lines,              Collection
  Embed     Displays,           Collection
  ;Caption (ADE_EditorCaption.inc)
  DefineVariable    pBaseTheme,           POINTER,      NULL    ;Frame theme set by SetNCTheme
  DefineVariable    CapTheme,             NC_THEME,     {}      ;The same theme without its caption
  DefineVariable    dCapTop,              DWORD,        0       ;Height of the caption, 0 = hidden
  Embed     Caption,            EditorCaption
  Embed     SplitV,             EditorSplitter          ;Vertical splitter bar (ADE_EditorSplit.inc)
  Embed     SplitH,             EditorSplitter          ;Horizontal splitter bar
  Embed     Actions,            ActionCollection
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object ClientWnd, ADE_ClientWndID, MdiClientWnd             ;MDI client window.
  RedefineMethod    Deserialize,          PDESER_INFO
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER           ;-> Owner
  RedefineMethod    Load,                 $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    Store,                $ObjPtr(Stream)
  StaticMethod      UpdateEditors
  RedefineMethod    WndProc,              DWORD, WPARAM, LPARAM

  StaticEvent       OnDropFiles,          WM_DROPFILES
  StaticEvent       OnEraseBkgnd,         WM_ERASEBKGND
  StaticEvent       OnPaint,              WM_PAINT
  StaticEvent       OnMdiActivate,        WM_MDIACTIVATE    ;Frozen while a child is maximized
  StaticEvent       OnMdiCreate,          WM_MDICREATE
  StaticEvent       OnMdiDestroy,         WM_MDIDESTROY
  StaticEvent       OnMdiNext,            WM_MDINEXT
  StaticEvent       OnTimer,              WM_TIMER          ;CW_THAW_TIMER (Editor.Init)
  StaticEvent       OnGesture,            WM_GESTURE        ;ADE_Touch.inc
  StaticEvent       OnGestureNotify,      WM_GESTURENOTIFY

  DefineVariable    hBackgroundBrush,     HBRUSH,       0   ;Background brush
  DefineVariable    dChildCount,          DWORD,   
  DefineVariable    dUnnamedCount,        DWORD,        0   ;Incremental ID for unnamed ChildWnds
  DefineVariable    dFreezeCount,         DWORD,        0   ;CwLock nesting (no drawing if != 0)
  DefineVariable    dThawPending,         DWORD,        0   ;CwUnlock calls due at CW_THAW_TIMER

  ;Management
  DefineVariable    dFlags,               DWORD,        0

ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ScriptEngine
; Purpose:

Object ScriptEngine, ADE_ScriptEngineID, Streamable
  RedefineMethod    Done
  VirtualMethod     Execute
  StaticMethod      FileLoad,             PSTRINGW
  VirtualMethod     Start
  VirtualMethod     Stop

  DefineVariable    hThread,              HANDLE,       0
  DefineVariable    dFlags,               DWORD,        0
  DefineVariable    pScriptBuffer,        PSTRINGA,     NULL
  DefineVariable    pScriptName,          PSTRINGA,     NULL
  DefineVariable    dScriptLen,           DWORD,        0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  SolutionManager
; Purpose: Implement the solution window (solution, projects, groups and files).

Object SolutionManager, ADE_SolutionManagerID, Window
  StaticMethod      Changed
  StaticMethod      ColorsLoad,           PSTRING                 ;-> ADE.ini
  StaticMethod      ConfigLoad
  RedefineMethod    Done
  StaticMethod      DragEnd
  StaticMethod      FileAdd,              HTREEITEM, PSTRING
  StaticMethod      FindProject,          PSTRING
  StaticMethod      GetCaretGroup
  StaticMethod      GetCaretProject
  StaticMethod      GetGroupByIndex,      HTREEITEM, DWORD
  StaticMethod      GetItemData,          HTREEITEM
  StaticMethod      GetItemFullFileName,  HTREEITEM
  StaticMethod      GetNextFileItem,      HTREEITEM, HTREEITEM
  StaticMethod      GetProjectBaseDir,    HTREEITEM, PSTRING
  StaticMethod      GetProjectCount
  StaticMethod      GetProjectOf,         HTREEITEM
  StaticMethod      GroupNew
  StaticMethod      DragShowProject,      HTREEITEM
  StaticMethod      GroupsCollapse
  StaticMethod      GroupsExpandRestore,  HTREEITEM
  RedefineMethod    Init,                 POINTER, HWND       ;-> Owner, Parent
  StaticMethod      IsDirty
  StaticMethod      IsFileAlreadyPresent, HTREEITEM, PSTRING
  StaticMethod      MarkOpenFiles
  StaticMethod      IsProjectDirty,       HTREEITEM
  StaticMethod      ItemCopy,             HTREEITEM, HTREEITEM, HTREEITEM
  StaticMethod      ItemDelete,           HTREEITEM
  StaticMethod      MarkDirty,            HTREEITEM
  RedefineMethod    OnLButtonUp,          WPARAM, LPARAM
  RedefineMethod    OnMouseMove,          WPARAM, LPARAM
  StaticMethod      ProjectCreateNew
  StaticMethod      ProjectExportAsSolution, HTREEITEM, PSTRING
  StaticMethod      ProjectLoadFrom,      PSTRING, DWORD
  StaticMethod      ProjectPropsGet,      HTREEITEM
  StaticMethod      ProjectPropsSet,      HTREEITEM
  StaticMethod      SolutionPropsGet
  StaticMethod      SolutionPropsSet,     HTREEITEM
  StaticMethod      ProjectRemove,        HTREEITEM
  StaticMethod      ProjectSave,          HTREEITEM
  StaticMethod      ProjectSaveTo,        HTREEITEM, PSTRING
  StaticMethod      ProjItemInsert,       HANDLE, HANDLE, PSTRING, PSTRING, DWORD, DWORD, HWND
  StaticMethod      SetColors
  StaticMethod      SolutionClose
  StaticMethod      SolutionCreateNew,    PSTRING
  StaticMethod      SolutionEnsure
  StaticMethod      SolutionLoadFrom,     PSTRING
  StaticMethod      SolutionSave
  StaticMethod      SolutionSaveTo,       PSTRING
  StaticMethod      SolutionWrite,        PSTRING, HTREEITEM
  StaticMethod      UpdateGui
  StaticMethod      WorkspaceLoad,        $ObjPtr(Stream)
  StaticMethod      WorkspaceStore,       $ObjPtr(Stream)
  StaticMethod      Zoom,                 DWORD, DWORD        ;Factor (ZOOM_FACTOR_INIT = 100%), by user
  StaticMethod      HasFocus
;  RedefineMethod    WndProc,              DWORD, WPARAM, LPARAM
  StaticMethod      Startup

  VirtualEvent      OnContextMenu,        WM_CONTEXTMENU
  VirtualEvent      OnCreate,             WM_CREATE
  VirtualEvent      OnNotify,             WM_NOTIFY
  RedefineMethod    OnSize,               WPARAM, LPARAM       ;Layout (not in WM_PAINT: no flicker)

  ;Transfer buffers for the ItemPropsDialog (ProjectPropsGet/Set, SolutionPropsGet/Set and
  ;  ProjectCreateNew)
  DefineVariable    pProjName,            PSTRING,      NULL
  DefineVariable    pProjFileName,        PSTRING,      NULL
  DefineVariable    pProjDirPath,         PSTRING,      NULL
  DefineVariable    pProjDescription,     PSTRING,      NULL
  DefineVariable    dReqMainVersion,      DWORD,        1
  DefineVariable    dMinSubVersion,       DWORD,        0

  DefineVariable    dFlags,               DWORD,        0
  DefineVariable    dDragging,            DWORD,        FALSE
  DefineVariable    hDragSrcItem,         HTREEITEM,    0
  DefineVariable    hDragImgList,         HIMAGELIST,   0         ;Drag image (TVM_CREATEDRAGIMAGE)
  DefineVariable    hDragCopyImgList,     HIMAGELIST,   0         ;Drag image with "+" (CONTROL = copy)
  DefineVariable    dDragCopy,            DWORD,        FALSE     ;TRUE: the "+" image is shown
  DefineVariable    hEdit,                HWND,         0         ;TreeView item Edit control
  DefineVariable    pActiveFileName,      PSTRING,      NULL      ;MarkOpenFiles only
  DefineVariable    hSavedFirstVisible,   HTREEITEM,    0         ;GroupsCollapse/GroupsExpandRestore
  DefineVariable    hDragProject,         HTREEITEM,    0         ;DragShowProject: expanded project
  DefineVariable    pBookmarks,           POINTER,      NULL      ;BOOKMARK table (ADE_Bookmarks.inc)

  DefineVariable    ForeColor,            COLORREF,     DefaultSlnFG    ;Colors in use (SetColors)
  DefineVariable    BackColor,            COLORREF,     DefaultSlnBG
  DefineVariable    LineColor,            COLORREF,     DefaultSlnLN
  DefineVariable    CfgForeColor,         COLORREF,     DefaultSlnFG    ;Colors of ADE.ini, used
  DefineVariable    CfgBackColor,         COLORREF,     DefaultSlnBG    ;  when high contrast is off
  DefineVariable    CfgLineColor,         COLORREF,     DefaultSlnLN
  DefineVariable    dInitialWidth,        DWORD,        200       ;Default
  DefineVariable    dAlignRight,          DWORD,        FALSE     ;[Application] SlnMgrAlign=Right
  DefineVariable    dZoomFactor,          DWORD,        ZOOM_FACTOR_INIT  ;Solution file: "Zoom"
  DefineVariable    hZoomFont,            HFONT,        0         ;Zoomed tree font
  DefineVariable    dZoomDpi,             DWORD,        0         ;dAdeDpi of hZoomFont
  DefineVariable    dIconSize,            DWORD,        16        ;Icon size of the tree [px] (zoom)
  DefineVariable    BaseLogFont,          LOGFONT,      {}        ;Tree font at 100%
  DefineVariable    dBaseFontValid,       DWORD,        FALSE

  Embed     TView,              WinPrimer                       ;NeoTreeView
  Embed     IconImageList,      MaskedImageList
  Embed     DragDrop,           Component
  Embed     DefaultGroups,      %StrCollection          ;New default Groups
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ItemPropsDialog
; Purpose: Implement the properties dialog of a project or of the solution.

IPD_PROJECT_NEW     equ   0                             ;ItemPropsDialog.dMode
IPD_PROJECT         equ   1
IPD_SOLUTION        equ   2

Object ItemPropsDialog, ADE_ProjPropsDialogID, AdeDialogModal
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  StaticMethod      GetDirectoryName
  RedefineMethod    Init,                 POINTER, HWND
  RedefineMethod    OnCommand,            WPARAM, LPARAM

  DefineVariable    dMode,                DWORD,        IPD_PROJECT   ;IPD_xxx
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  FilePropsDialog
; Purpose: Implement a file properties dialog.

Object FilePropsDialog, ADE_FilePropsDialogID, AdeDialogModal
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  StaticMethod      GetFileName
  RedefineMethod    Init,                 POINTER, HWND, HTREEITEM
  RedefineMethod    OnCommand,            WPARAM, LPARAM

  DefineVariable    hItem,                HTREEITEM
ObjectEnd

; --------------------------------------------------------------------------------------------------

FDS_CURRENT_FILE    equ   0
FDS_OPEN_FILES      equ   1
FDS_PROJECT_FILES   equ   2                         ;Current project
FDS_SOLUTION_FILES  equ   3                         ;All projects of the solution
FDS_ALL_FILES       equ   4                         ;Open files + solution files

WM_FDLG_UPDATESCOPE equ   WM_APP + 100              ;Posted to the FindDialog when Editors open/close
WM_ADE_CHECKFILES   equ   WM_APP + 101              ;Posted to the Application to check the open files
WM_ADE_OPENMARKS    equ   WM_APP + 102              ;Posted to the Application: bold open files in the tree
WM_ADE_OPENARG      equ   WM_APP + 103              ;Posted to the Application: open an argument (lParam)
WM_ADE_FRAMETHEME   equ   WM_APP + 104              ;Posted to the Application: update the frame theme
WM_ADE_CODETIPS     equ   WM_APP + 105              ;Posted to the Application: scan for code tips
WM_ADE_OUTPUTTB     equ   WM_APP + 106              ;Posted to the Application: update the Output toolbar
WM_ADE_METRICS      equ   WM_APP + 107              ;Posted to the Application: toolbars/statusbar again
WM_ADE_HIGHCONTRAST equ   WM_APP + 108              ;Posted to the Application: high contrast state/colors
WM_ADE_TOUCHCMD     equ   WM_APP + 109              ;Posted to the Application: gesture command
WM_ADE_DEBUG        equ   WM_APP + 110              ;Posted to the Application: event of the debugger
WM_ADE_GIT          equ   WM_APP + 111              ;Posted to the Application: a git job has ended
ADE_COPYDATA_OPEN   equ   4F454441h                 ;WM_COPYDATA dwData "ADEO": open "file[:line[:col]]"

FDO_MATCH_CASE      equ   BIT00
FDO_WHOLE_WORD      equ   BIT01
FDO_USE_REGEX       equ   BIT02

FDD_DOWN            equ   0
FDD_UP              equ   1
FDD_ALL             equ   2

Object FindDialog, , AdeDialogModeless
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  StaticMethod      Find
  StaticMethod      FindFirstMatch,       $ObjPtr(Editor), PSTRING
  StaticMethod      FindNextMatch,        $ObjPtr(Editor), PSTRING
  StaticMethod      GetNextProjFile,      HWND, HTREEITEM
  StaticMethod      Replace
  StaticMethod      ReplaceAll
  StaticMethod      ReplaceAllIn,         $ObjPtr(Editor), PSTRING, PSTRING
  StaticMethod      ReplaceSelection,     $ObjPtr(Editor), PSTRING, DWORD
  StaticMethod      SetScopeRadio,        DWORD
  StaticMethod      StoreCaret,           $ObjPtr(Editor)
  StaticMethod      UpdateDirectionCtls
  StaticEvent       OnUpdateScope,        WM_FDLG_UPDATESCOPE
  StaticEvent       OnContextMenu,        WM_CONTEXTMENU    ;Hold on "Find" (ADE_Touch.inc)
  StaticMethod      Help
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER
  RedefineMethod    OnActivate,           WPARAM, LPARAM
  RedefineMethod    OnCommand,            WPARAM, LPARAM
  RedefineMethod    OnDestroy,            WPARAM, LPARAM
  RedefineMethod    OnInitDialog,         WPARAM, LPARAM

  DefineVariable    Choices,              FINDDLGCHOICES,  {FDS_CURRENT_FILE, 0, FDD_DOWN}
  DefineVariable    hEditor,              HWND,         0
  DefineVariable    hFileItem,            HTREEITEM,    0
  DefineVariable    hScopeItem,           HTREEITEM,    0             ;Project or solution item

  DefineVariable    SrchBeg,              LOCATION,     {}
  DefineVariable    SrchEnd,              LOCATION,     {}
  DefineVariable    LastCaret,            LOCATION,     {}            ;Caret after the last match
  DefineVariable    dSavedScope,          DWORD,        -1            ;Scope before auto switch
  DefineVariable    dContinue,            DWORD,        FALSE
  DefineVariable    dContinueSameEditor,  DWORD,        FALSE
  DefineVariable    dAllPhase,            DWORD,        0             ;"All files": 0 = open, 1 = solution

  Embed     FindStrings,        %StrCollection
  Embed     ReplStrings,        %StrCollection
  Embed     EditorWndHandles,   XWCollection
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  SimpleInputDialog
; Purpose: Implement a SimpleInput dialog.

Object FileAssocDialog,, AdeDialogModal                    ;File > File associations (ADE_FileAssoc.inc)
  RedefineMethod    CtlsSet
  RedefineMethod    Init,                 POINTER, HWND
  RedefineMethod    OnCommand,            WPARAM, LPARAM
  StaticMethod      AddExtension
  StaticMethod      Apply
  StaticMethod      CheckAll,             DWORD
  StaticMethod      RowInsert,            DWORD
  StaticMethod      RowUpdate,            DWORD
  StaticMethod      StatusUpdate

  VirtualEvent      OnNotify,             WM_NOTIFY
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object SimpleInputDialog, ADE_SimpleInputDialogID, AdeDialogModal
  RedefineMethod    Done
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Init,                 POINTER, HWND, PSTRINGA, PSTRINGA
  RedefineMethod    OnCommand,            WPARAM, LPARAM

  DefineVariable    pResult,              PSTRINGA,     NULL
  DefineVariable    pMessage,             PSTRINGA,     NULL
  DefineVariable    pCaption,             PSTRINGA,     NULL
  DefineVariable    pDefault,             PSTRINGA,     NULL      ;Preset text (own copy)
  DefineVariable    pOkText,              PSTRINGA,     NULL      ;Text of the OK button (own copy)
  DefineVariable    dBack,                DWORD,        FALSE     ;Show "< Back"
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     CodeTipList
; Purpose:    Hash table of "Key=Value" code tip entries (ADE_CodeTips.inc).

Object CodeTipList, ADE_CodeTipListID, Primer
  RedefineMethod    Done
  StaticMethod      Find,                 POINTER, DWORD, DWORD, DWORD  ;-> Chars, Count, CaseSens, CTK_xxx
  StaticMethod      HashInsert,           POINTER                       ;-> CTENTRY
  StaticMethod      HashReset,            DWORD                         ;Expected entries
  StaticMethod      Load,                 PSTRING                       ;-> List file name

  DefineVariable    pText,                POINTER,      NULL      ;Text of a list file
  DefineVariable    pEntries,             POINTER,      NULL      ;CTENTRY array of a list file
  DefineVariable    pBuckets,             POINTER,      NULL      ;Hash buckets (dMask + 1)
  DefineVariable    dCount,               DWORD,        0         ;Hashed entries
  DefineVariable    dMask,                DWORD,        0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     CodeTipFile
; Purpose:    Definitions and includes of a scanned source file (ADE_CodeTips.inc).

Object CodeTipFile, ADE_CodeTipFileID, Primer
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER, PSTRING              ;-> Owner, -> Full file name
  StaticMethod      Scan,                 PSTRING                       ;-> ObjAsm path

  DefineVariable    pFileName,            PSTRING,      NULL      ;Full file name (StrNew)
  DefineVariable    Stamp,                FILESTAMP,    {}        ;File version when scanned
  DefineVariable    dMark,                DWORD,        FALSE     ;Used by the current Refresh
  DefineVariable    pText,                POINTER,      NULL      ;Keys and values
  DefineVariable    pEntries,             POINTER,      NULL      ;CTENTRY array
  DefineVariable    dCount,               DWORD,        0         ;Number of entries
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     CodeTips
; Purpose:    API argument and structure tips: Windows lists, project scan and tooltip
;             (ADE_CodeTips.inc).

Object CodeTips, ADE_CodeTipsID, Primer
  StaticMethod      Block,                POINTER, POINTER, DWORD, POINTER, DWORD, DWORD
  StaticMethod      BuildStruct,          POINTER
  RedefineMethod    Done
  StaticMethod      FindApi,              POINTER, DWORD
  StaticMethod      FindApiDirect,        POINTER, DWORD
  StaticMethod      FindStruct,           POINTER, DWORD, DWORD
  RedefineMethod    Init,                 POINTER
  StaticMethod      Refresh
  StaticMethod      RequestRefresh
  StaticMethod      StructResolve,        POINTER
  StaticMethod      TipCreate
  StaticMethod      TipHide
  StaticMethod      TipShow,              POINTER, DWORD, POINTER, DWORD, DWORD
  StaticMethod      TipUpdate,            POINTER, DWORD                ;-> EditorView, Typed char
  StaticMethod      TipViewGone,          POINTER                       ;-> EditorView
  StaticMethod      Visit,                PSTRING, DWORD

  Embed     ApiList,            CodeTipList                 ;ADE_WinAPI.adelst
  Embed     StructList,         CodeTipList                 ;ADE_WinStructs.adelst
  Embed     IfcList,            CodeTipList                 ;ADE_WinIfcs.adelst
  Embed     ProjList,           CodeTipList                 ;Entries of the scanned files
  Embed     Files,              Collection                  ;CodeTipFile objects

  DefineVariable    pOaPath,              PSTRING,      NULL      ;OBJASM_PATH with "\" (StrNew)
  DefineVariable    dRefreshPosted,       DWORD,        FALSE     ;WM_ADE_CODETIPS is pending
  DefineVariable    dChanged,             DWORD,        FALSE     ;Refresh: a file was (re)scanned or removed
  DefineVariable    hTip,                 HWND,         0         ;Tracking tooltip
  DefineVariable    hTipFont,             HFONT,        0         ;Font of hTip
  DefineVariable    pTipView,             POINTER,      NULL      ;EditorView showing the tip
  DefineVariable    pTipEntry,            POINTER,      NULL      ;Shown CTENTRY
  DefineVariable    dTipActive,           DWORD,        FALSE     ;hTip is shown
  DefineVariable    dTipMode,             DWORD,        0         ;CT_MODE_xxx
  DefineVariable    dTipLine,             DWORD,        0         ;Line index of the tip
  DefineVariable    dTipAnchor,           DWORD,        0         ;Char index of the name
  DefineVariable    dTipArg,              DWORD,        0         ;Marked argument (1 based), 0 = none
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     CodeComplete
; Purpose:    Member completion list after "." (ADE_CodeComplete.inc).

Object CodeComplete, ADE_CodeCompleteID, Primer
  StaticMethod      Close
  StaticMethod      Commit
  RedefineMethod    Done
  StaticMethod      Fill
  StaticMethod      FindLocal,            POINTER, POINTER, DWORD       ;-> EditorView, -> Name, Length
  StaticMethod      OnDot,                POINTER                       ;-> EditorView
  StaticMethod      OnIdent,              POINTER, DWORD                ;-> EditorView, Min. length
  StaticMethod      OnKey,                POINTER, DWORD, DWORD         ;-> EditorView, VK, Control
  StaticMethod      Open,                 POINTER, DWORD                ;-> EditorView, Dot index
  StaticMethod      Resolve,              POINTER, POINTER, DWORD       ;-> EditorView, -> Line, Dot index
  StaticMethod      ResolveType,          POINTER, DWORD                ;-> Type name, Length
  StaticMethod      Update,               POINTER                       ;-> EditorView
  StaticMethod      ViewGone,             POINTER                       ;-> EditorView

  DefineVariable    hPopup,               HWND,         0         ;Popup window (list + footer)
  DefineVariable    hList,                HWND,         0         ;Owner drawn list box (child)
  DefineVariable    hListFont,            HFONT,        0         ;Font of hList
  DefineVariable    pView,                POINTER,      NULL      ;EditorView of the open list
  DefineVariable    dActive,              DWORD,        FALSE     ;The list is open
  DefineVariable    dLine,                DWORD,        0         ;Line index of the "."
  DefineVariable    dStart,               DWORD,        0         ;Char index behind the "."
  DefineVariable    dEatSpace,            DWORD,        FALSE     ;Drop the WM_CHAR of <CTRL>+<SPACE>
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object Application, AsmDevEnvID, AdeFrame                         ;MDI application.
  StaticMethod      ChangeLanguage,       DWORD                 ;IDLANG_XXX
  StaticMethod      ColorsReload                        ;Colors of ADE.ini at runtime (Setup)
  StaticMethod      ConfigLoad
  RedefineMethod    Deserialize,          PDESER_INFO
  RedefineMethod    Done
  StaticMethod      DpiApply,             DWORD, DWORD          ;New DPI, by WM_DPICHANGED
  StaticMethod      EditorsCloseAll                     ;File > Close all (ADE_Workspace.inc)
  StaticMethod      EditorsDestroy,       DWORD         ;Close without drawing in between
  StaticMethod      Execute,              PSTRING
  StaticMethod      FindEditorByFileName, PSTRING
  StaticMethod      GetActiveChild
  StaticMethod      GetActiveEditor
  RedefineMethod    Init
  StaticMethod      LaunchEditor,         PSTRING, DWORD
  StaticMethod      ManageGuiCmds,        HWND
  RedefineMethod    OnSettingChange,      WPARAM, LPARAM        ;WinPrimer event (high contrast)
  RedefineMethod    Layout
  RedefineMethod    OnSysColorChange,     WPARAM, LPARAM        ;WinPrimer event (high contrast)
  RedefineMethod    OnThemeChanged,       WPARAM, LPARAM        ;WinPrimer event (theme, contrast)
  StaticMethod      FileDialogOpen,       POINTER, POINTER, DWORD, DWORD
  StaticMethod      FileDialogSave,       POINTER, POINTER, POINTER, DWORD, DWORD, PSTRING, PSTRING
  StaticMethod      OpenArgument,         PSTRING
  StaticMethod      RequestOpenMarks
  StaticMethod      ProjectOpen,          PSTRING
  StaticMethod      ProjectSave
  StaticMethod      SolutionQuerySave
  StaticMethod      SolutionSaveAs
  StaticMethod      WorkspaceClose,       DWORD
  StaticMethod      WorkspaceHasContent
  StaticMethod      WorkspaceHash
  StaticMethod      WorkspaceIsDirty
  StaticMethod      WorkspaceLoad,        $ObjPtr(Stream)
  StaticMethod      WorkspaceLoadDialog
  StaticMethod      WorkspaceOpen,        PSTRING
  StaticMethod      WorkspaceSwitch,      PSTRING
  StaticMethod      WorkspaceSaveAs
  StaticMethod      WorkspaceSetName,     PSTRING
  StaticMethod      WorkspaceSave,        PSTRING
  StaticMethod      WorkspaceStore,       $ObjPtr(Stream)
  StaticMethod      WorkspaceUpdateMenu,  HMENU
  StaticMethod      Startup
  StaticMethod      StatusbarHelp,        PSTRING               ;-> Help string

  StaticEvent       OnActivateApp,        WM_ACTIVATEAPP
  StaticEvent       OnCheckFiles,         WM_ADE_CHECKFILES
  StaticEvent       OnOpenMarks,          WM_ADE_OPENMARKS
  StaticEvent       OnClose,              WM_CLOSE, WM_QUERYENDSESSION
  StaticEvent       OnCommand,            WM_COMMAND
  StaticEvent       OnCopyData,           WM_COPYDATA
  StaticEvent       OnOpenArg,            WM_ADE_OPENARG
  StaticEvent       OnFrameTheme,         WM_ADE_FRAMETHEME
  StaticEvent       OnMetricsRefresh,     WM_ADE_METRICS
  StaticEvent       OnHighContrast,       WM_ADE_HIGHCONTRAST   ;ADE_Contrast.inc
  StaticEvent       OnCodeTips,           WM_ADE_CODETIPS
  StaticEvent       OnOutputTb,           WM_ADE_OUTPUTTB
  StaticEvent       OnTouchCmd,           WM_ADE_TOUCHCMD   ;ADE_Touch.inc
  StaticEvent       OnDebug,              WM_ADE_DEBUG      ;ADE_Debugger.inc
  StaticEvent       OnGit,                WM_ADE_GIT        ;ADE_GitHub.inc
  RedefineMethod    OnCreate,             WPARAM, LPARAM
  RedefineMethod    OnDestroy,            WPARAM, LPARAM
  RedefineMethod    OnDpiChanged,         WPARAM, LPARAM
  RedefineMethod    OnEraseBkgnd,         WPARAM, LPARAM
  StaticEvent       OnLuaFinished,        SEM_SCRIPT_FINISHED
  StaticEvent       OnNotify,             WM_NOTIFY
  StaticEvent       OnInitMenuPopup,      WM_INITMENUPOPUP
  StaticEvent       OnTimer,              WM_TIMER


  DefineVariable    dReqMainVersion,      DWORD,        1
  DefineVariable    dMinSubVersion,       DWORD,        0
  DefineVariable    dLangID,              DWORD,        IDLANG_ENGLISH
  DefineVariable    hMenuInit,            HMENU,        0
  DefineVariable    hMenuChild,           HMENU,        0
  DefineVariable    hMenuChildWnd,        HMENU,        0
  DefineVariable    hMenuContextEditor,   HMENU,        0
  DefineVariable    hMenuContextProject,  HMENU,        0
  DefineVariable    pAlignRes,            POINTER,      NULL      ;Editor context menu: EditorResources
  DefineVariable    dAlignCol,            DWORD,        0         ;  and column (0-based) of the click
  DefineVariable    dFlags,               DWORD,        0

  DefineVariable    PrintMargin,          RECT,         {2000, 1500, 1500, 1500}  ;1/100 mm
  DefineVariable    dPrintFontSize,       DWORD,        10        ;[Application] PrintFontSize [pt]
  DefineVariable    hDevMode,             HGLOBAL,      0
  DefineVariable    hDevNames,            HGLOBAL,      0

  DefineVariable    dNewFileTypeDefault,  DWORD,        ECT_ASM
  DefineVariable    dOutputLocation,      DWORD,        OUTLOC_PROJECT   ;OUTLOC_xxx
  DefineVariable    dCheckingFiles,       DWORD,        FALSE     ;OnCheckFiles is running
  DefineVariable    pIniFile,             PSTRING,      NULL      ;Full name of ADE.ini (MStr)
  DefineVariable    dMruSize,             DWORD,        MRU_DEFAULT_SIZE  ;Entries per MRU list
  DefineVariable    pBackupDir,           PSTRING,      NULL      ;[Application] BackupDir (StrNew)
  DefineVariable    dOpenMarksPosted,     DWORD,        FALSE     ;WM_ADE_OPENMARKS is pending
  DefineVariable    dFrameThemePosted,    DWORD,        FALSE     ;WM_ADE_FRAMETHEME is pending
  DefineVariable    dOutputTbPosted,      DWORD,        FALSE     ;WM_ADE_OUTPUTTB is pending
  DefineVariable    dMetricsPosted,       DWORD,        FALSE     ;WM_ADE_METRICS is pending
  DefineVariable    dHcPosted,            DWORD,        FALSE     ;WM_ADE_HIGHCONTRAST is pending
  DefineVariable    pFrameTheme,          POINTER,      NULL      ;NC theme of the frame window
  DefineVariable    dBackupInterval,      DWORD,        10        ;[Application] BackupInterval [min], 0 = off
  DefineVariable    pWspFile,             PSTRING,      NULL      ;Current workspace file or NULL
  DefineVariable    dWspFrozen,           DWORD,        FALSE     ;Main window not drawn (AppFreeze)
  DefineVariable    dFrameFreeze,         DWORD,        0         ;AppFreeze nesting
  DefineVariable    FreezeRect,           RECT,         {0,0,0,0} ;Main window position at AppFreeze
  DefineVariable    dWspHash,             DWORD,        0         ;State hash when saved or loaded
  DefineVariable    dMdiButtons,          DWORD,        FALSE     ;TRUE = a MDI child is maximized
  DefineVariable    dViewHide,            DWORD,        0         ;VWH_xxx: hidden parts (View menu)
  DefineVariable    dSlnWidth,            DWORD,        0         ;Solution Manager width (right aligned)
  DefineVariable    dSplitterMove,        DWORD,        FALSE     ;Layout is called by the main splitter

  ;UI elements
  Embed     IconImageList,      MaskedImageList
  Embed     RBar,               AdeRebar
  Embed     SBar,               AdeStatusbar
  Embed     TbFile,             AdeToolbar
  Embed     TbEdit,             AdeToolbar
  Embed     TbWindow,           AdeToolbar
  Embed     TbOutput,           AdeToolbar
  Embed     TbDebug,            AdeToolbar
  Embed     TbGitHub,           AdeToolbar
  Embed     Menu,               AdeMenu
  Embed     SlnMgr,             SolutionManager
  Embed     SplitterVert,       AdeSplitter
  Embed     MdiButtons,         AdeMdiButtons
  Embed     SharedResources,    EditorSharedResources
  Embed     AsmEditorResources, EditorResources
  Embed     ResEditorResources, EditorResources
  Embed     TxtEditorResources, EditorResources
  Embed     OutEditorResources, EditorResources         ;Output pane (ADE_Output.adeout)
  Embed     FindDlg,            FindDialog

  Embed     FileTypes,          FileTypeCollection

  Embed     ScriptHost,         ScriptEngine
  Embed     Tips,               CodeTips                    ;API argument and structure tips
  Embed     Compl,              CodeComplete                ;Member completion list
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object SetupPage,, AdeDialogModeless                       ;A tab of the setup dialog
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    OnCommand,          WPARAM, LPARAM

  VirtualEvent      OnContextMenu,      WM_CONTEXTMENU
  VirtualEvent      OnDrawItem,         WM_DRAWITEM

  DefineVariable    pItems,             POINTER,  NULL      ;-> SETUPITEM table
  DefineVariable    pPrefix,            PSTRING,  NULL      ;Section prefix ("ASM", ...) or NULL
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object KeysPage,, AdeDialogModeless                        ;Setup > Keys (ADE_Keys.inc)
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    OnCommand,          WPARAM, LPARAM

  VirtualEvent      OnNotify,           WM_NOTIFY
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object SetupDialog,, AdeDialogModal
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER, HWND
  RedefineMethod    OnCommand,            WPARAM, LPARAM
  RedefineMethod    OnInitDialog,         WPARAM, LPARAM
  StaticEvent       OnNotify,             WM_NOTIFY         ;Page of the selected tab
  StaticEvent       OnGesture,            WM_GESTURE        ;Swipe = page (ADE_Touch.inc)
  StaticEvent       OnGestureNotify,      WM_GESTURENOTIFY

  Embed     TabControl,       WinPrimer                          ;NeoTab
  Embed     PageGeneral,      SetupPage
  Embed     PageSolution,     SetupPage
  Embed     PageFileTypes,    SetupPage
  Embed     PageAsm,          SetupPage
  Embed     PageRes,          SetupPage
  Embed     PageTxt,          SetupPage
  Embed     PageOut,          SetupPage
  Embed     PageGitHub,       SetupPage
  Embed     PageKeys,         KeysPage
ObjectEnd

; --------------------------------------------------------------------------------------------------

DbgEditorMembers macro InstanceReg, Dest
  DbgHex InstanceReg, "Editor Instance", Dest
  DbgBin [InstanceReg].$Obj(Editor).dFlags,, Dest
  DbgHex [InstanceReg].$Obj(Editor).pResources,, Dest
  DbgDec [InstanceReg].$Obj(Editor).dVisLineCount,, Dest
  DbgDec [InstanceReg].$Obj(Editor).dMaxLineCharCount,, Dest
  DbgLine Dest
  DbgHex [InstanceReg].$Obj(Editor).SelectionRange.pBegSelInfo,, Dest
  DbgHex [InstanceReg].$Obj(Editor).SelectionRange.pEndSelInfo,, Dest

  lea xdi, [InstanceReg].$Obj(Editor).SelectionFst
  DbgHex xdi, "SelectionFst", Dest
  DbgDec [InstanceReg].$Obj(Editor).SelectionFst.dCharIndex,, Dest
  DbgDec [InstanceReg].$Obj(Editor).SelectionFst.dLineIndex,, Dest
  OCall [InstanceReg].$Obj(Editor).Lines::Collection.ItemAt, [InstanceReg].$Obj(Editor).SelectionFst.dLineIndex
  .if xax != NULL
    mov xdi, xax
    DbgStr [xdi].$Obj(EditorLine).pBuffer,, Dest
  .endif

  lea xdi, [InstanceReg].$Obj(Editor).SelectionLst
  DbgHex xdi, "SelectionLst", Dest
  DbgDec [InstanceReg].$Obj(Editor).SelectionLst.dCharIndex,, Dest
  DbgDec [InstanceReg].$Obj(Editor).SelectionLst.dLineIndex,, Dest
  OCall [InstanceReg].$Obj(Editor).Lines::Collection.ItemAt, [InstanceReg].$Obj(Editor).SelectionLst.dLineIndex
  .if xax != NULL
    mov xdi, xax
    DbgStr [xdi].$Obj(EditorLine).pBuffer,, Dest
  .endif

  DbgDec [InstanceReg].$Obj(Editor).dSelectionVisLineCnt,, Dest

  DbgStr [InstanceReg].$Obj(Editor).pHilitedWord,, Dest
  DbgDec [InstanceReg].$Obj(Editor).dHilitedLen,, Dest
endm

DbgEditorDisplayMembers macro InstanceReg, Dest
  DbgHex InstanceReg, "Display Instance", Dest
  DbgHex [InstanceReg].$Obj(EditorDisplay).pResources,, Dest
endm

DbgEditorViewMembers macro InstanceReg, Dest
  DbgHex InstanceReg, "View Instance", Dest
  DbgHex [InstanceReg].$Obj(EditorView).CaretLocation.dLineIndex,, Dest
  mov xcx, [InstanceReg].$Obj(EditorView).pEditor
  OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, [InstanceReg].$Obj(EditorView).CaretLocation.dLineIndex
  .if xax != NULL
    mov xdi, xax
    DbgStr [xdi].$Obj(EditorLine).pBuffer,, Dest
  .endif
  DbgDec [InstanceReg].$Obj(EditorView).CaretLocation.dCharIndex,, Dest
  DbgDec [InstanceReg].$Obj(EditorView).CaretLocation.dLineIndex,, Dest
  DbgLine Dest
  DbgHex [InstanceReg].$Obj(EditorView).FirstVisChar.dLineIndex,, Dest
  mov xcx, [InstanceReg].$Obj(EditorView).pEditor
  OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, [InstanceReg].$Obj(EditorView).FirstVisChar.dLineIndex
  .if xax != NULL
    mov xdi, xax
    DbgStr [xdi].$Obj(EditorLine).pBuffer,, Dest
  .endif
  DbgDec [InstanceReg].$Obj(EditorView).dFirstVisLineCount,, Dest
  DbgDec [InstanceReg].$Obj(EditorView).FirstVisChar.dCharIndex,, Dest
  DbgDec [InstanceReg].$Obj(EditorView).FirstVisChar.dLineIndex,, Dest
  DbgDec [InstanceReg].$Obj(EditorView).dLockedCharIndex,, Dest
  DbgDec [InstanceReg].$Obj(EditorView).dCharMaxFullVis,, Dest
  DbgDec [InstanceReg].$Obj(EditorView).dLineMaxFullVis,, Dest
  DbgBin [InstanceReg].$Obj(EditorView).dFlags,, Dest
endm

DbgEditor macro InstanceReg, InfoText, Dest
  if DEBUGGING
    DbgSaveContext
    DbgClearTxt Dest
    DbgEditorMembers InstanceReg, Dest
    DbgLoadContext
  endif
endm

DbgEditorDisplay macro InstanceReg, InfoText, Dest
  if DEBUGGING
    DbgSaveContext
    DbgClearTxt Dest
    DbgEditorDisplayMembers InstanceReg, Dest
    DbgLine2 Dest
    lea xbx, [InstanceReg].$Obj(EditorDisplay).View
    DbgEditorViewMembers xbx, Dest
    DbgLine2 Dest
    mov xbx, [xbx].$Obj(EditorView).pOwner
    mov xbx, [xbx].$Obj(EditorDisplay).pOwner
    DbgEditorMembers xbx, Dest
    DbgLoadContext
  endif
endm

DbgEditorView macro InstanceReg, InfoText, Dest
  if DEBUGGING
    DbgSaveContext
    DbgClearTxt Dest
    DbgEditorViewMembers InstanceReg, Dest
    DbgLine2 Dest
    mov xbx, [InstanceReg].$Obj(EditorView).pOwner
    DbgEditorDisplayMembers xbx, Dest
    DbgLine2 Dest
    mov xbx, [xbx].$Obj(EditorDisplay).pOwner
    DbgEditorMembers xbx, Dest
    DbgLoadContext
  endif
endm

DbgEditorLine macro InstanceReg, InfoText, Dest
  if DEBUGGING
    DbgSaveContext
    DbgClearTxt Dest
    DbgHex InstanceReg, "Instance", Dest
    DbgHex [InstanceReg].$Obj(EditorLine).pBuffer,, Dest
    DbgStrW [InstanceReg].$Obj(EditorLine).pBuffer,, Dest
    DbgDec [InstanceReg].$Obj(EditorLine).dCharCapacity,, Dest
    DbgDec [InstanceReg].$Obj(EditorLine).dLength,, Dest
    DbgDec [InstanceReg].$Obj(EditorLine).Selection.dBegIndex,, Dest
    DbgDec [InstanceReg].$Obj(EditorLine).Selection.dEndIndex,, Dest
    DbgDec [InstanceReg].$Obj(EditorLine).dBookmark,, Dest
    DbgBin [InstanceReg].$Obj(EditorLine).dFlags,, Dest
    DbgLine Dest
    mov xbx, [InstanceReg].$Obj(EditorLine).pOwner
    DbgEditorMembers xbx, Dest
    DbgLoadContext
  endif
endm

; --------------------------------------------------------------------------------------------------

include ADE_Dpi.inc                                     ;Per monitor DPI support
include ADE_Contrast.inc                                ;Windows high contrast support
include ADE_FindLog.inc                                 ;Find timing log (temporary)
include ADE_Messages.inc                                ;Language dependent message boxes
include ADE_Translate.inc                               ;Fixed GUI texts in the ADE language
include ADE_MStr.inc                                    ;Dynamic string helpers (no stack buffers)
include ADE_Helper.inc
include ADE_About.inc
include ADE_SolutionManager.inc
include ADE_SolutionManager_IDropTarget.inc
include ADE_ItemPropsDialog.inc
include ADE_FilePropsDialog.inc
include ADE_MRU.inc
include ADE_Application.inc
include ADE_FrameMenu.inc                               ;Menu bar in the caption
include ADE_EditorSharedResources.inc
include ADE_EditorResources.inc
include ADE_ClientWnd.inc
include ADE_ChildWnd.inc
include ADE_Regex.inc                                   ;PCRE2 for Find/Replace
include ADE_Editor.inc
include ADE_SetupDialog.inc
include ADE_Keys.inc                                    ;Key manager (after the Sup* helpers)
include ADE_ActionCollection.inc
include ADE_KeywordGroupCollection.inc
include ADE_KeywordCollection.inc
include ADE_FileTypeCollection.inc
include ADE_EditorDisplay.inc
include ADE_EditorSplit.inc
include ADE_EditorCaption.inc                           ;Caption with a toolbar
include ADE_Workspace.inc
include ADE_WordWrap.inc                                ;Word wrap of the editors
include ADE_EditorView_1.inc
include ADE_EditorView_2.inc
include ADE_EditorLine.inc
include ADE_Undo.inc
include ADE_Autocomplete.inc
include ADE_CodeTips.inc                                ;API argument and structure tips
include ADE_CodeComplete.inc                            ;Member completion list
include ADE_Backup.inc
include ADE_Print.inc
include ADE_EditorFolding.inc
include ADE_FindDialog.inc
include ADE_SimpleInputDialog.inc
include ADE_ScriptProcs.inc
include ADE_ScriptCanvas.inc                            ;Canvas window (Lua)
include ADE_ScriptNet.inc                               ;Http.Request, secrets (Lua)
include ADE_ScriptEngine.inc
include ADE_Bookmarks.inc
include ADE_AddToProject.inc
include ADE_GlobalScripts.inc                           ;Scripts without a project
include ADE_FileAssoc.inc                               ;File associations dialog
include ADE_Touch.inc                                   ;Touch gestures
include ADE_Debugger.inc                                ;Debugger (dbgeng.dll)
include ADE_Breakpoints.inc                             ;Breakpoints stored in the project files
include ADE_DbgWnd.inc                                  ;Debugger window: registers, locals, globals
include ADE_DocTabs.inc                                 ;Document tabs (prototype)
include ADE_Explorer.inc                                ;Explorer view of the left panel
include ADE_ScrollMap.inc                               ;Code map and marks of the scrollbar
include ADE_Git.inc                                     ;GitHub tool: git.exe in the background
include ADE_GitView.inc                                 ;GitHub tool: list of files, changes, commits
include ADE_GitHub.inc                                  ;GitHub tool: panel, windows and commands
include ADE_GitText.inc                                 ;GitHub tool: text files that git calls binary
include ADE_GitFilter.inc                               ;GitHub tool: filter of the changed files
include ADE_GitTicked.inc                               ;GitHub tool: commands for all ticked files
