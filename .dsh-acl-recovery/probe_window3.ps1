Add-Type -Namespace W -Name U -MemberDefinition @'
public delegate bool EnumProc(IntPtr h, IntPtr l);
[DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
[DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
'@

$exe = 'D:\timed-restaurant\out\build\Win32-Debug\bin\TimedRestaurant\TimedRestaurant.exe'
$p = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -PassThru
Start-Sleep -Milliseconds 4000

$script:hwnd = [IntPtr]::Zero
$cb = [W.U+EnumProc]{
  param($h, $l)
  $pid2 = 0
  [void][W.U]::GetWindowThreadProcessId($h, [ref]$pid2)
  if ($pid2 -eq $p.Id -and [W.U]::IsWindowVisible($h)) {
    $c = New-Object W.U+RECT
    [void][W.U]::GetClientRect($h, [ref]$c)
    if ($c.Right -gt 100) { $script:hwnd = $h }
  }
  return $true
}
[void][W.U]::EnumWindows($cb, [IntPtr]::Zero)
if ($script:hwnd -eq [IntPtr]::Zero) { 'no window'; if(-not $p.HasExited){Stop-Process -Id $p.Id -Force}; exit 1 }

function Report($label) {
  $r = New-Object W.U+RECT
  [void][W.U]::GetWindowRect($script:hwnd, [ref]$r)
  $c = New-Object W.U+RECT
  [void][W.U]::GetClientRect($script:hwnd, [ref]$c)
  "{0,-10} win={1}x{2}@{3},{4} client={5}x{6}  (physical x2: win={7}x{8} client={9}x{10})" -f `
    $label, ($r.Right-$r.Left), ($r.Bottom-$r.Top), $r.Left, $r.Top, $c.Right, $c.Bottom, `
    (($r.Right-$r.Left)*2), (($r.Bottom-$r.Top)*2), ($c.Right*2), ($c.Bottom*2)
}

Report 'launch'
[void][W.U]::ShowWindow($script:hwnd, 3)
Start-Sleep -Milliseconds 2500
Report 'maximized'
[void][W.U]::ShowWindow($script:hwnd, 9)
Start-Sleep -Milliseconds 1500
Report 'restored'
Start-Sleep -Milliseconds 300
Stop-Process -Id $p.Id -Force
'done'
