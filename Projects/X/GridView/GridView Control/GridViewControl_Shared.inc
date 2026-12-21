; ==================================================================================================
; Title:      GridViewControl_Shared.inc
; Author:     G. Friedrich
; Version:    See GridViewControl.asm
; Purpose:    ObjAsm GridView Control Application shared definitions.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <GridView Control>
ABOUT_TEXT                    textequ   <GridView Control>
COPYRIGHT                     textequ   <G. Friedrich,  December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       8
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_SCHEME_SYSTEM             equ       1010
IDM_SCHEME_LIGHT              equ       1011
IDM_SCHEME_DARK               equ       1012
IDM_ADD_ROWS                  equ       1020
IDM_DELETE_ROW                equ       1021
IDM_CLEAR                     equ       1022
IDM_ABOUT                     equ       1999


BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
