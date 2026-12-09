param(
    [string]$UnityDir = (Join-Path $env:USERPROFILE '.platformio\packages\framework-espidf\components\unity\unity\src')
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$buildDir = Join-Path $repoRoot '.pio\host-tests'
$fakesDir = Join-Path $PSScriptRoot 'fakes'
$halIncludeDir = Join-Path $repoRoot 'components\hal_drivers\include'
$unitySource = Join-Path $UnityDir 'unity.c'
$unityHeader = Join-Path $UnityDir 'unity.h'

if (!(Test-Path -LiteralPath $unitySource) -or !(Test-Path -LiteralPath $unityHeader)) {
    throw "Unity not found in '$UnityDir'. Pass -UnityDir with the Unity source directory."
}

New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
Get-ChildItem -LiteralPath $buildDir -Filter '*.gcda' | Remove-Item

$common = @('-std=c11', '-Wall', '-Wextra', '-Werror', '--coverage')
$appIncludes = @('-I', (Join-Path $repoRoot 'main'), '-I', $halIncludeDir, '-I', $fakesDir)

function Compile-Object {
    param([string[]]$Includes, [string]$Source, [string]$Object)

    & gcc @common @Includes '-c' $Source '-o' $Object
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$objects = @{
    scaling      = Join-Path $buildDir 'barometer_scaling.o'
    app          = Join-Path $buildDir 'barometer_app.o'
    fakeBme680   = Join-Path $buildDir 'fake_hal_bme680.o'
    fakeStepper  = Join-Path $buildDir 'fake_hal_stepper.o'
    unity        = Join-Path $buildDir 'unity.o'
    testScaling  = Join-Path $buildDir 'test_barometer_scaling.o'
    testApp      = Join-Path $buildDir 'test_barometer_app.o'
    stepper      = Join-Path $buildDir 'hal_stepper_commissioning.o'
    testStepper  = Join-Path $buildDir 'test_hal_stepper_commissioning.o'
    testCommands = Join-Path $buildDir 'test_commissioning_commands.o'
    bosch        = Join-Path $buildDir 'bme68x.o'
    testBme      = Join-Path $buildDir 'test_hal_bme680_cleanup.o'
}

Compile-Object @('-I', (Join-Path $repoRoot 'main')) (Join-Path $repoRoot 'main\barometer_scaling.c') $objects.scaling
Compile-Object $appIncludes (Join-Path $repoRoot 'main\barometer_app.c') $objects.app
Compile-Object @('-I', $halIncludeDir, '-I', $fakesDir) (Join-Path $fakesDir 'fake_hal_bme680.c') $objects.fakeBme680
Compile-Object @('-I', $halIncludeDir, '-I', $fakesDir) (Join-Path $fakesDir 'fake_hal_stepper.c') $objects.fakeStepper
Compile-Object @('-I', $UnityDir) $unitySource $objects.unity
Compile-Object @('-I', (Join-Path $repoRoot 'main'), '-I', $UnityDir) (Join-Path $PSScriptRoot 'test_barometer_scaling.c') $objects.testScaling
Compile-Object ($appIncludes + @('-I', $UnityDir)) (Join-Path $PSScriptRoot 'test_barometer_app.c') $objects.testApp
Compile-Object @('-DBAROMETER_COMMISSIONING', '-DconfigTICK_RATE_HZ=1000', '-I', $halIncludeDir, '-I', $fakesDir) (Join-Path $repoRoot 'components\hal_drivers\hal_stepper.c') $objects.stepper
Compile-Object @('-DconfigTICK_RATE_HZ=1000', '-I', $halIncludeDir, '-I', $fakesDir, '-I', $UnityDir) (Join-Path $PSScriptRoot 'test_hal_stepper_commissioning.c') $objects.testStepper
Compile-Object ($appIncludes + @('-I', $UnityDir)) (Join-Path $PSScriptRoot 'test_commissioning_commands.c') $objects.testCommands
Compile-Object @('-I', (Join-Path $repoRoot 'components\hal_drivers\bme68x')) (Join-Path $repoRoot 'components\hal_drivers\bme68x\bme68x.c') $objects.bosch
Compile-Object @('-I', $halIncludeDir, '-I', $fakesDir, '-I', $UnityDir, '-I', (Join-Path $repoRoot 'components\hal_drivers\bme68x')) (Join-Path $PSScriptRoot 'test_hal_bme680_cleanup.c') $objects.testBme

$scalingExe = Join-Path $buildDir 'barometer_tests.exe'
$appExe = Join-Path $buildDir 'barometer_app_tests.exe'
$stepperExe = Join-Path $buildDir 'stepper_commissioning_tests.exe'
$commandsExe = Join-Path $buildDir 'commissioning_commands_tests.exe'
$bmeExe = Join-Path $buildDir 'bme680_cleanup_tests.exe'

& gcc '--coverage' $objects.scaling $objects.testScaling $objects.unity '-o' $scalingExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc '--coverage' $objects.scaling $objects.app $objects.fakeBme680 $objects.fakeStepper $objects.testApp $objects.unity '-o' $appExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc '--coverage' $objects.stepper $objects.testStepper $objects.unity '-o' $stepperExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc '--coverage' $objects.testCommands $objects.fakeStepper $objects.unity '-o' $commandsExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& gcc '--coverage' $objects.testBme $objects.bosch $objects.unity '-o' $bmeExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $scalingExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $appExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $stepperExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $commandsExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $bmeExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Push-Location $buildDir
try {
    & gcov '-b' '-c' 'barometer_scaling.gcno' 'barometer_app.gcno'
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
    Pop-Location
}
