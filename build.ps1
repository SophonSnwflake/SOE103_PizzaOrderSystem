# Build the main executable with GCC and strict C11 warnings.
param([string]$Compiler = 'gcc')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force -Path build | Out-Null
    $sources = @(Get-ChildItem -LiteralPath src -Filter '*.c' | ForEach-Object FullName)
    & $Compiler -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude @sources -o build/pizza.exe
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    Write-Host 'Built build/pizza.exe'
} finally { Pop-Location }
