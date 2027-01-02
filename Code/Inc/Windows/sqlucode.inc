;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\sqlucode.h
;             Created on (UTC) 21/06/2021 18:00:30
;             Last modified on (UTC) 21/06/2021 18:00:30

ifndef __SQLUCODE
  __SQLUCODE equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ;[...]
    include sqlext.inc
    SQL_WCHAR equ (- 8)
    SQL_WVARCHAR equ (- 9)
    SQL_WLONGVARCHAR equ (- 10)
    SQL_C_WCHAR equ <SQL_WCHAR>
    ifdef UNICODE
      SQL_C_TCHAR equ <SQL_C_WCHAR>
    else
      ifndef SQL_C_TCHAR
      SQL_C_TCHAR equ <SQL_C_CHAR>
      endif
    endif
    SQL_SQLSTATE_SIZEW equ 10
    ifdef _WIN64
      @ProtoOnce SQLColAttributeW, <WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :SQLUSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLLEN>
    else
      @ProtoOnce SQLColAttributeW, <WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :SQLUSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT, :SQLPOINTER>
    endif
    SQLColAttributesW proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :SQLUSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLLEN
    SQLConnectW proto WIN_STD_CALL_CONV :SQLHDBC, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLDescribeColW proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLULEN, :ptr SQLSMALLINT, :ptr SQLSMALLINT
    SQLErrorW proto WIN_STD_CALL_CONV :SQLHENV, :SQLHDBC, :SQLHSTMT, :ptr SQLWCHAR, :ptr SQLINTEGER, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLExecDirectW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLINTEGER
    SQLGetConnectAttrW proto WIN_STD_CALL_CONV :SQLHDBC, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER, :ptr SQLINTEGER
    SQLGetCursorNameW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    if (ODBCVER ge 0300h)
      SQLSetDescFieldW proto WIN_STD_CALL_CONV :SQLHDESC, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLINTEGER
      SQLGetDescFieldW proto WIN_STD_CALL_CONV :SQLHDESC, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLINTEGER, :ptr SQLINTEGER
      SQLGetDescRecW proto WIN_STD_CALL_CONV :SQLHDESC, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLLEN, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT
      SQLGetDiagFieldW proto WIN_STD_CALL_CONV :SQLSMALLINT, :SQLHANDLE, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT
      SQLGetDiagRecW proto WIN_STD_CALL_CONV :SQLSMALLINT, :SQLHANDLE, :SQLSMALLINT, :ptr SQLWCHAR, :ptr SQLINTEGER, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    endif
    SQLPrepareW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLINTEGER
    SQLSetConnectAttrW proto WIN_STD_CALL_CONV :SQLHDBC, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER
    SQLSetCursorNameW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLColumnsW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLGetConnectOptionW proto WIN_STD_CALL_CONV :SQLHDBC, :SQLUSMALLINT, :SQLPOINTER
    SQLGetInfoW proto WIN_STD_CALL_CONV :SQLHDBC, :SQLUSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLGetTypeInfoW proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLSMALLINT
    SQLSetConnectOptionW proto WIN_STD_CALL_CONV :SQLHDBC, :SQLUSMALLINT, :SQLULEN
    SQLSpecialColumnsW proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :SQLUSMALLINT, :SQLUSMALLINT
    SQLStatisticsW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :SQLUSMALLINT, :SQLUSMALLINT
    SQLTablesW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLDataSourcesW proto WIN_STD_CALL_CONV :SQLHENV, :SQLUSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLDriverConnectW proto WIN_STD_CALL_CONV :SQLHDBC, :SQLHWND, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :SQLUSMALLINT
    SQLBrowseConnectW proto WIN_STD_CALL_CONV :SQLHDBC, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLColumnPrivilegesW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLGetStmtAttrW proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER, :ptr SQLINTEGER
    SQLSetStmtAttrW proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER
    SQLForeignKeysW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLNativeSqlW proto WIN_STD_CALL_CONV :SQLHDBC, :ptr SQLWCHAR, :SQLINTEGER, :ptr SQLWCHAR, :SQLINTEGER, :ptr SQLINTEGER
    SQLPrimaryKeysW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLProcedureColumnsW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLProceduresW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLTablePrivilegesW proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT
    SQLDriversW proto WIN_STD_CALL_CONV :SQLHENV, :SQLUSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLWCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    ifdef _WIN64
      @ProtoOnce SQLColAttributeA, <WIN_STD_CALL_CONV :SQLHSTMT, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLLEN>
    else
      @ProtoOnce SQLColAttributeA, <WIN_STD_CALL_CONV :SQLHSTMT, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT, :SQLPOINTER>
    endif
    SQLColAttributesA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :SQLUSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLLEN
    SQLConnectA proto WIN_STD_CALL_CONV :SQLHDBC, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLDescribeColA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLULEN, :ptr SQLSMALLINT, :ptr SQLSMALLINT
    SQLErrorA proto WIN_STD_CALL_CONV :SQLHENV, :SQLHDBC, :SQLHSTMT, :ptr SQLCHAR, :ptr SQLINTEGER, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLExecDirectA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLINTEGER
    SQLGetConnectAttrA proto WIN_STD_CALL_CONV :SQLHDBC, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER, :ptr SQLINTEGER
    SQLGetCursorNameA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    if (ODBCVER ge 0300h)
      SQLGetDescFieldA proto WIN_STD_CALL_CONV :SQLHDESC, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLINTEGER, :ptr SQLINTEGER
      SQLGetDescRecA proto WIN_STD_CALL_CONV :SQLHDESC, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLLEN, :ptr SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLSMALLINT
      SQLGetDiagFieldA proto WIN_STD_CALL_CONV :SQLSMALLINT, :SQLHANDLE, :SQLSMALLINT, :SQLSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT
      SQLGetDiagRecA proto WIN_STD_CALL_CONV :SQLSMALLINT, :SQLHANDLE, :SQLSMALLINT, :ptr SQLCHAR, :ptr SQLINTEGER, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
      SQLGetStmtAttrA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER, :ptr SQLINTEGER
    endif
    SQLGetTypeInfoA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLSMALLINT
    SQLPrepareA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLINTEGER
    SQLSetConnectAttrA proto WIN_STD_CALL_CONV :SQLHDBC, :SQLINTEGER, :SQLPOINTER, :SQLINTEGER
    SQLSetCursorNameA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT
    SQLColumnsA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLGetConnectOptionA proto WIN_STD_CALL_CONV :SQLHDBC, :SQLUSMALLINT, :SQLPOINTER
    SQLGetInfoA proto WIN_STD_CALL_CONV :SQLHDBC, :SQLUSMALLINT, :SQLPOINTER, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLGetStmtOptionA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :SQLPOINTER
    SQLSetConnectOptionA proto WIN_STD_CALL_CONV :SQLHDBC, :SQLUSMALLINT, :SQLULEN
    SQLSetStmtOptionA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :SQLULEN
    SQLSpecialColumnsA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :SQLUSMALLINT, :SQLUSMALLINT
    SQLStatisticsA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :SQLUSMALLINT, :SQLUSMALLINT
    SQLTablesA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLDataSourcesA proto WIN_STD_CALL_CONV :SQLHENV, :SQLUSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLDriverConnectA proto WIN_STD_CALL_CONV :SQLHDBC, :SQLHWND, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :SQLUSMALLINT
    SQLBrowseConnectA proto WIN_STD_CALL_CONV :SQLHDBC, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    SQLColumnPrivilegesA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLDescribeParamA proto WIN_STD_CALL_CONV :SQLHSTMT, :SQLUSMALLINT, :ptr SQLSMALLINT, :ptr SQLUINTEGER, :ptr SQLSMALLINT, :ptr SQLSMALLINT
    SQLForeignKeysA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLNativeSqlA proto WIN_STD_CALL_CONV :SQLHDBC, :ptr SQLCHAR, :SQLINTEGER, :ptr SQLCHAR, :SQLINTEGER, :ptr SQLINTEGER
    SQLPrimaryKeysA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLProcedureColumnsA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLProceduresA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLTablePrivilegesA proto WIN_STD_CALL_CONV :SQLHSTMT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT
    SQLDriversA proto WIN_STD_CALL_CONV :SQLHENV, :SQLUSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT, :ptr SQLCHAR, :SQLSMALLINT, :ptr SQLSMALLINT
    ifndef SQL_NOUNICODEMAP
      ifdef UNICODE
        ifndef SQLColAttribute
        SQLColAttribute equ <SQLColAttributeW>
        endif
        ifndef SQLColAttributes
        SQLColAttributes equ <SQLColAttributesW>
        endif
        ifndef SQLConnect
        SQLConnect equ <SQLConnectW>
        endif
        ifndef SQLDescribeCol
        SQLDescribeCol equ <SQLDescribeColW>
        endif
        ifndef SQLError
        SQLError equ <SQLErrorW>
        endif
        ifndef SQLExecDirect
        SQLExecDirect equ <SQLExecDirectW>
        endif
        ifndef SQLGetConnectAttr
        SQLGetConnectAttr equ <SQLGetConnectAttrW>
        endif
        ifndef SQLGetCursorName
        SQLGetCursorName equ <SQLGetCursorNameW>
        endif
        ifndef SQLGetDescField
        SQLGetDescField equ <SQLGetDescFieldW>
        endif
        ifndef SQLGetDescRec
        SQLGetDescRec equ <SQLGetDescRecW>
        endif
        ifndef SQLGetDiagField
        SQLGetDiagField equ <SQLGetDiagFieldW>
        endif
        ifndef SQLGetDiagRec
        SQLGetDiagRec equ <SQLGetDiagRecW>
        endif
        ifndef SQLPrepare
        SQLPrepare equ <SQLPrepareW>
        endif
        ifndef SQLSetConnectAttr
        SQLSetConnectAttr equ <SQLSetConnectAttrW>
        endif
        ifndef SQLSetCursorName
        SQLSetCursorName equ <SQLSetCursorNameW>
        endif
        ifndef SQLSetDescField
        SQLSetDescField equ <SQLSetDescFieldW>
        endif
        ifndef SQLSetStmtAttr
        SQLSetStmtAttr equ <SQLSetStmtAttrW>
        endif
        ifndef SQLGetStmtAttr
        SQLGetStmtAttr equ <SQLGetStmtAttrW>
        endif
        ifndef SQLColumns
        SQLColumns equ <SQLColumnsW>
        endif
        ifndef SQLGetConnectOption
        SQLGetConnectOption equ <SQLGetConnectOptionW>
        endif
        ifndef SQLGetInfo
        SQLGetInfo equ <SQLGetInfoW>
        endif
        ifndef SQLGetTypeInfo
        SQLGetTypeInfo equ <SQLGetTypeInfoW>
        endif
        ifndef SQLSetConnectOption
        SQLSetConnectOption equ <SQLSetConnectOptionW>
        endif
        ifndef SQLSpecialColumns
        SQLSpecialColumns equ <SQLSpecialColumnsW>
        endif
        ifndef SQLStatistics
        SQLStatistics equ <SQLStatisticsW>
        endif
        ifndef SQLTables
        SQLTables equ <SQLTablesW>
        endif
        ifndef SQLDataSources
        SQLDataSources equ <SQLDataSourcesW>
        endif
        ifndef SQLDriverConnect
        SQLDriverConnect equ <SQLDriverConnectW>
        endif
        ifndef SQLBrowseConnect
        SQLBrowseConnect equ <SQLBrowseConnectW>
        endif
        ifndef SQLColumnPrivileges
        SQLColumnPrivileges equ <SQLColumnPrivilegesW>
        endif
        ifndef SQLForeignKeys
        SQLForeignKeys equ <SQLForeignKeysW>
        endif
        ifndef SQLNativeSql
        SQLNativeSql equ <SQLNativeSqlW>
        endif
        ifndef SQLPrimaryKeys
        SQLPrimaryKeys equ <SQLPrimaryKeysW>
        endif
        ifndef SQLProcedureColumns
        SQLProcedureColumns equ <SQLProcedureColumnsW>
        endif
        ifndef SQLProcedures
        SQLProcedures equ <SQLProceduresW>
        endif
        ifndef SQLTablePrivileges
        SQLTablePrivileges equ <SQLTablePrivilegesW>
        endif
        ifndef SQLDrivers
        SQLDrivers equ <SQLDriversW>
        endif
      endif
    endif
    ;[...]
  endif
endif
