; ==================================================================================================
; Title:      PixelCanvasApp_Shared.inc
; Author:     G. Friedrich
; Version:    See PixelCanvasApp.asm
; Purpose:    ObjAsm PixelCanvas Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <PixelCanvas Application>
ABOUT_TEXT                    textequ   <PixelCanvas Demo Application>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       21
BUILD_DATE_STR                textequ   <2026-12-23>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_ABOUT                     equ       1999

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <64>
