; ==================================================================================================
; Title:      TextViewControls_Globals.inc
; Author:     G. Friedrich
; Version:    See TextViewControls.asm
; Purpose:    ObjAsm TextView Controls demo application.
; ==================================================================================================


include TextViewControls_Shared.inc

CStr szIcoName,       "ICON_APP"
%CStr szAppTitle,     "&APP_TITLE"
%CStr szCaption,      "&APP_TITLE", "   -   Click a control to change it.   Ctrl + mouse wheel: zoom   Ctrl + 0: reset zoom"
CStr szDropDownClass,  "OAC_DropDown"
;Items of the drop-down list, shown by a TextView in a popup window. Each item has 2 looks:
;highlighted (TXT 300 + 2n) and normal (TXT 301 + 2n). The TXT callback returns an empty string
;for the hidden look. The texts have the same length, so all items have the same width.
;Each item ends with an invisible spacer, the drop-down arrow glyph in the background color
;(highlighted: TXT 320 + 2n, normal: TXT 321 + 2n), so the items are as wide as the text part
;plus the arrow of the drop-down and the highlight covers the whole row.
String szDropDownMarkup, "{Padding 0}[F'OA Mono',C#202020]"
ExtendString             "[App1][G#CCE4F7,TXT300]x[~][TXT301]x[~][F'OA Controls',G#CCE4F7,C#CCE4F7,TXT320]x[~][F'OA Controls',C#FFFFFF,TXT321]x[~][~]{B}"
ExtendString             "[App2][G#CCE4F7,TXT302]x[~][TXT303]x[~][F'OA Controls',G#CCE4F7,C#CCE4F7,TXT322]x[~][F'OA Controls',C#FFFFFF,TXT323]x[~][~]{B}"
ExtendString             "[App3][G#CCE4F7,TXT304]x[~][TXT305]x[~][F'OA Controls',G#CCE4F7,C#CCE4F7,TXT324]x[~][F'OA Controls',C#FFFFFF,TXT325]x[~][~]{B}"
ExtendString             "[App4][G#CCE4F7,TXT306]x[~][TXT307]x[~][F'OA Controls',G#CCE4F7,C#CCE4F7,TXT326]x[~][F'OA Controls',C#FFFFFF,TXT327]x[~][~][~]"
%CStr szAboutText,    "&ABOUT_TEXT", 13, 10, \
                      "Version &VER_PRODUCTVERSION_STR", 13, 10, \
                      "Designed with ObjAsm", 13, 10, \
                      "© &COPYRIGHT", 13, 10, 13, 10, \
                      @CatStr(<!">, %BUILD_DATE_STR, \
                              <  -  Build: >, %BUILD_NUMBER, <->, %ASSEMBLER, <->, \
                              %TARGET_MODE_STR, <->, %TARGET_BITNESS, <!">)

APP_VISIT     equ   4
APP_CHECK     equ   5

String szMarkupText,  "{Padding 20, Zoomable}", \
                        "[H +3]", \
                        "[H+2]", \
                        "[H+1]Simulated controls[~]{P}", \
                        "[FI20,HI300]{TABL 300}{TABL 560}"
;Radio buttons
ExtendString            "[C#606060]Radio buttons[~]{T}[C#0000F0,App0][TXT0,F'Lucida Sans Unicode']?[~]{#A0}Option{#A0}1[~]{B}", \
                          "{T}[C#F00000,App1][TXT1,F'Lucida Sans Unicode']?[~]{#A0}Option{#A0}2[~]{P}"
;Check boxes
ExtendString            "[C#606060]Check boxes[~]{T}[C#007000,App2][TXT2,F'OA Controls']?[~]{#A0}Option{#A0}3[~]{B}", \
                          "{T}[C#7F7F7F,App3][TXT3,F'OA Controls']?[~]{#A0}Option{#A0}4[~]{P}"
;Toggle switch
ExtendString            "[C#606060]Toggle switch[~]{T}[F'OA Mono',App30][C#06B025,TXT30]x[~][F'Segoe UI Symbol',C#06B025,TXT34]x[~]", \
                          "[F'Segoe UI Symbol',C#B4B4B4,TXT35]x[~][C#B4B4B4,TXT32]x[~][~][TXT33]x[~]{P}"
;Rating
ExtendString            "[C#606060]Rating[~]{T}[F'Segoe UI Symbol',C#E0A000][App41,TXT41]x[~][App42,TXT42]x[~][App43,TXT43]x[~][App44,TXT44]x[~][App45,TXT45]x[~][~][TXT46]x[~]{P}"
;Slider, part 1 (too long for one statement)
ExtendString            "[C#606060]Slider[~]{T}[F'OA Mono',C#0067C0][App61,F'OA Blocks']{#25C0}[~]", \
                          "[App50,TXT50]x[~][F'Segoe UI Symbol',App50,TXT110]x[~][App51,TXT51]x[~][F'Segoe UI Symbol',App51,TXT111]x[~][App52,TXT52]x[~][F'Segoe UI Symbol',App52,TXT112]x[~]", \
                          "[App53,TXT53]x[~][F'Segoe UI Symbol',App53,TXT113]x[~][App54,TXT54]x[~][F'Segoe UI Symbol',App54,TXT114]x[~][App55,TXT55]x[~][F'Segoe UI Symbol',App55,TXT115]x[~]"
;Slider, part 2
ExtendString            "[App56,TXT56]x[~][F'Segoe UI Symbol',App56,TXT116]x[~][App57,TXT57]x[~][F'Segoe UI Symbol',App57,TXT117]x[~][App58,TXT58]x[~][F'Segoe UI Symbol',App58,TXT118]x[~]", \
                          "[App59,TXT59]x[~][F'Segoe UI Symbol',App59,TXT119]x[~][App60,TXT60]x[~][F'Segoe UI Symbol',App60,TXT120]x[~]", \
                          "[App62,F'OA Blocks']{#25B6}[~][~][TXT63]x[~]{P}"
;Tabs
ExtendString            "[C#606060]Tabs[~]{T}[App70][B,C#0050C0,G#DCE8F8,TXT70]x[~][C#606060,G#F0F0F0,TXT71]x[~][~]", \
                          "[App71][B,C#0050C0,G#DCE8F8,TXT72]x[~][C#606060,G#F0F0F0,TXT73]x[~][~]", \
                          "[App72][B,C#0050C0,G#DCE8F8,TXT74]x[~][C#606060,G#F0F0F0,TXT75]x[~][~]{B}", \
                          "{T}[I,C#404040,TXT77]x[~]{P}"
;Status LED
ExtendString            "[C#606060]Status LED[~]{T}[F'Segoe UI Symbol',App80][C#00B000,TXT80]x[~][C#E0A000,TXT81]x[~][C#E00000,TXT82]x[~][~][TXT83]x[~]{P}"
;Box
ExtendString            "[F'OA Mono',C#606060]Box[~]{T}[F'OA Mono',C#404040,TXT90]x{B}[~]", \
                          "{T}[F'OA Mono',C#404040,TXT91]x{B}[~]", \
                          "{T}[F'OA Mono',C#404040,TXT92]x{B}[~]", \
                          "{T}[F'OA Mono',C#404040,TXT93]x{B}[~]", \
                          "{T}[F'OA Mono',C#404040,TXT94]x{P}[~]"
;Breadcrumb
ExtendString            "[C#606060]Breadcrumb[~]{T}[C#0067C0,U,App100,TXT100]x[~][C#606060,TXT101]x[~][C#0067C0,U,App101,TXT102]x[~]", \
                          "[C#606060,TXT103]x[~][C#0067C0,U,App102,TXT104]x[~][C#606060,TXT105]x[~][C#0067C0,U,App103,TXT106]x[~]", \
                          "  [F'Segoe UI Symbol',C#0067C0,App104]{#21BA}[~]{P}"
;Progress bar made of Unicode characters
ExtendString            "[C#606060]Progress bar (Unicode)[~]{T}[F'OA Mono',C#06B025,G#E6E6E6,TXT10]x[~]{T}[F'OA Mono',TXT11]x[~]{P}"
;Progress bar drawn by the application
ExtendString            "[C#606060]Progress bar (drawn)[~]{T}[F'OA Mono']{DRAW 20}[~]{T}[F'OA Mono',TXT11]x[~]{B}"
;Controls made of glyphs of the embedded font "OA Controls" (Res\OAControls.ttf). The glyphs are
;sized and centered on the text, so the font is used with the size of the surrounding text.
;App130 + TXT130/131/140: switch, App150..169 + TXT150..187/200..205: see GlyphLooks/GlyphActions.
ExtendString            "{P}[H+1]Controls made of an embedded font[~]{P}"
ExtendString            "[C#606060]Switch[~]{T}[F'OA Controls',App130][C#0067C0,TXT130]x[~][C#8A8A8A,TXT131]x[~][~] [TXT140]x[~]{P}"
ExtendString            "[C#606060]Switch, 2nd style[~]{T}[F'OA Controls',App150][C#0067C0,TXT150]x[~][C#8A8A8A,TXT151]x[~][~]{P}"
ExtendString            "[C#606060]Check box (3 states)[~]{T}[App151][F'OA Controls'][C#0067C0,TXT152]x[~][C#8A8A8A,TXT153]x[~]", \
                          "[C#0067C0,TXT154]x[~][~][TXT205]x[~][~]{P}"
ExtendString            "[C#606060]Radio buttons[~]{T}[App152][F'OA Controls'][C#0067C0,TXT155]x[~][C#8A8A8A,TXT156]x[~][~]{#A0}Option{#A0}A[~]     ", \
                          "[App153][F'OA Controls'][C#0067C0,TXT157]x[~][C#8A8A8A,TXT158]x[~][~]{#A0}Option{#A0}B[~]{P}"
ExtendString            "[C#606060]Rating (half stars)[~]{T}[F'OA Controls',C#E0A000]", \
                          "[App154][TXT159]x[~][TXT160]x[~][TXT161]x[~][~][App155][TXT162]x[~][TXT163]x[~][TXT164]x[~][~]", \
                          "[App156][TXT165]x[~][TXT166]x[~][TXT167]x[~][~]"
ExtendString            "[App157][TXT168]x[~][TXT169]x[~][TXT170]x[~][~][App158][TXT171]x[~][TXT172]x[~][TXT173]x[~][~][~]{P}"
ExtendString            "[C#606060]Tree expander[~]{T}[App159][F'OA Controls',C#404040][TXT174]x[~][TXT175]x[~][~]{#A0}Node{#A0}1[~]     ", \
                          "[App160][F'OA Controls',C#0067C0][TXT176]x[~][TXT177]x[~][~]{#A0}Node{#A0}2[~]{P}"
ExtendString            "[C#606060]Spin box[~]{T}[F'OA Controls',C#0067C0,App161]{#F2E6}[~][TXT200]x[~]", \
                          "[F'OA Controls',C#0067C0,App162]{#F4FA}[~]{P}"
ExtendString            "[C#606060]Pager[~]{T}[F'OA Controls',C#0067C0,App163]{#F284}[~][TXT201]x[~]", \
                          "[F'OA Controls',C#0067C0,App164]{#F285}[~]{P}"
ExtendString            "[C#606060]Drop-down list[~]{T}[App165][F'OA Mono',G#F0F0F0,TXT202]x[~][F'OA Controls',C#404040,G#F0F0F0]{#F282}[~][~]   ", \
                          "[F'OA Controls',C#8A8A8A]{#F5D4}[~]{P}"
ExtendString            "[C#606060]Status[~]{T}[App166][F'OA Controls'][C#8A8A8A,TXT178]x[~][C#06B025,TXT179]x[~]", \
                          "[C#E0A000,TXT180]x[~][C#E00000,TXT181]x[~][~][TXT203]x[~][~]{P}"
ExtendString            "[C#606060]Password field[~]{T}[F'OA Mono',G#F0F0F0,TXT204]x[~] [F'OA Controls',C#404040,App167][TXT182]x[~][TXT183]x[~][~]{P}"
ExtendString            "[C#606060]Search field[~]{T}[F'OA Controls',C#8A8A8A]{#F52A}[~][G#F0F0F0,C#8A8A8A] Find text...    [~]", \
                          "[F'OA Controls',C#8A8A8A]{#F623}[~]{P}"
ExtendString            "[C#606060]Sort, pin, grip[~]{T}[App168][F'OA Controls',C#0067C0][TXT184]x[~][TXT185]x[~][~]{#A0}Name[~]     ", \
                          "[F'OA Controls',App169][C#0067C0,TXT186]x[~][C#8A8A8A,TXT187]x[~][~]     [F'OA Controls',C#8A8A8A]{#F3FE}[~]{P}"
ExtendString            "[C#606060]Info, help[~]{T}[F'OA Controls',C#0067C0,TIP1]{#F431}[~]  [F'OA Controls',C#0067C0,TIP2]{#F505}[~]", \
                          "  [I,C#808080]Hover for a tooltip[~]{B}"
;Close the styles opened above
ExtendString            "[~]", \
                          "[~]"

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

CStr szUpdateInfo,      "Verifies the availability of a new software update."
    
%CStr szBuildInfo,      "Build number:", 9, @CatStr(<!">, %BUILD_NUMBER, <!">), 13, \
                        "Assembler:   ", 9, @CatStr(<!">, %ANAME, <!">), 13, \
                        "Version:     ", 9, @CatStr(<!">, %AVERSION, <!">), 13, \
                        "Distribution:", 9, @CatStr(<!">, %DNAME, <!">), 13, \
                        "Bitness:     ", 9, @CatStr(<!">, %TARGET_BITNESS, <!">)
