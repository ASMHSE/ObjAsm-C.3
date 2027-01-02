; ==================================================================================================
; Title:      CalcSheet.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of CalcSheet objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Description:
;   CalcSheet calculates like a spreadsheet, but it has no window. A cell gets a text. If the text
;   starts with "=", it is a formula. After a change only the cells that depend on it are calculated
;   again, each one once and in the right order.
;
;   Cell texts
;     =A1+2       Formula
;     12.5  1e6   Number, decimal point
;     TRUE FALSE  Logical value
;     'text       Text, also if it looks like a number or a formula
;
;   Formulas
;     Operators, lowest priority first:  = <> < > <= >=    &    + -    * /    ^    - (sign)    %
;     Cells A1, $A$1, A$1, $A1 up to column FAN and row 1048576, ranges A1:C5
;     Texts "abc", a quote inside is doubled. Arguments are separated by commas or semicolons.
;     Functions: see CalcFunctions. They work with numbers, texts and logical values like in other
;     spreadsheets. Dates are days since 1899-12-30.
;
;   Errors in cells
;     #DIV/0!  #VALUE!  #REF!  #NUM!  #N/A  #CYCLE! (the formula depends on itself)
;     An error is passed on to all cells that use it.
;
;   A program needs
;     % include &MacPath&fMath.inc
;     MakeObjects Primer, Stream, HashMap, CalcSheet
; --------------------------------------------------------------------------------------------------

CALC_ROWS             equ   1048576                     ;20 bits of the key
CALC_COLS             equ   4096                        ;12 bits of the key
CALC_COL_BITS         equ   12
CALC_NUM_LEN          equ   48                          ;Buffer for a number or the name of a cell

;Return values of SetCell
CALC_OK               equ   0
CALC_ERR_SYNTAX       equ   1                           ;Something unexpected, dErrorPos = position
CALC_ERR_NAME         equ   2                           ;Unknown function or name
CALC_ERR_ARGS         equ   3                           ;Wrong number of arguments
CALC_ERR_QUOTE        equ   4                           ;The closing quote is missing
CALC_ERR_PAREN        equ   5                           ;A parenthesis is missing
CALC_ERR_DEPTH        equ   6                           ;Too many parentheses or arguments
CALC_ERR_CELL         equ   7                           ;There is no such cell
CALC_ERR_MEMORY       equ   8                           ;Out of memory
CALC_ERR_FULL         equ   9                           ;InsertRows/Cols: used cells would be lost

;Types of a value
CVT_EMPTY             equ   0
CVT_NUMBER            equ   1                           ;r8Number
CVT_TEXT              equ   2                           ;pText
CVT_BOOL              equ   3                           ;dCode = TRUE or FALSE
CVT_ERROR             equ   4                           ;dCode = CVE_xxx
CVT_RANGE             equ   5                           ;dKeys, only while calculating

;Errors of a value
CVE_DIV0              equ   1
CVE_VALUE             equ   2
CVE_REF               equ   3
CVE_NUM               equ   4
CVE_NA                equ   5
CVE_CYCLE             equ   6
CVE_COUNT             equ   6

CVF_OWNED             equ   BIT00                       ;pText has to be released

CALC_VALUE struct
  dType       DWORD     ?                               ;CVT_xxx
  dFlags      DWORD     ?                               ;CVF_xxx
  union
    r8Number  REAL8     ?
    pText     PSTRING   ?
    dCode     DWORD     ?
    dKeys     DWORD     2 dup(?)
  ends
CALC_VALUE ends
PCALC_VALUE typedef ptr CALC_VALUE

;Flags of a cell
CCF_DIRTY             equ   BIT00                       ;Has to be calculated, member of the dirty list
CCF_OPEN              equ   BIT01                       ;Waits for other cells
CCF_CYCLE             equ   BIT02                       ;Depends on itself
CCF_VOLATILE          equ   BIT03                       ;Calculated each time (TODAY, NOW)

PCALC_CELL typedef ptr CALC_CELL
PCALC_LINK typedef ptr CALC_LINK

CALC_CELL struct
  Value       CALC_VALUE {}
  dKey        DWORD     ?                               ;Row*CALC_COLS + column
  dFlags      DWORD     ?                               ;CCF_xxx
  dFormat     DWORD     ?                               ;Value of the application, see SetFormat
  pText       PSTRING   ?                               ;Entered text, NULL = no text
  pCode       POINTER   ?                               ;Formula: -> CALC_TOKENs
  pUsers      POINTER   ?                               ;-> First CALC_LINK of a formula that uses it
  pLinks      POINTER   ?                               ;Formula: -> first CALC_LINK to what it uses
  pPrev       POINTER   ?                               ;Dirty list
  pNext       POINTER   ?
CALC_CELL ends

CALC_LINK struct                                        ;A formula uses a cell or a range
  pUser       POINTER   ?                               ;-> CALC_CELL of the formula
  pSource     POINTER   ?                               ;-> Used CALC_CELL, NULL = range
  pNextLink   POINTER   ?                               ;Next one of the same formula
  pPrevUser   POINTER   ?                               ;Other formulas that use the same cell or,
  pNextUser   POINTER   ?                               ;  for ranges, all ranges of the sheet
  dKey1       DWORD     ?                               ;Range: first and last cell
  dKey2       DWORD     ?
CALC_LINK ends

CALC_RANGE struct
  dTop        DWORD     ?                               ;Rows and columns, including the last ones
  dBottom     DWORD     ?
  dLeft       DWORD     ?
  dRight      DWORD     ?
CALC_RANGE ends
PCALC_RANGE typedef ptr CALC_RANGE


; --------------------------------------------------------------------------------------------------
; Object:     CalcMap
; Purpose:    HashMap of the cells. The key is the position of the cell, not a pointer.

Object CalcMap, CalcMapID, HashMap
  RedefineMethod    Delete,           POINTER
  RedefineMethod    DestroyItem,      POINTER
  RedefineMethod    GetItemKey,       POINTER
  RedefineMethod    Hash,             POINTER
  RedefineMethod    OnCollision,      XWORD
  RedefineMethod    Search,           POINTER
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     CalcSheet
; Purpose:    Cells with values and formulas.
; Notes:      - Rows and columns start with 0.
;             - Between BeginUpdate and EndUpdate nothing is calculated. Use it for many changes.
;             - CellChanged is called for each cell that was changed or calculated again. A
;               descendant can redefine it, but must not change cells there.
;             - Store and Load save the entered texts and the formats, the values are calculated after
;               loading.
;             - SetFormat keeps a number for a cell, also for an empty one. Its meaning belongs to the
;               application, 0 = standard. It moves with the cell, CopyCell copies it.
;             - The object is not thread safe.

Object CalcSheet, CalcSheetID, Streamable
  VirtualMethod     BeginUpdate
  DynamicMethod     CellChanged,      PCALC_CELL
  VirtualMethod     Clear
  VirtualMethod     CopyCell,         DWORD, DWORD, DWORD, DWORD
  VirtualMethod     DeleteCols,       DWORD, DWORD
  VirtualMethod     DeleteRows,       DWORD, DWORD
  RedefineMethod    Done
  VirtualMethod     EndUpdate
  VirtualMethod     FollowMove,       PCALC_CELL, PCALC_RANGE, SDWORD, SDWORD
  VirtualMethod     GetCell,          DWORD, DWORD
  VirtualMethod     GetFormat,        DWORD, DWORD
  VirtualMethod     GetSource,        DWORD, DWORD
  VirtualMethod     GetText,          DWORD, DWORD, PSTRING, DWORD
  VirtualMethod     GetUsedRange,     PCALC_RANGE
  RedefineMethod    Init,             POINTER
  VirtualMethod     InsertCols,       DWORD, DWORD
  VirtualMethod     InsertRows,       DWORD, DWORD
  RedefineMethod    Load,             $ObjPtr(Stream), PDESER_INFO
  VirtualMethod     MoveFormula,      PSTRING, SDWORD, SDWORD
  VirtualMethod     Recalc
  VirtualMethod     RecalcAll
  VirtualMethod     SetCell,          DWORD, DWORD, PSTRING
  VirtualMethod     SetFormat,        DWORD, DWORD, DWORD
  VirtualMethod     ShiftCells,       DWORD, DWORD, SDWORD
  RedefineMethod    Store,            $ObjPtr(Stream)

  Embed             Map,              CalcMap
  DefineVariable    pRanges,          POINTER,    NULL  ;-> First CALC_LINK of a range
  DefineVariable    pFirst,           POINTER,    NULL  ;Dirty list
  DefineVariable    pLast,            POINTER,    NULL
  DefineVariable    pStack,           POINTER,    NULL  ;CALC_VALUEs while calculating
  DefineVariable    pActive,          POINTER,    NULL  ;-> Cell that is calculated now
  DefineVariable    dLock,            DWORD,      0     ;BeginUpdate
  DefineVariable    dVolatile,        DWORD,      0     ;Number of cells with CCF_VOLATILE
  DefineVariable    dErrorPos,        DWORD,      0     ;SetCell: position of the error in the text
  DefineVariable    dCalculated,      DWORD,      0     ;Formulas calculated by the last Recalc
ObjectEnd


;For controls that show the cells
CalcShow              proto :POINTER, :POINTER, :DWORD  ;-> CALC_VALUE, -> buffer, size in characters
CalcWriteRef          proto :POINTER, :DWORD, :DWORD    ;-> Buffer, key of a cell, 0


; ==================================================================================================

if IMPLEMENT

CALC_STACK            equ   256                         ;Values of one formula at the same time
CALC_DEPTH            equ   100                         ;Parentheses inside each other

;Operations of a compiled formula
CTK_END               equ   0
CTK_NUMBER            equ   1
CTK_TEXT              equ   2                           ;dPos, dLen: text with quotes
CTK_BOOL              equ   3
CTK_ERROR             equ   4
CTK_CELL              equ   5                           ;dKeys[0], dArg = CTR_xxx
CTK_RANGE             equ   6                           ;dKeys, dArg = CTR_xxx
CTK_NEG               equ   7
CTK_PERCENT           equ   8
CTK_EQ                equ   9
CTK_NE                equ   10
CTK_LT                equ   11
CTK_GT                equ   12
CTK_LE                equ   13
CTK_GE                equ   14
CTK_CONCAT            equ   15
CTK_ADD               equ   16
CTK_SUB               equ   17
CTK_MUL               equ   18
CTK_DIV               equ   19
CTK_POW               equ   20
CTK_IF                equ   21                          ;dKeys = token if FALSE, token if error
CTK_IFERROR           equ   22                          ;dKeys[0] = token if there is no error
CTK_JUMP              equ   23                          ;dKeys[0] = token
CTK_FUNC              equ   24                          ;pFunc, dArg = number of arguments

;Parts of a reference that don't change when it is copied ($)
CTR_ROW1              equ   BIT00
CTR_COL1              equ   BIT01
CTR_ROW2              equ   BIT02
CTR_COL2              equ   BIT03
CTR_SINGLE            equ   BIT04                       ;CTK_RANGE of one cell, written as A1

CALC_TOKEN struct
  dOp         DWORD     ?                               ;CTK_xxx
  dArg        DWORD     ?
  dPos        DWORD     ?                               ;Place in the text of the formula
  dLen        DWORD     ?
  union
    r8Number  REAL8     ?
    dCode     DWORD     ?
    dKeys     DWORD     2 dup(?)
    pFunc     POINTER   ?
  ends
CALC_TOKEN ends

CALC_PARSER struct
  pStart      PSTRING   ?                               ;Formula with "="
  pPos        PSTRING   ?                               ;Next character
  pTokens     POINTER   ?
  dCount      DWORD     ?
  dLimit      DWORD     ?
  dDepth      DWORD     ?
  sdStack     SDWORD    ?                               ;Values on the stack at this place
  dError      DWORD     ?
  dVolatile   DWORD     ?
CALC_PARSER ends

CFF_RANGE             equ   BIT00                       ;A cell as argument is passed as range
CFF_ERRORS            equ   BIT01                       ;The function looks for errors itself
CFF_VOLATILE          equ   BIT02
CFF_MATH              equ   BIT03                       ;st(0) -> st(0), eax = FALSE: #NUM!
CFF_IF                equ   BIT04
CFF_IFERROR           equ   BIT05

CALC_FUNC struct
  pName       PSTRING   ?
  pProc       POINTER   ?
  dID         DWORD     ?
  bMin        BYTE      ?                               ;Number of arguments
  bMax        BYTE      ?
  wFlags      WORD      ?                               ;CFF_xxx
CALC_FUNC ends

CalcMathProc typedef proto
PCalcMathProc typedef ptr CalcMathProc
;-> CalcSheet, -> arguments (the result replaces the first one), number of arguments, dID
CalcFuncProc typedef proto :POINTER, :POINTER, :DWORD, :DWORD
PCalcFuncProc typedef ptr CalcFuncProc

CALC_ITER struct                                        ;Existing cells of a range
  pMap        POINTER   ?
  dTop        DWORD     ?
  dBottom     DWORD     ?
  dLeft       DWORD     ?
  dRight      DWORD     ?
  dRow        DWORD     ?
  dCol        DWORD     ?
  dIndex      DWORD     ?
  dByMap      DWORD     ?                               ;TRUE = go through all cells of the sheet
CALC_ITER ends

CALC_MOVE struct                                        ;How references are changed
  dMode       DWORD     ?                               ;CMM_xxx
  sdRows      SDWORD    ?                               ;CMM_COPY, CMM_BLOCK: distance
  sdCols      SDWORD    ?
  dStart      DWORD     ?                               ;CMM_ROWS, CMM_COLS
  sdCount     SDWORD    ?                               ;  > 0: inserted, < 0: deleted
  Block       CALC_RANGE {}                             ;CMM_BLOCK: cells that are moved
CALC_MOVE ends

CMM_ROWS              equ   0
CMM_COLS              equ   1
CMM_COPY              equ   2
CMM_BLOCK             equ   3

CalcFree              proto :POINTER
CalcPutError          proto :POINTER, :DWORD
CalcPutBool           proto :POINTER, :DWORD
CalcPutInt            proto :POINTER, :SDWORD
CalcPutText           proto :POINTER, :POINTER
CalcPutSt0            proto :POINTER
CalcReadNumber        proto :POINTER, :POINTER
CalcTextToNumber      proto :POINTER, :POINTER
CalcNumberToText      proto :POINTER, :POINTER
CalcToNumber          proto :POINTER
CalcToInt             proto :POINTER, :POINTER
CalcToBool            proto :POINTER, :POINTER
CalcToText            proto :POINTER
CalcShow              proto :POINTER, :POINTER, :DWORD
CalcCompare           proto :POINTER, :POINTER
CalcReadRef           proto :POINTER, :POINTER, :POINTER
CalcWriteRef          proto :POINTER, :DWORD, :DWORD
CalcIsNameChar        proto :POINTER
CalcFind              proto :POINTER, :DWORD
CalcIterInit          proto :POINTER, :POINTER, :DWORD, :DWORD
CalcIterNext          proto :POINTER
CalcFail              proto :POINTER, :DWORD
CalcSkip              proto :POINTER
CalcEmit              proto :POINTER, :DWORD, :DWORD, :POINTER
CalcParseFunc         proto :POINTER, :POINTER
CalcParseValue        proto :POINTER
CalcParse             proto :POINTER, :DWORD
CalcCompile           proto :POINTER, :POINTER
CalcMoveAxis          proto :POINTER, :POINTER, :POINTER, :DWORD
CalcRewrite           proto :POINTER, :POINTER, :POINTER
CalcMathAbs           proto
CalcMathAcos          proto
CalcMathAsin          proto
CalcMathAtan          proto
CalcMathCos           proto
CalcMathDegrees       proto
CalcMathExp           proto
CalcMathInt           proto
CalcMathLn            proto
CalcMathLog10         proto
CalcMathRadians       proto
CalcMathSign          proto
CalcMathSin           proto
CalcMathSqrt          proto
CalcMathTan           proto
CalcPower             proto :POINTER, :POINTER
CalcModulo            proto
CalcAggAdd            proto :POINTER, :POINTER
CalcAggResult         proto :POINTER, :POINTER
CalcAggInit           proto :POINTER, :DWORD
CalcFuncAgg           proto :POINTER, :POINTER, :DWORD, :DWORD
CalcReadCriterion     proto :POINTER, :POINTER
CalcTest              proto :DWORD, :SDWORD
CalcMatch             proto :POINTER, :POINTER
CalcFuncAggIf         proto :POINTER, :POINTER, :DWORD, :DWORD
CalcGetCellValue      proto :POINTER, :DWORD, :POINTER
CalcFuncLogic         proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncNumber        proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncChoose        proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncIs            proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncText          proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncDate          proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncPlace         proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncLookup        proto :POINTER, :POINTER, :DWORD, :DWORD
CalcMatchAll          proto :POINTER, :DWORD, :POINTER, :POINTER, :DWORD
CalcSort              proto :POINTER, :DWORD
CalcFuncMedian        proto :POINTER, :POINTER, :DWORD, :DWORD
CalcFuncPayment       proto :POINTER, :POINTER, :DWORD, :DWORD
CalcSplitTime         proto :POINTER, :POINTER
CalcOutNumber         proto :POINTER, :DWORD, :DWORD
CalcReadSection       proto :POINTER, :DWORD, :POINTER, :POINTER
CalcTextDate          proto :POINTER, :POINTER, :POINTER, :POINTER
CalcTextNumber        proto :POINTER, :POINTER, :POINTER, :POINTER, :DWORD
CalcFuncFormat        proto :POINTER, :POINTER, :DWORD, :DWORD
CalcOutDigits         proto :POINTER, :DWORD, :POINTER

.data
align 8
CalcErrors            PSTRING   $OfsCStr("#DIV/0", 21h), $OfsCStr("#VALUE", 21h), $OfsCStr("#REF", 21h)
                      PSTRING   $OfsCStr("#NUM", 21h), $OfsCStr("#N/A"), $OfsCStr("#CYCLE", 21h)
CStr szCalcTrue,      "TRUE"
CStr szCalcFalse,     "FALSE"
CStr szCalcEmpty,     ""

.const
align 8
r8CalcHalf            REAL8     0.5
r8CalcTen             REAL8     10.0
r8CalcHundred         REAL8     100.0
r8Calc180             REAL8     180.0
r8CalcDayTicks        REAL8     864000000000.0          ;100 ns
r8CalcBaseDay         REAL8     109205.0                ;Days from 1601-01-01 to 1899-12-30
r8CalcLastDay         REAL8     2958466.0               ;9999-12-31 + 1
r8CalcDaySecs         REAL8     86400.0
r8CalcLarge           REAL8     1.0E17
r8CalcDigits15        REAL8     1.0E15
r8CalcThousand        REAL8     1000.0
r8CalcNoise           REAL8     2.0E-15                 ;Smaller differences come from the binary numbers
r8CalcNoiseMax        REAL8     0.01
CalcNoValue           CALC_VALUE {}                     ;Empty cell

.code

; ==================================================================================================
;  Values
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcFree
; Purpose:    Release the text of a value. The value is empty then.
; Arguments:  Arg1: -> CALC_VALUE.
; Return:     Nothing.

CalcFree proc uses xbx, pValue:POINTER
  mov xbx, pValue
  .if [xbx].CALC_VALUE.dType == CVT_TEXT && ([xbx].CALC_VALUE.dFlags & CVF_OWNED)
    invoke StrDispose, [xbx].CALC_VALUE.pText
  .endif
  m2z [xbx].CALC_VALUE.dType
  m2z [xbx].CALC_VALUE.dFlags
  ret
CalcFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcPutError, CalcPutBool, CalcPutInt, CalcPutText, CalcPutSt0
; Purpose:    Replace a value.
; Arguments:  Arg1: -> CALC_VALUE.
;             Arg2: CVE_xxx, BOOL, number or -> text on the heap, which belongs to the value then.
;                   CalcPutSt0: st(0) is taken from the FPU. Without a valid number: #NUM!
; Return:     eax = FALSE for an error, otherwise TRUE.

CalcPutError proc uses xbx, pValue:POINTER, dCode:DWORD
  mov xbx, pValue
  invoke CalcFree, xbx
  mov [xbx].CALC_VALUE.dType, CVT_ERROR
  m2m [xbx].CALC_VALUE.dCode, dCode, ecx
  xor eax, eax
  ret
CalcPutError endp

CalcPutBool proc uses xbx, pValue:POINTER, dCode:DWORD
  mov xbx, pValue
  invoke CalcFree, xbx
  mov [xbx].CALC_VALUE.dType, CVT_BOOL
  xor eax, eax
  .if dCode != 0
    inc eax
  .endif
  mov [xbx].CALC_VALUE.dCode, eax
  mov eax, TRUE
  ret
CalcPutBool endp

CalcPutInt proc uses xbx, pValue:POINTER, sdNumber:SDWORD
  mov xbx, pValue
  invoke CalcFree, xbx
  mov [xbx].CALC_VALUE.dType, CVT_NUMBER
  fild sdNumber
  fstp [xbx].CALC_VALUE.r8Number
  mov eax, TRUE
  ret
CalcPutInt endp

CalcPutText proc uses xbx, pValue:POINTER, pString:POINTER
  mov xbx, pValue
  invoke CalcFree, xbx
  mov xax, pString
  .if xax == NULL                                       ;Out of memory
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif
  mov [xbx].CALC_VALUE.pText, xax
  mov [xbx].CALC_VALUE.dType, CVT_TEXT
  mov [xbx].CALC_VALUE.dFlags, CVF_OWNED
  mov eax, TRUE
  ret
CalcPutText endp

CalcPutSt0 proc uses xbx, pValue:POINTER
  local r8Result:REAL8

  fstp r8Result
  fnclex
  mov xbx, pValue
  invoke CalcFree, xbx
  mov eax, DWORD ptr r8Result[4]
  and eax, 7FF00000h
  .if eax == 7FF00000h                                  ;Infinite or not a number
    invoke CalcPutError, xbx, CVE_NUM
    ret
  .endif
  mov [xbx].CALC_VALUE.dType, CVT_NUMBER
  fld r8Result
  fstp [xbx].CALC_VALUE.r8Number
  mov eax, TRUE
  ret
CalcPutSt0 endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcReadNumber
; Purpose:    Read an unsigned number. More than 18 digits are possible, the rest is ignored.
; Arguments:  Arg1: -> Text.
;             Arg2: -> REAL8.
; Return:     xax -> First character after the number or NULL if there is no number.

CalcReadNumber proc uses xbx xdi xsi, pString:POINTER, pNumber:POINTER
  local cDigits[CALC_NUM_LEN]:CHR, dDigits:DWORD, sdExp:SDWORD, dPoint:DWORD, dAny:DWORD
  local sdValue:SDWORD, dMinus:DWORD, pEnd:POINTER

  mov xbx, pString
  lea xdi, cDigits
  m2z dDigits
  m2z sdExp
  m2z dPoint
  m2z dAny
  .while TRUE
    movzx eax, CHR ptr [xbx]
    .if eax == '.' && dPoint == FALSE
      inc dPoint
    .elseif eax >= '0' && eax <= '9'
      inc dAny
      .if eax != '0' || dDigits != 0
        .if dDigits < 18
          mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
          add xdi, sizeof(CHR)
          inc dDigits
          mov ecx, dPoint
          sub sdExp, ecx
        .elseif dPoint == FALSE
          inc sdExp
        .endif
      .elseif dPoint != FALSE
        dec sdExp                                       ;Zeros after the point
      .endif
    .else
      .break
    .endif
    add xbx, sizeof(CHR)
  .endw
  .if dAny == 0
    xor eax, eax
    ret
  .endif

  movzx eax, CHR ptr [xbx]
  .if eax == 'e' || eax == 'E'
    mov pEnd, xbx                                       ;"E" without digits doesn't belong to it
    add xbx, sizeof(CHR)
    m2z dMinus
    m2z sdValue
    movzx eax, CHR ptr [xbx]
    .if eax == '-'
      inc dMinus
      add xbx, sizeof(CHR)
    .elseif eax == '+'
      add xbx, sizeof(CHR)
    .endif
    movzx eax, CHR ptr [xbx]
    .if eax >= '0' && eax <= '9'
      .while eax >= '0' && eax <= '9'
        .if sdValue < 10000
          mov ecx, sdValue
          lea ecx, [ecx + 4*ecx]
          lea ecx, [eax + 2*ecx - '0']
          mov sdValue, ecx
        .endif
        add xbx, sizeof(CHR)
        movzx eax, CHR ptr [xbx]
      .endw
      mov eax, sdValue
      .if dMinus != FALSE
        neg eax
      .endif
      add sdExp, eax
    .else
      mov xbx, pEnd
    .endif
  .endif

  .if dDigits == 0
    fldz
  .else
    mov eax, sdExp
    .if SDWORD ptr eax < -400                           ;Too small for a REAL8
      fldz
    .elseif SDWORD ptr eax > 400
      xor eax, eax
      ret
    .else
      mov CHR ptr [xdi], 'E'
      add xdi, sizeof(CHR)
      .if SDWORD ptr eax < 0
        mov CHR ptr [xdi], '-'
        add xdi, sizeof(CHR)
        neg eax
      .endif
      mov esi, eax
      invoke udword2dec, xdi, esi
      invoke StrToSt0, addr cDigits
      .if eax != f_OK
        xor eax, eax
        ret
      .endif
    .endif
  .endif
  mov xdi, pNumber
  fstp REAL8 ptr [xdi]
  fnclex
  mov eax, DWORD ptr [xdi + 4]
  and eax, 7FF00000h
  .if eax == 7FF00000h                                  ;Too large
    xor eax, eax
    ret
  .endif
  mov xax, xbx
  ret
CalcReadNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcTextToNumber
; Purpose:    Read a text that is only a number, with sign and spaces around it.
; Arguments:  Arg1: -> Text.
;             Arg2: -> REAL8.
; Return:     eax = TRUE if it is a number.

CalcTextToNumber proc uses xbx xdi, pString:POINTER, pNumber:POINTER
  local dMinus:DWORD

  mov xbx, pString
  m2z dMinus
  .while CHR ptr [xbx] == ' '
    add xbx, sizeof(CHR)
  .endw
  .if CHR ptr [xbx] == '-'
    inc dMinus
    add xbx, sizeof(CHR)
  .elseif CHR ptr [xbx] == '+'
    add xbx, sizeof(CHR)
  .endif
  invoke CalcReadNumber, xbx, pNumber
  .if xax != NULL
    mov xbx, xax
    .while CHR ptr [xbx] == ' '
      add xbx, sizeof(CHR)
    .endw
    xor eax, eax
    .if CHR ptr [xbx] == 0
      mov xdi, pNumber
      .if dMinus != FALSE
        fld REAL8 ptr [xdi]
        fchs
        fstp REAL8 ptr [xdi]
      .endif
      inc eax
    .endif
  .endif
  ret
CalcTextToNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcNumberToText
; Purpose:    Write a number with up to 15 digits.
; Arguments:  Arg1: -> REAL8.
;             Arg2: -> Buffer, CALC_NUM_LEN characters.
; Return:     Nothing.

CalcNumberToText proc uses xbx xdi xsi, pNumber:POINTER, pBuffer:POINTER
  local sdExp:SDWORD, cExp[CALC_NUM_LEN]:CHR

  mov xbx, pNumber
  mov xdi, pBuffer
  fld REAL8 ptr [xbx]
  ftst
  fnstsw ax
  sahf
  .if ZERO?
    fstp st(0)
    mov CHR ptr [xdi], '0'
    mov CHR ptr [xdi + sizeof(CHR)], 0
    ret
  .endif
  fld st(0)
  fabs
  fLogT
  fRndDn
  fistp sdExp
  .if sdExp >= 15 || sdExp < -4
    invoke St0ToStr, xdi, 0, 14, f_SCI
    fstp st(0)
    ;"-1.25000000000000E-0005" -> "-1.25E-5"
    mov xsi, xdi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != 'E'
      add xsi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == 'E'
      lea xbx, [xsi + sizeof(CHR)]
      .while CHR ptr [xsi - sizeof(CHR)] == '0'
        sub xsi, sizeof(CHR)
      .endw
      .if CHR ptr [xsi - sizeof(CHR)] == '.'
        sub xsi, sizeof(CHR)
      .endif
      mov CHR ptr [xsi], 'E'
      add xsi, sizeof(CHR)
      .if CHR ptr [xbx] == '-' || CHR ptr [xbx] == '+'
        movzx eax, CHR ptr [xbx]
        mov CHR ptr [xsi], $SubReg(eax, sizeof(CHR))
        add xsi, sizeof(CHR)
        add xbx, sizeof(CHR)
      .else
        mov CHR ptr [xsi], '+'
        add xsi, sizeof(CHR)
      .endif
      .while CHR ptr [xbx] == '0'
        add xbx, sizeof(CHR)
      .endw
      invoke StrCCopy, addr cExp, xbx, CALC_NUM_LEN - 1
      invoke StrCopy, xsi, addr cExp
    .endif
  .else
    mov esi, 14
    sub esi, sdExp
    .if esi > 15
      mov esi, 15
    .endif
    invoke St0ToStr, xdi, 0, esi, f_NOR or f_TRIM
    fstp st(0)
    ;No point at the end, no space at the start
    invoke StrLength, xdi
    .if eax > 0
      lea xsi, [xdi + sizeof(CHR)*xax - sizeof(CHR)]
      .if CHR ptr [xsi] == '.'
        mov CHR ptr [xsi], 0
      .endif
    .endif
  .endif
  .if CHR ptr [xdi] == ' '
    invoke StrCopy, xdi, addr [xdi + sizeof(CHR)]
  .endif
  fnclex
  ret
CalcNumberToText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcToNumber
; Purpose:    Convert a value to a number. Texts that are no number become #VALUE!
; Arguments:  Arg1: -> CALC_VALUE.
; Return:     eax = FALSE if the value is an error now.

CalcToNumber proc uses xbx, pValue:POINTER
  local r8Result:REAL8

  mov xbx, pValue
  mov eax, [xbx].CALC_VALUE.dType
  .if eax == CVT_NUMBER
    mov eax, TRUE
  .elseif eax == CVT_EMPTY
    invoke CalcPutInt, xbx, 0
  .elseif eax == CVT_BOOL
    invoke CalcPutInt, xbx, [xbx].CALC_VALUE.dCode
  .elseif eax == CVT_TEXT
    invoke CalcTextToNumber, [xbx].CALC_VALUE.pText, addr r8Result
    .if eax != FALSE
      fld r8Result
      invoke CalcPutSt0, xbx
    .else
      invoke CalcPutError, xbx, CVE_VALUE
    .endif
  .elseif eax == CVT_RANGE
    invoke CalcPutError, xbx, CVE_VALUE
  .else
    xor eax, eax
  .endif
  ret
CalcToNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcToInt
; Purpose:    Convert a value to an integer, without the fraction.
; Arguments:  Arg1: -> CALC_VALUE.
;             Arg2: -> SDWORD. Too large numbers are limited.
; Return:     eax = FALSE if the value is an error now.

CalcToInt proc uses xbx xdi, pValue:POINTER, pInteger:POINTER
  local sdLimit:SDWORD

  mov xbx, pValue
  invoke CalcToNumber, xbx
  .if eax != FALSE
    mov xdi, pInteger
    mov sdLimit, 7FFFFFFFh
    fild sdLimit
    fld [xbx].CALC_VALUE.r8Number
    fcomi st(0), st(1)
    .if !CARRY?                                         ;Larger
      fstp st(0)
    .else
      fxch
      fchs
      fcomi st(0), st(1)
      .if CARRY?
        fxch
      .endif
      fstp st(1)
    .endif
    fInt
    .if [xbx].CALC_VALUE.dType == CVT_NUMBER
      fistp SDWORD ptr [xdi]
    .endif
    mov eax, TRUE
  .endif
  ret
CalcToInt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcToBool
; Purpose:    Convert a value to a logical value.
; Arguments:  Arg1: -> CALC_VALUE.
;             Arg2: -> DWORD: TRUE or FALSE.
; Return:     eax = FALSE if the value is an error now.

CalcToBool proc uses xbx xdi, pValue:POINTER, pBool:POINTER
  mov xbx, pValue
  mov xdi, pBool
  .if [xbx].CALC_VALUE.dType == CVT_BOOL
    m2m DWORD ptr [xdi], [xbx].CALC_VALUE.dCode, eax
    mov eax, TRUE
    ret
  .elseif [xbx].CALC_VALUE.dType == CVT_TEXT
    invoke StrIComp, [xbx].CALC_VALUE.pText, offset szCalcTrue
    .if eax == 0
      mov DWORD ptr [xdi], TRUE
      inc eax
      ret
    .endif
    invoke StrIComp, [xbx].CALC_VALUE.pText, offset szCalcFalse
    .if eax == 0
      mov [xdi], eax
      inc eax
      ret
    .endif
  .endif
  invoke CalcToNumber, xbx
  .if eax != FALSE
    fld [xbx].CALC_VALUE.r8Number
    ftst
    fnstsw ax
    fstp st(0)
    sahf
    mov ecx, FALSE
    .if !ZERO?
      inc ecx
    .endif
    mov DWORD ptr [xdi], ecx
    mov eax, TRUE
  .endif
  ret
CalcToBool endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcToText
; Purpose:    Convert a value to a text. It can still belong to a cell.
; Arguments:  Arg1: -> CALC_VALUE.
; Return:     eax = FALSE if the value is an error now.

CalcToText proc uses xbx, pValue:POINTER
  local cText[CALC_NUM_LEN]:CHR

  mov xbx, pValue
  mov eax, [xbx].CALC_VALUE.dType
  .if eax == CVT_TEXT
    mov eax, TRUE
  .elseif eax == CVT_ERROR
    xor eax, eax
  .elseif eax == CVT_RANGE
    invoke CalcPutError, xbx, CVE_VALUE
  .else
    invoke CalcShow, xbx, addr cText, CALC_NUM_LEN
    invoke CalcPutText, xbx, $invoke(StrNew, addr cText)
  .endif
  ret
CalcToText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcShow
; Purpose:    Write a value as it is shown.
; Arguments:  Arg1: -> CALC_VALUE.
;             Arg2: -> Buffer.
;             Arg3: Size of the buffer in characters.
; Return:     Nothing.

CalcShow proc uses xbx xdi xsi, pValue:POINTER, pBuffer:POINTER, dChars:DWORD
  local cNumber[CALC_NUM_LEN]:CHR

  mov xbx, pValue
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  mov eax, [xbx].CALC_VALUE.dType
  xor esi, esi
  .if eax == CVT_NUMBER
    invoke CalcNumberToText, addr [xbx].CALC_VALUE.r8Number, addr cNumber
    lea xsi, cNumber
  .elseif eax == CVT_TEXT
    mov xsi, [xbx].CALC_VALUE.pText
  .elseif eax == CVT_BOOL
    lea xsi, szCalcFalse
    .if [xbx].CALC_VALUE.dCode != FALSE
      lea xsi, szCalcTrue
    .endif
  .elseif eax == CVT_ERROR
    lea xsi, CalcErrors
    mov eax, [xbx].CALC_VALUE.dCode
    mov xsi, [xsi + sizeof(POINTER)*xax - sizeof(POINTER)]
  .endif
  .if xsi != NULL && dChars > 1
    mov ebx, dChars
    dec ebx
    invoke StrCCopy, xdi, xsi, ebx
  .endif
  ret
CalcShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcCompare
; Purpose:    Compare two values. Numbers are smaller than texts, texts are smaller than logical
;             values. An empty cell is 0, "" or FALSE.
; Arguments:  Arg1: -> CALC_VALUE 1.
;             Arg2: -> CALC_VALUE 2.
; Return:     eax < 0, 0 or > 0.

CalcCompare proc uses xbx xdi xsi, pValue1:POINTER, pValue2:POINTER
  local r8Zero:REAL8

  fldz
  fstp r8Zero
  mov xbx, pValue1
  mov xdi, pValue2
  mov eax, [xbx].CALC_VALUE.dType
  mov ecx, [xdi].CALC_VALUE.dType
  .if eax == CVT_EMPTY
    mov eax, ecx
  .elseif ecx == CVT_EMPTY
    mov ecx, eax
  .endif
  .if eax != ecx
    sub eax, ecx
    ret
  .endif

  .if eax == CVT_TEXT
    lea xdx, szCalcEmpty
    .if [xbx].CALC_VALUE.dType == CVT_TEXT
      mov xdx, [xbx].CALC_VALUE.pText
    .endif
    lea xcx, szCalcEmpty
    .if [xdi].CALC_VALUE.dType == CVT_TEXT
      mov xcx, [xdi].CALC_VALUE.pText
    .endif
    mov xbx, xdx
    mov xdi, xcx
    invoke lstrcmpi, xbx, xdi
  .elseif eax == CVT_NUMBER
    .if [xdi].CALC_VALUE.dType == CVT_NUMBER
      fld [xdi].CALC_VALUE.r8Number
    .else
      fld r8Zero
    .endif
    .if [xbx].CALC_VALUE.dType == CVT_NUMBER
      fld [xbx].CALC_VALUE.r8Number
    .else
      fld r8Zero
    .endif
    xor eax, eax
    fcomip st(0), st(1)
    .if !ZERO?
      mov eax, 1
      .if CARRY?
        mov eax, -1
      .endif
    .endif
    fstp st(0)
  .elseif eax == CVT_EMPTY
    xor eax, eax
  .else
    xor eax, eax
    .if [xbx].CALC_VALUE.dType != CVT_EMPTY
      mov eax, [xbx].CALC_VALUE.dCode
    .endif
    .if [xdi].CALC_VALUE.dType != CVT_EMPTY
      sub eax, [xdi].CALC_VALUE.dCode
    .endif
  .endif
  ret
CalcCompare endp

; ==================================================================================================
;  References
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcReadRef
; Purpose:    Read the name of a cell, like A1 or $B$12.
; Arguments:  Arg1: -> Text.
;             Arg2: -> DWORD, key of the cell.
;             Arg3: -> DWORD, CTR_ROW1 and CTR_COL1.
; Return:     xax -> First character after the name or NULL if it isn't a cell.

CalcReadRef proc uses xbx xdi xsi, pString:POINTER, pKey:POINTER, pFixed:POINTER
  local dFixed:DWORD

  mov xbx, pString
  xor edi, edi                                          ;Column + 1
  xor esi, esi                                          ;Row + 1
  m2z dFixed
  .if CHR ptr [xbx] == '$'
    or dFixed, CTR_COL1
    add xbx, sizeof(CHR)
  .endif
  .while TRUE
    movzx eax, CHR ptr [xbx]
    .if eax >= 'a' && eax <= 'z'
      sub eax, 'a' - 'A'
    .endif
    .break .if eax < 'A' || eax > 'Z'
    imul edi, edi, 26
    lea edi, [edi + eax - 'A' + 1]
    .if edi > CALC_COLS
      xor eax, eax
      ret
    .endif
    add xbx, sizeof(CHR)
  .endw
  .if edi != 0
    .if CHR ptr [xbx] == '$'
      or dFixed, CTR_ROW1
      add xbx, sizeof(CHR)
    .endif
    .while TRUE
      movzx eax, CHR ptr [xbx]
      .break .if eax < '0' || eax > '9'
      lea esi, [esi + 4*esi]
      lea esi, [eax + 2*esi - '0']
      .if esi > CALC_ROWS
        xor eax, eax
        ret
      .endif
      add xbx, sizeof(CHR)
    .endw
  .endif
  invoke CalcIsNameChar, xbx
  .if esi == 0 || eax != FALSE || CHR ptr [xbx] == '(' || CHR ptr [xbx] == '$'
    xor eax, eax
    ret
  .endif
  dec esi
  shl esi, CALC_COL_BITS
  lea ecx, [esi + edi - 1]
  mov xdx, pKey
  mov [xdx], ecx
  mov xdx, pFixed
  m2m DWORD ptr [xdx], dFixed, ecx
  mov xax, xbx
  ret
CalcReadRef endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcWriteRef
; Purpose:    Write the name of a cell.
; Arguments:  Arg1: -> Buffer, CALC_NUM_LEN characters.
;             Arg2: Key of the cell.
;             Arg3: CTR_ROW1 and CTR_COL1.
; Return:     xax -> Closing zero.

CalcWriteRef proc uses xbx xdi, pBuffer:POINTER, dKey:DWORD, dFixed:DWORD
  mov xdi, pBuffer
  .if dFixed & CTR_COL1
    mov CHR ptr [xdi], '$'
    add xdi, sizeof(CHR)
  .endif
  mov ebx, dKey
  and ebx, CALC_COLS - 1
  .if ebx >= 26 + 26*26
    sub ebx, 26 + 26*26
    mov eax, ebx
    xor edx, edx
    mov ecx, 26*26
    div ecx
    mov ebx, edx
    add eax, 'A'
    mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
    add xdi, sizeof(CHR)
    add ebx, 26
  .endif
  .if ebx >= 26
    mov eax, ebx
    xor edx, edx
    mov ecx, 26
    div ecx
    mov ebx, edx
    add eax, 'A' - 1
    mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
    add xdi, sizeof(CHR)
  .endif
  add ebx, 'A'
  mov CHR ptr [xdi], $SubReg(ebx, sizeof(CHR))
  add xdi, sizeof(CHR)
  .if dFixed & CTR_ROW1
    mov CHR ptr [xdi], '$'
    add xdi, sizeof(CHR)
  .endif
  mov ebx, dKey
  shr ebx, CALC_COL_BITS
  inc ebx
  invoke udword2dec, xdi, ebx
  .while CHR ptr [xdi] != 0
    add xdi, sizeof(CHR)
  .endw
  mov xax, xdi
  ret
CalcWriteRef endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcIsNameChar
; Purpose:    Check if a character can be part of a name.
; Arguments:  Arg1: -> Character.
; Return:     eax = TRUE for a letter, a digit, "_" and ".".

CalcIsNameChar proc pChar:POINTER
  mov xcx, pChar
  movzx ecx, CHR ptr [xcx]
  xor eax, eax
  .if (ecx >= 'A' && ecx <= 'Z') || (ecx >= 'a' && ecx <= 'z') || (ecx >= '0' && ecx <= '9') || \
      ecx == '_' || ecx == '.' || ecx > 127
    inc eax
  .endif
  ret
CalcIsNameChar endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcFind
; Purpose:    Search a cell.
; Arguments:  Arg1: -> CalcMap.
;             Arg2: Key of the cell.
; Return:     xax -> CALC_CELL or NULL.

CalcFind proc uses xbx xsi, pMap:POINTER, dKey:DWORD
  mov xbx, pMap
  mov eax, dKey
  mov edx, eax
  imul eax, eax, 9E3779B1h                              ;Same as CalcMap.Hash
  mov ecx, eax
  shr ecx, 15
  xor ecx, eax
  mov eax, [xbx].$Obj(CalcMap).dMask
  mov xbx, [xbx].$Obj(CalcMap).pBuckets
  mov esi, eax
  .while TRUE
    and ecx, esi
    mov xax, POINTER ptr [xbx + sizeof(POINTER)*xcx]
    .break .if xax == HMP_BUCKET_EMPTY
    .if xax != HMP_BUCKET_TOMBSTONE
      .break .if [xax].CALC_CELL.dKey == edx
    .endif
    inc ecx
  .endw
  ret
CalcFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcIterInit, CalcIterNext
; Purpose:    Go through the existing cells of a range. Cells must not be added or removed then.
; Arguments:  CalcIterInit: -> CALC_ITER, -> CalcMap, first key, last key.
;             CalcIterNext: -> CALC_ITER.
; Return:     CalcIterNext: xax -> CALC_CELL or NULL.

CalcIterInit proc uses xbx xsi, pIter:POINTER, pMap:POINTER, dKey1:DWORD, dKey2:DWORD
  mov xbx, pIter
  mov xsi, pMap
  mov [xbx].CALC_ITER.pMap, xsi
  mov eax, dKey1
  mov ecx, eax
  shr eax, CALC_COL_BITS
  and ecx, CALC_COLS - 1
  mov [xbx].CALC_ITER.dTop, eax
  mov [xbx].CALC_ITER.dRow, eax
  mov [xbx].CALC_ITER.dLeft, ecx
  mov [xbx].CALC_ITER.dCol, ecx
  mov eax, dKey2
  mov ecx, eax
  shr eax, CALC_COL_BITS
  and ecx, CALC_COLS - 1
  mov [xbx].CALC_ITER.dBottom, eax
  mov [xbx].CALC_ITER.dRight, ecx
  m2z [xbx].CALC_ITER.dIndex
  m2z [xbx].CALC_ITER.dByMap
  sub eax, [xbx].CALC_ITER.dTop
  inc eax
  sub ecx, [xbx].CALC_ITER.dLeft
  inc ecx
  mul ecx
  .if edx != 0 || eax > [xsi].$Obj(CalcMap).dBucketCount
    mov [xbx].CALC_ITER.dByMap, TRUE
  .endif
  ret
CalcIterInit endp

CalcIterNext proc uses xbx xdi xsi, pIter:POINTER
  mov xbx, pIter
  mov xsi, [xbx].CALC_ITER.pMap
  .if [xbx].CALC_ITER.dByMap != FALSE
    mov xdi, [xsi].$Obj(CalcMap).pBuckets
    .while TRUE
      mov ecx, [xbx].CALC_ITER.dIndex
      xor eax, eax
      .break .if ecx >= [xsi].$Obj(CalcMap).dBucketCount
      inc [xbx].CALC_ITER.dIndex
      mov xax, POINTER ptr [xdi + sizeof(POINTER)*xcx]
      .if xax != HMP_BUCKET_EMPTY && xax != HMP_BUCKET_TOMBSTONE
        mov ecx, [xax].CALC_CELL.dKey
        mov edx, ecx
        shr ecx, CALC_COL_BITS
        and edx, CALC_COLS - 1
        .break .if ecx >= [xbx].CALC_ITER.dTop && ecx <= [xbx].CALC_ITER.dBottom && \
                   edx >= [xbx].CALC_ITER.dLeft && edx <= [xbx].CALC_ITER.dRight
      .endif
    .endw
  .else
    .while TRUE
      mov edi, [xbx].CALC_ITER.dRow
      xor eax, eax
      .break .if edi > [xbx].CALC_ITER.dBottom
      shl edi, CALC_COL_BITS
      add edi, [xbx].CALC_ITER.dCol
      inc [xbx].CALC_ITER.dCol
      mov ecx, [xbx].CALC_ITER.dCol
      .if ecx > [xbx].CALC_ITER.dRight
        m2m [xbx].CALC_ITER.dCol, [xbx].CALC_ITER.dLeft, ecx
        inc [xbx].CALC_ITER.dRow
      .endif
      invoke CalcFind, xsi, edi
      .break .if xax != NULL
    .endw
  .endif
  ret
CalcIterNext endp


; ==================================================================================================
;  Compiler
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcFail
; Purpose:    Note the first error of a formula.
; Arguments:  Arg1: -> CALC_PARSER.
;             Arg2: CALC_ERR_xxx.
; Return:     eax = FALSE.

CalcFail proc uses xbx, pParser:POINTER, dCode:DWORD
  mov xbx, pParser
  .if [xbx].CALC_PARSER.dError == CALC_OK
    m2m [xbx].CALC_PARSER.dError, dCode, eax
  .endif
  xor eax, eax
  ret
CalcFail endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcSkip
; Purpose:    Skip spaces.
; Arguments:  Arg1: -> CALC_PARSER.
; Return:     eax = next character, xcx -> next character.

CalcSkip proc pParser:POINTER
  mov xdx, pParser
  mov xcx, [xdx].CALC_PARSER.pPos
  movzx eax, CHR ptr [xcx]
  .while eax == ' ' || eax == 9 || eax == 10 || eax == 13
    add xcx, sizeof(CHR)
    movzx eax, CHR ptr [xcx]
  .endw
  mov [xdx].CALC_PARSER.pPos, xcx
  ret
CalcSkip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcEmit
; Purpose:    Add an operation.
; Arguments:  Arg1: -> CALC_PARSER.
;             Arg2: CTK_xxx.
;             Arg3: dArg.
;             Arg4: -> First character, the last one is before pPos. NULL = not in the text.
; Return:     xax -> CALC_TOKEN or NULL if there are too many values.

CalcEmit proc uses xbx xdi, pParser:POINTER, dOp:DWORD, dArg:DWORD, pFrom:POINTER
  mov xbx, pParser
  mov eax, [xbx].CALC_PARSER.dCount
  .if eax >= [xbx].CALC_PARSER.dLimit
    invoke CalcFail, xbx, CALC_ERR_DEPTH
    ret
  .endif
  inc [xbx].CALC_PARSER.dCount
  imul eax, eax, sizeof(CALC_TOKEN)
  add xax, [xbx].CALC_PARSER.pTokens
  mov xdi, xax
  m2m [xdi].CALC_TOKEN.dOp, dOp, eax
  m2m [xdi].CALC_TOKEN.dArg, dArg, eax
  m2z [xdi].CALC_TOKEN.dPos
  m2z [xdi].CALC_TOKEN.dLen
  m2z [xdi].CALC_TOKEN.dKeys[0]
  m2z [xdi].CALC_TOKEN.dKeys[4]
  mov xcx, pFrom
  .if xcx != NULL
    mov xax, [xbx].CALC_PARSER.pPos
    sub xax, xcx
    shr xax, $Log2(sizeof(CHR))
    mov [xdi].CALC_TOKEN.dLen, eax
    sub xcx, [xbx].CALC_PARSER.pStart
    shr xcx, $Log2(sizeof(CHR))
    mov [xdi].CALC_TOKEN.dPos, ecx
  .endif

  ;Height of the stack after this operation
  mov ecx, dOp
  xor eax, eax
  .if ecx >= CTK_NUMBER && ecx <= CTK_RANGE
    inc eax
  .elseif ecx >= CTK_EQ && ecx <= CTK_JUMP
    dec eax
  .elseif ecx == CTK_FUNC
    inc eax
    sub eax, dArg
  .endif
  add [xbx].CALC_PARSER.sdStack, eax
  .if [xbx].CALC_PARSER.sdStack >= CALC_STACK
    invoke CalcFail, xbx, CALC_ERR_DEPTH
    ret
  .endif
  mov xax, xdi
  ret
CalcEmit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcParseFunc
; Purpose:    Compile a function with its arguments.
; Arguments:  Arg1: -> CALC_PARSER, pPos -> "(".
;             Arg2: -> Name.
; Return:     eax = TRUE if succeeded.

CalcParseFunc proc uses xbx xdi xsi, pParser:POINTER, pName:POINTER
  local dArgs:DWORD, dToken1:DWORD, dToken2:DWORD, dFirst:DWORD, pFrom:POINTER

  mov xbx, pParser
  m2m pFrom, [xbx].CALC_PARSER.pPos, xax
  lea xdi, CalcFunctions
  .while TRUE
    .if [xdi].CALC_FUNC.pName == NULL
      invoke CalcFail, xbx, CALC_ERR_NAME
      ret
    .endif
    invoke StrIComp, [xdi].CALC_FUNC.pName, pName
    .break .if eax == 0
    add xdi, sizeof(CALC_FUNC)
  .endw
  .if [xdi].CALC_FUNC.wFlags & CFF_VOLATILE
    mov [xbx].CALC_PARSER.dVolatile, TRUE
  .endif

  add [xbx].CALC_PARSER.pPos, sizeof(CHR)
  m2z dArgs
  m2z dToken1
  m2z dToken2
  invoke CalcSkip, xbx
  .if eax != ')'
    .while TRUE
      m2m dFirst, [xbx].CALC_PARSER.dCount, eax
      invoke CalcParse, xbx, 0
      .if eax == FALSE
        ret
      .endif
      inc dArgs

      ;A cell is passed as a range, so that the function gets the place
      mov eax, dFirst
      inc eax
      .if eax == [xbx].CALC_PARSER.dCount && ([xdi].CALC_FUNC.wFlags & CFF_RANGE)
        imul eax, dFirst, sizeof(CALC_TOKEN)
        add xax, [xbx].CALC_PARSER.pTokens
        .if [xax].CALC_TOKEN.dOp == CTK_CELL
          mov [xax].CALC_TOKEN.dOp, CTK_RANGE
          or [xax].CALC_TOKEN.dArg, CTR_SINGLE
          m2m [xax].CALC_TOKEN.dKeys[4], [xax].CALC_TOKEN.dKeys[0], ecx
        .endif
      .endif

      ;Jumps of IF(condition, value, other value) and IFERROR(value, other value)
      .if [xdi].CALC_FUNC.wFlags & (CFF_IF or CFF_IFERROR)
        .if dArgs == 1
          m2m dToken1, [xbx].CALC_PARSER.dCount, eax
          mov esi, CTK_IF
          .if [xdi].CALC_FUNC.wFlags & CFF_IFERROR
            mov esi, CTK_IFERROR
          .endif
          invoke CalcEmit, xbx, esi, 0, NULL
          .if xax == NULL
            ret
          .endif
        .elseif dArgs == 2 && ([xdi].CALC_FUNC.wFlags & CFF_IF)
          m2m dToken2, [xbx].CALC_PARSER.dCount, eax
          invoke CalcEmit, xbx, CTK_JUMP, 0, NULL
          .if xax == NULL
            ret
          .endif
        .endif
      .endif

      invoke CalcSkip, xbx
      .break .if eax != ',' && eax != ';'
      add [xbx].CALC_PARSER.pPos, sizeof(CHR)
    .endw
  .endif
  .if eax != ')'
    mov esi, CALC_ERR_SYNTAX
    .if eax == 0
      mov esi, CALC_ERR_PAREN
    .endif
    invoke CalcFail, xbx, esi
    ret
  .endif
  movzx eax, [xdi].CALC_FUNC.bMin
  movzx ecx, [xdi].CALC_FUNC.bMax
  .if dArgs < eax || dArgs > ecx
    m2m [xbx].CALC_PARSER.pPos, pFrom, xax              ;The error is at the name
    invoke CalcFail, xbx, CALC_ERR_ARGS
    ret
  .endif
  add [xbx].CALC_PARSER.pPos, sizeof(CHR)

  .if [xdi].CALC_FUNC.wFlags & CFF_IF
    .if dArgs == 2                                      ;The other value is FALSE
      invoke CalcEmit, xbx, CTK_BOOL, 0, NULL
      .if xax == NULL
        ret
      .endif
    .endif
    mov xdx, [xbx].CALC_PARSER.pTokens
    imul eax, dToken1, sizeof(CALC_TOKEN)
    add xax, xdx
    mov ecx, dToken2
    inc ecx
    mov [xax].CALC_TOKEN.dKeys[0], ecx
    mov ecx, [xbx].CALC_PARSER.dCount
    mov [xax].CALC_TOKEN.dKeys[4], ecx
    imul eax, dToken2, sizeof(CALC_TOKEN)
    add xax, xdx
    mov [xax].CALC_TOKEN.dKeys[0], ecx
  .elseif [xdi].CALC_FUNC.wFlags & CFF_IFERROR
    imul eax, dToken1, sizeof(CALC_TOKEN)
    add xax, [xbx].CALC_PARSER.pTokens
    m2m [xax].CALC_TOKEN.dKeys[0], [xbx].CALC_PARSER.dCount, ecx
  .else
    invoke CalcEmit, xbx, CTK_FUNC, dArgs, NULL
    .if xax == NULL
      ret
    .endif
    mov [xax].CALC_TOKEN.pFunc, xdi
  .endif
  mov eax, TRUE
  ret
CalcParseFunc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcParseValue
; Purpose:    Compile a number, text, cell, range, function or something in parentheses, with the
;             signs before and the % after it.
; Arguments:  Arg1: -> CALC_PARSER.
; Return:     eax = TRUE if succeeded.

CalcParseValue proc uses xbx xdi xsi, pParser:POINTER
  local r8Value:REAL8, dKey1:DWORD, dKey2:DWORD, dFixed1:DWORD, dFixed2:DWORD
  local cName[CALC_NUM_LEN]:CHR, dOp:DWORD

  mov xbx, pParser
  inc [xbx].CALC_PARSER.dDepth
  .if [xbx].CALC_PARSER.dDepth > CALC_DEPTH
    invoke CalcFail, xbx, CALC_ERR_DEPTH
    ret
  .endif
  invoke CalcSkip, xbx
  mov xsi, xcx                                          ;First character

  .if eax == '-' || eax == '+'
    mov dOp, eax
    add [xbx].CALC_PARSER.pPos, sizeof(CHR)
    invoke CalcParseValue, xbx
    .if eax == FALSE
      ret
    .endif
    .if dOp == '-'
      invoke CalcEmit, xbx, CTK_NEG, 0, NULL
      .if xax == NULL
        ret
      .endif
    .endif
    dec [xbx].CALC_PARSER.dDepth
    mov eax, TRUE
    ret                                                 ;% was done with the value

  .elseif (eax >= '0' && eax <= '9') || eax == '.'
    invoke CalcReadNumber, xsi, addr r8Value
    .if xax == NULL
      invoke CalcFail, xbx, CALC_ERR_SYNTAX
      ret
    .endif
    mov [xbx].CALC_PARSER.pPos, xax
    invoke CalcIsNameChar, xax
    .if eax != FALSE                                    ;Like 12ab
      invoke CalcFail, xbx, CALC_ERR_SYNTAX
      ret
    .endif
    invoke CalcEmit, xbx, CTK_NUMBER, 0, xsi
    .if xax == NULL
      ret
    .endif
    fld r8Value
    fstp [xax].CALC_TOKEN.r8Number

  .elseif eax == '"'
    mov xdi, xsi
    .while TRUE
      add xdi, sizeof(CHR)
      .if CHR ptr [xdi] == 0
        invoke CalcFail, xbx, CALC_ERR_QUOTE
        ret
      .endif
      .if CHR ptr [xdi] == '"'
        add xdi, sizeof(CHR)
        .break .if CHR ptr [xdi] != '"'
      .endif
    .endw
    mov [xbx].CALC_PARSER.pPos, xdi
    invoke CalcEmit, xbx, CTK_TEXT, 0, xsi
    .if xax == NULL
      ret
    .endif

  .elseif eax == '('
    add [xbx].CALC_PARSER.pPos, sizeof(CHR)
    invoke CalcParse, xbx, 0
    .if eax == FALSE
      ret
    .endif
    invoke CalcSkip, xbx
    .if eax != ')'
      mov esi, CALC_ERR_SYNTAX
      .if eax == 0
        mov esi, CALC_ERR_PAREN
      .endif
      invoke CalcFail, xbx, esi
      ret
    .endif
    add [xbx].CALC_PARSER.pPos, sizeof(CHR)

  .elseif eax == '#'
    xor edi, edi
    .while TRUE
      .if edi == CVE_COUNT
        invoke CalcFail, xbx, CALC_ERR_NAME
        ret
      .endif
      lea xax, CalcErrors
      mov xax, [xax + sizeof(POINTER)*xdi]
      mov dKey1, $32($invoke(StrLength, xax))
      lea xax, CalcErrors
      mov xax, [xax + sizeof(POINTER)*xdi]
      invoke StrCIComp, xsi, xax, dKey1
      .break .if eax == 0
      inc edi
    .endw
    mov eax, dKey1
    lea xax, [xsi + sizeof(CHR)*xax]
    mov [xbx].CALC_PARSER.pPos, xax
    invoke CalcEmit, xbx, CTK_ERROR, 0, xsi
    .if xax == NULL
      ret
    .endif
    inc edi
    mov [xax].CALC_TOKEN.dCode, edi

  .else
    invoke CalcReadRef, xsi, addr dKey1, addr dFixed1
    .if xax != NULL
      mov [xbx].CALC_PARSER.pPos, xax
      .if CHR ptr [xax] == ':'
        mov xdi, xax
        invoke CalcReadRef, addr [xdi + sizeof(CHR)], addr dKey2, addr dFixed2
        .if xax == NULL
          invoke CalcFail, xbx, CALC_ERR_SYNTAX
          ret
        .endif
        mov [xbx].CALC_PARSER.pPos, xax

        ;dKey1 = upper left cell, dKey2 = lower right cell
        mov edi, dFixed2
        shl edi, 2
        or edi, dFixed1
        mov eax, dKey1
        mov ecx, dKey2
        and eax, not (CALC_COLS - 1)
        and ecx, not (CALC_COLS - 1)
        .if eax > ecx
          xchg eax, ecx
          mov edx, edi                                  ;Exchange the row bits
          and edx, CTR_ROW1 or CTR_ROW2
          .if edx == CTR_ROW1 || edx == CTR_ROW2
            xor edi, CTR_ROW1 or CTR_ROW2
          .endif
        .endif
        mov dFixed1, eax                                ;Rows
        mov dFixed2, ecx
        mov eax, dKey1
        mov ecx, dKey2
        and eax, CALC_COLS - 1
        and ecx, CALC_COLS - 1
        .if eax > ecx
          xchg eax, ecx
          mov edx, edi
          and edx, CTR_COL1 or CTR_COL2
          .if edx == CTR_COL1 || edx == CTR_COL2
            xor edi, CTR_COL1 or CTR_COL2
          .endif
        .endif
        or eax, dFixed1
        or ecx, dFixed2
        mov dKey1, eax
        mov dKey2, ecx
        invoke CalcEmit, xbx, CTK_RANGE, edi, xsi
        .if xax == NULL
          ret
        .endif
        m2m [xax].CALC_TOKEN.dKeys[4], dKey2, ecx
      .else
        invoke CalcEmit, xbx, CTK_CELL, dFixed1, xsi
        .if xax == NULL
          ret
        .endif
      .endif
      m2m [xax].CALC_TOKEN.dKeys[0], dKey1, ecx

    .else
      ;A name
      mov xdi, xsi
      .while TRUE
        invoke CalcIsNameChar, xdi
        .break .if eax == FALSE
        add xdi, sizeof(CHR)
      .endw
      mov xax, xdi
      sub xax, xsi
      shr xax, $Log2(sizeof(CHR))
      .if eax == 0
        invoke CalcFail, xbx, CALC_ERR_SYNTAX
        ret
      .endif
      .if eax >= CALC_NUM_LEN
        mov eax, CALC_NUM_LEN - 1
      .endif
      mov dKey1, eax
      invoke StrCCopy, addr cName, xsi, dKey1
      .if CHR ptr [xdi] == '('
        mov [xbx].CALC_PARSER.pPos, xdi
        invoke CalcParseFunc, xbx, addr cName
        .if eax == FALSE
          ret
        .endif
      .else
        mov dKey2, TRUE
        invoke StrIComp, addr cName, offset szCalcTrue
        .if eax != 0
          m2z dKey2
          invoke StrIComp, addr cName, offset szCalcFalse
          .if eax != 0
            invoke CalcFail, xbx, CALC_ERR_NAME
            ret
          .endif
        .endif
        mov [xbx].CALC_PARSER.pPos, xdi
        invoke CalcEmit, xbx, CTK_BOOL, 0, xsi
        .if xax == NULL
          ret
        .endif
        m2m [xax].CALC_TOKEN.dCode, dKey2, ecx
      .endif
    .endif
  .endif

  .while TRUE
    invoke CalcSkip, xbx
    .break .if eax != '%'
    add [xbx].CALC_PARSER.pPos, sizeof(CHR)
    invoke CalcEmit, xbx, CTK_PERCENT, 0, NULL
    .if xax == NULL
      ret
    .endif
  .endw
  dec [xbx].CALC_PARSER.dDepth
  mov eax, TRUE
  ret
CalcParseValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcParse
; Purpose:    Compile an expression.
; Arguments:  Arg1: -> CALC_PARSER.
;             Arg2: Lowest priority of an operator that belongs to it.
; Return:     eax = TRUE if succeeded.

CalcParse proc uses xbx xdi xsi, pParser:POINTER, dLevel:DWORD
  mov xbx, pParser
  invoke CalcParseValue, xbx
  .if eax == FALSE
    ret
  .endif
  .while TRUE
    invoke CalcSkip, xbx                                ;edi = operation, esi = priority
    mov edx, 1                                          ;edx = characters
    .if eax == '+'
      mov edi, CTK_ADD
      mov esi, 2
    .elseif eax == '-'
      mov edi, CTK_SUB
      mov esi, 2
    .elseif eax == '*'
      mov edi, CTK_MUL
      mov esi, 3
    .elseif eax == '/'
      mov edi, CTK_DIV
      mov esi, 3
    .elseif eax == '^'
      mov edi, CTK_POW
      mov esi, 4
    .elseif eax == '&'
      mov edi, CTK_CONCAT
      mov esi, 1
    .elseif eax == '='
      mov edi, CTK_EQ
      xor esi, esi
    .elseif eax == '<'
      mov edi, CTK_LT
      xor esi, esi
      .if CHR ptr [xcx + sizeof(CHR)] == '='
        mov edi, CTK_LE
        inc edx
      .elseif CHR ptr [xcx + sizeof(CHR)] == '>'
        mov edi, CTK_NE
        inc edx
      .endif
    .elseif eax == '>'
      mov edi, CTK_GT
      xor esi, esi
      .if CHR ptr [xcx + sizeof(CHR)] == '='
        mov edi, CTK_GE
        inc edx
      .endif
    .else
      .break
    .endif
    .break .if esi < dLevel
    lea xcx, [xcx + sizeof(CHR)*xdx]
    mov [xbx].CALC_PARSER.pPos, xcx
    inc esi
    invoke CalcParse, xbx, esi
    .if eax == FALSE
      ret
    .endif
    invoke CalcEmit, xbx, edi, 0, NULL
    .if xax == NULL
      ret
    .endif
  .endw
  mov eax, TRUE
  ret
CalcParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcCompile
; Purpose:    Compile a formula.
; Arguments:  Arg1: -> Text with "=".
;             Arg2: -> CALC_PARSER, gets dError, pPos and dVolatile.
; Return:     xax -> CALC_TOKENs on the heap or NULL if there is an error.

CalcCompile proc uses xbx xdi xsi, pString:POINTER, pParser:POINTER
  mov xbx, pParser
  invoke MemZero, xbx, sizeof(CALC_PARSER)
  mov xax, pString
  mov [xbx].CALC_PARSER.pStart, xax
  add xax, sizeof(CHR)
  mov [xbx].CALC_PARSER.pPos, xax
  invoke StrLength, pString
  lea edi, [2*eax + 16]
  mov [xbx].CALC_PARSER.dLimit, edi
  imul edi, edi, sizeof(CALC_TOKEN)
  MemAlloc edi
  .if xax == NULL
    invoke CalcFail, xbx, CALC_ERR_MEMORY
    ret
  .endif
  mov [xbx].CALC_PARSER.pTokens, xax
  invoke CalcParse, xbx, 0
  .if eax != FALSE
    invoke CalcSkip, xbx
    .if eax != 0
      invoke CalcFail, xbx, CALC_ERR_SYNTAX
    .else
      invoke CalcEmit, xbx, CTK_END, 0, NULL
      .if xax != NULL
        ;Keep only what is needed
        imul edi, [xbx].CALC_PARSER.dCount, sizeof(CALC_TOKEN)
        MemAlloc edi
        .if xax == NULL
          mov xax, [xbx].CALC_PARSER.pTokens
          ret
        .endif
        mov xsi, xax
        invoke MemClone, xsi, [xbx].CALC_PARSER.pTokens, edi
        MemFree [xbx].CALC_PARSER.pTokens
        mov xax, xsi
        ret
      .endif
    .endif
  .endif
  MemFree [xbx].CALC_PARSER.pTokens
  xor eax, eax
  ret
CalcCompile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcMoveAxis
; Purpose:    New row or column of a reference after inserting or deleting.
; Arguments:  Arg1: -> SDWORD first row or column.
;             Arg2: -> SDWORD last one, can be the same variable.
;             Arg3: -> CALC_MOVE.
;             Arg4: Number of rows or columns of the sheet.
; Return:     eax = FALSE if nothing is left.

CalcMoveAxis proc uses xbx xdi xsi, pFirst:POINTER, pLast:POINTER, pMove:POINTER, dLimit:DWORD
  local sdFirst:SDWORD, sdLast:SDWORD, sdEnd:SDWORD

  mov xbx, pMove
  mov xdi, pFirst
  mov xsi, pLast
  m2m sdFirst, SDWORD ptr [xdi], eax
  m2m sdLast, SDWORD ptr [xsi], eax
  mov eax, [xbx].CALC_MOVE.dStart
  mov ecx, [xbx].CALC_MOVE.sdCount
  .if SDWORD ptr ecx > 0
    .if sdFirst >= eax
      add sdFirst, ecx
    .endif
    .if sdLast >= eax
      add sdLast, ecx
    .endif
  .else
    neg ecx
    mov edx, eax
    add edx, ecx
    mov sdEnd, edx                                      ;First one after the deleted ones
    .if sdFirst >= edx
      sub sdFirst, ecx
    .elseif sdFirst >= eax
      mov sdFirst, eax
    .endif
    .if sdLast >= edx
      sub sdLast, ecx
    .elseif sdLast >= eax
      dec eax
      mov sdLast, eax
    .endif
  .endif
  mov ecx, dLimit
  dec ecx
  .if sdLast > ecx
    mov sdLast, ecx
  .endif
  m2m SDWORD ptr [xdi], sdFirst, eax
  m2m SDWORD ptr [xsi], sdLast, eax
  mov ecx, sdFirst
  xor eax, eax
  .if ecx <= sdLast
    inc eax
  .endif
  ret
CalcMoveAxis endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcRewrite
; Purpose:    Change the references in the text of a formula.
; Arguments:  Arg1: -> Text.
;             Arg2: -> CALC_TOKENs.
;             Arg3: -> CALC_MOVE.
; Return:     xax -> New text on the heap or NULL (out of memory).

CalcRewrite proc uses xbx xdi xsi, pString:POINTER, pCode:POINTER, pMove:POINTER
  local pNew:POINTER, dDone:DWORD, sdRow1:SDWORD, sdRow2:SDWORD, sdCol1:SDWORD, sdCol2:SDWORD
  local dValid:DWORD

  mov xsi, pCode
  xor ebx, ebx
  .while [xsi].CALC_TOKEN.dOp != CTK_END
    .if [xsi].CALC_TOKEN.dOp == CTK_CELL || [xsi].CALC_TOKEN.dOp == CTK_RANGE
      add ebx, CALC_NUM_LEN
    .endif
    add xsi, sizeof(CALC_TOKEN)
  .endw
  invoke StrLength, pString
  lea ebx, [ebx + eax + CALC_NUM_LEN]
  if sizeof(CHR) eq 2
    shl ebx, 1
  endif
  MemAlloc ebx
  .if xax == NULL
    ret
  .endif
  mov pNew, xax
  mov xdi, xax
  m2z dDone
  mov xsi, pCode
  .while [xsi].CALC_TOKEN.dOp != CTK_END
    .if [xsi].CALC_TOKEN.dOp == CTK_CELL || [xsi].CALC_TOKEN.dOp == CTK_RANGE
      ;Text before the reference
      mov ecx, dDone
      mov xbx, pString
      lea xbx, [xbx + sizeof(CHR)*xcx]
      mov eax, [xsi].CALC_TOKEN.dPos
      sub eax, ecx
      .while eax != 0
        movzx ecx, CHR ptr [xbx]
        mov CHR ptr [xdi], $SubReg(ecx, sizeof(CHR))
        add xbx, sizeof(CHR)
        add xdi, sizeof(CHR)
        dec eax
      .endw
      mov eax, [xsi].CALC_TOKEN.dPos
      add eax, [xsi].CALC_TOKEN.dLen
      mov dDone, eax

      mov eax, [xsi].CALC_TOKEN.dKeys[0]
      mov ecx, eax
      .if [xsi].CALC_TOKEN.dOp == CTK_RANGE
        mov ecx, [xsi].CALC_TOKEN.dKeys[4]
      .endif
      mov edx, eax
      shr eax, CALC_COL_BITS
      and edx, CALC_COLS - 1
      mov sdRow1, eax
      mov sdCol1, edx
      mov edx, ecx
      shr ecx, CALC_COL_BITS
      and edx, CALC_COLS - 1
      mov sdRow2, ecx
      mov sdCol2, edx

      mov xbx, pMove
      .if [xbx].CALC_MOVE.dMode == CMM_ROWS
        invoke CalcMoveAxis, addr sdRow1, addr sdRow2, xbx, CALC_ROWS
        mov dValid, eax
      .elseif [xbx].CALC_MOVE.dMode == CMM_COLS
        invoke CalcMoveAxis, addr sdCol1, addr sdCol2, xbx, CALC_COLS
        mov dValid, eax
      .elseif [xbx].CALC_MOVE.dMode == CMM_BLOCK
        mov dValid, TRUE
        mov eax, sdRow1
        mov ecx, sdCol1
        .if eax >= [xbx].CALC_MOVE.Block.dTop && eax <= [xbx].CALC_MOVE.Block.dBottom && \
            ecx >= [xbx].CALC_MOVE.Block.dLeft && ecx <= [xbx].CALC_MOVE.Block.dRight
          mov eax, sdRow2
          mov ecx, sdCol2
          .if eax >= [xbx].CALC_MOVE.Block.dTop && eax <= [xbx].CALC_MOVE.Block.dBottom && \
              ecx >= [xbx].CALC_MOVE.Block.dLeft && ecx <= [xbx].CALC_MOVE.Block.dRight
            mov eax, [xbx].CALC_MOVE.sdRows
            add sdRow1, eax
            add sdRow2, eax
            mov ecx, [xbx].CALC_MOVE.sdCols
            add sdCol1, ecx
            add sdCol2, ecx
          .endif
        .endif
      .else
        mov edx, [xsi].CALC_TOKEN.dArg
        .if [xsi].CALC_TOKEN.dOp == CTK_CELL || (edx & CTR_SINGLE)
          mov ecx, edx                                  ;The second cell is the same one
          and ecx, CTR_ROW1 or CTR_COL1
          shl ecx, 2
          or edx, ecx
        .endif
        mov eax, [xbx].CALC_MOVE.sdRows
        mov ecx, [xbx].CALC_MOVE.sdCols
        .if !(edx & CTR_ROW1)
          add sdRow1, eax
        .endif
        .if !(edx & CTR_ROW2)
          add sdRow2, eax
        .endif
        .if !(edx & CTR_COL1)
          add sdCol1, ecx
        .endif
        .if !(edx & CTR_COL2)
          add sdCol2, ecx
        .endif
        m2z dValid
        .if DWORD ptr sdRow1 < CALC_ROWS && DWORD ptr sdRow2 < CALC_ROWS && \
            DWORD ptr sdCol1 < CALC_COLS && DWORD ptr sdCol2 < CALC_COLS
          inc dValid
        .endif
      .endif

      .if dValid == FALSE
        invoke StrCopy, xdi, CalcErrors[sizeof(POINTER)*(CVE_REF - 1)]
        invoke StrLength, xdi
        lea xdi, [xdi + sizeof(CHR)*xax]
      .else
        mov ebx, sdRow1
        shl ebx, CALC_COL_BITS
        add ebx, sdCol1
        invoke CalcWriteRef, xdi, ebx, [xsi].CALC_TOKEN.dArg
        mov xdi, xax
        .if [xsi].CALC_TOKEN.dOp == CTK_RANGE && !([xsi].CALC_TOKEN.dArg & CTR_SINGLE)
          mov CHR ptr [xdi], ':'
          add xdi, sizeof(CHR)
          mov ebx, sdRow2
          shl ebx, CALC_COL_BITS
          add ebx, sdCol2
          mov eax, [xsi].CALC_TOKEN.dArg
          shr eax, 2
          mov dValid, eax
          invoke CalcWriteRef, xdi, ebx, dValid
          mov xdi, xax
        .endif
      .endif
    .endif
    add xsi, sizeof(CALC_TOKEN)
  .endw
  mov ecx, dDone
  mov xbx, pString
  lea xbx, [xbx + sizeof(CHR)*xcx]
  invoke StrCopy, xdi, xbx
  mov xax, pNew
  ret
CalcRewrite endp

; ==================================================================================================
;  Functions of formulas
;  Arguments: -> CalcSheet, -> CALC_VALUEs, number of arguments, dID. The result replaces the first
;  value, the caller releases the others. Without CFF_ERRORS there is no error in the arguments.
; ==================================================================================================

;Number functions: st(0) -> st(0), eax = FALSE: #NUM!
CalcMathAbs proc
  fabs
  mov eax, TRUE
  ret
CalcMathAbs endp

CalcMathAcos proc
  fArcCos
  mov eax, TRUE
  ret
CalcMathAcos endp

CalcMathAsin proc
  fArcSin
  mov eax, TRUE
  ret
CalcMathAsin endp

CalcMathAtan proc
  fArcTan
  mov eax, TRUE
  ret
CalcMathAtan endp

CalcMathCos proc
  fcos
  mov eax, TRUE
  ret
CalcMathCos endp

CalcMathDegrees proc
  fmul r8Calc180
  fldpi
  fdivp st(1), st(0)
  mov eax, TRUE
  ret
CalcMathDegrees endp

CalcMathExp proc
  local dLimit:DWORD

  mov dLimit, 710
  fild dLimit
  fcomip st(0), st(1)
  .if CARRY?
    xor eax, eax
    ret
  .endif
  mov dLimit, -745
  fild dLimit
  fcomip st(0), st(1)
  .if !CARRY? && !ZERO?
    fstp st(0)
    fldz
  .else
    fExpN
  .endif
  mov eax, TRUE
  ret
CalcMathExp endp

CalcMathInt proc
  fRndDn
  mov eax, TRUE
  ret
CalcMathInt endp

CalcMathLn proc
  ftst
  fnstsw ax
  sahf
  mov eax, FALSE
  .if !CARRY? && !ZERO?
    fLogN
    mov eax, TRUE
  .endif
  ret
CalcMathLn endp

CalcMathLog10 proc
  ftst
  fnstsw ax
  sahf
  mov eax, FALSE
  .if !CARRY? && !ZERO?
    fLogT
    mov eax, TRUE
  .endif
  ret
CalcMathLog10 endp

CalcMathRadians proc
  fldpi
  fmulp st(1), st(0)
  fdiv r8Calc180
  mov eax, TRUE
  ret
CalcMathRadians endp

CalcMathSign proc
  ftst
  fnstsw ax
  sahf
  .if !ZERO?
    fstp st(0)
    .if CARRY?
      fld1
      fchs
    .else
      fld1
    .endif
  .endif
  mov eax, TRUE
  ret
CalcMathSign endp

CalcMathSin proc
  fsin
  mov eax, TRUE
  ret
CalcMathSin endp

CalcMathSqrt proc
  ftst
  fnstsw ax
  sahf
  mov eax, FALSE
  .if !CARRY?
    fsqrt
    mov eax, TRUE
  .endif
  ret
CalcMathSqrt endp

CalcMathTan proc
  fTan
  mov eax, TRUE
  ret
CalcMathTan endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcOutDigits
; Purpose:    Write a number without exponent. From 1E+17 on it gets 15 digits and zeros, because
;             St0ToStr can't write larger numbers this way.
; Arguments:  Arg1: -> REAL8.
;             Arg2: Digits after the point, up to 15.
;             Arg3: -> Buffer, 400 characters.
; Return:     Nothing.

CalcOutDigits proc uses xbx xdi, pNumber:POINTER, dPlaces:DWORD, pBuffer:POINTER
  local dZeros:DWORD

  mov xbx, pNumber
  mov xdi, pBuffer
  fld REAL8 ptr [xbx]
  xor ecx, ecx
  fld r8CalcLarge
  fld st(1)
  fabs
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    invoke St0ToStr, xdi, 0, dPlaces, f_NOR
    fstp st(0)
  .else
    .while TRUE
      fdiv r8CalcTen
      inc ecx
      fld r8CalcDigits15
      fld st(1)
      fabs
      fcomip st(0), st(1)
      fstp st(0)
      .break .if CARRY?
    .endw
    mov dZeros, ecx
    invoke St0ToStr, xdi, 0, 0, f_NOR
    fstp st(0)
    invoke StrLength, xdi
    lea xdi, [xdi + sizeof(CHR)*xax]
    .if CHR ptr [xdi - sizeof(CHR)] == '.'
      sub xdi, sizeof(CHR)
    .endif
    mov ecx, dZeros
    add ecx, dPlaces
    .while TRUE
      .if ecx == dPlaces && ecx != 0
        mov CHR ptr [xdi], '.'
        add xdi, sizeof(CHR)
      .endif
      .break .if ecx == 0
      mov CHR ptr [xdi], '0'
      add xdi, sizeof(CHR)
      dec ecx
    .endw
    mov CHR ptr [xdi], 0
  .endif
  fnclex
  ret
CalcOutDigits endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcPower
; Purpose:    Compute x^y. Integer exponents are computed by multiplication, so 10^2 is exactly 100.
; Arguments:  Arg1: -> CALC_VALUE x, number. It gets the result.
;             Arg2: -> CALC_VALUE y, number.
; Return:     Nothing.

CalcPower proc uses xbx xdi xsi, pBase:POINTER, pExponent:POINTER
  local sdExp:SDWORD, r8Exp:REAL8, dLimit:DWORD

  mov xbx, pBase
  mov xdi, pExponent
  fld [xdi].CALC_VALUE.r8Number
  fstp r8Exp
  mov dLimit, 1024
  fild dLimit
  fld r8Exp
  fabs
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY? || ZERO?                                   ;|y| <= 1024
    fld r8Exp
    fist sdExp
    fild sdExp
    fcomip st(0), st(1)
    fstp st(0)
    .if ZERO?
      fld [xbx].CALC_VALUE.r8Number
      ftst
      fnstsw ax
      sahf
      .if ZERO? && sdExp <= 0
        fstp st(0)
        mov ecx, CVE_NUM                                ;0^0
        .if sdExp < 0
          mov ecx, CVE_DIV0
        .endif
        mov esi, ecx
        invoke CalcPutError, xbx, esi
        ret
      .endif
      fld1                                              ;st(0) = result, st(1) = x^(2^n)
      mov eax, sdExp
      .if SDWORD ptr eax < 0
        neg eax
      .endif
      .while eax != 0
        .if eax & 1
          fmul st(0), st(1)
        .endif
        shr eax, 1
        .if eax != 0
          fxch
          fmul st(0), st(0)
          fxch
        .endif
      .endw
      fstp st(1)
      .if sdExp < 0
        fld1
        fdivrp st(1), st(0)
      .endif
      invoke CalcPutSt0, xbx
      ret
    .endif
  .endif

  fld [xbx].CALC_VALUE.r8Number
  ftst
  fnstsw ax
  sahf
  .if ZERO?
    fstp st(0)
    fld r8Exp
    ftst
    fnstsw ax
    fstp st(0)
    sahf
    .if CARRY?
      invoke CalcPutError, xbx, CVE_DIV0
    .else
      invoke CalcPutInt, xbx, 0
    .endif
    ret
  .elseif CARRY?
    fstp st(0)
    invoke CalcPutError, xbx, CVE_NUM
    ret
  .endif
  ;st(0) = x. Check y*log2(x) first
  fld1
  fxch
  fyl2x
  fmul r8Exp
  mov dLimit, 1025
  fild dLimit
  fcomip st(0), st(1)
  .if CARRY?
    fstp st(0)
    invoke CalcPutError, xbx, CVE_NUM
    ret
  .endif
  mov dLimit, -1080
  fild dLimit
  fcomip st(0), st(1)
  .if !CARRY?
    fstp st(0)
    fldz
  .else
    fExp2
  .endif
  invoke CalcPutSt0, xbx
  ret
CalcPower endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcModulo
; Purpose:    Compute st(1) - st(0)*Floor(st(1)/st(0)). The sign is the one of the divisor.
; Arguments:  st(0) = divisor, not 0, st(1) = number.
; Return:     st(0).

CalcModulo proc
  fld st(1)
  fdiv st(0), st(1)
  fRndDn
  fmulp st(1), st(0)
  fsubp st(1), st(0)
  ret
CalcModulo endp

CALC_AGG struct
  dCount      DWORD     ?                               ;Numbers
  dCountA     DWORD     ?                               ;Values that are not empty
  dError      DWORD     ?                               ;First error
  dID         DWORD     ?                               ;CFA_xxx
  r8Sum       REAL8     ?
  r8Min       REAL8     ?
  r8Max       REAL8     ?
  r8Product   REAL8     ?
  r8Mean      REAL8     ?                               ;Variance: average and sum of the squares
  r8Squares   REAL8     ?
CALC_AGG ends

CFA_SUM               equ   0
CFA_COUNT             equ   1
CFA_COUNTA            equ   2
CFA_AVERAGE           equ   3
CFA_MIN               equ   4
CFA_MAX               equ   5
CFA_PRODUCT           equ   6
CFA_VAR               equ   7
CFA_STDEV             equ   8
CFA_COUNTBLANK        equ   9

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcAggAdd
; Purpose:    Add a value to a statistic.
; Arguments:  Arg1: -> CALC_AGG.
;             Arg2: -> CALC_VALUE. It isn't changed.
; Return:     Nothing. Texts and logical values are only counted in dCountA.

CalcAggAdd proc uses xbx xdi, pAgg:POINTER, pValue:POINTER
  mov xbx, pAgg
  mov xdi, pValue
  mov eax, [xdi].CALC_VALUE.dType
  .if eax != CVT_EMPTY
    inc [xbx].CALC_AGG.dCountA
    .if eax == CVT_ERROR
      .if [xbx].CALC_AGG.dError == 0
        m2m [xbx].CALC_AGG.dError, [xdi].CALC_VALUE.dCode, eax
      .endif
    .elseif eax == CVT_NUMBER
      inc [xbx].CALC_AGG.dCount
      mov ecx, [xbx].CALC_AGG.dID
      fld [xdi].CALC_VALUE.r8Number
      .if ecx <= CFA_AVERAGE
        fadd [xbx].CALC_AGG.r8Sum
        fstp [xbx].CALC_AGG.r8Sum
      .elseif ecx == CFA_MIN
        .if [xbx].CALC_AGG.dCount == 1
          fst [xbx].CALC_AGG.r8Min
        .else
          fld [xbx].CALC_AGG.r8Min
          fcomip st(0), st(1)
          .if !CARRY?
            fst [xbx].CALC_AGG.r8Min
          .endif
        .endif
        fstp st(0)
      .elseif ecx == CFA_MAX
        .if [xbx].CALC_AGG.dCount == 1
          fst [xbx].CALC_AGG.r8Max
        .else
          fld [xbx].CALC_AGG.r8Max
          fcomip st(0), st(1)
          .if CARRY?
            fst [xbx].CALC_AGG.r8Max
          .endif
        .endif
        fstp st(0)
      .elseif ecx == CFA_PRODUCT
        fmul [xbx].CALC_AGG.r8Product
        fstp [xbx].CALC_AGG.r8Product
      .else
        fld st(0)
        fsub [xbx].CALC_AGG.r8Mean                      ;Distance to the old average
        fld st(0)
        fidiv [xbx].CALC_AGG.dCount
        fadd [xbx].CALC_AGG.r8Mean
        fst [xbx].CALC_AGG.r8Mean
        fsubp st(2), st(0)                              ;st(1) = distance to the new average
        fmulp st(1), st(0)
        fadd [xbx].CALC_AGG.r8Squares
        fstp [xbx].CALC_AGG.r8Squares
      .endif
    .endif
  .endif
  ret
CalcAggAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcAggResult
; Purpose:    Put the result of a statistic into a value.
; Arguments:  Arg1: -> CALC_AGG.
;             Arg2: -> CALC_VALUE.
; Return:     Nothing.

CalcAggResult proc uses xbx xdi, pAgg:POINTER, pValue:POINTER
  local dCount:DWORD

  mov xbx, pAgg
  mov xdi, pValue
  mov eax, [xbx].CALC_AGG.dID
  m2m dCount, [xbx].CALC_AGG.dCount, ecx
  .if eax == CFA_COUNT
    invoke CalcPutInt, xdi, dCount
    ret
  .elseif eax == CFA_COUNTA
    invoke CalcPutInt, xdi, [xbx].CALC_AGG.dCountA
    ret
  .elseif [xbx].CALC_AGG.dError != 0
    invoke CalcPutError, xdi, [xbx].CALC_AGG.dError
    ret
  .endif
  .if eax == CFA_SUM
    fld [xbx].CALC_AGG.r8Sum
  .elseif eax == CFA_AVERAGE
    .if dCount == 0
      invoke CalcPutError, xdi, CVE_DIV0
      ret
    .endif
    fld [xbx].CALC_AGG.r8Sum
    fidiv dCount
  .elseif eax == CFA_MIN
    fld [xbx].CALC_AGG.r8Min
  .elseif eax == CFA_MAX
    fld [xbx].CALC_AGG.r8Max
  .elseif eax == CFA_PRODUCT
    .if dCount == 0
      fldz
    .else
      fld [xbx].CALC_AGG.r8Product
    .endif
  .else
    .if dCount < 2
      invoke CalcPutError, xdi, CVE_DIV0
      ret
    .endif
    dec dCount
    fld [xbx].CALC_AGG.r8Squares
    fidiv dCount
    .if eax == CFA_STDEV
      fsqrt
    .endif
  .endif
  invoke CalcPutSt0, xdi
  ret
CalcAggResult endp

CalcAggInit proc uses xbx, pAgg:POINTER, dID:DWORD
  mov xbx, pAgg
  invoke MemZero, xbx, sizeof(CALC_AGG)
  m2m [xbx].CALC_AGG.dID, dID, eax
  fld1
  fstp [xbx].CALC_AGG.r8Product
  ret
CalcAggInit endp

;SUM, COUNT, COUNTA, AVERAGE, MIN, MAX, PRODUCT, VAR, STDEV, COUNTBLANK
CalcFuncAgg proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local Agg:CALC_AGG, Iter:CALC_ITER, r8Cells:REAL8, dSize:DWORD

  invoke CalcAggInit, addr Agg, dID
  mov xbx, pArgs
  mov xsi, pSheet
  lea xsi, [xsi].$Obj(CalcSheet).Map
  fldz
  fstp r8Cells
  mov edi, dArgs
  .while edi != 0
    .if [xbx].CALC_VALUE.dType == CVT_RANGE
      invoke CalcIterInit, addr Iter, xsi, [xbx].CALC_VALUE.dKeys[0], [xbx].CALC_VALUE.dKeys[4]
      mov eax, Iter.dBottom
      sub eax, Iter.dTop
      inc eax
      mov dSize, eax
      fild dSize
      mov eax, Iter.dRight
      sub eax, Iter.dLeft
      inc eax
      mov dSize, eax
      fimul dSize
      fadd r8Cells
      fstp r8Cells
      .while TRUE
        invoke CalcIterNext, addr Iter
        .break .if xax == NULL
        mov pSheet, xax
        invoke CalcAggAdd, addr Agg, pSheet             ;Value is the first member of CALC_CELL
      .endw
    .else
      .if [xbx].CALC_VALUE.dType != CVT_ERROR && dID != CFA_COUNTA
        .if dID == CFA_COUNT                            ;A text that is no number isn't an error
          invoke CalcToNumber, xbx
          .if eax == FALSE
            invoke CalcFree, xbx
          .endif
        .else
          invoke CalcToNumber, xbx
        .endif
      .endif
      invoke CalcAggAdd, addr Agg, xbx
    .endif
    add xbx, sizeof(CALC_VALUE)
    dec edi
  .endw
  mov xbx, pArgs
  .if dID == CFA_COUNTBLANK
    fld r8Cells
    fisub Agg.dCountA
    invoke CalcPutSt0, xbx
  .else
    invoke CalcAggResult, addr Agg, xbx
  .endif
  ret
CalcFuncAgg endp

CALC_CRITERION struct
  dOp         DWORD     ?                               ;CTK_EQ to CTK_GE
  dReserved   DWORD     ?
  Value       CALC_VALUE {}
CALC_CRITERION ends

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcReadCriterion
; Purpose:    Read a criterion like 5, "abc", ">=10" or "<>x".
; Arguments:  Arg1: -> CALC_VALUE. Texts of it must stay as long as the criterion is used.
;             Arg2: -> CALC_CRITERION.
; Return:     Nothing.

CalcReadCriterion proc uses xbx xdi xsi, pValue:POINTER, pCriterion:POINTER
  local r8Value:REAL8

  mov xbx, pValue
  mov xdi, pCriterion
  invoke MemClone, addr [xdi].CALC_CRITERION.Value, xbx, sizeof(CALC_VALUE)
  m2z [xdi].CALC_CRITERION.Value.dFlags
  mov [xdi].CALC_CRITERION.dOp, CTK_EQ
  .if [xbx].CALC_VALUE.dType == CVT_TEXT
    mov xsi, [xbx].CALC_VALUE.pText
    movzx eax, CHR ptr [xsi]
    .if eax == '='
      add xsi, sizeof(CHR)
    .elseif eax == '<'
      mov [xdi].CALC_CRITERION.dOp, CTK_LT
      add xsi, sizeof(CHR)
      .if CHR ptr [xsi] == '='
        mov [xdi].CALC_CRITERION.dOp, CTK_LE
        add xsi, sizeof(CHR)
      .elseif CHR ptr [xsi] == '>'
        mov [xdi].CALC_CRITERION.dOp, CTK_NE
        add xsi, sizeof(CHR)
      .endif
    .elseif eax == '>'
      mov [xdi].CALC_CRITERION.dOp, CTK_GT
      add xsi, sizeof(CHR)
      .if CHR ptr [xsi] == '='
        mov [xdi].CALC_CRITERION.dOp, CTK_GE
        add xsi, sizeof(CHR)
      .endif
    .endif
    mov [xdi].CALC_CRITERION.Value.pText, xsi
    invoke CalcTextToNumber, xsi, addr r8Value
    .if eax != FALSE
      mov [xdi].CALC_CRITERION.Value.dType, CVT_NUMBER
      fld r8Value
      fstp [xdi].CALC_CRITERION.Value.r8Number
    .endif
  .elseif [xbx].CALC_VALUE.dType == CVT_EMPTY           ;An empty cell as criterion is 0
    mov [xdi].CALC_CRITERION.Value.dType, CVT_NUMBER
    fldz
    fstp [xdi].CALC_CRITERION.Value.r8Number
  .endif
  ret
CalcReadCriterion endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcTest
; Purpose:    Evaluate the result of a comparison.
; Arguments:  Arg1: CTK_EQ to CTK_GE.
;             Arg2: Result of CalcCompare.
; Return:     eax = TRUE or FALSE.

CalcTest proc dOp:DWORD, sdResult:SDWORD
  mov ecx, dOp
  mov edx, sdResult
  xor eax, eax
  .if ecx == CTK_EQ
    .if edx == 0
      inc eax
    .endif
  .elseif ecx == CTK_NE
    .if edx != 0
      inc eax
    .endif
  .elseif ecx == CTK_LT
    .if SDWORD ptr edx < 0
      inc eax
    .endif
  .elseif ecx == CTK_GT
    .if SDWORD ptr edx > 0
      inc eax
    .endif
  .elseif ecx == CTK_LE
    .if SDWORD ptr edx <= 0
      inc eax
    .endif
  .else
    .if SDWORD ptr edx >= 0
      inc eax
    .endif
  .endif
  ret
CalcTest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcMatch
; Purpose:    Check if a cell meets a criterion.
; Arguments:  Arg1: -> CALC_VALUE.
;             Arg2: -> CALC_CRITERION.
; Return:     eax = TRUE or FALSE.

CalcMatch proc uses xbx xdi, pValue:POINTER, pCriterion:POINTER
  mov xbx, pValue
  mov xdi, pCriterion
  mov eax, [xbx].CALC_VALUE.dType
  .if eax == CVT_EMPTY && [xdi].CALC_CRITERION.Value.dType == CVT_TEXT
    mov xcx, [xdi].CALC_CRITERION.Value.pText
    .if CHR ptr [xcx] == 0                              ;"" and "=" find empty cells, "<>" the others
      mov eax, CVT_TEXT
    .endif
  .endif
  .if eax != [xdi].CALC_CRITERION.Value.dType           ;Other types only differ
    xor eax, eax
    .if [xdi].CALC_CRITERION.dOp == CTK_NE
      inc eax
    .endif
    ret
  .endif
  .if eax == CVT_ERROR
    mov eax, [xbx].CALC_VALUE.dCode
    sub eax, [xdi].CALC_CRITERION.Value.dCode
  .else
    invoke CalcCompare, xbx, addr [xdi].CALC_CRITERION.Value
  .endif
  mov ebx, eax
  invoke CalcTest, [xdi].CALC_CRITERION.dOp, ebx
  ret
CalcMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcMatchAll
; Purpose:    Check if the cells at one place of several ranges meet the criteria of these ranges.
; Arguments:  Arg1: -> CalcMap.
;             Arg2: Place: key of the cell minus key of the first cell of its range.
;             Arg3: -> Pairs of CALC_VALUEs: range, criterion.
;             Arg4: -> CALC_CRITERIONs.
;             Arg5: Number of pairs.
; Return:     eax = TRUE if all criteria are met.

CalcMatchAll proc uses xbx xdi xsi, pMap:POINTER, dPlace:DWORD, pPairs:POINTER, pCrits:POINTER, dPairs:DWORD
  mov xbx, pPairs
  mov xdi, pCrits
  .while dPairs != 0
    mov esi, [xbx].CALC_VALUE.dKeys[0]
    add esi, dPlace
    invoke CalcFind, pMap, esi
    .if xax == NULL
      lea xax, CalcNoValue
    .endif
    mov xsi, xax
    invoke CalcMatch, xsi, xdi
    .if eax == FALSE
      ret
    .endif
    add xbx, 2*sizeof(CALC_VALUE)
    add xdi, sizeof(CALC_CRITERION)
    dec dPairs
  .endw
  mov eax, TRUE
  ret
CalcMatchAll endp

CALC_IFS              equ   31                          ;Largest number of pairs
CFA_IFS               equ   BIT08                       ;The range to add is the first argument

;COUNTIF(range, criterion), SUMIF and AVERAGEIF(range, criterion, [range to add])
;COUNTIFS(range, criterion, ...), SUMIFS and AVERAGEIFS(range to add, range, criterion, ...)
CalcFuncAggIf proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local Agg:CALC_AGG, Iter:CALC_ITER, Crits[CALC_IFS]:CALC_CRITERION, dPairs:DWORD, dPair:DWORD
  local pSum:POINTER, pPairs:POINTER, pMap:POINTER, r8Cells:REAL8, dSize:DWORD, dPlace:DWORD

  mov xbx, pArgs
  mov xsi, pSheet
  lea xax, [xsi].$Obj(CalcSheet).Map
  mov pMap, xax
  mov pSum, xbx
  mov pPairs, xbx
  mov eax, dArgs
  .if dID & CFA_IFS
    .if dID != CFA_COUNT or CFA_IFS
      lea xcx, [xbx + sizeof(CALC_VALUE)]
      mov pPairs, xcx
      dec eax
    .endif
    shr eax, 1
    .if CARRY?                                          ;A range without criterion
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    mov dPairs, eax
    and dID, not CFA_IFS
  .else
    mov dPairs, 1
    .if eax > 2
      lea xcx, [xbx + 2*sizeof(CALC_VALUE)]
      mov pSum, xcx
    .endif
  .endif

  ;All ranges must have the same size
  mov xcx, pSum
  .if [xcx].CALC_VALUE.dType != CVT_RANGE
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif
  mov eax, [xcx].CALC_VALUE.dKeys[4]
  sub eax, [xcx].CALC_VALUE.dKeys[0]
  mov dSize, eax
  mov xsi, pPairs
  lea xdi, Crits
  m2z dPair
  .while TRUE
    mov eax, dPair
    .break .if eax >= dPairs
    mov eax, [xsi].CALC_VALUE.dKeys[4]
    sub eax, [xsi].CALC_VALUE.dKeys[0]
    .if [xsi].CALC_VALUE.dType != CVT_RANGE || eax != dSize
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    add xsi, sizeof(CALC_VALUE)
    .if [xsi].CALC_VALUE.dType == CVT_RANGE             ;The criterion is in a cell
      m2m dPlace, [xsi].CALC_VALUE.dKeys[0], eax
      invoke CalcGetCellValue, pSheet, dPlace, xsi
    .endif
    invoke CalcReadCriterion, xsi, xdi
    add xsi, sizeof(CALC_VALUE)
    add xdi, sizeof(CALC_CRITERION)
    inc dPair
  .endw

  invoke CalcAggInit, addr Agg, dID
  .if dID != CFA_COUNT
    ;Empty cells change neither the sum nor the average
    mov xbx, pSum
    invoke CalcIterInit, addr Iter, pMap, [xbx].CALC_VALUE.dKeys[0], [xbx].CALC_VALUE.dKeys[4]
    .while TRUE
      invoke CalcIterNext, addr Iter
      .break .if xax == NULL
      mov xdi, xax
      mov eax, [xdi].CALC_CELL.dKey
      sub eax, [xbx].CALC_VALUE.dKeys[0]
      mov dPlace, eax
      invoke CalcMatchAll, pMap, dPlace, pPairs, addr Crits, dPairs
      .if eax != FALSE
        invoke CalcAggAdd, addr Agg, xdi
      .endif
    .endw
    invoke CalcAggResult, addr Agg, pArgs
    ret
  .endif

  ;If a criterion isn't met by empty cells, only the existing cells of its range can count
  mov xbx, pPairs
  lea xsi, Crits
  m2z dPair
  .while TRUE
    mov eax, dPair
    .break .if eax >= dPairs
    invoke CalcMatch, addr CalcNoValue, xsi
    .if eax == FALSE
      invoke CalcIterInit, addr Iter, pMap, [xbx].CALC_VALUE.dKeys[0], [xbx].CALC_VALUE.dKeys[4]
      .while TRUE
        invoke CalcIterNext, addr Iter
        .break .if xax == NULL
        mov eax, [xax].CALC_CELL.dKey
        sub eax, [xbx].CALC_VALUE.dKeys[0]
        mov dPlace, eax
        invoke CalcMatchAll, pMap, dPlace, pPairs, addr Crits, dPairs
        add Agg.dCount, eax
      .endw
      invoke CalcAggResult, addr Agg, pArgs
      ret
    .endif
    add xbx, 2*sizeof(CALC_VALUE)
    add xsi, sizeof(CALC_CRITERION)
    inc dPair
  .endw

  ;Otherwise all places count, except those with a cell that doesn't meet its criterion. Such a place
  ;is taken away by the first of these cells
  mov eax, dSize
  shr eax, CALC_COL_BITS
  inc eax
  mov dPlace, eax
  fild dPlace
  and dSize, CALC_COLS - 1
  inc dSize
  fimul dSize
  fstp r8Cells
  mov xbx, pPairs
  lea xsi, Crits
  m2z dPair
  .while TRUE
    mov eax, dPair
    .break .if eax >= dPairs
    invoke CalcIterInit, addr Iter, pMap, [xbx].CALC_VALUE.dKeys[0], [xbx].CALC_VALUE.dKeys[4]
    .while TRUE
      invoke CalcIterNext, addr Iter
      .break .if xax == NULL
      mov xdi, xax
      invoke CalcMatch, xdi, xsi
      .if eax == FALSE
        mov eax, [xdi].CALC_CELL.dKey
        sub eax, [xbx].CALC_VALUE.dKeys[0]
        mov dPlace, eax
        invoke CalcMatchAll, pMap, dPlace, pPairs, addr Crits, dPair
        add Agg.dCount, eax
      .endif
    .endw
    add xbx, 2*sizeof(CALC_VALUE)
    add xsi, sizeof(CALC_CRITERION)
    inc dPair
  .endw
  fld r8Cells
  fisub Agg.dCount
  invoke CalcPutSt0, pArgs
  ret
CalcFuncAggIf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcSort
; Purpose:    Sort numbers, the smallest one becomes the first one.
; Arguments:  Arg1: -> REAL8s.
;             Arg2: Number of them.
; Return:     Nothing.

CalcSort proc uses xbx xdi xsi, pNumbers:POINTER, dCount:DWORD
  local dGap:DWORD

  mov xbx, pNumbers
  m2m dGap, dCount, eax
  .while dGap > 1                                       ;Shell sort, distance * 5/11
    mov eax, dGap
    .if eax < 5
      mov eax, 1
    .else
      lea xax, [xax + 4*xax]
      xor edx, edx
      mov ecx, 11
      div ecx
    .endif
    mov dGap, eax
    mov esi, eax
    .while esi < dCount
      fld REAL8 ptr [xbx + sizeof(REAL8)*xsi]
      mov edi, esi
      .while edi >= dGap
        mov eax, edi
        sub eax, dGap
        fld REAL8 ptr [xbx + sizeof(REAL8)*xax]
        fcomi st(0), st(1)
        .if CARRY? || ZERO?
          fstp st(0)
          .break
        .endif
        fstp REAL8 ptr [xbx + sizeof(REAL8)*xdi]
        mov edi, eax
      .endw
      fstp REAL8 ptr [xbx + sizeof(REAL8)*xdi]
      inc esi
    .endw
  .endw
  ret
CalcSort endp

;MEDIAN(number or range, ...)
CalcFuncMedian proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local Iter:CALC_ITER, pNumbers:POINTER, dCount:DWORD, dArg:DWORD, dError:DWORD, pMap:POINTER

  mov xsi, pSheet
  lea xax, [xsi].$Obj(CalcSheet).Map
  mov pMap, xax
  m2z pNumbers
  m2z dError
  .while TRUE                                           ;First count them, then take them
    m2z dCount
    mov xbx, pArgs
    mov xdi, pNumbers
    m2m dArg, dArgs, eax
    .while dArg != 0
      .if [xbx].CALC_VALUE.dType == CVT_RANGE
        invoke CalcIterInit, addr Iter, pMap, [xbx].CALC_VALUE.dKeys[0], [xbx].CALC_VALUE.dKeys[4]
      .elseif [xbx].CALC_VALUE.dType != CVT_ERROR
        invoke CalcToNumber, xbx
      .endif
      mov xsi, xbx
      .while TRUE
        .if [xbx].CALC_VALUE.dType == CVT_RANGE
          invoke CalcIterNext, addr Iter
          .break .if xax == NULL
          mov xsi, xax
        .endif
        .if [xsi].CALC_VALUE.dType == CVT_NUMBER
          inc dCount
          .if xdi != NULL
            fld [xsi].CALC_VALUE.r8Number
            fstp REAL8 ptr [xdi]
            add xdi, sizeof(REAL8)
          .endif
        .elseif [xsi].CALC_VALUE.dType == CVT_ERROR && dError == 0
          m2m dError, [xsi].CALC_VALUE.dCode, eax
        .endif
        .break .if [xbx].CALC_VALUE.dType != CVT_RANGE
      .endw
      add xbx, sizeof(CALC_VALUE)
      dec dArg
    .endw
    .break .if pNumbers != NULL
    .if dError == 0 && dCount == 0
      mov dError, CVE_NUM
    .endif
    .if dError != 0
      invoke CalcPutError, pArgs, dError
      ret
    .endif
    mov ebx, dCount
    shl ebx, $Log2(sizeof(REAL8))
    MemAlloc ebx
    .if xax == NULL
      invoke CalcPutError, pArgs, CVE_VALUE
      ret
    .endif
    mov pNumbers, xax
  .endw

  invoke CalcSort, pNumbers, dCount
  mov xbx, pNumbers
  mov eax, dCount
  shr eax, 1
  fld REAL8 ptr [xbx + sizeof(REAL8)*xax]
  .if !(dCount & 1)
    fadd REAL8 ptr [xbx + sizeof(REAL8)*xax - sizeof(REAL8)]
    fmul r8CalcHalf
  .endif
  invoke CalcPutSt0, pArgs
  MemFree pNumbers
  ret
CalcFuncMedian endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcGetCellValue
; Purpose:    Get the value of a cell. A text still belongs to the cell.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: Key of the cell.
;             Arg3: -> CALC_VALUE, it is overwritten.
; Return:     Nothing.

CalcGetCellValue proc uses xbx xsi, pSheet:POINTER, dKey:DWORD, pValue:POINTER
  mov xsi, pSheet
  mov xbx, pValue
  invoke CalcFind, addr [xsi].$Obj(CalcSheet).Map, dKey
  .if xax == NULL
    m2z [xbx].CALC_VALUE.dType
  .else
    m2m [xbx].CALC_VALUE.dType, [xax].CALC_VALUE.dType, ecx
    m2m [xbx].CALC_VALUE.dKeys[0], [xax].CALC_VALUE.dKeys[0], ecx
    m2m [xbx].CALC_VALUE.dKeys[4], [xax].CALC_VALUE.dKeys[4], ecx
  .endif
  m2z [xbx].CALC_VALUE.dFlags
  ret
CalcGetCellValue endp

;AND, OR (dID = TRUE)
CalcFuncLogic proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local Iter:CALC_ITER, dResult:DWORD, dAny:DWORD, dValue:DWORD, Temp:CALC_VALUE

  mov eax, dID
  xor eax, 1
  mov dResult, eax
  m2z dAny
  mov xbx, pArgs
  mov xsi, pSheet
  lea xsi, [xsi].$Obj(CalcSheet).Map
  mov edi, dArgs
  .while edi != 0
    .if [xbx].CALC_VALUE.dType == CVT_RANGE
      invoke CalcIterInit, addr Iter, xsi, [xbx].CALC_VALUE.dKeys[0], [xbx].CALC_VALUE.dKeys[4]
      .while TRUE
        invoke CalcIterNext, addr Iter
        .break .if xax == NULL
        mov ecx, [xax].CALC_VALUE.dType
        .if ecx == CVT_ERROR
          mov esi, [xax].CALC_VALUE.dCode
          invoke CalcPutError, pArgs, esi
          ret
        .elseif ecx == CVT_NUMBER || ecx == CVT_BOOL
          mov Temp.dType, ecx
          m2z Temp.dFlags
          m2m Temp.dKeys[0], [xax].CALC_VALUE.dKeys[0], ecx
          m2m Temp.dKeys[4], [xax].CALC_VALUE.dKeys[4], ecx
          invoke CalcToBool, addr Temp, addr dValue
          inc dAny
          mov eax, dValue
          .if eax == dID
            mov dResult, eax
          .endif
        .endif
      .endw
    .else
      invoke CalcToBool, xbx, addr dValue
      .if eax == FALSE
        mov esi, [xbx].CALC_VALUE.dCode
        invoke CalcPutError, pArgs, esi
        ret
      .endif
      inc dAny
      mov eax, dValue
      .if eax == dID
        mov dResult, eax
      .endif
    .endif
    add xbx, sizeof(CALC_VALUE)
    dec edi
  .endw
  .if dAny == 0
    invoke CalcPutError, pArgs, CVE_VALUE
  .else
    invoke CalcPutBool, pArgs, dResult
  .endif
  ret
CalcFuncLogic endp

CFN_NOT               equ   0
CFN_MOD               equ   1
CFN_POWER             equ   2
CFN_LOG               equ   3
CFN_ATAN2             equ   4
CFN_ROUND             equ   5
CFN_TRUNC             equ   6
CFN_PI                equ   7
CFN_TRUE              equ   8
CFN_FALSE             equ   9
CFN_NA                equ   10
CFN_ROUNDUP           equ   11

;NOT, MOD, POWER, LOG, ATAN2, ROUND, TRUNC (also ROUNDDOWN), ROUNDUP, PI, TRUE, FALSE, NA
CalcFuncNumber proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local dValue:DWORD, sdPlaces:SDWORD, r8Scaled:REAL8, r8Factor:REAL8

  mov xbx, pArgs
  lea xdi, [xbx + sizeof(CALC_VALUE)]
  mov eax, dID
  .if eax == CFN_PI
    fldpi
    invoke CalcPutSt0, xbx
    ret
  .elseif eax == CFN_TRUE || eax == CFN_FALSE
    mov ecx, CFN_FALSE
    sub ecx, eax
    mov esi, ecx
    invoke CalcPutBool, xbx, esi
    ret
  .elseif eax == CFN_NA
    invoke CalcPutError, xbx, CVE_NA
    ret
  .elseif eax == CFN_NOT
    invoke CalcToBool, xbx, addr dValue
    .if eax != FALSE
      xor dValue, 1
      invoke CalcPutBool, xbx, dValue
    .endif
    ret
  .endif

  invoke CalcToNumber, xbx
  .if eax == FALSE
    ret
  .endif
  .if dArgs > 1
    invoke CalcToNumber, xdi
    .if eax == FALSE
      invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
      ret
    .endif
  .endif
  mov eax, dID
  .if eax == CFN_MOD
    fld [xbx].CALC_VALUE.r8Number
    fld [xdi].CALC_VALUE.r8Number
    ftst
    fnstsw ax
    sahf
    .if ZERO?
      fstp st(0)
      fstp st(0)
      invoke CalcPutError, xbx, CVE_DIV0
      ret
    .endif
    invoke CalcModulo
  .elseif eax == CFN_POWER
    invoke CalcPower, xbx, xdi
    ret
  .elseif eax == CFN_LOG
    fld [xbx].CALC_VALUE.r8Number
    invoke CalcMathLog10
    .if eax == FALSE
      fstp st(0)
      invoke CalcPutError, xbx, CVE_NUM
      ret
    .endif
    .if dArgs > 1
      fld [xdi].CALC_VALUE.r8Number
      invoke CalcMathLog10
      .if eax == FALSE
        fstp st(0)
        fstp st(0)
        invoke CalcPutError, xbx, CVE_NUM
        ret
      .endif
      ftst
      fnstsw ax
      sahf
      .if ZERO?
        fstp st(0)
        fstp st(0)
        invoke CalcPutError, xbx, CVE_DIV0
        ret
      .endif
      fdivp st(1), st(0)
    .endif
  .elseif eax == CFN_ATAN2                              ;ATAN2(x, y)
    fld [xdi].CALC_VALUE.r8Number
    fld [xbx].CALC_VALUE.r8Number
    fpatan
  .else                                                 ;ROUND, TRUNC, ROUNDUP(number, [places])
    m2z sdPlaces
    .if dArgs > 1
      invoke CalcToInt, xdi, addr sdPlaces
    .endif
    .if sdPlaces > 20
      ret                                               ;There is nothing to round
    .elseif sdPlaces < -300
      invoke CalcPutInt, xbx, 0
      ret
    .endif
    fld1
    mov eax, sdPlaces
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    .while eax != 0
      fmul r8CalcTen
      dec eax
    .endw
    fstp r8Factor
    fld [xbx].CALC_VALUE.r8Number
    fabs
    .if sdPlaces < 0
      fdiv r8Factor
    .else
      fmul r8Factor
    .endif
    fstp r8Scaled                                       ;As REAL8, so that 2.675 becomes 267.5
    fld r8Scaled
    .if dID == CFN_ROUND
      fadd r8CalcHalf
    .endif
    .if sdPlaces != 0
      ;2.3 with 2 places is 229.99999999999997 here, this must be 230
      fld st(0)
      fadd r8CalcHalf
      fRndDn                                            ;st(0) = nearest integer
      fld st(0)
      fsub st(0), st(2)
      fabs
      fld r8CalcNoise
      fmul st(0), st(3)
      fld r8CalcNoiseMax
      fcomi st(0), st(1)
      .if CARRY?
        fxch
      .endif
      fstp st(0)
      fcomip st(0), st(1)                               ;Noise against distance
      fstp st(0)
      .if !CARRY?
        fst st(1)
      .endif
      fstp st(0)
    .endif
    .if dID == CFN_ROUNDUP
      fchs
      fRndDn
      fchs
    .else
      fRndDn
    .endif
    .if sdPlaces < 0
      fmul r8Factor
    .else
      fdiv r8Factor
    .endif
    .if [xbx].CALC_VALUE.dKeys[4] & 80000000h
      fchs
    .endif
    ftst
    fnstsw ax
    sahf
    .if ZERO?
      fabs                                              ;No -0
    .endif
  .endif
  invoke CalcPutSt0, xbx
  ret
CalcFuncNumber endp

;PMT(rate, number of payments, value now, [value at the end], [1 = paid at the start of a period])
CalcFuncPayment proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local r8Args[5]:REAL8

  mov xbx, pArgs
  mov xdi, xbx
  xor esi, esi
  .while esi < 5
    fldz
    .if esi < dArgs
      invoke CalcToNumber, xdi
      .if eax == FALSE
        fstp st(0)
        mov esi, [xdi].CALC_VALUE.dCode
        invoke CalcPutError, xbx, esi
        ret
      .endif
      fadd [xdi].CALC_VALUE.r8Number
      add xdi, sizeof(CALC_VALUE)
    .endif
    fstp r8Args[sizeof(REAL8)*xsi]
    inc esi
  .endw
  fld r8Args[1*sizeof(REAL8)]
  ftst
  fnstsw ax
  fstp st(0)
  sahf
  .if ZERO?
    invoke CalcPutError, xbx, CVE_NUM
    ret
  .endif
  fld r8Args[0]
  ftst
  fnstsw ax
  sahf
  .if ZERO?
    fstp st(0)
    fld r8Args[2*sizeof(REAL8)]
    fadd r8Args[3*sizeof(REAL8)]
    fdiv r8Args[1*sizeof(REAL8)]
  .else
    fld1
    faddp st(1), st(0)
    ftst
    fnstsw ax
    sahf
    .if CARRY? || ZERO?                                 ;Rate -100 % or less
      fstp st(0)
      invoke CalcPutError, xbx, CVE_NUM
      ret
    .endif
    fld1
    fxch
    fyl2x
    fmul r8Args[1*sizeof(REAL8)]
    fExp2                                               ;q = (1 + rate)^n
    fld st(0)
    fmul r8Args[2*sizeof(REAL8)]
    fadd r8Args[3*sizeof(REAL8)]
    fmul r8Args[0]                                      ;st(0) = rate*(now*q + end), st(1) = q
    fxch
    fld1
    fsubp st(1), st(0)
    fdivp st(1), st(0)                                  ;.../(q - 1)
    fld r8Args[4*sizeof(REAL8)]
    ftst
    fnstsw ax
    fstp st(0)
    sahf
    .if !ZERO?
      fld1
      fadd r8Args[0]
      fdivp st(1), st(0)
    .endif
  .endif
  ftst
  fnstsw ax
  sahf
  .if !ZERO?
    fchs
  .endif
  invoke CalcPutSt0, xbx
  ret
CalcFuncPayment endp

;CHOOSE(number, value 1, value 2, ...)
CalcFuncChoose proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local sdIndex:SDWORD

  mov xbx, pArgs
  invoke CalcToInt, xbx, addr sdIndex
  .if eax != FALSE
    mov eax, sdIndex
    .if SDWORD ptr eax < 1 || eax >= dArgs
      invoke CalcPutError, xbx, CVE_VALUE
    .else
      imul eax, eax, sizeof(CALC_VALUE)
      add xax, xbx
      mov xdi, xax
      invoke CalcFree, xbx
      invoke MemClone, xbx, xdi, sizeof(CALC_VALUE)
      m2z [xdi].CALC_VALUE.dType                        ;The text belongs to the result now
      m2z [xdi].CALC_VALUE.dFlags
    .endif
  .endif
  ret
CalcFuncChoose endp

;ISBLANK, ISNUMBER, ISTEXT, ISLOGICAL, ISERROR: dID = CVT_xxx
CalcFuncIs proc uses xbx, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local dResult:DWORD

  mov xbx, pArgs
  xor eax, eax
  mov ecx, [xbx].CALC_VALUE.dType
  .if ecx == dID
    inc eax
  .endif
  mov dResult, eax
  invoke CalcPutBool, xbx, dResult
  ret
CalcFuncIs endp

CFT_LEN               equ   0
CFT_LEFT              equ   1
CFT_RIGHT             equ   2
CFT_MID               equ   3
CFT_UPPER             equ   4
CFT_LOWER             equ   5
CFT_TRIM              equ   6
CFT_VALUE             equ   7
CFT_FIXED             equ   8
CFT_FIND              equ   9
CFT_REPT              equ   10
CFT_EXACT             equ   11
CFT_SUBSTITUTE        equ   12

;Text functions
CalcFuncText proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local sdFirst:SDWORD, sdCount:SDWORD, dLen:DWORD, cNumber[400]:CHR, dSize:DWORD
  local pNew:POINTER, dOld:DWORD, dNew:DWORD, dFound:DWORD

  mov xbx, pArgs
  lea xdi, [xbx + sizeof(CALC_VALUE)]
  mov eax, dID
  .if eax == CFT_VALUE
    invoke CalcToNumber, xbx
    ret
  .elseif eax == CFT_FIXED                              ;FIXED(number, [places])
    mov sdCount, 2
    .if dArgs > 1
      invoke CalcToInt, xdi, addr sdCount
      .if eax == FALSE
        invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
        ret
      .endif
    .endif
    .if sdCount < 0 || sdCount > 15
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    .if dArgs == 1
      invoke CalcPutInt, xdi, 2                         ;There is always room for one more value
    .endif
    invoke CalcFuncNumber, pSheet, xbx, 2, CFN_ROUND
    .if [xbx].CALC_VALUE.dType != CVT_NUMBER
      ret
    .endif
    invoke CalcOutDigits, addr [xbx].CALC_VALUE.r8Number, sdCount, addr cNumber
    lea xsi, cNumber
    .while CHR ptr [xsi] == ' '
      add xsi, sizeof(CHR)
    .endw
    .if sdCount == 0
      mov dLen, $32($invoke(StrLength, xsi))
      mov eax, dLen
      .if eax != 0 && CHR ptr [xsi + sizeof(CHR)*xax - sizeof(CHR)] == '.'
        mov CHR ptr [xsi + sizeof(CHR)*xax - sizeof(CHR)], 0
      .endif
    .endif
    invoke CalcPutText, xbx, $invoke(StrNew, xsi)
    ret
  .endif

  invoke CalcToText, xbx
  .if eax == FALSE
    ret
  .endif
  mov dLen, $32($invoke(StrLength, [xbx].CALC_VALUE.pText))
  mov eax, dID
  .if eax == CFT_LEN
    invoke CalcPutInt, xbx, dLen
    ret
  .elseif eax == CFT_FIND || eax == CFT_EXACT           ;FIND(text, inside, [start])
    invoke CalcToText, xdi
    .if eax == FALSE
      invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
      ret
    .endif
    .if dID == CFT_EXACT
      invoke StrComp, [xbx].CALC_VALUE.pText, [xdi].CALC_VALUE.pText
      xor esi, esi
      .if eax == 0
        inc esi
      .endif
      invoke CalcPutBool, xbx, esi
      ret
    .endif
    mov sdFirst, 1
    .if dArgs > 2
      invoke CalcToInt, addr [xdi + sizeof(CALC_VALUE)], addr sdFirst
      .if eax == FALSE
        invoke CalcPutError, xbx, CVE_VALUE
        ret
      .endif
    .endif
    invoke StrLength, [xdi].CALC_VALUE.pText
    inc eax
    .if sdFirst < 1 || sdFirst > eax
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    .if dLen == 0
      invoke CalcPutInt, xbx, sdFirst
      ret
    .endif
    mov eax, sdFirst
    mov xcx, [xdi].CALC_VALUE.pText
    lea xsi, [xcx + sizeof(CHR)*xax - sizeof(CHR)]
    invoke StrPos, xsi, [xbx].CALC_VALUE.pText
    .if xax == NULL
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    sub xax, [xdi].CALC_VALUE.pText
    shr xax, $Log2(sizeof(CHR))
    inc eax
    mov esi, eax
    invoke CalcPutInt, xbx, esi
    ret
  .elseif eax == CFT_REPT
    invoke CalcToInt, xdi, addr sdCount
    .if eax == FALSE
      invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
      ret
    .endif
    mov eax, sdCount
    .if SDWORD ptr eax < 0 || eax > 32767
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    mul dLen
    .if edx != 0 || eax > 32767
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    mov esi, eax
    invoke StrAlloc, esi
    .if xax == NULL
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    mov pNew, xax
    mov xsi, xax
    mov CHR ptr [xsi], 0
    .while sdCount != 0 && dLen != 0
      invoke StrCopy, xsi, [xbx].CALC_VALUE.pText
      mov eax, dLen
      lea xsi, [xsi + sizeof(CHR)*xax]
      dec sdCount
    .endw
    invoke CalcPutText, xbx, pNew
    ret
  .elseif eax == CFT_SUBSTITUTE                         ;SUBSTITUTE(text, old, new, [which one])
    invoke CalcToText, xdi
    .if eax != FALSE
      add xdi, sizeof(CALC_VALUE)
      invoke CalcToText, xdi
    .endif
    m2z sdFirst                                         ;All
    .if eax != FALSE && dArgs > 3
      add xdi, sizeof(CALC_VALUE)
      invoke CalcToInt, xdi, addr sdFirst
      .if eax != FALSE && sdFirst < 1
        invoke CalcPutError, xbx, CVE_VALUE
        ret
      .endif
    .endif
    .if eax == FALSE
      invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
      ret
    .endif
    mov dOld, $32($invoke(StrLength, [xbx + sizeof(CALC_VALUE)].CALC_VALUE.pText))
    mov dNew, $32($invoke(StrLength, [xbx + 2*sizeof(CALC_VALUE)].CALC_VALUE.pText))
    .if dOld == 0 || dLen == 0
      mov eax, TRUE
      ret
    .endif
    m2z pNew
    .while TRUE                                         ;First only the length, then write it
      m2z dFound
      m2z dSize
      mov xsi, [xbx].CALC_VALUE.pText
      mov xdi, pNew
      .while CHR ptr [xsi] != 0
        xor eax, eax
        movzx ecx, CHR ptr [xsi]
        mov xdx, [xbx + sizeof(CALC_VALUE)].CALC_VALUE.pText
        .if $SubReg(ecx, sizeof(CHR)) == CHR ptr [xdx]
          invoke StrCComp, xsi, [xbx + sizeof(CALC_VALUE)].CALC_VALUE.pText, dOld
          xor ecx, ecx
          .if eax == 0
            inc dFound
            mov edx, dFound
            .if sdFirst == 0 || sdFirst == edx
              inc ecx
            .endif
          .endif
          mov eax, ecx
        .endif
        .if eax != FALSE
          .if xdi != NULL
            invoke StrCopy, xdi, [xbx + 2*sizeof(CALC_VALUE)].CALC_VALUE.pText
            mov eax, dNew
            lea xdi, [xdi + sizeof(CHR)*xax]
          .endif
          mov eax, dNew
          add dSize, eax
          mov eax, dOld
          lea xsi, [xsi + sizeof(CHR)*xax]
        .else
          .if xdi != NULL
            movzx eax, CHR ptr [xsi]
            mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
            add xdi, sizeof(CHR)
          .endif
          inc dSize
          add xsi, sizeof(CHR)
        .endif
      .endw
      .break .if xdi != NULL
      .if dSize > 32767
        invoke CalcPutError, xbx, CVE_VALUE
        ret
      .endif
      invoke StrAlloc, dSize
      .if xax == NULL
        invoke CalcPutError, xbx, CVE_VALUE
        ret
      .endif
      mov pNew, xax
    .endw
    mov CHR ptr [xdi], 0
    invoke CalcPutText, xbx, pNew
    ret
  .elseif eax == CFT_UPPER || eax == CFT_LOWER
    mov pNew, $invoke(StrNew, [xbx].CALC_VALUE.pText)
    .if xax != NULL
      .if dID == CFT_UPPER
        invoke CharUpper, pNew
      .else
        invoke CharLower, pNew
      .endif
    .endif
    invoke CalcPutText, xbx, pNew
    ret
  .elseif eax == CFT_TRIM                               ;Only single spaces stay
    mov pNew, $invoke(StrNew, [xbx].CALC_VALUE.pText)
    .if xax != NULL
      mov xsi, xax
      mov xdi, xax
      xor edx, edx                                      ;Last written character
      .while TRUE
        movzx eax, CHR ptr [xsi]
        .break .if eax == 0
        add xsi, sizeof(CHR)
        .if eax != ' ' || (edx != 0 && edx != ' ')
          mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
          add xdi, sizeof(CHR)
          mov edx, eax
        .endif
      .endw
      .if edx == ' '
        sub xdi, sizeof(CHR)
      .endif
      mov CHR ptr [xdi], 0
    .endif
    invoke CalcPutText, xbx, pNew
    ret
  .endif

  ;LEFT(text, [count]), RIGHT(text, [count]), MID(text, first, count)
  mov sdFirst, 1
  mov sdCount, 1
  .if dID == CFT_MID
    invoke CalcToInt, xdi, addr sdFirst
    .if eax != FALSE
      add xdi, sizeof(CALC_VALUE)
    .endif
  .else
    mov eax, TRUE
  .endif
  .if eax != FALSE && dArgs > 1
    invoke CalcToInt, xdi, addr sdCount
  .endif
  .if eax == FALSE
    invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
    ret
  .endif
  .if sdFirst < 1 || sdCount < 0
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif
  mov ecx, dLen
  .if sdCount > ecx
    mov sdCount, ecx
  .endif
  .if dID == CFT_RIGHT
    sub ecx, sdCount
    inc ecx
    mov sdFirst, ecx
  .endif
  mov eax, sdFirst
  dec eax
  .if eax > dLen
    mov eax, dLen
  .endif
  mov xcx, [xbx].CALC_VALUE.pText
  lea xsi, [xcx + sizeof(CHR)*xax]
  invoke CalcPutText, xbx, $invoke(StrCNew, xsi, sdCount)
  ret
CalcFuncText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcSplitTime
; Purpose:    Get date and time of a number, rounded to seconds.
; Arguments:  Arg1: -> REAL8.
;             Arg2: -> SYSTEMTIME.
; Return:     eax = FALSE if it is no date.

CalcSplitTime proc uses xbx xdi, pNumber:POINTER, pTime:POINTER
  local FTime:FILETIME, r8Seconds:REAL8

  mov xbx, pNumber
  mov xdi, pTime
  fld REAL8 ptr [xbx]
  fmul r8CalcDaySecs
  fadd r8CalcHalf
  fRndDn
  fst r8Seconds
  ftst
  fnstsw ax
  sahf
  .if CARRY?
    fstp st(0)
    xor eax, eax
    ret
  .endif
  fdiv r8CalcDaySecs
  fld r8CalcLastDay
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY? || ZERO?
    xor eax, eax
    ret
  .endif
  fld r8CalcBaseDay
  fmul r8CalcDaySecs
  fadd r8Seconds
  fmul r8CalcDayTicks                                   ;Exact, 100 ns per second
  fdiv r8CalcDaySecs
  fistp QWORD ptr FTime
  invoke FileTimeToSystemTime, addr FTime, xdi
  ret
CalcSplitTime endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcOutNumber
; Purpose:    Write an integer with leading zeros.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Number.
;             Arg3: Smallest number of digits.
; Return:     xax -> Place after the last digit.

CalcOutNumber proc uses xbx xdi, pBuffer:POINTER, dNumber:DWORD, dDigits:DWORD
  local cNumber[16]:CHR

  invoke udword2dec, addr cNumber, dNumber
  mov ebx, $32($invoke(StrLength, addr cNumber))
  mov xdi, pBuffer
  mov ecx, dDigits
  .while ecx > ebx
    mov CHR ptr [xdi], '0'
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  invoke StrCopy, xdi, addr cNumber
  lea xax, [xdi + sizeof(CHR)*xbx]
  ret
CalcOutNumber endp

CFK_CODE              equ   0                           ;Characters of a format
CFK_LITERAL           equ   1
CFK_ELAPSED           equ   2                           ;In brackets: [h]
CALC_FORMAT_LEN       equ   256

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcReadSection
; Purpose:    Read one part of a format: positive;negative;zero.
; Arguments:  Arg1: -> Format, shorter than CALC_FORMAT_LEN.
;             Arg2: Number of the part, from 0.
;             Arg3: -> Buffer for the characters without quotes.
;             Arg4: -> Buffer for CFK_xxx of each character, BYTEs.
; Return:     eax = number of parts.

CalcReadSection proc uses xbx xdi xsi, pFormat:POINTER, dSection:DWORD, pChars:POINTER, pKinds:POINTER
  local dNow:DWORD, dQuote:DWORD, dElapsed:DWORD

  mov xsi, pFormat
  mov xdi, pChars
  mov xbx, pKinds
  m2z dNow
  m2z dQuote
  m2z dElapsed
  .while TRUE
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    add xsi, sizeof(CHR)
    mov ecx, CFK_LITERAL
    .if eax == '"'
      xor dQuote, 1
      .continue
    .elseif dQuote != FALSE
    .elseif eax == '\'
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0
      add xsi, sizeof(CHR)
    .elseif eax == '_' || eax == '*'                    ;Space as wide as a character, filling
      .break .if CHR ptr [xsi] == 0
      add xsi, sizeof(CHR)
      .continue .if eax == '*'
      mov eax, ' '
    .elseif eax == ';'
      inc dNow
      .continue
    .elseif eax == '['
      movzx eax, CHR ptr [xsi]
      or eax, 20h
      .if eax == 'h' || eax == 'm' || eax == 's'
        movzx eax, CHR ptr [xsi + sizeof(CHR)]
        or eax, 20h
        .if eax == (']' or 20h) || eax == 'h' || eax == 'm' || eax == 's'
          mov dElapsed, TRUE
          .continue
        .endif
      .endif
      .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ']' ;Colors and conditions aren't used
        add xsi, sizeof(CHR)
      .endw
      .if CHR ptr [xsi] != 0
        add xsi, sizeof(CHR)
      .endif
      .continue
    .elseif eax == ']' && dElapsed != FALSE
      m2z dElapsed
      .continue
    .else
      xor ecx, ecx
      .if dElapsed != FALSE
        mov ecx, CFK_ELAPSED
      .endif
      .if eax == 'Y' || eax == 'M' || eax == 'D' || eax == 'H' || eax == 'S'
        or eax, 20h
      .endif
    .endif
    mov edx, dNow
    .if edx == dSection
      mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
      add xdi, sizeof(CHR)
      mov BYTE ptr [xbx], cl
      inc xbx
    .endif
  .endw
  mov CHR ptr [xdi], 0
  mov BYTE ptr [xbx], CFK_LITERAL
  mov eax, dNow
  inc eax
  ret
CalcReadSection endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcTextDate
; Purpose:    Write a number as date and time. Names of days and months are English, like the
;             functions.
; Arguments:  Arg1: -> REAL8.
;             Arg2: -> Characters of the format.
;             Arg3: -> CFK_xxx.
;             Arg4: -> Buffer.
; Return:     xax -> Place after the text or NULL if it is no date.

CalcTextDate proc uses xbx xdi xsi, pNumber:POINTER, pChars:POINTER, pKinds:POINTER, pBuffer:POINTER
  local Time:SYSTEMTIME, dHalf:DWORD, dAfterHour:DWORD, dCode:DWORD, dLen:DWORD, dDays:DWORD
  local cPicture[8]:CHR, r8Elapsed:REAL8

  mov xbx, pNumber
  invoke CalcSplitTime, xbx, addr Time
  .if eax == FALSE
    ret
  .endif
  fld REAL8 ptr [xbx]
  fmul r8CalcDaySecs
  fadd r8CalcHalf
  fRndDn
  fdiv r8CalcDaySecs
  fRndDn
  fistp dDays

  ;With AM/PM or A/P the hours go from 1 to 12
  m2z dHalf
  m2z dAfterHour
  mov xsi, pChars
  mov xbx, pKinds
  .while CHR ptr [xsi] != 0
    .if BYTE ptr [xbx] == CFK_CODE
      movzx eax, CHR ptr [xsi]
      or eax, 20h
      .if eax == 'a'
        movzx eax, CHR ptr [xsi + sizeof(CHR)]
        .if eax == '/' || eax == 'm'
          inc dHalf
        .endif
      .endif
    .endif
    add xsi, sizeof(CHR)
    inc xbx
  .endw

  mov xsi, pChars
  mov xbx, pKinds
  mov xdi, pBuffer
  .while CHR ptr [xsi] != 0
    movzx eax, CHR ptr [xsi]
    movzx ecx, BYTE ptr [xbx]
    .if ecx == CFK_CODE && (eax == 'a' || eax == 'A')
      movzx edx, CHR ptr [xsi + sizeof(CHR)]
      .if edx == '/' || edx == 'm'
        mov ecx, 'A'
        .if Time.wHour >= 12
          mov ecx, 'P'
        .endif
        mov CHR ptr [xdi], $SubReg(ecx, sizeof(CHR))
        add xdi, sizeof(CHR)
        mov ecx, 3                                      ;A/P
        .if edx == 'm'
          mov CHR ptr [xdi], 'M'
          add xdi, sizeof(CHR)
          mov ecx, 5                                    ;AM/PM
        .endif
        .while ecx != 0 && CHR ptr [xsi] != 0
          add xsi, sizeof(CHR)
          inc xbx
          dec ecx
        .endw
        .continue
      .endif
    .endif
    .if ecx == CFK_LITERAL || (eax != 'y' && eax != 'm' && eax != 'd' && eax != 'h' && eax != 's')
      mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
      add xdi, sizeof(CHR)
      add xsi, sizeof(CHR)
      inc xbx
      .continue
    .endif

    ;The same letter several times
    mov dCode, eax
    m2z dLen
    .while $SubReg(eax, sizeof(CHR)) == CHR ptr [xsi] && BYTE ptr [xbx] == cl
      inc dLen
      add xsi, sizeof(CHR)
      inc xbx
    .endw

    .if ecx == CFK_ELAPSED                              ;All hours, minutes or seconds
      fild dDays
      mov dAfterHour, 24
      fimul dAfterHour
      movzx eax, Time.wHour
      mov dAfterHour, eax
      fiadd dAfterHour
      .if dCode != 'h'
        mov dAfterHour, 60
        fimul dAfterHour
        movzx eax, Time.wMinute
        mov dAfterHour, eax
        fiadd dAfterHour
        .if dCode == 's'
          mov dAfterHour, 60
          fimul dAfterHour
          movzx eax, Time.wSecond
          mov dAfterHour, eax
          fiadd dAfterHour
        .endif
      .endif
      fld r8CalcTen
      fcomip st(0), st(1)
      fstp r8Elapsed
      .if !CARRY? && !ZERO? && dLen > 1
        mov CHR ptr [xdi], '0'
        add xdi, sizeof(CHR)
      .endif
      invoke CalcNumberToText, addr r8Elapsed, xdi
      invoke StrLength, xdi
      lea xdi, [xdi + sizeof(CHR)*xax]
      xor eax, eax
      .if dCode == 'h'
        inc eax
      .endif
      mov dAfterHour, eax
      .continue
    .endif

    mov eax, dCode
    .if eax == 'm' && dLen <= 2
      ;Minutes after hours or before seconds, otherwise months
      .if dAfterHour == FALSE
        mov xcx, xsi
        mov xdx, xbx
        .while CHR ptr [xcx] != 0
          .if BYTE ptr [xdx] != CFK_LITERAL
            movzx eax, CHR ptr [xcx]
            .break .if eax == 'y' || eax == 'm' || eax == 'd' || eax == 'h' || eax == 's'
          .endif
          add xcx, sizeof(CHR)
          inc xdx
        .endw
        .if CHR ptr [xcx] == 's'
          mov dAfterHour, TRUE
        .endif
      .endif
      .if dAfterHour != FALSE
        mov dCode, 'n'
      .endif
    .endif
    m2z dAfterHour
    mov eax, dCode
    .if eax == 'h'
      mov dAfterHour, TRUE
      movzx eax, Time.wHour
      .if dHalf != FALSE
        .if eax >= 12
          sub eax, 12
        .endif
        .if eax == 0
          mov eax, 12
        .endif
      .endif
    .elseif eax == 'n'
      movzx eax, Time.wMinute
    .elseif eax == 's'
      movzx eax, Time.wSecond
    .elseif eax == 'y'
      movzx eax, Time.wYear
      .if dLen <= 2
        xor edx, edx
        mov ecx, 100
        div ecx
        mov eax, edx
        mov dLen, 2
      .else
        mov dLen, 4
      .endif
    .elseif dLen > 2                                    ;Name of the day or month
      .if eax == 'm'
        mov eax, 'M'
      .endif
      .if dLen > 4
        mov dLen, 4
      .endif
      lea xcx, cPicture
      mov edx, dLen
      .while edx != 0
        mov CHR ptr [xcx], $SubReg(eax, sizeof(CHR))
        add xcx, sizeof(CHR)
        dec edx
      .endw
      mov CHR ptr [xcx], 0
      invoke GetDateFormat, 0409h, 0, addr Time, addr cPicture, xdi, 32
      invoke StrLength, xdi
      lea xdi, [xdi + sizeof(CHR)*xax]
      .continue
    .elseif eax == 'm'
      movzx eax, Time.wMonth
    .else
      movzx eax, Time.wDay
    .endif
    .if dLen > 2 && dCode != 'y'
      mov dLen, 2
    .endif
    mov dCode, eax
    invoke CalcOutNumber, xdi, dCode, dLen
    mov xdi, xax
  .endw
  mov xax, xdi
  ret
CalcTextDate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcTextNumber
; Purpose:    Write a number with a format of 0 # ? . , % and E+0.
; Arguments:  Arg1: -> REAL8, not negative.
;             Arg2: -> Characters of the format.
;             Arg3: -> CFK_xxx.
;             Arg4: -> Buffer.
;             Arg5: TRUE = write a minus sign if the rounded number isn't 0.
; Return:     xax -> Place after the text.

CalcTextNumber proc uses xbx xdi xsi, pNumber:POINTER, pChars:POINTER, pKinds:POINTER, pBuffer:POINTER, dMinus:DWORD
  local Values[2]:CALC_VALUE, cDigits[400]:CHR, pInt:POINTER, pFrac:POINTER
  local dInt:DWORD, dIntMin:DWORD, dFrac:DWORD, dFracMin:DWORD, dExpMin:DWORD, dThousands:DWORD
  local dCommas:DWORD, dPercent:DWORD, dState:DWORD, sdExp:SDWORD, dStep:DWORD, r8Limit:REAL8
  local dIntLen:DWORD, dFracLen:DWORD, dFracUsed:DWORD, dPlace:DWORD, dPos:DWORD, dCode:DWORD

  m2z dInt
  m2z dIntMin
  m2z dFrac
  m2z dFracMin
  m2z dExpMin
  m2z dThousands
  m2z dCommas
  m2z dPercent
  m2z dState                                            ;0 = before the point, 1 = after it, 2 = exponent
  m2z sdExp
  mov xsi, pChars
  mov xbx, pKinds
  .while CHR ptr [xsi] != 0
    movzx eax, CHR ptr [xsi]
    .if BYTE ptr [xbx] == CFK_LITERAL
    .elseif eax == '0' || eax == '#' || eax == '?'
      .if dState == 0
        .if dCommas != 0
          m2z dCommas
          mov dThousands, TRUE
        .endif
        inc dInt
        .if eax == '0' || dIntMin != 0
          inc dIntMin
        .endif
      .elseif dState == 1
        inc dFrac
        .if eax == '0'
          m2m dFracMin, dFrac, ecx
        .endif
      .else
        inc dExpMin
      .endif
    .elseif eax == ','
      mov ecx, dInt
      add ecx, dFrac
      .if ecx != 0
        inc dCommas
      .endif
    .elseif eax == '.'
      .if dState == 0
        inc dState
      .endif
    .elseif eax == '%'
      inc dPercent
    .elseif eax == 'E' || eax == 'e'
      .if CHR ptr [xsi + sizeof(CHR)] == '+' || CHR ptr [xsi + sizeof(CHR)] == '-'
        mov dState, 2
      .endif
    .endif
    add xsi, sizeof(CHR)
    inc xbx
  .endw

  m2m dStep, dInt, eax
  .if eax == 0
    inc dStep
  .endif
  mov xbx, pNumber
  fld REAL8 ptr [xbx]
  .while dPercent != 0
    fmul r8CalcHundred
    dec dPercent
  .endw
  .while dCommas != 0                                   ;A comma at the end: thousands
    fdiv r8CalcThousand
    dec dCommas
  .endw
  ftst
  fnstsw ax
  sahf
  .if !ZERO? && dState == 2
    ;The exponent is a multiple of the number of digits before the point
    fld st(0)
    fLogT
    fRndDn
    fidiv dStep
    fRndDn
    fimul dStep
    fistp sdExp
    mov eax, sdExp
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    .while eax != 0
      .if sdExp < 0
        fmul r8CalcTen
      .else
        fdiv r8CalcTen
      .endif
      dec eax
    .endw
  .endif
  .while TRUE
    lea xbx, Values
    m2z Values[0].dType
    m2z Values[0].dFlags
    invoke CalcPutSt0, xbx
    lea xdi, Values[sizeof(CALC_VALUE)]
    m2z [xdi].CALC_VALUE.dType
    m2z [xdi].CALC_VALUE.dFlags
    invoke CalcPutInt, xdi, dFrac
    invoke CalcFuncNumber, NULL, xbx, 2, CFN_ROUND
    .break .if dState != 2
    ;9.99 can become 10.0
    fld1
    mov eax, dStep
    .while eax != 0
      fmul r8CalcTen
      dec eax
    .endw
    fst r8Limit
    fld [xbx].CALC_VALUE.r8Number
    fcomip st(0), st(1)
    fstp st(0)
    .break .if CARRY?
    fld [xbx].CALC_VALUE.r8Number
    fdiv r8Limit
    mov eax, dStep
    add sdExp, eax
  .endw

  mov eax, dFrac
  .if eax > 15
    mov eax, 15
  .endif
  mov dPos, eax
  fld [xbx].CALC_VALUE.r8Number
  ftst
  fnstsw ax
  fstp st(0)
  sahf
  .if ZERO?
    m2z dMinus
  .endif
  invoke CalcOutDigits, addr [xbx].CALC_VALUE.r8Number, dPos, addr cDigits

  ;Digits before and after the point
  lea xsi, cDigits
  .while CHR ptr [xsi] == ' '
    add xsi, sizeof(CHR)
  .endw
  mov pInt, xsi
  xor ecx, ecx
  .while CHR ptr [xsi] >= '0' && CHR ptr [xsi] <= '9'
    add xsi, sizeof(CHR)
    inc ecx
  .endw
  mov xax, pInt
  .if ecx == 1 && CHR ptr [xax] == '0'
    xor ecx, ecx
  .endif
  mov dIntLen, ecx
  .if CHR ptr [xsi] == '.'
    add xsi, sizeof(CHR)
  .endif
  mov pFrac, xsi
  m2z dFracLen
  m2z dFracUsed
  .while CHR ptr [xsi] >= '0' && CHR ptr [xsi] <= '9'
    inc dFracLen
    .if CHR ptr [xsi] != '0'
      m2m dFracUsed, dFracLen, eax
    .endif
    add xsi, sizeof(CHR)
  .endw

  mov xdi, pBuffer
  .if dMinus != FALSE
    mov CHR ptr [xdi], '-'
    add xdi, sizeof(CHR)
  .endif
  mov xsi, pChars
  mov xbx, pKinds
  m2z dState
  m2m dPlace, dInt, eax                                 ;Digits before the point still to come
  .while CHR ptr [xsi] != 0
    movzx eax, CHR ptr [xsi]
    mov dCode, eax                                      ;Character to write, 0 = nothing more
    movzx ecx, BYTE ptr [xbx]
    add xsi, sizeof(CHR)
    inc xbx
    .if ecx == CFK_LITERAL
    .elseif eax == '0' || eax == '#' || eax == '?'
      .if dState == 0
        mov ecx, dPlace                                 ;dPos = place of the digit, 0 = ones
        dec ecx
        mov dPos, ecx
        mov eax, dInt
        .if eax == dPlace && dIntLen > eax              ;The first one shows all larger digits too
          m2m dPos, dIntLen, eax
          dec dPos
        .endif
        dec dPlace
        .while TRUE
          mov ecx, dPos
          .break .if SDWORD ptr ecx < dPlace
          xor eax, eax
          .if ecx < dIntLen
            mov eax, dIntLen
            sub eax, ecx
            mov xdx, pInt
            movzx eax, CHR ptr [xdx + sizeof(CHR)*xax - sizeof(CHR)]
          .elseif ecx < dIntMin
            mov eax, '0'
          .elseif dCode == '?'
            mov CHR ptr [xdi], ' '
            add xdi, sizeof(CHR)
          .endif
          .if eax != 0
            mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
            add xdi, sizeof(CHR)
            .if dThousands != FALSE && ecx != 0
              mov eax, ecx
              xor edx, edx
              mov ecx, 3
              div ecx
              .if edx == 0
                mov CHR ptr [xdi], ','
                add xdi, sizeof(CHR)
              .endif
            .endif
          .endif
          dec dPos
        .endw
        m2z dCode
      .elseif dState == 1
        mov ecx, dPlace
        inc dPlace
        .if ecx < dFracMin || ecx < dFracUsed
          mov eax, '0'
          .if ecx < dFracLen
            mov xdx, pFrac
            movzx eax, CHR ptr [xdx + sizeof(CHR)*xcx]
          .endif
          mov dCode, eax
        .elseif eax == '?'
          mov dCode, ' '
        .else
          m2z dCode
        .endif
      .else
        m2z dCode
      .endif
    .elseif eax == ','
      mov ecx, dInt
      add ecx, dFrac
      .if ecx != 0
        m2z dCode
      .endif
    .elseif eax == '.'
      .if dState == 0
        .if dInt == 0                                   ;".00"
          mov xdx, pInt
          xor ecx, ecx
          .while ecx < dIntLen
            movzx eax, CHR ptr [xdx + sizeof(CHR)*xcx]
            mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
            add xdi, sizeof(CHR)
            inc ecx
          .endw
        .endif
        inc dState
        m2z dPlace                                      ;Number of digits after the point
      .endif
    .elseif (eax == 'E' || eax == 'e') && dState != 2
      movzx ecx, CHR ptr [xsi]
      .if ecx == '+' || ecx == '-'
        mov dState, 2
        add xsi, sizeof(CHR)
        inc xbx
        mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
        add xdi, sizeof(CHR)
        mov eax, sdExp
        .if SDWORD ptr eax < 0
          neg eax
          mov ecx, '-'
        .elseif ecx == '-'
          xor ecx, ecx
        .endif
        .if ecx != 0
          mov CHR ptr [xdi], $SubReg(ecx, sizeof(CHR))
          add xdi, sizeof(CHR)
        .endif
        mov dPos, eax
        invoke CalcOutNumber, xdi, dPos, dExpMin
        mov xdi, xax
        m2z dCode
      .endif
    .endif
    mov eax, dCode
    .if eax != 0
      mov CHR ptr [xdi], $SubReg(eax, sizeof(CHR))
      add xdi, sizeof(CHR)
    .endif
  .endw
  mov xax, xdi
  ret
CalcTextNumber endp

;TEXT(value, format)
CalcFuncFormat proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local cChars[CALC_FORMAT_LEN]:CHR, bKinds[CALC_FORMAT_LEN]:BYTE, dMinus:DWORD, dSection:DWORD
  local pNew:POINTER, r8Number:REAL8

  mov xbx, pArgs
  lea xdi, [xbx + sizeof(CALC_VALUE)]
  invoke CalcToText, xdi
  .if eax == FALSE
    invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
    ret
  .endif
  mov eax, [xbx].CALC_VALUE.dType
  .if eax == CVT_TEXT                                   ;A text that is no number stays as it is
    invoke CalcTextToNumber, [xbx].CALC_VALUE.pText, addr r8Number
    .if eax == FALSE
      inc eax
      ret
    .endif
  .elseif eax == CVT_BOOL
    invoke CalcToText, xbx
    ret
  .endif
  invoke CalcToNumber, xbx
  .if eax == FALSE
    ret
  .endif
  invoke StrIComp, [xdi].CALC_VALUE.pText, $OfsCStr("General")
  .if eax == 0
    invoke CalcToText, xbx
    ret
  .endif
  invoke StrLength, [xdi].CALC_VALUE.pText
  .if eax >= CALC_FORMAT_LEN
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif

  ;Positive;negative;zero
  m2z dMinus
  m2z dSection
  invoke CalcReadSection, [xdi].CALC_VALUE.pText, 0, addr cChars, addr bKinds
  mov esi, eax
  fld [xbx].CALC_VALUE.r8Number
  ftst
  fnstsw ax
  sahf
  .if ZERO?
    .if esi > 2
      mov dSection, 2
    .endif
  .elseif CARRY?
    fchs
    inc dMinus
    .if esi > 1
      mov dSection, 1
      m2z dMinus
    .endif
  .endif
  fstp r8Number
  .if dSection != 0
    invoke CalcReadSection, [xdi].CALC_VALUE.pText, dSection, addr cChars, addr bKinds
  .endif

  invoke StrAlloc, 4*CALC_FORMAT_LEN + 1000             ;A number has up to 309 digits
  mov pNew, xax
  .if xax == NULL
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif
  ;Is it a date?
  lea xsi, cChars
  lea xdi, bKinds
  .while CHR ptr [xsi] != 0
    .if BYTE ptr [xdi] != CFK_LITERAL
      movzx eax, CHR ptr [xsi]
      .break .if eax == 'y' || eax == 'm' || eax == 'd' || eax == 'h' || eax == 's'
    .endif
    add xsi, sizeof(CHR)
    inc xdi
  .endw
  .if CHR ptr [xsi] == 0
    invoke CalcTextNumber, addr r8Number, addr cChars, addr bKinds, pNew, dMinus
  .else
    xor eax, eax
    .if dMinus == FALSE
      invoke CalcTextDate, addr r8Number, addr cChars, addr bKinds, pNew
    .endif
  .endif
  .if xax == NULL
    invoke CalcPutError, xbx, CVE_VALUE
  .else
    mov CHR ptr [xax], 0
    invoke CalcPutText, xbx, $invoke(StrNew, pNew)
  .endif
  invoke StrDispose, pNew
  ret
CalcFuncFormat endp

CFD_DATE              equ   0
CFD_YEAR              equ   1
CFD_MONTH             equ   2
CFD_DAY               equ   3
CFD_WEEKDAY           equ   4
CFD_TODAY             equ   5
CFD_NOW               equ   6
CFD_TIME              equ   7
CFD_HOUR              equ   8
CFD_MINUTE            equ   9
CFD_SECOND            equ   10

;DATE(year, month, day), YEAR, MONTH, DAY, WEEKDAY (1 = Sunday), TODAY, NOW,
;TIME(hour, minute, second), HOUR, MINUTE, SECOND
CalcFuncDate proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local Time:SYSTEMTIME, FTime:FILETIME, sdYear:SDWORD, sdMonth:SDWORD, sdDay:SDWORD

  mov xbx, pArgs
  lea xdi, [xbx + sizeof(CALC_VALUE)]
  mov eax, dID
  .if eax == CFD_DATE || eax == CFD_TIME
    invoke CalcToInt, xbx, addr sdYear
    .if eax == FALSE
      ret
    .endif
    invoke CalcToInt, xdi, addr sdMonth
    .if eax == FALSE
      invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
      ret
    .endif
    add xdi, sizeof(CALC_VALUE)
    invoke CalcToInt, xdi, addr sdDay
    .if eax == FALSE
      invoke CalcPutError, xbx, [xdi].CALC_VALUE.dCode
      ret
    .endif
    .if dID == CFD_TIME
      .if sdYear > 32767 || sdYear < -32767 || sdMonth > 32767 || sdMonth < -32767 || \
          sdDay > 32767 || sdDay < -32767
        invoke CalcPutError, xbx, CVE_NUM
        ret
      .endif
      imul eax, sdYear, 3600
      imul ecx, sdMonth, 60
      add eax, ecx
      add eax, sdDay
      .if SDWORD ptr eax < 0
        invoke CalcPutError, xbx, CVE_NUM
        ret
      .endif
      xor edx, edx                                      ;24:00 is 0:00
      mov ecx, 86400
      div ecx
      mov sdDay, edx
      fild sdDay
      fdiv r8CalcDaySecs
      invoke CalcPutSt0, xbx
      ret
    .endif
    .if sdYear < 0 || sdYear > 9999 || sdMonth > 120000 || sdMonth < -120000
      invoke CalcPutError, xbx, CVE_NUM
      ret
    .endif
    .if sdYear < 1900
      add sdYear, 1900
    .endif
    ;Month 13 is January of the next year
    mov eax, sdMonth
    dec eax
    cdq
    mov ecx, 12
    idiv ecx
    .if SDWORD ptr edx < 0
      add edx, 12
      dec eax
    .endif
    add sdYear, eax
    inc edx
    mov esi, edx
    .if sdYear < 1601 || sdYear > 9999
      invoke CalcPutError, xbx, CVE_NUM
      ret
    .endif
    invoke MemZero, addr Time, sizeof(SYSTEMTIME)
    mov Time.wMonth, si
    mov eax, sdYear
    mov Time.wYear, ax
    mov Time.wDay, 1
    invoke SystemTimeToFileTime, addr Time, addr FTime
    fild QWORD ptr FTime
    fdiv r8CalcDayTicks
    fsub r8CalcBaseDay
    fiadd sdDay
    fld1
    fsubp st(1), st(0)
    invoke CalcPutSt0, xbx
    ret

  .elseif eax == CFD_TODAY || eax == CFD_NOW
    invoke GetLocalTime, addr Time
    invoke SystemTimeToFileTime, addr Time, addr FTime
    fild QWORD ptr FTime
    fdiv r8CalcDayTicks
    fsub r8CalcBaseDay
    .if dID == CFD_TODAY
      fRndDn
    .endif
    invoke CalcPutSt0, xbx
    ret
  .endif

  invoke CalcToNumber, xbx
  .if eax == FALSE
    ret
  .endif
  fld [xbx].CALC_VALUE.r8Number
  fld r8CalcLastDay
  fcomip st(0), st(1)
  .if CARRY? || ZERO?
    fstp st(0)
    invoke CalcPutError, xbx, CVE_NUM
    ret
  .endif
  .if dID >= CFD_HOUR
    fstp st(0)
    invoke CalcSplitTime, addr [xbx].CALC_VALUE.r8Number, addr Time
    .if eax == FALSE
      invoke CalcPutError, xbx, CVE_NUM
      ret
    .endif
    mov eax, dID
    .if eax == CFD_HOUR
      movzx esi, Time.wHour
    .elseif eax == CFD_MINUTE
      movzx esi, Time.wMinute
    .else
      movzx esi, Time.wSecond
    .endif
    invoke CalcPutInt, xbx, esi
    ret
  .endif
  fRndDn
  fadd r8CalcBaseDay
  ftst
  fnstsw ax
  sahf
  .if CARRY?
    fstp st(0)
    invoke CalcPutError, xbx, CVE_NUM
    ret
  .endif
  fmul r8CalcDayTicks
  fistp QWORD ptr FTime
  invoke FileTimeToSystemTime, addr FTime, addr Time
  mov eax, dID
  .if eax == CFD_YEAR
    movzx esi, Time.wYear
  .elseif eax == CFD_MONTH
    movzx esi, Time.wMonth
  .elseif eax == CFD_DAY
    movzx esi, Time.wDay
  .else
    movzx esi, Time.wDayOfWeek
    inc esi
  .endif
  invoke CalcPutInt, xbx, esi
  ret
CalcFuncDate endp

CFP_ROW               equ   0
CFP_COLUMN            equ   1
CFP_ROWS              equ   2
CFP_COLUMNS           equ   3

;ROW([cell]), COLUMN([cell]), ROWS(range), COLUMNS(range)
CalcFuncPlace proc uses xbx xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  mov xbx, pArgs
  .if dArgs == 0
    mov xsi, pSheet
    mov xsi, [xsi].$Obj(CalcSheet).pActive
    mov eax, [xsi].CALC_CELL.dKey
    mov ecx, eax
  .elseif [xbx].CALC_VALUE.dType != CVT_RANGE
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .else
    mov eax, [xbx].CALC_VALUE.dKeys[0]
    mov ecx, [xbx].CALC_VALUE.dKeys[4]
  .endif
  .if dID & 1
    and eax, CALC_COLS - 1
    and ecx, CALC_COLS - 1
  .else
    shr eax, CALC_COL_BITS
    shr ecx, CALC_COL_BITS
  .endif
  .if dID >= CFP_ROWS
    sub ecx, eax
    mov eax, ecx
  .endif
  inc eax
  mov esi, eax
  invoke CalcPutInt, xbx, esi
  ret
CalcFuncPlace endp

CFL_VLOOKUP           equ   0
CFL_MATCH             equ   1
CFL_INDEX             equ   2
CFL_HLOOKUP           equ   3

;VLOOKUP(value, range, column, [sorted = TRUE]), HLOOKUP(value, range, row, [sorted = TRUE]),
;MATCH(value, range, [sorted = 1]), INDEX(range, row, [column])
CalcFuncLookup proc uses xbx xdi xsi, pSheet:POINTER, pArgs:POINTER, dArgs:DWORD, dID:DWORD
  local sdRow:SDWORD, sdCol:SDWORD, dSorted:DWORD, dStep:DWORD, dCount:DWORD, dFound:DWORD
  local dIndex:DWORD, dKey:DWORD, Temp:CALC_VALUE, dRows:DWORD, dCols:DWORD

  mov xbx, pArgs
  mov xsi, pSheet
  lea xdi, [xbx + sizeof(CALC_VALUE)]                   ;-> Range
  .if dID == CFL_INDEX
    mov xdi, xbx
  .endif
  .if [xdi].CALC_VALUE.dType != CVT_RANGE
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif
  ;Cells can be passed as range because of CFF_RANGE
  m2z dIndex
  .while TRUE
    mov ecx, dIndex
    .break .if ecx >= dArgs
    imul ecx, ecx, sizeof(CALC_VALUE)
    add xcx, xbx
    .if xcx != xdi && [xcx].CALC_VALUE.dType == CVT_RANGE
      mov pArgs, xcx
      mov eax, [xcx].CALC_VALUE.dKeys[0]
      mov dKey, eax
      .if eax != [xcx].CALC_VALUE.dKeys[4]
        invoke CalcPutError, xbx, CVE_VALUE
        ret
      .endif
      invoke CalcGetCellValue, xsi, dKey, pArgs
      mov xcx, pArgs
      .if [xcx].CALC_VALUE.dType == CVT_ERROR
        mov esi, [xcx].CALC_VALUE.dCode
        invoke CalcPutError, xbx, esi
        ret
      .endif
    .endif
    inc dIndex
  .endw

  mov eax, [xdi].CALC_VALUE.dKeys[4]
  sub eax, [xdi].CALC_VALUE.dKeys[0]                    ;No borrow, both parts are not smaller
  mov ecx, eax
  shr eax, CALC_COL_BITS
  inc eax
  mov dRows, eax
  and ecx, CALC_COLS - 1
  inc ecx
  mov dCols, ecx

  .if dID == CFL_INDEX
    invoke CalcToInt, addr [xbx + sizeof(CALC_VALUE)], addr sdRow
    .if eax != FALSE
      mov sdCol, 1
      .if dArgs > 2
        invoke CalcToInt, addr [xbx + 2*sizeof(CALC_VALUE)], addr sdCol
      .elseif dRows == 1                                ;INDEX(row, n)
        m2m sdCol, sdRow, eax
        mov sdRow, 1
      .endif
    .endif
    .if eax == FALSE
      invoke CalcPutError, xbx, CVE_VALUE
      ret
    .endif
    mov eax, sdRow
    mov ecx, sdCol
    dec eax
    dec ecx
    .if eax >= dRows || ecx >= dCols
      invoke CalcPutError, xbx, CVE_REF
      ret
    .endif
    shl eax, CALC_COL_BITS
    add eax, ecx
    add eax, [xbx].CALC_VALUE.dKeys[0]
    mov dKey, eax
    invoke CalcGetCellValue, xsi, dKey, xbx
    ret
  .endif

  ;Search in the first column or, HLOOKUP and MATCH in a single row, in the first row
  mov dSorted, TRUE
  mov sdCol, 1
  mov eax, TRUE
  .if dID == CFL_VLOOKUP || dID == CFL_HLOOKUP
    invoke CalcToInt, addr [xdi + sizeof(CALC_VALUE)], addr sdCol
    .if eax != FALSE && dArgs > 3
      invoke CalcToBool, addr [xdi + 2*sizeof(CALC_VALUE)], addr dSorted
    .endif
  .elseif dArgs > 2
    invoke CalcToBool, addr [xdi + sizeof(CALC_VALUE)], addr dSorted
  .endif
  .if eax == FALSE
    invoke CalcPutError, xbx, CVE_VALUE
    ret
  .endif
  mov eax, sdCol                                        ;HLOOKUP: row
  dec eax
  mov ecx, dCols
  .if dID == CFL_HLOOKUP
    mov ecx, dRows
  .endif
  .if eax >= ecx
    invoke CalcPutError, xbx, CVE_REF
    ret
  .endif
  mov dStep, CALC_COLS
  m2m dCount, dRows, eax
  .if dID == CFL_HLOOKUP || (dID == CFL_MATCH && dRows == 1)
    mov dStep, 1
    m2m dCount, dCols, eax
  .endif
  mov dFound, -1
  m2z dIndex
  m2m dKey, [xdi].CALC_VALUE.dKeys[0], eax
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    invoke CalcFind, addr [xsi].$Obj(CalcSheet).Map, dKey
    .if xax != NULL
      mov ecx, [xax].CALC_VALUE.dType
      .if ecx == [xbx].CALC_VALUE.dType
        mov pArgs, xax
        invoke CalcCompare, pArgs, xbx
        .if eax == 0
          m2m dFound, dIndex, ecx
          .break .if dSorted == FALSE
        .elseif dSorted != FALSE
          .break .if SDWORD ptr eax > 0
          m2m dFound, dIndex, ecx
        .endif
      .endif
    .endif
    inc dIndex
    mov eax, dStep
    add dKey, eax
  .endw
  .if dFound == -1
    invoke CalcPutError, xbx, CVE_NA
  .elseif dID == CFL_MATCH
    inc dFound
    invoke CalcPutInt, xbx, dFound
  .else
    invoke CalcFree, xbx
    mov eax, dFound
    mov ecx, sdCol
    dec ecx
    .if dID == CFL_HLOOKUP
      xchg eax, ecx
    .endif
    shl eax, CALC_COL_BITS
    add eax, ecx
    add eax, [xdi].CALC_VALUE.dKeys[0]
    mov dKey, eax
    invoke CalcGetCellValue, xsi, dKey, xbx
  .endif
  ret
CalcFuncLookup endp

;Name, procedure, dID, smallest and largest number of arguments, CFF_xxx
CalcFunc macro Name:req, Proc:req, ID:req, Min:req, Max:req, Flags:req
  ifidn <Proc>, <NULL>
    CALC_FUNC {$OfsCStr("&Name"), NULL, ID, Min, Max, Flags}
  else
    CALC_FUNC {$OfsCStr("&Name"), offset Proc, ID, Min, Max, Flags}
  endif
endm

.data
align 8
CalcFunctions label CALC_FUNC
  CalcFunc ABS,        CalcMathAbs,     0,              1, 1,   CFF_MATH
  CalcFunc ACOS,       CalcMathAcos,    0,              1, 1,   CFF_MATH
  CalcFunc AND,        CalcFuncLogic,   FALSE,          1, 255, CFF_RANGE
  CalcFunc ASIN,       CalcMathAsin,    0,              1, 1,   CFF_MATH
  CalcFunc ATAN,       CalcMathAtan,    0,              1, 1,   CFF_MATH
  CalcFunc ATAN2,      CalcFuncNumber,  CFN_ATAN2,      2, 2,   0
  CalcFunc AVERAGE,    CalcFuncAgg,     CFA_AVERAGE,    1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc AVERAGEIF,  CalcFuncAggIf,   CFA_AVERAGE,    2, 3,   CFF_RANGE
  CalcFunc AVERAGEIFS, CalcFuncAggIf,   CFA_AVERAGE or CFA_IFS,3, 63,  CFF_RANGE
  CalcFunc CHOOSE,     CalcFuncChoose,  0,              2, 255, 0
  CalcFunc COLUMN,     CalcFuncPlace,   CFP_COLUMN,     0, 1,   CFF_RANGE
  CalcFunc COLUMNS,    CalcFuncPlace,   CFP_COLUMNS,    1, 1,   CFF_RANGE
  CalcFunc COS,        CalcMathCos,     0,              1, 1,   CFF_MATH
  CalcFunc COUNT,      CalcFuncAgg,     CFA_COUNT,      1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc COUNTA,     CalcFuncAgg,     CFA_COUNTA,     1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc COUNTBLANK, CalcFuncAgg,     CFA_COUNTBLANK, 1, 1,   CFF_RANGE or CFF_ERRORS
  CalcFunc COUNTIF,    CalcFuncAggIf,   CFA_COUNT,      2, 2,   CFF_RANGE
  CalcFunc COUNTIFS,   CalcFuncAggIf,   CFA_COUNT or CFA_IFS,2, 62,  CFF_RANGE
  CalcFunc DATE,       CalcFuncDate,    CFD_DATE,       3, 3,   0
  CalcFunc DAY,        CalcFuncDate,    CFD_DAY,        1, 1,   0
  CalcFunc DEGREES,    CalcMathDegrees, 0,              1, 1,   CFF_MATH
  CalcFunc EXACT,      CalcFuncText,    CFT_EXACT,      2, 2,   0
  CalcFunc EXP,        CalcMathExp,     0,              1, 1,   CFF_MATH
  CalcFunc FALSE,      CalcFuncNumber,  CFN_FALSE,      0, 0,   0
  CalcFunc FIND,       CalcFuncText,    CFT_FIND,       2, 3,   0
  CalcFunc FIXED,      CalcFuncText,    CFT_FIXED,      1, 2,   0
  CalcFunc HLOOKUP,    CalcFuncLookup,  CFL_HLOOKUP,    3, 4,   CFF_RANGE
  CalcFunc HOUR,       CalcFuncDate,    CFD_HOUR,       1, 1,   0
  CalcFunc IF,         NULL,            0,              2, 3,   CFF_IF
  CalcFunc IFERROR,    NULL,            0,              2, 2,   CFF_IFERROR
  CalcFunc INDEX,      CalcFuncLookup,  CFL_INDEX,      2, 3,   CFF_RANGE
  CalcFunc INT,        CalcMathInt,     0,              1, 1,   CFF_MATH
  CalcFunc ISBLANK,    CalcFuncIs,      CVT_EMPTY,      1, 1,   CFF_ERRORS
  CalcFunc ISERROR,    CalcFuncIs,      CVT_ERROR,      1, 1,   CFF_ERRORS
  CalcFunc ISLOGICAL,  CalcFuncIs,      CVT_BOOL,       1, 1,   CFF_ERRORS
  CalcFunc ISNUMBER,   CalcFuncIs,      CVT_NUMBER,     1, 1,   CFF_ERRORS
  CalcFunc ISTEXT,     CalcFuncIs,      CVT_TEXT,       1, 1,   CFF_ERRORS
  CalcFunc LEFT,       CalcFuncText,    CFT_LEFT,       1, 2,   0
  CalcFunc LEN,        CalcFuncText,    CFT_LEN,        1, 1,   0
  CalcFunc LN,         CalcMathLn,      0,              1, 1,   CFF_MATH
  CalcFunc LOG,        CalcFuncNumber,  CFN_LOG,        1, 2,   0
  CalcFunc LOG10,      CalcMathLog10,   0,              1, 1,   CFF_MATH
  CalcFunc LOWER,      CalcFuncText,    CFT_LOWER,      1, 1,   0
  CalcFunc MATCH,      CalcFuncLookup,  CFL_MATCH,      2, 3,   CFF_RANGE
  CalcFunc MAX,        CalcFuncAgg,     CFA_MAX,        1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc MEDIAN,     CalcFuncMedian,  0,              1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc MID,        CalcFuncText,    CFT_MID,        3, 3,   0
  CalcFunc MIN,        CalcFuncAgg,     CFA_MIN,        1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc MINUTE,     CalcFuncDate,    CFD_MINUTE,     1, 1,   0
  CalcFunc MOD,        CalcFuncNumber,  CFN_MOD,        2, 2,   0
  CalcFunc MONTH,      CalcFuncDate,    CFD_MONTH,      1, 1,   0
  CalcFunc NA,         CalcFuncNumber,  CFN_NA,         0, 0,   0
  CalcFunc NOT,        CalcFuncNumber,  CFN_NOT,        1, 1,   0
  CalcFunc NOW,        CalcFuncDate,    CFD_NOW,        0, 0,   CFF_VOLATILE
  CalcFunc OR,         CalcFuncLogic,   TRUE,           1, 255, CFF_RANGE
  CalcFunc PI,         CalcFuncNumber,  CFN_PI,         0, 0,   0
  CalcFunc PMT,        CalcFuncPayment, 0,              3, 5,   0
  CalcFunc POWER,      CalcFuncNumber,  CFN_POWER,      2, 2,   0
  CalcFunc PRODUCT,    CalcFuncAgg,     CFA_PRODUCT,    1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc RADIANS,    CalcMathRadians, 0,              1, 1,   CFF_MATH
  CalcFunc REPT,       CalcFuncText,    CFT_REPT,       2, 2,   0
  CalcFunc RIGHT,      CalcFuncText,    CFT_RIGHT,      1, 2,   0
  CalcFunc ROUND,      CalcFuncNumber,  CFN_ROUND,      1, 2,   0
  CalcFunc ROUNDDOWN,  CalcFuncNumber,  CFN_TRUNC,      1, 2,   0
  CalcFunc ROUNDUP,    CalcFuncNumber,  CFN_ROUNDUP,    1, 2,   0
  CalcFunc ROW,        CalcFuncPlace,   CFP_ROW,        0, 1,   CFF_RANGE
  CalcFunc ROWS,       CalcFuncPlace,   CFP_ROWS,       1, 1,   CFF_RANGE
  CalcFunc SECOND,     CalcFuncDate,    CFD_SECOND,     1, 1,   0
  CalcFunc SIGN,       CalcMathSign,    0,              1, 1,   CFF_MATH
  CalcFunc SIN,        CalcMathSin,     0,              1, 1,   CFF_MATH
  CalcFunc SQRT,       CalcMathSqrt,    0,              1, 1,   CFF_MATH
  CalcFunc STDEV,      CalcFuncAgg,     CFA_STDEV,      1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc SUBSTITUTE, CalcFuncText,    CFT_SUBSTITUTE, 3, 4,   0
  CalcFunc SUM,        CalcFuncAgg,     CFA_SUM,        1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc SUMIF,      CalcFuncAggIf,   CFA_SUM,        2, 3,   CFF_RANGE
  CalcFunc SUMIFS,     CalcFuncAggIf,   CFA_SUM or CFA_IFS,3, 63,  CFF_RANGE
  CalcFunc TAN,        CalcMathTan,     0,              1, 1,   CFF_MATH
  CalcFunc TEXT,       CalcFuncFormat,  0,              2, 2,   0
  CalcFunc TIME,       CalcFuncDate,    CFD_TIME,       3, 3,   0
  CalcFunc TODAY,      CalcFuncDate,    CFD_TODAY,      0, 0,   CFF_VOLATILE
  CalcFunc TRIM,       CalcFuncText,    CFT_TRIM,       1, 1,   0
  CalcFunc TRUE,       CalcFuncNumber,  CFN_TRUE,       0, 0,   0
  CalcFunc TRUNC,      CalcFuncNumber,  CFN_TRUNC,      1, 2,   0
  CalcFunc UPPER,      CalcFuncText,    CFT_UPPER,      1, 1,   0
  CalcFunc VALUE,      CalcFuncText,    CFT_VALUE,      1, 1,   0
  CalcFunc VAR,        CalcFuncAgg,     CFA_VAR,        1, 255, CFF_RANGE or CFF_ERRORS
  CalcFunc VLOOKUP,    CalcFuncLookup,  CFL_VLOOKUP,    3, 4,   CFF_RANGE
  CalcFunc WEEKDAY,    CalcFuncDate,    CFD_WEEKDAY,    1, 1,   0
  CalcFunc YEAR,       CalcFuncDate,    CFD_YEAR,       1, 1,   0
  CALC_FUNC {NULL, NULL, 0, 0, 0, 0}


.code

; ==================================================================================================
;  Calculation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcEval
; Purpose:    Calculate the formula of a cell.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: -> CALC_CELL.
; Return:     Nothing.

CalcEval proc uses xbx xdi xsi, pSheet:POINTER, pCell:POINTER
  local pSource:POINTER, dArgs:DWORD, dValue:DWORD, pFunc:POINTER, pName:POINTER

  mov xbx, pSheet
  m2m [xbx].$Obj(CalcSheet).pActive, pCell, xax
  mov xax, pCell
  mov xsi, [xax].CALC_CELL.pCode                        ;xsi -> operation
  m2m pSource, [xax].CALC_CELL.pText, xcx
  mov xdi, [xbx].$Obj(CalcSheet).pStack                 ;xdi -> free place of the stack

  .while TRUE
    mov eax, [xsi].CALC_TOKEN.dOp
    .break .if eax == CTK_END

    .if eax == CTK_CELL
      invoke CalcGetCellValue, xbx, [xsi].CALC_TOKEN.dKeys[0], xdi
      add xdi, sizeof(CALC_VALUE)

    .elseif eax <= CTK_RANGE
      m2z [xdi].CALC_VALUE.dFlags
      .if eax == CTK_TEXT
        ;Copy it, "" becomes "
        mov eax, [xsi].CALC_TOKEN.dLen
        sub eax, 2
        mov dValue, eax
        mov eax, [xsi].CALC_TOKEN.dPos
        mov xcx, pSource
        lea xcx, [xcx + sizeof(CHR)*xax + sizeof(CHR)]
        m2z [xdi].CALC_VALUE.dType
        mov pName, xcx
        invoke StrCNew, pName, dValue
        mov pName, xax
        .if xax != NULL
          mov xcx, xax
          .while CHR ptr [xcx] != 0
            movzx edx, CHR ptr [xcx]
            mov CHR ptr [xax], $SubReg(edx, sizeof(CHR))
            .if edx == '"'
              add xcx, sizeof(CHR)
            .endif
            add xcx, sizeof(CHR)
            add xax, sizeof(CHR)
          .endw
          mov CHR ptr [xax], 0
        .endif
        invoke CalcPutText, xdi, pName
      .else
        mov ecx, CVT_NUMBER
        .if eax == CTK_BOOL
          mov ecx, CVT_BOOL
        .elseif eax == CTK_ERROR
          mov ecx, CVT_ERROR
        .elseif eax == CTK_RANGE
          mov ecx, CVT_RANGE
        .endif
        mov [xdi].CALC_VALUE.dType, ecx
        m2m [xdi].CALC_VALUE.dKeys[0], [xsi].CALC_TOKEN.dKeys[0], ecx
        m2m [xdi].CALC_VALUE.dKeys[4], [xsi].CALC_TOKEN.dKeys[4], ecx
      .endif
      add xdi, sizeof(CALC_VALUE)

    .elseif eax == CTK_NEG || eax == CTK_PERCENT
      invoke CalcToNumber, addr [xdi - sizeof(CALC_VALUE)]
      .if eax != FALSE
        fld [xdi - sizeof(CALC_VALUE)].CALC_VALUE.r8Number
        .if [xsi].CALC_TOKEN.dOp == CTK_NEG
          ftst
          fnstsw ax
          sahf
          .if !ZERO?
            fchs
          .endif
        .else
          fdiv r8CalcHundred
        .endif
        fstp [xdi - sizeof(CALC_VALUE)].CALC_VALUE.r8Number
      .endif

    .elseif eax <= CTK_POW
      sub xdi, sizeof(CALC_VALUE)
      mov pName, xdi                                    ;-> Second value
      sub xdi, sizeof(CALC_VALUE)                       ;-> First value
      assume xdi:ptr CALC_VALUE
      .if [xdi].dType == CVT_ERROR
      .elseif [xdi + sizeof(CALC_VALUE)].CALC_VALUE.dType == CVT_ERROR
        mov eax, [xdi + sizeof(CALC_VALUE)].CALC_VALUE.dCode
        mov dValue, eax
        invoke CalcPutError, xdi, dValue
      .elseif [xsi].CALC_TOKEN.dOp <= CTK_GE
        .if [xdi].dType == CVT_RANGE || [xdi + sizeof(CALC_VALUE)].CALC_VALUE.dType == CVT_RANGE
          invoke CalcPutError, xdi, CVE_VALUE
        .else
          invoke CalcCompare, xdi, pName
          mov dValue, eax
          invoke CalcTest, [xsi].CALC_TOKEN.dOp, dValue
          mov dValue, eax
          invoke CalcPutBool, xdi, dValue
        .endif
      .elseif [xsi].CALC_TOKEN.dOp == CTK_CONCAT
        invoke CalcToText, xdi
        .if eax != FALSE
          invoke CalcToText, pName
          .if eax == FALSE
            invoke CalcPutError, xdi, CVE_VALUE
          .else
            invoke StrLength, [xdi].pText
            mov dValue, eax
            invoke StrLength, [xdi + sizeof(CALC_VALUE)].CALC_VALUE.pText
            add eax, dValue
            mov dValue, eax
            invoke StrAlloc, dValue
            mov pFunc, xax
            .if xax != NULL
              invoke StrCopy, pFunc, [xdi].pText
              invoke StrCat, pFunc, [xdi + sizeof(CALC_VALUE)].CALC_VALUE.pText
            .endif
            invoke CalcPutText, xdi, pFunc
          .endif
        .endif
      .else
        invoke CalcToNumber, xdi
        .if eax != FALSE
          invoke CalcToNumber, pName
          .if eax == FALSE
            invoke CalcPutError, xdi, CVE_VALUE
          .else
            mov eax, [xsi].CALC_TOKEN.dOp
            .if eax == CTK_POW
              invoke CalcPower, xdi, pName
            .else
              fld [xdi].r8Number
              fld [xdi + sizeof(CALC_VALUE)].CALC_VALUE.r8Number
              .if eax == CTK_ADD
                faddp st(1), st(0)
              .elseif eax == CTK_SUB
                fsubp st(1), st(0)
              .elseif eax == CTK_MUL
                fmulp st(1), st(0)
              .else
                ftst
                fnstsw ax
                sahf
                .if ZERO?
                  fstp st(0)
                  fstp st(0)
                  invoke CalcPutError, xdi, CVE_DIV0
                  jmp @@Binary
                .endif
                fdivp st(1), st(0)
              .endif
              invoke CalcPutSt0, xdi
            .endif
          .endif
        .endif
      .endif
@@Binary:
      add xdi, sizeof(CALC_VALUE)
      assume xdi:nothing
      invoke CalcFree, xdi

    .elseif eax == CTK_IF
      sub xdi, sizeof(CALC_VALUE)
      invoke CalcToBool, xdi, addr dValue
      .if eax == FALSE                                  ;The error is the result
        add xdi, sizeof(CALC_VALUE)
        mov eax, [xsi].CALC_TOKEN.dKeys[4]
        jmp @@Jump
      .endif
      invoke CalcFree, xdi
      .if dValue == FALSE
        mov eax, [xsi].CALC_TOKEN.dKeys[0]
        jmp @@Jump
      .endif

    .elseif eax == CTK_IFERROR
      mov eax, [xsi].CALC_TOKEN.dKeys[0]
      cmp [xdi - sizeof(CALC_VALUE)].CALC_VALUE.dType, CVT_ERROR
      jne @@Jump
      sub xdi, sizeof(CALC_VALUE)

    .elseif eax == CTK_JUMP
      mov eax, [xsi].CALC_TOKEN.dKeys[0]
@@Jump:
      imul eax, eax, sizeof(CALC_TOKEN)
      mov xcx, pCell
      add xax, [xcx].CALC_CELL.pCode
      mov xsi, xax
      .continue

    .else                                               ;CTK_FUNC
      m2z [xdi].CALC_VALUE.dType                        ;Function without arguments
      m2z [xdi].CALC_VALUE.dFlags
      mov eax, [xsi].CALC_TOKEN.dArg
      mov dArgs, eax
      imul eax, eax, sizeof(CALC_VALUE)
      sub xdi, xax                                      ;-> First argument
      m2m pFunc, [xsi].CALC_TOKEN.pFunc, xax
      mov xcx, pFunc
      movzx eax, [xcx].CALC_FUNC.wFlags
      mov dValue, eax
      .if !(eax & CFF_ERRORS)
        mov ecx, dArgs
        mov xdx, xdi
        .while ecx != 0
          .if [xdx].CALC_VALUE.dType == CVT_ERROR
            .if xdx != xdi
              m2m dValue, [xdx].CALC_VALUE.dCode, eax
              invoke CalcPutError, xdi, dValue
            .endif
            jmp @@Called
          .endif
          add xdx, sizeof(CALC_VALUE)
          dec ecx
        .endw
      .endif
      .if dValue & CFF_MATH
        invoke CalcToNumber, xdi
        .if eax != FALSE
          fld [xdi].CALC_VALUE.r8Number
          mov xcx, pFunc
          invoke PCalcMathProc ptr [xcx].CALC_FUNC.pProc
          .if eax == FALSE
            fstp st(0)
            invoke CalcPutError, xdi, CVE_NUM
          .else
            invoke CalcPutSt0, xdi
          .endif
        .endif
      .else
        mov xcx, pFunc
        m2m dValue, [xcx].CALC_FUNC.dID, eax
        m2m pName, [xcx].CALC_FUNC.pProc, xax
        invoke PCalcFuncProc ptr pName, xbx, xdi, dArgs, dValue
      .endif
@@Called:
      add xdi, sizeof(CALC_VALUE)
      .if dArgs > 1
        mov pName, xdi
        .while dArgs > 1
          invoke CalcFree, xdi
          add xdi, sizeof(CALC_VALUE)
          dec dArgs
        .endw
        mov xdi, pName
      .endif
    .endif
    add xsi, sizeof(CALC_TOKEN)
  .endw

  ;The result
  mov xdi, [xbx].$Obj(CalcSheet).pStack
  .if [xdi].CALC_VALUE.dType == CVT_EMPTY
    invoke CalcPutInt, xdi, 0                           ;Like other spreadsheets: =A1 of an empty cell
  .elseif [xdi].CALC_VALUE.dType == CVT_RANGE
    invoke CalcPutError, xdi, CVE_VALUE
  .elseif [xdi].CALC_VALUE.dType == CVT_TEXT && !([xdi].CALC_VALUE.dFlags & CVF_OWNED)
    invoke StrNew, [xdi].CALC_VALUE.pText
    mov pName, xax
    invoke CalcPutText, xdi, pName
  .endif
  mov xbx, pCell
  invoke CalcFree, xbx
  invoke MemClone, xbx, xdi, sizeof(CALC_VALUE)
  m2z [xdi].CALC_VALUE.dType
  m2z [xdi].CALC_VALUE.dFlags
  ret
CalcEval endp

; ==================================================================================================
;  Cells and their connections
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcListAdd, CalcListRemove, CalcListTop
; Purpose:    Add a cell at the end of the dirty list, remove it or move it to the start.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: -> CALC_CELL.
; Return:     Nothing.

CalcListAdd proc uses xbx, pSheet:POINTER, pCell:POINTER
  mov xbx, pSheet
  mov xcx, pCell
  .if !([xcx].CALC_CELL.dFlags & CCF_DIRTY)
    or [xcx].CALC_CELL.dFlags, CCF_DIRTY
    mov xax, [xbx].$Obj(CalcSheet).pLast
    mov [xcx].CALC_CELL.pPrev, xax
    m2z [xcx].CALC_CELL.pNext
    .if xax == NULL
      mov [xbx].$Obj(CalcSheet).pFirst, xcx
    .else
      mov [xax].CALC_CELL.pNext, xcx
    .endif
    mov [xbx].$Obj(CalcSheet).pLast, xcx
  .endif
  ret
CalcListAdd endp

CalcListRemove proc uses xbx, pSheet:POINTER, pCell:POINTER
  mov xbx, pSheet
  mov xcx, pCell
  .if [xcx].CALC_CELL.dFlags & CCF_DIRTY
    and [xcx].CALC_CELL.dFlags, not (CCF_DIRTY or CCF_OPEN or CCF_CYCLE)
    mov xax, [xcx].CALC_CELL.pPrev
    mov xdx, [xcx].CALC_CELL.pNext
    .if xax == NULL
      mov [xbx].$Obj(CalcSheet).pFirst, xdx
    .else
      mov [xax].CALC_CELL.pNext, xdx
    .endif
    .if xdx == NULL
      mov [xbx].$Obj(CalcSheet).pLast, xax
    .else
      mov [xdx].CALC_CELL.pPrev, xax
    .endif
    m2z [xcx].CALC_CELL.pPrev
    m2z [xcx].CALC_CELL.pNext
  .endif
  ret
CalcListRemove endp

CalcListTop proc uses xbx xdi, pSheet:POINTER, pCell:POINTER
  mov xbx, pSheet
  mov xdi, pCell
  .if [xbx].$Obj(CalcSheet).pFirst != xdi
    invoke CalcListRemove, xbx, xdi
    or [xdi].CALC_CELL.dFlags, CCF_DIRTY
    mov xax, [xbx].$Obj(CalcSheet).pFirst
    mov [xdi].CALC_CELL.pNext, xax
    mov [xbx].$Obj(CalcSheet).pFirst, xdi
    .if xax == NULL
      mov [xbx].$Obj(CalcSheet).pLast, xdi
    .else
      mov [xax].CALC_CELL.pPrev, xdi
    .endif
  .endif
  ret
CalcListTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcMakeCell
; Purpose:    Get a cell. A new one is empty.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: Key.
; Return:     xax -> CALC_CELL or NULL (out of memory).

CalcMakeCell proc uses xbx xsi, pSheet:POINTER, dKey:DWORD
  mov xsi, pSheet
  invoke CalcFind, addr [xsi].$Obj(CalcSheet).Map, dKey
  .if xax == NULL
    MemAlloc sizeof(CALC_CELL), MEM_INIT_ZERO
    .if xax != NULL
      mov xbx, xax
      m2m [xbx].CALC_CELL.dKey, dKey, ecx
      OCall [xsi].$Obj(CalcSheet).Map::CalcMap.Insert, xbx
      mov xax, xbx
    .endif
  .endif
  ret
CalcMakeCell endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcPrune
; Purpose:    Remove a cell that has no text and no format and isn't used by a formula.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: -> CALC_CELL.
; Return:     Nothing.

CalcPrune proc uses xbx xsi, pSheet:POINTER, pCell:POINTER
  mov xsi, pSheet
  mov xbx, pCell
  .if [xbx].CALC_CELL.pText == NULL && [xbx].CALC_CELL.pUsers == NULL && \
      [xbx].CALC_CELL.dFormat == 0 && !([xbx].CALC_CELL.dFlags & CCF_DIRTY)
    mov ebx, [xbx].CALC_CELL.dKey                       ;The key is passed as pointer
    OCall [xsi].$Obj(CalcSheet).Map::CalcMap.Dispose, xbx
  .endif
  ret
CalcPrune endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcLinkAll
; Purpose:    Connect a formula with the cells and ranges that it uses.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: -> CALC_CELL.
; Return:     eax = FALSE if out of memory.

CalcLinkAll proc uses xbx xdi xsi, pSheet:POINTER, pCell:POINTER
  local pSource:POINTER

  mov xbx, pCell
  mov xsi, [xbx].CALC_CELL.pCode
  .while [xsi].CALC_TOKEN.dOp != CTK_END
    .if [xsi].CALC_TOKEN.dOp == CTK_CELL || [xsi].CALC_TOKEN.dOp == CTK_RANGE
      m2z pSource
      mov eax, [xsi].CALC_TOKEN.dKeys[0]
      .if [xsi].CALC_TOKEN.dOp == CTK_CELL || eax == [xsi].CALC_TOKEN.dKeys[4]
        invoke CalcMakeCell, pSheet, [xsi].CALC_TOKEN.dKeys[0]
        mov pSource, xax
        .if xax == NULL
          ret
        .endif
      .endif
      MemAlloc sizeof(CALC_LINK), MEM_INIT_ZERO
      .if xax == NULL
        ret
      .endif
      mov xdi, xax
      assume xdi:ptr CALC_LINK
      mov [xdi].pUser, xbx
      m2m [xdi].dKey1, [xsi].CALC_TOKEN.dKeys[0], ecx
      m2m [xdi].dKey2, [xsi].CALC_TOKEN.dKeys[4], ecx
      m2m [xdi].pNextLink, [xbx].CALC_CELL.pLinks, xcx
      mov [xbx].CALC_CELL.pLinks, xdi
      mov xcx, pSource
      mov [xdi].pSource, xcx
      .if xcx != NULL
        lea xdx, [xcx].CALC_CELL.pUsers                 ;xdx -> start of the list
      .else
        mov xdx, pSheet
        lea xdx, [xdx].$Obj(CalcSheet).pRanges
      .endif
      mov xax, [xdx]
      mov [xdi].pNextUser, xax
      .if xax != NULL
        mov [xax].CALC_LINK.pPrevUser, xdi
      .endif
      mov [xdx], xdi
      assume xdi:nothing
    .endif
    add xsi, sizeof(CALC_TOKEN)
  .endw
  mov eax, TRUE
  ret
CalcLinkAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcUnlink
; Purpose:    Remove the connections of a formula. Cells that nobody needs now are removed.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: -> CALC_CELL.
; Return:     Nothing.

CalcUnlink proc uses xbx xdi xsi, pSheet:POINTER, pCell:POINTER
  mov xsi, pSheet
  mov xbx, pCell
  .while TRUE
    mov xdi, [xbx].CALC_CELL.pLinks
    .break .if xdi == NULL
    assume xdi:ptr CALC_LINK
    m2m [xbx].CALC_CELL.pLinks, [xdi].pNextLink, xax
    mov xax, [xdi].pPrevUser
    mov xcx, [xdi].pNextUser
    mov xdx, [xdi].pSource
    .if xax != NULL
      mov [xax].CALC_LINK.pNextUser, xcx
    .elseif xdx != NULL
      mov [xdx].CALC_CELL.pUsers, xcx
    .else
      mov [xsi].$Obj(CalcSheet).pRanges, xcx
    .endif
    .if xcx != NULL
      mov [xcx].CALC_LINK.pPrevUser, xax
    .endif
    .if xdx != NULL && xdx != xbx
      invoke CalcPrune, xsi, xdx
    .endif
    assume xdi:nothing
    MemFree xdi
  .endw
  ret
CalcUnlink endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcOpen
; Purpose:    A formula needs another cell first. If that one waits itself, this is a cycle.
; Arguments:  Arg1: -> CalcSheet.
;             Arg2: -> CALC_CELL that is calculated.
;             Arg3: -> CALC_CELL that it uses.
; Return:     Nothing.

CalcOpen proc uses xbx, pSheet:POINTER, pCell:POINTER, pSource:POINTER
  mov xbx, pSource
  .if [xbx].CALC_CELL.dFlags & CCF_OPEN
    ;All waiting cells between them belong to the cycle
    mov xcx, pCell
    .while xcx != NULL
      .if [xcx].CALC_CELL.dFlags & CCF_OPEN
        or [xcx].CALC_CELL.dFlags, CCF_CYCLE
      .endif
      .break .if xcx == xbx
      mov xcx, [xcx].CALC_CELL.pNext
    .endw
  .elseif [xbx].CALC_CELL.pCode != NULL
    invoke CalcListTop, pSheet, xbx
  .endif
  ret
CalcOpen endp

; ==================================================================================================
;  CalcMap implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CalcMap.Delete
; Purpose:    Remove a cell from the map.
; Arguments:  Arg1: Key.
; Return:     xax -> CALC_CELL or NULL.

Method CalcMap.Delete, uses xbx xsi, pKey:POINTER
  SetObject xsi
  OCall xsi.Hash, pKey
  mov ecx, eax
  mov ebx, [xsi].dMask
  mov xsi, [xsi].pBuckets
  mov xdx, pKey
  .while TRUE
    and ecx, ebx
    mov xax, POINTER ptr [xsi + sizeof(POINTER)*xcx]
    .if xax == HMP_BUCKET_EMPTY
      ExitMethod
    .endif
    .if xax != HMP_BUCKET_TOMBSTONE
      .break .if [xax].CALC_CELL.dKey == edx
    .endif
    inc ecx
  .endw
  mov POINTER ptr [xsi + sizeof(POINTER)*xcx], HMP_BUCKET_TOMBSTONE
  SetObject xsi
  dec [xsi].dBucketsUsed
  inc [xsi].dTombstones
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcMap.DestroyItem
; Purpose:    Release a cell. The connections to it must be removed before.
; Arguments:  Arg1: -> CALC_CELL.
; Return:     Nothing.

Method CalcMap.DestroyItem, uses xbx, pItem:POINTER
  mov xbx, pItem
  invoke CalcFree, xbx
  .if [xbx].CALC_CELL.pText != NULL
    invoke StrDispose, [xbx].CALC_CELL.pText
  .endif
  .if [xbx].CALC_CELL.pCode != NULL
    MemFree [xbx].CALC_CELL.pCode
  .endif
  MemFree xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcMap.GetItemKey
; Purpose:    Return the key of a cell.
; Arguments:  Arg1: -> CALC_CELL.
; Return:     xax = Key.

Method CalcMap.GetItemKey,, pItem:POINTER
  mov xcx, pItem
  mov eax, [xcx].CALC_CELL.dKey
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcMap.Hash
; Purpose:    Compute the hash value of a key.
; Arguments:  Arg1: Key.
; Return:     xax = Hash.

Method CalcMap.Hash,, pKey:POINTER
  mov xax, pKey
  imul ecx, eax, 9E3779B1h                              ;Same as in CalcFind
  mov eax, ecx
  shr eax, 15
  xor eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcMap.OnCollision
; Purpose:    Search the next free bucket.
; Arguments:  Arg1: Hash value.
; Return:     eax = Index of the bucket.

Method CalcMap.OnCollision, uses xsi, xHash:XWORD
  mov xax, xHash
  SetObject xsi
  mov ecx, [xsi].dMask
  mov xdx, [xsi].pBuckets
  .repeat
    inc eax
    and eax, ecx
  .until POINTER ptr [xdx + sizeof(POINTER)*xax] == HMP_BUCKET_EMPTY || \
         POINTER ptr [xdx + sizeof(POINTER)*xax] == HMP_BUCKET_TOMBSTONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcMap.Search
; Purpose:    Search a cell.
; Arguments:  Arg1: Key.
; Return:     xax -> CALC_CELL or NULL.

Method CalcMap.Search, uses xsi, pKey:POINTER
  mov xax, pKey
  SetObject xsi
  invoke CalcFind, xsi, eax
MethodEnd


; ==================================================================================================
;  CalcSheet implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.BeginUpdate
; Purpose:    Don't calculate until EndUpdate. Calls can be nested.
; Arguments:  None.
; Return:     Nothing.

Method CalcSheet.BeginUpdate
  SetObject xcx
  inc [xcx].dLock
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.CellChanged
; Purpose:    A cell was changed or calculated again. For descendants.
; Arguments:  Arg1: -> CALC_CELL, type CVT_EMPTY and pText = NULL if it was cleared.
; Return:     Nothing.

Method CalcSheet.CellChanged,, pCell:PCALC_CELL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.Clear
; Purpose:    Remove all cells. CellChanged isn't called.
; Arguments:  None.
; Return:     Nothing.

Method CalcSheet.Clear, uses xbx xdi xsi
  local pNext:POINTER

  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Map.dBucketCount                   ;Release all connections
    mov xax, [xsi].Map.pBuckets
    mov xax, POINTER ptr [xax + sizeof(POINTER)*xbx]
    .if xax != HMP_BUCKET_EMPTY && xax != HMP_BUCKET_TOMBSTONE
      mov xdi, [xax].CALC_CELL.pLinks
      .while xdi != NULL
        m2m pNext, [xdi].CALC_LINK.pNextLink, xax
        MemFree xdi
        mov xdi, pNext
      .endw
    .endif
    inc ebx
  .endw
  OCall [xsi].Map::CalcMap.DisposeAll
  m2z [xsi].pRanges
  m2z [xsi].pFirst
  m2z [xsi].pLast
  m2z [xsi].dVolatile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.CopyCell
; Purpose:    Copy a cell. References without $ move with it.
; Arguments:  Arg1: Row of the source.
;             Arg2: Column of the source.
;             Arg3: Row of the destination.
;             Arg4: Column of the destination.
; Return:     eax = CALC_OK or CALC_ERR_xxx.

Method CalcSheet.CopyCell, uses xbx xsi, dRow:DWORD, dCol:DWORD, dNewRow:DWORD, dNewCol:DWORD
  local sdRows:SDWORD, sdCols:SDWORD, pNew:POINTER

  SetObject xsi
  mov eax, dNewRow
  sub eax, dRow
  mov sdRows, eax
  mov eax, dNewCol
  sub eax, dCol
  mov sdCols, eax
  OCall xsi.GetSource, dRow, dCol
  mov pNew, xax
  OCall xsi.MoveFormula, pNew, sdRows, sdCols
  mov pNew, xax
  .if xax == NULL
    mov eax, CALC_ERR_MEMORY
  .else
    OCall xsi.SetCell, dNewRow, dNewCol, pNew
    mov ebx, eax
    .if ebx == CALC_OK
      OCall xsi.GetFormat, dRow, dCol
      mov sdRows, eax
      OCall xsi.SetFormat, dNewRow, dNewCol, sdRows
    .endif
    invoke StrDispose, pNew
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.DeleteCols, DeleteRows, InsertCols, InsertRows
; Purpose:    Delete or insert columns or rows. The references of all formulas are adapted.
; Arguments:  Arg1: First one.
;             Arg2: Number.
; Return:     eax = CALC_OK or CALC_ERR_xxx.

Method CalcSheet.DeleteCols, uses xsi, dFirst:DWORD, dNumber:DWORD
  SetObject xsi
  neg dNumber
  OCall xsi.ShiftCells, CMM_COLS, dFirst, dNumber
MethodEnd

Method CalcSheet.DeleteRows, uses xsi, dFirst:DWORD, dNumber:DWORD
  SetObject xsi
  neg dNumber
  OCall xsi.ShiftCells, CMM_ROWS, dFirst, dNumber
MethodEnd

Method CalcSheet.InsertCols, uses xsi, dFirst:DWORD, dNumber:DWORD
  SetObject xsi
  OCall xsi.ShiftCells, CMM_COLS, dFirst, dNumber
MethodEnd

Method CalcSheet.InsertRows, uses xsi, dFirst:DWORD, dNumber:DWORD
  SetObject xsi
  OCall xsi.ShiftCells, CMM_ROWS, dFirst, dNumber
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method CalcSheet.Done, uses xsi
  SetObject xsi
  .if [xsi].pStack != NULL
    OCall xsi.Clear
    MemFree [xsi].pStack
    m2z [xsi].pStack
  .endif
  OCall [xsi].Map::CalcMap.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.EndUpdate
; Purpose:    Calculate everything that was changed since BeginUpdate.
; Arguments:  None.
; Return:     Nothing.

Method CalcSheet.EndUpdate, uses xsi
  SetObject xsi
  .if [xsi].dLock != 0
    dec [xsi].dLock
    .if ZERO?
      OCall xsi.Recalc
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.FollowMove
; Purpose:    Get the formula of a cell after other cells were moved to a new place.
; Arguments:  Arg1: -> CALC_CELL.
;             Arg2: -> CALC_RANGE, old place of the moved cells.
;             Arg3: Distance in rows.
;             Arg4: Distance in columns.
; Return:     xax -> New text, release it with StrDispose. NULL = nothing to change.

Method CalcSheet.FollowMove, uses xbx xdi, pCell:PCALC_CELL, pRange:PCALC_RANGE, sdRows:SDWORD, sdCols:SDWORD
  local Move:CALC_MOVE

  mov xbx, pCell
  .if [xbx].CALC_CELL.pCode == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov Move.dMode, CMM_BLOCK
  m2m Move.sdRows, sdRows, eax
  m2m Move.sdCols, sdCols, eax
  invoke MemClone, addr Move.Block, pRange, sizeof(CALC_RANGE)
  invoke CalcRewrite, [xbx].CALC_CELL.pText, [xbx].CALC_CELL.pCode, addr Move
  .if xax != NULL
    mov xdi, xax
    invoke StrComp, xdi, [xbx].CALC_CELL.pText
    .if eax == 0
      invoke StrDispose, xdi
      xor eax, eax
    .else
      mov xax, xdi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.GetCell
; Purpose:    Get a cell. It must not be changed.
; Arguments:  Arg1: Row.
;             Arg2: Column.
; Return:     xax -> CALC_CELL or NULL if nothing is there. pText is NULL if only formulas use it.

Method CalcSheet.GetCell, uses xsi, dRow:DWORD, dCol:DWORD
  SetObject xsi
  xor eax, eax
  .if dRow < CALC_ROWS && dCol < CALC_COLS
    mov eax, dRow
    shl eax, CALC_COL_BITS
    add eax, dCol
    mov dRow, eax
    invoke CalcFind, addr [xsi].Map, dRow
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.GetFormat
; Purpose:    Get the format of a cell.
; Arguments:  Arg1: Row.
;             Arg2: Column.
; Return:     eax = Value of SetFormat, 0 = standard.

Method CalcSheet.GetFormat,, dRow:DWORD, dCol:DWORD
  SetObject xcx
  OCall xcx.GetCell, dRow, dCol
  .if xax != NULL
    mov eax, [xax].CALC_CELL.dFormat
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.GetSource
; Purpose:    Get the text that was entered, so that the user can change it.
; Arguments:  Arg1: Row.
;             Arg2: Column.
; Return:     xax -> Text. It is valid until the cell is changed.

Method CalcSheet.GetSource, uses xsi, dRow:DWORD, dCol:DWORD
  SetObject xsi
  OCall xsi.GetCell, dRow, dCol
  .if xax != NULL
    mov xax, [xax].CALC_CELL.pText
  .endif
  .if xax == NULL
    lea xax, szCalcEmpty
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.GetText
; Purpose:    Get the value of a cell as text.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> Buffer.
;             Arg4: Size of the buffer in characters.
; Return:     eax = Type of the value, CVT_xxx.

Method CalcSheet.GetText, uses xbx xsi, dRow:DWORD, dCol:DWORD, pBuffer:PSTRING, dChars:DWORD
  SetObject xsi
  OCall xsi.GetCell, dRow, dCol
  .if xax == NULL
    mov xcx, pBuffer
    .if dChars != 0
      mov CHR ptr [xcx], 0
    .endif
  .else
    mov xbx, xax
    .if dChars != 0
      invoke CalcShow, xbx, pBuffer, dChars
    .endif
    mov eax, [xbx].CALC_VALUE.dType
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.GetUsedRange
; Purpose:    Get the smallest range with all cells that have a text.
; Arguments:  Arg1: -> CALC_RANGE.
; Return:     eax = Number of cells with a text. With 0 the range isn't changed.

Method CalcSheet.GetUsedRange, uses xbx xdi xsi, pRange:PCALC_RANGE
  local dCells:DWORD

  SetObject xsi
  m2z dCells
  mov xdi, pRange
  assume xdi:ptr CALC_RANGE
  xor ebx, ebx
  .while ebx < [xsi].Map.dBucketCount
    mov xax, [xsi].Map.pBuckets
    mov xax, POINTER ptr [xax + sizeof(POINTER)*xbx]
    .if xax != HMP_BUCKET_EMPTY && xax != HMP_BUCKET_TOMBSTONE
      .if [xax].CALC_CELL.pText != NULL
        mov ecx, [xax].CALC_CELL.dKey
        mov edx, ecx
        shr ecx, CALC_COL_BITS
        and edx, CALC_COLS - 1
        .if dCells == 0
          mov [xdi].dTop, ecx
          mov [xdi].dBottom, ecx
          mov [xdi].dLeft, edx
          mov [xdi].dRight, edx
        .endif
        inc dCells
        .if ecx < [xdi].dTop
          mov [xdi].dTop, ecx
        .endif
        .if ecx > [xdi].dBottom
          mov [xdi].dBottom, ecx
        .endif
        .if edx < [xdi].dLeft
          mov [xdi].dLeft, edx
        .endif
        .if edx > [xdi].dRight
          mov [xdi].dRight, edx
        .endif
      .endif
    .endif
    inc ebx
  .endw
  assume xdi:nothing
  mov eax, dCells
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     eax = Error code.

Method CalcSheet.Init, uses xbx xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  OCall [xsi].Map::CalcMap.Init, xsi, 256
  mov ebx, eax
  MemAlloc CALC_STACK*sizeof(CALC_VALUE), MEM_INIT_ZERO
  mov [xsi].pStack, xax
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, HMP_OUT_OF_MEMORY
    mov ebx, HMP_OUT_OF_MEMORY
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.Load
; Purpose:    Load the cells from a stream.
; Arguments:  Arg1: -> Stream.
;             Arg2: -> DESER_INFO.
; Return:     eax = Error code.

Method CalcSheet.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  local dCells:DWORD, dRow:DWORD, dCol:DWORD, dFormat:DWORD

  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  .if [xsi].pStack == NULL                              ;The object was created by the stream
    OCall xsi.Init, [xsi].pOwner
  .endif
  OCall xsi.Clear
  OCall xsi.BeginUpdate
  xor edi, edi
  mov dCells, $32($OCall(pStream::Stream.BinRead32))
  .while dCells != 0
    OCall pStream::Stream.BinRead32
    mov ecx, eax
    shr eax, CALC_COL_BITS
    and ecx, CALC_COLS - 1
    mov dRow, eax
    mov dCol, ecx
    mov dFormat, $32($OCall(pStream::Stream.BinRead32))
    OCall pStream::Stream.StrRead
    .if xax == NULL
      mov edi, STM_READ_ERROR
      .break
    .endif
    mov xbx, xax
    OCall xsi.SetCell, dRow, dCol, xbx
    .if dFormat != 0
      OCall xsi.SetFormat, dRow, dCol, dFormat
    .endif
    invoke GlobalFree, xbx                              ;StrRead uses GlobalAlloc
    dec dCells
  .endw
  OCall xsi.EndUpdate
  .if edi != 0
    OCall xsi.ErrorReport, NULL, edi
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.MoveFormula
; Purpose:    Get the text of a cell for another place. References without $ are changed.
; Arguments:  Arg1: -> Text of the cell.
;             Arg2: Distance in rows.
;             Arg3: Distance in columns.
; Return:     xax -> New text, release it with StrDispose. NULL = out of memory.

Method CalcSheet.MoveFormula, uses xbx xdi, pString:PSTRING, sdRows:SDWORD, sdCols:SDWORD
  local Parser:CALC_PARSER, Move:CALC_MOVE

  mov xbx, pString
  .if CHR ptr [xbx] == '='
    invoke CalcCompile, xbx, addr Parser
    .if xax != NULL
      mov xdi, xax
      mov Move.dMode, CMM_COPY
      m2m Move.sdRows, sdRows, eax
      m2m Move.sdCols, sdCols, eax
      invoke CalcRewrite, xbx, xdi, addr Move
      mov xbx, xax
      MemFree xdi
      mov xax, xbx
      ExitMethod
    .endif
  .endif
  invoke StrNew, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.Recalc
; Purpose:    Calculate the changed cells and everything that depends on them.
; Arguments:  None.
; Return:     Nothing.
; Notes:      The dirty list is used twice: first its end grows until all depending cells are in it,
;             then its start is a stack. A formula waits there (CCF_OPEN) until the cells it uses
;             are done. So there is no recursion and no limit for the length of a chain.

Method CalcSheet.Recalc, uses xbx xdi xsi
  local Iter:CALC_ITER, dRow:DWORD, dCol:DWORD, pSource:POINTER

  SetObject xsi
  m2z [xsi].dCalculated
  .if [xsi].dVolatile != 0
    xor ebx, ebx
    .while ebx < [xsi].Map.dBucketCount
      mov xax, [xsi].Map.pBuckets
      mov xax, POINTER ptr [xax + sizeof(POINTER)*xbx]
      .if xax != HMP_BUCKET_EMPTY && xax != HMP_BUCKET_TOMBSTONE
        .if [xax].CALC_CELL.dFlags & CCF_VOLATILE
          mov xdi, xax
          invoke CalcListAdd, xsi, xdi
        .endif
      .endif
      inc ebx
    .endw
  .endif

  ;Add all cells that depend on the changed ones
  mov xbx, [xsi].pFirst
  .while xbx != NULL
    mov xdi, [xbx].CALC_CELL.pUsers
    .while xdi != NULL
      invoke CalcListAdd, xsi, [xdi].CALC_LINK.pUser
      mov xdi, [xdi].CALC_LINK.pNextUser
    .endw
    mov eax, [xbx].CALC_CELL.dKey
    mov ecx, eax
    shr eax, CALC_COL_BITS
    and ecx, CALC_COLS - 1
    mov dRow, eax
    mov dCol, ecx
    mov xdi, [xsi].pRanges
    .while xdi != NULL
      mov xax, [xdi].CALC_LINK.pUser
      .if !([xax].CALC_CELL.dFlags & CCF_DIRTY)
        mov eax, [xdi].CALC_LINK.dKey1
        mov ecx, [xdi].CALC_LINK.dKey2
        mov edx, eax
        shr edx, CALC_COL_BITS
        .if edx <= dRow
          mov edx, ecx
          shr edx, CALC_COL_BITS
          .if edx >= dRow
            and eax, CALC_COLS - 1
            and ecx, CALC_COLS - 1
            .if eax <= dCol && ecx >= dCol
              invoke CalcListAdd, xsi, [xdi].CALC_LINK.pUser
            .endif
          .endif
        .endif
      .endif
      mov xdi, [xdi].CALC_LINK.pNextUser
    .endw
    mov xbx, [xbx].CALC_CELL.pNext
  .endw

  ;Calculate
  .while TRUE
    mov xbx, [xsi].pFirst
    .break .if xbx == NULL
    .if [xbx].CALC_CELL.pCode != NULL && !([xbx].CALC_CELL.dFlags & CCF_OPEN)
      or [xbx].CALC_CELL.dFlags, CCF_OPEN
      mov xdi, [xbx].CALC_CELL.pLinks
      .while xdi != NULL
        mov xax, [xdi].CALC_LINK.pSource
        .if xax != NULL
          .if [xax].CALC_CELL.dFlags & CCF_DIRTY
            invoke CalcOpen, xsi, xbx, [xdi].CALC_LINK.pSource
          .endif
        .else
          invoke CalcIterInit, addr Iter, addr [xsi].Map, [xdi].CALC_LINK.dKey1, \
                               [xdi].CALC_LINK.dKey2
          .while TRUE
            invoke CalcIterNext, addr Iter
            .break .if xax == NULL
            .if [xax].CALC_CELL.dFlags & CCF_DIRTY
              mov pSource, xax
              invoke CalcOpen, xsi, xbx, pSource
            .endif
          .endw
        .endif
        mov xdi, [xdi].CALC_LINK.pNextLink
      .endw
      .continue .if xbx != [xsi].pFirst
    .endif

    ;Nothing is missing any more
    .if [xbx].CALC_CELL.pCode != NULL
      .if [xbx].CALC_CELL.dFlags & CCF_CYCLE
        invoke CalcPutError, xbx, CVE_CYCLE
      .else
        invoke CalcEval, xsi, xbx
      .endif
      inc [xsi].dCalculated
    .endif
    invoke CalcListRemove, xsi, xbx
    OCall xsi.CellChanged, xbx
    invoke CalcPrune, xsi, xbx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.RecalcAll
; Purpose:    Calculate all formulas.
; Arguments:  None.
; Return:     Nothing.

Method CalcSheet.RecalcAll, uses xbx xdi xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Map.dBucketCount
    mov xax, [xsi].Map.pBuckets
    mov xdi, POINTER ptr [xax + sizeof(POINTER)*xbx]
    .if xdi != HMP_BUCKET_EMPTY && xdi != HMP_BUCKET_TOMBSTONE
      .if [xdi].CALC_CELL.pCode != NULL
        invoke CalcListAdd, xsi, xdi
      .endif
    .endif
    inc ebx
  .endw
  OCall xsi.Recalc
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.SetCell
; Purpose:    Change a cell.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> Text, see the description of this file. Empty or NULL clears the cell.
; Return:     eax = CALC_OK or CALC_ERR_xxx. A wrong formula doesn't change the cell, dErrorPos is
;             the position of the error in the text then.

Method CalcSheet.SetCell, uses xbx xdi xsi, dRow:DWORD, dCol:DWORD, pString:PSTRING
  local Parser:CALC_PARSER, pCode:POINTER, pNew:POINTER, r8Value:REAL8

  SetObject xsi
  m2z [xsi].dErrorPos
  .if dRow >= CALC_ROWS || dCol >= CALC_COLS
    mov eax, CALC_ERR_CELL
    ExitMethod
  .endif
  m2z pCode
  m2z pNew
  m2z Parser.dVolatile
  mov xdi, pString
  .if xdi != NULL && CHR ptr [xdi] != 0
    .if CHR ptr [xdi] == '=' && CHR ptr [xdi + sizeof(CHR)] != 0
      invoke CalcCompile, xdi, addr Parser
      .if xax == NULL
        mov xax, Parser.pPos
        sub xax, xdi
        shr xax, $Log2(sizeof(CHR))
        mov [xsi].dErrorPos, eax
        mov eax, Parser.dError
        ExitMethod
      .endif
      mov pCode, xax
    .endif
    mov pNew, $invoke(StrNew, xdi)
    .if xax == NULL
      MemFree pCode, MEM_SAFE_FREE
      mov eax, CALC_ERR_MEMORY
      ExitMethod
    .endif
  .endif

  mov eax, dRow
  shl eax, CALC_COL_BITS
  add eax, dCol
  mov dRow, eax
  .if pNew == NULL
    invoke CalcFind, addr [xsi].Map, dRow
    .if xax == NULL
      ExitMethod                                        ;eax = CALC_OK, it is empty already
    .endif
  .else
    invoke CalcMakeCell, xsi, dRow
    .if xax == NULL
      invoke StrDispose, pNew
      MemFree pCode, MEM_SAFE_FREE
      mov eax, CALC_ERR_MEMORY
      ExitMethod
    .endif
  .endif
  mov xbx, xax

  ;Remove the old content
  invoke CalcUnlink, xsi, xbx
  .if [xbx].CALC_CELL.dFlags & CCF_VOLATILE
    and [xbx].CALC_CELL.dFlags, not CCF_VOLATILE
    dec [xsi].dVolatile
  .endif
  .if [xbx].CALC_CELL.pCode != NULL
    MemFree [xbx].CALC_CELL.pCode
  .endif
  invoke CalcFree, xbx
  .if [xbx].CALC_CELL.pText != NULL
    invoke StrDispose, [xbx].CALC_CELL.pText
  .endif

  ;Set the new one
  m2m [xbx].CALC_CELL.pText, pNew, xax
  m2m [xbx].CALC_CELL.pCode, pCode, xax
  .if pCode != NULL
    .if Parser.dVolatile != FALSE
      or [xbx].CALC_CELL.dFlags, CCF_VOLATILE
      inc [xsi].dVolatile
    .endif
    invoke CalcLinkAll, xsi, xbx
  .elseif pNew != NULL
    mov xdi, pNew
    invoke CalcTextToNumber, xdi, addr r8Value
    .if eax != FALSE
      fld r8Value
      invoke CalcPutSt0, xbx
    .else
      invoke StrIComp, xdi, offset szCalcTrue
      .if eax == 0
        invoke CalcPutBool, xbx, TRUE
      .else
        invoke StrIComp, xdi, offset szCalcFalse
        .if eax == 0
          invoke CalcPutBool, xbx, FALSE
        .else
          .if CHR ptr [xdi] == "'"
            add xdi, sizeof(CHR)
          .endif
          mov [xbx].CALC_VALUE.dType, CVT_TEXT          ;It is a part of pText
          mov [xbx].CALC_VALUE.pText, xdi
        .endif
      .endif
    .endif
  .endif
  invoke CalcListAdd, xsi, xbx
  .if [xsi].dLock == 0
    OCall xsi.Recalc
  .endif
  mov eax, CALC_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.SetFormat
; Purpose:    Keep a number for a cell, for example how it is shown. Nothing is calculated.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: Value of the application, 0 = standard.
; Return:     eax = CALC_OK or CALC_ERR_xxx.

Method CalcSheet.SetFormat, uses xsi, dRow:DWORD, dCol:DWORD, dFormat:DWORD
  SetObject xsi
  .if dRow >= CALC_ROWS || dCol >= CALC_COLS
    mov eax, CALC_ERR_CELL
    ExitMethod
  .endif
  OCall xsi.GetCell, dRow, dCol
  .if xax == NULL
    .if dFormat == 0
      ExitMethod                                        ;eax = CALC_OK
    .endif
    mov eax, dRow
    shl eax, CALC_COL_BITS
    add eax, dCol
    mov dRow, eax
    invoke CalcMakeCell, xsi, dRow
    .if xax == NULL
      mov eax, CALC_ERR_MEMORY
      ExitMethod
    .endif
  .endif
  m2m [xax].CALC_CELL.dFormat, dFormat, ecx
  .if dFormat == 0
    invoke CalcPrune, xsi, xax
  .endif
  mov eax, CALC_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.ShiftCells
; Purpose:    Insert or delete rows or columns.
; Arguments:  Arg1: CMM_ROWS or CMM_COLS.
;             Arg2: First one.
;             Arg3: Number, > 0: insert, < 0: delete.
; Return:     eax = CALC_OK or CALC_ERR_xxx. Nothing is changed if cells would be lost at the end.

Method CalcSheet.ShiftCells, uses xbx xdi xsi, dMode:DWORD, dFirst:DWORD, sdNumber:SDWORD
  local Parser:CALC_PARSER, Move:CALC_MOVE, pCells:POINTER, dCells:DWORD, dKept:DWORD
  local dIndex:DWORD, dEnd:DWORD, dLimit:DWORD, pNew:POINTER

  SetObject xsi
  mov dLimit, CALC_ROWS
  .if dMode == CMM_COLS
    mov dLimit, CALC_COLS
  .endif
  mov eax, dLimit
  mov ecx, sdNumber
  .if SDWORD ptr ecx < 0
    neg ecx
  .endif
  .if dFirst >= eax || ecx > eax
    mov eax, CALC_ERR_CELL
    ExitMethod
  .endif
  .if sdNumber == 0
    xor eax, eax
    ExitMethod
  .endif
  mov eax, dFirst
  sub eax, sdNumber
  mov dEnd, eax                                         ;Deleting: first one after the deleted ones
  OCall xsi.Recalc                                      ;The dirty list must be empty

  ;Collect all cells
  mov eax, [xsi].Map.dBucketsUsed
  .if eax == 0
    ExitMethod
  .endif
  mov ebx, eax
  shl ebx, $Log2(sizeof(POINTER))
  MemAlloc ebx
  .if xax == NULL
    mov eax, CALC_ERR_MEMORY
    ExitMethod
  .endif
  mov pCells, xax
  m2z dCells
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Map.dBucketCount
    mov xcx, [xsi].Map.pBuckets
    mov xbx, POINTER ptr [xcx + sizeof(POINTER)*xax]
    .if xbx != HMP_BUCKET_EMPTY && xbx != HMP_BUCKET_TOMBSTONE
      .if sdNumber > 0 && ([xbx].CALC_CELL.pText != NULL || [xbx].CALC_CELL.dFormat != 0)
        mov eax, [xbx].CALC_CELL.dKey
        mov ecx, eax
        shr eax, CALC_COL_BITS
        .if dMode == CMM_COLS
          and ecx, CALC_COLS - 1
          mov eax, ecx
        .endif
        .if eax >= dFirst
          add eax, sdNumber
          .if eax >= dLimit
            MemFree pCells
            mov eax, CALC_ERR_FULL
            ExitMethod
          .endif
        .endif
      .endif
      mov eax, dCells
      mov xcx, pCells
      mov POINTER ptr [xcx + sizeof(POINTER)*xax], xbx
      inc dCells
    .endif
    inc dIndex
  .endw

  ;Remove all connections and move the cells. The map is filled again
  OCall [xsi].Map::CalcMap.DeleteAll
  m2z [xsi].pRanges
  m2z dIndex
  m2z dKept
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCells
    mov xcx, pCells
    mov xbx, POINTER ptr [xcx + sizeof(POINTER)*xax]
    .while TRUE
      mov xdi, [xbx].CALC_CELL.pLinks
      .break .if xdi == NULL
      m2m [xbx].CALC_CELL.pLinks, [xdi].CALC_LINK.pNextLink, xax
      MemFree xdi
    .endw
    m2z [xbx].CALC_CELL.pUsers

    mov edi, [xbx].CALC_CELL.dKey
    mov eax, edi
    shr eax, CALC_COL_BITS
    .if dMode == CMM_COLS
      mov eax, edi
      and eax, CALC_COLS - 1
    .endif
    mov ecx, FALSE                                      ;TRUE = remove the cell
    .if [xbx].CALC_CELL.pText == NULL && [xbx].CALC_CELL.dFormat == 0
      inc ecx
    .elseif eax >= dFirst
      .if sdNumber < 0 && eax < dEnd
        inc ecx
      .endif
      mov eax, sdNumber
      .if dMode == CMM_ROWS
        shl eax, CALC_COL_BITS
      .endif
      add edi, eax
    .endif
    .if ecx != FALSE
      .if [xbx].CALC_CELL.dFlags & CCF_VOLATILE
        dec [xsi].dVolatile
      .endif
      OCall [xsi].Map::CalcMap.DestroyItem, xbx
    .else
      mov [xbx].CALC_CELL.dKey, edi
      OCall [xsi].Map::CalcMap.Insert, xbx
      mov eax, dKept
      mov xcx, pCells
      mov POINTER ptr [xcx + sizeof(POINTER)*xax], xbx
      inc dKept
    .endif
    inc dIndex
  .endw

  ;Adapt the formulas and connect them again
  m2m Move.dMode, dMode, eax
  m2m Move.dStart, dFirst, eax
  m2m Move.sdCount, sdNumber, eax
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dKept
    mov xcx, pCells
    mov xbx, POINTER ptr [xcx + sizeof(POINTER)*xax]
    .if [xbx].CALC_CELL.pCode != NULL
      invoke CalcRewrite, [xbx].CALC_CELL.pText, [xbx].CALC_CELL.pCode, addr Move
      .if xax != NULL
        mov pNew, xax
        invoke CalcCompile, pNew, addr Parser
        .if xax != NULL
          mov xdi, xax
          MemFree [xbx].CALC_CELL.pCode
          mov [xbx].CALC_CELL.pCode, xdi
          invoke StrDispose, [xbx].CALC_CELL.pText
          m2m [xbx].CALC_CELL.pText, pNew, xax
        .else
          invoke StrDispose, pNew
        .endif
      .endif
      invoke CalcLinkAll, xsi, xbx
      invoke CalcListAdd, xsi, xbx
    .endif
    inc dIndex
  .endw
  MemFree pCells
  OCall xsi.Recalc
  mov eax, CALC_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CalcSheet.Store
; Purpose:    Save the cells in a stream.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method CalcSheet.Store, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local dCells:DWORD, dPass:DWORD

  SetObject xsi
  ACall xsi.Store, pStream
  m2z dCells
  m2z dPass
  .while dPass < 2                                      ;First count, then write
    .if dPass == 1
      OCall pStream::Stream.BinWrite32, dCells
    .endif
    xor ebx, ebx
    .while ebx < [xsi].Map.dBucketCount
      mov xax, [xsi].Map.pBuckets
      mov xdi, POINTER ptr [xax + sizeof(POINTER)*xbx]
      .if xdi != HMP_BUCKET_EMPTY && xdi != HMP_BUCKET_TOMBSTONE
        .if [xdi].CALC_CELL.pText != NULL || [xdi].CALC_CELL.dFormat != 0
          .if dPass == 0
            inc dCells
          .else
            OCall pStream::Stream.BinWrite32, [xdi].CALC_CELL.dKey
            OCall pStream::Stream.BinWrite32, [xdi].CALC_CELL.dFormat
            mov xax, [xdi].CALC_CELL.pText
            .if xax == NULL
              lea xax, szCalcEmpty
            .endif
            mov xdi, xax
            if TARGET_STR_TYPE eq STR_TYPE_WIDE
              OCall pStream::Stream.StrWriteW, xdi
            else
              OCall pStream::Stream.StrWriteA, xdi
            endif
          .endif
        .endif
      .endif
      inc ebx
    .endw
    inc dPass
  .endw
MethodEnd

endif
