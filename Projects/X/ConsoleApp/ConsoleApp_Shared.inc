; ==================================================================================================
; Title:      ConsoleApp_Shared.inc
; Author:     G. Friedrich
; Version:    C.2.0
; Purpose:    ObjAsm ConsoleApp.
; Notes:      Version C.2.0, January 2023
;               - Initial release.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <ConsoleApp>
ABOUT_TEXT                    textequ   <ConsoleApp>
COPYRIGHT                     textequ   <G. Friedrich   January 2023> 
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        equ       <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       20
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       32
BUILD_MODE                    equ       DBG


BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
