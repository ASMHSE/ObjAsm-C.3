; ==================================================================================================
; Title:      SortedStrCollection.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of SortedStrCollectionA and SortedStrCollectionW objects.
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - SortedStrCollection can be used with and without a leading %.
;               - Include moved out of the if block (nesting level too deep in 32-bit).
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_ANSI
  SortedStrCollection textequ <SortedStrCollectionA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  SortedStrCollection textequ <SortedStrCollectionW>
else
  echo <Warning: incompatible TARGET_STR_TYPE>
endif

$Obj(SortedStrCollection) textequ $Obj(%SortedStrCollection)  ;Alias of the mangled object name

%include &ObjPath&&SortedStrCollection&.inc
