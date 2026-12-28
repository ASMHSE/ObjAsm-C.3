; ==================================================================================================
; Title:      MemView3D_Shared.inc
; Author:     G. Friedrich
; Version:    See MemView3D.asm
; Purpose:    ObjAsm MemView3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <MemView3D>
ABOUT_TEXT                    textequ   <MemView3D, the memory of a program as a landscape>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       0,1,0,0
VER_FILEVERSION_STR           textequ   <0.1.0>
VER_PRODUCTVERSION            equ       0,1,0,0
VER_PRODUCTVERSION_STR        textequ   <0.1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       4
BUILD_DATE_STR                textequ   <2026-12-26>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_START                     equ       1001
IDM_MARK                      equ       1002
IDM_OVERVIEW                  equ       1011
IDM_LIST                      equ       1012
IDM_SIZE                      equ       1020
IDM_GROW                      equ       1021
IDM_CONTRAST                  equ       1022
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_KEYS                      equ       1103
IDM_ABOUT                     equ       1999

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
