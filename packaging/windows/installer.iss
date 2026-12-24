#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "stage\Lumina-Todo"
#endif
#ifndef OutputDir
  #define OutputDir "dist"
#endif
#ifndef OutputBaseFilename
  #define OutputBaseFilename "Lumina-Todo_1.0.0_windows_x64_setup"
#endif
#ifndef IconFile
  #define IconFile "..\..\resources\lumina-todo.ico"
#endif
#ifndef LicenseFile
  #define LicenseFile "..\..\LICENSE"
#endif

[Setup]
AppId={{8F4C7B2A-6E1D-4A93-9C4E-31B9D5A7E204}
AppName=Lumina Todo
AppVerName=Lumina Todo {#AppVersion}
AppVersion={#AppVersion}
AppPublisher=jianbingguozx
AppPublisherURL=https://github.com/jianbingguozx/Lumina-Todo
AppSupportURL=https://github.com/jianbingguozx/Lumina-Todo/issues
DefaultDirName={autopf}\Lumina Todo
DefaultGroupName=Lumina Todo
AllowNoIcons=yes
LicenseFile={#LicenseFile}
SetupIconFile={#IconFile}
UninstallDisplayIcon={app}\lumina-todo.exe
OutputDir={#OutputDir}
OutputBaseFilename={#OutputBaseFilename}
Compression=lzma2/max
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Lumina Todo"; Filename: "{app}\lumina-todo.exe"
Name: "{group}\{cm:UninstallProgram,Lumina Todo}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Lumina Todo"; Filename: "{app}\lumina-todo.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\lumina-todo.exe"; Description: "{cm:LaunchProgram,Lumina Todo}"; Flags: nowait postinstall skipifsilent
