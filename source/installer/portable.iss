{ Offer migration on the existing Ready page, with a visible, reversible choice
  for each file. Unattended installs never retire a user's portable executable. }
const
  PortableName = 'LOL-Skin-Information-Searching_v1.1.exe';
  CheckedV11 = 20;
  RunningV11 = 21;
  RecycledV11 = 24;
var
  PortablePaths: TStringList;
  PortableList: TNewCheckListBox;
  PortableInfo, PortableFolder: TNewStaticText;
  PortableBrowse: TNewButton;
  PortableDone, PortableBusy: Boolean;
  MemoBottom: Integer;

function V11Action(const FileName: String; Retire: Boolean): Integer;
var
  Tool, Args, Destination: String;
  Code: Integer;
begin
  Result := 0;
  if WizardSilent or (FileName = '') or (Pos('"', FileName) <> 0) then exit;
  try
    if Retire then begin
      if not CompletePayload then exit;
      Destination := ExpandConstant('{app}\{#ExeName}');
      if (Pos('"', Destination) <> 0) or (not FileExists(Destination)) then exit;
      Args := '--migrate-v11 "' + FileName + '" "' + Destination + '"';
    end else
      Args := '--check-v11 "' + FileName + '"';
    Tool := ExpandConstant('{tmp}\SkinAtlasStart.exe');
    if not FileExists(Tool) then ExtractTemporaryFile('SkinAtlasStart.exe');
    if CompareText(GetSHA256OfFile(Tool), '{#StartToolHash}') <> 0 then exit;
    if ExecAsOriginalUser(Tool, Args, ExpandConstant('{tmp}'), SW_HIDE, ewWaitUntilTerminated, Code) then
      Result := Code;
    Log(Format('v1.1 portable verification or transfer result %d.', [Result]));
  except
    Log('Could not verify or retire v1.1. No further action for this file.');
  end;
end;

procedure DescribePortable(Sender: TObject);
var
  I: Integer;
begin
  I := PortableList.ItemIndex;
  if (I < 0) or (I >= PortablePaths.Count) then exit;
  PortableList.Hint := PortablePaths[I];
  PortableFolder.Hint := PortablePaths[I];
  PortableFolder.Caption := '所在位置    ' + ExtractFileDir(PortablePaths[I]);
end;

procedure LayoutPortableChoices;
var
  HeaderTop, I: Integer;
  Folder: String;
begin
  HeaderTop := MemoBottom - ScaleY(27);
  PortableList.Visible := PortablePaths.Count > 0;
  PortableFolder.Visible := PortableList.Visible;
  if PortableList.Visible then begin
    HeaderTop := HeaderTop - ScaleY(58);
    if PortablePaths.Count > 1 then begin
      HeaderTop := HeaderTop - ScaleY(23);
      for I := 0 to PortablePaths.Count-1 do begin
        Folder := ExtractFileName(ExtractFileDir(PortablePaths[I]));
        if Length(Folder) > 13 then Folder := Copy(Folder, 1, 11) + '…';
        PortableList.ItemSubItem[I] := Folder;
      end;
    end;
    PortableInfo.Caption := '安装成功后，将勾选的 v1.1 便携版移入回收站';
  end else
    PortableInfo.Caption := '从 v1.1 升级？可选择旧程序，安装成功后移入回收站。';
  WizardForm.ReadyMemo.Height := HeaderTop - WizardForm.ReadyMemo.Top - ScaleY(8);
  PortableInfo.Top := HeaderTop + ScaleY(4);
  PortableBrowse.Top := HeaderTop;
  PortableList.Top := HeaderTop + ScaleY(31);
  PortableFolder.Top := MemoBottom - ScaleY(20);
  PortableList.Height := PortableFolder.Top - PortableList.Top - ScaleY(5);
  DescribePortable(nil);
end;

procedure OfferPortable(const FileName: String; Manual: Boolean);
var
  I, Status: Integer;
begin
  if (FileName = '') or (Length(FileName) >= 260) or (not FileExists(FileName)) then begin
    if Manual then PortableInfo.Caption := '无法读取该文件，请选择本机的 v1.1 便携版。';
    exit;
  end;
  I := PortablePaths.IndexOf(FileName);
  if I >= 0 then begin
    if Manual then PortableList.Checked[I] := True;
    exit;
  end;
  Status := V11Action(FileName, False);
  if (Status <> CheckedV11) and (Status <> RunningV11) then begin
    if Manual then PortableInfo.Caption := '未通过 v1.1 文件校验，已保留该文件。';
    exit;
  end;
  I := PortablePaths.Add(FileName);
  PortableList.AddCheckBox(ExtractFileName(FileName), '', 0, True, True, False, False, nil);
  PortableList.ItemIndex := I;
  LayoutPortableChoices;
  if Status = RunningV11 then
    PortableInfo.Caption := '请先退出 v1.1，或取消勾选以保留旧版。';
end;

procedure BrowsePortable(Sender: TObject);
var
  FileName: String;
begin
  if PortableBusy then exit;
  FileName := '';
  if not GetOpenFileName('选择 v1.1 便携版程序', FileName, ExpandConstant('{src}'),
                         '应用程序 (*.exe)|*.exe', 'exe') then exit;
  PortableBusy := True;
  WizardForm.NextButton.Enabled := False;
  try
    OfferPortable(FileName, True);
  finally
    WizardForm.NextButton.Enabled := True;
    PortableBusy := False;
  end;
end;

#ifndef AtlasTest
function WindowProcess(H: HWND; var ProcessId: Cardinal): Cardinal;
  external 'GetWindowThreadProcessId@user32.dll stdcall setuponly';
function QueryProcess(Access: Cardinal; Inherit: Boolean; ProcessId: Cardinal): THandle;
  external 'OpenProcess@kernel32.dll stdcall setuponly';
function QueryImageName(H: THandle; Flags: Cardinal; Buffer: String; var Length: Cardinal): Boolean;
  external 'QueryFullProcessImageNameW@kernel32.dll stdcall setuponly';

procedure CheckRunningPortable;
var
  W: HWND;
  ProcessId, Size: Cardinal;
  Process: THandle;
  Path: String;
begin
  W := FindWindowByClassName('LoLSkinQueryOfflineV1');
  if W = 0 then exit;
  if WindowProcess(W, ProcessId) = 0 then exit;
  Process := QueryProcess($1000, False, ProcessId);
  if Process = 0 then exit;
  try
    Size := 260;
    SetLength(Path, Size);
    if QueryImageName(Process, 0, Path, Size) then begin
      SetLength(Path, Size);
      OfferPortable(Path, False);
    end;
  finally
    CloseNativeHandle(Process);
  end;
end;
#endif

procedure FindPortable;
var
  DownloadFolder: String;
begin
#ifdef AtlasTest
  DownloadFolder := '{#AtlasTest}\Downloads';
  OfferPortable('{#AtlasTest}\Desktop\' + PortableName, False);
  OfferPortable('{#AtlasTest}\' + PortableName, False);
#else
  CheckRunningPortable;
  OfferPortable(ExpandConstant('{userdesktop}\') + PortableName, False);
  OfferPortable(ExpandConstant('{src}\') + PortableName, False);
  if not RegQueryStringValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Explorer\Shell Folders',
        '{374DE290-123F-4565-9164-39C4925E467B}', DownloadFolder) then
    DownloadFolder := GetEnv('USERPROFILE') + '\Downloads';
#endif
  if (Length(DownloadFolder) > 2) and (DownloadFolder[2] = ':') then
    OfferPortable(AddBackslash(DownloadFolder) + PortableName, False);
end;

procedure CollectPortableChoices;
var
  BaseLeft, BaseWidth: Integer;
begin
  if WizardSilent then exit;
  if PortablePaths = nil then begin
    PortablePaths := TStringList.Create;
    BaseLeft := WizardForm.ReadyMemo.Left;
    BaseWidth := WizardForm.ReadyMemo.Width;
    MemoBottom := WizardForm.ReadyMemo.Top + WizardForm.ReadyMemo.Height;
    PortableBrowse := TNewButton.Create(WizardForm);
    PortableBrowse.Parent := WizardForm.ReadyMemo.Parent;
    PortableBrowse.Width := ScaleX(94);
    PortableBrowse.Height := WizardForm.NextButton.Height;
    PortableBrowse.Left := BaseLeft + BaseWidth - PortableBrowse.Width;
    PortableBrowse.Caption := '选择旧版(&V)…';
    PortableBrowse.OnClick := @BrowsePortable;
    PortableInfo := TNewStaticText.Create(WizardForm);
    PortableInfo.Parent := PortableBrowse.Parent;
    PortableInfo.AutoSize := False;
    PortableInfo.WordWrap := True;
    PortableInfo.Left := BaseLeft;
    PortableInfo.Width := PortableBrowse.Left - BaseLeft - ScaleX(6);
    PortableInfo.Height := ScaleY(25);
    PortableList := TNewCheckListBox.Create(WizardForm);
    PortableList.Parent := PortableBrowse.Parent;
    PortableList.Left := BaseLeft;
    PortableList.Width := BaseWidth;
    PortableList.ShowLines := False;
    PortableList.MinItemHeight := ScaleY(21);
    PortableList.ShowHint := True;
    PortableList.OnClick := @DescribePortable;
    PortableList.OnClickCheck := @DescribePortable;
    PortableFolder := TNewStaticText.Create(WizardForm);
    PortableFolder.Parent := PortableBrowse.Parent;
    PortableFolder.Left := BaseLeft;
    PortableFolder.AutoSize := False;
    PortableFolder.Width := BaseWidth;
    PortableFolder.Height := ScaleY(20);
    PortableFolder.ShowAccelChar := False;
    PortableFolder.ShowHint := True;
    LayoutPortableChoices;
    FindPortable;
  end;
  OfferPortable(AddBackslash(WizardDirValue) + PortableName, False);
end;

procedure ShowPortableChoices;
begin
  if WizardSilent or PortableBusy then exit;
  PortableBusy := True;
  WizardForm.NextButton.Enabled := False;
  try
    CollectPortableChoices;
  finally
    PortableBusy := False;
    WizardForm.NextButton.Enabled := True;
  end;
end;

function CanMigratePortable: Boolean;
var
  I, Status: Integer;
begin
  Result := not PortableBusy;
  if not Result then exit;
  if WizardSilent or (PortablePaths = nil) then exit;
  PortableBusy := True;
  PortableList.Enabled := False;
  try
    for I := 0 to PortablePaths.Count-1 do
      if PortableList.Checked[I] then begin
        Status := V11Action(PortablePaths[I], False);
        if Status <> CheckedV11 then begin
          PortableList.ItemIndex := I;
          DescribePortable(nil);
          if Status = RunningV11 then
            PortableInfo.Caption := '请先退出 v1.1 再重试，或取消勾选以保留旧版。'
          else
            PortableInfo.Caption := '旧版文件已变化或正在使用。请取消勾选或恢复文件后重试。';
          Result := False;
          exit;
        end;
      end;
  finally
    PortableList.Enabled := True;
    PortableBusy := False;
  end;
end;

procedure FreePortablePaths;
begin
  if PortablePaths <> nil then begin
    PortablePaths.Free;
    PortablePaths := nil;
  end;
end;

procedure FinishPortableMigration;
var
  I, Count, Moved: Integer;
begin
  if PortableDone or WizardSilent or (not CompletePayload) or (PortablePaths = nil) then exit;
  PortableDone := True;
  Count := 0;
  Moved := 0;
  for I := 0 to PortablePaths.Count-1 do
    if PortableList.Checked[I] then begin
      Count := Count + 1;
      if V11Action(PortablePaths[I], True) = RecycledV11 then Moved := Moved + 1;
    end;
  if Count = 0 then exit;
  if Count = Moved then
    ShortcutStatus.Caption := Format('已将 %d 个 v1.1 便携版文件移入回收站。', [Moved])
  else
    ShortcutStatus.Caption := '有 v1.1 文件未移入回收站。请退出旧版后重新运行安装包，选择「修复」。';
end;
