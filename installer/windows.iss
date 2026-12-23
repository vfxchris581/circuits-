; Usage: iscc /DVersion=0.1.0 /DArtefacts=<dir with "Standalone" and "VST3"> installer\windows.iss
[Setup]
AppId={{6F0C1C58-6B0E-4C0E-9D0E-6B7A3A2E51C4}
AppName=Circuit
AppVersion={#Version}
AppPublisher=vfxchris581
DefaultDirName={autopf}\Circuit
DefaultGroupName=Circuit
UsePreviousAppDir=no
UsePreviousGroup=no
SetupIconFile={#Artefacts}\..\JuceLibraryCode\icon.ico
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..\dist
OutputBaseFilename=Circuit-{#Version}-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\Circuit.exe
[Components]
Name: app; Description: Standalone app; Types: full custom
Name: vst3; Description: VST3 plugin; Types: full custom
; Up to 0.4.0 the product was called Guitar Circuit Lab. Two copies with one plugin ID would confuse a DAW.
[InstallDelete]
Type: files; Name: "{autopf}\Guitar Circuit Lab\Guitar Circuit Lab.exe"
Type: dirifempty; Name: "{autopf}\Guitar Circuit Lab"
Type: filesandordirs; Name: "{commoncf64}\VST3\Guitar Circuit Lab.vst3"
Type: filesandordirs; Name: "{commonprograms}\Guitar Circuit Lab"
[Files]
Source: "{#Artefacts}\Standalone\Circuit.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "{#Artefacts}\VST3\Circuit.vst3\*"; DestDir: "{commoncf64}\VST3\Circuit.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs
Source: "..\docs\Circuit-Manual.pdf"; DestDir: "{app}"; DestName: "Circuit Manual.pdf"; Flags: ignoreversion
[Icons]
Name: "{group}\Circuit Manual"; Filename: "{app}\Circuit Manual.pdf"
Name: "{group}\Circuit"; Filename: "{app}\Circuit.exe"; Components: app
[Run]
Filename: "{app}\Circuit.exe"; Description: "Start Circuit"; Flags: nowait postinstall skipifsilent; Components: app
