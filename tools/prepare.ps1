param(
    [string]$SdkSource = 'https://github.com/ArnoldFeng767/unirtos.git'
)

$ErrorActionPreference = 'Stop'
$commit = '8480732bb23275a7b69ade7a701e95306462cfc3'
$official = 'https://github.com/ArnoldFeng767/unirtos.git'
$mapHash = 'aa9877488902cd03abf0f9d1b7d82fede3fc7f5923b9ba0bc972d86cdb52e8ed'
$workspaceDir = (Get-Item -LiteralPath $PSScriptRoot).Parent.Parent.FullName
$root = Join-Path $workspaceDir '.unirtos-local\ec718-8480732'
$sdkParent = Join-Path $root 'sdk'
$sdk = Join-Path $sdkParent 'v1.0.15'
$component = Join-Path $workspaceDir 'unirtos-quecthing'
$library = Join-Path $root 'libraries\unirtos-quecthing\v0.1.0'
$app = (Get-Item -LiteralPath $PSScriptRoot).Parent.FullName

function Get-Sha256([string]$path) {
    $stream = [IO.File]::OpenRead($path)
    $hash = [Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-', '') }
    finally { $hash.Dispose(); $stream.Dispose() }
}

function Invoke-CheckedGit {
    & git @args
    if ($LASTEXITCODE -ne 0) { throw "Git failed with exit code $LASTEXITCODE" }
}

if (!(Test-Path -LiteralPath (Join-Path $component 'prebuilt\EG800ZCN_LG\libqth_sdk.a'))) {
    throw "Missing QuecThing archive under $component"
}
if (!(Test-Path -LiteralPath $sdk)) {
    New-Item -ItemType Directory -Path $sdkParent -Force | Out-Null
    $staging = Join-Path $sdkParent ('checkout-' + [guid]::NewGuid().ToString('N'))
    if (Test-Path -LiteralPath $SdkSource -PathType Container) {
        $sourcePath = (Resolve-Path -LiteralPath $SdkSource).Path
        Invoke-CheckedGit -C $sourcePath cat-file -e "$commit^{commit}"
        Invoke-CheckedGit clone --local --no-checkout --no-tags -- $sourcePath $staging
        Invoke-CheckedGit -C $staging remote set-url origin $official
    } else {
        Invoke-CheckedGit init -q $staging
        Invoke-CheckedGit -C $staging remote add origin $SdkSource
        Invoke-CheckedGit -C $staging fetch --no-tags --depth=1 origin $commit
    }
    Invoke-CheckedGit -C $staging checkout --detach $commit
    Rename-Item -LiteralPath $staging -NewName 'v1.0.15'
}
if ((Invoke-CheckedGit -C $sdk rev-parse HEAD) -ne $commit) {
    throw "Expected SDK commit $commit at $sdk"
}

$entry = Get-Item -LiteralPath $library -Force -ErrorAction SilentlyContinue
if ($null -eq $entry) {
    New-Item -ItemType Directory -Path (Split-Path -Parent $library) -Force | Out-Null
    New-Item -ItemType Junction -Path $library -Target $component | Out-Null
} elseif ($entry.LinkType -ne 'Junction' -or
    [System.IO.Path]::GetFullPath([string](@($entry.Target)[0])) -ne $component) {
    throw "The component path is already in use at $library"
}

# UniRTOS reuses the extracted platform and CMake cache on a repeat build.
$build = Join-Path $app 'qos_build'
if (Test-Path -LiteralPath $build -PathType Container) {
    $map = Join-Path $build 'gccout\libraries\qos_app_api_map.o'
    $pack = Join-Path $build 'gccout\images\firmware_base_release_pack.7z'
    $cache = Join-Path $build 'build\CMakeCache.txt'
    $cachedSource = if (Test-Path -LiteralPath $cache) {
        ((Get-Content -LiteralPath $cache | Select-String '^CMAKE_HOME_DIRECTORY:INTERNAL=').Line -replace '^CMAKE_HOME_DIRECTORY:INTERNAL=', '')
    }
    $sdkTop = (Invoke-CheckedGit -C $sdk rev-parse --show-toplevel)
    if (!(Test-Path -LiteralPath $map) -or (Get-Sha256 $map) -ne $mapHash -or
        !(Test-Path -LiteralPath $pack) -or (Get-Sha256 $pack) -ne '9514d79c31d7022ff434eb79ab939eef00fc80f11ea5adef8cedab5b3b108055' -or
        !$cachedSource -or ([IO.Path]::GetFullPath($cachedSource) -ne [IO.Path]::GetFullPath($sdk) -and
        [IO.Path]::GetFullPath($cachedSource) -ne [IO.Path]::GetFullPath($sdkTop))) {
        $backups = Join-Path $workspaceDir '.unirtos-local\previous-builds'
        New-Item -ItemType Directory -Path $backups -Force | Out-Null
        $saved = Join-Path $backups ('qos_build-' + [guid]::NewGuid().ToString('N'))
        $buildItem = Get-Item -LiteralPath $build -Force
        if ($buildItem.LinkType -or $buildItem.FullName -ne [IO.Path]::GetFullPath((Join-Path $app 'qos_build')) -or
            [IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($saved)) -ne $backups) {
            throw "Unexpected build directory at $build"
        }
        Move-Item -LiteralPath $buildItem.FullName -Destination $saved
        Write-Output "Saved the previous build at $saved"
    }
}
& python (Join-Path $app 'tools\register_cli.py') $root $component $commit
if ($LASTEXITCODE -ne 0) { throw 'Could not register the local UniRTOS manifests.' }
Write-Output "SDK $commit is ready at $sdk"
Write-Output "APP directory: $app"
