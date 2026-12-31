param([string]$ResultFile)
$ErrorActionPreference = 'Stop'

# Print the reason, and hand it to the setup program so it can show it
function Fail($message) {
    Write-Host $message
    if ($ResultFile) { Set-Content -LiteralPath $ResultFile -Value ($message -replace '\r?\n', ' ') -Encoding Unicode }
    if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer }
    exit 1
}
trap { Fail "$($_.Exception.Message)" }
$dir = Join-Path $env:LOCALAPPDATA 'FileConverterMenu'
$clsid = '{AF9B72B5-F4E4-44B0-A3D9-B55B748EFE90}'

if ([Environment]::OSVersion.Version.Build -lt 22000 -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
    Fail 'ההתקנה מיועדת ל-Windows 11 בגרסת x64 בלבד.'
}
$fc = (Get-ItemProperty 'HKCU:\Software\FileConverter' -ErrorAction SilentlyContinue).Path
if (-not $fc -or -not (Test-Path $fc)) { Fail 'File Converter לא נמצא. יש להתקין אותו ולהפעיל פעם אחת.' }

$dev = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\AppModelUnlock' -ErrorAction SilentlyContinue).AllowDevelopmentWithoutDevLicense
if ($dev -ne 1) {
    Start-Process 'ms-settings:developers'
    Fail 'יש להפעיל את "מצב מפתחים" (Developer Mode) בהגדרות, ואז להריץ שוב את ההתקנה.'
}

# Remove a previous version of this menu
Get-AppxPackage -Name 'Local.FileConverterMenu' | Remove-AppxPackage
Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2

New-Item -ItemType Directory -Force $dir | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'files\*') $dir -Recurse -Force
Get-ChildItem $dir -Recurse -File | Unblock-File
Add-AppxPackage -Register (Join-Path $dir 'pkg\AppxManifest.xml') -ExternalLocation (Join-Path $dir 'app')

# Disable the original (slow) menu, and remove the window-based entry of the earlier fix
$hk = [Microsoft.Win32.Registry]::CurrentUser
$hk.CreateSubKey('Software\Microsoft\Windows\CurrentVersion\Shell Extensions\Blocked').SetValue($clsid, 'File Converter')
$hk.DeleteSubKeyTree('Software\Classes\*\shell\FileConverterWindow', $false)

# Allow removal from Windows Settings > Apps
Copy-Item (Join-Path $PSScriptRoot 'Uninstall.ps1') $dir -Force
$u = $hk.CreateSubKey('Software\Microsoft\Windows\CurrentVersion\Uninstall\FileConverterMenu')
$u.SetValue('DisplayName', 'File Converter Menu')
$u.SetValue('UninstallString', "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$dir\Uninstall.ps1`"")

Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer }
Write-Host 'ההתקנה הושלמה.'
