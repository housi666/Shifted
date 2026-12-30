# Shifted v0.0.2.4 · Build 7 · 2026-12-30 · alte_setups.ps1
# Legt alte Shifted-Setup-*.exe aus einem Ordner in den Papierkorb (P60), Vorlage Drummed\alte_setups.ps1.
# Aufgerufen von build.bat (Ordner fertig) und veroeffentlichen.ps1 (Ordner installer\Output).
# Nie endgültig löschen: Ist der Papierkorb nicht sicher eingeschaltet (kein lokales Laufwerk, NukeOnDelete = 1,
# oder nicht feststellbar), bleiben die Setups liegen und werden gemeldet. Andere Dateien bleiben unberührt.
#   -Behalten <Name>   dieses Setup bleibt (das neue)
#   -Probelauf         nur anzeigen
#   -SimuliereAus      tut so, als wäre der Papierkorb ausgeschaltet (nur zum Testen)
# Ausgaben ohne Umlaute, weil das Fenster von build.bat eine andere Zeichentabelle haben kann. Exitcode = Anzahl liegen gebliebener Setups.
param(
    [Parameter(Mandatory)][string]$Ordner,
    [string]$Behalten = '',
    [switch]$Probelauf,
    [switch]$SimuliereAus
)

$setups = @(Get-ChildItem -LiteralPath $Ordner -Filter 'Shifted-Setup-*.exe' -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne $Behalten })
if ($setups.Count -eq 0) { Write-Host "  Keine alten Setups in $Ordner."; exit 0 }

# Ist der Papierkorb fuer dieses Laufwerk sicher eingeschaltet?
function Test-Papierkorb([string]$Pfad) {
    if ($SimuliereAus) { return 'Test: Papierkorb als ausgeschaltet simuliert' }
    try {
        $wurzel = [IO.Path]::GetPathRoot((Resolve-Path -LiteralPath $Pfad).Path)
        if ((New-Object IO.DriveInfo $wurzel).DriveType -ne 'Fixed') { return "Laufwerk $wurzel ist kein lokales Laufwerk" }
        $basis = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\BitBucket'
        if ((Get-ItemProperty -LiteralPath $basis -Name NukeOnDelete -ErrorAction SilentlyContinue).NukeOnDelete -eq 1) { return 'Papierkorb ist in Windows ausgeschaltet' }
        $buchstabe = $wurzel.TrimEnd('\')
        $vol = Get-CimInstance Win32_Volume -Filter "DriveLetter='$buchstabe'" -ErrorAction Stop
        $guid = [regex]::Match("$($vol.DeviceID)", '\{[0-9A-Fa-f-]+\}').Value
        if (-not $guid) { return "Volume von $buchstabe nicht feststellbar" }
        if ((Get-ItemProperty -LiteralPath "$basis\Volume\$guid" -Name NukeOnDelete -ErrorAction SilentlyContinue).NukeOnDelete -eq 1) { return "Papierkorb ist fuer $buchstabe ausgeschaltet" }
        Add-Type -AssemblyName Microsoft.VisualBasic -ErrorAction Stop
        return ''
    } catch { return "Papierkorb nicht feststellbar ($($_.Exception.Message))" }
}

$grund = Test-Papierkorb $Ordner
$fehler = 0
foreach ($s in $setups) {
    if ($grund) { $fehler++; Write-Host "  Hinweis: Altes Setup bleibt liegen: $($s.Name) ($grund)"; continue }
    if ($Probelauf) { Write-Host "  [Probelauf] wuerde in den Papierkorb legen: $($s.Name)"; continue }
    try {
        # Gesperrt? Vorher pruefen, sonst oeffnet Windows ein Fehlerfenster und der Build bleibt stehen
        [IO.File]::Open($s.FullName, 'Open', 'ReadWrite', 'None').Dispose()
        [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($s.FullName, 'OnlyErrorDialogs', 'SendToRecycleBin')
        Write-Host "  Altes Setup in den Papierkorb gelegt: $($s.Name)"
    } catch {
        $fehler++
        Write-Host "  Hinweis: Altes Setup bleibt liegen: $($s.Name) ($($_.Exception.Message))"
    }
}
exit $fehler
