; ==================================================================================================
; Title:      DebugCenter_About.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter application.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     DialogAbout
; Purpose:    Generic modal about dialog. It shows a single text on a static control.
;             This dialog uses the DIALOGABOUT resurce which must be located in application resource
;             file (*.rc). DialogAbout.rc may be included for this purpose.

Object DialogAbout, DialogAboutID, DcDialogModal
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,             POINTER, HWND
  VirtualEvent      OnNotify,         WM_NOTIFY

  DefineVariable    hTxtView,         HWND,     0       ;NeoTextView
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
LINK_COLOR equ  <C$ACCENT>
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

String szAboutMarkup, \
  "{SX 520, PA 20}", \
  "[H+1]", \
    "[FI 190]", \
    "{C 0}", \
      "[H+3,B]&ABOUT_TEXT{B}[~]", \
      "[I]Version &VER_PRODUCTVERSION_STR{P}[~]", \
      "[C$GRAY]", \
        "%s{B}", \
        "© &COPYRIGHT{P}", \
          $Quoted(BUILD_DATE_STR, <<  -  Build: >>, %BUILD_NUMBER, <->, \
                  %ASSEMBLER, <->, %TARGET_MODE_STR, <->, %TARGET_BITNESS), \
          "    [TIP ", $Quoted(INFO_BUILD), ",F'Webdings',H+1,",$Quoted(INFO_COLOR), "]{#F069}[~]", \
        "[~]{B}", \
      "[~]", \
    "[~]"
ExtendString \
    "{TR 280}{TL 300}", \
    "[FI 0,H+1]{B}{LINE}{B}", \
      "{T}[F'Webdings',C#FF5F5F,H+7]{#F07E}[~]", \
      "  %s", \
      "{T}[APP ",$Quoted(APP_VISIT_OBJASM), ",",$Quoted(LINK_COLOR),",U]www.objasm.x10host.com[~]{P}", \
      "{T}[F'Wingdings',C#0000FF,H+1]{#F02A}[~]", \
      "  %s", \
      "{T}[APP ",$Quoted(APP_EMAIL),",",$Quoted(LINK_COLOR),",U]objasm@gmx.net[~]", \
    "[~]", \
  "[~]"

%CStr szBuildInfo,    "Buildnumber:  ", 9, @CatStr(<!">, %BUILD_NUMBER, <!">), 13, \
                      "Assembler:    ", 9, @CatStr(<!">, %ANAME, <!">), 13, \
                      "Version:      ", 9, @CatStr(<!">, %AVERSION, <!">), 13, \
                      "Distribution: ", 9, @CatStr(<!">, %DNAME, <!">), 13, \
                      "Bitness:      ", 9, @CatStr(<!">, %TARGET_BITNESS, <!">)


.code
; --------------------------------------------------------------------------------------------------
; Method:       DialogAbout.CtlsSet
; Purpose:      Setup the controls of the About dialog.
; Arguments:    None.
; Return:       Nothing.

Method DialogAbout.CtlsSet, uses xbx xsi
  local CRect:RECT, dTop:DWORD
  local cResStr1[100]:CHR, cResStr2[100]:CHR, cResStr3[100]:CHR
  local cAboutStr[1024]:CHR

  SetObject xsi
  mov xax, [xsi].pOwner
  mov ebx, [xax].$Obj(Application).dLanguage
  invoke LoadString, hInstance, addr [ebx + 104], addr cAboutStr, lengthof(cAboutStr)
  invoke SendMessage, [xsi].hWnd, WM_SETTEXT, 0, addr cAboutStr

  invoke LoadString, hInstance, addr [ebx + 105], addr cResStr1, lengthof(cResStr1)
  invoke LoadString, hInstance, addr [ebx + 106], addr cResStr2, lengthof(cResStr2)
  invoke LoadString, hInstance, addr [ebx + 107], addr cResStr3, lengthof(cResStr3)
  lea xbx, cAboutStr
  invoke wsprintf, xbx, offset szAboutMarkup, addr cResStr1, addr cResStr2, addr cResStr3

  invoke GetClientRect, [xsi].hWnd, addr CRect
  invoke DpiGetForWindow, [xsi].hWnd
  invoke DpiScale, 55, eax                              ;Space for the button
  sub CRect.bottom, eax
  mov dTop, $32($invoke(NdtTop, [xsi].hWnd))            ;Below the Neo caption
  sub CRect.bottom, eax
  mov [xsi].hTxtView, $invoke(CreateWindowEx, 0, offset szNeoTextViewClass, xbx, \
                              WS_CHILD or WS_VISIBLE or WS_CLIPSIBLINGS or NTVS_NOFRAME, \
                              0, dTop, CRect.right, CRect.bottom, [xsi].hWnd, VIEW_CTRL_ID, \
                              hInstance, NULL)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:       DialogAbout.Done
; Purpose:      Finalizes the dialog.
; Arguments:    None.
; Return:       Nothing.

Method DialogAbout.Done, uses xsi
  SetObject xsi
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
; Method:     DialogAbout.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method DialogAbout.OnNotify, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Img:$Obj(Image), DstRect:RECT, cFileName[MAX_PATH]:CHR, dDpi:DWORD

  SetObject xsi
  mov xax, wParam
  .if xax == VIEW_CTRL_ID
    mov xdi, lParam
    .if [xdi].NMHDR.code == NTVN_CLICK
      .if [xdi].NTV_NOTIFY.dID == APP_VISIT_OBJASM
        invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), \
                             $OfsCStr("http://objasm.x10host.com"), \
                             NULL, NULL, SW_SHOW
      .elseif [xdi].NTV_NOTIFY.dID == APP_EMAIL
        invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), \
                             $OfsCStr("mailto:objasm@gmx.net"), \
                             NULL, NULL, SW_SHOW
      .elseif [xdi].NTV_NOTIFY.dID == APP_HELP
        invoke ExpandEnvironmentStrings, $OfsCStr("%OBJASM_PATH%\Help\ObjAsm_Reference_Volume-I.pdf"), \
                                         addr cFileName, lengthof(cFileName)
        invoke PdfView, [xsi].hWnd, addr cFileName, $OfsCStr("Debugging")
      .endif

    .elseif [xdi].NMHDR.code == NTVN_TIP
      .if [xdi].NTV_NOTIFY.dID == INFO_BUILD
        c2m [xdi].NTV_NOTIFY.pText, offset szBuildInfo, xax
      .endif

    .elseif [xdi].NMHDR.code == NTVN_DRAW
      .if [xdi].NTV_DRAW.dID == 0
        New Img::Image
        OCall Img::Image.Init, xsi
        OCall Img::Image.LoadFromRes, $OfsCStr("PNG_DEBUGCENTER")
        mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
        mov DstRect.left, $32($invoke(DpiScale, 40, dDpi))                            ;X-Coord. inside draw area, padding excl.
        mov DstRect.top, $32($invoke(DpiScale, 15, dDpi))                             ;Y-Coord. inside draw area, padding excl.
        mov DstRect.right, $32($invoke(DpiScale, 100, dDpi))                          ;Width
        mov DstRect.bottom, $32($invoke(DpiScale, 100, dDpi))                         ;Height
        OCall Img::Image.AlphaDraw, [xdi].NTV_DRAW.hDC, 255, addr DstRect
        OCall Img::Image.Done
      .endif
    .endif
  .endif
MethodEnd

endif
