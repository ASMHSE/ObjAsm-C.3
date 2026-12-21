; ==================================================================================================
; Title:      DxAttachedMeshDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxAttachedMeshDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 12: application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxAttachedMeshDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 12 - Attached mesh>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       28
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_EXIT                 equ       059
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
