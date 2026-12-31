[Setup]
AppId={{6C0B7B1E-6C1F-4C52-9B7A-1C9A7E1D9101}
AppName=Icpatl
AppVersion=0.1.0
AppPublisher=Natural Waves
DefaultDirName={autopf}\Icpatl Ojo
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=salida
OutputBaseFilename=Icpatl-Instalador-Windows
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
[Files]
Source: "build\Icpatl_artefacts\Release\VST3\Icpatl.vst3\*"; DestDir: "{commoncf64}\VST3\Icpatl.vst3"; Flags: recursesubdirs ignoreversion
Source: "build\Icpatl_artefacts\Release\Standalone\Icpatl.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "ojo\salida\Icpatl Ojo-win32-x64\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
[Icons]
Name: "{autoprograms}\Icpatl"; Filename: "{app}\Icpatl.exe"
Name: "{autoprograms}\Icpatl Ojo"; Filename: "{app}\Icpatl Ojo.exe"
