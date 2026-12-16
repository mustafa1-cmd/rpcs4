#define AppName "RPCS4"
#define AppVersion "20260820"
#define AppPublisher "RPCS4 Contributors"

[Setup]
AppId={{A9B4C8B1-5F12-4E60-95A4-7AB3E5F3C9A1}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\RPCS4
DefaultGroupName={#AppName}
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\rpcs4.exe
OutputDir=..\..\dist
OutputBaseFilename=RPCS4-Setup-x64
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
DisableProgramGroupPage=yes
LicenseFile=..\..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "arabic"; MessagesFile: "compiler:Languages\Arabic.isl"

[CustomMessages]
english.CreateDesktopIcon=Create a desktop shortcut
arabic.CreateDesktopIcon=إنشاء اختصار على سطح المكتب
english.AdditionalShortcuts=Additional shortcuts:
arabic.AdditionalShortcuts=اختصارات إضافية:
english.InstallingVCRedist=Installing Microsoft Visual C++ Runtime...
arabic.InstallingVCRedist=جارٍ تثبيت مكتبات Microsoft Visual C++...
english.LaunchRPCS4=Launch RPCS4
arabic.LaunchRPCS4=تشغيل RPCS4

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalShortcuts}"; Flags: unchecked

[Files]
Source: "..\..\stage\bin\*"; DestDir: "{app}"; Excludes: "vc_redist.x64.exe"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\stage\vc_redist.x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall

[Icons]
Name: "{autoprograms}\RPCS4"; Filename: "{app}\rpcs4.exe"
Name: "{autodesktop}\RPCS4"; Filename: "{app}\rpcs4.exe"; Tasks: desktopicon

[Run]
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "{cm:InstallingVCRedist}"; Flags: waituntilterminated; Check: not IsVCRedistInstalled
Filename: "{app}\rpcs4.exe"; Description: "{cm:LaunchRPCS4}"; Flags: postinstall nowait skipifsilent

[Code]
function IsVCRedistInstalled: Boolean;
var
  Installed: Cardinal;
begin
  Result := RegQueryDWordValue(HKLM64,
    'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64',
    'Installed', Installed) and (Installed = 1);
end;
