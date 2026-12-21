; ==================================================================================================
; Title:      ColorComboBox_Shared.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm ColorComboBox control demo.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <ColorComboBox>
ABOUT_TEXT                    textequ   <ColorComboBox>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        equ       <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       2
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_HELP                      equ       1001
IDM_ABOUT                     equ       1999

IDC_TEXT_ABOUT                equ       100

;Control IDs
IDC_COLORCOMBO_BACK           equ       200
IDC_COLORCOMBO_TEXT           equ       201

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
