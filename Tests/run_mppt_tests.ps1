param(
    [string]$Compiler = 'D:/A_zbdz_project/qt/Tools/mingw810_64/bin/gcc.exe'
)

$ErrorActionPreference = 'Stop'
$mpptRoot = Split-Path -Parent $PSScriptRoot
$mpptOutput = Join-Path $mpptRoot 'Objects/mppt_tests'
New-Item -ItemType Directory -Path $mpptOutput -Force | Out-Null

$mpptSavedPath = $env:PATH
try {
    $env:PATH = (Split-Path -Parent $Compiler) + ';' + $env:PATH
    foreach ($mpptMode in @('tracking', 'mcu_only', 'bad_config')) {
        $mpptExe = Join-Path $mpptOutput ($mpptMode + '.exe')
        $mpptMcu = [int]($mpptMode -eq 'mcu_only')
        $mpptBad = [int]($mpptMode -eq 'bad_config')
        & $Compiler -std=c99 -O2 -Wall -Wextra -Werror -pedantic `
            "-DMPPT_TEST_MCU_ONLY=$mpptMcu" "-DMPPT_TEST_BAD_CONFIG=$mpptBad" `
            ('-I' + (Join-Path $PSScriptRoot 'stubs')) `
            (Join-Path $PSScriptRoot 'test_mppt.c') -o $mpptExe
        if ($LASTEXITCODE -ne 0) { throw "MPPT test compilation failed: $mpptMode" }
        & $mpptExe
        if ($LASTEXITCODE -ne 0) { throw "MPPT test failed: $mpptMode" }
    }
} finally {
    $env:PATH = $mpptSavedPath
}
