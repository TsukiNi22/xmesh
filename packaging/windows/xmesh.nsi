; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  xmesh.nsi
;
; File Description:
;;  Windows installer of xmesh (NSIS): the files of the bundle, Start menu, firewall of the private networks,
;;  Add or remove programs, uninstaller
;;  makensis -DVERSION=x.y.z -DSOURCE=<bundle folder> -DOUTFILE=<setup.exe> packaging/windows/xmesh.nsi

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64

!ifndef VERSION
    !define VERSION "0.0.0"
!endif
!ifndef SOURCE
    !error "SOURCE (folder of the bundle: xmesh.exe and its dll) is required"
!endif
!ifndef OUTFILE
    !define OUTFILE "xmesh-windows-x64-setup.exe"
!endif
!define PORT 47290 ; https + websocket port of `xmesh serve`
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\xmesh"

!include "MUI2.nsh"
!include "x64.nsh"

Name "xmesh ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\xmesh"
InstallDirRegKey HKLM "Software\xmesh" "InstallDir"
RequestExecutionLevel admin
BrandingText "xmesh ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "xmesh"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "xmesh installer"
VIAddVersionKey "CompanyName" "TsukiNi22"
VIAddVersionKey "LegalCopyright" "MIT"

!define MUI_ICON "${__FILEDIR__}\..\..\cmake\windows\xmesh.ico"
!define MUI_UNICON "${__FILEDIR__}\..\..\cmake\windows\xmesh.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\xmesh.exe"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--gui"
!define MUI_FINISHPAGE_RUN_TEXT "Start xmesh"

; No folder page: the uninstaller removes the whole folder, which is always its own
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SOURCE}\LICENSE"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "xmesh needs a 64 bits Windows."
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "xmesh"
    nsExec::Exec 'taskkill /F /IM xmesh.exe' ; an update: the running one stops first
    Pop $0
    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    File "/oname=xmesh.ico" "${__FILEDIR__}\..\..\cmake\windows\xmesh.ico"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; Start menu
    CreateDirectory "$SMPROGRAMS\xmesh"
    CreateShortcut "$SMPROGRAMS\xmesh\xmesh.lnk" "$INSTDIR\xmesh.exe" "--gui" "$INSTDIR\xmesh.ico"
    CreateShortcut "$SMPROGRAMS\xmesh\Uninstall xmesh.lnk" "$INSTDIR\uninstall.exe"

    ; Add or remove programs
    WriteRegStr HKLM "Software\xmesh" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "xmesh"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "TsukiNi22"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/TsukiNi22/xmesh"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\xmesh.ico"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1

    ; The devices of the private networks reach the node of this PC (never the public ones)
    nsExec::Exec 'netsh advfirewall firewall delete rule name=xmesh'
    Pop $0
    nsExec::Exec 'netsh advfirewall firewall add rule name=xmesh dir=in action=allow program="$INSTDIR\xmesh.exe" protocol=TCP localport=${PORT} profile=private,domain'
    Pop $0
SectionEnd

Section "Uninstall"
    nsExec::Exec 'taskkill /F /IM xmesh.exe'
    Pop $0
    nsExec::Exec 'netsh advfirewall firewall delete rule name=xmesh'
    Pop $0
    RMDir /r "$SMPROGRAMS\xmesh"
    RMDir /r "$INSTDIR"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "Software\xmesh"
    ; the projects and the settings stay in %LOCALAPPDATA%\xmesh
SectionEnd
