# Configure and build through the project's single CMake build graph.
param(
    [string]$Compiler = 'gcc',
    [string]$Generator = 'Ninja',
    [ValidateSet('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel')]
    [string]$Configuration = 'Debug',
    [string]$BuildDirectory = 'build',
    [switch]$Test,
    [switch]$NoTests
)
$ErrorActionPreference = 'Stop'
if ($Test -and $NoTests) { throw 'Choose either -Test or -NoTests, not both.' }
if ([System.IO.Path]::IsPathRooted($BuildDirectory)) {
    $buildPath = $BuildDirectory
} else {
    $buildPath = Join-Path $PSScriptRoot $BuildDirectory
}
$testing = if ($NoTests) { 'OFF' } else { 'ON' }
Push-Location $PSScriptRoot
try {
    $configure = @('-S', $PSScriptRoot, '-B', $buildPath, '-G', $Generator,
        "-DCMAKE_BUILD_TYPE=$Configuration", "-DBUILD_TESTING=$testing")
    if ($Compiler) { $configure += "-DCMAKE_C_COMPILER=$Compiler" }
    & cmake @configure
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
    & cmake --build $buildPath --config $Configuration --parallel
    if ($LASTEXITCODE -ne 0) { throw 'CMake build failed.' }
    if ($Test) {
        & ctest --test-dir $buildPath -C $Configuration --output-on-failure
        if ($LASTEXITCODE -ne 0) { throw 'CTest failed.' }
    }
    Write-Host "Built $buildPath/bin/pizza.exe (on Windows)."
} finally {
    Pop-Location
}
