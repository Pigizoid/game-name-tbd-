param(
    [string]$OutputPath = 'game.exe'
)

Push-Location -LiteralPath $PSScriptRoot
try {
    $sources = Get-ChildItem -LiteralPath src -Recurse -File -Filter '*.cpp' |
        Sort-Object FullName | Select-Object -ExpandProperty FullName

    & g++ -mwindows -std=c++17 -O3 game.cpp rogu_graphics.cpp @sources -o $OutputPath -lgdi32 -lole32 -luuid -lwindowscodecs -luser32
    if ($LASTEXITCODE -ne 0) {
        throw "g++ failed with exit code $LASTEXITCODE."
    }
} finally {
    Pop-Location
}
