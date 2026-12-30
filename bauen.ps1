param(
    [string]$Zip = (Join-Path $PSScriptRoot 'fremd\cnc-ddraw.zip'),
    [string]$Dlls = (Join-Path $PSScriptRoot 'stage'),
    [string]$Ziel = (Join-Path $PSScriptRoot 'release\coolboot.exe')
)
$ErrorActionPreference = 'Stop'

$unsere = foreach ($name in @('ddraw') + [IO.File]::ReadAllLines((Join-Path $PSScriptRoot 'quelle\dlls.txt'))) { Join-Path $Dlls "$name.dll" }
$d3d8to9 = Join-Path $PSScriptRoot 'fremd\d3d8to9.dll'
$dxwrapper = Join-Path $PSScriptRoot 'fremd\dx7.games.zip'
$module = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'module') -Filter '*.txt' | ForEach-Object { $_.FullName })
$cover = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'module') -Filter '*.jpg' | ForEach-Object { $_.FullName })
foreach ($pfad in @($Zip, $d3d8to9, $dxwrapper) + $unsere) { if (-not (Test-Path -LiteralPath $pfad)) { throw "Es fehlt: $pfad" } }

$einstellungen = [ordered]@{
    fullscreen        = 'true'
    windowed          = 'true'
    maintas           = 'true'
    devmode           = 'true'
    toggle_borderless = 'true'
    savesettings      = '0'
}

$temp = Join-Path ([IO.Path]::GetTempPath()) ('dxwnd_alternative_bau_' + [Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $temp)
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archiv = [IO.Compression.ZipFile]::OpenRead($Zip)
    try {
        foreach ($name in 'ddraw.dll', 'ddraw.ini') {
            $eintrag = $archiv.GetEntry($name)
            if ($null -eq $eintrag) { throw "In $Zip fehlt $name" }
            [IO.Compression.ZipFileExtensions]::ExtractToFile($eintrag, (Join-Path $temp $name))
        }
    }
    finally { $archiv.Dispose() }

    Rename-Item -LiteralPath (Join-Path $temp 'ddraw.dll') -NewName 'dxwnd_cnc.dll'

    $iniPfad = Join-Path $temp 'ddraw.ini'
    $utf8 = New-Object Text.UTF8Encoding $false
    $zeilen = [IO.File]::ReadAllText($iniPfad, $utf8) -split "\r?\n"
    $gesetzt = @{}
    $abschnitt = ''
    for ($i = 0; $i -lt $zeilen.Count; $i++) {
        if ($zeilen[$i] -match '^\s*\[(.+)\]') { $abschnitt = $Matches[1] }
        elseif ($abschnitt -eq 'ddraw' -and $zeilen[$i] -match '^(\w+)=' -and $einstellungen.Contains($Matches[1])) {
            $schluessel = $Matches[1]
            $zeilen[$i] = "$schluessel=$($einstellungen[$schluessel])"
            $gesetzt[$schluessel] = $true
        }
    }
    foreach ($schluessel in $einstellungen.Keys) {
        if (-not $gesetzt[$schluessel]) { throw "Die INI von cnc-ddraw kennt '$schluessel' nicht mehr" }
    }
    [IO.File]::WriteAllText($iniPfad, ($zeilen -join "`r`n"), $utf8)

    [void](New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Ziel))
    $quelle = Join-Path $PSScriptRoot 'quelle'
    $optionen = New-Object CodeDom.Compiler.CompilerParameters
    $optionen.GenerateExecutable = $true
    $optionen.OutputAssembly = $Ziel
    $icon = Join-Path $temp 'coolboot.ico'
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'icon\1_einschalter.ico') -Destination $icon
    $optionen.CompilerOptions = '/target:winexe /optimize+ /codepage:65001 /win32manifest:"{0}" /win32icon:"{1}"' -f (Join-Path $quelle 'programm.manifest'), $icon
    [void]$optionen.ReferencedAssemblies.AddRange(@('System.dll', 'System.Drawing.dll', 'System.Windows.Forms.dll', 'System.IO.Compression.dll', 'System.IO.Compression.FileSystem.dll', 'System.Web.Extensions.dll', 'System.Xaml.dll'))
    foreach ($name in 'PresentationCore', 'WindowsBase') { [void]$optionen.ReferencedAssemblies.Add((Join-Path ([Runtime.InteropServices.RuntimeEnvironment]::GetRuntimeDirectory()) "WPF\$name.dll")) }
    [void]$optionen.EmbeddedResources.AddRange([string[]](@((Join-Path $temp 'dxwnd_cnc.dll'), $iniPfad, $icon, $d3d8to9, $dxwrapper) + $unsere + $module + $cover))

    [string[]]$dateien = 'Sprache.cs', 'Kern.cs', 'EchoPatch.cs', 'Urfassung.cs', 'Schrift.cs', 'Modul.cs', 'Steam.cs', 'Heroic.cs', 'Gog.cs', 'Rechte.cs', 'Liste.cs', 'Start.cs', 'Rueckmeldung.cs', 'Dunkel.cs', 'Hilfe.cs', 'Kacheln.cs', 'Fenster.cs', 'Programm.cs' | ForEach-Object { Join-Path $quelle $_ }
    $compiler = New-Object Microsoft.CSharp.CSharpCodeProvider
    $ergebnis = $compiler.CompileAssemblyFromFile($optionen, $dateien)
    if ($ergebnis.Errors.HasErrors) { throw (($ergebnis.Errors | ForEach-Object { $_.ToString() }) -join "`n") }
    "Fertig: $Ziel($((Get-Item -LiteralPath $Ziel).Length) Bytes)"
}
finally { Remove-Item -LiteralPath $temp -Recurse -Force }
