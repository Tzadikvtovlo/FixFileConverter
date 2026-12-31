Unicode true
Name "File Converter Menu"
OutFile "..\FileConverterMenu-Setup.exe"
RequestExecutionLevel user
SilentInstall silent

!define RTL "MB_RIGHT|MB_RTLREADING"
!define REMOVE "להסרה: הגדרות Windows > אפליקציות > אפליקציות מותקנות > File Converter Menu > הסר התקנה."

Section
  MessageBox MB_OKCANCEL|MB_ICONINFORMATION|${RTL} "ההתקנה תוסיף את File Converter לתפריט הקליק הימני.$\r$\n$\r$\nמה יקרה:$\r$\n1. ייפתח חלון פקודה.$\r$\n2. סייר הקבצים ייסגר (שורת המשימות תיעלם לרגע).$\r$\n3. התוסף יותקן.$\r$\n4. סייר הקבצים ייפתח מחדש, וחלון הפקודה ייסגר.$\r$\n$\r$\nמומלץ לסיים קודם העתקה או העברה של קבצים.$\r$\n$\r$\nלהמשיך?" IDOK proceed
  Quit

  proceed:
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "..\Install.ps1"
  File "..\Uninstall.ps1"
  SetOutPath "$PLUGINSDIR\files"
  File /r "..\files\*.*"
  SetOutPath "$PLUGINSDIR"

  ; Sysnative: the setup is 32-bit, the script must run in 64-bit PowerShell
  ClearErrors
  ExecWait '"$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\Install.ps1" -ResultFile "$PLUGINSDIR\result.txt"' $0
  IfErrors 0 ran
  StrCpy $0 "start"
  ran:
  SetOutPath "$TEMP"

  StrCmp $0 "0" 0 failed
  MessageBox MB_OK|MB_ICONINFORMATION|${RTL} "ההתקנה הצליחה!$\r$\nלחיצה ימנית על קובץ תציג עכשיו את File Converter.$\r$\n$\r$\n${REMOVE}"
  Goto done

  failed:
  StrCpy $1 "לא התקבל פירוט על השגיאה."
  IfFileExists "$PLUGINSDIR\result.txt" 0 show
  FileOpen $2 "$PLUGINSDIR\result.txt" r
  FileReadUTF16LE $2 $1
  FileClose $2
  show:
  MessageBox MB_OK|MB_ICONSTOP|${RTL} "ההתקנה נכשלה.$\r$\n$\r$\n$1$\r$\n$\r$\nאם חלק מהתוסף הותקן, ${REMOVE}"

  done:
SectionEnd
