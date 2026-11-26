param([string]$ToolsRoot = (Join-Path $PSScriptRoot '../../.tools'))
$ErrorActionPreference = 'Stop'
$projectPath = Split-Path $PSScriptRoot -Parent
$ToolsRoot = (Resolve-Path -LiteralPath $ToolsRoot).Path
$cmake = Join-Path $ToolsRoot 'python/cmake/data/bin/cmake.exe'
$ctest = Join-Path $ToolsRoot 'python/cmake/data/bin/ctest.exe'
$compiler = Join-Path $projectPath 'build/r2d2c.exe'
$env:PATH = (Join-Path $ToolsRoot 'w64devkit/bin') + ';' + (Join-Path $ToolsRoot 'python/bin') + ';' + $env:PATH
Set-Location -LiteralPath $projectPath
Start-Transcript -Path (Join-Path $projectPath 'build/visual-validation.txt') -Force
try {
    Write-Host 'R2-D2 | VALIDACAO LOCAL' -ForegroundColor Cyan
    Write-Host '1. Compilacao do compilador'
    & $cmake --build build --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'Falha na compilacao' }
    Write-Host '2. Regressao e testes semanticos'
    & $ctest --test-dir build --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Falha nos testes' }
    foreach ($operation in @('check', 'symbols', 'typed-ast')) {
        Write-Host "3. round-trip.bd1 | $operation" -ForegroundColor Cyan
        & $compiler $operation examples/round-trip.bd1
        if ($LASTEXITCODE -ne 2) { throw "Resultado inesperado em $operation" }
    }
    Write-Host ''
    Write-Host 'PERCURSO PREVISTO MANUALMENTE - SIMULACAO AINDA NAO IMPLEMENTADA' -ForegroundColor Yellow
    Write-Host 'Caminho livre; orientacao inicial sul; linha cresce para sul.'
    @(
        [pscustomobject]@{Acao='Inicio A'; Linha=3; Coluna=5; Orientacao='Sul'; Distancia=0}
        [pscustomobject]@{Acao='move(9)'; Linha=12; Coluna=5; Orientacao='Sul'; Distancia=9}
        [pscustomobject]@{Acao='turn_left()'; Linha=12; Coluna=5; Orientacao='Leste'; Distancia=9}
        [pscustomobject]@{Acao='move(2): B'; Linha=12; Coluna=7; Orientacao='Leste'; Distancia=11}
        [pscustomobject]@{Acao='turn_right() x2'; Linha=12; Coluna=7; Orientacao='Oeste'; Distancia=11}
        [pscustomobject]@{Acao='move(2)'; Linha=12; Coluna=5; Orientacao='Oeste'; Distancia=13}
        [pscustomobject]@{Acao='turn_right()'; Linha=12; Coluna=5; Orientacao='Norte'; Distancia=13}
        [pscustomobject]@{Acao='move(9): A'; Linha=3; Coluna=5; Orientacao='Norte'; Distancia=22}
    ) | Format-Table -AutoSize | Out-Host
    Write-Host 'VERIFICADO: compilacao, testes, nomes, tipos e estrutura dos comandos.' -ForegroundColor Green
    Write-Host 'PENDENTE: inicializacao, return, geracao de C++ e execucao do codigo gerado.' -ForegroundColor Yellow
    Write-Host 'Interface manual disponivel: scripts/start-robot.ps1' -ForegroundColor Cyan
} finally { Stop-Transcript }
