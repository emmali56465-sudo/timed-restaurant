Add-Type -Namespace W -Name U -MemberDefinition @'
[DllImport("user32.dll")] public static extern IntPtr FindWindowW(string cls, string title);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
[DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
[DllImport("user32.dll")] public static extern IntPtr GetThreadDpiAwarenessContext();
[DllImport("user32.dll")] public static extern int GetAwarenessFromDpiAwarenessContext(IntPtr c);
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
[StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
'@

$exe = 'D:\timed-restaurant\out\build\Win32-Debug\bin\TimedRestaurant\TimedRestaurant.exe'
$p = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -PassThru
Start-Sleep -Milliseconds 3500

$hwnd = [W.U]::FindWindowW($null, 'Timed Restaurant')
if ($hwnd -eq [IntPtr]::Zero) { "window not found (pid $($p.Id))"; exit 1 }

function Report($label) {
  $r = New-Object W.U+RECT
  [void][W.U]::GetWindowRect($hwnd, [ref]$r)
  $c = New-Object W.U+RECT
  [void][W.U]::GetClientRect($hwnd, [ref]$c)
  $pt = New-Object W.U+POINT
  [void][W.U]::ClientToScreen($hwnd, [ref]$pt)
  $dpi = [W.U]::GetDpiForWindow($hwnd)
  "$label window=$($r.Right-$r.Left)x$($r.Bottom-$r.Top) at ($($r.Left),$($r.Top)) client=$($c.Right)x$($c.Bottom) clientOrigin=($($pt.X),$($pt.Y)) dpi=$dpi"
}

Report 'initial'
[void][W.U]::ShowWindow($hwnd, 3)   # SW_MAXIMIZE
Start-Sleep -Milliseconds 2500
Report 'maximized'
[void][W.U]::ShowWindow($hwnd, 9)   # SW_RESTORE
Start-Sleep -Milliseconds 1500
Report 'restored'
Start-Sleep -Milliseconds 500
Stop-Process -Id $p.Id -Force
"probe done"
