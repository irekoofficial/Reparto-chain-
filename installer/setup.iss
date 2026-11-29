[Setup]
AppName=Reparto Chain V2 by Ireko
AppVersion=2.0.0
AppPublisher=by ireko
DefaultDirName={commonpf64}\Common Files\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
OutputDir=..\dist
OutputBaseFilename=RepartoVocalSuite-Setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallFilesDir={commonappdata}\RepartoVocalSuite

[Files]
Source: "..\out\Reparto Chain by Ireko.vst3\*"; DestDir: "{commonpf64}\Common Files\VST3\Reparto Chain by Ireko.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\out\Reparto Chain by Ireko.exe"; DestDir: "{commonpf64}\RepartoAudio\Reparto Chain"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{autoprograms}\Reparto Vocal Suite V2 (Standalone)"; Filename: "{commonpf64}\RepartoAudio\Reparto Chain\Reparto Chain by Ireko.exe"; Check: FileExists(ExpandConstant('{commonpf64}\RepartoAudio\Reparto Chain\Reparto Chain by Ireko.exe'))
