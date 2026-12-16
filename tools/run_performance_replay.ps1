# Builds and runs the deterministic replay, then saves its logs in a new results folder.
[CmdletBinding()]
param(
    [string]$BuildDirectory = 'build/clion-release',
    [switch]$Offscreen
)

$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
if (![IO.Path]::IsPathRooted($BuildDirectory)) {
    $BuildDirectory = Join-Path $projectDirectory $BuildDirectory
}
$buildPath = (Resolve-Path -LiteralPath $BuildDirectory).Path
$cachePath = Join-Path $buildPath 'CMakeCache.txt'
$cmakeEntry = Select-String -LiteralPath $cachePath -Pattern '^CMAKE_COMMAND:INTERNAL=(.+)$'
$compilerEntry = Select-String -LiteralPath $cachePath -Pattern '^CMAKE_CXX_COMPILER:FILEPATH=(.+)$'
if (!$cmakeEntry) {
    throw "CMakeCache.txt does not identify the CMake executable for $buildPath."
}
$cmakeExecutable = $cmakeEntry.Matches[0].Groups[1].Value

$replayDirectory = Join-Path $buildPath 'replay'
New-Item -ItemType Directory -Force -Path $replayDirectory | Out-Null
$lockFile = [IO.File]::Open((Join-Path $replayDirectory 'run.lock'), 'OpenOrCreate', 'ReadWrite', 'None')
$previousPath = $env:Path
try {
    if ($compilerEntry) {
        $compilerDirectory = Split-Path -Parent $compilerEntry.Matches[0].Groups[1].Value
        $env:Path = "$compilerDirectory;$env:Path"
    }

    & $cmakeExecutable --build $buildPath --target performance_replay
    if ($LASTEXITCODE -ne 0) { throw 'Building performance_replay failed.' }
    & $cmakeExecutable -E copy_directory_if_different (Join-Path $projectDirectory 'assets') `
        (Join-Path $replayDirectory 'assets')
    if ($LASTEXITCODE -ne 0) { throw 'Copying replay assets failed.' }

    $replayExecutable = Join-Path $replayDirectory 'performance_replay.exe'
    $replayOptions = @()
    if ($Offscreen) { $replayOptions += '--offscreen' }
    $startedAt = [DateTime]::UtcNow
    # The game logs to stderr. Windows PowerShell 5.1 turns those lines into errors, which 'Stop'
    # would make fatal, so the replay's own exit code decides success.
    $ErrorActionPreference = 'Continue'
    & $replayExecutable @replayOptions 2>&1 | ForEach-Object { "$_" }
    $replayExitCode = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'

    $runName = $startedAt.ToString('yyyyMMdd-HHmmss-fff') + "-$PID"
    $resultsDirectory = Join-Path (Join-Path $replayDirectory 'runs') $runName
    $logsDirectory = Join-Path $replayDirectory 'logs'
    foreach ($name in 'performance.csv', 'game.log') {
        $log = Get-Item -LiteralPath (Join-Path $logsDirectory $name) -ErrorAction SilentlyContinue
        if ($log -and $log.LastWriteTimeUtc -ge $startedAt) {
            New-Item -ItemType Directory -Force -Path $resultsDirectory | Out-Null
            Copy-Item -LiteralPath $log.FullName -Destination $resultsDirectory
        }
    }

    $performanceCsv = Join-Path $resultsDirectory 'performance.csv'
    if (Test-Path -LiteralPath $performanceCsv) {
        Write-Output "Performance log: $performanceCsv"
    } elseif ($replayExitCode -eq 0) {
        throw 'Replay finished, but did not produce a new performance.csv.'
    }
    if ($replayExitCode -ne 0) { throw "Replay exited with code $replayExitCode." }
} finally {
    $env:Path = $previousPath
    $lockFile.Dispose()
}
