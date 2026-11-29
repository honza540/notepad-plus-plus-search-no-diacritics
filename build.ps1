$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
cmake --build build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
cpack --config build/CPackConfig.cmake -C Release -B dist
if ($LASTEXITCODE -ne 0) { throw 'Packaging failed' }
Write-Host 'DLL: build\Release\SearchNoDiacritics.dll'
