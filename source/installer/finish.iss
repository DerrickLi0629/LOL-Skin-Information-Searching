{ This page belongs to the installer, not to the installed program.
  A Start menu application entry and the user's pinned area are independent. }

function DesktopDefault: Boolean;
var
  I: Integer;
  Argument: String;
begin
  Result := WizardIsTaskSelected('desktopicon');
  for I := 1 to ParamCount do begin
    Argument := Uppercase(ParamStr(I));
    if (Pos('/TASKS=', Argument) = 1) or (Pos('/MERGETASKS=', Argument) = 1) then exit;
  end;
  if Maintenance and HasDesktopChoice then
    Result := SavedDesktopChoice = 1
  else if Legacy then Result := KeepDesktop;
end;

function ApplyDesktop(Selected: Boolean): Boolean;
var
  LinkName, Destination: String;
begin
  Result := False;
  LinkName := ExpandConstant('{#DesktopFolder}\{#AppTitle}.lnk');
  Destination := ExpandConstant('{app}\{#ExeName}');
  try
    if Selected then begin
      if LinkConflict(LinkName, False) then exit;
      if not FileExists(LinkName) then begin
        if not ForceDirectories(ExtractFileDir(LinkName)) then exit;
        CreateShellLink(LinkName, '浏览皮肤、原画和收藏', Destination, '',
                        ExpandConstant('{app}'), '', 0, SW_SHOWNORMAL);
      end;
      if not ManagedLink(LinkName, False) then exit;
    end else if (Maintenance or Legacy) and ManagedLink(LinkName, False) then begin
      if not DeleteFile(LinkName) then exit;
    end;
    if RegKeyExists(AppRegistry, OurEntry) then begin
      if Selected then RegWriteDWordValue(AppRegistry, OurEntry, 'SkinAtlasDesktop', 1)
      else RegWriteDWordValue(AppRegistry, OurEntry, 'SkinAtlasDesktop', 0);
    end;
    Log(Format('Desktop preference applied: %d', [Ord(Selected)]));
    Result := True;
  except
    Log('Unable to update the desktop link: ' + GetExceptionMessage);
  end;
end;

function StartTarget: String;
var
  LinkName: String;
begin
  Result := ExpandConstant('{app}\{#ExeName}');
  if not WizardNoIcons then begin
    LinkName := ExpandConstant('{#StartFolder}\{#AppTitle}.lnk');
    if ManagedLink(LinkName, False) then Result := LinkName;
  end;
end;

{ The shell may consult slow extensions. Run both the query and any explicitly
  selected pin request outside the wizard, with separate, bounded time limits. }
function StartAction(const Mode: String): Integer;
var
  Tool, Parameters, Path: String;
  Code: Integer;
begin
  Result := 0;
  if WizardSilent or (not CompletePayload) then exit;
  if Mode = '--pin' then begin
    if (not Finishing) or (not FinishPrepared) or (not PinBox.Checked) then exit;
  end else if Mode <> '--status' then exit;
  try
    Path := StartTarget;
    if (not FileExists(Path)) or (Pos('"', Path) <> 0) then exit;
    Tool := ExpandConstant('{tmp}\SkinAtlasStart.exe');
    if not FileExists(Tool) then ExtractTemporaryFile('SkinAtlasStart.exe');
    if CompareText(GetSHA256OfFile(Tool), '{#StartToolHash}') <> 0 then exit;
    Parameters := Mode + ' "' + Path + '"';
#ifdef AtlasTest
    if (Mode = '--status') and (ExpandConstant('{param:SIMULATEPIN|ok}') = 'slow') then
      Parameters := '--test-timeout "' + Path + '"';
#endif
    if ExecAsOriginalUser(Tool, Parameters, ExpandConstant('{tmp}'), SW_HIDE, ewWaitUntilTerminated, Code) then begin
      if (Code >= 0) and (Code <= 4) then Result := Code;
      Log(Format('Start menu %s result %d', [Mode, Code]));
    end else
      Log(Format('Start menu check unavailable (%d).', [Code]));
  except
    Log('Could not check the Windows Start menu: ' + GetExceptionMessage);
  end;
end;

function RequestStartPin: Boolean;
begin
#ifdef AtlasTest
  { Exercise the checkbox without altering the user's real pinned area. }
  Log('QA: received explicit Start pin choice; no Shell command executed.');
  Result := ExpandConstant('{param:SIMULATEPIN|ok}') <> 'unsupported';
#else
  Result := StartAction('--pin') = 2;
#endif
end;

function FinishOption(const Caption: String; Top: Integer; Selected: Boolean): TNewCheckBox;
begin
  Result := TNewCheckBox.Create(WizardForm);
  Result.Parent := WizardForm.FinishedLabel.Parent;
  Result.Left := WizardForm.FinishedLabel.Left;
  Result.Top := Top;
  Result.Width := WizardForm.FinishedLabel.Width;
  Result.Height := ScaleY(20);
  Result.Caption := Caption;
  Result.Checked := Selected;
end;

procedure PrepareFinish;
var
  Y, Gap, State: Integer;
  LinkName: String;
begin
  if FinishPrepared or WizardSilent then exit;
  State := InitialStartState;
#ifdef AtlasTest
  if ExpandConstant('{param:SIMULATEPIN|ok}') = 'already' then State := 2;
#endif
  Gap := ScaleY(27);
  Y := WizardForm.FinishedLabel.Top + WizardForm.FinishedLabel.Height + ScaleY(13);
  DesktopBox := FinishOption('在桌面创建快捷方式(&D)', Y, DesktopDefault);
  PinBox := FinishOption('固定到「开始」菜单(&P)', Y + Gap, False);
  LaunchBox := FinishOption('立即打开{#AppTitle}(&L)', Y + 2 * Gap, False);
  ShortcutStatus := TNewStaticText.Create(WizardForm);
  ShortcutStatus.Parent := WizardForm.FinishedLabel.Parent;
  ShortcutStatus.AutoSize := False;
  ShortcutStatus.WordWrap := True;
  ShortcutStatus.Left := DesktopBox.Left;
  ShortcutStatus.Top := LaunchBox.Top + Gap + ScaleY(4);
  ShortcutStatus.Width := DesktopBox.Width;
  ShortcutStatus.Height := ScaleY(54);
  ShortcutStatus.Caption := '';
  LinkName := ExpandConstant('{#DesktopFolder}\{#AppTitle}.lnk');
  if LinkConflict(LinkName, False) then begin
    DesktopBox.Checked := False;
    DesktopBox.Enabled := False;
    ShortcutStatus.Caption := '已保留桌面上的同名快捷方式。';
  end;
  if State = 2 then begin
    PinBox.Caption := '已固定到「开始」菜单';
    PinBox.Checked := True;
    PinBox.Enabled := False;
  end;
  FinishPrepared := True;
  Log(Format('Finish options ready. Start pin state: %d', [State]));
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  ErrorCode: Integer;
begin
  Result := True;
  if CurPageID = wpReady then begin
    Result := CanMigratePortable;
    exit;
  end;
  if (CurPageID <> wpFinished) or WizardSilent or FinishDone then exit;
  if Finishing or (not FinishPrepared) then begin
    Result := False;
    exit;
  end;
  Finishing := True;
  try
    if DesktopBox.Enabled and (not ApplyDesktop(DesktopBox.Checked)) then begin
      DesktopBox.Enabled := False;
      DesktopBox.Checked := ManagedLink(ExpandConstant('{#DesktopFolder}\{#AppTitle}.lnk'), False);
      ShortcutStatus.Caption := '未能更改桌面快捷方式。可在安装目录中右键点击 SkinAtlas.exe 创建快捷方式。';
      Result := False;
      exit;
    end;
    if PinBox.Enabled and PinBox.Checked then begin
      PinBox.Enabled := False;
      if not RequestStartPin then begin
        PinBox.Checked := False;
        if WizardNoIcons then
          ShortcutStatus.Caption := 'Windows 未确认固定。请在安装目录中右键点击 SkinAtlas.exe，选择「固定到开始」。'
        else
          ShortcutStatus.Caption := 'Windows 未确认固定。在「开始」里右键点击' + #13#10 +
            '「{#AppTitle}」，选择「固定到开始」。';
        WizardForm.NextButton.Caption := '完成(&F)';
        Result := False;
        exit;
      end;
      PinBox.Caption := '已固定到「开始」菜单';
    end;
    FinishDone := True;
    if LaunchBox.Checked then begin
#ifdef AtlasTest
      Log('QA: received explicit launch choice; no application started.');
#else
      try
        if not ExecAsOriginalUser(ExpandConstant('{app}\{#ExeName}'), '', ExpandConstant('{app}'),
                                  SW_SHOWNORMAL, ewNoWait, ErrorCode) then begin
          ShortcutStatus.Caption := '未能打开图鉴。请从安装目录打开 SkinAtlas.exe。';
          Result := False;
        end;
      except
        ShortcutStatus.Caption := '未能打开图鉴。请从安装目录打开 SkinAtlas.exe。';
        Result := False;
      end;
#endif
    end;
  finally
    Finishing := False;
  end;
end;
