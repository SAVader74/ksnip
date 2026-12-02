; Inno Setup script for the ksnip installer. Built by package.ps1.
#ifndef AppVersion
#define AppVersion "1.11.0"
#endif
[Setup]
AppId={{7B6F1B7A-3C0E-4C51-9A52-5E4B1A0D2F11}
AppName=ksnip
AppVersion={#AppVersion}
AppPublisher=ksnip (Modern fork)
DefaultDirName={autopf}\ksnip
DefaultGroupName=ksnip
UninstallDisplayIcon={app}\ksnip.exe
OutputDir={#OutputDir}
OutputBaseFilename=ksnip-{#AppVersion}-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
WizardStyle=modern
CloseApplications=yes

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts:"
Name: "startup"; Description: "Start ksnip when Windows starts"; GroupDescription: "Shortcuts:"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{group}\ksnip"; Filename: "{app}\ksnip.exe"
Name: "{group}\Uninstall ksnip"; Filename: "{uninstallexe}"
Name: "{autodesktop}\ksnip"; Filename: "{app}\ksnip.exe"; Tasks: desktopicon
Name: "{userstartup}\ksnip"; Filename: "{app}\ksnip.exe"; Tasks: startup

[Run]
Filename: "{app}\ksnip.exe"; Description: "Start ksnip"; Flags: nowait postinstall skipifsilent
