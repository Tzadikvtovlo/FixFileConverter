$ErrorActionPreference = 'Stop'
$dir = Join-Path $env:LOCALAPPDATA 'FileConverterMenu'
Get-AppxPackage -Name 'Local.FileConverterMenu' | Remove-AppxPackage
$b = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey('Software\Microsoft\Windows\CurrentVersion\Shell Extensions\Blocked', $true)
if ($b) { $b.DeleteValue('{AF9B72B5-F4E4-44B0-A3D9-B55B748EFE90}', $false) }
[Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree('Software\Microsoft\Windows\CurrentVersion\Uninstall\FileConverterMenu', $false)
Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Remove-Item $dir -Recurse -Force -ErrorAction SilentlyContinue
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer }
Write-Host 'ההסרה הושלמה.'
