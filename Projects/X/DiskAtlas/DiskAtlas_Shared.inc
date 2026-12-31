; ==================================================================================================
; Title:      DiskAtlas_Shared.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    ObjAsm DiskAtlas Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DiskAtlas>
ABOUT_TEXT                    textequ   <DiskAtlas, where the space of a disk goes>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       32
BUILD_DATE_STR                textequ   <2026-12-31>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_CHOOSE                    equ       1001
IDM_START                     equ       1002
IDM_READ                      equ       1003
IDM_LEVEL                     equ       1004
IDM_WATCH                     equ       1005
IDM_UP                        equ       1010
IDM_OVERVIEW                  equ       1011
IDM_TOP                       equ       1012
IDM_FIND                      equ       1013
IDM_NEXTPANE                  equ       1014
IDM_TYPE                      equ       1020
IDM_AGE                       equ       1021
IDM_AUTO                      equ       1030            ;+ NTM_xxx
IDM_LIGHT                     equ       1031
IDM_DARK                      equ       1032
IDM_SWITCHMODE                equ       1033
IDM_TOUCH                     equ       1034
IDM_FIRSTPANES                equ       1035
IDM_KEYS                      equ       1040
IDM_ABOUT                     equ       1999

;Commands for the selected file or folder
IDP_OPEN                      equ       1050
IDP_ENTER                     equ       1051
IDP_EXPLORER                  equ       1052
IDP_COPY                      equ       1053
IDP_READ                      equ       1054
IDP_FOLDER                    equ       1055

;NeoMenu needs an ID for each item, also for the menus of the menu bar
IDM_DISK                      equ       1100
IDM_GO                        equ       1101
IDM_VIEW                      equ       1102
IDM_HELP                      equ       1103
IDM_SEPARATOR                 equ       1104

;Images of the toolbar, IDI_TOOLS + 100 = light ones for the dark mode
IDI_TOOLS                     equ       2000
IDI_TOOLS_LIGHT               equ       2100

;Controls
IDC_TOOLBAR                   equ       101
IDC_PATH                      equ       102
IDC_SEARCH                    equ       103
IDC_STATUS                    equ       104
IDC_DOCK                      equ       105
IDC_VIEW                      equ       106
IDC_START                     equ       107
IDC_CONTENTS                  equ       108
IDC_LARGEST                   equ       109
IDC_DETAILS                   equ       110
IDC_TYPES                     equ       111
IDC_COLORS                    equ       112
IDC_PROGRESS                  equ       113

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
