param([Parameter(Mandatory=$true)][string]$Dll, [string]$WorkDirectory = (Join-Path $PSScriptRoot '..\build\host-smoke'))
$ErrorActionPreference = 'Stop'
$Dll = (Resolve-Path -LiteralPath $Dll).Path
New-Item -ItemType Directory -Force $WorkDirectory | Out-Null
$WorkDirectory = (Resolve-Path -LiteralPath $WorkDirectory).Path
$zip = Join-Path $WorkDirectory 'notepad-plus-plus.zip'
$url = 'https://github.com/notepad-plus-plus/notepad-plus-plus/releases/download/v8.9.9.1/npp.8.9.9.1.portable.x64.zip'
if (!(Test-Path -LiteralPath $zip)) { Invoke-WebRequest $url -OutFile $zip }
$hash = 'CBCEFA34677E10FE6DD19802F7D6B3B9860CD6DE62AFEAAE7680E09C51B47779'
if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $hash) { throw 'Notepad++ checksum mismatch' }
$hostDirectory = Join-Path $WorkDirectory 'notepad-plus-plus'
Expand-Archive -LiteralPath $zip -DestinationPath $hostDirectory -Force
New-Item -ItemType File -Force (Join-Path $hostDirectory 'doLocalConf.xml') | Out-Null
$plugins = Join-Path $hostDirectory 'plugins\SearchNoDiacritics'
New-Item -ItemType Directory -Force $plugins | Out-Null
Copy-Item -LiteralPath $Dll -Destination (Join-Path $plugins 'SearchNoDiacritics.dll') -Force
$process = Start-Process -FilePath (Join-Path $hostDirectory 'notepad++.exe') -ArgumentList '-multiInst','-nosession','-noUpdater' -WindowStyle Hidden -PassThru
try {
    $loaded = $false
    for ($i = 0; $i -lt 40; ++$i) {
        if ($process.HasExited) { throw ("Notepad++ exited before loading plugin; exit code: " + $process.ExitCode) }
        $process.Refresh()
        if ($process.Modules | Where-Object ModuleName -EQ 'SearchNoDiacritics.dll') { $loaded = $true; break }
        Start-Sleep -Milliseconds 250
    }
    if (!$loaded) { throw 'Notepad++ did not load SearchNoDiacritics.dll' }
    Write-Host 'Notepad++ 8.9.9.1 x64: plugin load passed'
} finally {
    if (!$process.HasExited) {
        $null = $process.CloseMainWindow()
        if (!$process.WaitForExit(5000)) { $process.Kill(); $process.WaitForExit() }
    }
}
