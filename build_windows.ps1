$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Build = Join-Path $Root "build"

Write-Host "KASSADIN - VOICE OF THE VOID | Windows VST3 build" -ForegroundColor Magenta
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "CMake not found. Install Visual Studio 2022 with Desktop development with C++, and CMake."
}
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "Git not found. Install Git for Windows."
}

cmake -S $Root -B $Build -G "Visual Studio 17 2022" -A x64
cmake --build $Build --config Release --target KassadinVoiceOfTheVoid_VST3
Write-Host "Build finished. Check build\KassadinVoiceOfTheVoid_artefacts\Release\VST3" -ForegroundColor Green
