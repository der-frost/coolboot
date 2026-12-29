param(
    [string]$Zip = (Join-Path $PSScriptRoot 'fremd\tcc-0.9.27-win32-bin.zip'),
    [string]$Ziel = (Join-Path $PSScriptRoot 'stage')
)
$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Zip)) { throw "Es fehlt: $Zip" }

$quelle = Join-Path $PSScriptRoot 'quelle'
$exporte = [ordered]@{ ddraw = 'DirectDrawCreate', 'DirectDrawCreateEx', 'DirectDrawCreateClipper', 'DirectDrawEnumerateA', 'DirectDrawEnumerateExA' }
foreach ($name in [IO.File]::ReadAllLines((Join-Path $quelle 'dlls.txt'))) {
    $exporte[$name] = 'Direct3DCreate9', 'Direct3DCreate9Ex', 'D3DPERF_BeginEvent', 'D3DPERF_EndEvent', 'D3DPERF_SetMarker', 'D3DPERF_GetStatus'
}
$exporte['dxgi_absolution'] = 'CreateDXGIFactory', 'CreateDXGIFactory1', 'CreateDXGIFactory2', 'CompatValue', 'DXGID3D10RegisterLayers', 'DXGIGetDebugInterface1', 'SetAppCompatStringPointer'
foreach ($name in 'd3d9_contracts', 'd3d9_hitman2', 'd3d9_syberia2', 'd3d9_mafia') { $exporte[$name] += 'D3DXAssembleShader', 'D3DXDisassembleShader', 'D3DXLoadSurfaceFromSurface' }

$temp = Join-Path ([IO.Path]::GetTempPath()) ('dxwnd_alternative_tcc_' + [Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $temp)
[void](New-Item -ItemType Directory -Force -Path $Ziel)
try {
    Expand-Archive -LiteralPath $Zip -DestinationPath $temp
    $tcc = @(Get-ChildItem -LiteralPath $temp -Recurse -Filter 'tcc.exe')[0].FullName

    $tcc64 = Join-Path (Split-Path -Parent $tcc) 'x86_64-win32-tcc.exe'
    foreach ($name in $exporte.Keys) {
        $dll = Join-Path $Ziel "$name.dll"
        $teile = $name.Replace('_64', '').Split('_')
        $angaben = @('-Wall', "-I$quelle", '-shared', '-o', $dll)
        if ($teile.Count -gt 1) { $angaben += "-DSPIEL_$($teile[1].ToUpperInvariant())" }
        & $(if ($name -like '*_64') { $tcc64 } else { $tcc }) $angaben (Join-Path $quelle "$($teile[0]).c") -luser32 -lgdi32
        if ($LASTEXITCODE -ne 0) { throw "TinyCC meldet Fehler ($LASTEXITCODE)" }
        Remove-Item -LiteralPath (Join-Path $Ziel "$name.def") -ErrorAction Ignore

        $def = Join-Path $temp 'exporte.def'
        & $tcc -impdef $dll -o $def
        $namen = @(Get-Content -LiteralPath $def | ForEach-Object { $_.Trim() })
        foreach ($export in $exporte[$name]) {
            if ($namen -cnotcontains $export) { throw "In $name.dll fehlt der Export $export" }
        }
        "Fertig: $dll ($((Get-Item -LiteralPath $dll).Length) Bytes)"
    }
}
finally { Remove-Item -LiteralPath $temp -Recurse -Force }
