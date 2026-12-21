# ==================================================================================================
# Title:      MakeDefaultIni.ps1
# Author:     G. Friedrich
# Purpose:    Pack Res\ADE_Default.ini (UTF-16 LE with BOM) into Res\ADE_Default.lznt, the RCDATA
#             9100 of ADE.exe (Res\ADE_DefaultIni.rc). ADE writes it to ADE.ini when that file is
#             missing (IniCreate, ADE_MRU.inc).
#             Format: "ADEZ", DWORD size of the UTF-8 text, LZNT1 data (ntdll RtlCompressBuffer,
#             maximum engine). The result is unpacked again and compared before it is written.
# Usage:      Res\MakeDefaultIni.cmd, then rebuild ADE.
# ==================================================================================================

param(
  [string]$Src = (Join-Path $PSScriptRoot 'ADE_Default.ini'),
  [string]$Dst = (Join-Path $PSScriptRoot 'ADE_Default.lznt')
)
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class AdeLznt {
  [DllImport("ntdll.dll")]
  public static extern uint RtlGetCompressionWorkSpaceSize(ushort Format, out uint WorkSpaceSize,
                                                           out uint FragmentWorkSpaceSize);
  [DllImport("ntdll.dll")]
  public static extern uint RtlCompressBuffer(ushort Format, byte[] Uncompressed, uint UncompressedSize,
                                              byte[] Compressed, uint CompressedSize, uint ChunkSize,
                                              out uint FinalSize, IntPtr WorkSpace);
  [DllImport("ntdll.dll")]
  public static extern uint RtlDecompressBuffer(ushort Format, byte[] Uncompressed, uint UncompressedSize,
                                                byte[] Compressed, uint CompressedSize, out uint FinalSize);
}
'@

$Raw = [IO.File]::ReadAllBytes($Src)
if ($Raw.Length -lt 2 -or $Raw[0] -ne 0xFF -or $Raw[1] -ne 0xFE) {
  throw "$Src must be UTF-16 LE with BOM"
}
$Text = [Text.Encoding]::Unicode.GetString($Raw, 2, $Raw.Length - 2)
$Utf8 = (New-Object Text.UTF8Encoding $false).GetBytes($Text)

$LZNT1 = [uint16]0x0002
$Format = [uint16]0x0102                                # LZNT1 | COMPRESSION_ENGINE_MAXIMUM
[uint32]$Ws = 0; [uint32]$Fs = 0
$St = [AdeLznt]::RtlGetCompressionWorkSpaceSize($Format, [ref]$Ws, [ref]$Fs)
if ($St -ne 0) { throw ('RtlGetCompressionWorkSpaceSize: 0x{0:X8}' -f $St) }

$WorkSpace = [Runtime.InteropServices.Marshal]::AllocHGlobal([int]$Ws)
try {
  $Packed = New-Object byte[] ($Utf8.Length + [int]($Utf8.Length / 8) + 4096)
  [uint32]$PackedSize = 0
  $St = [AdeLznt]::RtlCompressBuffer($Format, $Utf8, [uint32]$Utf8.Length, $Packed,
                                     [uint32]$Packed.Length, 4096, [ref]$PackedSize, $WorkSpace)
  if ($St -ne 0) { throw ('RtlCompressBuffer: 0x{0:X8}' -f $St) }
} finally {
  [Runtime.InteropServices.Marshal]::FreeHGlobal($WorkSpace)
}

# Check: unpack and compare
$Check = New-Object byte[] $Utf8.Length
$Body = New-Object byte[] $PackedSize
[Array]::Copy($Packed, $Body, [int]$PackedSize)
[uint32]$Final = 0
$St = [AdeLznt]::RtlDecompressBuffer($LZNT1, $Check, [uint32]$Check.Length, $Body, $PackedSize, [ref]$Final)
if ($St -ne 0 -or $Final -ne $Utf8.Length) { throw ('RtlDecompressBuffer check: 0x{0:X8}' -f $St) }
for ($i = 0; $i -lt $Utf8.Length; $i++) {
  if ($Check[$i] -ne $Utf8[$i]) { throw "Check failed at byte $i" }
}

$Out = New-Object IO.MemoryStream
$Out.Write([Text.Encoding]::ASCII.GetBytes('ADEZ'), 0, 4)
$Out.Write([BitConverter]::GetBytes([uint32]$Utf8.Length), 0, 4)
$Out.Write($Body, 0, $Body.Length)
[IO.File]::WriteAllBytes($Dst, $Out.ToArray())
'{0}: {1} bytes (UTF-16 {2}, UTF-8 {3})' -f $Dst, $Out.Length, $Raw.Length, $Utf8.Length
