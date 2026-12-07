param(
    [string]$UnityDir = (Join-Path $env:USERPROFILE '.platformio\packages\framework-espidf\components\unity\unity\src')
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$buildDir = Join-Path $repoRoot '.pio\host-tests'
$unitySource = Join-Path $UnityDir 'unity.c'
$unityHeader = Join-Path $UnityDir 'unity.h'

if (!(Test-Path -LiteralPath $unitySource) -or !(Test-Path -LiteralPath $unityHeader)) {
    throw "Unity not found in '$UnityDir'. Pass -UnityDir with the Unity source directory."
}

New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
$scalingObject = Join-Path $buildDir 'barometer_scaling.o'
$testObject = Join-Path $buildDir 'test_barometer_scaling.o'
$unityObject = Join-Path $buildDir 'unity.o'
$executable = Join-Path $buildDir 'barometer_tests.exe'

foreach ($file in @('barometer_scaling.gcda', 'test_barometer_scaling.gcda', 'unity.gcda')) {
    $coverageFile = Join-Path $buildDir $file
    if (Test-Path -LiteralPath $coverageFile) {
        Remove-Item -LiteralPath $coverageFile
    }
}

$common = @('-std=c11', '-Wall', '-Wextra', '-Werror', '--coverage')
& gcc @common '-I' (Join-Path $repoRoot 'main') '-c' (Join-Path $repoRoot 'main\barometer_scaling.c') '-o' $scalingObject
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc @common '-I' (Join-Path $repoRoot 'main') '-I' $UnityDir '-c' (Join-Path $PSScriptRoot 'test_barometer_scaling.c') '-o' $testObject
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc @common '-I' $UnityDir '-c' $unitySource '-o' $unityObject
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc '--coverage' $scalingObject $testObject $unityObject '-o' $executable
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $executable
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Push-Location $buildDir
try {
    & gcov '-b' '-c' 'barometer_scaling.gcno'
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
    Pop-Location
}
