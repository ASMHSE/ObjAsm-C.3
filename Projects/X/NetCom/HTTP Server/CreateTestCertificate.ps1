# ==================================================================================================
# Title:      CreateTestCertificate.ps1
# Author:     G. Friedrich
# Purpose:    Creates a self-signed certificate for the HTTPS port of NetComHttpServer in the
#             personal certificate store of the current user (CurrentUser\My). No administrator
#             rights are needed.
# Notes:      - The subject must contain HTTP_CERT_SUBJECT (NetComHttpServer.asm).
#             - Only for tests. Browsers show a warning, because no authority vouches for it.
#               NetComHttpServer offers to trust it (menu Server/Create test certificate).
#             - The private key can't be exported, so nobody can use the certificate elsewhere.
#             - To remove it: see README.md.
# ==================================================================================================

$ErrorActionPreference = 'Stop'
# A program started from PowerShell 7 inherits its module path, and Windows PowerShell can't load
# the certificate modules from there.
if ($PSVersionTable.PSVersion.Major -lt 6) {
  $env:PSModulePath = [Environment]::GetEnvironmentVariable('PSModulePath', 'Machine')
}
try {
  Import-Module Microsoft.PowerShell.Security, PKI
  $cert = New-SelfSignedCertificate `
    -Subject 'CN=ObjAsm HTTP Server' `
    -FriendlyName 'ObjAsm HTTP Server' `
    -CertStoreLocation 'Cert:\CurrentUser\My' `
    -KeyExportPolicy NonExportable `
    -KeyAlgorithm RSA -KeyLength 2048 -HashAlgorithm SHA256 `
    -KeyUsage DigitalSignature, KeyEncipherment `
    -NotAfter (Get-Date).AddYears(1) `
    -TextExtension @(
      '2.5.29.37={text}1.3.6.1.5.5.7.3.1',
      "2.5.29.17={text}DNS=localhost&DNS=$env:COMPUTERNAME&IPAddress=127.0.0.1")
  Write-Host "Certificate created. Thumbprint: $($cert.Thumbprint)"
  exit 0
} catch {
  Write-Host "Error: $_"
  exit 1
}
