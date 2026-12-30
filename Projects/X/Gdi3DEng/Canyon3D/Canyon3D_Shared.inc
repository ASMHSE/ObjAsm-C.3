; ==================================================================================================
; Title:      Canyon3D_Shared.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    ObjAsm Canyon3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Canyon3D>
ABOUT_TEXT                    textequ   <Canyon3D, a flight game without DirectX>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,4,4,0
VER_FILEVERSION_STR           textequ   <1.4.4>
VER_PRODUCTVERSION            equ       1,4,4,0
VER_PRODUCTVERSION_STR        textequ   <1.4.4>

;Build information - updated automatically -
BUILD_NUMBER                  equ       17
BUILD_DATE_STR                textequ   <2026-12-30>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_RESTART                   equ       1001
IDM_PAUSE                     equ       1002
IDM_PILOT                     equ       1003
IDM_SOUND                     equ       1004
IDM_MENU                      equ       1005
IDM_INVERT                    equ       1006
IDM_SCORES                    equ       1007
IDM_LEVEL                     equ       1020            ;easy, medium, hard
IDM_LEVEL_LAST                equ       1022
IDM_WORLD                     equ       1030            ;canyon, mountains, gorge
IDM_WORLD_LAST                equ       1032
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_HELP_PAGE                 equ       1998
IDM_ABOUT                     equ       1999
IDM_GAME_MENU                 equ       2000
IDM_BEGININ_MENU              equ       2001
IDM_DIFFICULTY_MENU           equ       2002
IDM_VIEW_MENU                 equ       2003
IDM_HELP_MENU                 equ       2004

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
