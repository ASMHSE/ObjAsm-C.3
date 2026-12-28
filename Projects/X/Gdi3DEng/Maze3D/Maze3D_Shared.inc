; ==================================================================================================
; Title:      Maze3D_Shared.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    ObjAsm Maze3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Maze3D>
ABOUT_TEXT                    textequ   <Maze3D, a 3D engine without DirectX>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,9,1,0
VER_FILEVERSION_STR           textequ   <1.9.1>
VER_PRODUCTVERSION            equ       1,9,1,0
VER_PRODUCTVERSION_STR        textequ   <1.9.1>

;Build information - updated automatically -
BUILD_NUMBER                  equ       24
BUILD_DATE_STR                textequ   <2026-12-28>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_RESTART                   equ       1001
IDM_SOUND                     equ       1002
IDM_LEVEL_1                   equ       1010
IDM_LEVEL_2                   equ       1011
IDM_LEVEL_3                   equ       1012
IDM_LEVEL_4                   equ       1013
IDM_MAP                       equ       1100
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_ABOUT                     equ       1999
IDM_GAME_MENU                 equ       2000
IDM_VIEW_MENU                 equ       2001
IDM_HELP_MENU                 equ       2002

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
