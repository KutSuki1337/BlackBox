#Requires -RunAsAdministrator
param([Parameter(Mandatory)][ValidateSet('Install','Remove')] [string]$Action)
$ErrorActionPreference='Stop'
$name='BlackBoxRecorder'
$folder=Join-Path $env:ProgramFiles $name
$exe=Join-Path $folder 'BlackBoxService.exe'
$data=Join-Path $env:ProgramData $name
if ($Action -eq 'Install') {
    if (Get-Service -Name $name -ErrorAction SilentlyContinue) {throw 'Service already exists'}
    foreach ($path in @($folder,$data)) {
        if (Test-Path -LiteralPath $path) {
            $item=Get-Item -LiteralPath $path -Force
            if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {throw "Unexpected path: $path"}
            if ((Get-Acl -LiteralPath $path).GetOwner([Security.Principal.SecurityIdentifier]).Value -notin @('S-1-5-32-544','S-1-5-18')) {throw 'Unexpected folder owner'}
        } else {New-Item -ItemType Directory -Path $path | Out-Null}
    }
    if(Test-Path -LiteralPath $exe){throw 'Destination executable already exists'}
    & icacls.exe $data /grant '*S-1-5-19:(OI)(CI)M' | Out-Null
    if($LASTEXITCODE){throw 'Could not grant LocalService write access'}
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'BlackBoxService.exe') -Destination $exe
    $params=@{
        Name=$name;DisplayName='BlackBox performance recorder';PathName=('"'+$exe+'"')
        ServiceType=[byte]16;ErrorControl=[byte]1;StartMode='Automatic'
        StartName='NT AUTHORITY\LocalService';DesktopInteract=$false
    }
    $result=Invoke-CimMethod -ClassName Win32_Service -MethodName Create -Arguments $params
    if($result.ReturnValue -ne 0){
        Remove-Item -LiteralPath $exe
        throw "Service registration failed ($($result.ReturnValue))"
    }
    Start-Service -Name $name
    Get-Service -Name $name
} else {
    $svc=Get-CimInstance Win32_Service -Filter "Name='BlackBoxRecorder'"
    if(!$svc -or $svc.PathName.Trim('"') -ne $exe){throw 'Unexpected service path'}
    Stop-Service -Name $name
    $result=Invoke-CimMethod -InputObject $svc -MethodName Delete
    if($result.ReturnValue -ne 0){throw 'Service removal failed'}
    Remove-Item -LiteralPath $exe
    Write-Output "History retained in $data"
}
