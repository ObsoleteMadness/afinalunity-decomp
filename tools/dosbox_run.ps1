# Starts the DOS build (or -Ovl FILE, for example the original STTNG.OVL) in dosbox-automation, in place of the instance that this script
# started last (its process id is in build/dos_run/rerun.pid).  tools/src/dos_load_save.py drives the game through its web server.
#   $env:DOSBOX     dosbox.exe of dosbox-automation
#   $env:TREK_GAME  the directory of the game's CD (default: original/stunity/cd)
# The first run copies the installed game, original/stunity/STTNG, to build/dos_run/STTNG.
param([string]$Ovl)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$dir = Join-Path $root 'build\dos_run'
if (-not $Ovl) { $Ovl = Join-Path $root 'build\dos_link\trek.exe' }
$dosbox = if ($env:DOSBOX) { $env:DOSBOX } else { 'C:\DOSBox-Automation\app\dosbox-automation-0.85.1\dosbox.exe' }
$cd = if ($env:TREK_GAME) { $env:TREK_GAME } else { Join-Path $root 'original\stunity\cd' }
if (-not (Test-Path $dosbox)) { throw "no $dosbox : set DOSBOX to dosbox.exe of dosbox-automation" }
New-Item -ItemType Directory -Force $dir | Out-Null
$game = Join-Path $dir 'STTNG'
if (-not (Test-Path (Join-Path $game 'STTNG.INI'))) { Copy-Item (Join-Path $root 'original\stunity\STTNG') $dir -Recurse -Force }
New-Item -ItemType Directory -Force (Join-Path $game 'SAVEGAME') | Out-Null
$pidFile = Join-Path $dir 'rerun.pid'
if (Test-Path $pidFile) {
    $old = Get-Process -Id (Get-Content $pidFile) -ErrorAction SilentlyContinue
    if ($old -and $old.Path -eq (Resolve-Path $dosbox).Path) { Stop-Process -Id $old.Id; Start-Sleep -Milliseconds 800 }
}
Copy-Item $Ovl (Join-Path $game 'STTNG.OVL') -Force
Copy-Item (Join-Path $root 'vendor\WATCOM10a\bin\dos4gw.exe') $game -Force       # the extender that our build starts
$conf = Join-Path $dir 'trek.conf'
@"
[dosbox]
machine=svga_s3
memsize=63
[cpu]
core=auto
cycles=30000
[webserver]
webserver_enabled = true
webserver_port = 8386
webserver_token_file = true
[autoexec]
mount c "$dir"
mount d "$cd" -t cdrom
c:
cd \STTNG

STTNG
"@ | Set-Content -Encoding ascii $conf
$p = Start-Process -FilePath $dosbox -ArgumentList '-conf', ('"' + $conf + '"') -WorkingDirectory $dir -PassThru -RedirectStandardOutput (Join-Path $dir 'dosbox_out.log') -RedirectStandardError (Join-Path $dir 'dosbox_err.log')
Set-Content $pidFile $p.Id
Start-Sleep -Seconds 4
$p.Id
