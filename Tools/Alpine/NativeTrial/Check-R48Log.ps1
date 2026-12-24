# Validate only the scripted trial's own UE log. Test fixtures never count as
# native evidence. Invoke after a successful Win64 build and zero process exit.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$LogPath,
    [Parameter(Mandatory=$true)][ValidateSet('Smoke','RoundTrip')][string]$Mode,
    [ValidateSet('Light','Polaris')][string]$Stock='Light',
    [switch]$Glass,
    [switch]$Coil
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$record=Get-Content -Raw -LiteralPath $LogPath
$kind=if ($Mode -eq 'Smoke') {'skip'} else {'accelerated'}
if (!$record -or $record -match 'EBM_R48_FAIL|Fatal error:|Assertion failed:|Ensure condition failed:') {
    throw "Native failure or no evidence. Keep the prior build. See $LogPath"
}
$events=[regex]::Matches($record,'EBM_R48_(?:READY|STOCK|SEAT|UNSEAT|GROUND|GEOMETRY|INTERLOCK|BOARD|OPEN|EXIT|SKIP|PASS)\b[^\r\n]*')
$required=@(
    'GEOMETRY fixed=\d+ train=\d+ batches=\d+ walkable=12\b',
    'GROUND vertices=249966 faces=498922\b',
    'READY stops=6 length_m=9393\.29 trial=1\b'
)
if ($Stock -eq 'Polaris') {
    $colour=if ($Glass) {'faces=329224 glass=1 paint=1'} else {'faces=322952 glass=0 paint=0'}
    $required[0]='GEOMETRY fixed=\d+ train=0 batches=\d+ walkable=12\b'
    $required=@("STOCK unit=3091 groups=27 $colour\b")+$required
} else {
    $required[0]='GEOMETRY fixed=\d+ train=1176 batches=\d+ walkable=12\b'
}
$views=if ($Coil) {4} else {3}
if ($Coil -and $record -notmatch 'COIL active bones=47 clips=15\b') {
    throw 'The approved 47-bone Classic Coil character did not load.'
}
foreach ($j in 0,1) {
    $source=if ($j -eq 0) {0} else {5}
    $end=5-$source
    $cash=10-2*$j
    $stage=2*$j+1
    if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
    $required+="BOARD start=$source target=$end money=$cash\b"
    $required+="INTERLOCK moving=1 cameras=$views step=$stage\b"
    if ($Mode -eq 'Smoke') {
        $required+="SKIP stop=$end arrivals=$((1+$j)*5)\b"
    } else {
        for ($i=1; $i -le 5; $i++) {
            $stop=$source+(1-2*$j)*$i
            $arrival=5*$j+$i
            $required+="OPEN stop=$stop arrivals=$arrival z_cm=-?\d+\.\d+ speed=0\.000\b"
        }
    }
    if ($Coil) { $required+='UNSEAT restored=1\b' }
    $required+="EXIT stop=$end money=$cash at="
}
$required+="PASS mode=$kind stops=6 arrivals=10 paid=4 restored=1 seconds=\d+\.\d+\b"
if ($events.Count -ne $required.Count) {
    throw "Wrong event count. Expected $($required.Count), got $($events.Count). See $LogPath"
}
for ($i=0; $i -lt $required.Count; ++$i) {
    $pattern='^EBM_R48_'+$required[$i]
    if ($events[$i].Value -cnotmatch $pattern) {
        throw "Failed R48 event $i. Expected $pattern. See $LogPath"
    }
}
Write-Host "R48 $Mode log sequence matches all $($events.Count) expected events."
