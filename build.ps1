# Builds and tests PO_App and deploys a double-clickable executable into .\bin
# Native tools write warnings to stderr; failures are detected via $LASTEXITCODE instead.
$ErrorActionPreference = 'Continue'

$QtDir = 'C:\Qt\6.11.1\mingw_64'
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$QtDir\bin;$env:PATH"

$root  = $PSScriptRoot
$build = Join-Path $root 'build'
$bin   = Join-Path $root 'bin'

cmake -S (Join-Path $root 'src') -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$QtDir"
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }

cmake --build $build
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }

ctest --test-dir $build --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }

New-Item -ItemType Directory -Force $bin | Out-Null
# Stops here if PO_App.exe is still running, instead of keeping the old version.
Copy-Item (Join-Path $build 'PO_App.exe') $bin -Force -ErrorAction Stop

windeployqt --release --no-translations --no-system-d3d-compiler --no-opengl-sw (Join-Path $bin 'PO_App.exe')
if ($LASTEXITCODE -ne 0) { throw 'windeployqt failed' }

Write-Host "Fertig: $(Join-Path $bin 'PO_App.exe')"
