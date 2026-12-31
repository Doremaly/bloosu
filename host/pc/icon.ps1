param($Exe, $Icon)
$ErrorActionPreference = "Stop"
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class Pack {
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr BeginUpdateResource(string file, bool clear);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool UpdateResource(IntPtr h, IntPtr kind, IntPtr name, ushort language, byte[] data, int size);
    [DllImport("kernel32.dll", SetLastError = true)] public static extern bool EndUpdateResource(IntPtr h, bool discard);
}
"@
function Check($good) { if (-not $good) { throw "Windows error $([Runtime.InteropServices.Marshal]::GetLastWin32Error())" } }
$b = [IO.File]::ReadAllBytes((Resolve-Path $Icon))
$h = [Pack]::BeginUpdateResource((Resolve-Path $Exe), $false)
Check ($h -ne [IntPtr]::Zero)
$group = $b[0..5]
foreach ($i in 0..([BitConverter]::ToUInt16($b, 4) - 1)) {
    $at = 6 + 16 * $i
    $size = [BitConverter]::ToInt32($b, $at + 8)
    $from = [BitConverter]::ToInt32($b, $at + 12)
    Check ([Pack]::UpdateResource($h, [IntPtr]3, [IntPtr]($i + 1), 1033, [byte[]]$b[$from..($from + $size - 1)], $size))
    $group += $b[$at..($at + 11)] + [BitConverter]::GetBytes([uint16]($i + 1))
}
Check ([Pack]::UpdateResource($h, [IntPtr]14, [IntPtr]1, 1033, [byte[]]$group, $group.Length))
Check ([Pack]::EndUpdateResource($h, $false))
