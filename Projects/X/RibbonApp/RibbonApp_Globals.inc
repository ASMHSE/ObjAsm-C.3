; ==================================================================================================
; Title:      RibbonApp_Globals.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application globals.
; ==================================================================================================


include RibbonApp_Shared.inc

%CStr szAppTitle, "&APP_TITLE"
%CStr szAboutText,"&ABOUT_TEXT", 13, 10, \
                  "Version &VER_PRODUCTVERSION_STR", 13, 10, \
                  "Designed with ObjAsm", 13, 10, \
                  "© &COPYRIGHT", 13, 10, 13, 10, \ 
                  @CatStr(<!">, %BUILD_DATE_STR, \
                          <  -  Build: >, %BUILD_NUMBER, <->, %ASSEMBLER, <->, \
                          %TARGET_MODE_STR, <->, %BUILD_BITNESS, <!">)

CStr szFileFilter, "Rich text (*.rtf)", 0, "*.rtf", 0, "Plain text (*.txt)", 0, "*.txt", 0, \
                   "All files (*.*)", 0, "*.*", 0

CStr szRegKey,    "Software\ObjAsm\RibbonApp"
CStr szRegRecent, "RecentDocuments"
CStr szRegPinned, "PinnedDocuments"
CStr szRegRibbon, "RibbonSettings"
CStr szRegTheme,  "Theme"
CStr szRegMargins,"PageMargins"
