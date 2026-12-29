; ==================================================================================================
; Title:      DB_SeekDlg.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Purpose:    ObjAsm Database seek dialog.
; Notes:      Version C.1.1, August 2019
;             - Initial release.
;             Version C.1.2, December 2026
;             - REAL4, REAL8, REAL10 and CURRENCY: the text is converted like in DB_Field.DataPutStr,
;               with 64 bit precision. Most numbers were not found. REAL10: values that differ only in
;               the last bits are found too, since the conversion of a text isn't exact.
;             - NUMERIC: the key has the format of the field (right aligned, with all decimals).
;               No number was found.
;             - LOGICAL: all texts accepted by DB_StrToLogical can be used.
;             - A text that is not a value of the field type, or too large for it, gives
;               "No match found." instead of jumping to a record.
;             - Blanks in front of and behind numbers, dates and logical values are ignored.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------

DB_StrToSt0 proto :PSTRING

Object DB_SeekDlg,, DialogModal
  VirtualMethod     CtlsEnable
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, \
                                    $ObjPtr(DB_Table), $ObjPtr(DB_Index), PDB_DATA_LINK_TYPE
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  RedefineMethod    OnInitDialog,   WPARAM, LPARAM
  VirtualMethod     UpdateStatusbar

  DefineVariable    pTable,         $ObjPtr(DB_Table),  NULL
  DefineVariable    pActiveIndex,   $ObjPtr(DB_Index),  NULL    ;Currently active index
  DefineVariable    pRecNo,         PDB_DATA_LINK_TYPE, NULL

  Embed     StatusBar,  Statusbar                               ;Statusbar object
ObjectEnd


.code

; ==================================================================================================
;    DB_SeekDlg implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.CtlsEnable
; Purpose:    Set the enable state of the controls.
; Arguments:  None.
; Return:     Nothing.

Method DB_SeekDlg.CtlsEnable, uses xdi xsi
  SetObject xsi
  xor edi, edi
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXTLENGTH, 0, 0
  .if eax > 0
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_CBO_INDEX, CB_GETCURSEL, 0, 0
    .if eax != CB_ERR
      inc edi
    .endif
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_SEEK_BTN_SEEK
  invoke EnableWindow, xax, edi

  xor edi, edi
  mov xcx, [xsi].pRecNo
  .if DB_DATA_LINK_TYPE ptr [xcx] != 0
    inc edi
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_SEEK_BTN_EDIT
  invoke EnableWindow, xax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.CtlsGet
; Purpose:    Read the controls in this dialog window.
; Arguments:  None.
; Return:     Nothing.

Method DB_SeekDlg.CtlsGet, uses xbx xdi xsi
  local dSelectedIndex:DWORD

  SetObject xsi
  ;Get Selected DB_Index
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_CBO_INDEX, CB_GETCURSEL, 0, 0
  .if eax != CB_ERR
    mov dSelectedIndex, eax
    mov xax, [xsi].pTable
    lea xdi, [xax].$Obj(DB_Table).Fields
    xor ebx, ebx
    .repeat
      OCall xdi::Collection.ItemAt, ebx
      .if [xax].$Obj(DB_Field).pIndex != NULL
        .if dSelectedIndex == 0
          m2m [xsi].pActiveIndex, [xax].$Obj(DB_Field).pIndex, xdx
          .break
        .endif
        dec dSelectedIndex
      .endif
      inc ebx
    .until ebx == [xdi].$Obj(Collection).dCount
  .else
    mov [xsi].pActiveIndex, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.CtlsSet
; Purpose:    Set the controls in this dialog window.
; Arguments:  None.
; Return:     Nothing.

Method DB_SeekDlg.CtlsSet, uses xbx xdi xsi
  local dSelectedIndex:DWORD, dCurrentIndex:DWORD

  SetObject xsi

  ;Fill the Combobox
  xor ebx, ebx
  mov dCurrentIndex, ebx
  mov xax, [xsi].pTable
  lea xdi, [xax].$Obj(DB_Table).Fields
  mov dSelectedIndex, CB_ERR
  .repeat
    OCall xdi::Collection.ItemAt, ebx                   ;xax -> DB_Field
    .if [xax].$Obj(DB_Field).pIndex != NULL
      mov xdx, [xsi].pActiveIndex
      .if xdx == [xax].$Obj(DB_Field).pIndex
        m2m dSelectedIndex, dCurrentIndex, edx
      .endif
      invoke SendDlgItemMessageA, [xsi].hWnd, IDC_SEEK_CBO_INDEX, CB_ADDSTRING, \
                                  0, addr [xax].$Obj(DB_Field).Descriptor.bName
      inc dCurrentIndex
    .endif
    inc ebx
  .until ebx == [xdi].$Obj(Collection).dCount

  ;Set current selection
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_CBO_INDEX, CB_SETCURSEL, dSelectedIndex, 0

  OCall xsi.UpdateStatusbar
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.Done
; Purpose:    Finalize the DB_QueryDlg object.
; Arguments:  None.
; Return:     Nothing.

Method DB_SeekDlg.Done, uses xsi
  SetObject xsi
  OCall [xsi].StatusBar::Statusbar.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.Init
; Purpose:    Initialaize a DB_SeekDlg object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DB_Table.
;             Arg4: -> Current active DB_Index.
;             Arg5: -> Current RecNo.
; Return:     Nothing.

.data
align ALIGN_DATA
SeekChildrenInfo label DL_HEADER
DL_HEADER     {DLF_LOAD_MIN or DLF_LIMIT_MINMAX, {}, {600, 400}}
DL_CHILD_INFO {{100, 100, 000, 000}}  ;BTN Seek
DL_CHILD_INFO {{100, 100, 000, 000}}  ;BTN Close
DL_CHILD_INFO {{000, 000, 000, 000}}  ;STC Field
DL_CHILD_INFO {{000, 000, 100, 100}}  ;CBO Field
DL_CHILD_INFO {{000, 000, 000, 000}}  ;STC For
DL_CHILD_INFO {{000, 000, 100, 100}}  ;EDT For
DL_CHILD_INFO {{000, 100, 000, 000}}  ;BTN Edit
DL_CHILD_INFO {{000, 100, 100, 000}}  ;SBR

.code
Method DB_SeekDlg.Init,, pOwner:POINTER, hParent:HWND, \
                         pTable:$ObjPtr(DB_Table), pActiveIndex:$ObjPtr(DB_Index), \
                         pRecNo:PDB_DATA_LINK_TYPE
  SetObject xcx
  m2m [xcx].pTable, pTable, xdx
  m2m [xcx].pActiveIndex, pActiveIndex, xdx
  m2m [xcx].pRecNo, pRecNo, xdx
  c2m [xcx].pDynamicLayout, offset SeekChildrenInfo, xdx
  ACall xcx.Init, pOwner, hParent, IDD_SEEK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_SeekDlg.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dSize:DWORD, dDecimals:DWORD, dDefChar:DWORD
  local wOldCW:WORD, wNewCW:WORD, sdDelta:SDWORD, sdScale:SDWORD, r10Value:REAL10
  local RecDlg:$Obj(DB_RecordEditorDlg), DateBuffer[8]:CHRA
  local cBufferCtrl[LOCAL_BUFFER_SIZE]:CHR, cBuffer[LOCAL_BUFFER_SIZE]:CHR

;  DbgText "DB_SeekDlg.OnCommand"
  SetObject xsi

  ;Enable/Disable the SEEK button
  mov xax, wParam
  shr eax, 16
  .if ax == CBN_SELCHANGE || ax == EN_CHANGE
    OCall xsi.CtlsEnable
  .endif

  mov xax, wParam
  .if ax == IDC_SEEK_BTN_SEEK
    OCall xsi.CtlsGet
    .if [xsi].pActiveIndex != NULL
      lea xbx, cBuffer
      mov xcx, [xsi].pActiveIndex
      mov xdi, [xcx].$Obj(DB_Index).pOwner              ;xdx -> DB_Field
      mov cl, [xdi].$Obj(DB_Field).Descriptor.bType
      .if cl == FDT_CHAR_ANSI
        movzx eax, [xdi].$Obj(DB_Field).Descriptor.bLength
        inc eax                                         ;Include ZTC
        mov dSize, eax
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, \
                                     dSize, addr cBufferCtrl
          mov dDefChar, FALSE
          invoke WideCharToMultiByte, CP_ACP, WC_NO_BEST_FIT_CHARS, addr cBufferCtrl, -1, \
                                      xbx, LOCAL_BUFFER_SIZE, NULL, addr dDefChar
          .if eax == 0 || dDefChar != FALSE             ;Not an ANSI text => can't be in the field
            jmp @@NoMatch
          .endif
          ;eax = written bytes including ZTC
          dec eax
        else
          invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, dSize, xbx
          ;eax = written Chars without ZTC
        endif
        ;Fill the rest of the buffer with spaces
        .if eax < dSize
          mov ecx, dSize
          sub ecx, eax
          dec ecx                                       ;Let room for the ZTC
          lea xdi, cBuffer
          add xdi, xax
          mov al, " "
          rep stosb
          mov CHRA ptr [xdi], 0
        .endif
      .elseif cl == FDT_CHAR_WIDE
        movzx eax, [xdi].$Obj(DB_Field).Descriptor.bLength;Bytes
        shr eax, 1                                      ;Chars
        inc eax                                         ;Include ZTC
        mov dSize, eax
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, eax, xbx
          ;eax = written chars without ZTC
        else
          invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, \
                                     dSize, addr cBufferCtrl
          invoke MultiByteToWideChar, CP_ACP, 0, addr cBufferCtrl, -1, xbx, LOCAL_BUFFER_SIZE
          ;eax = written chars including ZTC
          dec eax
        endif
        ;Fill the rest of the buffer with WIDE spaces
        .if eax < dSize
          mov ecx, dSize
          sub ecx, eax
          dec ecx
          lea xdi, [cBuffer + 2*xax]
          mov ax, " "
          rep stosw
          mov CHRW ptr [xdi], 0
        .endif
      .elseif cl == FDT_CHAR_UTF8
        movzx eax, [xdi].$Obj(DB_Field).Descriptor.bLength
        inc eax                                         ;Include ZTC
        mov dSize, eax
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, \
                                     dSize, addr cBufferCtrl
        else
          invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, dSize, xbx
          invoke MultiByteToWideChar, CP_ACP, 0, xbx, -1, addr cBufferCtrl, LOCAL_BUFFER_SIZE
        endif
        invoke WideCharToMultiByte, CP_UTF8, 0, addr cBufferCtrl, -1, xbx, LOCAL_BUFFER_SIZE, \
                                    NULL, NULL
        .if eax == 0
          jmp @@NoMatch                                 ;Conversion failed
        .endif
        ;Fill the rest of the buffer with spaces
        .if eax < dSize
          mov ecx, dSize
          sub ecx, eax
          lea xdi, cBuffer
          add xdi, xax
          dec xdi                                       ;Overwrite ZTC too
          mov al, " "
          rep stosb
          mov CHRA ptr [xdi], 0
        .endif
      .else
        ;The text must be a value of the field type. Blanks around it are ignored
        add xbx, sizeof(CHR)                            ;Room for an additional character
        invoke SendDlgItemMessage, [xsi].hWnd, IDC_SEEK_EDT_SEEK_FOR, WM_GETTEXT, \
                                   LOCAL_BUFFER_SIZE - 1, xbx
        invoke StrLRTrim, xbx, xbx
        mov cl, [xdi].$Obj(DB_Field).Descriptor.bType
        .if cl == FDT_BOOL
          .if CHR ptr [xbx] == 0
            mov DWORD ptr [cBufferCtrl], " "            ;Search for a blank field
          .else
            .if CHR ptr [xbx + sizeof(CHR)] == 0
              ;Files of other programs can contain "Y", "t", ... => search first for this character
              movzx eax, CHR ptr [xbx]
              cmp eax, 7Fh
              ja @@NoMatch
              mov DWORD ptr [cBufferCtrl], eax
              OCall [xsi].pActiveIndex::DB_Index.Seek, addr cBufferCtrl
              test eax, eax
              jnz @@Match
            .endif
            invoke DB_StrToLogical, addr cBufferCtrl, xbx ;Blank if invalid
            cmp CHRA ptr [cBufferCtrl], " "
            je @@NoMatch
          .endif
          lea xbx, cBufferCtrl

        .elseif cl == FDT_NUMERIC
          movzx eax, [xdi].$Obj(DB_Field).Descriptor.bLength
          mov dSize, eax
          movzx eax, [xdi].$Obj(DB_Field).Descriptor.bDecimals
          mov dDecimals, eax
          .if CHR ptr [xbx] == 0
            mov ecx, dSize                              ;Search for a blank field
            lea xdi, cBufferCtrl
            mov al, " "
            rep stosb
          .else
            invoke DB_StrToSt0, xbx                     ;Check the syntax
            fUnload
            .if eax != f_OK
              jmp @@NoMatch
            .endif
            ;Same digits as in the field: no leading zeros, but "-0.5" and not "-.5"
            xor ecx, ecx
            .if CHR ptr [xbx] == "-"
              inc ecx
              add xbx, sizeof(CHR)
            .elseif CHR ptr [xbx] == "+"
              add xbx, sizeof(CHR)
            .endif
            .while CHR ptr [xbx] == "0"
              add xbx, sizeof(CHR)
            .endw
            .if CHR ptr [xbx] == 0                      ;"0" => "."
              sub xbx, sizeof(CHR)
              mov CHR ptr [xbx], "."
            .elseif ecx != 0
              .if CHR ptr [xbx] == "."
                sub xbx, sizeof(CHR)
                mov CHR ptr [xbx], "0"
              .endif
              sub xbx, sizeof(CHR)
              mov CHR ptr [xbx], "-"
            .endif
            invoke DB_StrToNum, addr cBufferCtrl, xbx, dSize, dDecimals ;Same format as the field
            test eax, BIT00 or BIT02                    ;Too many integer digits or invalid
            jnz @@NoMatch
            ;The index can't compare numbers with more than 18 digits
            lea xdx, cBufferCtrl
            xor eax, eax
            mov ecx, dSize
            .while ecx != 0
              .if CHRA ptr [xdx] >= "0"
                inc eax
              .endif
              inc xdx
              dec ecx
            .endw
            cmp eax, 18
            ja @@NoMatch
            ;The additional decimals were cut. If they are not zero, the field can't have this value
            .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != "."
              add xbx, sizeof(CHR)
            .endw
            .if CHR ptr [xbx] == "."
              mov ecx, dDecimals
              .repeat
                add xbx, sizeof(CHR)
                .break .if CHR ptr [xbx] == 0
                .if ecx != 0
                  dec ecx
                .elseif CHR ptr [xbx] != "0"
                  jmp @@NoMatch
                .endif
              .until FALSE
            .endif
          .endif
          lea xbx, cBufferCtrl

        .elseif cl == FDT_DATE
          mov xax, [xsi].pOwner                         ;-> Application
          movzx edi, [xax].$Obj(Application).AppSetup.bDateFormat
          mov dSize, 10
          .if edi == FDF_DD?MM?YY || edi == FDF_MM?DD?YY || edi == FDF_YY?MM?DD
            mov dSize, 8
          .endif
          invoke StrLength, xbx
          cmp eax, dSize
          jne @@NoMatch
          ;All characters except the 2 separators must be digits
          xor ecx, ecx
          mov xdx, xbx
          .while CHR ptr [xdx] != 0
            .if CHR ptr [xdx] >= "0" && CHR ptr [xdx] <= "9"
              inc ecx
            .endif
            add xdx, sizeof(CHR)
          .endw
          add ecx, 2
          cmp ecx, dSize
          jne @@NoMatch
          mov eax, edi
          invoke DB_StrToDate, addr DateBuffer, xbx, al
          test eax, eax
          jnz @@NoMatch
          lea xbx, DateBuffer                           ;YYYYMMDD
          xor ecx, ecx
          .while ecx < 8
            .if CHRA ptr [xbx + xcx] < "0" || CHRA ptr [xbx + xcx] > "9"
              jmp @@NoMatch                             ;Separator at a wrong position
            .endif
            inc ecx
          .endw

        .elseif cl == FDT_SDWORD || cl == FDT_AUTOINC
          movzx edx, CHR ptr [xbx]
          mov dSize, edx                                ;Sign character
          .if edx == "-" || edx == "+"
            cmp CHR ptr [xbx + sizeof(CHR)], 0
            je @@NoMatch                                ;Only a sign
          .elseif edx == 0
            jmp @@NoMatch
          .endif
          invoke dec2dword, xbx                         ;ecx = 0 if succeeded
          test ecx, ecx
          jnz @@NoMatch
          .if [xdi].$Obj(DB_Field).Descriptor.bType == FDT_AUTOINC
            .if dSize == "-" && eax != 0                ;Unsigned
              jmp @@NoMatch
            .endif
          .elseif dSize == "-"
            cmp eax, 0
            jg @@NoMatch                                ;< -2147483648
          .else
            cmp eax, 0
            jl @@NoMatch                                ;> 2147483647
          .endif
          lea xbx, cBuffer
          mov DWORD ptr [xbx], eax

        .elseif cl == FDT_REAL4 || cl == FDT_REAL8 || cl == FDT_CURRENCY || cl == FDT_REAL10
          invoke DB_StrToSt0, xbx
          .if eax != f_OK
            fUnload
            jmp @@NoMatch
          .endif
          mov cl, [xdi].$Obj(DB_Field).Descriptor.bType
          ;Number of decimals, -1 for numbers with exponent or many digits
          xor edx, edx
          or eax, -1
          mov xcx, xbx
          .while CHR ptr [xcx] != 0
            .if CHR ptr [xcx] == "."
              xor eax, eax
            .elseif CHR ptr [xcx] == "e" || CHR ptr [xcx] == "E"
              mov edx, 100
            .elseif eax != -1
              inc eax
            .endif
            inc edx
            add xcx, sizeof(CHR)
          .endw
          .if edx > 17
            or eax, -1
          .elseif eax == -1
            xor eax, eax                                ;No decimal point
          .endif
          mov dDecimals, eax
          mov cl, [xdi].$Obj(DB_Field).Descriptor.bType
          lea xbx, cBuffer
          .if cl == FDT_REAL4
            fstp REAL4 ptr [xbx]
            mov eax, DWORD ptr [xbx]
            mov ecx, 7F800000h                          ;Exponent of infinite values
          .elseif cl == FDT_REAL10
            fstp REAL10 ptr [xbx]
            movzx eax, WORD ptr [xbx + 8]
            mov ecx, 7FFFh
          .else
            fstp REAL8 ptr [xbx]
            mov eax, DWORD ptr [xbx + 4]
            mov ecx, 7FF00000h
          .endif
          fnclex                                        ;Overflow and precision flags
          and eax, ecx
          cmp eax, ecx
          je @@NoMatch                                  ;Too large for this type
          .if [xdi].$Obj(DB_Field).Descriptor.bType == FDT_REAL10 && eax != 0
            ;"5", "05" and an exact 5 differ in the last bits => try the neighbours, nearest first
            sub eax, 16383 + 63
            mov sdScale, eax                            ;Exponent of the last bit
            fld REAL10 ptr [xbx]
            fstp r10Value
            fstcw wOldCW
            xor edi, edi
            .while edi <= 32                            ;0, 1, -1, 2, -2, ... 16, -16
              mov eax, edi
              inc eax
              shr eax, 1
              test edi, 1
              .if ZERO?
                neg eax
              .endif
              mov sdDelta, eax
              mov ax, wOldCW
              or ax, 0300h                              ;64 bit precision
              mov wNewCW, ax
              fldcw wNewCW
              fild sdScale
              fild sdDelta
              fscale
              fstp st(1)
              fld r10Value
              fadd
              fstp REAL10 ptr [xbx]
              fldcw wOldCW
              OCall [xsi].pActiveIndex::DB_Index.Seek, xbx
              test eax, eax
              jnz @@Match
              inc edi
            .endw
            .if dDecimals != -1
              ;Exactly rounded value, like in fields that were not filled from a text:
              ;integer with all digits / 10^decimals
              fldcw wNewCW
              mov sdDelta, 10
              fld1
              mov ecx, dDecimals
              .while ecx != 0
                fimul sdDelta
                dec ecx
              .endw
              fld r10Value
              fmul st(0), st(1)
              frndint
              fdivrp st(1), st(0)
              fstp REAL10 ptr [xbx]
              fldcw wOldCW
              OCall [xsi].pActiveIndex::DB_Index.Seek, xbx
              test eax, eax
              jnz @@Match
            .endif
            jmp @@NoMatch
          .endif

        .else
          jmp @@NoMatch                                 ;Timestamp, memo, ... can't be searched
        .endif
      .endif

      OCall [xsi].pActiveIndex::DB_Index.Seek, xbx
      .if eax == 0
@@NoMatch:
        invoke MessageBox, [xsi].hWnd, $OfsCStr("No match found."), $OfsCStr("Notification"), \
                                       MB_OK or MB_ICONINFORMATION
      .else
@@Match:
        mov xcx, [xsi].pRecNo
        mov DB_DATA_LINK_TYPE ptr [xcx], eax
        OCall xsi.CtlsEnable
        OCall xsi.UpdateStatusbar
      .endif
    .endif

  .elseif ax == IDC_SEEK_BTN_EDIT
    .if [xsi].pRecNo != 0
      New RecDlg::DB_RecordEditorDlg
      mov xax, [xsi].pRecNo
      mov edi, DB_DATA_LINK_TYPE ptr [xax]
      OCall RecDlg::DB_RecordEditorDlg.Init, xsi, [xsi].hWnd, [xsi].pTable, edi
      OCall RecDlg::DB_RecordEditorDlg.Show
      OCall RecDlg::DB_RecordEditorDlg.Done
    .endif
    xor eax, eax

  .elseif ax == IDCANCEL || ax == IDC_SEEK_BTN_CLOSE
    OCall xsi.DestroyDialog, wParam
    xor eax, eax                                        ;Return zero

  .else
    mov eax, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_SeekDlg.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE to direct the system to set the keyboard focus to the control specified by
;             wParam. Otherwise, it should return FALSE to prevent the system from setting the
;             default keyboard focus.

.const
align ALIGN_DATA
SeekDlgStatusbar DEF_STATUSBAR {IDC_SEEK_SBR, WS_CHILD or WS_VISIBLE or SBARS_TOOLTIPS, 0, 2}
  DEF_STATUSBAR_PART {200, 200, 1, SBT_SUNKEN,    NULL}
  DEF_STATUSBAR_PART {100, 100, 0, SBT_SUNKEN,    NULL}

.code
Method DB_SeekDlg.OnInitDialog, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].StatusBar::Statusbar.Init, xsi, [xsi].hWnd, offset(SeekDlgStatusbar)
  ACall xsi.OnInitDialog, wParam, lParam
  OCall xsi.CtlsEnable
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    DB_SeekDlg.UpdateStatusbar
; Purpose:   Update the info on the Statusbar.
; Arguments: None.
; Return:    Nothing.

Method DB_SeekDlg.UpdateStatusbar, uses xbx xdi xsi
  local cBuffer[50*sizeof(CHR)]:CHR

  SetObject xsi
  lea xdi, cBuffer
  mov xax, [xsi].pRecNo
  mov edx, DB_DATA_LINK_TYPE ptr [xax]
  .if edx == 0
    FillString [xdi], <Out of index>
  .else
    FillString [xdi], < Record >
    lea xbx, [xdi + 8*sizeof(CHR)]
    invoke dword2dec, xbx, edx
    invoke StrLRTrim, xbx, xbx
    invoke StrEnd, xbx
    FillString [xax], < of >
    lea xbx, [xax + 4*sizeof(CHR)]
    mov xdx, [xsi].pTable
    invoke dword2dec, xbx, [xdx].$Obj(DB_Table).Descriptor.dNumRecs
    invoke StrLRTrim, xbx, xbx
  .endif
  OCall [xsi].StatusBar::Statusbar.SetPartText, 0, xdi, SBT_SUNKEN

  .if [xsi].pActiveIndex == NULL
    OCall [xsi].StatusBar::Statusbar.SetPartText, 1, $OfsCStr("No active index"), SBT_SUNKEN
  .else
    OCall [xsi].StatusBar::Statusbar.SetPartText, 1, NULL, SBT_SUNKEN
  .endif
MethodEnd
