#define AppVersion GetVersionNumbersString("..\build\PulseWatch.exe")
[Setup]
AppId=PulseWatch.Benjamin1Fisher
AppName=PulseWatch
AppVersion={#AppVersion}
AppPublisher=Benjamin Fisher
AppPublisherURL=https://github.com/Benjamin-1Fisher/PulseWatch-OSS
AppSupportURL=https://github.com/Benjamin-1Fisher/PulseWatch-OSS/issues
DefaultDirName={localappdata}\Programs\PulseWatch
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.19041
DisableProgramGroupPage=yes
DisableDirPage=yes
DisableReadyPage=yes
WizardStyle=modern
SetupIconFile=PulseWatch.ico
UninstallDisplayIcon={app}\PulseWatch.ico
OutputDir=..\build\installer
OutputBaseFilename=PulseWatch-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
CloseApplicationsFilter=PulseWatch.exe
RestartApplications=no
VersionInfoVersion={#AppVersion}
VersionInfoProductName=PulseWatch
VersionInfoProductVersion={#AppVersion}
VersionInfoCompany=Benjamin Fisher

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "hebrew"; MessagesFile: "compiler:Languages\Hebrew.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "..\build\PulseWatch.exe"; DestDir: "{app}"
Source: "PulseWatch.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\PulseWatch"; Filename: "{app}\PulseWatch.exe"; IconFilename: "{app}\PulseWatch.ico"
Name: "{userdesktop}\PulseWatch"; Filename: "{app}\PulseWatch.exe"; IconFilename: "{app}\PulseWatch.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\PulseWatch.exe"; Description: "{cm:LaunchProgram,PulseWatch}"; Flags: nowait postinstall skipifsilent
