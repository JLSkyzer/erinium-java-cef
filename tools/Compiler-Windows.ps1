# Compile le natif java-cef pour Windows amd64 (Release) avec les Build Tools Visual Studio.
# Usage : powershell -File tools\Compiler-Windows.ps1 [-Nettoyer]
# Le premier cmake telecharge la distribution CEF dans third_party\cef (volumineuse).
param([switch]$Nettoyer)
$ErrorActionPreference = 'Stop'
# Priorite basse : le PC est partage avec d'autres sessions dont certains essais sont sensibles a la charge.
(Get-Process -Id $PID).PriorityClass = 'Idle'
$racine = Split-Path -Parent $PSScriptRoot
$vs     = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools'
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$cmakeDir = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake'
$build  = Join-Path $racine 'jcef_build'
if ($Nettoyer -and (Test-Path $build)) { Remove-Item $build -Recurse -Force }
if (-not (Test-Path $build)) { New-Item -ItemType Directory $build | Out-Null }
foreach ($f in @($vcvars, (Join-Path $cmakeDir 'CMake\bin\cmake.exe'), (Join-Path $cmakeDir 'Ninja\ninja.exe'))) {
    if (-not (Test-Path $f)) { throw "Introuvable : $f" }
}
$javac=(Get-Command javac -ErrorAction Stop).Source
$java=Split-Path -Parent (Split-Path -Parent $javac)
if(!(Test-Path -LiteralPath (Join-Path $java 'include\jni.h'))){throw 'JDK 17 JNI headers missing'}
$pyDir=Split-Path -Parent (Get-Command python -ErrorAction Stop).Source
# PATH et JAVA_HOME poses ici, avant vcvars : %PATH% dans la ligne cmd serait developpe AVANT que vcvars
# ne l'enrichisse (la ligne entiere est analysee d'un coup) et ferait perdre cl.exe.
$env:JAVA_HOME = $java
$installeur = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer'
$env:PATH = "$installeur;$pyDir;$cmakeDir\CMake\bin;$cmakeDir\Ninja;$env:PATH"
$cmd = "call `"$vcvars`" && cd /d `"$build`" && cmake -G Ninja -DPROJECT_ARCH=amd64 -DCMAKE_BUILD_TYPE=Release .. && ninja -j1"
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "Echec de la compilation (code $LASTEXITCODE)" }
Write-Output "OK : $(Join-Path $build 'native\Release')"
