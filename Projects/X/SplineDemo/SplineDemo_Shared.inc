; ==================================================================================================
; Title:      SplineDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See SplineDemo.asm
; Purpose:    ObjAsm Spline demo.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Spline Demo>
ABOUT_TEXT                    textequ   <B-Spline and Catmull-Rom Demo>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       24
BUILD_DATE_STR                textequ   <2026-12-23>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_BSPLINE                   equ       1100
IDM_CATMULL                   equ       1101
IDM_LINES                     equ       1102
IDM_LOOP                      equ       1103
IDM_PAUSE                     equ       1104
IDM_RESET                     equ       1110
IDM_ABOUT                     equ       1999

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <64>
