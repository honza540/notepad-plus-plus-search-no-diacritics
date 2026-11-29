param([Parameter(Mandatory=$true)][string]$Dll)
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$installation) { throw 'MSVC tools not found' }
$dumpbin = Get-ChildItem (Join-Path $installation 'VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe') | Sort-Object FullName -Descending | Select-Object -First 1
$output = & $dumpbin.FullName /DEPENDENTS $Dll
if ($LASTEXITCODE -ne 0) { throw 'Import inspection failed' }
$imports = $output | Where-Object { $_ -match '^\s+\S+\.dll\s*$' } | ForEach-Object { $_.Trim() }
if (!$imports) { throw 'No DLL imports found' }
foreach ($name in $imports) {
    if ($name -notmatch '^(KERNEL32|USER32|NORMALIZ|ADVAPI32|GDI32|SHELL32|OLE32|OLEAUT32|COMDLG32|COMCTL32|WS2_32|VERSION|api-ms-win-[\w-]+)\.dll$') { throw "Unexpected runtime dependency: $name" }
}
Write-Host ('Windows system dependencies only: ' + ($imports -join ', '))
