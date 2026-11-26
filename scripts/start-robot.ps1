param([Nullable[uint32]]$Seed)
$ErrorActionPreference = 'Stop'
$robotExecutable = Join-Path $PSScriptRoot '../build/r2d2-robot.exe'
if (!(Test-Path -LiteralPath $robotExecutable)) {
    throw 'Compile o projeto com CMake antes de iniciar: executavel build/r2d2-robot.exe ausente.'
}
if ($null -ne $Seed) { & $robotExecutable --seed $Seed }
else { & $robotExecutable }
