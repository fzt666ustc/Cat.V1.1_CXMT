[CmdletBinding(DefaultParameterSetName = 'Cimi')]
param(
    [Parameter(ParameterSetName = 'Cimi')]
    [uint32]$CimiProcessId,

    [Parameter(ParameterSetName = 'Cimi')]
    [string]$CimiExecutablePath,

    [Parameter(Mandatory = $true, ParameterSetName = 'Cimi')]
    [ValidatePattern('^[A-Fa-f0-9]{2,512}$')]
    [string]$WakeMessageHex,

    [Parameter(Mandatory = $true, ParameterSetName = 'Preview')]
    [switch]$Preview
)

$ErrorActionPreference = 'Stop'

function Find-CimiAncestor {
    param([string]$ExpectedPath)

    $processId = [uint32]$PID
    $childStarted = $null
    for ($depth = 0; $depth -lt 32 -and $processId -gt 4; $depth++) {
        $process = Get-CimInstance -ClassName Win32_Process -Filter "ProcessId = $processId"
        if ($null -eq $process -or
            ($null -ne $childStarted -and $process.CreationDate -gt $childStarted)) {
            break
        }
        if (($ExpectedPath -and $process.ExecutablePath -eq $ExpectedPath) -or
            (-not $ExpectedPath -and $process.Name -eq 'CIMI.exe' -and $process.ExecutablePath)) {
            return [uint32]$process.ProcessId
        }
        $childStarted = $process.CreationDate
        $parentId = [uint32]$process.ParentProcessId
        if ($parentId -eq $processId) { break }
        $processId = $parentId
    }
    throw 'CIMI desktop host was not found in the local launcher process chain. Supply the verified CIMI desktop PID or configured executable path.'
}

if ($env:OS -ne 'Windows_NT') {
    throw 'Cat.V1.5_CXMT needs a local interactive Windows desktop session.'
}
$launcherSession = (Get-Process -Id $PID).SessionId
if ($launcherSession -eq 0) {
    throw 'The launcher is in Windows Session 0. Run the skill in the signed-in desktop session.'
}
$cat = Join-Path ([System.IO.Path]::GetDirectoryName($PSScriptRoot)) 'assets\Cat.exe'
if (-not (Test-Path -LiteralPath $cat -PathType Leaf)) {
    throw 'The portable Cat.exe is missing. Import the complete cat-v1-cxmt skill folder.'
}

$waitForLaunch = !$Preview -and !$CimiProcessId -and !$CimiExecutablePath
if ($waitForLaunch) {
    $launchArguments = @('--launch', '--wake-hex', $WakeMessageHex)
} elseif ($Preview) {
    $launchArguments = @('--preview')
} else {
    if ($CimiExecutablePath) {
        if (-not [System.IO.Path]::IsPathRooted($CimiExecutablePath)) {
            throw 'Supply a full path to the verified CIMI desktop executable.'
        }
        $expectedPath = (Get-Item -LiteralPath $CimiExecutablePath).FullName
    }
    if (-not $CimiProcessId) {
        $CimiProcessId = Find-CimiAncestor -ExpectedPath $expectedPath
    }
    if ($CimiProcessId -le 4 -or $CimiProcessId -eq $PID) {
        throw 'CIMI must supply a verified desktop host PID or the confirmed host executable path.'
    }
    $hostProcess = Get-Process -Id $CimiProcessId
    # Hold the process handle until Cat.exe has opened its own host handle.
    $null = $hostProcess.Handle
    if ($hostProcess.HasExited -or $hostProcess.SessionId -ne $launcherSession) {
        throw 'The CIMI host is not running in this Windows desktop session.'
    }
    if ($CimiExecutablePath -and $hostProcess.Path -ne $expectedPath) {
        throw 'The CIMI host PID does not match the configured CIMI executable path.'
    }
    $launchArguments = @('--host-pid', $CimiProcessId.ToString(), '--wake-hex', $WakeMessageHex)
}

try {
    $pet = Start-Process -FilePath $cat -ArgumentList $launchArguments -WorkingDirectory ([System.IO.Path]::GetDirectoryName($cat)) -PassThru
} catch {
    $failure = $_.Exception
    while ($failure -and $failure -isnot [System.ComponentModel.Win32Exception]) { $failure = $failure.InnerException }
    if ($failure -and $failure.NativeErrorCode -in @(5, 577, 740, 1260)) {
        throw "Windows blocked Cat.exe (error $($failure.NativeErrorCode)). Ask company IT to approve this exact executable for normal desktop use."
    }
    throw
}
$startupWait = if ($waitForLaunch) { 11000 } else { 1750 }
$exited = $pet.WaitForExit($startupWait)
if ($waitForLaunch -and !$exited) { throw 'Cat.V1.5_CXMT did not confirm startup.' }
if ($exited -and $pet.ExitCode -ne 0) {
    if ($pet.ExitCode -eq 4) { throw 'The message does not match a configured wake name.' }
    if ($pet.ExitCode -eq 2) { throw 'Run Cat.V1.5_CXMT in the signed-in Windows desktop session.' }
    if ($pet.ExitCode -eq 5) { throw 'Windows blocked Cat.exe. Ask company IT to approve this exact executable.' }
    throw "Cat.V1.5_CXMT could not start (exit code $($pet.ExitCode))."
}
Write-Output 'Cat.V1.5_CXMT launched.'
