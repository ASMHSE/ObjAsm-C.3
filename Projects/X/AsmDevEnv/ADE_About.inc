; ==================================================================================================
; Title:      ADE_About.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm sssAssembler Development Environment.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     DialogAbout
; Purpose:    Generic modal about dialog. It shows a single text on a static control.
;             This dialog uses the DIALOGABOUT resurce which must be located in application resource
;             file (*.rc). DialogAbout.rc may be included for this purpose.

Object DialogAbout, ADE_DialogAboutID, AdeDialogModal
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,             POINTER, HWND
  VirtualEvent      OnCtlColorStatic, WM_CTLCOLORSTATIC
  VirtualEvent      OnNotify,         WM_NOTIFY

  Embed             TxtView,          TextView
ObjectEnd


; ==================================================================================================

if IMPLEMENT

VIEW_CTRL_ID      equ   165874

APP_VISIT_OBJASM  equ   0
APP_EMAIL         equ   1
APP_HELP          equ   2

INFO_BUILD        equ   0
INFO_UPDATE       equ   1

LOGO_COLOR equ  <C#107CBE>
LINK_COLOR equ  <C@26>
INFO_COLOR equ  LOGO_COLOR

$Quoted macro Args:vararg
  exitm @CatStr(<!">, %Args, <!">)
endm

ifdef __UASM__
  ANAME     textequ <UASM>
  AVERSION  equ __UASM__
elseifdef __JWASM__
  ANAME     textequ <JWASM>
  AVERSION  equ __JWASM__
elseifdef __ASMC__
  ANAME     textequ <ASMC>
  AVERSION  equ __ASMC__
else
  ANAME     textequ <MASM>
  AVERSION  equ  @Version
endif

if TARGET_MODE eq MODE_RLS
  DNAME     textequ <RELEASE>
else
  DNAME     textequ <DEBUG>
endif


.const

UASM_VER_STR textequ @CatStr(%(AVERSION/100), <.>, %(AVERSION mod 100))   ;e.g. 2.56

String szAboutMarkup, \
  "{SX %u, PA 20, PB 8}", \
  "[H+1]", \
    "{C 0}", \
    "[FI 190]", \
      "[H+3,B]&ABOUT_TEXT{B}[~]", \
      "[I]Version &VER_PRODUCTVERSION_STR{P}[~]", \
      "[C@17]", \
        "%s{B}", \
        "© &COPYRIGHT{P}", \
          $Quoted(BUILD_DATE_STR, <<  -  Build: >>, %BUILD_NUMBER, <->, \
                  %ASSEMBLER, <->, %TARGET_MODE_STR, <->, %TARGET_BITNESS), \
          "    [TIP ", $Quoted(INFO_BUILD), ",F'Webdings',H+1,",$Quoted(INFO_COLOR), "]{#F069}[~]{P}"
ExtendString \
        "[H-1]", \
          "[B]ObjAsm[~] &OBJASM_VERSION  {#B7}  ", \
          "[B]&ANAME[~] &UASM_VER_STR  {#B7}  ", \
          "[B]Lua[~] ", LUA_VERSION_MAJOR, ".", LUA_VERSION_MINOR, ".", LUA_VERSION_RELEASE, "  {#B7}  ", \
          "[B]PCRE2[~] ", $Quoted(%PCRE2_MAJOR), ".", $Quoted(%PCRE2_MINOR), \
        "[~]", \
        "[~]{B}", \
      "[~]", \
    "[~]"
ExtendString \
    "[FI 0,H+1]{B}{LINE}{B}", \
    "[AC]", \
      "[F'Segoe MDL2 Assets',C#0000FF,H+1]{#E80F}[~]", \
      "  %s  ", \
      "[APP ",$Quoted(APP_VISIT_OBJASM), ",",$Quoted(LINK_COLOR),",U]www.objasm.x10host.com[~]{P}", \
      "[F'Wingdings',C#0000FF,H+1]{#F02A}[~]", \
      "  %s  ", \
      "[APP ",$Quoted(APP_EMAIL),",",$Quoted(LINK_COLOR),",U]objasm@gmx.net[~]", \
    "[~]", \
    "[~]", \
  "[~]"

%CStr szBiBuild,      @CatStr(<!">, %BUILD_NUMBER, <!">)
%CStr szBiAsm,        @CatStr(<!">, %ANAME, <!">)
%CStr szBiVer,        @CatStr(<!">, %AVERSION, <!">)
%CStr szBiDist,       @CatStr(<!">, %DNAME, <!">)
%CStr szBiBits,       @CatStr(<!">, %TARGET_BITNESS, <!">)
CStr szBiColon,       ":"
CStr szBiTab,         9
CStr szBiEol,         13, 10                          ;A single CR is no line break for the tooltip


.code
; --------------------------------------------------------------------------------------------------
; Procedure:  AboutBuildInfo
; Purpose:    Build the tip text of the build information in the ADE language.
; Arguments:  Arg1: Tooltip HANDLE.
; Return:     xax -> Text (static buffer).
; Note:       The values are aligned: a short label is followed by more tabs than a long one. The
;             tooltip sets a tab stop every 8 average chars of its font.

BI_LINES            equ       5
BI_TAB_CHARS        equ       8                         ;Default tab stops of DrawText

.const
CStr szBiL1,         "Buildnumber"
CStr szBiL2,         "Assembler"
CStr szBiL3,         "Version"
CStr szBiL4,         "Distribution"
CStr szBiL5,         "Bitness"
align @WordSize
BiLabels            POINTER   offset szBiL1, offset szBiL2, offset szBiL3, offset szBiL4, offset szBiL5
BiValues            POINTER   offset szBiBuild, offset szBiAsm, offset szBiVer, offset szBiDist, offset szBiBits

.data?
cAboutBuildInfo     CHR       512 dup (?)
.code

AboutBuildInfo proc uses xbx xdi xsi hTip:HWND
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC, Rct:RECT, dTab:DWORD, dMaxStop:DWORD
  local dStops[BI_LINES]:DWORD, cLabel[100]:CHR

  lea xdi, cAboutBuildInfo
  mov CHR ptr [xdi], 0

  ;Tab stop behind each label, measured like the tooltip draws it
  mov hDC, $invoke(GetDC, hTip)
  invoke SendMessage, hTip, WM_GETFONT, 0, 0
  .if xax == 0
    invoke GetStockObject, DEFAULT_GUI_FONT
  .endif
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  mov eax, TM.tmAveCharWidth
  imul eax, eax, BI_TAB_CHARS
  .if eax == 0
    inc eax
  .endif
  mov dTab, eax
  m2z dMaxStop
  xor ebx, ebx
  .while ebx < BI_LINES
    lea xcx, BiLabels
    mov xsi, [xcx + sizeof(POINTER)*xbx]
    mov xsi, $invoke(AppTrStr, xsi)
    invoke StrCCopy, addr cLabel, xsi, lengthof(cLabel) - 3
    invoke StrCat, addr cLabel, offset szBiColon
    invoke StrCat, addr cLabel, offset szBiTab
    invoke MemZero, addr Rct, sizeof(RECT)
    invoke DrawText, hDC, addr cLabel, -1, addr Rct, DT_CALCRECT or DT_EXPANDTABS or DT_NOPREFIX
    mov eax, Rct.right
    xor edx, edx
    div dTab
    lea xcx, dStops
    mov DWORD ptr [xcx + sizeof(DWORD)*xbx], eax
    .if eax > dMaxStop
      mov dMaxStop, eax
    .endif
    inc ebx
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, hTip, hDC

  ;Text
  xor ebx, ebx
  .while ebx < BI_LINES
    .if ebx != 0
      invoke StrCat, xdi, offset szBiEol
    .endif
    lea xcx, BiLabels
    mov xsi, [xcx + sizeof(POINTER)*xbx]
    mov xsi, $invoke(AppTrStr, xsi)
    invoke StrCat, xdi, xsi
    invoke StrCat, xdi, offset szBiColon
    lea xcx, dStops
    mov esi, DWORD ptr [xcx + sizeof(DWORD)*xbx]
    .while esi <= dMaxStop                              ;At least one tab
      invoke StrCat, xdi, offset szBiTab
      inc esi
    .endw
    lea xcx, BiValues
    mov xsi, [xcx + sizeof(POINTER)*xbx]
    invoke StrCat, xdi, xsi
    inc ebx
  .endw
  mov xax, xdi
  ret
AboutBuildInfo endp

; --------------------------------------------------------------------------------------------------
; Method:       DialogAbout.CtlsSet
; Purpose:      Setup the controls of the About dialog.
; Arguments:    None.
; Return:       Nothing.

Method DialogAbout.CtlsSet, uses xbx xsi
  local CRect:RECT, TV_Def:DEF_TEXTVIEW
  local cResStr1[100]:CHR, cResStr2[100]:CHR, cResStr3[100]:CHR
  local cAboutStr[2048]:CHR

  SetObject xsi
  mov xax, [xsi].pOwner
  mov ebx, [xax].$Obj(Application).dLangID
  invoke LoadString, hInstance, addr [ebx + 104], addr cAboutStr, lengthof(cAboutStr)
  invoke SendMessage, [xsi].hWnd, WM_SETTEXT, 0, addr cAboutStr

  invoke LoadString, hInstance, addr [ebx + 105], addr cResStr1, lengthof(cResStr1)
  invoke LoadString, hInstance, addr [ebx + 106], addr cResStr2, lengthof(cResStr2)
  invoke LoadString, hInstance, addr [ebx + 107], addr cResStr3, lengthof(cResStr3)
  invoke GetClientRect, [xsi].hWnd, addr CRect             ;SX = client width, so that the
  lea xbx, cAboutStr                                        ;  separator is symmetric
  invoke wsprintf, xbx, offset szAboutMarkup, CRect.right, \
                   addr cResStr1, addr cResStr2, addr cResStr3

  invoke NdtTop, [xsi].hWnd                             ;Below the Neo caption
  mov TV_Def.sdPosY, eax
  sub CRect.bottom, eax
  sub CRect.bottom, 55
  mov TV_Def.xCtlID, VIEW_CTRL_ID
  mov TV_Def.dStyle, 0
  mov TV_Def.dExStyle, 0
  m2m TV_Def.pText, xbx
  mov TV_Def.sdPosX, 0
  m2m TV_Def.dWidth, CRect.right, ecx
  m2m TV_Def.dHeight, CRect.bottom, edx
  OCall [xsi].TxtView::TextView.Init, xsi, [xsi].hWnd, addr TV_Def
  invoke AppTrDialog, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:       DialogAbout.Done
; Purpose:      Finalizes the dialog.
; Arguments:    None.
; Return:       Nothing.

Method DialogAbout.Done, uses xsi
  SetObject xsi
  OCall [xsi].TxtView::TextView.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:       DialogAbout.Init
; Purpose:      Initialize the about dialog using the "DIALOGABOUT" dialog resource.
; Arguments:    Arg1: -> Owner object.
;               Arg2: Parent window HANDLE.
; Return:       Nothing.

Method DialogAbout.Init,, pOwner:POINTER, hParent:HWND
  SetObject xcx
  ACall xcx::DialogAbout.Init, pOwner, hParent, 1000
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogAbout.OnCtlColorStatic
; Purpose:    Event procedure for WM_CTLCOLORSTATIC message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero brush HANDLE.

Method DialogAbout.OnCtlColorStatic, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  invoke GetStockObject, WHITE_BRUSH
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogAbout.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method DialogAbout.OnNotify, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Img:$Obj(Image), DstRect:RECT, cFileName[MAX_PATH]:CHR

  SetObject xsi
  mov xax, wParam
  .if xax == VIEW_CTRL_ID
    mov xdi, lParam
    .if [xdi].NMHDR.code == TVNMC_APP_MOUSEUP
      .if [xdi].TVNM_APP.dID == APP_VISIT_OBJASM
        invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), \
                             $OfsCStr("http://objasm.x10host.com"), \
                             NULL, NULL, SW_SHOW
      .elseif [xdi].TVNM_APP.dID == APP_EMAIL
        invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), \
                             $OfsCStr("mailto:objasm@gmx.net"), \
                             NULL, NULL, SW_SHOW
      .elseif [xdi].TVNM_APP.dID == APP_HELP
        invoke ExpandEnvironmentStrings, $OfsCStr("%OBJASM_PATH%\Help\ObjAsm_Reference_Volume-I.pdf"), \
                                         addr cFileName, lengthof(cFileName)
        invoke FileExist, addr cFileName                ;FALSE e.g. if OBJASM_PATH is not defined
        .if eax != FALSE
          invoke PdfView, [xsi].hWnd, addr cFileName, $OfsCStr("Debugging")
          .if eax <= 32 || SDWORD ptr eax < 0           ;ShellExecute error or failed HRESULT
            xor eax, eax
          .endif
        .endif
        .if eax == FALSE
          invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_FILE_OPEN_FAIL, \
                             addr cFileName, NULL, NULL
        .endif
      .endif

    .elseif [xdi].NMHDR.code == TVNMC_TIP
      .if [xdi].TVNM_TIP.dID == INFO_BUILD
        invoke AboutBuildInfo, [xsi].TxtView.hToolTip   ;ADE language
        mov [xdi].TVNM_TIP.pText, xax
      .endif

    .elseif [xdi].NMHDR.code == TVNMC_DRAW
      .if [xdi].TVNM_DRAW.dID == 0
        New Img::Image
        OCall Img::Image.Init, xsi
        OCall Img::Image.LoadFromRes, $OfsCStr("PNG_ADE")
        mov DstRect.left, 40                            ;X-Coord. inside draw area, padding excl.
        mov DstRect.top, 15                             ;Y-Coord. inside draw area, padding excl.
        mov DstRect.right, 100                          ;Width
        mov DstRect.bottom, 100                         ;Height
        OCall Img::Image.AlphaDraw, [xdi].TVNM_DRAW.hDC, 255, addr DstRect
        OCall Img::Image.Done
      .endif
    .endif
  .endif
MethodEnd

endif
