; ==================================================================================================
; Title:      DxInputDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxInputDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 08: sky box.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxInputDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 08 - DirectInput>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       27
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_INPUT                equ       052
IDM_FILE_EXIT                 equ       059
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100

;Input dialog: device combobox = n*1000 + 1, button combobox = n*1000 + 2 (n = 1..4)
IDC_INPUT_DEV_OFS             equ       1
IDC_INPUT_BTN_OFS             equ       2
IDC_INPUT_DEV_PITCH_POS       equ       1001
IDC_INPUT_BTN_PITCH_POS       equ       1002
IDC_INPUT_DEV_PITCH_NEG       equ       2001
IDC_INPUT_BTN_PITCH_NEG       equ       2002
IDC_INPUT_DEV_YAW_POS         equ       3001
IDC_INPUT_BTN_YAW_POS         equ       3002
IDC_INPUT_DEV_YAW_NEG         equ       4001
IDC_INPUT_BTN_YAW_NEG         equ       4002

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
