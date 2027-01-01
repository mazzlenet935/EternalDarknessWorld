# Publish only a tested client. Request a normal window close so the active world can save.
param([Parameter(Mandatory)][string]$Source, [Parameter(Mandatory)][string]$Destination)
$ErrorActionPreference = 'Stop'
$stage = Join-Path $Destination ('.stage-' + [guid]::NewGuid().ToString('N'))
$backup = Join-Path $Destination ('.previous-' + [guid]::NewGuid().ToString('N'))
$Source = [IO.Path]::GetFullPath($Source)
$Destination = [IO.Path]::GetFullPath($Destination)
$exe = 'EternalDarknessWorld.exe'
$client = Join-Path $Destination $exe
$files = @('assets\lowpoly\portrait.parts','assets\lowpoly\portrait.png','assets\lowpoly\portrait.uv','assets\surfaces.edw','assets\detail.edw','assets\rpg\status-icons.png')
# Publish only packaged resources. User models, worlds and personal FX are separate.
foreach ($dir in @('assets\lowpoly','assets\identity','assets\rpg','assets\library\sonidos\Nuevos')) {
    $root = Join-Path $Source $dir
    $items = @(Get-ChildItem -LiteralPath $root -File -Recurse)
    if (!$items.Count) { throw "Missing client data: $dir" }
    foreach ($item in $items) {
        if ($dir -eq 'assets\rpg' -and $item.Extension -ne '.jpg') { continue }
        if ($dir -eq 'assets\lowpoly' -and $item.Name -notmatch '^(male|female|female16|female35|chibi|hair.*|cloth_.*)\.bin$') { continue }
        $files += $item.FullName.Substring($Source.Length + 1)
    }
}
$files += $exe
$closed = @()
function Restart-Clients {
    if (!$closed.Count) { return }
    # Only the interactive client should outlive the build. Leave the
    # runner environment and cleanup of all build tools unchanged.
    $start = New-Object System.Diagnostics.ProcessStartInfo
    $start.FileName = $client
    $start.WorkingDirectory = $Destination
    $start.UseShellExecute = $false
    $start.EnvironmentVariables.Remove('RUNNER_TRACKING_ID')
    foreach ($instance in $closed) {
        $launched = [Diagnostics.Process]::Start($start)
        Write-Host "Restarted EDW process $instance as $($launched.Id)."
        $launched.Dispose()
    }
    $deadline = [DateTime]::UtcNow.AddSeconds(30)
    do {
        Start-Sleep -Milliseconds 500
        $running = @(Get-Process -Name EternalDarknessWorld -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -eq $client -and $_.SessionId -eq $session -and $_.MainWindowHandle -ne [IntPtr]::Zero })
        if ($running.Count -ge $closed.Count) {
            Write-Host "EDW reopened: $($running.Count) client window(s)."
            return
        }
    } while ([DateTime]::UtcNow -lt $deadline)
    throw 'EDW window did not reappear in 30 seconds. Check the client startup log.'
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
    $pending = @()
    foreach ($name in $files) {
        $src = Join-Path $Source $name
        $target = Join-Path $Destination $name
        $hash = (Get-FileHash -LiteralPath $src).Hash
        if ($name -ne $exe -and [IO.File]::Exists($target)) {
            try {
                if ((Get-FileHash -LiteralPath $target).Hash -eq $hash) { continue }
            } catch {
                # An open client can hold an exclusive handle. Replace only after shutdown.
                Write-Host "Staging busy resource: $name"
            }
        }
        foreach ($dir in @($stage,$backup,$Destination)) {
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName((Join-Path $dir $name)))
        }
        $tmp = Join-Path $stage $name
        [IO.File]::Copy($src,$tmp)
        if ($hash -ne (Get-FileHash -LiteralPath $tmp).Hash) { throw "Pack verification failed: $name" }
        $pending += $name
    }
    Write-Host "EDW verified. $($pending.Count) files staged."
    $session = [Diagnostics.Process]::GetCurrentProcess().SessionId
    $active = @(Get-Process -Name EternalDarknessWorld -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $client })
    Write-Host "EDW clients at installation path: $($active.Count)"
    if ($active.Count -eq 0) {
        Write-Host 'EDW is closed. Installing without a shutdown or restart.'
    }
    foreach ($game in $active) {
        for ($wait=0; $wait -lt 40 -and !$game.HasExited -and $game.MainWindowHandle -eq [IntPtr]::Zero; ++$wait) {
            Start-Sleep -Milliseconds 500
            $game.Refresh()
        }
        if ($game.HasExited) { continue }
        if ($game.SessionId -ne $session -or $game.MainWindowHandle -eq [IntPtr]::Zero) {
            throw 'EDW needs its interactive desktop to restart safely.'
        }
    }
    foreach ($game in $active) {
        if ($game.HasExited) { continue }
        # Get-Process attaches to an existing process. Keep its native handle
        # open before WM_CLOSE so .NET can query the exit status after teardown.
        try { $handle = $game.get_Handle() }
        catch {
            if ($game.HasExited) { continue }
            throw
        }
        if ($handle -eq [IntPtr]::Zero) { throw 'Cannot monitor EDW shutdown.' }
        Write-Host "Waiting for EDW process $($game.Id) to save and exit normally."
        if (!$game.CloseMainWindow()) {
            if ($game.WaitForExit(1500)) { continue }
            throw 'EDW could not receive the close request.'
        }
        if (!$game.WaitForExit(120000)) {
            throw 'EDW did not finish saving and closing. Update cancelled without forcing exit.'
        }
        $closed += $game.Id
        $code = $game.get_ExitCode()
        if ($null -eq $code) { throw 'Cannot verify EDW exit code. Update cancelled.' }
        Write-Host "EDW process $($game.Id) exited with code $code."
        if ($code -ne 0) { throw "EDW exit code $code. Update cancelled." }
        $game.Dispose()
    }
    foreach ($name in $pending) {
        $target = Join-Path $Destination $name
        if ([IO.File]::Exists($target)) {
            Move-WithRetry $target (Join-Path $backup $name)
            $old += $name
        }
    }
    foreach ($name in $pending) {
        Move-WithRetry (Join-Path $stage $name) (Join-Path $Destination $name)
        $new += $name
    }
    if ((Get-FileHash -LiteralPath $client).Hash -ne (Get-FileHash -LiteralPath (Join-Path $Source $exe)).Hash) {
        throw 'Installed client failed verification.'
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
