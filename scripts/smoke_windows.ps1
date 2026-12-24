<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the release files on a real Windows (CI): silent install, --version, --help, projects in a folder with
##  a space and an accent, the refusal of what needs OpenCV, the node answers, the window stays open, silent
##  uninstall, nothing left; then the zip unpacked in a folder with a space and an accent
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

$install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
if ($install.ExitCode -ne 0) { throw "the setup failed ($($install.ExitCode))" }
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

# The uninstaller runs from a copy of itself and returns at once: the folder is waited for
Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
for ($i = 0; $i -lt 60 -and (Test-Path $folder); ++$i) { Start-Sleep -Seconds 1 }
$left = @($folder, $menu) + $keys | Where-Object { Test-Path $_ }
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
& netsh advfirewall firewall show rule name=xmesh | Out-Null
if ($LASTEXITCODE -eq 0) { throw "the firewall rule is left after the uninstall" }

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
