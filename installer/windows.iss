; Usage: iscc /DVersion=0.1.0 /DArtefacts=<dir with "Standalone" and "VST3"> installer\windows.iss
[Setup]
AppId={{6F0C1C58-6B0E-4C0E-9D0E-6B7A3A2E51C4}
AppName=Guitar Circuit Lab
AppVersion={#Version}
AppPublisher=vfxchris581
DefaultDirName={autopf}\Guitar Circuit Lab
DefaultGroupName=Guitar Circuit Lab
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..\dist
OutputBaseFilename=GuitarCircuitLab-{#Version}-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\Guitar Circuit Lab.exe
[Components]
Name: app; Description: Standalone app; Types: full custom
Name: vst3; Description: VST3 plugin; Types: full custom
[Files]
Source: "{#Artefacts}\Standalone\Guitar Circuit Lab.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "{#Artefacts}\VST3\Guitar Circuit Lab.vst3\*"; DestDir: "{commoncf64}\VST3\Guitar Circuit Lab.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs
[Icons]
Name: "{group}\Guitar Circuit Lab"; Filename: "{app}\Guitar Circuit Lab.exe"; Components: app
[Run]
Filename: "{app}\Guitar Circuit Lab.exe"; Description: "Start Guitar Circuit Lab"; Flags: nowait postinstall skipifsilent; Components: app
