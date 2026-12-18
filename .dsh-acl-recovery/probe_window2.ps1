Add-Type -Namespace W -Name U -MemberDefinition @'
public delegate bool EnumProc(IntPtr h, IntPtr l);
[DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
[DllImport("user32.dll")] public static extern int GetWindowTextW(IntPtr h, System.Text.StringBuilder s, int n);
[DllImport("user32.dll")] public static extern int GetClassNameW(IntPtr h, System.Text.StringBuilder s, int n);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
'@

$exe = 'D:\timed-restaurant\out\build\Win32-Debug\bin\TimedRestaurant\TimedRestaurant.exe'
"exe exists: $(Test-Path $exe)"
"resources: $(Test-Path (Join-Path (Split-Path $exe) 'Resources'))"
$p = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -PassThru
Start-Sleep -Milliseconds 5000
"hasExited=$($p.HasExited) exitCode=$(if($p.HasExited){$p.ExitCode}else{'n/a'})"

$found = New-Object System.Collections.ArrayList
$cb = [W.U+EnumProc]{
  param($h, $l)
  $pid2 = 0
  [void][W.U]::GetWindowThreadProcessId($h, [ref]$pid2)
  if ($pid2 -eq $p.Id) {
    $sb = New-Object System.Text.StringBuilder 256
    [void][W.U]::GetWindowTextW($h, $sb, 256)
    $cn = New-Object System.Text.StringBuilder 256
    [void][W.U]::GetClassNameW($h, $cn, 256)
    $r = New-Object W.U+RECT
    [void][W.U]::GetWindowRect($h, [ref]$r)
    $c = New-Object W.U+RECT
    [void][W.U]::GetClientRect($h, [ref]$c)
    [void]$found.Add("hwnd=$h class=$($cn.ToString()) title='$($sb.ToString())' visible=$([W.U]::IsWindowVisible($h)) win=$($r.Right-$r.Left)x$($r.Bottom-$r.Top)@($($r.Left),$($r.Top)) client=$($c.Right)x$($c.Bottom) dpi=$([W.U]::GetDpiForWindow($h))")
  }
  return $true
}
[void][W.U]::EnumWindows($cb, [IntPtr]::Zero)
if ($found.Count -eq 0) { 'no top-level windows for pid' } else { $found | ForEach-Object { $_ } }
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
'probe done'
