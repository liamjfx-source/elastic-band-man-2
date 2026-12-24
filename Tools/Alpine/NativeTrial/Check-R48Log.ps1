# Validate only the scripted trial's own UE log. Test fixtures never count as
# native evidence. Invoke after a successful Win64 build and zero process exit.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$LogPath,
    [Parameter(Mandatory=$true)][ValidateSet('Smoke','RoundTrip','Matrix')][string]$Mode,
    [ValidateSet('Light','Polaris')][string]$Stock='Light',
    [ValidateSet('Aisle','Original')][string]$Cabin='Aisle',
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
$events=[regex]::Matches($record,'EBM_R48_(?:READY|CABIN|STOCK|SEAT|UNSEAT|GROUND|GEOMETRY|INTERLOCK|BOARD|OPEN|EXIT|SKIP|PASS|REFUND|HOLD|PAIR|EARLY|MATRIX_PASS)\b[^\r\n]*')
$required=@(
    'GEOMETRY fixed=\d+ train=\d+ batches=\d+ walkable=12\b',
    'GROUND vertices=249966 faces=498922\b',
    'READY stops=6 length_m=9393\.29 trial=1\b'
)
if ($Stock -eq 'Polaris') {
    $colour=if ($Glass) {'faces=329224 glass=1 paint=1'} else {'faces=322952 glass=0 paint=0'}
    $required[0]='GEOMETRY fixed=\d+ train=0 batches=\d+ walkable=12\b'
    $count=if ($Cabin -eq 'Original') {6} else {8}
    $required=@("CABIN setup=$Cabin lights=$count intervals=5\b","STOCK unit=3091 groups=27 $colour\b")+$required
} else {
    $required[0]='GEOMETRY fixed=\d+ train=1176 batches=\d+ walkable=12\b'
}
$views=if ($Coil) {4} else {3}
if ($Coil -and $record -notmatch 'COIL active bones=47 clips=15\b') {
    throw 'The approved 47-bone Classic Coil character did not load.'
}
if ($Mode -eq 'Matrix') {
    # Validate the complete ordered proof, not just the final summary.
    $tour=@(0,2,0,3,0,4,0,5,0,1,3,1,4,1,5,1,2,4,2,5,2,3,5,3,4,5,4,3,2,1,0)
    $previous=0
    $skips=[regex]::Matches($record,'EBM_R48_SKIP stop=\d arrivals=(\d+)')
    foreach ($s in $skips) {
        $arrival=[long]$s.Groups[1].Value
        if ($arrival -le $previous) { throw 'Arrival counters did not advance.' }
        $previous=$arrival
    }
    for ($j=-1; $j -le 31; $j++) {
        $extra=''
        $via=$true
        if ($j -eq -1) {
            $source=0
            $dest=5
            $end=0
            $cash=62
            $refund=64
            $via=$false
            $extra='REFUND balance=64\b'
        } elseif ($j -eq 30) {
            $source=0
            $dest=5
            $end=1
            $cash=2
            $refund=2
            $via=$false
            $extra='EARLY stop=1 ticket=5 balance=2\b'
        } elseif ($j -eq 31) {
            $source=1
            $dest=0
            $end=0
            $cash=0
            $refund=0
        } else {
            $source=$tour[$j]
            $dest=$tour[$j+1]
            $end=$dest
            $cash=62-2*$j
            $refund=$cash
            $extra="PAIR ordinal=$($j+1) from=$source to=$dest balance=$cash\b"
        }
        if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
        $required+="BOARD start=$source target=$dest money=$cash\b"
        if ($via) { $required+="SKIP stop=$end arrivals=\d+\b" }
        if ($j -eq 0) { $required+='HOLD stop=2 blocked=1 held=1 released=1\b' }
        if ($Coil) { $required+='UNSEAT restored=1\b' }
        $required+="EXIT stop=$end money=$refund at="
        if ($extra) { $required+=$extra }
    }
    $required+='MATRIX_PASS pairs=30 refund=1 blocked=1 early=1 denied=1 paid=64 balance=0 restored=1 seconds=\d+\.\d+\b'
} else {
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
}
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
