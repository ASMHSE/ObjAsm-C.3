;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\no_sal2.h
;             Created on (UTC) 27/11/2026 12:29:07
;             Last modified on (UTC) 11/09/2021 15:28:24

ifndef _NO_SAL_2_H_
  _NO_SAL_2_H_ equ <>
  ifdef _When_
  endif
  ifndef _When_
  _When_ macro c_, a
    exitm <>
  endm
  endif
  ifdef _At_
  endif
  ifndef _At_
  _At_ macro t, a
    exitm <>
  endm
  endif
  ifdef _At_buffer_
  endif
  ifndef _At_buffer_
  _At_buffer_ macro t, i, c_, a
    exitm <>
  endm
  endif
  ifdef _Group_
  endif
  ifndef _Group_
  _Group_ macro a
    exitm <>
  endm
  endif
  ifdef _Pre_
  endif
  ifndef _Pre_
  _Pre_ equ <>
  endif
  ifdef _Post_
  endif
  ifndef _Post_
  _Post_ equ <>
  endif
  ifdef _Deref_
  endif
  _Deref_ equ <>
  ifdef _Null_
  endif
  ifndef _Null_
  _Null_ equ <>
  endif
  ifdef _Notnull_
  endif
  ifndef _Notnull_
  _Notnull_ equ <>
  endif
  ifdef _Maybenull_
  endif
  ifndef _Maybenull_
  _Maybenull_ equ <>
  endif
  ifdef _Const_
  endif
  ifndef _Const_
  _Const_ equ <>
  endif
  ifdef _Check_return_
  endif
  ifndef _Check_return_
  _Check_return_ equ <>
  endif
  ifdef _Must_inspect_result_
  endif
  ifndef _Must_inspect_result_
  _Must_inspect_result_ equ <>
  endif
  ifdef _Pre_satisfies_
  endif
  ifndef _Pre_satisfies_
  _Pre_satisfies_ macro e
    exitm <>
  endm
  endif
  ifdef _Post_satisfies_
  endif
  ifndef _Post_satisfies_
  _Post_satisfies_ macro e
    exitm <>
  endm
  endif
  ifdef _Writable_elements_
  endif
  ifndef _Writable_elements_
  _Writable_elements_ macro s
    exitm <>
  endm
  endif
  ifdef _Writable_bytes_
  endif
  ifndef _Writable_bytes_
  _Writable_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Readable_elements_
  endif
  ifndef _Readable_elements_
  _Readable_elements_ macro s
    exitm <>
  endm
  endif
  ifdef _Readable_bytes_
  endif
  ifndef _Readable_bytes_
  _Readable_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Null_terminated_
  endif
  ifndef _Null_terminated_
  _Null_terminated_ equ <>
  endif
  ifdef _NullNull_terminated_
  endif
  ifndef _NullNull_terminated_
  _NullNull_terminated_ equ <>
  endif
  ifdef _Valid_
  endif
  ifndef _Valid_
  _Valid_ equ <>
  endif
  ifdef _Notvalid_
  endif
  ifndef _Notvalid_
  _Notvalid_ equ <>
  endif
  ifdef _Success_
  endif
  ifndef _Success_
  _Success_ macro c_
    exitm <>
  endm
  endif
  ifdef _Return_type_success_
  endif
  ifndef _Return_type_success_
  _Return_type_success_ macro c_
    exitm <>
  endm
  endif
  ifdef _On_failure_
  endif
  ifndef _On_failure_
  _On_failure_ macro a
    exitm <>
  endm
  endif
  ifdef _Always_
  endif
  ifndef _Always_
  _Always_ macro a
    exitm <>
  endm
  endif
  ifdef _Use_decl_annotations_
  endif
  ifndef _Use_decl_annotations_
  _Use_decl_annotations_ equ <>
  endif
  ifdef _Pre_defensive_
  endif
  ifndef _Pre_defensive_
  _Pre_defensive_ equ <>
  endif
  ifdef _Post_defensive_
  endif
  ifndef _Post_defensive_
  _Post_defensive_ equ <>
  endif
  ifdef _Pre_unknown_
  endif
  ifndef _Pre_unknown_
  _Pre_unknown_ equ <>
  endif
  ifdef _Acquires_lock_
  endif
  ifndef _Acquires_lock_
  _Acquires_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Releases_lock_
  endif
  ifndef _Releases_lock_
  _Releases_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Requires_lock_held_
  endif
  ifndef _Requires_lock_held_
  _Requires_lock_held_ macro e
    exitm <>
  endm
  endif
  ifdef _Requires_lock_not_held_
  endif
  ifndef _Requires_lock_not_held_
  _Requires_lock_not_held_ macro e
    exitm <>
  endm
  endif
  ifdef _Requires_no_locks_held_
  endif
  ifndef _Requires_no_locks_held_
  _Requires_no_locks_held_ equ <>
  endif
  ifdef _Guarded_by_
  endif
  ifndef _Guarded_by_
  _Guarded_by_ macro e
    exitm <>
  endm
  endif
  ifdef _Write_guarded_by_
  endif
  ifndef _Write_guarded_by_
  _Write_guarded_by_ macro e
    exitm <>
  endm
  endif
  ifdef _Interlocked_
  endif
  ifndef _Interlocked_
  _Interlocked_ equ <>
  endif
  ifdef _Post_same_lock_
  endif
  ifndef _Post_same_lock_
  _Post_same_lock_ macro e1, e2
    exitm <>
  endm
  endif
  ifdef _Benign_race_begin_
  endif
  ifndef _Benign_race_begin_
  _Benign_race_begin_ equ <>
  endif
  ifdef _Benign_race_end_
  endif
  ifndef _Benign_race_end_
  _Benign_race_end_ equ <>
  endif
  ifdef _No_competing_thread_
  endif
  ifndef _No_competing_thread_
  _No_competing_thread_ equ <>
  endif
  ifdef _No_competing_thread_begin_
  endif
  ifndef _No_competing_thread_begin_
  _No_competing_thread_begin_ equ <>
  endif
  ifdef _No_competing_thread_end_
  endif
  ifndef _No_competing_thread_end_
  _No_competing_thread_end_ equ <>
  endif
  ifdef _Acquires_shared_lock_
  endif
  ifndef _Acquires_shared_lock_
  _Acquires_shared_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Releases_shared_lock_
  endif
  ifndef _Releases_shared_lock_
  _Releases_shared_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Requires_shared_lock_held_
  endif
  ifndef _Requires_shared_lock_held_
  _Requires_shared_lock_held_ macro e
    exitm <>
  endm
  endif
  ifdef _Acquires_exclusive_lock_
  endif
  ifndef _Acquires_exclusive_lock_
  _Acquires_exclusive_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Releases_exclusive_lock_
  endif
  ifndef _Releases_exclusive_lock_
  _Releases_exclusive_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Requires_exclusive_lock_held_
  endif
  ifndef _Requires_exclusive_lock_held_
  _Requires_exclusive_lock_held_ macro e
    exitm <>
  endm
  endif
  ifdef _Has_lock_kind_
  endif
  ifndef _Has_lock_kind_
  _Has_lock_kind_ macro n
    exitm <>
  endm
  endif
  ifdef _Create_lock_level_
  endif
  ifndef _Create_lock_level_
  _Create_lock_level_ macro n
    exitm <>
  endm
  endif
  ifdef _Has_lock_level_
  endif
  ifndef _Has_lock_level_
  _Has_lock_level_ macro n
    exitm <>
  endm
  endif
  ifdef _Lock_level_order_
  endif
  ifndef _Lock_level_order_
  _Lock_level_order_ macro n1, n2
    exitm <>
  endm
  endif
  ifdef _Analysis_assume_lock_acquired_
  endif
  ifndef _Analysis_assume_lock_acquired_
  _Analysis_assume_lock_acquired_ macro e
    exitm <>
  endm
  endif
  ifdef _Analysis_assume_lock_released_
  endif
  ifndef _Analysis_assume_lock_released_
  _Analysis_assume_lock_released_ macro e
    exitm <>
  endm
  endif
  ifdef _Analysis_assume_lock_held_
  endif
  ifndef _Analysis_assume_lock_held_
  _Analysis_assume_lock_held_ macro e
    exitm <>
  endm
  endif
  ifdef _Analysis_assume_lock_not_held_
  endif
  ifndef _Analysis_assume_lock_not_held_
  _Analysis_assume_lock_not_held_ macro e
    exitm <>
  endm
  endif
  ifdef _Analysis_assume_same_lock_
  endif
  ifndef _Analysis_assume_same_lock_
  _Analysis_assume_same_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _In_
  endif
  ifndef _In_
  _In_ equ <>
  endif
  ifdef _Out_
  endif
  ifndef _Out_
  _Out_ equ <>
  endif
  ifdef _Inout_
  endif
  ifndef _Inout_
  _Inout_ equ <>
  endif
  ifdef _In_z_
  endif
  ifndef _In_z_
  _In_z_ equ <>
  endif
  ifdef _Inout_z_
  endif
  ifndef _Inout_z_
  _Inout_z_ equ <>
  endif
  ifdef _In_reads_
  endif
  ifndef _In_reads_
  _In_reads_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_bytes_
  endif
  ifndef _In_reads_bytes_
  _In_reads_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_z_
  endif
  ifndef _In_reads_z_
  _In_reads_z_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_or_z_
  endif
  ifndef _In_reads_or_z_
  _In_reads_or_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_
  endif
  ifndef _Out_writes_
  _Out_writes_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_bytes_
  endif
  ifndef _Out_writes_bytes_
  _Out_writes_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_z_
  endif
  ifndef _Out_writes_z_
  _Out_writes_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_
  endif
  ifndef _Inout_updates_
  _Inout_updates_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_bytes_
  endif
  ifndef _Inout_updates_bytes_
  _Inout_updates_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_z_
  endif
  ifndef _Inout_updates_z_
  _Inout_updates_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_to_
  endif
  ifndef _Out_writes_to_
  _Out_writes_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Out_writes_bytes_to_
  endif
  ifndef _Out_writes_bytes_to_
  _Out_writes_bytes_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Out_writes_all_
  endif
  ifndef _Out_writes_all_
  _Out_writes_all_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_bytes_all_
  endif
  ifndef _Out_writes_bytes_all_
  _Out_writes_bytes_all_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_to_
  endif
  ifndef _Inout_updates_to_
  _Inout_updates_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Inout_updates_bytes_to_
  endif
  ifndef _Inout_updates_bytes_to_
  _Inout_updates_bytes_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Inout_updates_all_
  endif
  ifndef _Inout_updates_all_
  _Inout_updates_all_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_bytes_all_
  endif
  ifndef _Inout_updates_bytes_all_
  _Inout_updates_bytes_all_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_to_ptr_
  endif
  ifndef _In_reads_to_ptr_
  _In_reads_to_ptr_ macro p
    exitm <>
  endm
  endif
  ifdef _In_reads_to_ptr_z_
  endif
  ifndef _In_reads_to_ptr_z_
  _In_reads_to_ptr_z_ macro p
    exitm <>
  endm
  endif
  ifdef _Out_writes_to_ptr_
  endif
  ifndef _Out_writes_to_ptr_
  _Out_writes_to_ptr_ macro p
    exitm <>
  endm
  endif
  ifdef _Out_writes_to_ptr_z_
  endif
  ifndef _Out_writes_to_ptr_z_
  _Out_writes_to_ptr_z_ macro p
    exitm <>
  endm
  endif
  ifdef _In_opt_
  endif
  ifndef _In_opt_
  _In_opt_ equ <>
  endif
  ifdef _Out_opt_
  endif
  ifndef _Out_opt_
  _Out_opt_ equ <>
  endif
  ifdef _Inout_opt_
  endif
  ifndef _Inout_opt_
  _Inout_opt_ equ <>
  endif
  ifdef _In_opt_z_
  endif
  ifndef _In_opt_z_
  _In_opt_z_ equ <>
  endif
  ifdef _Inout_opt_z_
  endif
  ifndef _Inout_opt_z_
  _Inout_opt_z_ equ <>
  endif
  ifdef _In_reads_opt_
  endif
  ifndef _In_reads_opt_
  _In_reads_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_opt_z_
  endif
  ifndef _In_reads_opt_z_
  _In_reads_opt_z_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_bytes_opt_
  endif
  ifndef _In_reads_bytes_opt_
  _In_reads_bytes_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_opt_
  endif
  ifndef _Out_writes_opt_
  _Out_writes_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_bytes_opt_
  endif
  ifndef _Out_writes_bytes_opt_
  _Out_writes_bytes_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_opt_z_
  endif
  ifndef _Out_writes_opt_z_
  _Out_writes_opt_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_opt_
  endif
  ifndef _Inout_updates_opt_
  _Inout_updates_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_bytes_opt_
  endif
  ifndef _Inout_updates_bytes_opt_
  _Inout_updates_bytes_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_opt_z_
  endif
  ifndef _Inout_updates_opt_z_
  _Inout_updates_opt_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_to_opt_
  endif
  ifndef _Out_writes_to_opt_
  _Out_writes_to_opt_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Out_writes_bytes_to_opt_
  endif
  ifndef _Out_writes_bytes_to_opt_
  _Out_writes_bytes_to_opt_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Out_writes_all_opt_
  endif
  ifndef _Out_writes_all_opt_
  _Out_writes_all_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Out_writes_bytes_all_opt_
  endif
  ifndef _Out_writes_bytes_all_opt_
  _Out_writes_bytes_all_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_to_opt_
  endif
  ifndef _Inout_updates_to_opt_
  _Inout_updates_to_opt_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Inout_updates_bytes_to_opt_
  endif
  ifndef _Inout_updates_bytes_to_opt_
  _Inout_updates_bytes_to_opt_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Inout_updates_all_opt_
  endif
  ifndef _Inout_updates_all_opt_
  _Inout_updates_all_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Inout_updates_bytes_all_opt_
  endif
  ifndef _Inout_updates_bytes_all_opt_
  _Inout_updates_bytes_all_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _In_reads_to_ptr_opt_
  endif
  ifndef _In_reads_to_ptr_opt_
  _In_reads_to_ptr_opt_ macro p
    exitm <>
  endm
  endif
  ifdef _In_reads_to_ptr_opt_z_
  endif
  ifndef _In_reads_to_ptr_opt_z_
  _In_reads_to_ptr_opt_z_ macro p
    exitm <>
  endm
  endif
  ifdef _Out_writes_to_ptr_opt_
  endif
  ifndef _Out_writes_to_ptr_opt_
  _Out_writes_to_ptr_opt_ macro p
    exitm <>
  endm
  endif
  ifdef _Out_writes_to_ptr_opt_z_
  endif
  ifndef _Out_writes_to_ptr_opt_z_
  _Out_writes_to_ptr_opt_z_ macro p
    exitm <>
  endm
  endif
  ifdef _Outptr_
  endif
  ifndef _Outptr_
  _Outptr_ equ <>
  endif
  ifdef _Outptr_opt_
  endif
  ifndef _Outptr_opt_
  _Outptr_opt_ equ <>
  endif
  ifdef _Outptr_result_maybenull_
  endif
  ifndef _Outptr_result_maybenull_
  _Outptr_result_maybenull_ equ <>
  endif
  ifdef _Outptr_opt_result_maybenull_
  endif
  ifndef _Outptr_opt_result_maybenull_
  _Outptr_opt_result_maybenull_ equ <>
  endif
  ifdef _Outptr_result_z_
  endif
  ifndef _Outptr_result_z_
  _Outptr_result_z_ equ <>
  endif
  ifdef _Outptr_opt_result_z_
  endif
  ifndef _Outptr_opt_result_z_
  _Outptr_opt_result_z_ equ <>
  endif
  ifdef _Outptr_result_maybenull_z_
  endif
  ifndef _Outptr_result_maybenull_z_
  _Outptr_result_maybenull_z_ equ <>
  endif
  ifdef _Outptr_opt_result_maybenull_z_
  endif
  ifndef _Outptr_opt_result_maybenull_z_
  _Outptr_opt_result_maybenull_z_ equ <>
  endif
  ifdef _COM_Outptr_
  endif
  ifndef _COM_Outptr_
  _COM_Outptr_ equ <>
  endif
  ifdef _COM_Outptr_opt_
  endif
  ifndef _COM_Outptr_opt_
  _COM_Outptr_opt_ equ <>
  endif
  ifdef _COM_Outptr_result_maybenull_
  endif
  ifndef _COM_Outptr_result_maybenull_
  _COM_Outptr_result_maybenull_ equ <>
  endif
  ifdef _COM_Outptr_opt_result_maybenull_
  endif
  ifndef _COM_Outptr_opt_result_maybenull_
  _COM_Outptr_opt_result_maybenull_ equ <>
  endif
  ifdef _Outptr_result_buffer_
  endif
  ifndef _Outptr_result_buffer_
  _Outptr_result_buffer_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_result_buffer_maybenull_
  endif
  ifndef _Outptr_result_buffer_maybenull_
  _Outptr_result_buffer_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_result_bytebuffer_
  endif
  ifndef _Outptr_result_bytebuffer_
  _Outptr_result_bytebuffer_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_result_bytebuffer_maybenull_
  endif
  ifndef _Outptr_result_bytebuffer_maybenull_
  _Outptr_result_bytebuffer_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_opt_result_buffer_
  endif
  ifndef _Outptr_opt_result_buffer_
  _Outptr_opt_result_buffer_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_opt_result_buffer_maybenull_
  endif
  ifndef _Outptr_opt_result_buffer_maybenull_
  _Outptr_opt_result_buffer_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_opt_result_bytebuffer_
  endif
  ifndef _Outptr_opt_result_bytebuffer_
  _Outptr_opt_result_bytebuffer_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_opt_result_bytebuffer_maybenull_
  endif
  ifndef _Outptr_opt_result_bytebuffer_maybenull_
  _Outptr_opt_result_bytebuffer_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outptr_result_buffer_to_
  endif
  ifndef _Outptr_result_buffer_to_
  _Outptr_result_buffer_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outptr_result_bytebuffer_to_
  endif
  ifndef _Outptr_result_bytebuffer_to_
  _Outptr_result_bytebuffer_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outptr_opt_result_buffer_to_
  endif
  ifndef _Outptr_opt_result_buffer_to_
  _Outptr_opt_result_buffer_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outptr_opt_result_bytebuffer_to_
  endif
  ifndef _Outptr_opt_result_bytebuffer_to_
  _Outptr_opt_result_bytebuffer_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Ret_
  endif
  ifndef _Ret_
  _Ret_ equ <>
  endif
  ifdef _Ret_valid_
  endif
  ifndef _Ret_valid_
  _Ret_valid_ equ <>
  endif
  ifdef _Ret_z_
  endif
  ifndef _Ret_z_
  _Ret_z_ equ <>
  endif
  ifdef _Ret_writes_
  endif
  ifndef _Ret_writes_
  _Ret_writes_ macro s
    exitm <>
  endm
  endif
  ifdef _Ret_writes_bytes_
  endif
  ifndef _Ret_writes_bytes_
  _Ret_writes_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Ret_writes_z_
  endif
  ifndef _Ret_writes_z_
  _Ret_writes_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Ret_writes_to_
  endif
  ifndef _Ret_writes_to_
  _Ret_writes_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Ret_writes_bytes_to_
  endif
  ifndef _Ret_writes_bytes_to_
  _Ret_writes_bytes_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Ret_writes_to_ptr_
  endif
  ifndef _Ret_writes_to_ptr_
  _Ret_writes_to_ptr_ macro p
    exitm <>
  endm
  endif
  ifdef _Ret_writes_to_ptr_z_
  endif
  ifndef _Ret_writes_to_ptr_z_
  _Ret_writes_to_ptr_z_ macro p
    exitm <>
  endm
  endif
  ifdef _Ret_writes_maybenull_
  endif
  ifndef _Ret_writes_maybenull_
  _Ret_writes_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Ret_writes_bytes_maybenull_
  endif
  ifndef _Ret_writes_bytes_maybenull_
  _Ret_writes_bytes_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Ret_writes_to_maybenull_
  endif
  ifndef _Ret_writes_to_maybenull_
  _Ret_writes_to_maybenull_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Ret_writes_bytes_to_maybenull_
  endif
  ifndef _Ret_writes_bytes_to_maybenull_
  _Ret_writes_bytes_to_maybenull_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Ret_writes_maybenull_z_
  endif
  ifndef _Ret_writes_maybenull_z_
  _Ret_writes_maybenull_z_ macro s
    exitm <>
  endm
  endif
  ifdef _Ret_null_
  endif
  ifndef _Ret_null_
  _Ret_null_ equ <>
  endif
  ifdef _Ret_notnull_
  endif
  ifndef _Ret_notnull_
  _Ret_notnull_ equ <>
  endif
  ifdef _Ret_maybenull_
  endif
  ifndef _Ret_maybenull_
  _Ret_maybenull_ equ <>
  endif
  ifdef _Ret_maybenull_z_
  endif
  ifndef _Ret_maybenull_z_
  _Ret_maybenull_z_ equ <>
  endif
  ifdef _Field_size_
  endif
  ifndef _Field_size_
  _Field_size_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_opt_
  endif
  ifndef _Field_size_opt_
  _Field_size_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_bytes_
  endif
  ifndef _Field_size_bytes_
  _Field_size_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_bytes_opt_
  endif
  ifndef _Field_size_bytes_opt_
  _Field_size_bytes_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_part_
  endif
  ifndef _Field_size_part_
  _Field_size_part_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Field_size_part_opt_
  endif
  ifndef _Field_size_part_opt_
  _Field_size_part_opt_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Field_size_bytes_part_
  endif
  ifndef _Field_size_bytes_part_
  _Field_size_bytes_part_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Field_size_bytes_part_opt_
  endif
  ifndef _Field_size_bytes_part_opt_
  _Field_size_bytes_part_opt_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Field_size_full_
  endif
  ifndef _Field_size_full_
  _Field_size_full_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_full_opt_
  endif
  ifndef _Field_size_full_opt_
  _Field_size_full_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_bytes_full_
  endif
  ifndef _Field_size_bytes_full_
  _Field_size_bytes_full_ macro s
    exitm <>
  endm
  endif
  ifdef _Field_size_bytes_full_opt_
  endif
  ifndef _Field_size_bytes_full_opt_
  _Field_size_bytes_full_opt_ macro s
    exitm <>
  endm
  endif
  ifdef _Printf_format_string_
  endif
  ifndef _Printf_format_string_
  _Printf_format_string_ equ <>
  endif
  ifdef _Scanf_format_string_
  endif
  ifndef _Scanf_format_string_
  _Scanf_format_string_ equ <>
  endif
  ifdef _Scanf_s_format_string_
  endif
  ifndef _Scanf_s_format_string_
  _Scanf_s_format_string_ equ <>
  endif
  ifdef _Printf_format_string_params_
  endif
  ifndef _Printf_format_string_params_
  _Printf_format_string_params_ macro x
    exitm <>
  endm
  endif
  ifdef _Scanf_format_string_params_
  endif
  ifndef _Scanf_format_string_params_
  _Scanf_format_string_params_ macro x
    exitm <>
  endm
  endif
  ifdef _Scanf_s_format_string_params_
  endif
  ifndef _Scanf_s_format_string_params_
  _Scanf_s_format_string_params_ macro x
    exitm <>
  endm
  endif
  ifdef _In_range_
  endif
  ifndef _In_range_
  _In_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Out_range_
  endif
  ifndef _Out_range_
  _Out_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Ret_range_
  endif
  ifndef _Ret_range_
  _Ret_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Deref_in_range_
  endif
  ifndef _Deref_in_range_
  _Deref_in_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Deref_out_range_
  endif
  ifndef _Deref_out_range_
  _Deref_out_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Deref_inout_range_
  endif
  ifndef _Deref_inout_range_
  _Deref_inout_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Field_range_
  endif
  ifndef _Field_range_
  _Field_range_ macro l, h
    exitm <>
  endm
  endif
  ifdef _Pre_equal_to_
  endif
  ifndef _Pre_equal_to_
  _Pre_equal_to_ macro e
    exitm <>
  endm
  endif
  ifdef _Post_equal_to_
  endif
  ifndef _Post_equal_to_
  _Post_equal_to_ macro e
    exitm <>
  endm
  endif
  ifdef _Struct_size_bytes_
  endif
  ifndef _Struct_size_bytes_
  _Struct_size_bytes_ macro s
    exitm <>
  endm
  endif
  ifdef _Analysis_assume_
  endif
  ifndef _Analysis_assume_
  _Analysis_assume_ equ <>
  endif
  ifdef _Analysis_assume_nullterminated_
  endif
  ifndef _Analysis_assume_nullterminated_
  _Analysis_assume_nullterminated_ macro s
    exitm <>
  endm
  endif
  ifdef _Analysis_mode_
  endif
  ifndef _Analysis_mode_
  _Analysis_mode_ macro m
    exitm <>
  endm
  endif
  ifdef _Analysis_noreturn_
  endif
  ifndef _Analysis_noreturn_
  _Analysis_noreturn_ equ <>
  endif
  ifdef _Raises_SEH_exception_
  endif
  ifndef _Raises_SEH_exception_
  _Raises_SEH_exception_ equ <>
  endif
  ifdef _Maybe_raises_SEH_exception_
  endif
  ifndef _Maybe_raises_SEH_exception_
  _Maybe_raises_SEH_exception_ equ <>
  endif
  ifdef _Function_class_
  endif
  ifndef _Function_class_
  _Function_class_ macro n
    exitm <>
  endm
  endif
  ifdef _Literal_
  endif
  ifndef _Literal_
  _Literal_ equ <>
  endif
  ifdef _Notliteral_
  endif
  ifndef _Notliteral_
  _Notliteral_ equ <>
  endif
  ifdef _Enum_is_bitflag_
  endif
  ifndef _Enum_is_bitflag_
  _Enum_is_bitflag_ equ <>
  endif
  ifdef _Strict_type_match_
  endif
  ifndef _Strict_type_match_
  _Strict_type_match_ equ <>
  endif
  ifdef _Points_to_data_
  endif
  ifndef _Points_to_data_
  _Points_to_data_ equ <>
  endif
  ifdef _Interlocked_operand_
  endif
  ifndef _Interlocked_operand_
  _Interlocked_operand_ equ <>
  endif
  ifdef _IRQL_raises_
  endif
  ifndef _IRQL_raises_
  _IRQL_raises_ macro i
    exitm <>
  endm
  endif
  ifdef _IRQL_requires_
  endif
  ifndef _IRQL_requires_
  _IRQL_requires_ macro i
    exitm <>
  endm
  endif
  ifdef _IRQL_requires_max_
  endif
  ifndef _IRQL_requires_max_
  _IRQL_requires_max_ macro i
    exitm <>
  endm
  endif
  ifdef _IRQL_requires_min_
  endif
  ifndef _IRQL_requires_min_
  _IRQL_requires_min_ macro i
    exitm <>
  endm
  endif
  ifdef _IRQL_saves_
  endif
  ifndef _IRQL_saves_
  _IRQL_saves_ equ <>
  endif
  ifdef _IRQL_saves_global_
  endif
  ifndef _IRQL_saves_global_
  _IRQL_saves_global_ macro k, s
    exitm <>
  endm
  endif
  ifdef _IRQL_restores_
  endif
  ifndef _IRQL_restores_
  _IRQL_restores_ equ <>
  endif
  ifdef _IRQL_restores_global_
  endif
  ifndef _IRQL_restores_global_
  _IRQL_restores_global_ macro k, s
    exitm <>
  endm
  endif
  ifdef _IRQL_always_function_min_
  endif
  ifndef _IRQL_always_function_min_
  _IRQL_always_function_min_ macro i
    exitm <>
  endm
  endif
  ifdef _IRQL_always_function_max_
  endif
  ifndef _IRQL_always_function_max_
  _IRQL_always_function_max_ macro i
    exitm <>
  endm
  endif
  ifdef _IRQL_requires_same_
  endif
  ifndef _IRQL_requires_same_
  _IRQL_requires_same_ equ <>
  endif
  ifdef _IRQL_uses_cancel_
  endif
  ifndef _IRQL_uses_cancel_
  _IRQL_uses_cancel_ equ <>
  endif
  ifdef _IRQL_is_cancel_
  endif
  ifndef _IRQL_is_cancel_
  _IRQL_is_cancel_ equ <>
  endif
  ifdef _Kernel_float_saved_
  endif
  ifndef _Kernel_float_saved_
  _Kernel_float_saved_ equ <>
  endif
  ifdef _Kernel_float_restored_
  endif
  ifndef _Kernel_float_restored_
  _Kernel_float_restored_ equ <>
  endif
  ifdef _Kernel_float_used_
  endif
  ifndef _Kernel_float_used_
  _Kernel_float_used_ equ <>
  endif
  ifdef _Kernel_acquires_resource_
  endif
  ifndef _Kernel_acquires_resource_
  _Kernel_acquires_resource_ macro k
    exitm <>
  endm
  endif
  ifdef _Kernel_releases_resource_
  endif
  ifndef _Kernel_releases_resource_
  _Kernel_releases_resource_ macro k
    exitm <>
  endm
  endif
  ifdef _Kernel_requires_resource_held_
  endif
  ifndef _Kernel_requires_resource_held_
  _Kernel_requires_resource_held_ macro k
    exitm <>
  endm
  endif
  ifdef _Kernel_requires_resource_not_held_
  endif
  ifndef _Kernel_requires_resource_not_held_
  _Kernel_requires_resource_not_held_ macro k
    exitm <>
  endm
  endif
  ifdef _Kernel_clear_do_init_
  endif
  ifndef _Kernel_clear_do_init_
  _Kernel_clear_do_init_ macro yn
    exitm <>
  endm
  endif
  ifdef _Kernel_IoGetDmaAdapter_
  endif
  ifndef _Kernel_IoGetDmaAdapter_
  _Kernel_IoGetDmaAdapter_ equ <>
  endif
  ifdef _Outref_
  endif
  ifndef _Outref_
  _Outref_ equ <>
  endif
  ifdef _Outref_result_maybenull_
  endif
  ifndef _Outref_result_maybenull_
  _Outref_result_maybenull_ equ <>
  endif
  ifdef _Outref_result_buffer_
  endif
  ifndef _Outref_result_buffer_
  _Outref_result_buffer_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_bytebuffer_
  endif
  ifndef _Outref_result_bytebuffer_
  _Outref_result_bytebuffer_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_buffer_to_
  endif
  ifndef _Outref_result_buffer_to_
  _Outref_result_buffer_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outref_result_bytebuffer_to_
  endif
  ifndef _Outref_result_bytebuffer_to_
  _Outref_result_bytebuffer_to_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outref_result_buffer_all_
  endif
  ifndef _Outref_result_buffer_all_
  _Outref_result_buffer_all_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_bytebuffer_all_
  endif
  ifndef _Outref_result_bytebuffer_all_
  _Outref_result_bytebuffer_all_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_buffer_maybenull_
  endif
  ifndef _Outref_result_buffer_maybenull_
  _Outref_result_buffer_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_bytebuffer_maybenull_
  endif
  ifndef _Outref_result_bytebuffer_maybenull_
  _Outref_result_bytebuffer_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_buffer_to_maybenull_
  endif
  ifndef _Outref_result_buffer_to_maybenull_
  _Outref_result_buffer_to_maybenull_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outref_result_bytebuffer_to_maybenull_
  endif
  ifndef _Outref_result_bytebuffer_to_maybenull_
  _Outref_result_bytebuffer_to_maybenull_ macro s, c_
    exitm <>
  endm
  endif
  ifdef _Outref_result_buffer_all_maybenull_
  endif
  ifndef _Outref_result_buffer_all_maybenull_
  _Outref_result_buffer_all_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _Outref_result_bytebuffer_all_maybenull_
  endif
  ifndef _Outref_result_bytebuffer_all_maybenull_
  _Outref_result_bytebuffer_all_maybenull_ macro s
    exitm <>
  endm
  endif
  ifdef _In_defensive_
  endif
  ifndef _In_defensive_
  _In_defensive_ macro a
    exitm <>
  endm
  endif
  ifdef _Out_defensive_
  endif
  ifndef _Out_defensive_
  _Out_defensive_ macro a
    exitm <>
  endm
  endif
  ifdef _Inout_defensive_
  endif
  ifndef _Inout_defensive_
  _Inout_defensive_ macro a
    exitm <>
  endm
  endif
  ifdef _Outptr_result_nullonfailure_
  endif
  ifndef _Outptr_result_nullonfailure_
  _Outptr_result_nullonfailure_ equ <>
  endif
  ifdef _Outptr_opt_result_nullonfailure_
  endif
  ifndef _Outptr_opt_result_nullonfailure_
  _Outptr_opt_result_nullonfailure_ equ <>
  endif
  ifdef _Outref_result_nullonfailure_
  endif
  ifndef _Outref_result_nullonfailure_
  _Outref_result_nullonfailure_ equ <>
  endif
  ifdef _Result_nullonfailure_
  endif
  ifndef _Result_nullonfailure_
  _Result_nullonfailure_ equ <>
  endif
  ifdef _Result_zeroonfailure_
  endif
  ifndef _Result_zeroonfailure_
  _Result_zeroonfailure_ equ <>
  endif
  ifdef _Acquires_nonreentrant_lock_
  endif
  ifndef _Acquires_nonreentrant_lock_
  _Acquires_nonreentrant_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Releases_nonreentrant_lock_
  endif
  ifndef _Releases_nonreentrant_lock_
  _Releases_nonreentrant_lock_ macro e
    exitm <>
  endm
  endif
  ifdef _Function_ignore_lock_checking_
  endif
  ifndef _Function_ignore_lock_checking_
  _Function_ignore_lock_checking_ macro e
    exitm <>
  endm
  endif
  ifdef _Analysis_suppress_lock_checking_
  endif
  ifndef _Analysis_suppress_lock_checking_
  _Analysis_suppress_lock_checking_ macro e
    exitm <>
  endm
  endif
  ifndef _Reserved_
  _Reserved_ equ _Pre_equal_to_(0) _Pre_ _Null_
  endif
  ifndef _Pre_z_
  _Pre_z_ equ <_Pre_ _Null_terminated_>
  endif
  ifndef _Post_z_
  _Post_z_ equ <_Post_ _Null_terminated_>
  endif
  ifndef _Prepost_z_
  _Prepost_z_ equ <_Pre_z_ _Post_z_>
  endif
  ifndef _Pre_null_
  _Pre_null_ equ <_Pre_ _Null_>
  endif
  ifndef _Pre_maybenull_
  _Pre_maybenull_ equ <_Pre_ _Maybenull_>
  endif
  ifndef _Pre_notnull_
  _Pre_notnull_ equ <_Pre_ _Notnull_>
  endif
  ifndef _Pre_valid_
  _Pre_valid_ equ <_Pre_notnull_ _Pre_ _Valid_>
  endif
  ifndef _Pre_opt_valid_
  _Pre_opt_valid_ equ <_Pre_maybenull_ _Pre_ _Valid_>
  endif
  ifndef _Post_valid_
  _Post_valid_ equ <_Post_ _Valid_>
  endif
  ifndef _Post_invalid_
  _Post_invalid_ equ <_Post_ _Deref_ _Notvalid_>
  endif
  ifndef _Post_ptr_invalid_
  _Post_ptr_invalid_ equ <_Post_ _Notvalid_>
  endif
  ifndef _Pre_readable_size_
  _Pre_readable_size_ macro s
    exitm <_Pre_ _Readable_elements_(s) _Pre_ _Valid_>
  endm
  endif
  ifndef _Pre_writable_size_
  _Pre_writable_size_ macro s
    exitm <_Pre_ _Writable_elements_(s)>
  endm
  endif
  ifndef _Pre_readable_byte_size_
  _Pre_readable_byte_size_ macro s
    exitm <_Pre_ _Readable_bytes_(s) _Pre_ _Valid_>
  endm
  endif
  ifndef _Pre_writable_byte_size_
  _Pre_writable_byte_size_ macro s
    exitm <_Pre_ _Writable_bytes_(s)>
  endm
  endif
  ifndef _Post_readable_size_
  _Post_readable_size_ macro s
    exitm <_Post_ _Readable_elements_(s) _Post_ _Valid_>
  endm
  endif
  ifndef _Post_writable_size_
  _Post_writable_size_ macro s
    exitm <_Post_ _Writable_elements_(s)>
  endm
  endif
  ifndef _Post_readable_byte_size_
  _Post_readable_byte_size_ macro s
    exitm <_Post_ _Readable_bytes_(s) _Post_ _Valid_>
  endm
  endif
  ifndef _Post_writable_byte_size_
  _Post_writable_byte_size_ macro s
    exitm <_Post_ _Writable_bytes_(s)>
  endm
  endif
endif
