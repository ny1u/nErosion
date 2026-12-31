param([string]$Lang='ru',[int]$Parent=0)
$ErrorActionPreference='Stop'
$work=(Resolve-Path "$PSScriptRoot\..\..\build\windows-installer").Path
Set-Location $work
$tool="$env:LOCALAPPDATA\Programs\ny1u\nErosion"
$key='HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{BA5AB0CD-1C80-4B98-A499-F0C9B483F187}_is1'
$dest="$work\QA $Lang\Мои VST3"
$sentinel="$dest\other.txt"
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
using System.Text;
using System.Collections.Generic;
public static class SetupCheck{
    delegate bool Callback(IntPtr hwnd,IntPtr data);
    [DllImport("user32.dll")]static extern bool EnumWindows(Callback callback,IntPtr data);
    [DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr hwnd,Callback callback,IntPtr data);
    [DllImport("user32.dll")]static extern int GetWindowThreadProcessId(IntPtr hwnd,out int pid);
    [DllImport("user32.dll")]static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")]static extern bool IsWindowEnabled(IntPtr hwnd);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern int GetClassName(IntPtr hwnd,StringBuilder text,int count);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern IntPtr SendMessage(IntPtr hwnd,int msg,IntPtr w,StringBuilder text);
    [DllImport("user32.dll")]static extern bool PostMessage(IntPtr hwnd,int msg,IntPtr w,IntPtr l);
    [DllImport("user32.dll")]public static extern bool PrintWindow(IntPtr hwnd,IntPtr dc,int flags);
    [DllImport("user32.dll")]public static extern bool GetWindowRect(IntPtr hwnd,[Out]int[] coords);
    public static string Class(IntPtr h){var s=new StringBuilder(160);GetClassName(h,s,160);return s.ToString();}
    public static string Text(IntPtr h){var s=new StringBuilder(2048);SendMessage(h,13,(IntPtr)2048,s);return s.ToString();}
    public static IntPtr Find(int id){
        IntPtr found=IntPtr.Zero;
        EnumWindows((h,d)=>{int pid;GetWindowThreadProcessId(h,out pid);if(pid==id && IsWindowVisible(h)&&Class(h)=="TWizardForm")found=h;return true;},IntPtr.Zero);
        return found;
    }
    public static IntPtr[] Children(IntPtr h){
        var items=new List<IntPtr>();EnumChildWindows(h,(c,d)=>{if(IsWindowVisible(c)&&IsWindowEnabled(c))items.Add(c);return true;},IntPtr.Zero);return items.ToArray();
    }
    public static void Click(IntPtr h){PostMessage(h,245,IntPtr.Zero,IntPtr.Zero);}
}
"@
if (!$Parent){
    if ((Test-Path $tool) -or (Test-Path -LiteralPath $key) -or (Test-Path "$dest\nErosion.vst3")){throw 'Test target in use'}
    New-Item -ItemType Directory -Force $dest |Out-Null
    'preserve'|Set-Content $sentinel
    $setup=Start-Process -FilePath "$work\nErosion-Windows-x64-Setup.exe" -WindowStyle Hidden -ArgumentList @('/CURRENTUSER',"/LANG=$Lang",'/NORESTART',('/DIR="'+$dest+'"'),('/LOG="'+$work+'\install-'+$Lang+'.log"')) -PassThru
    $Parent=$setup.Id
}
"Test process $Parent"
Start-Sleep -Seconds 2
$child=Get-CimInstance Win32_Process -Filter "ParentProcessId=$Parent"|Where-Object {$_.Name -like 'nErosion*.tmp'}|Select-Object -First 1
if(!$child){Get-CimInstance Win32_Process -Filter "ParentProcessId=$Parent"|Select-Object Name,ProcessId;throw 'missing setup child'}
$window=[SetupCheck]::Find($child.ProcessId)
if(!$window.ToInt64()){throw 'missing wizard'}
function Save-SetupFrame([string]$stage){
    $rect=[int[]]::new(4)
    [void][SetupCheck]::GetWindowRect($window,$rect)
    $img=[System.Drawing.Bitmap]::new($rect[2]-$rect[0],$rect[3]-$rect[1])
    $g=[System.Drawing.Graphics]::FromImage($img)
    $dc=$g.GetHdc();[void][SetupCheck]::PrintWindow($window,$dc,2);$g.ReleaseHdc($dc);$g.Dispose()
    $img.Save("$work\$Lang-$stage.png",[System.Drawing.Imaging.ImageFormat]::Png);$img.Dispose()
}
foreach($stage in 'welcome','folder','done'){
    if($stage -eq 'welcome' -and !$setup){continue}
    $pattern=switch($stage){'welcome'{'^(Далее|Next)'} 'folder'{'^(Далее|Next|Установить|Install$)'} 'done'{'^(Завершить|Finish)'}}
    $item=$null
    for($i=0;$i -lt 28 -and !$item;$i++){
        Start-Sleep -Milliseconds 250
        $controls=[SetupCheck]::Children($window)
        $item=$controls|Where-Object {[SetupCheck]::Class($_) -like '*Button*' -and [SetupCheck]::Text($_).Replace('&','') -match $pattern}|Select-Object -First 1
    }
    Save-SetupFrame $stage
    if(!$item){$controls|ForEach-Object {[SetupCheck]::Class($_)+' '+[SetupCheck]::Text($_)};throw "missing $stage"}
    if($stage -eq 'folder' -and !($controls|Where-Object {[SetupCheck]::Class($_) -like '*Edit*' -and [SetupCheck]::Text($_) -eq $dest})){throw 'path mismatch'}
    [SetupCheck]::Click($item)
}
Wait-Process -Id $Parent -Timeout 15 -ErrorAction SilentlyContinue
if(!(Test-Path -LiteralPath $key)){throw 'missing uninstaller registry'}
foreach($rel in 'Contents\x86_64-win\nErosion.vst3','Contents\Resources\moduleinfo.json','Contents\Resources\OFL.txt'){
    if((Get-FileHash "$dest\nErosion.vst3\$rel").Hash -ne (Get-FileHash "..\..\Release\nErosion.vst3\$rel").Hash){throw 'payload mismatch'}
}
'Installed files OK'
$uninstall=Start-Process -FilePath "$tool\unins000.exe" -WindowStyle Hidden -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -PassThru -Wait
Start-Sleep -Seconds 2
if($uninstall.ExitCode -or (Test-Path "$dest\nErosion.vst3") -or (Test-Path -LiteralPath $key) -or (Get-Content $sentinel) -ne 'preserve'){throw 'uninstall verification failed'}
'Uninstall OK. Unrelated file preserved.'
