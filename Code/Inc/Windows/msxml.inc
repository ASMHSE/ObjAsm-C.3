;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\msxml.h
;             Created on (UTC) 11/09/2021 17:32:04
;             Last modified on (UTC) 11/09/2021 17:32:04

ifndef __REQUIRED_RPCNDR_H_VERSION__
  ifndef __REQUIRED_RPCNDR_H_VERSION__
  __REQUIRED_RPCNDR_H_VERSION__ equ 500
  endif
endif
ifndef __REQUIRED_RPCSAL_H_VERSION__
  ifndef __REQUIRED_RPCSAL_H_VERSION__
  __REQUIRED_RPCSAL_H_VERSION__ equ 100
  endif
endif
include rpc.inc
include rpcndr.inc
ifndef __RPCNDR_H_VERSION__
  .err <this stub requires an updated version of < rpcndr.h >>
endif
ifndef __msxml_h__
  __msxml_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IXMLDOMImplementation_FWD_DEFINED__
    __IXMLDOMImplementation_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMNode_FWD_DEFINED__
    __IXMLDOMNode_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMDocumentFragment_FWD_DEFINED__
    __IXMLDOMDocumentFragment_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMDocument_FWD_DEFINED__
    __IXMLDOMDocument_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMNodeList_FWD_DEFINED__
    __IXMLDOMNodeList_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMNamedNodeMap_FWD_DEFINED__
    __IXMLDOMNamedNodeMap_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMCharacterData_FWD_DEFINED__
    __IXMLDOMCharacterData_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMAttribute_FWD_DEFINED__
    __IXMLDOMAttribute_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMElement_FWD_DEFINED__
    __IXMLDOMElement_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMText_FWD_DEFINED__
    __IXMLDOMText_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMComment_FWD_DEFINED__
    __IXMLDOMComment_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMProcessingInstruction_FWD_DEFINED__
    __IXMLDOMProcessingInstruction_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMCDATASection_FWD_DEFINED__
    __IXMLDOMCDATASection_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMDocumentType_FWD_DEFINED__
    __IXMLDOMDocumentType_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMNotation_FWD_DEFINED__
    __IXMLDOMNotation_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMEntity_FWD_DEFINED__
    __IXMLDOMEntity_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMEntityReference_FWD_DEFINED__
    __IXMLDOMEntityReference_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDOMParseError_FWD_DEFINED__
    __IXMLDOMParseError_FWD_DEFINED__ equ <>
  endif
  ifndef __IXTLRuntime_FWD_DEFINED__
    __IXTLRuntime_FWD_DEFINED__ equ <>
  endif
  ifndef __XMLDOMDocumentEvents_FWD_DEFINED__
    __XMLDOMDocumentEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __DOMDocument_FWD_DEFINED__
    __DOMDocument_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DOMFreeThreadedDocument_FWD_DEFINED__
    __DOMFreeThreadedDocument_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IXMLHttpRequest_FWD_DEFINED__
    __IXMLHttpRequest_FWD_DEFINED__ equ <>
  endif
  ifndef __XMLHTTPRequest_FWD_DEFINED__
    __XMLHTTPRequest_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IXMLDSOControl_FWD_DEFINED__
    __IXMLDSOControl_FWD_DEFINED__ equ <>
  endif
  ifndef __XMLDSOControl_FWD_DEFINED__
    __XMLDSOControl_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IXMLElementCollection_FWD_DEFINED__
    __IXMLElementCollection_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDocument_FWD_DEFINED__
    __IXMLDocument_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLDocument2_FWD_DEFINED__
    __IXMLDocument2_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLElement_FWD_DEFINED__
    __IXMLElement_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLElement2_FWD_DEFINED__
    __IXMLElement2_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLAttribute_FWD_DEFINED__
    __IXMLAttribute_FWD_DEFINED__ equ <>
  endif
  ifndef __IXMLError_FWD_DEFINED__
    __IXMLError_FWD_DEFINED__ equ <>
  endif
  ifndef __XMLDocument_FWD_DEFINED__
    __XMLDocument_FWD_DEFINED__ equ <>
    ;[...]
  endif
  include unknwn.inc
  include objidl.inc
  include oaidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    XML_ERROR struct @Align
      _nLine DWORD ?
      _pchBuf BSTR ?
      _cchBuf DWORD ?
      _ich DWORD ?
      _pszFound BSTR ?
      _pszExpected BSTR ?
      _reserved1 DWORD ?
      _reserved2 DWORD ?
    XML_ERROR ends
    _xml_error typedef XML_ERROR
    externdef __MIDL_itf_msxml_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_msxml_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __MSXML_LIBRARY_DEFINED__
      __MSXML_LIBRARY_DEFINED__ equ <>
      include winapifamily.inc
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
        DOMNodeType typedef SDWORD
        NODE_INVALID equ 0
        NODE_ELEMENT equ (NODE_INVALID + 1)
        NODE_ATTRIBUTE equ (NODE_ELEMENT + 1)
        NODE_TEXT equ (NODE_ATTRIBUTE + 1)
        NODE_CDATA_SECTION equ (NODE_TEXT + 1)
        NODE_ENTITY_REFERENCE equ (NODE_CDATA_SECTION + 1)
        NODE_ENTITY equ (NODE_ENTITY_REFERENCE + 1)
        NODE_PROCESSING_INSTRUCTION equ (NODE_ENTITY + 1)
        NODE_COMMENT equ (NODE_PROCESSING_INSTRUCTION + 1)
        NODE_DOCUMENT equ (NODE_COMMENT + 1)
        NODE_DOCUMENT_TYPE equ (NODE_DOCUMENT + 1)
        NODE_DOCUMENT_FRAGMENT equ (NODE_DOCUMENT_TYPE + 1)
        NODE_NOTATION equ (NODE_DOCUMENT_FRAGMENT + 1)
        tagDOMNodeType typedef DOMNodeType

      endif
      include winapifamily.inc
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
      endif
      XMLELEM_TYPE typedef SDWORD
      XMLELEMTYPE_ELEMENT equ 0
      XMLELEMTYPE_TEXT equ (XMLELEMTYPE_ELEMENT + 1)
      XMLELEMTYPE_COMMENT equ (XMLELEMTYPE_TEXT + 1)
      XMLELEMTYPE_DOCUMENT equ (XMLELEMTYPE_COMMENT + 1)
      XMLELEMTYPE_DTD equ (XMLELEMTYPE_DOCUMENT + 1)
      XMLELEMTYPE_PI equ (XMLELEMTYPE_DTD + 1)
      XMLELEMTYPE_OTHER equ (XMLELEMTYPE_PI + 1)
      tagXMLEMEM_TYPE typedef XMLELEM_TYPE

      externdef LIBID_MSXML:IID
      ifndef __IXMLDOMImplementation_INTERFACE_DEFINED__
        __IXMLDOMImplementation_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMImplementation:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMImplementation, IDispatch, <2933BF8F-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD hasFeature, BSTR, BSTR, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMNode_INTERFACE_DEFINED__
        __IXMLDOMNode_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMNode:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMNode, IDispatch, <2933BF80-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_nodeName, ptr BSTR
          COM_MTD_STD get_nodeValue, ptr VARIANT
          COM_MTD_STD put_nodeValue, VARIANT
          COM_MTD_STD get_nodeType, ptr DOMNodeType
          COM_MTD_STD get_parentNode, ptr ptr IXMLDOMNode
          COM_MTD_STD get_childNodes, ptr ptr IXMLDOMNodeList
          COM_MTD_STD get_firstChild, ptr ptr IXMLDOMNode
          COM_MTD_STD get_lastChild, ptr ptr IXMLDOMNode
          COM_MTD_STD get_previousSibling, ptr ptr IXMLDOMNode
          COM_MTD_STD get_nextSibling, ptr ptr IXMLDOMNode
          COM_MTD_STD get_attributes, ptr ptr IXMLDOMNamedNodeMap
          COM_MTD_STD insertBefore, ptr IXMLDOMNode, VARIANT, ptr ptr IXMLDOMNode
          COM_MTD_STD replaceChild, ptr IXMLDOMNode, ptr IXMLDOMNode, ptr ptr IXMLDOMNode
          COM_MTD_STD removeChild, ptr IXMLDOMNode, ptr ptr IXMLDOMNode
          COM_MTD_STD appendChild, ptr IXMLDOMNode, ptr ptr IXMLDOMNode
          COM_MTD_STD hasChildNodes, ptr VARIANT_BOOL
          COM_MTD_STD get_ownerDocument, ptr ptr IXMLDOMDocument
          COM_MTD_STD cloneNode, VARIANT_BOOL, ptr ptr IXMLDOMNode
          COM_MTD_STD get_nodeTypeString, ptr BSTR
          COM_MTD_STD get_text, ptr BSTR
          COM_MTD_STD put_text, BSTR
          COM_MTD_STD get_specified, ptr VARIANT_BOOL
          COM_MTD_STD get_definition, ptr ptr IXMLDOMNode
          COM_MTD_STD get_nodeTypedValue, ptr VARIANT
          COM_MTD_STD put_nodeTypedValue, VARIANT
          COM_MTD_STD get_dataType, ptr VARIANT
          COM_MTD_STD put_dataType, BSTR
          COM_MTD_STD get_xml, ptr BSTR
          COM_MTD_STD transformNode, ptr IXMLDOMNode, ptr BSTR
          COM_MTD_STD selectNodes, BSTR, ptr ptr IXMLDOMNodeList
          COM_MTD_STD selectSingleNode, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD get_parsed, ptr VARIANT_BOOL
          COM_MTD_STD get_namespaceURI, ptr BSTR
          COM_MTD_STD get_prefix, ptr BSTR
          COM_MTD_STD get_baseName, ptr BSTR
          COM_MTD_STD transformNodeToObject, ptr IXMLDOMNode, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMDocumentFragment_INTERFACE_DEFINED__
        __IXMLDOMDocumentFragment_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMDocumentFragment:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMDocumentFragment, IXMLDOMNode, <3efaa413-272f-11d2-836f-0000f87a7782>
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMDocument_INTERFACE_DEFINED__
        __IXMLDOMDocument_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMDocument:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMDocument, IXMLDOMNode, <2933BF81-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_doctype, ptr ptr IXMLDOMDocumentType
          COM_MTD_STD get_implementation, ptr ptr IXMLDOMImplementation
          COM_MTD_STD get_documentElement, ptr ptr IXMLDOMElement
          COM_MTD_STD putref_documentElement, ptr IXMLDOMElement
          COM_MTD_STD createElement, BSTR, ptr ptr IXMLDOMElement
          COM_MTD_STD createDocumentFragment, ptr ptr IXMLDOMDocumentFragment
          COM_MTD_STD createTextNode, BSTR, ptr ptr IXMLDOMText
          COM_MTD_STD createComment, BSTR, ptr ptr IXMLDOMComment
          COM_MTD_STD createCDATASection, BSTR, ptr ptr IXMLDOMCDATASection
          COM_MTD_STD createProcessingInstruction, BSTR, BSTR, ptr ptr IXMLDOMProcessingInstruction
          COM_MTD_STD createAttribute, BSTR, ptr ptr IXMLDOMAttribute
          COM_MTD_STD createEntityReference, BSTR, ptr ptr IXMLDOMEntityReference
          COM_MTD_STD getElementsByTagName, BSTR, ptr ptr IXMLDOMNodeList
          COM_MTD_STD createNode, VARIANT, BSTR, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD nodeFromID, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD load, VARIANT, ptr VARIANT_BOOL
          COM_MTD_STD get_readyState, ptr SDWORD
          COM_MTD_STD get_parseError, ptr ptr IXMLDOMParseError
          COM_MTD_STD get_url, ptr BSTR
          COM_MTD_STD get_async, ptr VARIANT_BOOL
          COM_MTD_STD put_async, VARIANT_BOOL
          COM_MTD_STD abort
          COM_MTD_STD loadXML, BSTR, ptr VARIANT_BOOL
          COM_MTD_STD save, VARIANT
          COM_MTD_STD get_validateOnParse, ptr VARIANT_BOOL
          COM_MTD_STD put_validateOnParse, VARIANT_BOOL
          COM_MTD_STD get_resolveExternals, ptr VARIANT_BOOL
          COM_MTD_STD put_resolveExternals, VARIANT_BOOL
          COM_MTD_STD get_preserveWhiteSpace, ptr VARIANT_BOOL
          COM_MTD_STD put_preserveWhiteSpace, VARIANT_BOOL
          COM_MTD_STD put_onreadystatechange, VARIANT
          COM_MTD_STD put_ondataavailable, VARIANT
          COM_MTD_STD put_ontransformnode, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMNodeList_INTERFACE_DEFINED__
        __IXMLDOMNodeList_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMNodeList:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMNodeList, IDispatch, <2933BF82-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_item, SDWORD, ptr ptr IXMLDOMNode
          COM_MTD_STD get_length, ptr SDWORD
          COM_MTD_STD nextNode, ptr ptr IXMLDOMNode
          COM_MTD_STD reset
          COM_MTD_STD get__newEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMNamedNodeMap_INTERFACE_DEFINED__
        __IXMLDOMNamedNodeMap_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMNamedNodeMap:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMNamedNodeMap, IDispatch, <2933BF83-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD getNamedItem, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD setNamedItem, ptr IXMLDOMNode, ptr ptr IXMLDOMNode
          COM_MTD_STD removeNamedItem, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD get_item, SDWORD, ptr ptr IXMLDOMNode
          COM_MTD_STD get_length, ptr SDWORD
          COM_MTD_STD getQualifiedItem, BSTR, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD removeQualifiedItem, BSTR, BSTR, ptr ptr IXMLDOMNode
          COM_MTD_STD nextNode, ptr ptr IXMLDOMNode
          COM_MTD_STD reset
          COM_MTD_STD get__newEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMCharacterData_INTERFACE_DEFINED__
        __IXMLDOMCharacterData_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMCharacterData:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMCharacterData, IXMLDOMNode, <2933BF84-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_data, ptr BSTR
          COM_MTD_STD put_data, BSTR
          COM_MTD_STD get_length, ptr SDWORD
          COM_MTD_STD substringData, SDWORD, SDWORD, ptr BSTR
          COM_MTD_STD appendData, BSTR
          COM_MTD_STD insertData, SDWORD, BSTR
          COM_MTD_STD deleteData, SDWORD, SDWORD
          COM_MTD_STD replaceData, SDWORD, SDWORD, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMAttribute_INTERFACE_DEFINED__
        __IXMLDOMAttribute_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMAttribute:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMAttribute, IXMLDOMNode, <2933BF85-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_name, ptr BSTR
          COM_MTD_STD get_value, ptr VARIANT
          COM_MTD_STD put_value, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMElement_INTERFACE_DEFINED__
        __IXMLDOMElement_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMElement:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMElement, IXMLDOMNode, <2933BF86-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_tagName, ptr BSTR
          COM_MTD_STD getAttribute, BSTR, ptr VARIANT
          COM_MTD_STD setAttribute, BSTR, VARIANT
          COM_MTD_STD removeAttribute, BSTR
          COM_MTD_STD getAttributeNode, BSTR, ptr ptr IXMLDOMAttribute
          COM_MTD_STD setAttributeNode, ptr IXMLDOMAttribute, ptr ptr IXMLDOMAttribute
          COM_MTD_STD removeAttributeNode, ptr IXMLDOMAttribute, ptr ptr IXMLDOMAttribute
          COM_MTD_STD getElementsByTagName, BSTR, ptr ptr IXMLDOMNodeList
          COM_MTD_STD normalize
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMText_INTERFACE_DEFINED__
        __IXMLDOMText_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMText:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMText, IXMLDOMCharacterData, <2933BF87-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD splitText, SDWORD, ptr ptr IXMLDOMText
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMComment_INTERFACE_DEFINED__
        __IXMLDOMComment_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMComment:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMComment, IXMLDOMCharacterData, <2933BF88-7B36-11d2-B20E-00C04F983E60>
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMProcessingInstruction_INTERFACE_DEFINED__
        __IXMLDOMProcessingInstruction_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMProcessingInstruction:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMProcessingInstruction, IXMLDOMNode, <2933BF89-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_target, ptr BSTR
          COM_MTD_STD get_data, ptr BSTR
          COM_MTD_STD put_data, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMCDATASection_INTERFACE_DEFINED__
        __IXMLDOMCDATASection_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMCDATASection:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMCDATASection, IXMLDOMText, <2933BF8A-7B36-11d2-B20E-00C04F983E60>
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMDocumentType_INTERFACE_DEFINED__
        __IXMLDOMDocumentType_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMDocumentType:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMDocumentType, IXMLDOMNode, <2933BF8B-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_name, ptr BSTR
          COM_MTD_STD get_entities, ptr ptr IXMLDOMNamedNodeMap
          COM_MTD_STD get_notations, ptr ptr IXMLDOMNamedNodeMap
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMNotation_INTERFACE_DEFINED__
        __IXMLDOMNotation_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMNotation:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMNotation, IXMLDOMNode, <2933BF8C-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_publicId, ptr VARIANT
          COM_MTD_STD get_systemId, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMEntity_INTERFACE_DEFINED__
        __IXMLDOMEntity_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMEntity:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMEntity, IXMLDOMNode, <2933BF8D-7B36-11d2-B20E-00C04F983E60>
          COM_MTD_STD get_publicId, ptr VARIANT
          COM_MTD_STD get_systemId, ptr VARIANT
          COM_MTD_STD get_notationName, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMEntityReference_INTERFACE_DEFINED__
        __IXMLDOMEntityReference_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMEntityReference:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMEntityReference, IXMLDOMNode, <2933BF8E-7B36-11d2-B20E-00C04F983E60>
        COM_INTERFACE_END
      endif
      ifndef __IXMLDOMParseError_INTERFACE_DEFINED__
        __IXMLDOMParseError_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDOMParseError:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDOMParseError, IDispatch, <3efaa426-272f-11d2-836f-0000f87a7782>
          COM_MTD_STD get_errorCode, ptr SDWORD
          COM_MTD_STD get_url, ptr BSTR
          COM_MTD_STD get_reason, ptr BSTR
          COM_MTD_STD get_srcText, ptr BSTR
          COM_MTD_STD get_line, ptr SDWORD
          COM_MTD_STD get_linepos, ptr SDWORD
          COM_MTD_STD get_filepos, ptr SDWORD
        COM_INTERFACE_END
      endif
      ifndef __IXTLRuntime_INTERFACE_DEFINED__
        __IXTLRuntime_INTERFACE_DEFINED__ equ <>
        externdef IID_IXTLRuntime:IID
        ;[...]
        COM_INTERFACE_BEG IXTLRuntime, IXMLDOMNode, <3efaa425-272f-11d2-836f-0000f87a7782>
          COM_MTD_STD uniqueID, ptr IXMLDOMNode, ptr SDWORD
          COM_MTD_STD depth, ptr IXMLDOMNode, ptr SDWORD
          COM_MTD_STD childNumber, ptr IXMLDOMNode, ptr SDWORD
          COM_MTD_STD ancestorChildNumber, BSTR, ptr IXMLDOMNode, ptr SDWORD
          COM_MTD_STD absoluteChildNumber, ptr IXMLDOMNode, ptr SDWORD
          COM_MTD_STD formatIndex, SDWORD, BSTR, ptr BSTR
          COM_MTD_STD formatNumber, REAL8, BSTR, ptr BSTR
          COM_MTD_STD formatDate, VARIANT, BSTR, VARIANT, ptr BSTR
          COM_MTD_STD formatTime, VARIANT, BSTR, VARIANT, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __XMLDOMDocumentEvents_DISPINTERFACE_DEFINED__
        __XMLDOMDocumentEvents_DISPINTERFACE_DEFINED__ equ <>
        externdef DIID_XMLDOMDocumentEvents:IID
        ;[...]
        COM_INTERFACE_BEG XMLDOMDocumentEvents, IDispatch, <3efaa427-272f-11d2-836f-0000f87a7782>
        COM_INTERFACE_END
      endif
      externdef CLSID_DOMDocument:CLSID
      ;[...]
      externdef CLSID_DOMFreeThreadedDocument:CLSID
      ifndef __IXMLHttpRequest_INTERFACE_DEFINED__
        __IXMLHttpRequest_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLHttpRequest:IID
        ;[...]
        COM_INTERFACE_BEG IXMLHttpRequest, IDispatch, <ED8C108D-4349-11D2-91A4-00C04F7969E8>
          COM_MTD_STD open, BSTR, BSTR, VARIANT, VARIANT, VARIANT
          COM_MTD_STD setRequestHeader, BSTR, BSTR
          COM_MTD_STD getResponseHeader, BSTR, ptr BSTR
          COM_MTD_STD getAllResponseHeaders, ptr BSTR
          COM_MTD_STD send, VARIANT
          COM_MTD_STD abort
          COM_MTD_STD get_status, ptr SDWORD
          COM_MTD_STD get_statusText, ptr BSTR
          COM_MTD_STD get_responseXML, ptr ptr IDispatch
          COM_MTD_STD get_responseText, ptr BSTR
          COM_MTD_STD get_responseBody, ptr VARIANT
          COM_MTD_STD get_responseStream, ptr VARIANT
          COM_MTD_STD get_readyState, ptr SDWORD
          COM_MTD_STD put_onreadystatechange, ptr IDispatch
        COM_INTERFACE_END
      endif
      externdef CLSID_XMLHTTPRequest:CLSID
      ;[...]
      ifndef __IXMLDSOControl_INTERFACE_DEFINED__
        __IXMLDSOControl_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDSOControl:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDSOControl, IDispatch, <310afa62-0575-11d2-9ca9-0060b0ec3d39>
          COM_MTD_STD get_XMLDocument, ptr ptr IXMLDOMDocument
          COM_MTD_STD put_XMLDocument, ptr IXMLDOMDocument
          COM_MTD_STD get_JavaDSOCompatible, ptr BOOL
          COM_MTD_STD put_JavaDSOCompatible, BOOL
          COM_MTD_STD get_readyState, ptr SDWORD
        COM_INTERFACE_END
      endif
      externdef CLSID_XMLDSOControl:CLSID
      ;[...]
      ifndef __IXMLElementCollection_INTERFACE_DEFINED__
        __IXMLElementCollection_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLElementCollection:IID
        ;[...]
        COM_INTERFACE_BEG IXMLElementCollection, IDispatch, <65725580-9B5D-11d0-9BFE-00C04FC99C8E>
          COM_MTD_STD put_length, SDWORD
          COM_MTD_STD get_length, ptr SDWORD
          COM_MTD_STD get__newEnum, ptr ptr IUnknown
          COM_MTD_STD item, VARIANT, VARIANT, ptr ptr IDispatch
        COM_INTERFACE_END
      endif
      ifndef __IXMLDocument_INTERFACE_DEFINED__
        __IXMLDocument_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDocument:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDocument, IDispatch, <F52E2B61-18A1-11d1-B105-00805F49916B>
          COM_MTD_STD get_root, ptr ptr IXMLElement
          COM_MTD_STD get_fileSize, ptr BSTR
          COM_MTD_STD get_fileModifiedDate, ptr BSTR
          COM_MTD_STD get_fileUpdatedDate, ptr BSTR
          COM_MTD_STD get_URL, ptr BSTR
          COM_MTD_STD put_URL, BSTR
          COM_MTD_STD get_mimeType, ptr BSTR
          COM_MTD_STD get_readyState, ptr SDWORD
          COM_MTD_STD get_charset, ptr BSTR
          COM_MTD_STD put_charset, BSTR
          COM_MTD_STD get_version, ptr BSTR
          COM_MTD_STD get_doctype, ptr BSTR
          COM_MTD_STD get_dtdURL, ptr BSTR
          COM_MTD_STD createElement, VARIANT, VARIANT, ptr ptr IXMLElement
        COM_INTERFACE_END
      endif
      ifndef __IXMLDocument2_INTERFACE_DEFINED__
        __IXMLDocument2_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLDocument2:IID
        ;[...]
        COM_INTERFACE_BEG IXMLDocument2, IDispatch, <2B8DE2FE-8D2D-11d1-B2FC-00C04FD915A9>
          COM_MTD_STD get_root, ptr ptr IXMLElement2
          COM_MTD_STD get_fileSize, ptr BSTR
          COM_MTD_STD get_fileModifiedDate, ptr BSTR
          COM_MTD_STD get_fileUpdatedDate, ptr BSTR
          COM_MTD_STD get_URL, ptr BSTR
          COM_MTD_STD put_URL, BSTR
          COM_MTD_STD get_mimeType, ptr BSTR
          COM_MTD_STD get_readyState, ptr SDWORD
          COM_MTD_STD get_charset, ptr BSTR
          COM_MTD_STD put_charset, BSTR
          COM_MTD_STD get_version, ptr BSTR
          COM_MTD_STD get_doctype, ptr BSTR
          COM_MTD_STD get_dtdURL, ptr BSTR
          COM_MTD_STD createElement, VARIANT, VARIANT, ptr ptr IXMLElement2
          COM_MTD_STD get_async, ptr VARIANT_BOOL
          COM_MTD_STD put_async, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IXMLElement_INTERFACE_DEFINED__
        __IXMLElement_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLElement:IID
        ;[...]
        COM_INTERFACE_BEG IXMLElement, IDispatch, <3F7F31AC-E15F-11d0-9C25-00C04FC99C8E>
          COM_MTD_STD get_tagName, ptr BSTR
          COM_MTD_STD put_tagName, BSTR
          COM_MTD_STD get_parent, ptr ptr IXMLElement
          COM_MTD_STD setAttribute, BSTR, VARIANT
          COM_MTD_STD getAttribute, BSTR, ptr VARIANT
          COM_MTD_STD removeAttribute, BSTR
          COM_MTD_STD get_children, ptr ptr IXMLElementCollection
          COM_MTD_STD get_type, ptr SDWORD
          COM_MTD_STD get_text, ptr BSTR
          COM_MTD_STD put_text, BSTR
          COM_MTD_STD addChild, ptr IXMLElement, SDWORD, SDWORD
          COM_MTD_STD removeChild, ptr IXMLElement
        COM_INTERFACE_END
      endif
      ifndef __IXMLElement2_INTERFACE_DEFINED__
        __IXMLElement2_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLElement2:IID
        ;[...]
        COM_INTERFACE_BEG IXMLElement2, IDispatch, <2B8DE2FF-8D2D-11d1-B2FC-00C04FD915A9>
          COM_MTD_STD get_tagName, ptr BSTR
          COM_MTD_STD put_tagName, BSTR
          COM_MTD_STD get_parent, ptr ptr IXMLElement2
          COM_MTD_STD setAttribute, BSTR, VARIANT
          COM_MTD_STD getAttribute, BSTR, ptr VARIANT
          COM_MTD_STD removeAttribute, BSTR
          COM_MTD_STD get_children, ptr ptr IXMLElementCollection
          COM_MTD_STD get_type, ptr SDWORD
          COM_MTD_STD get_text, ptr BSTR
          COM_MTD_STD put_text, BSTR
          COM_MTD_STD addChild, ptr IXMLElement2, SDWORD, SDWORD
          COM_MTD_STD removeChild, ptr IXMLElement2
          COM_MTD_STD get_attributes, ptr ptr IXMLElementCollection
        COM_INTERFACE_END
      endif
      ifndef __IXMLAttribute_INTERFACE_DEFINED__
        __IXMLAttribute_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLAttribute:IID
        ;[...]
        COM_INTERFACE_BEG IXMLAttribute, IDispatch, <D4D4A0FC-3B73-11d1-B2B4-00C04FB92596>
          COM_MTD_STD get_name, ptr BSTR
          COM_MTD_STD get_value, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __IXMLError_INTERFACE_DEFINED__
        __IXMLError_INTERFACE_DEFINED__ equ <>
        externdef IID_IXMLError:IID
        ;[...]
        COM_INTERFACE_BEG IXMLError, IUnknown, <948C5AD3-C58D-11d0-9C0B-00C04FC99C8E>
          COM_MTD_STD GetErrorInfo, ptr XML_ERROR
        COM_INTERFACE_END
      endif
      externdef CLSID_XMLDocument:CLSID
      ;[...]
    endif
  endif
  externdef __MIDL_itf_msxml_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_msxml_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
