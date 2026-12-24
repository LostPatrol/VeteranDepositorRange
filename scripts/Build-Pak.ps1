# Author, cook and verify the Veteran Depositor Range release ZIP.
#Requires -Version 7.4
[CmdletBinding()]
param(
    [ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version = '1.3.0',
    [string]$EngineRoot = (Join-Path $env:ProgramFiles 'Epic Games/UE_4.27'),
    [string]$BuildRoot = 'F:/DRGModBuild/VeteranDepositorRange',
    [string]$EvidenceRoot = $BuildRoot
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$root = Split-Path $PSScriptRoot -Parent
$source = Join-Path $root 'engine/FSD'
$dist = Join-Path $root 'dist'
$engine = Join-Path $EngineRoot 'Engine'
$editor = Join-Path $engine 'Binaries/Win64/UE4Editor-Cmd.exe'
$unrealPak = Join-Path $engine 'Binaries/Win64/UnrealPak.exe'
$project = Join-Path $BuildRoot 'FSD.uproject'
$evidence = Join-Path $EvidenceRoot ('build-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$null = New-Item -ItemType Directory -Path $BuildRoot,$dist,$evidence -Force
Get-Process -Name 'FSD*','UE4Editor*','UnrealPak*','CrashReportClient*','ShaderCompileWorker*','UnrealBuildTool*' -ErrorAction SilentlyContinue |
    Select-Object ProcessName,Id,Path | ConvertTo-Json | Set-Content -LiteralPath "$evidence/process-before.json"
Copy-Item -LiteralPath (Join-Path $source 'FSD.uproject'),(Join-Path $source 'Source'),(Join-Path $source 'Config') -Destination $BuildRoot -Recurse -Force
Write-Host "Build evidence $evidence"

$revision = 'd6ff9fac56abf15937a01824332aa970232768f6'
$hashes = @{
    IHub = 'C1AB428E26A86336B62D6CAB88DF85BA361863BE688D1E41FB3D8169FF75E069'
    IHubMod = 'F5BDEEB6A9D90D06BCE78CAED4E6F156101D22191C885B5D2965980CD776E7ED'
    IHubPageWidget = '77409B31C25966FEC0CC0E4A334AFC4EB172BB40542BAC3D7436ADA133911A41'
}
$null=New-Item -ItemType Directory "$BuildRoot/Content/_ModHub" -Force
foreach ($name in $hashes.Keys) {
    $file = "$name.uasset"
    $dest = "$BuildRoot/Content/_ModHub/$file"
    if ((Test-Path $dest) -and (Get-FileHash $dest).Hash -eq $hashes[$name]) { continue }
    else { Invoke-WebRequest "https://raw.githubusercontent.com/trumank/drg-mods/$revision/Content/_ModHub/$file" -OutFile $dest -TimeoutSec 45 }
    if ((Get-FileHash -LiteralPath $dest).Hash -ne $hashes[$name]) {throw "Wrong interface hash $file"}
}
# Run each tool with its own readable build log.
function Invoke-Stage([string]$Tool, [string]$Stage, [string[]]$Arguments) {
    $log = Join-Path $evidence "$Stage.log"
    & $Tool @Arguments *> $log
    if ($LASTEXITCODE -ne 0) {
        Get-Content -LiteralPath $log -Tail 45 | Write-Host
        throw "$Stage failed. See $log."
    }
}

$common = @($project,'-unattended','-nullrhi','-nosplash','-nosound','-nocrashreports')
Invoke-Stage (Join-Path $engine 'Build/BatchFiles/Build.bat') 'compile' @(
    'FSDEditor','Win64','Development',"-Project=$project",'-WaitMutex','-NoHotReloadFromIDE')
Invoke-Stage $editor 'style' ($common + @('-run=KitAuthor',"-abslog=$evidence/style-editor.log"))
Invoke-Stage $editor 'author' ($common + @('-run=RangeAuthor',"-abslog=$evidence/author-editor.log"))
if (!(Select-String -LiteralPath "$evidence/author-editor.log" -SimpleMatch 'VDR_GENERATED' -Quiet)) {
    throw 'Blueprint generation did not complete.'
}
$cooked = Join-Path $evidence 'Cooked'
Invoke-Stage $editor 'cook' ($common + @('-run=Cook','-TargetPlatform=WindowsNoEditor','-NoDefaultMaps',
    '-NoGameAlwaysCook','-unversioned',"-CookDir=$BuildRoot/Content/VeteranDepositorRange",
    "-OutputDir=$cooked","-abslog=$evidence/cook-editor.log"))
if (Get-ChildItem "$cooked/FSD/Content" -Filter "ShaderArchive-FSD-*.ushaderbytecode") { throw "Range shaders must be embedded." }
$registry = Join-Path $evidence 'AssetRegistry.bin'
Invoke-Stage $editor 'registry' ($common + @('-run=KitAuthor',"-RegistryInput=$cooked/FSD/AssetRegistry.bin",
    "-RegistryOutput=$registry","-abslog=$evidence/registry-editor.log"))

# Copy only the shipped packages and their filtered registry to the mount point.
$files = [ordered]@{ 'AssetRegistry.bin' = $registry }
foreach ($name in 'InitCave','BP_DepositorRange','InitSpacerig','BP_VdrHub','WBP_VdrSettings','BPL_VdrRuntime','BP_VdrSettings','SG_VdrSettings','M_Boundary','T_PreviewDisc','MPC_Range') {
    foreach ($extension in 'uasset','uexp') {
        $relative = "Content/VeteranDepositorRange/$name.$extension"
        $files[$relative] = Join-Path $cooked "FSD/$relative"
    }
}
$response = Join-Path $evidence 'pak-response.txt'
$files.GetEnumerator() | ForEach-Object {
    if (!(Test-Path -LiteralPath $_.Value -PathType Leaf)) { throw "Missing $($_.Value)" }
    '"{0}" "../../../FSD/{1}"' -f $_.Value, $_.Key
} | Set-Content -LiteralPath $response -Encoding utf8NoBOM
$pak = Join-Path $evidence 'VeteranDepositorRange_P.pak'
Invoke-Stage $unrealPak 'pack' @($pak,"-Create=$response",'-abslog=NUL')
Invoke-Stage $unrealPak 'verify' @($pak,'-Verify','-abslog=NUL')
Invoke-Stage $unrealPak 'list' @($pak,'-List','-abslog=NUL')
$index = Get-Content -LiteralPath "$evidence/list.log" -Raw
$entries = @([regex]::Matches($index, '"([^"\r\n]+)" offset: \d+, size: \d+ bytes') | ForEach-Object { $_.Groups[1].Value })
if ($index -notmatch '(?m)Mount point \.\./\.\./\.\./FSD/\r?$' -or
    (Compare-Object @($files.Keys) $entries -CaseSensitive) -or
    !(Select-String -LiteralPath "$evidence/verify.log" -SimpleMatch "healthy, $($files.Count) files checked." -Quiet)) {
    throw 'Pak verification failed.'
}

$output = Join-Path $dist 'VeteranDepositorRange_P.pak'
Copy-Item -LiteralPath $pak -Destination $output -Force
$zip = Join-Path $dist "VeteranDepositorRange-$Version.zip"
Compress-Archive -LiteralPath $output,(Join-Path $root 'LICENSE') -DestinationPath $zip -Force
Get-FileHash -LiteralPath $output,$zip -Algorithm SHA256 |
    Format-List | Out-File -LiteralPath "$evidence/artifact-hashes.txt"
Get-Content -LiteralPath "$evidence/artifact-hashes.txt"
