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
  ; The setup is 32-bit: Sysnative starts the 64-bit cmd, and inside it the path is System32
  ExecWait '"$WINDIR\Sysnative\cmd.exe" /c ""$WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\Install.ps1" & pause"'
  SetOutPath "$TEMP"
SectionEnd
