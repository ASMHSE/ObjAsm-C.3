; ==================================================================================================
; Title:      Paping_Shared.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Paping shared definitions.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Paping>
ABOUT_TEXT                    textequ   <TCP port ping>
COPYRIGHT                     textequ   <Mike Lovell 2010, ObjAsm version 2026>
VER_FILEVERSION               equ       1,5,5,0
VER_FILEVERSION_STR           textequ   <1.5.5>
VER_PRODUCTVERSION            equ       1,5,5,0
VER_PRODUCTVERSION_STR        textequ   <1.5.5>

;Build information - updated automatically -
BUILD_NUMBER                  equ       16
BUILD_DATE_STR                textequ   <2026-12-31>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       DBG
BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
