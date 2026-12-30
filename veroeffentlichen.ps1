# Shifted v0.0.2.4 · Build 7 · 2026-12-30 · veroeffentlichen.ps1
# Veröffentlicht die gebaute Version auf GitHub (housi666/Shifted) und räumt danach alte Releases auf (P60, Stand 30.12.2026):
#   Auf GitHub bleiben das neueste und das vorletzte Release, ältere werden gelöscht, die Tags bleiben.
#   Lokal bleibt nur das neueste Setup, ältere kommen in den Papierkorb.
# Vorher build.bat ausführen. Aufruf:
#   powershell -ExecutionPolicy Bypass -File veroeffentlichen.ps1 -Probelauf   (zeigt nur, was passieren würde)
#   powershell -ExecutionPolicy Bypass -File veroeffentlichen.ps1              (veröffentlicht wirklich)
# Schlägt eine Prüfung fehl, bricht das Skript ab und löscht nichts.

param([switch]$Probelauf)

$ErrorActionPreference = 'Stop'
$Repo = 'housi666/Shifted'
$Behalten = 2                                  # neuestes und vorletztes Release bleiben
Set-Location -LiteralPath $PSScriptRoot

function Stopp([string]$Grund) { Write-Host ""; Write-Host "ABBRUCH: $Grund" -ForegroundColor Red; Write-Host "Es wurde nichts veröffentlicht und nichts gelöscht."; exit 1 }
function Schritt([string]$Text) { Write-Host ""; Write-Host "== $Text" -ForegroundColor Cyan }
function Plan([string]$Text) { Write-Host "  [Probelauf] würde: $Text" -ForegroundColor Yellow }

if ($Probelauf) { Write-Host "PROBELAUF: Es wird nichts veröffentlicht und nichts gelöscht." -ForegroundColor Yellow }

# ---------------------------------------------------------------------------
Schritt "Werkzeuge"
foreach ($t in 'git', 'gh') { if (-not (Get-Command $t -ErrorAction SilentlyContinue)) { Stopp "$t nicht gefunden." } }
$Defender = Join-Path $env:ProgramFiles 'Windows Defender\MpCmdRun.exe'
if (-not (Test-Path -LiteralPath $Defender)) { Stopp "Windows Defender (MpCmdRun.exe) nicht gefunden." }
& gh auth status *> $null
if ($LASTEXITCODE -ne 0) { Stopp "gh ist nicht bei GitHub angemeldet (gh auth login)." }
Write-Host "  git, gh, Defender ok"

# ---------------------------------------------------------------------------
Schritt "Version aus CMakeLists.txt"
$cmake = Get-Content -LiteralPath 'CMakeLists.txt' -Encoding UTF8
$Version = ($cmake | Select-String -Pattern '^project\(Shifted VERSION ([0-9.]+)\)').Matches.Groups[1].Value
$Build   = ($cmake | Select-String -Pattern '^set\(SHIFTED_BUILD ([0-9]+)\)').Matches.Groups[1].Value
if (-not $Version -or -not $Build) { Stopp "Version oder Build in CMakeLists.txt nicht gefunden." }
$Tag   = "v$Version"
$Name  = "Shifted-Setup-v$Version-Build$Build.exe"
$Setup = Join-Path $PSScriptRoot "fertig\$Name"
Write-Host "  Version $Version, Build $Build, Tag $Tag"

# ---------------------------------------------------------------------------
Schritt "Setup in fertig"
if (-not (Test-Path -LiteralPath $Setup)) { Stopp "fertig\$Name fehlt. Version in CMakeLists.txt und Setup passen nicht zusammen, oder build.bat wurde nicht ausgeführt." }
$andere = @(Get-ChildItem -LiteralPath 'fertig' -Filter 'Shifted-Setup-*.exe' | Where-Object { $_.Name -ne $Name })
if ($andere.Count -gt 0) { Stopp "In fertig liegen weitere Setups ($($andere.Name -join ', ')). Bitte build.bat neu ausführen." }
$Hash = (Get-FileHash -LiteralPath $Setup -Algorithm SHA256).Hash.ToLower()
Write-Host "  $Name"
Write-Host "  SHA-256 $Hash"

# ---------------------------------------------------------------------------
Schritt "Git: alles committet und gepusht"
$offen = & git status --porcelain
if ($LASTEXITCODE -ne 0) { Stopp "git status fehlgeschlagen." }
if ($offen) { Stopp "Es gibt uncommittete Änderungen:`n$($offen -join "`n")" }
& git fetch -q origin
if ($LASTEXITCODE -ne 0) { Stopp "git fetch fehlgeschlagen." }
$lokal  = (& git rev-parse HEAD).Trim()
$remote = (& git rev-parse origin/main).Trim()
if ($lokal -ne $remote) { Stopp "main ist nicht gepusht (lokal $($lokal.Substring(0,7)), GitHub $($remote.Substring(0,7)))." }
Write-Host "  sauber, Commit $($lokal.Substring(0,7)) ist auf GitHub"

# ---------------------------------------------------------------------------
Schritt "Releases auf GitHub"
$json = & gh release list -R $Repo --limit 200 --json tagName,publishedAt,isDraft,isPrerelease
if ($LASTEXITCODE -ne 0) { Stopp "Release-Liste konnte nicht gelesen werden." }
$liste = ($json -join "`n") | ConvertFrom-Json            # PowerShell 5.1 gibt die Liste als ein Objekt zurück: einzeln auspacken
$Releases = @($liste | ForEach-Object { $_ } | Sort-Object { [datetime]$_.publishedAt } -Descending)
foreach ($r in $Releases) { Write-Host ("  {0,-12} {1}" -f $r.tagName, $r.publishedAt) }
$schonDa = @($Releases | Where-Object { $_.tagName -eq $Tag }).Count -gt 0
if ($schonDa) {
    if ($Probelauf) { Write-Host "  Release $Tag gibt es schon: ein echter Lauf würde hier abbrechen." -ForegroundColor Yellow }
    else { Stopp "Release $Tag gibt es schon. Für eine neue Version zuerst Version und Build erhöhen und build.bat ausführen." }
}

# ---------------------------------------------------------------------------
Schritt "Defender-Prüfung"
& $Defender -Scan -ScanType 3 -File $Setup -DisableRemediation | Out-Null
if ($LASTEXITCODE -ne 0) { Stopp "Defender meldet ein Problem (Exitcode $LASTEXITCODE)." }
Write-Host "  keine Bedrohung gefunden"

# ---------------------------------------------------------------------------
Schritt "Release anlegen"
# Text aus ChangelogProgramm.txt (Abschnitt dieser Version), "- neu: X" wird "- X", "- intern: X" wird "- Intern: X"
$notes = @()
$drin = $false
foreach ($z in (Get-Content -LiteralPath 'ChangelogProgramm.txt' -Encoding UTF8)) {
    if ($z -match '^# ') { if ($drin) { break }; $drin = $z -match "^# v$([regex]::Escape($Version)) " ; continue }
    if ($drin -and $z -match '^- (neu|besser|fix|intern): (.+)$') { $notes += $(if ($Matches[1] -eq 'intern') { "- Intern: $($Matches[2])" } else { "- $($Matches[2])" }) }
}
if ($notes.Count -eq 0) { Stopp "In ChangelogProgramm.txt fehlt der Eintrag für v$Version." }
$Titel = "Shifted v$Version · Build $Build"
$notesDatei = Join-Path $env:TEMP "shifted-release-notes.txt"
[IO.File]::WriteAllText($notesDatei, ($notes -join "`n") + "`n", (New-Object Text.UTF8Encoding $false))
Write-Host "  Titel: $Titel"
$notes | ForEach-Object { Write-Host "  $_" }

if ($Probelauf) {
    if (-not $schonDa) { Plan "Release $Tag (Commit $($lokal.Substring(0,7))) mit $Name anlegen und SHA-256 vergleichen" }
} else {
    & gh release create $Tag $Setup -R $Repo --target $lokal --title $Titel --notes-file $notesDatei --latest
    if ($LASTEXITCODE -ne 0) { Stopp "Release konnte nicht angelegt werden." }
    $asset = ((& gh release view $Tag -R $Repo --json assets) -join "`n" | ConvertFrom-Json).assets | Where-Object { $_.name -eq $Name }
    $digest = "$($asset.digest)" -replace '^sha256:', ''
    if ($digest -ne $Hash) { Stopp "SHA-256 stimmt nicht: GitHub $digest, lokal $Hash. Release $Tag bitte prüfen (wurde nicht gelöscht)." }
    Write-Host "  Release $Tag angelegt, SHA-256 stimmt"
}

# ---------------------------------------------------------------------------
Schritt "Alte Releases aufräumen (neuestes und vorletztes bleiben, Tags bleiben)"
$tags = @($Releases | ForEach-Object { $_.tagName })
if (-not $schonDa) { $tags = @($Tag) + $tags }            # das neue Release steht ganz oben
$weg = @($tags | Select-Object -Skip $Behalten)
Write-Host "  bleiben: $(($tags | Select-Object -First $Behalten) -join ', ')"
if ($weg.Count -eq 0) {
    Write-Host "  nichts zu löschen"
} else {
    Write-Host "  zu löschen: $($weg -join ', ')"
    foreach ($t in $weg) {
        if ($Probelauf) { Plan "Release $t löschen (Tag bleibt)"; continue }
        & gh release delete $t -R $Repo --yes
        if ($LASTEXITCODE -ne 0) { Stopp "Release $t konnte nicht gelöscht werden." }
        Write-Host "  Release $t gelöscht"
    }
    if (-not $Probelauf) {
        $remoteTags = @(& git ls-remote --tags origin | ForEach-Object { ($_ -split "`t")[1] -replace '^refs/tags/', '' -replace '\^\{\}$', '' })
        $fehlt = @($weg | Where-Object { $remoteTags -notcontains $_ })
        if ($fehlt.Count -gt 0) { Write-Host "  WARNUNG: Tags fehlen auf GitHub: $($fehlt -join ', ')" -ForegroundColor Red; exit 1 }
        Write-Host "  alle Tags sind noch da"
    }
}

# ---------------------------------------------------------------------------
Schritt "Lokal aufräumen (ältere Setups in den Papierkorb)"
# alte_setups.ps1 prüft vorher, ob der Papierkorb sicher eingeschaltet ist; sonst bleiben die Setups liegen (nie endgültig löschen)
foreach ($o in 'fertig', 'installer\Output') {
    $arg = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'alte_setups.ps1'), '-Ordner', $o, '-Behalten', $Name)
    if ($Probelauf) { $arg += '-Probelauf' }
    & powershell @arg
    if ($LASTEXITCODE -ne 0) { Write-Host "  $LASTEXITCODE altes Setup in $o ist liegen geblieben (siehe Hinweis oben)" -ForegroundColor Yellow }
}

Write-Host ""
if ($Probelauf) { Write-Host "PROBELAUF FERTIG: nichts verändert." -ForegroundColor Green }
else { Write-Host "FERTIG: $Titel ist veröffentlicht: https://github.com/$Repo/releases/tag/$Tag" -ForegroundColor Green }
