; ==================================================================================================
; Title:      Dictionary_Shared.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Dictionary demonstration application.
; Notes:      Version C.1.0, January 2022
;               - Initial release.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Dictionary>
ABOUT_TEXT                    textequ   <Dictionary>
COPYRIGHT                     textequ   <G. Friedrich   January 2022> 
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        equ       <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       162
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       DBG


BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
