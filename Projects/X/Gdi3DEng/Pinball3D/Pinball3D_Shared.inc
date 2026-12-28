; ==================================================================================================
; Title:      Pinball3D_Shared.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    ObjAsm Pinball3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Pinball3D>
ABOUT_TEXT                    textequ   <Comet Harbour, a pinball table without DirectX>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1, 3, 1,0
VER_FILEVERSION_STR           textequ   <1.3.1>
VER_PRODUCTVERSION            equ       1, 3, 1,0
VER_PRODUCTVERSION_STR        textequ   <1.3.1>

;Build information - updated automatically -
BUILD_NUMBER                  equ       7
BUILD_DATE_STR                textequ   <2026-12-28>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_RESTART                   equ       1001
IDM_PAUSE                     equ       1002
IDM_SOUND                     equ       1004
IDM_RUMBLE                    equ       1005
IDM_SCORES                    equ       1006
IDM_END                       equ       1007
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_NEXT_VIEW                 equ       1103
IDM_LAST_VIEW                 equ       1104
IDM_VIEW0                     equ       1110
IDM_VIEW1                     equ       1111
IDM_VIEW2                     equ       1112
IDM_ABOUT                     equ       1999
IDM_GAME_MENU                 equ       2000
IDM_VIEW_MENU                 equ       2001
IDM_HELP_MENU                 equ       2002

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
