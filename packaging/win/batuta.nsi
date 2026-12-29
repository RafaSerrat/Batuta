; Batuta Windows installer (setup .exe): the VST3 and the app, with the licence agreement.
; Made by the cloud build (makensis -DVERSION=1.85.0 -DART=<Release folder> batuta.nsi); customers just run the setup.
Unicode true
!include "MUI2.nsh"
!ifndef VERSION
  !define VERSION "1.85.0"
!endif
!ifndef ART
  !define ART "..\..\build-win\Batuta_artefacts\Release"
!endif
Name "Batuta ${VERSION}"
OutFile "..\..\dist\Batuta-${VERSION}-Windows-setup.exe"
InstallDir "$PROGRAMFILES64\Score Design Lab\Batuta"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Batuta"
VIAddVersionKey "CompanyName" "Score Design Lab"
VIAddVersionKey "FileDescription" "Batuta installer"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "© Score Design Lab"
!define MUI_ICON "batuta.ico"
!define MUI_UNICON "batuta.ico"
!define MUI_WELCOMEPAGE_TITLE "Batuta ${VERSION}"
!define MUI_WELCOMEPAGE_TEXT "This installs Batuta for your DAW (Ableton Live, Cubase, Reaper…) as a VST3, and the Batuta app.$\r$\n$\r$\nThe first time, Batuta asks for your licence key or starts your free 14-day trial.$\r$\n$\r$\nHelp: support@scoredesignlab.com"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\EULA.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TEXT "Batuta is installed. Open your DAW and add Batuta to a track as an instrument (if it doesn't appear, ask your DAW to scan for new plug-ins), or open the Batuta app from the Start menu."
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Section "VST3 plug-in (for your DAW)" SecVST3
  SectionIn RO
  SetOutPath "$COMMONFILES64\VST3\Batuta.vst3"
  File /r "${ART}\VST3\Batuta.vst3\*.*"
SectionEnd
Section "Batuta app" SecApp
  SetOutPath "$INSTDIR"
  File "${ART}\Standalone\Batuta.exe"
  CreateDirectory "$SMPROGRAMS\Score Design Lab"
  CreateShortCut "$SMPROGRAMS\Score Design Lab\Batuta.lnk" "$INSTDIR\Batuta.exe"
SectionEnd
Section "-uninstaller"
  SetOutPath "$INSTDIR"
  File "..\EULA.txt"
  WriteUninstaller "$INSTDIR\Uninstall Batuta.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta" "DisplayName" "Batuta"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta" "Publisher" "Score Design Lab"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta" "UninstallString" '"$INSTDIR\Uninstall Batuta.exe"'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta" "DisplayIcon" "$INSTDIR\Batuta.exe"
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta" "NoModify" 1
SectionEnd
Section "Uninstall"
  RMDir /r "$COMMONFILES64\VST3\Batuta.vst3"
  Delete "$SMPROGRAMS\Score Design Lab\Batuta.lnk"
  RMDir "$SMPROGRAMS\Score Design Lab"
  Delete "$INSTDIR\Batuta.exe"
  Delete "$INSTDIR\EULA.txt"
  Delete "$INSTDIR\Uninstall Batuta.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Batuta"
SectionEnd
; your pieces, ideas and licence stay (they are in your Documents and AppData folders)
