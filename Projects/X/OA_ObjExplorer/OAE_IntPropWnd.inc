; ==================================================================================================
; Title:      OAE_IntPropWnd.inc
; Author:     G. Friedrich
; Version:    Check OA_ObjExplorer.asm
; Purpose:    IntPropWnd implementation for OA_ObjExplorer.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.Done
; Purpose:    Finalizes the IntPropWnd object and disposes the MDI child window.
; Arguments:  None.
; Return:     Nothing.

Method IntPropWnd.Done, uses xsi
  SetObject xsi

  ;Release internal data
  OCall [xsi].Methods::DataCollection.Done

  ;Final object cleanup
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.Init
; Purpose:    Initalizes the IntPropWnd object.
; Arguments:  Arg1: -> Owner object (ClientWnd).
;             Arg2: -> Window Class name.
;             Arg2: -> PINTERFACEINFORMATION.
; Return:     Nothing.

Method IntPropWnd.Init, uses xsi, pOwner:$ObjPtr(ClientWnd), pWndClassName:PSTRING, \
                                  pInfo:PINTERFACEINFORMATION
  SetObject xsi
  OCall [xsi].Methods::DataCollection.Init, xsi, 50, 50, COL_MAX_CAPACITY
  ACall xsi.Init, pOwner, pWndClassName, pInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ShowIntMtd
; Purpose:    Emits markup codes to render interface method member information.
; Arguments:  Arg1: -> MEMBERDATA.
;             Arg2: -> IntPropWnd.
;             Arg3: Dummy.
; Return:     Nothing.

ShowIntMtd proc uses xbx xdi xsi pMemberData:PMEMBERDATA, pSelf:$ObjPtr(IntPropWnd), xDummy:XWORD
  mov xdi, pSelf
  mov xsi, pMemberData
  mov xbx, [xsi].MEMBERDATA.pMemberInfo                 ;xbx -> INTMTDINFORMATION
  .ifBitSet [xsi].MEMBERDATA.dFlags, MDT_UNKNOWN
    ;Attention: in this case xbx -> INTERFACEINFORMATION
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_TAB)
    OCall xdi::PropWnd.WriteString, [xbx].INTERFACEINFORMATION.pAncestorName
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_TAB)
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_UNKNOWN)
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_BREAK)
  .else
    ;Skip methods that are declared again by a derived interface
    .ifBitClr [xsi].MEMBERDATA.dFlags, MDT_FINAL
      ret
    .endif
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_TAB)
    OCall xdi::PropWnd.WriteString, [xbx].INTMTDINFORMATION.pInterfaceName
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_DOT)
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_STYLE_BOLD)
    OCall xdi::PropWnd.WriteString, [xbx].INTMTDINFORMATION.pName
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_STYLE_CLOSE)
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_TAB)
    .if [xbx].INTMTDINFORMATION.dFlags == METHODTYPE_DISPATCH
      OCall xdi::PropWnd.WriteString, $OfsCStr("Dispatch")
    .else
      OCall xdi::PropWnd.WriteString, $OfsCStr("Standard")
    .endif
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_TAB)
    .if [xbx].INTMTDINFORMATION.pArguments != NULL
      OCall xdi::PropWnd.WriteString, [xbx].INTMTDINFORMATION.pArguments
    .endif
    OCall [xdi].$Obj(IntPropWnd).MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_BREAK)
  .endif
  ret
ShowIntMtd endp

; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.CreateMarkupText
; Purpose:    Creates the markup text shown in the interface property window.
; Arguments:  None.
; Return:     Nothing.

Method IntPropWnd.CreateMarkupText, uses xbx xsi
  local LastWriteTime:FILETIME

  SetObject xsi
  OCall [xsi].MarkupStream::MemoryStream.Seek, QWORD ptr 0, STM_BEGIN
  OCall [xsi].LinkInfos::DataCollection.DisposeAll

  ;Show the interface name
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_INT_NAME)
  mov xbx, [xsi].pInfo
  OCall xsi.WriteString, [xbx].INTERFACEINFORMATION.pName
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_PARA)
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_STYLE_CLOSE)

  ;Show the definition file
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_FILES)
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_FILE_INC)
  mov xdx, [xbx].INTERFACEINFORMATION.pFileInfo
  OCall xsi.ShowFileInfo, [xdx].FILEINFORMATION.pFileName, FALSE, 0, addr LastWriteTime, NULL, NULL
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_PARA)

  ;Show the inheritance path
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_INHER)
  OCall xsi.ShowInheritance, xbx, FALSE
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_PARA)
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_PARA)

  ;Show method information
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_INT_MTDS)
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_INT_MTDS_HEAD)
  OCall [xsi].Methods::DataCollection.ForEach, offset ShowIntMtd, xsi, NULL
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_PARA)

  ;Finalize markup text
  OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_END)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      OutputFileInfo
; Purpose:    Compares the current and the stored FileTime data and emits HTML codes to display it.
; Arguments:  Arg1: FileTimeVar.
;             Arg2: Evaluate flag.
; Return:     Nothing.

OutputFileInfo macro FileTimeVar:req, Evaluate:=<0>           ;xbx must -> filename
  invoke StrLength, xbx
  invoke WriteFile, [xsi].hHtmlFile, xbx, eax, xdi, NULL
  invoke WriteFile, [xsi].hHtmlFile, offset HTML_FLS_04, HTML_FLS_04_SIZE, xdi, NULL
  .if $invoke(FileExist, xbx) != FALSE
    invoke CreateFile, xbx, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_ARCHIVE, 0
    mov xbx, xax
    lea xax, FileTimeVar
    invoke GetFileTime, xbx, NULL, NULL, xax                  ;Get LastWriteTime
    invoke CloseHandle, xbx
    invoke FileTimeToSystemTime, addr FileTimeVar, addr SysTimeUTC
    invoke SystemTimeToTzSpecificLocalTime, NULL, addr SysTimeUTC, addr SysTimeLocal
    movzx eax, SysTimeLocal.wSecond
    mov dSecond, eax
    movzx eax, SysTimeLocal.wMinute
    mov dMinute, eax
    movzx eax, SysTimeLocal.wHour
    mov dHour, eax
    movzx eax, SysTimeLocal.wYear
    mov dYear, eax
    movzx eax, SysTimeLocal.wMonth
    mov dMonth, eax
    movzx eax, SysTimeLocal.wDay
    mov dDay, eax
    lea xbx, cBuffer
    invoke wsprintf, xbx, $OfsCStr("%02d/%02d/%02d %02d:%02d:%02d"), dDay, dMonth, dYear, dHour, dMinute, dSecond
    invoke WriteFile, [xsi].hHtmlFile, xbx, eax, xdi, NULL
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_FLS_05, HTML_FLS_05_SIZE, xdi, NULL
    if Evaluate eq 0
      invoke WriteFile, [xsi].hHtmlFile, offset HTML_COLOR_BLACK, sizeof HTML_COLOR_BLACK, xdi, NULL
      invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
      invoke WriteFile, [xsi].hHtmlFile, offset HTML_OK, sizeof HTML_OK, xdi, NULL
      invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
    else
      invoke CompareFileTime, addr LastWriteTimeLib, addr LastWriteTimeDef
      mov ebx, eax
      invoke CompareFileTime, addr LastWriteTimeLib, addr LastWriteTimeAsm
      or eax, ebx
      .ifBitSet eax, BIT31
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_COLOR_RED, sizeof HTML_COLOR_RED, xdi, NULL
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_OUTDATED, sizeof HTML_OUTDATED, xdi, NULL
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
      .else
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_COLOR_BLACK, sizeof HTML_COLOR_BLACK, xdi, NULL
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_OK, sizeof HTML_OK, xdi, NULL
        invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
  .endif
    endif
  .else
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_FNF_01, HTML_FNF_01_SIZE, xdi, NULL
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_FLS_05, HTML_FLS_05_SIZE, xdi, NULL
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_COLOR_RED, sizeof HTML_COLOR_RED, xdi, NULL
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_FNF_00, HTML_FNF_00_SIZE, xdi, NULL
    invoke WriteFile, [xsi].hHtmlFile, offset HTML_SEPARATOR, sizeof HTML_SEPARATOR, xdi, NULL
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.Gather
; Purpose:    Collect all informations of this object.
; Arguments:  None.
; Return:     Nothing.

Method IntPropWnd.Gather, uses xsi
  SetObject xsi
  OCall xsi.GatherMethods, [xsi].pInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  HideInheritedMtd
; Purpose:    Resets the MDT_FINAL flag of a method inherited from an ancestor if the derived
;             interface declares it again. The Windows headers repeat all inherited methods.
; Arguments:  Arg1: -> Iterated MEMBERDATA.
;             Arg2: -> INTMTDINFORMATION of the derived interface.
;             Arg3: Dummy.
; Return:     Nothing.

HideInheritedMtd proc uses xbx xdi pMemberData:PMEMBERDATA, pIntMtdInfo:PINTMTDINFORMATION, xDummy:XWORD
  mov xbx, pMemberData
  .ifBitClr [xbx].MEMBERDATA.dFlags, MDT_UNKNOWN
    mov xdi, [xbx].MEMBERDATA.pMemberInfo
    mov xdx, pIntMtdInfo
    .if $invoke(StrComp, [xdi].INTMTDINFORMATION.pName, [xdx].INTMTDINFORMATION.pName) == 0
      mov xdx, pIntMtdInfo
      .if $invoke(StrComp, [xdi].INTMTDINFORMATION.pInterfaceName, [xdx].INTMTDINFORMATION.pInterfaceName) != 0
        BitClr [xbx].MEMBERDATA.dFlags, MDT_FINAL
      .endif
    .endif
  .endif
  ret
HideInheritedMtd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GatherIntMtds
; Purpose:    Recursion procedure used to collect interface method information.
; Arguments:  Arg1: -> INTMTDINFORMATION.
;             Arg2: -> Interface name.
;             Arg3: -> IntPropWnd.
; Return:     Nothing.

GatherIntMtds proc uses xbx xdi xsi pIntMtdInfo:PINTMTDINFORMATION, pInterfaceName:PSTRING, pSelf:$ObjPtr(IntPropWnd)
  SetObject xsi, IntPropWnd
  mov xbx, pIntMtdInfo
  .if $invoke(StrComp, [xbx].INTMTDINFORMATION.pInterfaceName, pInterfaceName) == 0
    mov xdi, $MemAlloc(sizeof(MEMBERDATA))
    mov [xdi].MEMBERDATA.pMemberInfo, xbx
    mov [xdi].MEMBERDATA.dFlags, MDT_FINAL
    m2z [xdi].MEMBERDATA.pDefinition
    OCall [xsi].Methods::DataCollection.ForEach, offset HideInheritedMtd, xbx, NULL
    OCall [xsi].Methods::DataCollection.Insert, xdi
  .endif
  ret
GatherIntMtds endp

; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.GatherMethods
; Purpose:    Collect all method information of this object.
; Arguments:  Arg1: -> OBJECTINFORMATION.
; Return:     Nothing.

Method IntPropWnd.GatherMethods, uses xsi, pInfo:PINTERFACEINFORMATION
  SetObject xsi
  OCall [xsi].Methods::DataCollection.DisposeAll

  mov xcx, pInfo
  mov xdx, [xcx].INTERFACEINFORMATION.pAncestorName
  .if xdx != NULL
    OCall $ObjTmpl(Application)::Application.FindIntInfo, xdx
    .if xax != NULL
      OCall xsi.GatherMethods, xax
    .else
      ;Stop recursion
      MemAlloc sizeof(MEMBERDATA)
      OCall [xsi].Methods::DataCollection.Insert, xax
      m2m [xax].MEMBERDATA.pMemberInfo, pInfo, xdx
      mov [xax].MEMBERDATA.dFlags, MDT_UNKNOWN
      m2z [xax].MEMBERDATA.pDefinition
    .endif
  .endif

  mov xax, pInfo
  mov xcx, $ObjTmpl(Application).pObjDB
  OCall [xcx].$Obj(OA_ObjDB).IntMethodColl::IntMtdInfoCollection.ForEach, \
                                         offset GatherIntMtds, [xax].INTERFACEINFORMATION.pName, xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.ShowInheritance
; Purpose:    Method that is called recursively to output an inheritance path.
; Arguments:  Arg1: -> INTERFACENFORMATION.
;             Arg2: Flag to signal if the current item should generate a link.
; Return:     Nothing.

Method IntPropWnd.ShowInheritance, uses xbx xsi, pInterfaceInfo:PINTERFACEINFORMATION, dLink:DWORD
  SetObject xsi
  mov xcx, pInterfaceInfo
  mov xbx, [xcx].INTERFACEINFORMATION.pAncestorName
  .if xbx != NULL
    OCall $ObjTmpl(Application)::Application.FindIntInfo, xbx
    .if xax != NULL
      OCall xsi::IntPropWnd.ShowInheritance, xax, TRUE
      OCall [xsi].MarkupStream::MemoryStream.BinWrite, $OfsSze(MTXT_ARROW)
    .endif
  .endif

  mov xbx, pInterfaceInfo
  OCall xsi::PropWnd.WriteString, [xbx].INTERFACEINFORMATION.pName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IntPropWnd.Startup
; Purpose:    Registers the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method IntPropWnd.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CS_HREDRAW or CS_VREDRAW or CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT
  m2m WC.lpfnWndProc, $MethodAddr(IntPropWnd.WndProc), xdx
  mov WC.cbClsExtra, 0
  mov WC.cbWndExtra, 0
  m2m WC.hInstance, hInstance, xdx
  mov WC.hbrBackground, 0
  mov WC.lpszMenuName, NULL
  m2m WC.lpszClassName, offset cIntPropClass, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_INT_STD"))
  mov WC.hIconSm, 0
  mov WC.hCursor, $invoke(LoadCursor, NULL, IDC_ARROW)

  invoke RegisterClassEx, addr WC
MethodEnd


