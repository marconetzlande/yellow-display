$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:PYTHONUTF8 = '1'
if (!$env:ESPHOME_BUILD_PATH) {
    $env:ESPHOME_BUILD_PATH = Join-Path $env:TEMP 'gelbes-panel-build'
}
if ($env:ESPHOME_BUILD_PATH -match '\s') { throw 'ESPHOME_BUILD_PATH darf keine Leerzeichen enthalten.' }
if (Select-String -Quiet -LiteralPath secrets.yaml -SimpleMatch -Pattern 'example-network','example-wifi-password','AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=','example-ota-password') {
    throw 'Bitte alle Beispielwerte in secrets.yaml ersetzen.'
}
$env:PATH = "$PSScriptRoot\.venv\Scripts;$env:PATH"
# ESP-IDF requires a whole number of bounce buffers per frame (272 / 8).
$source = Join-Path $PSScriptRoot '.venv\Lib\site-packages\esphome\components\mipi_rgb\mipi_rgb.cpp'
$original = [IO.File]::ReadAllBytes($source)
$code = [IO.File]::ReadAllText($source)
$old = 'config.bounce_buffer_size_px = this->width_ * 10;'
if (!$code.Contains($old)) { throw 'Bitte Puffergröße des neuen ESPHome-Treibers prüfen.' }
try {
    [IO.File]::WriteAllText($source,$code.Replace($old,'config.bounce_buffer_size_px = this->width_ * 8;'))
    & .\.venv\Scripts\python.exe -m esphome compile gelbes-panel.yaml
} finally {
    [IO.File]::WriteAllBytes($source,$original)
}
if ($LASTEXITCODE -ne 0) { throw 'ESPHome-Build fehlgeschlagen' }
Copy-Item -LiteralPath "$env:ESPHOME_BUILD_PATH\gelbes-panel\.pioenvs\gelbes-panel\firmware.factory.bin" -Destination .\gelbes-panel.factory.bin
