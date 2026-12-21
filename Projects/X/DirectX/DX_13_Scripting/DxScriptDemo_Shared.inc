; ==================================================================================================
; Title:      DxScriptDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxScriptDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 13: scripting.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxScriptDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 13 - Scripting>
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
IDM_VIEW_SCRIPT               equ       061
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100
IDC_RED_SCRIPT                equ       1001
IDC_RED_OUTPUT                equ       1002
IDC_BTN_LOAD                  equ       1003
IDC_BTN_SAVE                  equ       1004
IDC_BTN_RUN                   equ       1005
IDC_BTN_STOP                  equ       1006

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
