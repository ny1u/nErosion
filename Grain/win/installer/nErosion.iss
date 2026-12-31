#define Product "nErosion"
#define Version "1.0.0"
#define SourceBundle "..\..\Release\nErosion.vst3"
#define Assets "..\..\build\windows-installer"

[Setup]
AppId={{BA5AB0CD-1C80-4B98-A499-F0C9B483F187}
AppName={#Product}
AppVersion={#Version}
AppVerName=nErosion {#Version} (VST3 x64)
AppPublisher=ny1u
VersionInfoCompany=ny1u
VersionInfoDescription=nErosion VST3 for Windows x64
VersionInfoVersion={#Version}.0
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=commandline
DefaultDirName={code:PluginDirectory}
AppendDefaultDirName=no
DirExistsWarning=no
DisableDirPage=no
DisableWelcomePage=no
DisableProgramGroupPage=yes
DisableReadyPage=yes
UninstallFilesDir={autopf}\ny1u\nErosion
UninstallDisplayName=nErosion (VST3 x64)
UninstallDisplayIcon={autopf}\ny1u\nErosion\nErosion.ico
WizardStyle=modern dark includetitlebar
WizardBackColor=#372f36
WizardImageFile={#Assets}\panel.png
WizardSmallImageFile={#Assets}\mark.png
SetupIconFile={#Assets}\nErosion.ico
ShowLanguageDialog=no
LanguageDetectionMethod=uilanguage
UsePreviousLanguage=yes
CloseApplications=no
RestartApplications=no
Compression=lzma2/max
SolidCompression=yes
OutputDir={#Assets}
OutputBaseFilename=nErosion-Windows-x64-Setup

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"

[Messages]
en.WelcomeLabel1=Install nErosion
ru.WelcomeLabel1=Установка nErosion
en.WelcomeLabel2=Audio effect for Windows  ·  VST3  ·  64-bit%n%nClose your DAW before continuing. On the next screen, choose the VST3 folder your DAW scans.%n%nVersion {#Version}  /  ny1u
ru.WelcomeLabel2=Аудиоэффект для Windows  ·  VST3  ·  64 бит%n%nПеред установкой закройте DAW. На следующем шаге выберите папку VST3, которую сканирует ваша DAW.%n%nВерсия {#Version}  /  ny1u
en.SelectDirLabel3=VST3 plug-in folder
ru.SelectDirLabel3=Папка для плагина VST3
en.SelectDirDesc=Where should nErosion be installed?
ru.SelectDirDesc=Куда установить nErosion?
en.SelectDirBrowseLabel=Keep the standard path or click Browse to select a folder. The installer will create nErosion.vst3 inside it.
ru.SelectDirBrowseLabel=Оставьте стандартный путь или нажмите «Обзор». Установщик создаст nErosion.vst3 внутри выбранной папки.
en.FinishedHeadingLabel=nErosion is installed
ru.FinishedHeadingLabel=nErosion установлен
en.FinishedLabelNoIcons=Open your DAW and find ny1u → nErosion in the VST3 effects list.%n%nIf you chose a custom folder, add it to the plug-in scan paths and rescan.
ru.FinishedLabelNoIcons=Откройте DAW и найдите ny1u → nErosion в списке эффектов VST3.%n%nЕсли вы выбрали другую папку, добавьте её в пути сканирования DAW и обновите список плагинов.

[CustomMessages]
en.ParentFolder=Select the folder that should contain nErosion.vst3, not a .vst3 bundle.
ru.ParentFolder=Выберите родительскую папку для nErosion.vst3. Путь не должен оканчиваться на .vst3.
en.Conflict=A file named nErosion.vst3 already exists here. Back it up or choose a different folder.
ru.Conflict=Здесь уже есть файл nErosion.vst3. Сохраните его копию и переместите файл или выберите другую папку.

[Files]
Source: "{#SourceBundle}\Contents\x86_64-win\nErosion.vst3"; DestDir: "{app}\nErosion.vst3\Contents\x86_64-win"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\moduleinfo.json"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\OFL.txt"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\LICENSE"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\COPYING.txt"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\THIRD_PARTY_NOTICES.md"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\JUCE-LICENSE.txt"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#SourceBundle}\Contents\Resources\VST3-SDK-LICENSE.txt"; DestDir: "{app}\nErosion.vst3\Contents\Resources"; Flags: ignoreversion
Source: "{#Assets}\nErosion.ico"; DestDir: "{autopf}\ny1u\nErosion"; Flags: ignoreversion
Source: "..\..\Release\JUCE-LICENSE.txt"; DestDir: "{autopf}\ny1u\nErosion"; Flags: ignoreversion
Source: "..\..\Release\VST3-SDK-LICENSE.txt"; DestDir: "{autopf}\ny1u\nErosion"; Flags: ignoreversion

[Code]
function PluginDirectory(Param: String): String;
begin
  if IsAdminInstallMode then
    Result := ExpandConstant('{commoncf64}\VST3')
  else
    Result := ExpandConstant('{localappdata}\Programs\Common\VST3');
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Folder: String;
begin
  Folder := RemoveBackslashUnlessRoot(WizardDirValue);
  if CompareText(ExtractFileExt(Folder), '.vst3') = 0 then
    Result := CustomMessage('ParentFolder')
  else if FileExists(AddBackslash(Folder) + 'nErosion.vst3') then
    Result := CustomMessage('Conflict');
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpSelectDir then
    WizardForm.NextButton.Caption := SetupMessage(msgButtonInstall);
end;
