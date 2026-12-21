; ==================================================================================================
; Title:      WebCamDS_Shared.inc
; Author:     G. Friedrich
; Version:    See WebCamDS_Main.asm
; Purpose:    ObjAsm WebCam Application using DirectShow.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <WebCamDS>
ABOUT_TEXT                    textequ   <WebCam with DirectShow>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       11
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_FILE_EXIT                 equ       1001

IDM_CAMERA_DISCONNECT         equ       2001
IDM_CAMERA_PROPERTIES         equ       2002

IDM_CAPTURE_BMP               equ       3001
IDM_CAPTURE_AVI               equ       3002
IDM_CAPTURE_SOUND             equ       3003

IDM_HELP_HELP                 equ       5001
IDM_HELP_ABOUT                equ       5002

IDM_CAMERA_FIRST              equ       6000
IDM_FORMAT_FIRST              equ       7000

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
