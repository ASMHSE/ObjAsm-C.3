# ==================================================================================================
# Title:      GetCertificate.ps1
# Author:     G. Friedrich
# Purpose:    Gets a certificate of Let's Encrypt for a DuckDNS name, stores it in the personal
#             certificate store of the current user (CurrentUser\My) and renews it automatically.
#             No administrator rights and no open port are needed: the script proves with an entry
#             in the DNS that the name is yours.
# Usage:      powershell -ExecutionPolicy Bypass -File GetCertificate.ps1 myname.duckdns.org
# Notes:      - It uses the PowerShell module Posh-ACME (https://poshac.me) and installs it for the
#               current user, if it is missing.
#             - The DuckDNS token is asked for and stored encrypted for your user account by Posh-ACME.
#             - The scheduled task "NetComHttpServer certificate" calls this script with -Renew every
#               day. It renews the certificate only when it is time. NetComHttpServer uses the new
#               certificate after 10 minutes at the latest.
#             - Don't move the script afterwards, or run it again from the new place.
#             - Let's Encrypt publishes the names of all its certificates.
# ==================================================================================================

param(
  [Parameter(Mandatory, Position = 0)]
  [ValidatePattern('^[A-Za-z0-9-]+\.duckdns\.org$')]
  [string] $Domain,
  [switch] $Renew,                                     # Used by the scheduled task
  [string] $Server = 'LE_PROD',                        # LE_STAGE = test certificates
  [int] $DnsSleep = 120                                # Seconds until the DNS entry is visible
)

$ErrorActionPreference = 'Stop'
$TaskName = 'NetComHttpServer certificate'

# A program started from PowerShell 7 inherits its module path, and Windows PowerShell can't load
# the certificate modules from there.
if ($PSVersionTable.PSVersion.Major -lt 6) {
  $env:PSModulePath = [Environment]::GetFolderPath('MyDocuments') + '\WindowsPowerShell\Modules;' +
                      [Environment]::GetEnvironmentVariable('PSModulePath', 'Machine')
  [Net.ServicePointManager]::SecurityProtocol = 'Tls12'
}
$Domain = $Domain.ToLower()

try {
  if (-not (Get-Module -ListAvailable Posh-ACME)) {
    Write-Host 'Installing the module Posh-ACME ...'
    Install-PackageProvider NuGet -MinimumVersion 2.8.5.201 -Scope CurrentUser -Force | Out-Null
    Install-Module Posh-ACME -Scope CurrentUser -Force
  }
  Import-Module Posh-ACME
  Set-PAServer $Server

  if ($Renew) {
    $cert = Submit-Renewal $Domain -WarningAction SilentlyContinue
    if ($cert) { $cert | Install-PACertificate -StoreLocation CurrentUser -NotExportable }
    exit 0
  }

  Write-Host "Terms of service: $((Get-PAServer).meta.termsOfService)"
  if ((Read-Host 'Do you accept the terms of service of Let''s Encrypt? (y/n)') -ne 'y') { exit 1 }
  $token = Read-Host 'DuckDNS token' -AsSecureString

  Write-Host 'Getting the certificate. This takes about 3 minutes ...'
  $cert = New-PACertificate $Domain -AcceptTOS -Plugin DuckDNS -DnsSleep $DnsSleep `
            -PluginArgs @{ DuckToken = $token; DuckDomain = $Domain.Split('.')[0] }
  if (-not $cert) { $cert = Get-PACertificate $Domain }                 # There is a valid one already
  $cert | Install-PACertificate -StoreLocation CurrentUser -NotExportable

  $action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument `
    "-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File `"$PSCommandPath`" $Domain -Renew -Server $Server"
  $settings = New-ScheduledTaskSettingsSet -StartWhenAvailable -RunOnlyIfNetworkAvailable `
                -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries
  Register-ScheduledTask $TaskName -Action $action -Settings $settings -Force `
    -Trigger (New-ScheduledTaskTrigger -Daily -At '12:00' -RandomDelay '02:00:00') | Out-Null

  Write-Host "The certificate for $Domain is valid until $($cert.NotAfter)."
  Write-Host "Enter $Domain as domain name of the certificate in NetComHttpServer, Server/Settings."
  exit 0
} catch {
  Write-Host "Error: $_"
  exit 1
}
