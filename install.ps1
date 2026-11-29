$ErrorActionPreference = 'Stop'
if (Get-Process notepad++ -ErrorAction SilentlyContinue) { throw 'Close Notepad++ first.' }
$dest = Join-Path $env:ProgramFiles 'Notepad++\plugins\SearchNoDiacritics'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item "$PSScriptRoot\build\Release\SearchNoDiacritics.dll" $dest -Force
