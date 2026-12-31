# Publish only a tested client. Request a normal window close so the active world can save.
param([Parameter(Mandatory)][string]$Source, [Parameter(Mandatory)][string]$Destination)
$ErrorActionPreference = 'Stop'
$stage = Join-Path $Destination ('.stage-' + [guid]::NewGuid().ToString('N'))
$backup = Join-Path $Destination ('.previous-' + [guid]::NewGuid().ToString('N'))
$files = @('EternalDarknessWorld.exe','assets\surfaces.edw','assets\detail.edw')
$client = [IO.Path]::GetFullPath((Join-Path $Destination $files[0]))
$closed = @()
function Restart-Clients {
    foreach ($instance in $closed) {
        # Launch on the interactive desktop through the user's Windows shell.
        $shell = New-Object -ComObject Shell.Application
        $shell.ShellExecute($client, '', $Destination, 'open', 1)
    }
}
$old = @()
$new = @()
function Move-WithRetry([string]$from,[string]$to) {
    for ($attempt=0; $attempt -lt 31; $attempt++) {
        try {
            [IO.File]::Move($from,$to)
            return
        } catch {
            if ($attempt -eq 30) { throw }
            if ($attempt -eq 0) { Write-Warning "File busy. Retrying for 60 seconds: $from" }
            Start-Sleep -Seconds 2
        }
    }
}
try {
    foreach ($dir in @($stage,$backup)) { [void][IO.Directory]::CreateDirectory((Join-Path $dir 'assets')) }
    foreach ($name in $files) {
        $src = Join-Path $Source $name
        $tmp = Join-Path $stage $name
        [IO.File]::Copy($src,$tmp)
        if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $tmp).Hash) { throw "Pack verification failed: $name" }
    }
    $session = [Diagnostics.Process]::GetCurrentProcess().SessionId
    $active = @(Get-Process -Name EternalDarknessWorld -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $client })
    foreach ($game in $active) {
        if ($game.SessionId -ne $session -or $game.MainWindowHandle -eq [IntPtr]::Zero) {
            throw 'EDW needs its interactive desktop to restart safely.'
        }
    }
    foreach ($game in $active) {
        if ($game.HasExited) { continue }
        if (!$game.CloseMainWindow() -or !$game.WaitForExit(60000)) {
            throw 'EDW did not finish saving and closing. Update cancelled without forcing exit.'
        }
        $closed += $game.Id
    }
    foreach ($name in $files) {
        $target = Join-Path $Destination $name
        if ([IO.File]::Exists($target)) {
            Move-WithRetry $target (Join-Path $backup $name)
            $old += $name
        }
    }
    foreach ($name in @($files[1],$files[2],$files[0])) {
        Move-WithRetry (Join-Path $stage $name) (Join-Path $Destination $name)
        $new += $name
    }
} catch {
    $failure = $_
    Write-Warning "Installation interrupted. Restoring previous client from $backup"
    foreach ($name in $new) { Move-WithRetry (Join-Path $Destination $name) (Join-Path $stage $name) }
    [array]::Reverse($old)
    foreach ($name in $old) { Move-WithRetry (Join-Path $backup $name) (Join-Path $Destination $name) }
    Restart-Clients
    throw $failure
} finally {
    if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue }
}
Restart-Clients
Remove-Item -LiteralPath $backup -Force -Recurse -ErrorAction SilentlyContinue
exit 0
