; Offline Windows x64 distribution. All app files are installed directly by Inno Setup.
; Stable product ID for upgrades. A test build has entirely separate paths and identities.
#define AppTitle "英雄联盟皮肤图鉴"
#define FolderName "LOL Skin Information Searching"
#define ExeName "SkinAtlas.exe"
#ifdef AtlasTest
  #define StartFolder AtlasTest + "\Menu"
  #define DesktopFolder AtlasTest + "\Desktop"
  #define InstallFolder AtlasTest + "\App"
#else
  #define StartFolder "{group}"
  #define DesktopFolder "{commondesktop}"
  #define InstallFolder "{commonpf32}\" + FolderName
#endif

[Setup]
AppId={{{#AtlasId}}
AppName={#AppTitle}
AppVersion={#AtlasVersion}
AppVerName={#AppTitle} v{#AtlasVersion}
AppPublisher={#FolderName}
AppPublisherURL=https://github.com/DerrickLi0629/LOL-Skin-Information-Searching
AppUpdatesURL=https://github.com/DerrickLi0629/LOL-Skin-Information-Searching/releases
UninstallDisplayName={#AppTitle}
UninstallDisplayIcon={app}\{#ExeName}
UninstallFilesDir={app}\Uninstall
SetupIconFile={#AtlasIcon}
VersionInfoVersion={#AtlasNumeric}
VersionInfoProductVersion={#AtlasNumeric}
VersionInfoProductTextVersion={#AtlasVersion}
VersionInfoProductName={#AppTitle}
VersionInfoDescription={#AppTitle} v{#AtlasVersion} 安装程序
VersionInfoCompany={#FolderName}
DefaultDirName={#InstallFolder}
DefaultGroupName={#AppTitle}
SetupArchitecture=x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
#ifdef AtlasTest
PrivilegesRequired=lowest
#else
PrivilegesRequired=admin
#endif
SetupMutex=SkinAtlasSetup-{#AtlasId}
DisableStartupPrompt=yes
DisableWelcomePage=yes
DisableDirPage=no
DisableProgramGroupPage=yes
AllowNoIcons=yes
UsePreviousAppDir=yes
UsePreviousGroup=yes
UsePreviousTasks=yes
DirExistsWarning=no
WizardStyle=modern dynamic windows11
WizardImageFile=compass.png
WizardSmallImageFile={#AtlasBadge}
WizardSizePercent=105,105
ShowLanguageDialog=no
Compression=lzma2/fast
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
AllowCancelDuringInstall=yes
ShowTasksTreeLines=no
OutputBaseFilename=LOL-Skin-Information-Searching_v{#AtlasVersion}_Setup

[Languages]
Name: "zh_CN"; MessagesFile: "compiler:Languages\ChineseSimplified.isl"

[LangOptions]
DialogFontName=Microsoft YaHei UI
DialogFontSize=9

[Messages]
SetupWindowTitle=安装 %1
WizardSelectDir=选择安装位置
SelectDirDesc=[name] v{#AtlasVersion}     ·     Windows x64
SelectDirLabel3=国服 26.24   ·   173 位英雄   ·   1,977 款皮肤   ·   225 个系列
SelectDirBrowseLabel=点击「下一步」继续，或点「浏览」选择其他位置。
WizardReady=确认安装
ReadyLabel1=[name/ver]     ·     Windows x64
ReadyLabel2a=确认以下选项后点击「安装」。如需修改，请返回上一步。
ReadyLabel2b=确认以下选项后点击「安装」。
WizardInstalling=正在安装图鉴
InstallingLabel=正在安装程序、皮肤档案和原画资源，请稍候。
FinishedHeadingLabel=图鉴已安装
FinishedLabel=[name/ver] 已准备就绪。%n皮肤档案和原画可离线浏览，收藏与设置已保留。
FinishedLabelNoIcons=[name/ver] 已准备就绪。%n可在安装目录中打开 SkinAtlas.exe。
ClickFinish=勾选需要的项目，然后点击「完成」。
ConfirmUninstall=要卸载 %1 吗？%n%n将移除程序、离线资源和快捷方式，保留你的收藏和设置。
UninstalledAll=%1 已卸载。本机收藏与设置已保留。
ButtonNext=下一步(&N) >
ButtonBack=< 上一步(&B)
ButtonWizardBrowse=浏览(&R)…
ReadyMemoDir=安装位置
ReadyMemoGroup=开始菜单
ReadyMemoTasks=快捷方式

[Tasks]
Name: "desktopicon"; Description: "创建桌面快捷方式(&D)"; GroupDescription: "桌面"

[Files]
Source: "{#StartTool}"; DestDir: "{tmp}"; Flags: dontcopy noencryption
Source: "{#AtlasDir}\SkinAtlas.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#AtlasDir}\Data\Catalog.bin"; DestDir: "{app}\Data"; Flags: ignoreversion
Source: "{#AtlasDir}\Assets\Champions.png"; DestDir: "{app}\Assets"; Flags: ignoreversion
Source: "{#AtlasDir}\Assets\Splash.pack"; DestDir: "{app}\Assets"; Flags: ignoreversion nocompression
Source: "{#AtlasDir}\Assets\Gallery.bin"; DestDir: "{app}\Assets"; Flags: ignoreversion
Source: "{#AtlasDir}\Help\Guide.html"; DestDir: "{app}\Help"; Flags: ignoreversion; AfterInstall: VerifyPayload

[Icons]
Name: "{#StartFolder}\{#AppTitle}"; Filename: "{app}\{#ExeName}"; WorkingDir: "{app}"; Comment: "浏览皮肤、原画和收藏"; Check: not WizardNoIcons
Name: "{#StartFolder}\卸载{#AppTitle}"; Filename: "{uninstallexe}"; WorkingDir: "{app}"; Check: not WizardNoIcons

[Code]
const
  OriginalProduct = '{{#PreviousMSI}}';
  OurEntry = 'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{{#AtlasId}}_is1';
#ifdef AtlasTest
  OldName = '{#TestOldName}';
  AppRegistry = HKCU64;
  InstallContext = 2;
#else
  OldName = '{#AppTitle}';
  AppRegistry = HKLM64;
  InstallContext = 4;
#endif

var
  Legacy, Maintenance, IsUpgrade, CompletePayload, RemovedPrior, KeepDesktop: Boolean;
  OldLocation, PreviousLocation, CachedPackage, OriginalSource: String;
  DesktopBox, PinBox, LaunchBox: TNewCheckBox;
  ShortcutStatus: TNewStaticText;
  FinishPrepared, Finishing, FinishDone: Boolean;
  HasDesktopChoice: Boolean;
  SavedDesktopChoice: Cardinal;
  InitialStartState: Integer;

function MsiSetInternalUI(Level: Cardinal; Owner: THandle): Cardinal;
  external 'MsiSetInternalUI@{sys}\msi.dll stdcall setuponly';
function MsiGetProductInfo(Product, Attribute, Value: String; var Len: Cardinal): Cardinal;
  external 'MsiGetProductInfoW@{sys}\msi.dll stdcall setuponly';
function MsiQueryProductState(Product: String): Integer;
  external 'MsiQueryProductStateW@{sys}\msi.dll stdcall setuponly';
function MsiConfigureProductEx(Product: String; Level, State: Integer; Options: String): Cardinal;
  external 'MsiConfigureProductExW@{sys}\msi.dll stdcall setuponly';
function EnumSource(Product: String; UserSid: THandle; Context, Flags, Index: Cardinal; Buffer: String; var Len: Cardinal): Cardinal;
  external 'MsiSourceListEnumSourcesW@{sys}\msi.dll stdcall setuponly';
function MsiInstallProduct(PackagePath, Options: String): Cardinal;
  external 'MsiInstallProductW@{sys}\msi.dll stdcall setuponly';
function CloseNativeHandle(Handle: THandle): Boolean;
  external 'CloseHandle@kernel32.dll stdcall';
function OpenExisting(Name: String; Access, Share: Cardinal; Security: THandle; Disposition, Flags: Cardinal; Template: THandle): THandle;
  external 'CreateFileW@kernel32.dll stdcall';

function ProductInfo(Attribute: String): String;
var
  LengthInChars: Cardinal;
begin
  LengthInChars := 1024;
  SetLength(Result, LengthInChars);
  if MsiGetProductInfo(OriginalProduct, Attribute, Result, LengthInChars) = 0 then
    SetLength(Result, LengthInChars)
  else
    Result := '';
end;

function EqualPath(A, B: String): Boolean;
begin
  Result := CompareText(RemoveBackslashUnlessRoot(ExpandFileName(A)),
                        RemoveBackslashUnlessRoot(ExpandFileName(B))) = 0;
end;

function OldProductMatches: Boolean;
begin
  Result := (MsiQueryProductState(OriginalProduct) = 5)
        and (ProductInfo('InstalledProductName') = OldName)
        and (ProductInfo('VersionString') = '1.2.1')
        and EqualPath(ProductInfo('InstallLocation'), ExpandConstant('{#InstallFolder}'));
#ifndef AtlasTest
  Result := Result and RegKeyExists(HKLM64,
      'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\' + OriginalProduct);
#endif
end;

function CanReplace(FileName: String): Boolean;
var
  FileHandle: THandle;
begin
  Result := True;
  if not FileExists(FileName) then exit;
  FileHandle := OpenExisting(FileName, $40000000, 0, 0, 3, 0, 0);
  Result := (FileHandle <> THandle(-1));
  if Result then CloseNativeHandle(FileHandle);
end;

function InitializeSetup: Boolean;
var
  Existing: String;
  PriorVersion, NewVersion: Int64;
begin
  Result := False;
  Legacy := MsiQueryProductState(OriginalProduct) = 5;
  if Legacy then begin
    if not OldProductMatches then begin
      SuppressibleMsgBox('已有安装的名称或路径不匹配。请先检查 Windows 的已安装应用。', mbError, MB_OK, IDOK);
      exit;
    end;
    OldLocation := ProductInfo('InstallLocation');
  end;
  Maintenance := RegQueryStringValue(AppRegistry, OurEntry, 'InstallLocation', PreviousLocation);
  if Maintenance then begin
    { Inno replaces this key during the install. Capture the previous choice first. }
    HasDesktopChoice := RegQueryDWordValue(AppRegistry, OurEntry, 'SkinAtlasDesktop', SavedDesktopChoice);
    if (not RegQueryStringValue(AppRegistry, OurEntry, 'DisplayVersion', Existing))
      or (not StrToVersion(Existing, PriorVersion)) or (not StrToVersion('{#AtlasVersion}', NewVersion))
      or (ComparePackedVersion(PriorVersion, NewVersion) > 0) then begin
      SuppressibleMsgBox('本机有更新的图鉴，或版本信息无法识别。请使用对应版本的安装包。', mbError, MB_OK, IDOK);
      exit;
    end;
    IsUpgrade := ComparePackedVersion(PriorVersion, NewVersion) < 0;
  end;
  Result := True;
end;

#include "portable.iss"

procedure InitializeWizard;
var
  Choice: String;
begin
  WizardForm.ReadyMemo.ScrollBars := ssVertical;
  WizardForm.ReadyMemo.WordWrap := True;
  with WizardForm.WizardSmallBitmapImage do begin
    Width := ScaleX(36);
    Height := Width;
    Top := (WizardForm.MainPanel.ClientHeight - Height) div 2;
    Left := WizardForm.MainPanel.ClientWidth - Width - ScaleX(22);
  end;
  if Legacy and (not Maintenance) then begin
    KeepDesktop := FileExists(ExpandConstant('{#DesktopFolder}\{#AppTitle}.lnk'));
#ifndef AtlasTest
    if RegQueryStringValue(HKLM32, 'Software\LOL Skin Information Searching\Setup', 'LinkChoice', Choice) then
      KeepDesktop := (Choice = 'D1');
#endif
    if not KeepDesktop then WizardSelectTasks('!desktopicon');
    WizardForm.SelectDirLabel.Caption := '检测到已安装的图鉴。将替换旧版程序，保留收藏和设置。';
  end;
end;

function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
var
  StartEntry: String;
begin
  if WizardNoIcons then StartEntry := '不创建' else StartEntry := WizardGroupValue;
  Result := '安装位置' + NewLine + Space + WizardDirValue + NewLine + NewLine +
            '开始菜单 · 所有应用    ' + StartEntry + NewLine + NewLine +
            '完成后可选择创建桌面图标、固定到「开始」菜单或打开图鉴。';
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := (PageID = wpSelectTasks) or (Maintenance and (PageID = wpSelectDir));
end;

function ManagedLink(const LinkName: String; IsRemovalLink: Boolean): Boolean;
var
  Shell, Shortcut: Variant;
  LinkTarget, LinkArgs, Uninstaller: String;
begin
  Result := False;
  if not FileExists(LinkName) then exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    Shortcut := Shell.CreateShortcut(LinkName);
    LinkTarget := Shortcut.TargetPath;
    LinkArgs := Shortcut.Arguments;
    if (LinkArgs <> '') or (LinkTarget = '') then exit;
    if IsRemovalLink then begin
      Result := Maintenance and RegQueryStringValue(AppRegistry, OurEntry, 'UninstallString', Uninstaller)
        and EqualPath(LinkTarget, RemoveQuotes(Uninstaller))
        and EqualPath(ExtractFileDir(LinkTarget), ExpandConstant('{app}\Uninstall'));
    end else
      Result := EqualPath(LinkTarget, ExpandConstant('{app}\{#ExeName}')) or
        (Legacy and EqualPath(LinkTarget, AddBackslash(OldLocation) + '{#ExeName}'));
  except
    Log('Could not validate the existing shortcut.');
  end;
end;

function LinkConflict(const LinkName: String; IsRemovalLink: Boolean): Boolean;
begin
  Result := FileExists(LinkName) and (not ManagedLink(LinkName, IsRemovalLink));
end;

function CanReplaceFiles(const Folder: String): Boolean;
var
  Base: String;
begin
  Base := AddBackslash(Folder);
  Result := CanReplace(Base + '{#ExeName}') and CanReplace(Base + 'Data\Catalog.bin')
    and CanReplace(Base + 'Assets\Champions.png') and CanReplace(Base + 'Assets\Splash.pack')
    and CanReplace(Base + 'Assets\Gallery.bin') and CanReplace(Base + 'Help\Guide.html');
end;

#include "finish.iss"

procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpReady then begin
    ShowPortableChoices;
    if Maintenance and (not IsUpgrade) then begin
      WizardForm.PageNameLabel.Caption := '修复安装';
      WizardForm.PageDescriptionLabel.Caption := '{#AppTitle} v{#AtlasVersion}     ·     Windows x64';
      WizardForm.ReadyLabel.Caption := '将恢复程序、离线资源及选中的快捷方式。收藏与设置会保留。';
      WizardForm.NextButton.Caption := '修复(&R)';
    end else if Legacy or IsUpgrade then begin
      WizardForm.PageNameLabel.Caption := '更新图鉴';
      WizardForm.PageDescriptionLabel.Caption := '{#AppTitle} v{#AtlasVersion}     ·     Windows x64';
      WizardForm.ReadyLabel.Caption := '将更新本机程序和快捷方式。已导入的收藏和偏好设置会保留。';
      WizardForm.NextButton.Caption := '更新(&U)';
    end;
  end;
  if CurPageID = wpFinished then begin
    if Maintenance and (not IsUpgrade) then
      WizardForm.FinishedHeadingLabel.Caption := '图鉴已修复'
    else if Legacy or IsUpgrade then
      WizardForm.FinishedHeadingLabel.Caption := '图鉴已更新';
    PrepareFinish;
    Finishing := True;
    try
      FinishPortableMigration;
    finally
      Finishing := False;
    end;
  end;
end;

procedure CheckFile(const Base, Name, Expected: String);
begin
  if CompareText(GetSHA256OfFile(AddBackslash(Base) + Name), Expected) <> 0 then
    RaiseException('安装文件未通过校验。请重新获取安装包。' + #13#10 + Name);
end;

procedure VerifyFiles(const Base: String);
begin
  CheckFile(Base, 'SkinAtlas.exe', '{#FileHash0}');
  CheckFile(Base, 'Data\Catalog.bin', '{#FileHash1}');
  CheckFile(Base, 'Assets\Champions.png', '{#FileHash2}');
  CheckFile(Base, 'Assets\Splash.pack', '{#FileHash3}');
  CheckFile(Base, 'Assets\Gallery.bin', '{#FileHash4}');
  CheckFile(Base, 'Help\Guide.html', '{#FileHash5}');
end;

procedure VerifyPayload;
begin
  VerifyFiles(ExpandConstant('{app}'));
  CompletePayload := True;
  Log('All six SkinAtlas payload files verified.');
end;

{ Only the single known previous MSI can ever be used for recovery. The new EXE
  needs no MSI for a clean installation, repairs or subsequent upgrades. }
procedure TrySource(const Directory: String);
var
  FileName, Candidate: String;
begin
  OriginalSource := Directory;
  if (Length(OriginalSource) < 3) or (OriginalSource[2] <> ':') or
     (Pos('"', OriginalSource) <> 0) or (Pos(';', OriginalSource) <> 0) then exit;
  FileName := ProductInfo('PackageName');
  if (FileName = '') or (FileName <> ExtractFileName(FileName)) or (Pos(':', FileName) <> 0) then exit;
  Candidate := AddBackslash(OriginalSource) + FileName;
  if not FileExists(Candidate) then exit;
  if CompareText(GetSHA256OfFile(Candidate), '{#PreviousHash}') <> 0 then exit;
  Candidate := ExpandConstant('{tmp}\') + FileName;
  if (not CopyFile(AddBackslash(OriginalSource) + FileName, Candidate, False)) or
     (CompareText(GetSHA256OfFile(Candidate), '{#PreviousHash}') <> 0) then exit;
  CachedPackage := Candidate;
  Log('Verified an independent recovery copy of the prior installer.');
end;

procedure SaveRecoveryPackage;
var
  Directory: String;
  Len, Index: Cardinal;
begin
  CachedPackage := '';
  TrySource(ProductInfo('InstallSource'));
  { After a rollback the original folder remains in Windows Installer's source list. }
  Index := 0;
  while (CachedPackage = '') and (Index < 32) do begin
    Len := 2048;
    SetLength(Directory, Len);
    if EnumSource(OriginalProduct, 0, InstallContext, 1, Index, Directory, Len) <> 0 then break;
    SetLength(Directory, Len);
    TrySource(Directory);
    Index := Index + 1;
  end;
  if CachedPackage = '' then TrySource(ExpandConstant('{src}'));
end;

function RestorePrior: Boolean;
var
  Status, OldUI: Cardinal;
  Properties: String;
begin
  Result := not RemovedPrior;
  if Result or (CachedPackage = '') then exit;
  if CompareText(GetSHA256OfFile(CachedPackage), '{#PreviousHash}') <> 0 then exit;
  Properties := 'REBOOT=ReallySuppress SOURCELIST="' + RemoveBackslashUnlessRoot(OriginalSource) + '"';
  if KeepDesktop then Properties := Properties + ' DESKTOPLINK=1'
                 else Properties := Properties + ' DESKTOPLINK=0';
#ifdef AtlasTest
  Properties := Properties + ' TESTROOT="{#AtlasTest}"';
#endif
  OldUI := MsiSetInternalUI(2, 0);
  try
    Status := MsiInstallProduct(CachedPackage, Properties);
    Result := (Status = 0) and OldProductMatches;
    Log(Format('Restoring previous installation, result %d', [Status]));
  finally
    MsiSetInternalUI(OldUI, 0);
  end;
  if Result then RemovedPrior := False;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Status, OldUI: Cardinal;
  Destination, LinkName: String;
begin
  Result := '';
  Destination := ExpandConstant('{app}');
#ifdef AtlasTest
  if not EqualPath(Destination, ExpandConstant('{#InstallFolder}')) then begin
    Result := '测试必须使用独立的临时目录。';
    exit;
  end;
#endif
  if Maintenance and (not EqualPath(Destination, PreviousLocation)) then begin
    Result := '请在原安装目录中修复或更新图鉴。';
    exit;
  end;
  LinkName := ExpandConstant('{#DesktopFolder}\{#AppTitle}.lnk');
  if WizardSilent and DesktopDefault and LinkConflict(LinkName, False) then begin
    Result := '桌面上有同名的其他快捷方式。请先重命名该快捷方式，再继续安装。';
    exit;
  end;
  if (not WizardNoIcons) and
    (LinkConflict(ExpandConstant('{#StartFolder}\{#AppTitle}.lnk'), False) or
     LinkConflict(ExpandConstant('{#StartFolder}\卸载{#AppTitle}.lnk'), True)) then begin
    Result := '开始菜单中有同名的其他快捷方式。请先重命名该快捷方式，再继续安装。';
    exit;
  end;
  if (not Maintenance) and ((not Legacy) or (not EqualPath(Destination, OldLocation)))
    and (FileExists(AddBackslash(Destination) + 'SkinAtlas.exe')
      or FileExists(AddBackslash(Destination) + 'Data\Catalog.bin')
      or FileExists(AddBackslash(Destination) + 'Assets\Splash.pack')
      or FileExists(AddBackslash(Destination) + 'Assets\Gallery.bin')
      or FileExists(AddBackslash(Destination) + 'Assets\Champions.png')
      or FileExists(AddBackslash(Destination) + 'Help\Guide.html')) then begin
    Result := '所选文件夹有同名文件。请返回并选择一个新的文件夹。';
    exit;
  end;
  if (Maintenance and (not CanReplaceFiles(Destination)))
    or (Legacy and (not CanReplaceFiles(OldLocation))) then begin
    Result := '图鉴文件正在使用或无法替换。请先退出图鉴，再重试。';
    exit;
  end;
  if (not Legacy) or RemovedPrior then exit;
  if not OldProductMatches then begin
    Result := '检测到原安装已变化。请重新打开安装程序。';
    exit;
  end;
  try
    if ExtractTemporaryFiles('{app}\*') <> 6 then begin
      Result := '安装包内容不完整，请重新获取。';
      exit;
    end;
    VerifyFiles(ExpandConstant('{tmp}\') + '{app}');
    Log('Verified replacement payload before migrating.');
    SaveRecoveryPackage;
  except
    Result := '无法预先校验安装文件，旧版仍保留。' + #13#10 + GetExceptionMessage;
    exit;
  end;
  if CachedPackage = '' then begin
    Result := '找不到可供恢复的旧版安装包。请将原安装包放回原位后重试，或先在 Windows 中卸载旧版。收藏和设置会保留。';
    exit;
  end;
  OldUI := MsiSetInternalUI(2, 0);
  try
    Status := MsiConfigureProductEx(OriginalProduct, 0, 2, 'REBOOT=ReallySuppress MSIRESTARTMANAGERCONTROL=DisableShutdown');
    RemovedPrior := MsiQueryProductState(OriginalProduct) = -1;
    Log(Format('Previous SkinAtlas removal result %d', [Status]));
  finally
    MsiSetInternalUI(OldUI, 0);
  end;
  if (Status <> 0) or (not RemovedPrior) then begin
    if RemovedPrior then RestorePrior;
    Result := Format('无法替换旧版，请退出图鉴后重试。Windows 错误 %d。', [Status]);
    exit;
  end;
#ifdef AtlasTest
  #ifdef TestRollback
    Result := '模拟安装中断，验证旧版恢复。';
    if not RestorePrior then Result := '旧版恢复失败。';
  #endif
#endif
end;

procedure CurStepChanged(Step: TSetupStep);
begin
  if Step = ssPostInstall then begin
    if not CompletePayload then RaiseException('文件校验未完成。');
    RemovedPrior := False;
    if WizardSilent then begin
      if not ApplyDesktop(DesktopDefault) then Log('The desktop shortcut could not be changed.');
    end else begin
      { Consult the shell while progress is still visible so the final page paints once. }
      InitialStartState := StartAction('--status');
    end;
  end;
end;

procedure CurUninstallStepChanged(Step: TUninstallStep);
var
  Name: String;
begin
  if Step = usUninstall then begin
    Name := ExpandConstant('{#DesktopFolder}\{#AppTitle}.lnk');
    if ManagedLink(Name, False) and (not DeleteFile(Name)) then
      Log('The desktop shortcut could not be removed.');
  end;
end;

procedure DeinitializeSetup;
begin
  FreePortablePaths;
  if RemovedPrior and (not RestorePrior) then
    SuppressibleMsgBox('旧版未能自动恢复，请重新运行安装程序。收藏和设置仍保留。', mbError, MB_OK, IDOK);
end;
