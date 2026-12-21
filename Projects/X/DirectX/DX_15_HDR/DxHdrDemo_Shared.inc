; ==================================================================================================
; Title:      DxHdrDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxHdrDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 15: HDR rendering, bloom and tone mapping.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxHdrDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 15 - HDR, bloom and tone mapping>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       25
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_EXIT                 equ       059
IDM_VIEW                      equ       060
IDM_VIEW_BLOOM                equ       061
IDM_VIEW_CLAMP                equ       062
IDM_VIEW_REINHARD             equ       063
IDM_VIEW_ACES                 equ       064
IDM_VIEW_BLOOMONLY            equ       065
IDM_VIEW_PAUSE                equ       066
IDM_VIEW_BRIGHTER             equ       067
IDM_VIEW_DARKER               equ       068
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
