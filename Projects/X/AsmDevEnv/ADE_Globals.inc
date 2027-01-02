; ==================================================================================================
; Title:      ADE_Globals.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


include ADE_Shared.inc

%CStr szAppTitle,   "&APP_TITLE"
%CStr szAboutText,  "&ABOUT_TEXT", 13, 10, \
                    "Version &VER_PRODUCTVERSION_STR", 13, 10, \
                    "Designed with ObjAsm", 13, 10, \
                    "© &COPYRIGHT", 13, 10, 13, 10, \
                    @CatStr(<!">, %BUILD_DATE_STR, \
                            <  -  Build: >, %BUILD_NUMBER, <->, %ASSEMBLER, <->, \
                            %TARGET_MODE_STR, <->, %BUILD_BITNESS, <!">)

CStr szWarning,     "Warning"
CStr szBackupDir,   "BackupDir"
CStr szBackupIntv,  "BackupInterval"
CStr szPrintFontSize, "PrintFontSize"
CStr szWarnNoConf,  "{PA20}", \
                    "[FI55]",\
                      "[B,H+6,C#FF4F4F]Warning{#21}[~]{P}", \
                      "[H+2]No Configuration File found        [~]{P}", \
                      "[C#5F4FFF]", \
                        "[I]Using default values...[~]", \
                      "[~]", \
                    "[~]"
CStr szWarnOldConf, "{PA20}", \
                    "[FI55]",\
                      "[B,H+6,C#FF4F4F]Warning{#21}[~]{P}", \
                      "[H+2]Outdated Configuration File[~]{P}", \
                      "[C#5F4FFF]", \
                        "[I]Using default values where required...[~]", \
                      "[~]", \
                    "[~]"

CStr szWarnNoProj,  "{PA20}", \
                    "[FI55]",\
                      "[B,H+6,C#FF4F4F]Warning{#21}[~]{P}", \
                      "[H+2]No Project File found        [~]{P}", \
                      "[C#5F4FFF]", \
                        "[I]Using default values...[~]", \
                      "[~]", \
                    "[~]"
CStr szWarnNoSln,   "{PA20}", \
                    "[FI55]",\
                      "[B,H+6,C#FF4F4F]Warning{#21}[~]{P}", \
                      "[H+2]No Solution File found       [~]{P}", \
                      "[C#5F4FFF]", \
                        "[I]Nothing loaded...[~]", \
                      "[~]", \
                    "[~]"
CStr cWarnOldSln,   "{PA20}", \
                    "[FI55]",\
                      "[B,H+6,C#FF4F4F]Warning{#21}[~]{P}", \
                      "[H+2]Invalid Solution File[~]{P}", \
                      "[C#5F4FFF]", \
                        "[I]The file is not an ADE solution...[~]", \
                      "[~]", \
                    "[~]"
CStr cWarnOldProj,  "{PA20}", \
                    "[FI55]",\
                      "[B,H+6,C#FF4F4F]Warning{#21}[~]{P}", \
                      "[H+2]Outdated Project File[~]{P}", \
                      "[C#5F4FFF]", \
                        "[I]Using default values where required...[~]", \
                      "[~]", \
                    "[~]"

FONT_MONOSPACED         equ   BIT00
EditorResourcesID       equ   0
EditorSharedResourcesID equ   0

FOLDING_RULE struc                                      ;See ADE_EditorFolding.inc
  pStart            PSTRING   ?                         ;"|" separated start sequences
  pEnd              PSTRING   ?                         ;"|" separated end sequences or NULL
  pBetween          PSTRING   ?                         ;"|" separated in-between sequences or NULL
  dFlags            DWORD     ?                         ;FRF_xxx
FOLDING_RULE ends
PFOLDING_RULE typedef ptr FOLDING_RULE

FoldRuleNew           proto :PSTRING                    ;Implemented in ADE_EditorFolding.inc
HorzIndex2Pos         proto :POINTER, :DWORD, :DWORD    ;Implemented in ADE_EditorView_1.inc
EdvTabBlanks          proto :POINTER, :DWORD            ;Implemented in ADE_EditorView_2.inc

;Bookmarks (implemented in ADE_Bookmarks.inc)
BmApplyToEditor       proto :POINTER
AcRuleNew             proto :PSTRING
SetupJump             proto :POINTER
AppPrintFontLoad      proto :POINTER, :PSTRING          ;Implemented in ADE_Application.inc
AppCurtainCover       proto :POINTER                    ;Implemented in ADE_Workspace.inc
KeyInit               proto :HACCEL
KeyUpdatePopup        proto :HMENU
ScriptActionGroup     proto :POINTER
ScriptLineRangeText   proto :POINTER, :DWORD, :DWORD, :DWORD
ScriptGetWide         proto :ptr lua_State, :DWORD      ;Implemented in ADE_ScriptProcs.inc
ScriptPushWide        proto :ptr lua_State, :PSTRINGW   ;Implemented in ADE_ScriptProcs.inc
KeyItemLoad           proto :POINTER, :HTREEITEM, :POINTER, :POINTER
KeyItemToText         proto :PSTRING, :DWORD
KeyItemCheck          proto :HWND, :HTREEITEM, :DWORD
KeyItemsUpdate        proto
KeyItemFromHotKey     proto :DWORD
KeyItemToHotKey       proto :DWORD
KeyItemByCmd          proto :DWORD
SlnAddDefaultGroups   proto :POINTER
SlnBuild              proto :POINTER
SlnFirstProject       proto :POINTER
SlnIsProject          proto :POINTER, :HTREEITEM
SlnLastGroup          proto :POINTER
SlnRunCommand         proto :POINTER, :HTREEITEM
SlnSetRunFrom         proto :POINTER, :HTREEITEM
WspDetach             proto :POINTER
AdePathToVars         proto :PSTRING, :PSTRING, :DWORD
AdePathExpand         proto :PSTRING, :PSTRING, :DWORD
AdeSetRelBase         proto :PSTRING
AdePathToRel          proto :PSTRING, :PSTRING, :DWORD
AdePathFromRel        proto :PSTRING, :PSTRING, :DWORD
AppSaveDlgPlace       proto :POINTER, :PSTRING, :PSTRING, :PSTRING
SlnScopeOf            proto :POINTER, :HTREEITEM
AtpCommand            proto :POINTER, :DWORD
AtpInitMenuPopup      proto :POINTER, :HMENU
AtpBuildMenu          proto :POINTER, :HMENU
AtpMenuClear          proto :POINTER, :HMENU
AtpAddFile            proto :POINTER, :DWORD, :PSTRING, :HWND
GsCommand             proto :POINTER, :DWORD            ;Implemented in ADE_GlobalScripts.inc
GsInitMenuPopup       proto :POINTER, :HMENU
GsKeysLoad            proto
DbgMenuCommand        proto :POINTER, :DWORD            ;Implemented in ADE_Debugger.inc
DbgBpToggle           proto :POINTER, :DWORD
BRK_ENTRY struct                                        ;Breakpoint, see ADE_Breakpoints.inc
  pFileName         PSTRING   ?                         ;Full file name
  hProject          HTREEITEM ?                         ;Project that stores it, 0 = not yet known
  dLineIndex        DWORD     ?
BRK_ENTRY ends
BrkApplyToEditor      proto :POINTER                    ;Implemented in ADE_Breakpoints.inc
BrkClearAll           proto :POINTER, :DWORD
BrkDone               proto
BrkLoadFromJson       proto :POINTER, :POINTER, :HTREEITEM
BrkProjectRemoved     proto :POINTER, :HTREEITEM
BrkSaveToJson         proto :POINTER, :POINTER, :HTREEITEM
BrkStep               proto :POINTER, :POINTER, :SDWORD
EvWrapCaretIndex      proto :POINTER                    ;ADE_WordWrap.inc
EvWrapCaretMove       proto :POINTER, :SDWORD
EvWrapCaretRow        proto :POINTER
EvWrapCaretShow       proto :POINTER, :DWORD
EvWrapCellColumn      proto :POINTER, :DWORD, :DWORD
EvWrapColumn          proto :POINTER, :DWORD, :SDWORD
EvWrapDrawLines       proto :POINTER, :PRECT
EvWrapEditorSync      proto :POINTER
EvWrapAnchorTop       proto :POINTER
EvWrapFind            proto :POINTER, :DWORD
EvWrapFree            proto :POINTER
EvWrapHomeEnd         proto :POINTER, :DWORD
EvWrapNumDigits       proto :SDWORD
EvWrapCalcCols        proto :POINTER
EvWrapLayout          proto :POINTER, :DWORD, :DWORD, :DWORD
EvWrapLineRows        proto :POINTER, :DWORD
EvWrapLineStep        proto :POINTER, :DWORD
EvWrapLineTop         proto :POINTER, :DWORD
EvWrapLocRow          proto :POINTER, :DWORD, :DWORD
EvWrapModeChanged     proto :POINTER
EvWrapRowText         proto :POINTER, :DWORD, :DWORD
EvWrapScroll          proto :POINTER, :SDWORD
EvWrapSync            proto :POINTER
EvWrapTopCopy         proto :POINTER, :POINTER
EvWrapVert2Line       proto :POINTER, :DWORD
EvWrapVert2Row        proto :POINTER, :DWORD
EvWrapWanted          proto :POINTER
EvVisCount            proto :POINTER
EvVisTop              proto :POINTER
WordWrapInit          proto
WordWrapToggle        proto :POINTER
EditorVisCountsUpdate proto :POINTER                    ;ADE_EditorView_1.inc
DrawAlignCols         proto :POINTER, :HDC, :HPEN, :SDWORD, :SDWORD
DrawExtraCursors      proto :POINTER, :DWORD, :PRECT
DrawLineExtras        proto :POINTER, :POINTER, :DWORD, :PRECT, :HPEN, :HPEN, :HBRUSH
DrawLineMark          proto :POINTER, :POINTER, :PRECT
DrawLineUris          proto :POINTER, :POINTER, :PRECT
ScrollMapAttach       proto :POINTER                    ;ADE_ScrollMap.inc
ScrollMapDetach       proto :POINTER
ScrollMapScrolled     proto :POINTER
ScrollMarksChanged    proto :POINTER
AdeCrashBackup        proto :POINTER                    ;ADE_Backup.inc
AdeCrashVectored      proto :POINTER
BrkSync               proto :POINTER
DbgDrawLine           proto :HDC, :PRECT
DbgDrawNumber         proto :HDC, :PRECT, :DWORD, :COLORREF, :HFONT 
DbgShutdown           proto
DbgTbUpdate           proto                             ;Implemented in ADE_Debugger.inc
DocTabsCreate         proto :HWND                       ;Implemented in ADE_DocTabs.inc
DocTabsDone           proto
DocTabsNotify         proto :POINTER
DocTabsPlace          proto :DWORD, :DWORD, :DWORD
DocTabsSync           proto
EdModeItem            proto :HMENU, :DWORD, :DWORD, :DWORD, :PSTRING
SlnRowHeight          proto :HWND
ExpImages             proto
ExpColors             proto
ExpTexts              proto
ExpStart              proto
ExpDone               proto
ExpSetView            proto :DWORD
ExpCreateTab          proto :HWND
ExpNotify             proto :POINTER
GitActivated          proto                             ;ADE_GitHub.inc
GitColors             proto
GitSupFoldersLoad     proto hDlg:HWND, dCtlID:DWORD
GitSupFoldersSave     proto hDlg:HWND, dCtlID:DWORD
GitSupFolderState     proto hDlg:HWND
GitSupFolderAdd       proto hDlg:HWND
GitSupFolderRemove    proto hDlg:HWND
GitTipNew             proto hWnd:HWND
GitSupTipsNew         proto hDlg:HWND
GitSupTipsDone        proto
GitCommand            proto :DWORD
GitPanelCreate        proto :HWND
ViewFreeze            proto :HWND                       ;ADE_Explorer.inc
GitPanelShow          proto
GitPreTranslate       proto :POINTER
GitStop               proto
GitCloseAsk           proto
externdef hGitPanel:HWND
externdef pGitDiffWnd:POINTER
externdef pGitHistWnd:POINTER
ExpContextMenu        proto :LPARAM
DbgCapImages          proto
AppMenuGet            proto
AppMenuSet            proto :HMENU
AppMenuInit           proto :POINTER, :HWND
AppThemeInit          proto
DbgWinTheme           proto
AppThemeApply         proto
AppThemeToggle        proto
AdeTreeDragImage      proto :HWND, :HTREEITEM
IDM_VIEW_THEME        equ   304                         ;Caption button: light/dark
IDM_GIT_PANEL         equ   310                         ;GitHub tool (also in ADE.rc)
IDM_GIT_CHANGES       equ   311
IDM_GIT_HISTORY       equ   312
IDM_GIT_HISTFILE      equ   313
IDM_GIT_FETCH         equ   314
IDM_GIT_PULL          equ   315
IDM_GIT_PUSH          equ   316
IDM_GIT_NEWBRANCH     equ   317
IDM_GIT_SWITCH        equ   318
IDM_GIT_BLOCKED       equ   319
IDM_VIEW_TB_GITHUB    equ   322
IDM_VIEW_EXPLORER     equ   305                         ;View > Explorer (also in ADE.rc)
IDM_DBG_BPPREV        equ   306                         ;Debug > Previous breakpoint (also in ADE.rc)
IDM_DBG_BPNEXT        equ   307                         ;Debug > Next breakpoint (also in ADE.rc)

externdef hAdeThemeBrush:HBRUSH

.data
dAdeDark              DWORD FALSE                       ;ADE.ini [Application] Dark
dAdeWordWrap          DWORD FALSE                       ;ADE.ini [Application] WordWrap (ADE_WordWrap.inc)
.code
DbgWinClear           proto                             ;Implemented in ADE_DbgWnd.inc
DbgWinDone            proto
DbgWinHide            proto
DbgWinIniLoad         proto
DbgWinWhere           proto :POINTER, :DWORD, :POINTER
DbgWinOwns            proto :HWND
DbgWinRows            proto :POINTER
DbgWinShow            proto
DbgWinToggle          proto
ApplicationDebugStart proto :ptr lua_State
PrnJobDone            proto :POINTER
PrnJobDrawPage        proto :POINTER, :HDC, :DWORD
PrnJobInit            proto :POINTER, :POINTER, :HDC, :DWORD
PrnPreview            proto :POINTER
PrnPrinterSetup       proto :POINTER
PrnSelLines           proto :POINTER
AcTry                 proto :POINTER
UdoLoad               proto :POINTER, :PSTRING
UdoSave               proto :POINTER, :PSTRING
AdeIsBinaryFile       proto :PSTRING                    ;Implemented in ADE_Editor.inc
BmClearAll            proto :POINTER
BmDone                proto :POINTER
BmMenuTrack           proto :POINTER, :HMENU, :SDWORD, :SDWORD
BmEditorSync          proto :POINTER
BmGoto                proto :POINTER, :DWORD
BmGotoMenu            proto :POINTER, :HWND
BmInitMenuPopup       proto :POINTER, :HMENU
BmIndexToKey          proto :DWORD
BmKeyStr              proto :POINTER, :DWORD
BmKeyToIndex          proto :DWORD
BmLineMenu            proto :POINTER, :DWORD, :PPOINT
TouchInit             proto :PSTRING                    ;Implemented in ADE_Touch.inc
TouchDone             proto
TouchIsTouchMsg       proto
TouchSplitterWidth    proto
TouchHandleGrab       proto :POINTER, :POINTER
TouchHandleMove       proto :POINTER, :POINTER
TouchHandlesUpdate    proto :POINTER
TouchHandlesHide      proto :POINTER
TouchHandlesDraw      proto :POINTER, :HDC
TouchSlnMsg           proto :POINTER, :HWND, :DWORD, :WPARAM, :LPARAM
TouchCcMsg            proto :HWND, :DWORD, :WPARAM, :LPARAM
TouchBarClick         proto :POINTER, :POINTER
TouchCanvasMsg        proto :HWND, :DWORD, :WPARAM, :LPARAM
TouchPreviewMsg       proto :POINTER, :HWND, :DWORD, :WPARAM, :LPARAM
BmLoadFromJson        proto :POINTER, :POINTER, :HTREEITEM
BmShowLine            proto :POINTER, :DWORD
BmCmpPos              proto :PSTRING, :DWORD, :PSTRING, :DWORD
BmStep                proto :POINTER, :POINTER, :SDWORD
BmProjectRemoved      proto :POINTER, :HTREEITEM
BmSaveToJson          proto :POINTER, :POINTER, :HTREEITEM
BmSync                proto :POINTER
FindAbortCheck        proto
FindAbortStart        proto
SlnUpdateDirtyMarks   proto :POINTER
ScriptOutputFlush     proto
ScriptOutputShow      proto
ScriptOutputToggle    proto
ScriptOutputIsOpen    proto
ScriptOutputClear     proto
ScriptOutputSave      proto
ScriptOutputSetState  proto :POINTER
ScriptOutputGetStateCode proto
ScriptOutputSetStateCode proto :DWORD
AppFrameThemeRequest  proto
EcTipHide             proto                             ;ADE_EditorCaption.inc
MdiButtonsPlace       proto :DWORD, :DWORD, :DWORD, :DWORD, :DWORD ;ADE_NeoControls.inc
MdiButtonsWidth       proto :DWORD
CwPlaceIcons          proto :POINTER
EcImages              proto                             ;ADE_EditorCaption.inc
AppOutputTbRequest    proto
ScriptOutputTbUpdate  proto
AppUpdateCaption      proto :POINTER
ViewApply             proto :POINTER
ViewUpdateMenu        proto :POINTER, :HMENU
CtIfcKey              proto :POINTER, :DWORD            ;ADE_CodeTips.inc

;View menu: hidden parts of the main window (Application.dViewHide, workspace version 5)
VWH_TB_FILE       equ   BIT00
VWH_TB_EDIT       equ   BIT01
VWH_TB_WINDOW     equ   BIT02
VWH_TB_OUTPUT     equ   BIT03
VWH_SLNMGR        equ   BIT04
VWH_STATUSBAR     equ   BIT05
VWH_TB_DEBUG      equ   BIT06                           ;Its buttons are not stored
VWH_DOCTABS       equ   BIT07                           ;ADE_DocTabs.inc (prototype)
VWH_TB_GITHUB     equ   BIT08                           ;ADE_GitHub.inc
VWH_MASK          equ   VWH_TB_GITHUB or VWH_TB_FILE or VWH_TB_EDIT or VWH_TB_WINDOW or VWH_TB_OUTPUT or \
                        VWH_SLNMGR or VWH_STATUSBAR or VWH_TB_DEBUG or VWH_DOCTABS

;EditorView.SelBarHitTest results
SBHT_NONE         equ   0
SBHT_FOLDBOX      equ   1                               ;[+]/[-] box of a fold head line
SBHT_BOOKMARK     equ   2                               ;Bookmark column

CStr szConfigurationFile,     "ADE.ini"
CStr szIdentification,        "Identification"
CStr szVersion,               "Version"
CStr szDescription,           "Description"
CStr szSolution,              "Solution"
CStr szAppSection,            "Application"
CStr szProject,               "Project"
CStr szGroups,                "Groups"
CStr szProjects,              "Projects"
CStr szFiles,                 "Files"
CStr szKey,                   "Key"
CStr szName,                  "Name"
CStr szDispName,              "DispName"
CStr szFileName,              "FileName"
CStr szType,                  "Type"
CStr szGroup,                 "Group"
CStr szExpanded,              "Expanded"
CStr szPath,                  "Path"
CStr szEditorCodePrefix,      "Code"
CStr szFont,                  "Font"
CStr szBackground,            "Background"
CStr szHighlight,             "Highlight"
CStr szRegular,               "Regular"
CStr szSelect,                "Select"
CStr szQuote,                 "Quote"
CStr szComment,               "Comment"
CStr szNumber,                "Number"
CStr szOperator,              "Operator"
CStr szLineSpace,             "LineSpace"
CStr szTabWidth,              "TabWidth"
CStr szTab2Spaces,            "Tab2Spaces"
CStr szDrawBlanks,            "DrawBlanks"
CStr szSyntaxColors,          "SyntaxColors"
CStr szAlignmentLines,        "AlignmentLines"
CStr szAlignmentLinesColor,   "AlignmentLinesColor"
CStr szAlignLines,            "AlignLines"
CStr szRevHorzMouseWheelRot,  "ReverseHorzMouseWheelRotation"
CStr szRevVertMouseWheelRot,  "ReverseVertMouseWheelRotation"
CStr szLineTermination,       "LineTermination"
CStr szLanguage,              "Language"
CStr szFileTypes,             "File Types"
CStr szNewFileTypeDefault,    "NewFileTypeDefault"
CStr szOutputLocation,        "OutputLocation"
CStr szTouchMode,             "TouchMode"               ;ADE_Touch.inc: Auto, On, Off
CStr szTouchAuto,             "Auto"
CStr szTouchOn,               "On"
CStr szTouchOff,              "Off"

;Location of the output pane file (OutputLocation of [Application])
OUTLOC_TEMP         equ   0                             ;%TEMP%\ADE_Output.adeout
OUTLOC_SOLUTION     equ   1                             ;<Solution>.adeout next to the .adesln
OUTLOC_PROJECT      equ   2                             ;<Project>.adeout next to the .adeprj
CStr szPerceived,             "Perceived"
CStr szSlnMgrColors,          "SlnMgrColors"
CStr szSlnMgrWidth,           "SlnMgrWidth"
CStr szSlnMgrAlign,           "SlnMgrAlign"
CStr szZoom,                  "Zoom"
CStr szBookmarkColors,        "BookmarkColors"
CStr szChangeColors,          "ChangeColors"

CStr szDefaultFontFace,       "Lucida Console"
CStr szMetricChar,            "X"
CStr szON,                    "ON"
CStr szOFF,                   "OFF"
CStr szStrCRLF,               "CRLF"
CStr szStrLF,                 "LF"
CStr szNULL,                  "NULL"
CStr szOverwriteModeLabel,    "OVR"
CStr szInsertModeLabel,       "INS"
CStr szBlockModeLabel,        "BLK+INS"               ;Block mode that inserts
CStr szBlockModeLabel2,       "B+INS"                 ;Shorter forms if the label does not fit
CStr szBlockModeLabel3,       "B+I"
CStr szBlockOvrModeLabel,     "BLK+OVR"               ;Block mode that overwrites
CStr szBlockOvrModeLabel2,    "B+OVR"
CStr szBlockOvrModeLabel3,    "B+O"

CStr szAsmExt,                ".asm"
CStr szIncExt,                ".inc"
CStr szResExt,                ".rc"
CStr szTxtExt,                ".txt"
CStr szIniExt,                ".ini"

CStr szDescADEP,              "Assembler Development Environment - Project file"
CStr szDescADES,              "Assembler Development Environment - Solution file"
CStr szUnavailable,           " (unavailable)"
CStr szLocalPath,             ".\"

CStr szIcoName,               "ICON_APP"

;Don't change the order of the next 3 string allocations
CStr szLoadFilter,            "Assembly files (*.asm, *.inc)", 0, "*.asm;*.inc", 0, \
                              "Text files (*.txt)", 0, "*.txt", 0, \
                              "Other files (*.*)", 0, "*.*", 0
.data                                                   ;Type names translated (AppTrSpecs)
MultiFileSpec label COMDLG_FILTERSPEC
  POINTER $OfsTStrW("All")
  POINTER $OfsTStrW("*.*")
  POINTER $OfsTStrW("Assembly")
  POINTER $OfsTStrW("*.asm")
  POINTER $OfsTStrW("Include")
  POINTER $OfsTStrW("*.inc")
  POINTER $OfsTStrW("Resource")
  POINTER $OfsTStrW("*.rc")
  POINTER $OfsTStrW("Text")
  POINTER $OfsTStrW("*.txt")
MultiFileSpecCount = ($ - MultiFileSpec)/sizeof(COMDLG_FILTERSPEC)

MultiProjSpec label COMDLG_FILTERSPEC
  POINTER $OfsTStrW("All")
  POINTER $OfsTStrW("*.*")
  POINTER $OfsTStrW("Project")
  POINTER $OfsTStrW("*.adeprj")
MultiProjSpecCount = ($ - MultiProjSpec)/sizeof(COMDLG_FILTERSPEC)

MultiSlnSpec label COMDLG_FILTERSPEC
  POINTER $OfsTStrW("All")
  POINTER $OfsTStrW("*.*")
  POINTER $OfsTStrW("Solution")
  POINTER $OfsTStrW("*.adesln")
  POINTER $OfsTStrW("Solution or project")
  POINTER $OfsTStrW("*.adesln;*.adeprj")
MultiSlnSpecCount = ($ - MultiSlnSpec)/sizeof(COMDLG_FILTERSPEC)

WspSpec label COMDLG_FILTERSPEC
  POINTER $OfsTStrW("Workspace")
  POINTER $OfsTStrW("*.adewsp")
  POINTER $OfsTStrW("All")
  POINTER $OfsTStrW("*.*")
WspSpecCount = ($ - WspSpec)/sizeof(COMDLG_FILTERSPEC)
.const

szDefaultEditorFontFace     textequ <szDefaultFontFace>
DefaultEditorFontPointSize  equ   13
DefaultEditorBG             equ   $RGB(000,000,000)
DefaultEditorTextRegularFG  equ   $RGB(196,196,192)
DefaultEditorTextRegularBG  equ   DefaultEditorBG
DefaultEditorTextSelectFG   equ   DefaultEditorTextRegularFG
DefaultEditorTextSelectBG   equ   $RGB(000,128,000)
DefaultEditorTextHilightFG  equ   DefaultEditorTextRegularFG
DefaultEditorTextHilightBG  equ   $RGB(064,128,064)
DefaultEditorTextQuoteFG    equ   DefaultEditorTextRegularFG
DefaultEditorTextQuoteBG    equ   $RGB(064,064,128)
DefaultEditorTextCommentFG  equ   DefaultEditorTextRegularFG
DefaultEditorTextCommentBG  equ   $RGB(096,096,096)
DefaultEditorTextNumberFG   equ   DefaultEditorTextRegularFG
DefaultEditorTextNumberBG   equ   DefaultEditorBG
DefaultEditorTextOperatorFG equ   $RGB(000,000,128)
DefaultEditorTextOperatorBG equ   DefaultEditorBG

szDefaultSelBarFontFace     textequ <szDefaultFontFace>
DefaultSelBarFontPointSize  equ   10
DefaultSelBarTextRegFG      equ   $RGB(255,255,255)
DefaultSelBarTextRegBG      equ   $RGB(063,063,063)
DefaultSelBarTextSelFG      equ   $RGB(127,255,127)
DefaultSelBarTextSelBG      equ   $RGB(127,255,127)

szDefaultStatusFontFace     textequ <szDefaultFontFace>
DefaultStatusTextPointSize  equ   8
DefaultStatusPanelTextFG    equ   $RGB(255,255,255)
DefaultStatusPanelTextBG    equ   $RGB(127,127,127)

DefaultSlnFG                equ   $RGB(000,000,000)
DefaultSlnBG                equ   $RGB(255,255,255)
DefaultSlnLN                equ   $RGB(000,000,000)
DefaultSlnActive            equ   $RGB(000,120,215)     ;File of the active Editor (blue #0078D7)
DefaultSlnDirty             equ   $RGB(232,017,035)     ;"*" of an unsaved solution/project (red)
DefaultSlnActiveBk          equ   $RGB(204,228,255)     ;  its background when selected
DefaultSlnDot               equ   $RGB(232,135,010)     ;Unsaved changes (dot at the right)
;"active" label of the project the focused Editor belongs to: linked to the selected item of
;  that file (DefaultSlnActive text on DefaultSlnActiveBk), border halfway between both colors
DefaultSlnBadgeText         equ   DefaultSlnActive
DefaultSlnBadgeBk           equ   DefaultSlnActiveBk
DefaultSlnBadgeBorder       equ   ((((DefaultSlnBadgeText) and 00FEFEFEh) + ((DefaultSlnBadgeBk) and 00FEFEFEh)) shr 1)

DefaultBookmarkFG           equ   $RGB(255,255,255)     ;Editor sections: BookmarkColors
DefaultBookmarkBG           equ   $RGB(064,096,192)
DefaultBookmarkLN           equ   $RGB(160,176,255)
DefaultChangeDirty          equ   $RGB(255,255,000)     ;Selection bar: line changed, not saved
DefaultChangeSaved          equ   $RGB(000,255,000)     ;Selection bar: line changed and saved


DefaultLineSpace            equ   2
DefaultTabWidth             equ   2
DefaultAlignLinesColor      equ   $RGB(080,080,080)     ;AlignmentLinesColor (also blanks)
ALIGN_COLS_MAX              equ   16                    ;Max. AlignmentLines columns

ALIGNCOLS struct
  dCount    DWORD     ?
  dCol      DWORD     ALIGN_COLS_MAX dup (?)
ALIGNCOLS ends

IDC_SPLITHORZ               equ   101
IDC_SCROLLBARVERT           equ   110
IDC_SCROLLBARHORZ           equ   111

ZOOM_FACTOR_INIT            equ   1024
ZOOM_FACTOR_MIN             equ   ZOOM_FACTOR_INIT/8
ZOOM_FACTOR_MAX             equ   ZOOM_FACTOR_INIT*8

LINEINDICATOR_SPACE_TOP     equ   3
LINEINDICATOR_SPACE_BOTTOM  equ   5
LINEINDICATOR_SPACE_LEFT    equ   3

ICON_INDEX_GROUP_CLOSE      equ   3
ICON_INDEX_GROUP_OPEN       equ   4
ICON_INDEX_FILE             equ   5
ICON_INDEX_CMD              equ   6
ICON_INDEX_SCP              equ   7
ICON_INDEX_SOLUTION         equ   8
ICON_INDEX_PROJECT          equ   9
ICON_INDEX_MISSING          equ   10                ;File not found (red cross)


.data
dSetupOption1   DWORD   3     ;None

.data?
hCBTProc        HANDLE  ?

