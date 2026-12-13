; ==================================================================================================
; Title:      DxSpaceGame_Shared.inc
; Author:     G. Friedrich
; Version:    See DxSpaceGame.asm
; Purpose:    ObjAsm Direct3D 11 demo 21: the space shooter "Kestrel".
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxSpaceGame>
ABOUT_TEXT                    textequ   <Kestrel, a space shooter>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       117
BUILD_DATE_STR                textequ   <2026-12-12>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_EXIT                 equ       059
IDM_GAME                      equ       060
IDM_GAME_NEW                  equ       061
IDM_GAME_PAUSE                equ       062
IDM_GAME_MOUSE                equ       063
IDM_GAME_SOUND                equ       064
IDM_GAME_INVERT               equ       065
IDM_GAME_FULL                 equ       066
IDM_DIFF                      equ       070
IDM_DIFF_0                    equ       071
IDM_DIFF_1                    equ       072
IDM_DIFF_2                    equ       073
IDM_DIFF_3                    equ       074
IDM_DIFF_4                    equ       075
IDM_DIFF_5                    equ       076
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
