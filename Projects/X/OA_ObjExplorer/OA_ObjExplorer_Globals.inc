; ==================================================================================================
; Title:      OA_ObjExplorer_Globals.inc
; Author:     G. Friedrich
; Version:    Check OA_ObjExplorer.asm
; Purpose:    ObjAsm Object Explorer globals.
; Notes:      Markup texts are defined with the MarkupText macro so that they assemble as ANSI or WIDE.
; ==================================================================================================



include OA_ObjExplorer_Shared.inc

; --------------------------------------------------------------------------------------------------
; Macro:      MarkupText
; Purpose:    Defines a markup text without ZTC that assembles as ANSI or WIDE string.
;             sizeof(TextName) returns the byte size of the text without ZTC in both cases.
; Arguments:  Arg1: Text name.
;             Arg2: Quoted text parts and numeric values, separated by commas.
; Note:       A plain "CHR" definition fails in WIDE builds, since a WORD initializer can not hold
;             more than 2 characters. StringW appends a ZTC, but its label covers the text only.

MarkupText macro TextName:req, QuotedText:vararg
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    StringW <TextName>, <QuotedText>
  else
    TextName CHRA QuotedText
  endif
endm

%CStr cAppTitle, "&APP_TITLE"

INF_PRJ               equ   BIT00             ;This Info belongs to the current project
INF_INVALID           equ   BIT01             ;This is an info about an invalid object or interface
INF_INTREE            equ   BIT02             ;This Info is loaded into the tree
INF_INTERFACE         equ   BIT31             ;This Info is about a COM interface

INFO_TYPE_OBJECT      equ   0                 ;Link type encoded in the char color
INFO_TYPE_INTERFACE   equ   1

APP_VISIT     equ   0
APP_EMAIL     equ   1
APP_CHECK     equ   2

INFO_BUILD    equ   0
INFO_UPDATE   equ   1

CStr  cIconName,      "ICON_APP"

;Setup strings
CStr  cViewer,        "Viewer"
CStr  cDefViewer,     '"%ProgramFiles%\Notepad++\Notepad++.exe" "%s" -n%lu'     ;Default string
CStr  cLanguage,      "Language"
CStr  cShowRedefMtds, "ShowRedefinedMethods"
CStr  cShowRedefVars, "ShowRedefinedVariables"

CStr  cOpen,          "open"

;Markup Texts
MarkupText MTXT_NAME,           "{PA 20,Z}", \
                        "[H+2,HI 20]", \
                          "[H+3][B][U]Object Name[~]:[~]     "
MarkupText MTXT_INT_NAME,       "{PA 20,Z}", \
                        "[H+2,HI 20]", \
                          "[H+3][B][U]Interface Name[~]:[~]     "
MarkupText MTXT_END,              "[~]{P}{P}", \
                        "[~]", 0
MarkupText MTXT_FILES,          "{P}[H+1,B][U]Files[~]:[~]{B}{TABCLR}{TL 30}{TL 165}{TC 800}{TC 950}", \
                        "[B]{T}{T}File Name{T}Last Write Access{T}Status[~]{P}"
MarkupText MTXT_FILE_INC,       "{T}[B]Definition:[~]{T}"
MarkupText MTXT_FILE_ASM,       "{T}[B]Assembly:[~]{T}"
MarkupText MTXT_FILE_LIB,       "{T}[B]Library:[~]{B}"
MarkupText MTXT_FILE_LIB32A,    "{T}[B]   32-bit ANSI:[~]{T}"
MarkupText MTXT_FILE_LIB32W,    "{T}[B]   32-bit WIDE:[~]{T}"
MarkupText MTXT_FILE_LIB64A,    "{T}[B]   64-bit ANSI:[~]{T}"
MarkupText MTXT_FILE_LIB64W,    "{T}[B]   64-bit WIDE:[~]{T}"
MarkupText MTXT_FILE_NOT_FOUND, "[C#FF0000,I]File Not Found[~]"
MarkupText MTXT_OUTDATED,       "[C#FF0000,I]Outdated[~]"
MarkupText MTXT_INHER,          "{P}[H+1,B][U]Inheritance Path[~]:[~]     "
MarkupText MTXT_ARROW,          " [F'Wingdings']{#00E8}[~] "
MarkupText MTXT_LINK_BEG,       "[APP "
MarkupText MTXT_CHECKBOX_BEG,   "[APP "
MarkupText MTXT_CHECKBOX_END,   "]"
MarkupText MTXT_ICON_BEG,       "{C "
MarkupText MTXT_ICON_END,       "}"
MarkupText MTXT_ICON_VAR_UNK,   "{C 0}"                       ;0 = VARIABLETYPE_UNKNOWN
MarkupText MTXT_ICON_VAR_REG,   "{C 1}"                       ;1 = VARIABLETYPE_REGULAR
MarkupText MTXT_ICON_VAR_RED,   "{C 2}"                       ;2 = VARIABLETYPE_REDEFINED
MarkupText MTXT_ICON_VAR_OBJ,   "{C 3}"                       ;3 = VARIABLETYPE_OBJECT
MarkupText MTXT_DOT,            "."
MarkupText MTXT_UNKNOWN,        "[C#FF0000,I]Unknown[~]"
MarkupText MTXT_ABSTRACT,       "Abstract"
MarkupText MTXT_REGULAR,        "Regular"
MarkupText MTXT_REDEFINED,      "Redefined"
MarkupText MTXT_FINAL,          "Final"
MarkupText MTXT_CHECK,          "[F'OA Controls',C#007F00]{#F633}[~]"      ;check-lg
;MarkupText MTXT_CROSS,         "[F'OA Controls',C#FF0000]{#F659}[~]"      ;x-lg
MarkupText MTXT_LASTUPDATE,     "Last update: [%02hu/%02hu/%02hu %02hu:%02hu:%02hu]{T}"
MarkupText MTXT_MTDS,           "[H+1,B][U]Member Methods[~]:[~]        "
MarkupText MTXT_MTDS_HEADER,    "{P}{TABCLR}{TL 30}{TC 550}{TC 750}{TC 950}[B]{T}Name{T}Type{T}Implementation{T}Status[~]{P}"
MarkupText MTXT_INT_MTDS,       "[H+1,B][U]Interface Methods[~]:[~]"
MarkupText MTXT_INT_MTDS_HEAD,  "{P}{TABCLR}{TL 30}{TL 420}{TL 520}[B]{T}Name{T}Type{T}Arguments[~]{P}"
MarkupText MTXT_VARS,           "[H+1,B][U]Member Variables[~]:[~]       "
MarkupText MTXT_VARS_HEADER,    "{P}{TABCLR}{TL 30}{TC 550}{TC 750}{TC 950}[B]{T}Name{T}Type{T}Value{T}Status[~]{P}"
MarkupText MTXT_NO_INFO,        "[I]No information available[~]"
MarkupText MTXT_TPL_DEFAULTS,   "[I]Template Defaults[~]"

MarkupText MTXT_STYLE_ITALIC,   "[I]"
MarkupText MTXT_STYLE_BOLD,     "[B]"
MarkupText MTXT_STYLE_NONE,     "[H+0]"
MarkupText MTXT_STYLE_CLOSE,    "[~]"
MarkupText MTXT_PARA,           "{P}"
MarkupText MTXT_BREAK,          "{B}"
MarkupText MTXT_TAB,            "{T}"

MarkupText MTXT_REDEF_CHECK,    "[F'OA Controls']{#F26D}[~] Show redefined"   ;check-square
MarkupText MTXT_REDEF_UNCHECK,  "[F'OA Controls']{#F584}[~] Show redefined"   ;square


METHODTYPE_UNKNOWN          equ   0
METHODTYPE_STATIC           equ   1
METHODTYPE_VIRTUAL          equ   2
METHODTYPE_VIRTUAL_ABSTRACT equ   3
METHODTYPE_VIRTUAL_EVENT    equ   4
METHODTYPE_DYNAMIC          equ   5
METHODTYPE_DYNAMIC_ABSTRACT equ   6
METHODTYPE_DYNAMIC_EVENT    equ   7
METHODTYPE_INTERFACE        equ   8
METHODTYPE_INLINE           equ   9
METHODTYPE_REDEFINED        equ   10

METHODTYPE_STANDARD         equ   11
METHODTYPE_DISPATCH         equ   12


VARIABLETYPE_UNKNOWN        equ   0
VARIABLETYPE_REGULAR        equ   1
VARIABLETYPE_REDEFINED      equ   2
VARIABLETYPE_OBJECT         equ   3

.data
MarkupText MTXT_COLOR_REGULAR,  "[C@8]"           ;COLOR_WINDOWTEXT
MarkupText MTXT_COLOR_DISABLED, "[C@17]"          ;COLOR_GRAYTEXT
MarkupText MTXT_COLOR_ERROR,    "[C#FF0000]"
MarkupText MTXT_LINK_END,       ",C@26]"          ;COLOR_HOTLIGHT

.const
;Lookup tables

;Object Method Types
OMT_TEXT_TABLE \
  PSTRING $OfsTStr("Unknown")
  PSTRING $OfsTStr("Static")
  PSTRING $OfsTStr("Virtual")
  PSTRING $OfsTStr("Virtual")             ;Abstract
  PSTRING $OfsTStr("Virtual Event")       ;Event
  PSTRING $OfsTStr("Dynamic")
  PSTRING $OfsTStr("Dynamic")             ;Abstract
  PSTRING $OfsTStr("Dynamic Event")       ;Event
  PSTRING $OfsTStr("Interface")
  PSTRING $OfsTStr("Inline")
  PSTRING $OfsTStr("Redefined")
