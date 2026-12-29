; ==================================================================================================
; Title:      XmlDocument.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    ObjAsm DOM-XML objects.
; Notes:      Version C.1.0, November 2024
;               - Initial release.
;               - This is a port from sources of Veria Kalantary - Ideas of East Company
;                 http://www.IdeasofEast.com; http://www.ioe.co.ir
;             Version C.1.1, December 2026
;               - XmlNode.IsTextElement no longer needs szElement, defined by the program. The symbol was
;                 public in the library too, so that programs that define it could not be linked.
;             Version C.1.2, December 2026
;               - XmlDocument.LoadFromFile: the text was not zero terminated and loading failed at
;                 random. Read errors are reported and the file is closed if there is no memory.
;               - XmlNode.GetAttribute: the name was freed twice, the value never.
;               - References and BSTRs that were never released: AddChild, AddChildToParent,
;                 GetChildNode, HasAttribute, IsTextElement, SaveToFile, LoadFromXML, Load.
;               - Methods that return a node return NULL if there is none, GetAttribute returns NULL
;                 if there is no such attribute. Most of these cases crashed.
;               - AddChild and SetAttribute with an invalid name no longer crash.
;             Version C.1.3, December 2026
;               - XmlDocument.LoadFromFile: MSXML decodes the bytes of the file. UTF-8 with and without
;                 BOM, UTF-16 with BOM and declared encodings are read correctly. All other files are
;                 read as ANSI text, as before.
; Links:      https://learn.microsoft.com/en-us/dotnet/standard/data/xml/xml-document-object-model-dom
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     XmlNode
; Purpose:    This object implements the W3C Document Object Model (DOM) Level 1 Core and the Core
;             DOM Level 2. The DOM is an in-memory (cache) tree representation of an XML document.
;             XmlNode is the base object.

Object XmlNode, XmlNodeID, Primer
  VirtualMethod   AddChild,           PSTRING
  RedefineMethod  Done
  VirtualMethod   GetAttribute,       PSTRING
  VirtualMethod   GetChildNode,       DWORD
  VirtualMethod   GetChildNodes
  VirtualMethod   GetChildNodesCount
  VirtualMethod   GetFirstChild
  VirtualMethod   GetLastChild
  VirtualMethod   GetName
  VirtualMethod   GetParentNode
  VirtualMethod   GetText,
  VirtualMethod   GetType
  VirtualMethod   GetValue,           ptr VARIANT
  VirtualMethod   GetXML
  VirtualMethod   HasAttribute,       PSTRING
  VirtualMethod   HasChildNodes
  VirtualMethod   IsTextElement
  VirtualMethod   PrevSibling
  VirtualMethod   NextSibling
  VirtualMethod   SetAttribute,       PSTRING, PSTRING
  VirtualMethod   SetNode,            PIXMLDOMElement
  VirtualMethod   SetText,            PSTRING
  VirtualMethod   SetValue,           PSTRING

  DefineVariable  pNode,      PIXMLDOMElement,  NULL
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     XmlDocument
; Purpose:    This object represents an XML document. You can use XmlDocument to load and save
;             XML data. It also includes methods for node creation.

Object XmlDocument, XmlDocumentID, Streamable
  VirtualMethod   AddChild,           PSTRING
  VirtualMethod   AddChildToParent,   PIXMLDOMNode, PIXMLDOMNode
  VirtualMethod   Clear
  VirtualMethod   CreateElement,      PSTRING
  RedefineMethod  Done
  VirtualMethod   GetDocumentElement
  VirtualMethod   GetXML
  RedefineMethod  Init,               POINTER
  VirtualMethod   LoadFromFile,       PSTRING
  VirtualMethod   LoadFromXML,        PSTRING
  VirtualMethod   SaveToFile,         PSTRING
  VirtualMethod   SaveToXML,          ptr BSTR
  VirtualMethod   SetXML,             PSTRING
  RedefineMethod  Load,               $ObjPtr(Stream), PDESER_INFO
  RedefineMethod  Store,              $ObjPtr(Stream)

  DefineVariable  pDocument,  PIXMLDOMDocument,  NULL

  Embed  DocumentElement,   XmlNode
ObjectEnd


; ==================================================================================================
;    XmlNode implementation
; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.AddChild
; Purpose:    Add a child node.
; Arguments:  Arg1: -> Node name.
; Return:     xax -> New node or NULL if failed.

Method XmlNode.AddChild, uses xsi, pNodeName:PSTRING
  local bstr:BSTR, pDocument:PIXMLDOMDocument
  local pChild:PIXMLDOMElement, pNewNode:PIXMLDOMNode

  SetObject xsi
  invoke CoCreateInstance, addr CLSID_DOMDocument, NULL, \
                           CLSCTX_INPROC_SERVER or CLSCTX_LOCAL_SERVER, \
                           addr IID_IXMLDOMDocument, addr pDocument
  ICall pDocument::IXMLDOMDocument.put_async, VARIANT_FALSE
  mov pChild, NULL
  mov pNewNode, NULL
  mov bstr, $invoke(Str2NewBStr, pNodeName)
  ICall pDocument::IXMLDOMDocument.createElement, bstr, addr pChild
  invoke BStrDispose, bstr
  .if pChild != NULL                                    ;NULL if the name is invalid
    ICall [xsi].pNode::IXMLDOMNode.appendChild, pChild, addr pNewNode
    .if pNewNode != NULL                                ;Second reference to the new node
      ICall pNewNode::IXMLDOMNode.Release
    .endif
  .endif
  ICall pDocument::IXMLDOMDocument.Release
  mov xax, pChild
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.Done
; Purpose:    Finalizes the object.
; Arguments:  None.
; Return:     Nothing.

Method XmlNode.Done, uses xsi
  SetObject xsi
  .if [xsi].pNode != NULL
    ICall [xsi].pNode::IXMLDOMNode.Release
    mov [xsi].pNode, NULL
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetAttribute
; Purpose:    Return a specific attribute by name.
; Arguments:  Arg1: -> Attribute name.
; Return:     xax -> Attribute string or NULL if the attribute doesn't exist. When no longer needed,
;             it must be freed using StrDispose.

Method XmlNode.GetAttribute, uses xsi, Attribute:PSTRING
  local var:VARIANT, bstr:BSTR, pStr:PSTRING

  SetObject xsi
  mov pStr, NULL
  invoke VariantInit, addr var
  mov bstr, $invoke(Str2NewBStr, Attribute)
  ICall [xsi].pNode::IXMLDOMElement.getAttribute, bstr, addr var
  invoke BStrDispose, bstr
  .if var.vt == VT_BSTR && var.bstrVal != NULL          ;VT_NULL if there is no such attribute
    mov pStr, $invoke(BStr2NewStr, var.bstrVal)
  .endif
  invoke VariantClear, addr var
  mov xax, pStr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetChildNode
; Purpose:    Return a node by index.
; Arguments:  Arg1: Index from 0..Count - 1
; Return:     xax -> Node or NULL if failed.

Method XmlNode.GetChildNode, uses xsi, dIndex:DWORD
  local bstr:BSTR, pNodes:PIXMLDOMNodeList, pNode:PIXMLDOMNode, pElement:PIXMLDOMElement

  SetObject xsi
  mov pNode, NULL
  mov pElement, NULL
  ICall [xsi].pNode::IXMLDOMNode.get_childNodes, addr pNodes
  ICall pNodes::IXMLDOMNodeList.get_item, dIndex, addr pNode
  ICall pNodes::IXMLDOMNodeList.Release
  .if pNode != NULL                                     ;NULL if there is no such node
    ICall pNode::IXMLDOMNode.get_nodeTypeString, addr bstr
    invoke BStrComp, bstr, $OfsCBStr("text")
    .if eax == 0
      m2m pElement, pNode, xax
    .else
      ICall pNode::IXMLDOMNode.QueryInterface, addr IID_IXMLDOMElement, addr pElement
      ICall pNode::IXMLDOMNode.Release
    .endif
    invoke BStrDispose, bstr
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetChildNodes
; Purpose:    Return a list object containing all nodes.
; Arguments:  None.
; Return:     xax -> Nodes.

Method XmlNode.GetChildNodes
  local pChildNodes:PIXMLDOMNodeList

  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.get_childNodes, addr pChildNodes
  mov xax, pChildNodes
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetChildNodesCount
; Purpose:    Return the number of child nodes.
; Arguments:  None.
; Return:     eax = Count of child nodes.

Method XmlNode.GetChildNodesCount, uses xsi
  local pChildNodes:PIXMLDOMNodeList, dChildCount:DWORD

  SetObject xsi
  ICall [xsi].pNode::IXMLDOMNode.get_childNodes, addr pChildNodes
  ICall pChildNodes::IXMLDOMNodeList.get_length, addr dChildCount
  ICall pChildNodes::IXMLDOMNodeList.Release
  mov eax, dChildCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetFirstChild
; Purpose:    Return the first child node.
; Arguments:  None.
; Return:     xax -> First child node or NULL if failed.

Method XmlNode.GetFirstChild, uses xsi
  local pNode:PIXMLDOMNode, pElement:PIXMLDOMElement

  SetObject xsi
  mov pNode, NULL
  mov pElement, NULL
  ICall [xsi].pNode::IXMLDOMNode.get_firstChild, addr pNode
  .if pNode != NULL
    ICall pNode::IXMLDOMNode.QueryInterface, addr IID_IXMLDOMElement, addr pElement
    ICall pNode::IXMLDOMNode.Release
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetLastChild
; Purpose:    Return the last child node.
; Arguments:  None.
; Return:     xax -> Last child node or NULL if failed.

Method XmlNode.GetLastChild, uses xsi
  local pNode:PIXMLDOMNode, pElement:PIXMLDOMElement

  SetObject xsi
  mov pNode, NULL
  mov pElement, NULL
  ICall [xsi].pNode::IXMLDOMNode.get_lastChild, addr pNode
  .if pNode != NULL
    ICall pNode::IXMLDOMNode.QueryInterface, addr IID_IXMLDOMElement, addr pElement
    ICall pNode::IXMLDOMNode.Release
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetName
; Purpose:    Return the name of the node.
; Arguments:  None.
; Return:     xax -> Name string. When no longer needed, it must be freed using StrDispose.

Method XmlNode.GetName
  local bstr:BSTR, pStr:PSTRING

  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.get_nodeName, addr bstr
  mov pStr, $invoke(BStr2NewStr, bstr)
  invoke BStrDispose, bstr
  mov xax, pStr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetParentNode
; Purpose:    Return the parent node
; Arguments:  None.
; Return:     xax -> Parent node or NULL if the parent is not an element.

Method XmlNode.GetParentNode
  local pNode:PIXMLDOMNode, pElement:PIXMLDOMElement

  SetObject xcx
  mov pNode, NULL
  mov pElement, NULL
  ICall [xcx].pNode::IXMLDOMNode.get_parentNode, addr pNode
  .if pNode != NULL
    ICall pNode::IXMLDOMNode.QueryInterface, addr IID_IXMLDOMElement, addr pElement
    ICall pNode::IXMLDOMNode.Release
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetText
; Purpose:    Return a text from the node.
; Arguments:  None.
; Return:     xax -> Test string. When no longer needed, it must be freed using StrDispose.

Method XmlNode.GetText
  local bstr:BSTR, pStr:PSTRING

  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.get_text, addr bstr
  mov pStr, $invoke(BStr2NewStr, bstr)
  invoke BStrDispose, bstr
  mov xax, pStr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetType
; Purpose:    Return the type name of the node.
; Arguments:  None.
; Return:     xax -> Type string. When no longer needed, it must be freed using StrDispose.

Method XmlNode.GetType
  local bstr:BSTR, pStr:PSTRING

  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.get_nodeTypeString, addr bstr
  mov pStr, $invoke(BStr2NewStr, bstr)
  invoke BStrDispose, bstr
  mov xax, pStr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetValue
; Purpose:    Return the value contained in the node.
; Arguments:  Arg1: -> VARIANT
; Return:     eax = S_OK. If it fails, it returns an HRESULT error code.

Method XmlNode.GetValue,, pVar:ptr VARIANT
  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.get_nodeValue, pVar
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.GetXML
; Purpose:    Return the XML string from the node.
; Arguments:  None.
; Return:     xax -> XML string. When no longer needed, it must be freed using StrDispose.

Method XmlNode.GetXML
  local bstr:BSTR, pStr:PSTRING

  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.get_xml, addr bstr
  mov pStr, $invoke(BStr2NewStr, bstr)
  invoke BStrDispose, bstr
  mov xax, pStr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.HasAttribute
; Purpose:    Check if the node has a given attribute.
; Arguments:  Arg1: -> Attribute name.
; Return:     eax = TRUE or FALSE.

Method XmlNode.HasAttribute, uses xsi, Attribute:PSTRING
  local pAttribute:PIXMLDOMAttribute
  local bstr:BSTR

  SetObject xsi
  mov pAttribute, NULL
  mov bstr, $invoke(Str2NewBStr, Attribute)
  ICall [xsi].pNode::IXMLDOMElement.getAttributeNode, bstr, addr pAttribute
  invoke BStrDispose, bstr
  .if pAttribute == NULL
    mov eax, FALSE
  .else
    ICall pAttribute::IXMLDOMAttribute.Release
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.HasChildNodes
; Purpose:    Check if the node has children nodes.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method XmlNode.HasChildNodes
  local hasChild:VARIANT_BOOL

  SetObject xcx
  ICall [xcx].pNode::IXMLDOMNode.hasChildNodes, addr hasChild
  .if hasChild == 0
    mov eax, FALSE
  .else
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.IsTextElement
; Purpose:    Check if the node element is of type "text".
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method XmlNode.IsTextElement, uses xsi
  local dResult:DWORD, bstr:BSTR, pType:POINTER, pNode:PIXMLDOMNode, pNodes:PIXMLDOMNodeList

  SetObject xsi
  mov pType, $OCall(xsi.GetType)
  invoke StrComp, xax, $OfsCStr("element")
  .if eax == 0
    invoke StrDispose, pType
    OCall xsi.HasChildNodes
    .if eax
      OCall xsi.GetChildNodesCount
      .if eax == 1
        mov dResult, FALSE
        mov pNode, NULL
        ICall [xsi].pNode::IXMLDOMNode.get_childNodes, addr pNodes
        ICall pNodes::IXMLDOMNodeList.get_item, 0, addr pNode
        ICall pNodes::IXMLDOMNodeList.Release
        .if pNode != NULL
          ICall pNode::IXMLDOMNode.get_nodeTypeString, addr bstr
          ICall pNode::IXMLDOMNode.Release
          invoke BStrComp, bstr, $OfsCBStr("text")
          .if eax == 0
            mov dResult, TRUE
          .endif
          invoke BStrDispose, bstr
        .endif
        mov eax, dResult
        jmp @@EOM
      .endif
    .endif
  .else
    invoke StrDispose, pType
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.PrevSibling
; Purpose:    Return the previous sibling node.
; Arguments:  None.
; Return:     xax -> Previous sibling node or NULL if there is none.

Method XmlNode.PrevSibling
  local pNode:PIXMLDOMNode, pElement:PIXMLDOMElement

  SetObject xcx
  mov pNode, NULL
  mov pElement, NULL
  ICall [xcx].pNode::IXMLDOMNode.get_previousSibling, addr pNode
  .if pNode != NULL
    ICall pNode::IXMLDOMNode.QueryInterface, addr IID_IXMLDOMElement, addr pElement
    ICall pNode::IXMLDOMNode.Release
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.NextSibling
; Purpose:    Return the next sibling node.
; Arguments:  None.
; Return:     xax -> Next sibling node or NULL if there is none.

Method XmlNode.NextSibling
  local pNode:PIXMLDOMNode, pElement:PIXMLDOMElement

  SetObject xcx
  mov pNode, NULL
  mov pElement, NULL
  ICall [xcx].pNode::IXMLDOMNode.get_nextSibling, addr pNode
  .if pNode != NULL
    ICall pNode::IXMLDOMNode.QueryInterface, addr IID_IXMLDOMElement, addr pElement
    ICall pNode::IXMLDOMNode.Release
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.SetAttribute
; Purpose:    Set an atribute of the node.
; Arguments:  Arg1: -> Attribute name string.
;             Arg2: -> Attribute value string.
; Return:     Nothing.

Method XmlNode.SetAttribute, uses xsi, Attribute:PSTRING, Value:PSTRING
  local pDocument:PIXMLDOMDocument
  local pAttribute:PIXMLDOMAttribute, pPrvAttribute:PIXMLDOMAttribute
  local bstr:BSTR, var:VARIANT

  SetObject xsi
  mov pPrvAttribute, NULL
  mov pAttribute, NULL
  invoke CoCreateInstance, addr CLSID_DOMDocument, NULL, \
                           CLSCTX_INPROC_SERVER or CLSCTX_LOCAL_SERVER, \
                           addr IID_IXMLDOMDocument, addr pDocument
  ICall pDocument::IXMLDOMDocument.put_async, VARIANT_FALSE
  mov bstr, $invoke(Str2NewBStr, Attribute)
  mov var.vt, VT_BSTR
  mov var.bstrVal, $invoke(Str2NewBStr, Value)
  ICall pDocument::IXMLDOMDocument.createAttribute, bstr, addr pAttribute
  invoke BStrDispose, bstr
  .if pAttribute != NULL                                ;NULL if the name is invalid
    ICall pAttribute::IXMLDOMAttribute.put_value, var
    ICall [xsi].pNode::IXMLDOMElement.setAttributeNode, pAttribute, addr pPrvAttribute
    .if pPrvAttribute != NULL
      ICall pPrvAttribute::IXMLDOMAttribute.Release
    .endif
    ICall pAttribute::IXMLDOMAttribute.Release
  .endif
  invoke VariantClear, addr var
  ICall pDocument::IXMLDOMDocument.Release
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.SetNode
; Purpose:    Assign an IXMLDOMElement to the node.
; Arguments:  Arg1: -> IXMLDOMElement
; Return:     Nothing.

Method XmlNode.SetNode,, pNode:PIXMLDOMElement
  SetObject xcx
  ?mov xdx, pNode
  mov [xcx].pNode, xdx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.SetText
; Purpose:    Set a text value to the node.
; Arguments:  Arg1: -> Text string.
; Return:     Nothing.

Method XmlNode.SetText, uses xsi, Value:PSTRING
  local bstr:BSTR

  SetObject xsi
  mov bstr, $invoke(Str2NewBStr, Value)
  ICall [xsi].pNode::IXMLDOMNode.put_text, bstr
  invoke BStrDispose, bstr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlNode.SetValue
; Purpose:    Set a value to the node.
; Arguments:  Arg1: -> Value string
; Return:     Nothing.

Method XmlNode.SetValue, uses xsi, Value:PSTRING
  local var:VARIANT

  SetObject xsi
  invoke VariantInit, addr var
  mov var.vt, VT_BSTR
  mov var.bstrVal, $invoke(Str2NewBStr, Value)
  ICall [xsi].pNode::IXMLDOMNode.put_nodeValue, var
  invoke VariantClear, addr var
MethodEnd


; ==================================================================================================
;    XmlDocument implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.AddChild
; Purpose:    Add a new child node to the document.
; Arguments:  Arg1: -> Child node name.
; Return:     xax -> Node.

Method XmlDocument.AddChild, uses xsi, pNodeName:PSTRING
  local pElement:PIXMLDOMElement

  SetObject xsi
  mov pElement, $OCall(xsi.CreateElement, pNodeName)
  .if xax != NULL                                       ;NULL if the name is invalid
    OCall xsi.AddChildToParent, xax, [xsi].pDocument
  .endif
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.AddChildToParent
; Purpose:    Add a new child node to a parent node.
; Arguments:  Arg1: -> Child node.
;             Arg2: -> Parent node.
; Return:     Nothing.

Method XmlDocument.AddChildToParent,, pChild:PIXMLDOMNode, pParent:PIXMLDOMNode
  local pNewNode:PIXMLDOMNode

  mov pNewNode, NULL
  ICall pParent::IXMLDOMNode.appendChild, pChild, addr pNewNode
  .if pNewNode != NULL                                  ;Second reference to the child node
    ICall pNewNode::IXMLDOMNode.Release
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.Clear
; Purpose:    Unload the XML information.
; Arguments:  None.
; Return:     eax = TRUE or FALSE if failed.

Method XmlDocument.Clear
  local bIsSuccessful:VARIANT_BOOL

  SetObject xcx
  ICall [xcx].pDocument::IXMLDOMDocument.loadXML, NULL, addr bIsSuccessful
  xor eax, eax
  cmp bIsSuccessful, VARIANT_TRUE
  setz al
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.CreateElement
; Purpose:    Create a new element in the document.
; Arguments:  Arg1: -> Element name.
; Return:     xax -> New Node or NULL if failed.

Method XmlDocument.CreateElement, uses xsi, ElementName:PSTRING
  local bstr:BSTR, pChild:PIXMLDOMElement

  SetObject xsi
  mov pChild, NULL
  mov bstr, $invoke(Str2NewBStr, ElementName)
  ICall [xsi].pDocument::IXMLDOMDocument.createElement, bstr, addr pChild
  invoke BStrDispose, bstr
  mov xax, pChild
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.Done
; Purpose:    Finalizes the object
; Arguments:  None.
; Return:     Nothing.

Method XmlDocument.Done, uses xsi
  SetObject xsi
  OCall [xsi].DocumentElement::XmlNode.Done
  .if [xsi].pDocument != NULL
    ICall [xsi].pDocument::IXMLDOMDocument.Release
    mov [xsi].pDocument, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.GetDocumentElement
; Purpose:    Returns the document element
; Arguments:  None.
; Return:     xax -> Element or NULL if failed.

Method XmlDocument.GetDocumentElement
  local pElement:PIXMLDOMElement

  SetObject xcx
  mov pElement, NULL
  ICall [xcx].pDocument::IXMLDOMDocument.get_documentElement, addr pElement
  mov xax, pElement
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.GetXML
; Purpose:    Return the XML string from the document.
; Arguments:  None.
; Return:     xax -> XML string or NULL if failed.
;             When no longer used it must be free using StrDispose

Method XmlDocument.GetXML
  local bstr:BSTR, pStr:PSTRING

  SetObject xcx
  mov bstr, NULL
  mov pStr, NULL
  OCall xcx.SaveToXML, addr bstr
  .if bstr != NULL
    mov pStr, $invoke(BStr2NewStr, bstr)
    invoke BStrDispose, bstr
  .endif
  mov xax, pStr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.Init
; Purpose:    Initializes the object
; Arguments:  Arg1: -> Owner.
; Return:     Nothing.

Method XmlDocument.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke CoCreateInstance, addr CLSID_DOMDocument, NULL, \
                           CLSCTX_INPROC_SERVER or CLSCTX_LOCAL_SERVER, \
                           addr IID_IXMLDOMDocument, addr [xsi].pDocument
  ICall [xsi].pDocument::IXMLDOMDocument.put_async, VARIANT_FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.Load
; Purpose:    Load the document from a stream (XML text as WIDE string).
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     eax = Error code.
; Note:       COM must be initialized.

Method XmlDocument.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  local bIsSuccessful:VARIANT_BOOL, bstrXml:BSTR

  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo                   ;Load ancestor object
  .if [xsi].pDocument == NULL
    OCall xsi.Init, [xsi].pOwner                        ;Create the DOM document
  .endif
  xor edi, edi                                          ;OBJ_OK
  OCall pStream::Stream.StrRead                         ;xax -> WIDE XML text or NULL
  mov xbx, xax
  .if xbx != NULL
    .if [xsi].pDocument != NULL && CHRW ptr [xbx] != 0  ;An empty document has no text
      invoke SysAllocString, xbx
      .if xax != NULL
        mov bstrXml, xax
        ICall [xsi].pDocument::IXMLDOMDocument.loadXML, bstrXml, addr bIsSuccessful
        invoke SysFreeString, bstrXml
        OCall [xsi].DocumentElement::XmlNode.Done       ;Release the previous element
        mov [xsi].DocumentElement.pNode, $OCall(xsi.GetDocumentElement)
        .if bIsSuccessful != VARIANT_TRUE
          mov edi, STM_READ_ERROR
        .endif
      .endif
    .endif
    invoke StrDispose, xbx
  .endif
  .if edi != OBJ_OK
    OCall xsi.ErrorReport, NULL, edi
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.LoadFromFile
; Purpose:    Load XML data from a file.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE or FALSE if failed.
; Notes:      - The encoding is taken from the BOM or from the XML declaration. The default is UTF-8.
;             - If this fails, the content is read as ANSI text (system code page).

Method XmlDocument.LoadFromFile, uses xsi, pFileName:PSTRING
  local hFile:HANDLE, dReadBytes:DWORD, dSize:DWORD, dResult:DWORD
  local SafeArr:SAFEARRAY, var:VARIANT, bIsSuccessful:VARIANT_BOOL
  local pBuffer:PSTRINGA, pStringW:PSTRINGW

  SetObject xsi
  mov dResult, FALSE
  invoke CreateFile, pFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,\
                     FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    invoke GetFileSize, hFile, NULL
    mov dSize, eax
    .if eax != INVALID_FILE_SIZE
      inc eax                                           ;Add space for the ZTC
      MemAlloc eax
      .if xax != NULL
        mov pBuffer, xax
        mov dReadBytes, 0
        invoke ReadFile, hFile, pBuffer, dSize, addr dReadBytes, NULL
        .if eax != FALSE
          mov xcx, pBuffer
          mov eax, dReadBytes
          mov CHRA ptr [xcx + xax], 0                   ;Set the ZTC

          ;Byte array on the stack that uses the buffer as data
          mov SafeArr.pvData, xcx
          mov SafeArr.rgsabound[0].cElements, eax
          mov SafeArr.rgsabound[0].lLbound, 0
          mov SafeArr.cDims, 1
          mov SafeArr.fFeatures, FADF_AUTO or FADF_FIXEDSIZE
          mov SafeArr.cbElements, sizeof(BYTE)
          mov SafeArr.cLocks, 0
          mov var.vt, VT_ARRAY or VT_UI1
          lea xax, SafeArr
          mov var.parray, xax
          mov bIsSuccessful, VARIANT_FALSE
          ICall [xsi].pDocument::IXMLDOMDocument.load, var, addr bIsSuccessful
          .if bIsSuccessful == VARIANT_TRUE
            OCall [xsi].DocumentElement::XmlNode.Done   ;Release the previous element
            mov [xsi].DocumentElement.pNode, $OCall(xsi.GetDocumentElement)
            mov dResult, TRUE
          .else                                         ;Read it as ANSI text
            if TARGET_STR_TYPE eq STR_TYPE_ANSI
              mov dResult, $32($OCall(xsi.LoadFromXML, pBuffer))
            else
              mov pStringW, $invoke(StrA2NewStrW, pBuffer)
              .if xax != NULL
                mov dResult, $32($OCall(xsi.LoadFromXML, pStringW))
                invoke StrDispose, pStringW
              .endif
            endif
          .endif
        .else
          DbgWarning "Cannot read XML file"
        .endif
        MemFree pBuffer
      .else
        DbgWarning "Cannot allocate enough memory"
      .endif
    .endif
    invoke CloseHandle, hFile
  .else
    DbgWarning "Cannot open XML file"
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.LoadFromXML
; Purpose:    Load data from XML string.
; Arguments:  Arg1: -> XML data string.
; Return:     eax = TRUE or FALSE if failed.

Method XmlDocument.LoadFromXML, uses xsi, pXML:PSTRING
  local bIsSuccessful:VARIANT_BOOL, bstr:BSTR

  SetObject xsi
  mov bstr, $invoke(Str2NewBStr, pXML)
  ICall [xsi].pDocument::IXMLDOMDocument.loadXML, bstr, addr bIsSuccessful
  invoke BStrDispose, bstr
  OCall [xsi].DocumentElement::XmlNode.Done             ;Release the previous element
  mov [xsi].DocumentElement.pNode, $OCall(xsi.GetDocumentElement)
  xor eax, eax
  cmp bIsSuccessful, VARIANT_TRUE
  setz al
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.SaveToFile
; Purpose:    Save document to a file.
; Arguments:  Arg1: -> File name.
; Return:     Nothing.

Method XmlDocument.SaveToFile, uses xsi, pFileName:PSTRING
  local var:VARIANT, hResult:HRESULT

  SetObject xsi
  invoke VariantInit, addr var
  mov var.vt, VT_BSTR
  mov var.bstrVal, $invoke(Str2NewBStr, pFileName)
  ICall [xsi].pDocument::IXMLDOMDocument.save, var
  mov hResult, eax
  invoke VariantClear, addr var
  mov eax, hResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.SaveToXML
; Purpose:    Return a string containing the XML data.
; Arguments:  Arg1: -> Destination BSTR.
; Return:     Nothing.

Method XmlDocument.SaveToXML,, pBstr:ptr BSTR
  SetObject xcx
  ICall [xcx].pDocument::IXMLDOMDocument.get_xml, pBstr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.Store
; Purpose:    Store the document in a stream (XML text as WIDE string).
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method XmlDocument.Store, uses xsi, pStream:$ObjPtr(Stream)
  local bstr:BSTR

  SetObject xsi
  ACall xsi.Store, pStream                              ;Store ancestor object
  mov bstr, NULL
  .if [xsi].pDocument != NULL
    OCall xsi.SaveToXML, addr bstr
  .endif
  OCall pStream::Stream.StrWriteW, bstr                 ;NULL writes an empty entry
  .if bstr != NULL
    invoke SysFreeString, bstr
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     XmlDocument.SetXML
; Purpose:    Load the XML data string.
; Arguments:  Arg1: -> XML data string.
; Return:     Nothing.

Method XmlDocument.SetXML,, pXML:PSTRING
  SetObject xcx
  OCall xcx::XmlDocument.LoadFromXML, pXML
MethodEnd

endif
