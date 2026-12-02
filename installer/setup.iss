[Setup]
AppId={{8C1F5B2E-4D7A-4E0B-9A63-7B2D5E1C9F42}
AppName=Reparto Chain V2
AppVersion=2.0.0
AppVerName=Reparto Chain V2
AppPublisher=by ireko
DefaultDirName={commonpf64}\RepartoAudio\Reparto Chain V2
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
Uninstallable=yes
OutputDir=..\dist
OutputBaseFilename=RepartoChainV2-Setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallFilesDir={commonappdata}\RepartoChainV2
WizardStyle=modern
WizardImageFile=wizard.bmp,wizard2x.bmp
WizardSmallImageFile=small.bmp,small2x.bmp
SetupIconFile=icon.ico
UninstallDisplayIcon={app}\icon.ico
UninstallDisplayName=Reparto Chain V2 (by ireko)

[Messages]
SetupAppTitle=Reparto Chain V2
SetupWindowTitle=Instalador de Reparto Chain V2
WelcomeLabel1=Reparto Chain V2
WelcomeLabel2=Vocal & Master Suite, de by ireko.%n%nEsta version se instala aparte: no reemplaza a tu Reparto Chain de la version 1.
FinishedHeadingLabel=Reparto Chain V2 instalado
FinishedLabel=Abre tu DAW y busca "Reparto Chain V2" en la lista de plugins VST3.

[Files]
Source: "..\out\Reparto Chain V2.vst3\*"; DestDir: "{commonpf64}\Common Files\VST3\Reparto Chain V2.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\out\Reparto Chain V2.exe"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist
Source: "icon.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Reparto Chain V2"; Filename: "{app}\Reparto Chain V2.exe"; IconFilename: "{app}\icon.ico"; Check: FileExists(ExpandConstant('{app}\Reparto Chain V2.exe'))
