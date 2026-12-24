<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the release files on a real Windows (CI): silent install, --version, --help, projects in a folder with
##  a space and an accent, the refusal of what needs OpenCV, the node answers, the window stays open. A folder
##  in use is refused, the uninstall keeps the files added to the folder of the program and leaves nothing
##  else; then the zip unpacked in a folder with a space and an accent
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Setup,
    [Parameter(Mandatory = $true)][string]$Zip
)
$ErrorActionPreference = "Stop"

$folder = Join-Path $env:ProgramFiles "xmesh"
$keys = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xmesh", "HKLM:\Software\xmesh"
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xmesh"
$work = Join-Path $env:TEMP "xmesh smoke é $([guid]::NewGuid().ToString('N').Substring(0, 8))"
$port = 47291

# Nothing of a MinGW of the machine: a dll is one of Windows or beside the program
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"

function Run([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xmesh $Arguments failed ($LASTEXITCODE)" }
}

# A command that must fail, with its reason
function Refused([string]$Program, [string[]]$Arguments, [string]$Reason) {
    $said = & $Program @Arguments 2>&1 | Out-String
    if ($LASTEXITCODE -eq 0) { throw "xmesh $Arguments should have failed: $said" }
    if ($said -notmatch $Reason) { throw "xmesh $Arguments failed without its reason ($Reason): $said" }
}

function Install([string[]]$Arguments) {
    $install = Start-Process -FilePath $Setup -ArgumentList $Arguments -Wait -PassThru
    if ($install.ExitCode -ne 0) { throw "the setup $Arguments failed ($($install.ExitCode))" }
}

# The uninstaller runs from a copy of itself and returns at once: its last action is waited for
function Uninstall([string]$From) {
    Start-Process -FilePath (Join-Path $From "uninstall.exe") -ArgumentList "/S" -Wait
    for ($i = 0; $i -lt 60 -and (Test-Path $keys[1]); ++$i) { Start-Sleep -Seconds 1 }
    if (Test-Path $keys[1]) { throw "the uninstall of $From did not end" }
    & netsh advfirewall firewall show rule name=xmesh | Out-Null
    if ($LASTEXITCODE -eq 0) { throw "the firewall rule is left after the uninstall" }
}

function Projects([string]$Program) {
    Run $Program "new", "smoke"
    $listed = & $Program list | Out-String
    if ($LASTEXITCODE -ne 0 -or $listed -notmatch "smoke") { throw "the project is not listed: $listed" }
    Run $Program "show", "smoke"
    Refused $Program "marker", "0", "50", (Join-Path $env:XMESH_HOME "marker.svg") "OpenCV"
    Run $Program "delete", "smoke", "--yes"
}

# ===== Setup =====
New-Item -ItemType Directory -Force $work | Out-Null
$env:XMESH_HOME = Join-Path $work "home é"

# A folder holding something else is refused, its file untouched. /D= comes last and takes no quotes
$other = Join-Path $work "other é"
New-Item -ItemType Directory -Force $other | Out-Null
Set-Content -Path (Join-Path $other "keep.txt") -Value "not of xmesh"
$refused = Start-Process -FilePath $Setup -ArgumentList "/S", "/D=$other" -Wait -PassThru
if ($refused.ExitCode -ne 2) { throw "a folder in use was not refused ($($refused.ExitCode))" }
if ((Test-Path (Join-Path $other "xmesh.exe")) -or (Test-Path $keys[1])) { throw "installed over a folder in use" }
if (-not (Test-Path (Join-Path $other "keep.txt"))) { throw "the refused setup removed a file" }

Install "/S"
$exe = Join-Path $folder "xmesh.exe"
if (-not (Test-Path $exe)) { throw "not installed: $exe" }
if (-not (Test-Path (Join-Path $folder "licenses\THIRD_PARTY.txt"))) { throw "no licences installed" }
& netsh advfirewall firewall show rule name=xmesh | Out-Null
if ($LASTEXITCODE -ne 0) { throw "no firewall rule" }

$version = (& $exe --version | Out-String).Trim()
if ($LASTEXITCODE -ne 0) { throw "xmesh --version failed ($LASTEXITCODE)" }
$installed = (Get-ItemProperty $keys[0]).DisplayVersion
if ($version -ne "xmesh $installed") { throw "--version says '$version', the setup $installed" }
Run $exe "--help"
Projects $exe

# The node: https with a certificate of its own, the pairing page answers
$log = Join-Path $work "serve.log"
$node = Start-Process -FilePath $exe -ArgumentList "serve", "--address", "127.0.0.1", "--port", "$port" -PassThru -RedirectStandardOutput $log
$answer = $null
for ($i = 0; $i -lt 30 -and -not $answer -and -not $node.HasExited; ++$i) {
    Start-Sleep -Seconds 1
    try { $answer = Invoke-WebRequest "https://127.0.0.1:$port/link.html" -SkipCertificateCheck -TimeoutSec 5 } catch { $answer = $null }
}
if (-not $answer) { throw "the node does not answer: $(Get-Content $log -Raw)" }
Stop-Process -Id $node.Id -Force
$node.WaitForExit()

# The window: still there after a few seconds (a missing dll or plugin ends it at once)
$window = Start-Process -FilePath $exe -ArgumentList "--gui" -PassThru
Start-Sleep -Seconds 8
if ($window.HasExited) { throw "the window closed by itself ($($window.ExitCode))" }
Stop-Process -Id $window.Id -Force
$window.WaitForExit()

# The files added to the folder of the program stay, and they only
$mine = (Join-Path $folder "mine.txt"), (Join-Path $folder "platforms\mine é.txt")
$mine | ForEach-Object { Set-Content -Path $_ -Value "not of xmesh" }
Uninstall $folder
$kept = @(Get-ChildItem $folder -Recurse -Force -File | ForEach-Object FullName)
if ((($kept | Sort-Object) -join '|') -ne (($mine | Sort-Object) -join '|')) {
    throw "after the uninstall the folder should hold $($mine -join ', '), it holds $($kept -join ', ')"
}
$left = @($menu) + $keys | Where-Object { Test-Path $_ }
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
Remove-Item -Recurse -Force $folder

# A folder chosen with /D=, then an update without it: the same folder, and nothing left of it
$own = Join-Path $work "own é"
Install "/S", "/D=$own"
Install "/S"
if (-not (Test-Path (Join-Path $own "xmesh.exe")) -or (Test-Path $folder)) { throw "the update left its folder" }
Uninstall $own
for ($i = 0; $i -lt 30 -and (Test-Path $own); ++$i) { Start-Sleep -Seconds 1 }
$left = @($own, $folder, $menu) + $keys | Where-Object { Test-Path $_ }
if ($left) { throw "left after the uninstall: $($left -join ', ')" }

# ===== Zip =====
$unpacked = Join-Path $work "zip é"
Expand-Archive -Path $Zip -DestinationPath $unpacked
$portable = Join-Path $unpacked "xmesh-windows-x64\xmesh.exe"
if (-not (Test-Path $portable)) { throw "no xmesh-windows-x64\xmesh.exe in the zip" }
Run $portable "--version"
Projects $portable

Remove-Item -Recurse -Force $work
Write-Host "setup and zip ok: install, run, uninstall"
exit 0 # the failures expected above leave no exit code behind
