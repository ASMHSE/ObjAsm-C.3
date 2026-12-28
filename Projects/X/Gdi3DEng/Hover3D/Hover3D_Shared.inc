; ==================================================================================================
; Title:      Hover3D_Shared.inc
; Author:     G. Friedrich
; Version:    See Hover3D.asm
; Purpose:    ObjAsm Hover3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Hover3D>
ABOUT_TEXT                    textequ   <Hover3D, a racing game without DirectX>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,6,1,0
VER_FILEVERSION_STR           textequ   <1.6.1>
VER_PRODUCTVERSION            equ       1,6,1,0
VER_PRODUCTVERSION_STR        textequ   <1.6.1>

;Build information - updated automatically -
BUILD_NUMBER                  equ       13
BUILD_DATE_STR                textequ   <2026-12-28>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_RESTART                   equ       1001
IDM_PAUSE                     equ       1002
IDM_PILOT                     equ       1003
IDM_SOUND                     equ       1004
IDM_MENU                      equ       1005
IDM_NEXT                      equ       1006            ;Go on after a race
IDM_KIND                      equ       1010            ;single race, time trial, cup
IDM_KIND_LAST                 equ       1012
IDM_LEVEL                     equ       1020            ;easy, medium, hard
IDM_LEVEL_LAST                equ       1022
IDM_TRACK                     equ       1030            ;Track1.txt ...
IDM_TRACK_LAST                equ       1032
IDM_MAP                       equ       1100
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_ABOUT                     equ       1999
IDM_RACE_MENU                 equ       2000
IDM_TRACK_MENU                equ       2001
IDM_DIFFICULTY_MENU           equ       2002
IDM_VIEW_MENU                 equ       2003
IDM_HELP_MENU                 equ       2004

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
