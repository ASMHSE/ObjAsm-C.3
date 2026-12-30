REM OA_LINK.cmd creates the EFI image directly, using the options in OPT_LNK_EFI_*.txt. The EFI Toolkit
REM with fwimage.exe is not needed any more. Here is only checked that a new image was created.
REM OA_PRE.cmd deletes the object file: if it is missing, the assembler has failed and the .efi file
REM on the disk is an old one.

set UefiError=
if not exist !ProjectName!.obj set UefiError=ERROR: Assembling failed, no new EFI image
if not defined UefiError (
  if not exist !ProjectName!!TARGET_SUFFIX_STR!.efi set UefiError=ERROR: EFI image not found
)

if defined UefiError (
  if [!LogFile!] == [] (
    echo [93;101m!UefiError![0m
  ) else (
    echo !UefiError!>> !LogFile!
  )
  exit /b 1
)
