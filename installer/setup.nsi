Unicode true
Name "File Converter Menu"
OutFile "..\FileConverterMenu-Setup.exe"
RequestExecutionLevel user
SilentInstall silent

Section
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "..\Install.ps1"
  File "..\Uninstall.ps1"
  SetOutPath "$PLUGINSDIR\files"
  File /r "..\files\*.*"
  SetOutPath "$PLUGINSDIR"
  ; Sysnative: the setup is 32-bit, the script must run in 64-bit PowerShell
  ExecWait '"$WINDIR\Sysnative\cmd.exe" /c ""$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\Install.ps1" & pause"'
  SetOutPath "$TEMP"
SectionEnd
