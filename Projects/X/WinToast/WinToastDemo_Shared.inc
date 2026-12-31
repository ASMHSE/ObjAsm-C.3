; ==================================================================================================
; Title:      WinToastDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See WinToastDemo.asm
; Purpose:    Shared definitions for this ObjAsm application (also used by the resource script).
; ==================================================================================================


;General information
APP_TITLE                     textequ   <WinToastDemo>
ABOUT_TEXT                    textequ   <ObjAsm Windows Toast Demo>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       4
BUILD_DATE_STR                textequ   <2026-12-31>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Dialog
IDD_DLG_MAIN                  equ       1000

IDC_EDT_TITLE                 equ       1001
IDC_EDT_TEXT                  equ       1002
IDC_CHK_BUTTONS               equ       1003
IDC_CHK_IMAGE                 equ       1004
IDC_CHK_SILENT                equ       1005
IDC_CHK_LONG                  equ       1006
IDC_BTN_SHOW                  equ       1007
IDC_BTN_HIDDEN                equ       1008
IDC_BTN_REMOVE                equ       1009
IDC_BTN_REMOVEALL             equ       1010
IDC_BTN_UNREGISTER            equ       1011
IDC_LST_LOG                   equ       1012

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
