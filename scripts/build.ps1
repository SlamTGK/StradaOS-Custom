[CmdletBinding()]
param(
    [ValidateSet('Original', 'Custom')]
    [string]$Variant = 'Custom',
    [ValidatePattern('^v\d+\.\d+\.\d+$')]
    [string]$Tag = 'v2.56.0',
    [ValidatePattern('^[0-9a-f]{40}$')]
    [string]$Commit = '4c72de3c06c2506d43eb3d1d66d62e73da98acf0',
    [string]$JavaHome,
    [string]$SdkRoot
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$upstream = Join-Path $repo 'upstream'
$toolRoot = Join-Path $env:LOCALAPPDATA 'StradaOS-Custom'
$upstreamUrl = 'https://github.com/lordnordic-debug/StradaOS.git'

if ($PSBoundParameters.ContainsKey('Tag') -ne $PSBoundParameters.ContainsKey('Commit')) {
    throw 'Specify -Tag and -Commit together when changing the upstream baseline.'
}

if (-not $JavaHome) {
    $javaDirectory = Get-ChildItem (Join-Path $toolRoot 'jdk') -Directory -ErrorAction SilentlyContinue |
        Where-Object { Test-Path (Join-Path $_.FullName 'bin\javac.exe') -PathType Leaf } |
        Sort-Object Name -Descending | Select-Object -First 1
    $JavaHome = if ($javaDirectory) { $javaDirectory.FullName } else { $env:JAVA_HOME }
}
if (-not $JavaHome -or -not (Test-Path (Join-Path $JavaHome 'bin\javac.exe') -PathType Leaf)) {
    throw 'JDK 17 not found. Set JAVA_HOME or pass -JavaHome.'
}
if (-not $SdkRoot) {
    $localSdk = Join-Path $toolRoot 'sdk'
    $SdkRoot = if (Test-Path $localSdk -PathType Container) { $localSdk } else { $env:ANDROID_HOME }
}
if (-not $SdkRoot -or -not (Test-Path (Join-Path $SdkRoot 'platforms\android-35\android.jar') -PathType Leaf)) {
    throw 'Android SDK platform 35 not found. Set ANDROID_HOME or pass -SdkRoot.'
}
if ($env:STRADAOS_KEYSTORE -or $env:STRADAOS_KEY_PASSWORD) {
    throw 'Unset STRADAOS_KEYSTORE and STRADAOS_KEY_PASSWORD before building a local preview.'
}

if (-not (Test-Path -LiteralPath $upstream)) {
    & git clone --depth 1 --single-branch --branch $Tag $upstreamUrl $upstream
    if ($LASTEXITCODE -ne 0) { throw "Could not clone $Tag." }
}
$tagRef = "refs/tags/$Tag"
& git -C $upstream show-ref --verify --quiet $tagRef
if ($LASTEXITCODE -ne 0) {
    & git -C $upstream fetch --depth 1 --no-tags $upstreamUrl "${tagRef}:${tagRef}"
    if ($LASTEXITCODE -ne 0) { throw "Could not fetch $Tag." }
}
$actualCommit = & git -C $upstream rev-parse --verify "$tagRef^{commit}"
if ($LASTEXITCODE -ne 0 -or $actualCommit -ne $Commit) {
    throw "Tag $Tag resolved to '$actualCommit'; expected $Commit."
}

$work = Join-Path (Join-Path $toolRoot 'work') ([Guid]::NewGuid().ToString('N'))
$source = Join-Path $work 'source'
$null = New-Item -ItemType Directory -Path $source -Force
$archive = Join-Path $work 'source.tar'
$oldJavaHome = $env:JAVA_HOME
$oldAndroidHome = $env:ANDROID_HOME
$oldAndroidSdkRoot = $env:ANDROID_SDK_ROOT

try {
    & git -C $upstream archive --format=tar "--output=$archive" $actualCommit
    if ($LASTEXITCODE -ne 0) { throw 'Could not export upstream source.' }
    & tar.exe -xf $archive -C $source
    if ($LASTEXITCODE -ne 0) { throw 'Could not extract upstream source.' }

    $gradleArgs = @(':app:assembleDebug')
    if ($Variant -eq 'Custom') {
        foreach ($patch in Get-ChildItem (Join-Path $repo 'patches') -Filter '*.patch' -File | Sort-Object Name) {
            & git -C $source apply --check $patch.FullName
            if ($LASTEXITCODE -ne 0) { throw "Patch $($patch.Name) does not apply to $Tag." }
            & git -C $source apply $patch.FullName
            if ($LASTEXITCODE -ne 0) { throw "Could not apply $($patch.Name)." }
        }
        $gradleArgs += '-PcustomPreview'
    }

    $env:JAVA_HOME = $JavaHome
    $env:ANDROID_HOME = $SdkRoot
    $env:ANDROID_SDK_ROOT = $SdkRoot
    Push-Location $source
    try {
        & .\gradlew.bat @gradleArgs
        if ($LASTEXITCODE -ne 0) { throw 'Gradle build failed.' }
    } finally {
        Pop-Location
    }

    $apks = @(Get-ChildItem (Join-Path $source 'app\build\outputs\apk\debug') -Filter '*.apk' -File)
    if ($apks.Count -ne 1) { throw 'Expected exactly one debug APK.' }

    $output = Join-Path $repo "out\$Tag\$Variant"
    $null = New-Item -ItemType Directory -Path $output -Force
    Copy-Item -LiteralPath $apks[0].FullName -Destination $output
    Get-Item (Join-Path $output $apks[0].Name)
} finally {
    $env:JAVA_HOME = $oldJavaHome
    $env:ANDROID_HOME = $oldAndroidHome
    $env:ANDROID_SDK_ROOT = $oldAndroidSdkRoot
    Remove-Item -LiteralPath $work -Recurse -Force
}
