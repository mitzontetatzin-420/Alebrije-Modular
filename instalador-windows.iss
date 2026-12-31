[Setup]
AppId={{6C0B7B1E-6C1F-4C52-9B7A-1C9A7E1D9101}
AppName=Hiperhilo
AppVersion=0.2.0
AppPublisher=Natural Waves
DefaultDirName={autopf}\Hiperhilo Ojo
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=salida
OutputBaseFilename=Hiperhilo-Instalador-Windows
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
[Files]
Source: "build\Hiperhilo_artefacts\Release\VST3\Hiperhilo.vst3\*"; DestDir: "{commoncf64}\VST3\Hiperhilo.vst3"; Flags: recursesubdirs ignoreversion
Source: "build\Hiperhilo_artefacts\Release\Standalone\Hiperhilo.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "ojo\salida\Hiperhilo Ojo-win32-x64\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
[Icons]
Name: "{autoprograms}\Hiperhilo"; Filename: "{app}\Hiperhilo.exe"
Name: "{autoprograms}\Hiperhilo Ojo"; Filename: "{app}\Hiperhilo Ojo.exe"
