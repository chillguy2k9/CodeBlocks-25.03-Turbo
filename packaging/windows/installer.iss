#ifndef AppVersion
  #define AppVersion "25.03-turbo.1"
#endif
#ifndef StageDir
  #error "Pass /DStageDir=<path>"
#endif
#ifndef OutputDir
  #error "Pass /DOutputDir=<path>"
#endif
#ifndef WithMinGW
  #define WithMinGW "0"
#endif

#if Str(WithMinGW) == "1"
  #ifndef MinGWDir
    #error "Pass /DMinGWDir=<path> when /DWithMinGW=1"
  #endif
  #define PkgSuffix "-win64-mingw-setup"
  #define EditionName "Code::Blocks 25.03 Turbo (with MinGW-w64)"
#else
  #define PkgSuffix "-win64-setup"
  #define EditionName "Code::Blocks 25.03 Turbo"
#endif

[Setup]
AppId={{7E82D7F4-9B6A-4E63-9C4D-CB2503700001}
AppName={#EditionName}
AppVersion={#AppVersion}
AppVerName={#EditionName} {#AppVersion}
AppPublisher=Code::Blocks 25.03 Turbo Contributors
DefaultDirName={autopf}\CodeBlocks-25.03-Turbo
DefaultGroupName=CodeBlocks 25.03 Turbo
DisableProgramGroupPage=yes
DisableDirPage=no
UsePreviousTasks=no
LicenseFile=..\..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=CodeBlocks-25.03-Turbo-{#AppVersion}{#PkgSuffix}
SetupIconFile=..\..\launcher\app.ico
Compression=lzma2/fast
LZMANumBlockThreads=2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ChangesAssociations=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional shortcuts:"
Name: "startmenuicon"; Description: "Create a &Start Menu shortcut"; GroupDescription: "Additional shortcuts:"
Name: "assoc_cpp"; Description: "Associate .c, .cpp, .cc, .cxx, .h, .hpp, and .cbp files with Code::Blocks 25.03 Turbo"; GroupDescription: "File associations:"

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "portable.flag,config\*,*.conf,*.old,*.log,*.RPT"
#if Str(WithMinGW) == "1"
Source: "{#MinGWDir}\*"; DestDir: "{app}\MinGW"; Flags: ignoreversion recursesubdirs createallsubdirs
#endif

[Icons]
Name: "{autoprograms}\CodeBlocks 25.03 Turbo"; Filename: "{app}\CodeBlocks-Turbo.exe"; IconFilename: "{app}\CodeBlocks-Turbo.exe"; Tasks: startmenuicon
Name: "{autodesktop}\CodeBlocks 25.03 Turbo"; Filename: "{app}\CodeBlocks-Turbo.exe"; IconFilename: "{app}\CodeBlocks-Turbo.exe"; Tasks: desktopicon

[Registry]
Root: HKA; Subkey: "Software\Classes\.cbp"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Project"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\.c"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Source"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\.cpp"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Source"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\.cc"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Source"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\.cxx"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Source"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\.h"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Source"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\.hpp"; ValueType: string; ValueName: ""; ValueData: "CodeBlocksTurbo.Source"; Flags: uninsdeletevalue; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\CodeBlocksTurbo.Project"; ValueType: string; ValueName: ""; ValueData: "Code::Blocks Project File"; Flags: uninsdeletekey; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\CodeBlocksTurbo.Project\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\CodeBlocks-Turbo.exe,0"; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\CodeBlocksTurbo.Project\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\CodeBlocks-Turbo.exe"" ""%1"""; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\CodeBlocksTurbo.Source"; ValueType: string; ValueName: ""; ValueData: "C/C++ Source File"; Flags: uninsdeletekey; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\CodeBlocksTurbo.Source\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\CodeBlocks-Turbo.exe,0"; Tasks: assoc_cpp
Root: HKA; Subkey: "Software\Classes\CodeBlocksTurbo.Source\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\CodeBlocks-Turbo.exe"" ""%1"""; Tasks: assoc_cpp

[Run]
Filename: "{app}\CodeBlocks-Turbo.exe"; Description: "{cm:LaunchProgram,Code::Blocks 25.03 Turbo}"; Flags: nowait postinstall skipifsilent
