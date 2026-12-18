param(
    [Parameter(Mandatory)][int]$EditorId,
    [Parameter(Mandatory)][string]$Builder,
    [Parameter(Mandatory)][string]$Project,
    [Parameter(Mandatory)][string]$Editor,
    [Parameter(Mandatory)][ValidateSet('Development','DebugGame','Debug')][string]$Configuration,
    [Parameter(Mandatory)][ValidatePattern('^[a-fA-F0-9]{32}$')][string]$Token,
    [switch]$CheckOnly
)

if ($CheckOnly) {
    exit 0
}

$ErrorActionPreference = 'Stop'
$root = Split-Path -LiteralPath $Project
$log = Join-Path $root 'Saved\Logs\KZProtoBuild.log'
try {
    $process = Get-Process -Id $EditorId -ErrorAction SilentlyContinue
    if ($null -ne $process) {
        $process.WaitForExit()
    }
    $target = '{0}Editor' -f [IO.Path]::GetFileNameWithoutExtension($Project)
    $arguments = @($target, 'Win64', $Configuration, ('-Project="{0}"' -f $Project), '-WaitMutex', '-NoHotReloadFromIDE', ('-Log="{0}"' -f $log))
    $build = Start-Process -FilePath $Builder -ArgumentList $arguments -WorkingDirectory $root -WindowStyle Hidden -Wait -PassThru
    if ($build.ExitCode -ne 0) {
        throw "Build failed (exit code $($build.ExitCode))."
    }
    $launch = @(('"{0}"' -f $Project), "-KZProtoImport=$Token")
    Start-Process -FilePath $Editor -ArgumentList $launch -WorkingDirectory $root
}
catch {
    Add-Type -AssemblyName System.Windows.Forms
    [void][System.Windows.Forms.MessageBox]::Show(('{0}{1}{2}' -f $_.Exception.Message, [Environment]::NewLine, $log), 'KZProto - Import stopped')
    exit 1
}
