param([switch]$Tests)
$ErrorActionPreference='Stop'
$qt="$PSScriptRoot\.deps\ucrt64\bin"
if(Test-Path "$qt\qmake.exe"){ $env:Path="$qt;"+$env:Path }
$folder=if($Tests){'build-check'}else{'build-app'}
New-Item -ItemType Directory -Path "$PSScriptRoot\$folder" -Force | Out-Null
Push-Location "$PSScriptRoot\$folder"
try {
    $options=@('CONFIG+=release','CONFIG-=debug_and_release')
    if($Tests){$options+='CONFIG+=planner_tests'}
    qmake ..\QingXu.pro @options
    if($LASTEXITCODE){throw 'qmake failed'}
    mingw32-make -j4 -s
    if($LASTEXITCODE){throw 'compilation failed'}
    if($Tests){
        & .\PlannerTests.exe -platform offscreen
        if($LASTEXITCODE){throw 'tests failed'}
    }
} finally {Pop-Location}

