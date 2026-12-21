#define MyAppName "VLT Sadalaras"
#ifndef MyAppVersion
  #define MyAppVersion "1.6.1"
#endif
#define MyAppPublisher "VLT"
#define MyAppExeName "VLT Sadalaras.exe"

[Setup]
AppId={{8D6B4F2B-6B2F-4B53-B1C4-4E88B5D9E101}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputDir=..\..\dist
OutputBaseFilename=VLT-Sadalaras-Windows-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a Desktop shortcut for VLT Sadalaras Standalone"; GroupDescription: "Additional shortcuts:"

[Dirs]
Name: "{commonappdata}\VLT Sadalaras"; Permissions: users-modify

[Files]
Source: "..\..\build\VLTSadalaras_artefacts\Release\Standalone\VLT Sadalaras.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\build\VLTSadalaras_artefacts\Release\VST3\VLT Sadalaras.vst3\*"; DestDir: "{commoncf}\VST3\VLT Sadalaras.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\PANDUAN.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\docs\FORMAT-VLTALAT-v2.md"; DestDir: "{app}\docs"; Flags: ignoreversion
; Satu sumber pustaka untuk Standalone dan VST3 (tidak diduplikasi ke {app}).
Source: "..\..\Samples\*"; DestDir: "{commonappdata}\VLT Sadalaras\Samples"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\Assets\*"; DestDir: "{commonappdata}\VLT Sadalaras\Assets"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\Presets\*"; DestDir: "{commonappdata}\VLT Sadalaras\Presets"; Flags: ignoreversion recursesubdirs createallsubdirs onlyifdoesntexist
Source: "..\..\Sessions\*"; DestDir: "{commonappdata}\VLT Sadalaras\Sessions"; Flags: ignoreversion recursesubdirs createallsubdirs onlyifdoesntexist

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch {#MyAppName}"; Flags: nowait postinstall skipifsilent

[Code]
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
  begin
    if not UninstallSilent then
    begin
      if MsgBox('Hapus juga pustaka, rekaman, sesi, dan setelan pengguna di:' + #13#10 +
                ExpandConstant('{commonappdata}\VLT Sadalaras') + #13#10#13#10 +
                'Pilih No untuk mempertahankan data Anda.',
                mbConfirmation, MB_YESNO) = IDYES then
        DelTree(ExpandConstant('{commonappdata}\VLT Sadalaras'), True, True, True);
    end;
  end;
end;
