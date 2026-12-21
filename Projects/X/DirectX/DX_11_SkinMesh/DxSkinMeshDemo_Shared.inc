; ==================================================================================================
; Title:      DxSkinMeshDemo_Shared.inc
; Author:     G. Friedrich
; Version:    See DxSkinMeshDemo.asm
; Purpose:    ObjAsm Direct3D 11 demo 11: application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DxSkinMeshDemo>
ABOUT_TEXT                    textequ   <Direct3D 11 Demo 11 - Skinned mesh animation>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       2,0,0,0
VER_FILEVERSION_STR           textequ   <2.0>
VER_PRODUCTVERSION            equ       2,0,0,0
VER_PRODUCTVERSION_STR        textequ   <2.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       38
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE                      equ       050
IDM_FILE_SETUP                equ       051
IDM_FILE_OPEN                 equ       052
IDM_FILE_CLOSE                equ       053
IDM_FILE_EXIT                 equ       059
IDM_VIEW                      equ       060
IDM_VIEW_BLENDER              equ       061
IDM_VIEW_ZUP                  equ       062
IDM_HELP                      equ       090
IDM_HELP_ABOUT                equ       092

;Control IDs
IDC_TEXT_ABOUT                equ       100
IDC_LV                        equ       1002
IDC_BTN_PRIORITY              equ       1003
IDC_BTN_ENABLE                equ       1004
IDC_EDT_WEIGHT                equ       1005
IDC_EDT_SPEED                 equ       1006
IDC_EDT_POSITION              equ       1007
IDC_BTN_UPDATE                equ       1008

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
