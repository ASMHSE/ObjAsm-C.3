; ==================================================================================================
; Title:      DxShadowDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxShadowDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 16: shadow mapping with percentage closer filtering.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxShadowDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 16 - Shadow maps with PCF>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       24
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_EXIT                 equ       059
IDM_VIEW                      equ       060
IDM_VIEW_HARD                 equ       061
IDM_VIEW_PCF3                 equ       062
IDM_VIEW_PCF5                 equ       063
IDM_VIEW_SHOWMAP              equ       064
IDM_VIEW_BIAS                 equ       065
IDM_VIEW_PAUSE                equ       066
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
