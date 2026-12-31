; ==================================================================================================
; Title:      ChartHeat_Globals.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm globals for heatmap chart demonstration program.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


include ChartHeat_Shared.inc

%CStr szAppTitle, "&APP_TITLE"
%CStr szAboutText,"&ABOUT_TEXT", 13, 10, \
                  "Version &VER_PRODUCTVERSION_STR", 13, 10, \
                  "Designed with ObjAsm", 13, 10, \
                  "© &COPYRIGHT", 13, 10, 13, 10, \
                  @CatStr(<!">, %BUILD_DATE_STR, \
                          <  -  Build: >, %BUILD_NUMBER, <->, %ASSEMBLER, <->, \
                          %TARGET_MODE_STR, <->, %BUILD_BITNESS, <!">)


PLATE_COLS        equ    200                            ;Temperature grid of a plate, 1 x 1 mm per cell
PLATE_ROWS        equ    120

LOAD_COLS         equ    24                             ;Hours of a day
LOAD_ROWS         equ    7                              ;Days of a week

DEMO_PLATE        equ    0                              ;Contents of a child window
DEMO_LOAD         equ    1
