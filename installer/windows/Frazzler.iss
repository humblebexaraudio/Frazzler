; Windows installer for Frazzler (Inno Setup 6).
; Build:  iscc installer\windows\Frazzler.iss      (after a Release build)
; Output: dist\Frazzler-<version>-Windows-Setup.exe
; Installs the VST3 and the user guide (with a Start menu shortcut).

#define AppName "Frazzler"
#define AppVersion "1.1.0"
#define Company "Humble Bexar Audio"
#define GuideName "Frazzler User Guide.pdf"
#ifndef GuideFile
  #define GuideFile "..\..\docs\Frazzler User Guide.pdf"
#endif
#ifndef VST3Dir
  #define VST3Dir "..\..\build\Frazzler_artefacts\Release\VST3\Frazzler.vst3"
#endif

[Setup]
AppId={{6B1F2E4A-9C3D-4F5B-8A7E-2D0C1B3A4F59}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Company}
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
UninstallFilesDir={commonappdata}\{#Company}\{#AppName}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\..\dist
OutputBaseFilename={#AppName}-{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "{#VST3Dir}\*"; DestDir: "{commoncf64}\VST3\{#AppName}.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#GuideFile}"; DestDir: "{commonpf64}\{#Company}\{#AppName}"; DestName: "{#GuideName}"; Flags: ignoreversion

[Icons]
Name: "{commonprograms}\{#Company}\{#AppName} User Guide"; Filename: "{commonpf64}\{#Company}\{#AppName}\{#GuideName}"

[Run]
Filename: "{commonpf64}\{#Company}\{#AppName}\{#GuideName}"; Description: "Open the Frazzler User Guide"; Flags: postinstall shellexec skipifsilent nowait unchecked

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#AppName}.vst3"
Type: dirifempty; Name: "{commonpf64}\{#Company}\{#AppName}"
Type: dirifempty; Name: "{commonpf64}\{#Company}"
