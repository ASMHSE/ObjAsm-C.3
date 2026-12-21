; ==================================================================================================
; Title:      Example01A_Shared.inc
; Author:     G. Friedrich
; Purpose:    Shared definitions for ObjAsm application Example01A.
; Version:    See Example01A.asm
;
; Description:
;   This file provides project metadata and build information for Example01A.
;   The definitions here are included by the resource script (.rc) and may also be referenced by
;   the application framework. Values such as BUILD_NUMBER and BUILD_DATE_STR are updated
;   automatically during the build process by Inc2RC.cmd.
;
; ==================================================================================================


; General information
APP_TITLE                     textequ   <Example01A>
ABOUT_TEXT                    textequ   <Example01A>
COPYRIGHT                     textequ   <G. Friedrich   October 2017> 
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        equ       <2.0>

; Build information - updated automatically -
BUILD_NUMBER                  equ       17
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       DBG

; Binary Output Format
BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
