# 抓取“数据库连接失败”的提示框与禁用登录的界面（实验报告异常场景截图）
$ErrorActionPreference = "Stop"
$env:PATH = "D:\Qt\6.7.2\mingw_64\bin;D:\Qt\Tools\mingw1120_64\bin;" + $env:PATH
$env:HOSPITAL_DB_DIR = "Z:\hospital_not_exist\data"

Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing.Common, System.Drawing.Primitives @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class Win32c {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder sb, int max);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
    public struct RECT { public int Left, Top, Right, Bottom; }

    public static IntPtr Find(string prefix) {
        IntPtr result = IntPtr.Zero;
        EnumWindows((h, l) => {
            if (!IsWindowVisible(h)) return true;
            var sb = new StringBuilder(512);
            GetWindowText(h, sb, 512);
            if (sb.ToString().StartsWith(prefix)) { result = h; return false; }
            return true;
        }, IntPtr.Zero);
        return result;
    }

    public static object Grab(IntPtr hWnd, string path) {
        RECT r;
        GetWindowRect(hWnd, out r);
        int w = r.Right - r.Left, h = r.Bottom - r.Top;
        var bmp = new System.Drawing.Bitmap(w, h);
        using (var g = System.Drawing.Graphics.FromImage(bmp)) {
            IntPtr hdc = g.GetHdc();
            PrintWindow(hWnd, hdc, 2);
            g.ReleaseHdc(hdc);
        }
        bmp.Save(path, System.Drawing.Imaging.ImageFormat.Png);
        bmp.Dispose();
        return null;
    }
}
"@

$exe = "D:\1-dgut\QT\实验3\HospitalSystem\build\release\HospitalSystem.exe"
$proc = Start-Process -FilePath $exe -PassThru
Start-Sleep -Seconds 4

$box = [Win32c]::Find("数据库连接失败")
if ($box -ne [IntPtr]::Zero) {
    [void][Win32c]::Grab($box, "D:\1-dgut\QT\实验3\screenshots\26_db_error.png")
    Write-Output "dialog saved"
    [void][Win32c]::PostMessage($box, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
    Start-Sleep -Seconds 1
}

$main = [Win32c]::Find("医院诊疗信息管理系统")
if ($main -ne [IntPtr]::Zero) {
    [void][Win32c]::Grab($main, "D:\1-dgut\QT\实验3\screenshots\27_db_disabled.png")
    Write-Output "main saved"
    [void][Win32c]::PostMessage($main, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
}

Start-Sleep -Milliseconds 600
Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue


