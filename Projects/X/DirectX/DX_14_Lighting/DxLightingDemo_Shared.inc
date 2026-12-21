; ==================================================================================================
; Title:      DxLightingDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxLightingDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 14: per-pixel lighting with normal mapping.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxLightingDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 14 - Per-pixel lighting and normal mapping>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       38
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_EXIT                 equ       059
IDM_VIEW                      equ       060
IDM_VIEW_WIREFRAME            equ       062
IDM_VIEW_NORMALMAP            equ       063
IDM_VIEW_SPECULAR             equ       064
IDM_VIEW_PAUSE                equ       065
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
