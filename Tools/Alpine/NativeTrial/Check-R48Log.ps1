# Validate only the scripted trial's own UE log. Test fixtures never count as
# native evidence. Invoke after a successful Win64 build and zero process exit.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$LogPath,
    [Parameter(Mandatory=$true)][ValidateSet('ConnectionTest','ConnectionExit','ConnectionLoop','ConnectionMap','Smoke','RoundTrip','Timetable','Controls','Matrix','Views','CabViews','RouteMap','Panorama','Platforms','Ramps','Film','Profile')][string]$Mode,
    [ValidateSet('Light','Polaris')][string]$Stock='Light',
    [ValidateSet('Aisle','Original')][string]$Cabin='Aisle',
    [ValidateSet('Original','PBR','Snow')][string]$Finish='Original',
    [string]$ViewFolder='',
    [ValidateSet('Walk','Direct')][string]$Approach='Walk',
    [double]$RouteCm=0,
    [int]$RoutePoints=0,
    [switch]$Glass,
    [switch]$Forest,
    [ValidateSet('Original','Train')][string]$Pose='Original',
    [switch]$Signals,
    [switch]$SeatScan,
    [switch]$WalkMap,
    [switch]$Coil
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$record=Get-Content -Raw -LiteralPath $LogPath
$ramps=$Mode -eq 'Ramps'
if ($WalkMap -and !$ramps) { throw 'WalkMap requires Ramps.' }
if ($ramps) { $Mode='Platforms' }
$cabStudy=$Mode -eq 'CabViews'
if ($cabStudy) {
    if ($SeatScan) { throw 'Use Views for the standard seat measurement.' }
    $Mode='Views'
    $Signals=$true
}
$loop=$Mode -eq 'ConnectionLoop'
$inspectGate=$Mode -eq 'ConnectionMap'
$walkExit=$Mode -eq 'ConnectionExit'
$link=$loop -or $inspectGate -or $walkExit -or $Mode -eq 'ConnectionTest'
if ($link) { $Mode='Smoke' }
$kind=if ($Mode -eq 'Smoke') {'skip'} elseif ($Mode -eq 'Timetable') {'timetable'} else {'accelerated'}
if (!$record -or $record -match 'EBM_R48_FAIL|Fatal error:|Assertion failed:|Ensure condition failed:') {
    throw "Native failure or no evidence. Keep the prior build. See $LogPath"
}
$events=[regex]::Matches($record,'EBM_R48_(?:PANORAMA|PAN_WALK|PAN_SHOT|PAN_PASS|ON_FOOT|RAMP_LAND|RAMP_BACK|RAMPS_PASS|CHART_PASS|CHART|PLATFORM|PLATFORMS_PASS|CROSS|BAY|OPTICS|REEL|FILM_PASS|SIGNALS|INPUT_PASS|INPUT|CONTINUE|READY|SURFACE|CABIN|STOCK|FOREST|REFLECT|SLOPE|INITIAL|GROUNDED|SEAT|UNSEAT|GROUND|GEOMETRY|INTERLOCK|BOARD|TIME|OPEN|EXIT|SKIP|CALL|PASS|REFUND|HOLD|PAIR|EARLY|MATRIX_PASS|RECOVER|PROTECTION|FOOT|FRAME|VIEWS_PASS|SAMPLE|PROFILE_PASS)\b[^\r\n]*')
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
if ($Forest) {
    if ($Stock -ne 'Polaris') { throw 'Unexpected forest on light stock' }
    $blend=if ($Glass) {1} else {0}
    $required=@($required[0..2])+@('FOREST instances=13313 variants=6 proxies=13313\b',
        "SLOPE blend=$blend vertices=249966 skylights=1 gain=142\b")+@($required[3..4])
}
if ($Finish -eq 'Snow') {
    if (!$Forest) { throw 'Snow requires Woodland.' }
    $required=@($required[0..3])+@('REFLECT lower=14,16,18 skylights=1\b')+@($required[4..6])
}
if ($Finish -ne 'Original') {
    if ($Stock -ne 'Polaris' -or !$Glass) { throw 'Missing full POLARIS materials.' }
    $required=@('SURFACE setup=PBR palette=63\b')+$required
}
$swaps=[regex]::Matches($record,'EBM_R48_CAB_SWAP\b[^\r\n]*')
if ($Signals) {
    if ($Stock -ne 'Polaris' -or $Finish -eq 'Original' -or !$Glass -or !$swaps.Count) {
        throw 'Cab signals require the active POLARIS materials.'
    }
    $required=@($required[0],'SIGNALS covers=1416 ends=2 active=2 palette=65\b')+
        @($required[1..($required.Count-1)])
    for ($n=0;$n -lt $swaps.Count;++$n) {
        $front=if ($loop) {($n%3)%2} else {$n%2}
        if ($swaps[$n].Value -cnotmatch "^EBM_R48_CAB_SWAP leading=$front trailing=$(1-$front) white=1 red=1 beams=2\b") {
            throw "Cab direction failure on change $n."
        }
    }
    $trainStarts=if ($loop) {3} else {1}
    if (($Mode -in @('Smoke','RoundTrip','Timetable','Controls') -and $swaps.Count -ne (3*$trainStarts)) -or
        ($Mode -eq 'Views' -and $swaps.Count -ne 2)) { throw 'Unexpected cab reversal count.' }
    Write-Host "Cab lamp direction changes including start $($swaps.Count)"
} elseif ($swaps.Count) { throw 'Unexpected cab lamp selection.' }
$fitted=[regex]::Matches($record,'EBM_R48_SEAT coil=1 attached=1 fitted=1\b')
if ($Pose -eq 'Train') {
    $seated=[regex]::Matches($record,'EBM_R48_SEAT coil=1 attached=1\b')
    if (!$Coil -or $Stock -ne 'Polaris' -or $fitted.Count -eq 0 -or $fitted.Count -ne $seated.Count) {
        throw 'Missing or mismatched fitted seat.'
    }
} elseif ($fitted.Count) { throw 'Unexpected train pose.' }
if ($SeatScan -and (!$Coil -or $Stock -ne 'Polaris' -or
    ($Mode -ne 'Views' -and ($Pose -ne 'Train' -or $Mode -ne 'Platforms')))) {
    throw 'SeatScan requires private POLARIS Views or fitted Platforms or Ramps.'
}
$views=if ($Coil) {5} else {4}
if ($Coil -and $record -notmatch 'COIL active bones=47 clips=15\b') {
    throw 'The approved 47-bone Classic Coil character did not load.'
}
if ($Coil) {
    if ($record -match 'EBM_WORLD_FALL\s+waiting') { throw 'Private entry hit the world fall guard.' }
    $required+='INITIAL stop=0 root_cm=280000 gap_cm=2\.15\b'
    $required+='GROUNDED stop=0 stable=3 platform=1 coil=1\b'
}
if ($Mode -eq 'Panorama') {
    if (!$Glass -or $Stock -ne 'Polaris' -or $Finish -eq 'Original' -or
        ($Signals -and $swaps.Count -ne 3) -or $record -match 'EBM_WORLD_FALL|TravelFailure:|LoadMapFailure') {
        throw 'Missing prepared panorama stock, unexpected cab direction or failed platform.'
    }
    $stems=@('01-A-Lower','02-A-Upper','03-B-Upper','04-B-Lower')
    $shots=[regex]::Matches($record,'EBM_R48_PAN_SHOT\b[^\r\n]*')
    if ($shots.Count -ne 4) { throw 'Missing a projected summit.' }
    for ($n=0; $n -lt 4; $n++) {
        $cash=if ($n -lt 2) {10} else {8}
        if ($n -eq 0 -or $n -eq 2) {
            if ($n -eq 2) {
                $required+='PAN_WALK stop=5 from=A via=gap to=B distance_cm=\d+\.\d{2} samples=\d+$'
                if ($record -cnotmatch 'EBM_R48_PAN_WALK [^\r\n]*distance_cm=(\d+\.\d{2}) samples=(\d+)\b' -or
                    [double]$Matches[1] -lt 944. -or [double]$Matches[1] -gt 1100. -or
                    [int]$Matches[2] -lt 10 -or [int]$Matches[2] -gt 100000) { throw 'Invalid summit walk.' }
            }
            if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
            $required+=if ($n -eq 0) {'BOARD start=0 target=5 money=10 car=A$'} else {'BOARD start=5 target=0 money=8 car=B$'}
        }
        $choice=@('section=0 car=A way=1 target=5 calls=2 distance=534000\.0$',
                  'section=1 car=A way=1 target=5 calls=3 distance=664000\.0$',
                  'section=1 car=B way=-1 target=0 calls=6 distance=689000\.0$',
                  'section=0 car=B way=-1 target=0 calls=7 distance=552000\.0$')[$n]
        $required+="PANORAMA mode=seek $choice"
        $required+="PAN_SHOT id=$($n+1) x=\d+\.\d{4} y=\d+\.\d{4} eye_cm=\d+\.\d{3} cash=$cash file=$($stems[$n])\.png$"
        if ($shots[$n].Value -cnotmatch ' x=(\d+\.\d{4}) y=(\d+\.\d{4}) eye_cm=(\d+\.\d{3}) ' -or
            [Math]::Abs([double]$Matches[1]-.5) -gt .02001 -or [double]$Matches[2] -lt .13 -or
            [double]$Matches[2] -gt .47 -or [double]$Matches[3] -gt 2.) { throw 'Invalid summit projection.' }
        $required+="PANORAMA mode=watch $choice"
        if ($n -eq 1 -or $n -eq 3) {
            $required+=if ($n -eq 1) {'SKIP stop=5 arrivals=5\b'} else {'SKIP stop=0 arrivals=10\b'}
            if ($Coil) { $required+='UNSEAT restored=1\b' }
            $required+=if ($n -eq 1) {'EXIT stop=5 money=10 at='} else {'EXIT stop=0 money=8 at='}
        }
    }
    $required+='PAN_PASS frames=4 panel=16 drag=4 live=4 arrivals=10 paid=4 money=8 restored=1$'
} elseif ($Mode -eq 'RouteMap') {
    $relief=[regex]::Matches($record,'EBM_R48_RELIEF\b[^\r\n]*')
    if ($relief.Count -ne 1 -or $relief[0].Value -cnotmatch '^EBM_R48_RELIEF pixels=1024 metres=5500 stops=6\b' -or
        $record -match 'EBM_R48_NO_RELIEF') { throw 'Missing operating surface on the map.' }
    $stems=@('01-Select','02-Climb','03-Return','04-Descent')
    $required+='CHART id=1 stop=0 chosen=5 buttons=16 cash=12 calls=0 at_cm=0\.00 file=01-Select\.png\b'
    if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
    $required+='BOARD start=0 target=5 money=10\b'
    $required+='CHART id=2 stop=2 chosen=5 buttons=1 cash=10 calls=2 at_cm=538942\.73 file=02-Climb\.png\b'
    $required+='SKIP stop=5 arrivals=5\b'
    if ($Coil) { $required+='UNSEAT restored=1\b' }
    $required+='EXIT stop=5 money=10 at='
    $required+='CHART id=3 stop=5 chosen=0 buttons=16 cash=10 calls=5 at_cm=939329\.30 file=03-Return\.png\b'
    if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
    $required+='BOARD start=5 target=0 money=8\b'
    $required+='CHART id=4 stop=2 chosen=0 buttons=1 cash=8 calls=8 at_cm=390300\.49 file=04-Descent\.png\b'
    if ($Coil) { $required+='UNSEAT restored=1\b' }
    $required+='EXIT stop=0 money=8 at='
    $required+='CHART_PASS frames=4 key=2 pad=2 panel=9 drag=1 blocked=2 arrivals=10 paid=4 money=8 restored=1\b'
    if ($Signals -and $swaps.Count -ne 3) { throw 'Unexpected lamp cycle in route test.' }
} elseif ($Mode -eq 'Platforms') {
    $stems=@()
    for ($s=0; $s -lt 6; $s++) {
        $number=('{0:D2}' -f ($s+1))
        $end=if ($s -eq 5) {0} else {5}
        $to=if ($s -eq 5) {0} else {$s+1}
        $calls=if ($s -eq 5) {10} else {$s+1}
        $closes=if ($s -in @(0,5)) {24} else {15}
        $cash=12-2*$s
        if ($ramps) {
            $stems+="$number-Landing"
            $required+="RAMP_LAND stop=$s terrain=1 board=0 money=$cash guide_cm=\d+\.\d{2} distance_cm=\d+\.\d{2} file=$number-Landing\.png\b"
            if ($WalkMap) {
                $stems+="$number-Walk"
                $required+="ON_FOOT stop=$s nearest=$s guide_cm=\d+\.\d{2} pin_cm=\d+\.\d{3} turn_deg=\d+\.\d{3} buttons=1 cash=$cash file=$number-Walk\.png$"
            }
            $required+="RAMP_BACK stop=$s deck=1 from=A to=A money=$cash distance_cm=\d+\.\d{2} samples=\d+ error_cm=\d+\.\d{2}\b"
        }
        $stems+=@("$number-Door","$number-Board")
        $required+="PLATFORM stop=$s at=A end=$end closes=$closes money=$cash small=1 file=$number-Door\.png\b"
        $required+="PLATFORM stop=$s at=gap end=$end closes=$closes money=$cash small=1 file=$number-Board\.png\b"
        $required+="CROSS stop=$s from=A via=gap to=B accepted=0 distance_cm=\d+\.\d{2} samples=\d+\b"
        $cash-=2
        if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
        $required+="BOARD start=$s target=$to money=$cash car=B\b"
        if ($SeatScan) {
            $measure='aisle_cm=-?\d+\.\d{2} window_cm=-?\d+\.\d{2} cushion_cm=-?\d+\.\d{2} top_cm=\d+\.\d{2} car=B$'
            $required+="FOOT id=$(2*$s+1) $measure"
        }
        $required+="SKIP stop=$to arrivals=$calls\b"
        if ($SeatScan) { $required+="FOOT id=$(2*$s+2) $measure" }
        if ($Coil) { $required+='UNSEAT restored=1\b' }
        $required+="EXIT stop=$to money=$cash at="
        $required+="BAY stop=$to car=B camera=1 exit=B via=gap to=A distance_cm=\d+\.\d{2} samples=\d+\b"
    }
    if ($ramps) {
        $frames=if ($WalkMap) {24} else {18}
        $required+="RAMPS_PASS stations=6 walks=12 frames=$frames arrivals=10 paid=12 money=0 restored=1\b"
    } else {
        $required+='PLATFORMS_PASS stations=6 walks=6 frames=12 arrivals=10 paid=12 money=0 restored=1\b'
    }
} elseif ($Mode -eq 'Film') {
    if (!$Forest -or !$Glass -or $Finish -eq 'Original') { throw 'Missing Film rendering prerequisites.' }
    if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
    $required+='BOARD start=0 target=5 money=10\b'
    $scenes=@('Bridge','Gallery','Passenger','Forest','Ridge','Summit')
    $positions=@(155014.499,296015.773,324542.043,332437.707,802560.813,942562.224)
    $ends=@(157030.865,298032.139,326558.408,334454.072,804577.179,942594.231)
    $cameras=@(2,3,1,2,0,2)
    if ($Signals) { $cameras[1]=5 }
    if ($Coil) { $cameras[2]=4 }
    $stops=@(0,1,1,1,4,5)
    $firstCut=$required.Count
    for ($i=0;$i -lt 6;$i++) {
        $required+="REEL shot=$($i+1) scene=$($scenes[$i]) camera=$($cameras[$i]) count=96 start_cm=\d+\.\d{2} end_cm=\d+\.\d{2} station=$($stops[$i])\b"
    }
    if ($Coil) { $required+='UNSEAT restored=1\b' }
    $required+='EXIT stop=5 money=10 at='
    $required+='FILM_PASS shots=6 frames=576 fps=24 calls=5 paid=2 restored=1\b'
} elseif ($Mode -eq 'Controls') {
    # Per step compare dispatch, actual platform, destination, purse,
    # arrival count, paid continuation, camera and hidden state, in order.
    $expected=@(
        'key,0,1,4,0','pad,0,5,4,0','panel,0,5,4,0','panel,0,1,4,0',
        'key,0,1,4,0','key,-1,1,2,0','pad,0,5,4,0','key,0,1,4,0',
        'panel,0,5,4,0','pad,0,5,4,0','panel,-1,5,2,0','key,-1,5,2,0',
        'pad,-1,5,2,0','key,-1,5,2,0','pad,-1,5,2,0','clock,-1,5,2,0',
        'key,-1,5,2,0','key,-1,5,2,1','panel,-1,5,2,2',
        'key,5,0,2,5','key,5,1,2,5','key,5,0,2,5',
        'pad,5,0,2,5','pad,-1,0,0,5','pad,-1,0,0,6','panel,4,0,0,6',
        'key,4,1,0,6','pad,4,0,0,6','key,4,0,0,6','panel,-1,0,0,6',
        'key,4,0,0,6','key,-1,0,0,6','pad,0,4,0,10','key,0,4,0,10','key,0,4,0,10')
    $start=@{6=0;11=0;24=5;30=4;32=4}
    for ($n=1;$n -le 35;++$n) {
        $source,$where,$chosen,$cash,$calls=$expected[$n-1].Split(',')
        $credit=if ($n -ge 26 -and $n -le 32) {4} else {-1}
        $view=if ($n -eq 12) {1} elseif ($n -ge 13 -and $n -le 19) {2} else {0}
        $hidden=if ($n -eq 14) {1} else {0}
        if ($start.ContainsKey($n)) {
            if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
            $required+="BOARD start=$($start[$n]) target=$chosen money=$cash\b"
        }
        if ($n -in @(18,19,25)) {
            $station=if ($n -eq 25) {4} else {$n-17}
            $required+="CALL stop=$station target=$chosen arrivals=$calls door=1\.00 speed=0\.00\b"
        }
        if ($n -in @(7,20,26,31,33)) {
            if ($n -in @(20,33)) { $required+="SKIP stop=$where arrivals=$calls\b" }
            if ($Coil) { $required+='UNSEAT restored=1\b' }
            if ($n -in @(26,31)) { $required+='CONTINUE held=4 cash=0\b' }
            $required+="EXIT stop=$where money=$cash at="
        }
        if ($n -eq 35) { $required+='RECOVER stop=0 money=0\b' }
        $required+="INPUT step=$n via=$source platform=$where selected=$chosen cash=$cash calls=$calls credit=$credit view=$view hidden=$hidden\b"
    }
    $required+='INPUT_PASS keys=17 pad=10 panel=7 clock=1 calls=10 paid=4 money=0 restored=1 seconds=\d+\.\d+\b'
} elseif ($Mode -eq 'Profile') {
    $stems=@('01-Bridge','02-Tunnel','03-Spruce','04-Woodland','05-Side','06-Ridge')
    $camera=@(2,3,1,2,2,0)
    $starts=@(0,1,1,1,3,4)
    $locations=@('1590\.90','3000\.91','3286\.17','3365\.13','6997\.64','8066\.36')
    if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
    $required+='BOARD start=0 target=5 money=10\b'
    $firstWindow=$required.Count
    for ($j=0; $j -lt $stems.Count; $j++) {
        $required+="SAMPLE id=$($j+1) stop=$($starts[$j]) view=$($camera[$j]) count=\d+ game=8\.000 metres=40\.752 at=$($locations[$j]) file=$($stems[$j])\.png\b"
    }
    if ($Coil) { $required+='UNSEAT restored=1\b' }
    $required+='EXIT stop=5 money=10 at='
    $required+='PROFILE_PASS windows=6 arrivals=5 paid=2 restored=1\b'
} elseif ($Mode -eq 'Views') {
    $stems=@('01-Zermatt','02-Aisle','03-Seat','04-Findelbach','05-Cover',
             '06-Riffelalp','07-Riffelberg','08-Rotenboden','09-Ascent','10-Gornergrat')
    $stations=@(0,0,0,1,1,2,3,4,4,5)
    $angles=@(-1,3,1,0,3,1,2,2,0,-1)
    if ($Coil) { $angles[2]=4 }
    if ($cabStudy) {
        $stems=@('01-Lower','02-Lead','03-Rear','04-Glass','05-Headlights',
                 '06-Alpine','07-Approach','08-Reversed','09-Downhill','10-Upper')
        $stations=@(0,0,0,0,1,2,3,5,5,5)
        $angles=@(-1,6,7,5,5,5,6,6,7,-1)
    }
    for ($j=0; $j -lt 10; $j++) {
        if ($j -eq 1) {
            if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
            $required+='BOARD start=0 target=5 money=10\b'
        }
        if ($j -eq 9) {
            if ($Coil) { $required+='UNSEAT restored=1\b' }
            $required+='EXIT stop=5 money=10 at='
        }
        if ($SeatScan -and $j -ge 1 -and $j -le 8) {
            $required+="FOOT id=$($j+1) aisle_cm=-?\d+\.\d{2} window_cm=-?\d+\.\d{2} cushion_cm=-?\d+\.\d{2} top_cm=\d+\.\d{2}\b"
        }
        $moving=if ($j -eq 4 -or ($j -eq 8 -and !$cabStudy)) {1} else {0}
        if ($cabStudy -and $j -eq 7 -and
            ($swaps[1].Index -le $events[$required.Count-1].Index -or
             $swaps[1].Index -ge $events[$required.Count].Index)) {
            throw 'Cab lamps must reverse on arrival at Gornergrat.'
        }
        if ($cabStudy -and $j -in @(3,4,5)) {
            if ($j -eq 4) {
                $required+='OPTICS id=5 weight=1\.000 ev=-0\.700 bloom=0\.120 contrast=1\.095\b'
            } else { $required+="OPTICS id=$($j+1) weight=0\.000\b" }
        }
        $required+="FRAME id=$($j+1) stop=$($stations[$j]) view=$($angles[$j]) moving=$moving file=$($stems[$j])\.png\b"
    }
    $required+='VIEWS_PASS frames=10 arrivals=5 paid=2 restored=1 seconds=\d+\.\d+\b'
} elseif ($Mode -eq 'Matrix') {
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
    $required+='RECOVER stop=0 money=0\b'
    $required+='PROTECTION brake=1 held=10 returned=1 restarted=1 balance=0\b'
    $required+='MATRIX_PASS pairs=30 refund=1 blocked=1 early=1 denied=1 paid=64 balance=0 restored=1 seconds=\d+\.\d+\b'
} else {
    $startup=$required
    $required=@()
    $cycles=if ($loop) {3} else {1}
    for ($cycle=0;$cycle -lt $cycles;$cycle++) {
        $required+=$startup
        foreach ($j in 0,1) {
            $source=if ($j -eq 0) {0} else {5}
            $end=5-$source
            $cash=10-2*$j-4*$cycle
            $stage=2*$j+1
            if ($Coil) { $required+='SEAT coil=1 attached=1\b' }
            $required+="BOARD start=$source target=$end money=$cash\b"
            $required+="INTERLOCK moving=1 cameras=$views step=$stage\b"
            if ($Mode -eq 'Smoke') {
                $required+="SKIP stop=$end arrivals=$((1+$j)*5+20*$cycle)\b"
            } else {
                for ($i=1; $i -le 5; $i++) {
                    $stop=$source+(1-2*$j)*$i
                    $arrival=5*$j+$i
                    if ($Mode -eq 'Timetable') {
                        $required+="TIME id=$arrival stop=$stop game=\d+\.\d{3} wall=\d+\.\d{3} frames=\d+ peak=\d+\.\d{3}\b"
                    }
                    $required+="OPEN stop=$stop arrivals=$arrival z_cm=-?\d+\.\d+ speed=0\.000\b"
                }
            }
            if ($Coil) { $required+='UNSEAT restored=1\b' }
            $required+="EXIT stop=$end money=$cash at="
        }
        $required+="PASS mode=$kind stops=6 arrivals=10 paid=4 restored=1 seconds=\d+\.\d+\b"
        if ($cycle -eq 0) { $blockSize=$required.Count }
    }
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
if ($ramps) {
    $clear=if ($Finish -eq 'Original') {0} else {1}
    $entrance=[regex]::Matches($record,'EBM_R48_ENTRANCE\b[^\r\n]+')
    if ($entrance.Count -ne 1 -or
        $entrance[0].Index -gt [regex]::Match($record,'EBM_R48_GEOMETRY\b').Index -or
        $entrance[0].Value -cnotmatch "^EBM_R48_ENTRANCE stations=6 signs=12 panes=20 clear=$clear pieces=286\b") {
        throw 'Missing ramp fixtures or unexpected glazing.'
    }
    $trackEnds=[regex]::Matches($record,'EBM_R48_TERMINI\b[^\r\n]*')
    if ($trackEnds.Count -ne 1 -or $trackEnds[0].Index -gt $entrance[0].Index -or
        $trackEnds[0].Value -cnotmatch '^EBM_R48_TERMINI stops=2 shoes=4 lamps=4 clamps=4 pieces=107\s*$') {
        throw 'Expected both complete buffer stops before the entrance receipt.'
    }
    if ($WalkMap) {
        $relief=[regex]::Matches($record,'EBM_R48_RELIEF\b[^\r\n]*')
        $marks=[regex]::Matches($record,'EBM_R48_ON_FOOT\b[^\r\n]*')
        if ($relief.Count -ne 1 -or $relief[0].Value -cnotmatch '^EBM_R48_RELIEF pixels=1024 metres=5500 stops=6\b' -or
            $record -match 'EBM_R48_NO_RELIEF' -or $marks.Count -ne 6 -or $relief[0].Index -gt $marks[0].Index) {
            throw 'Missing operating surface or pedestrian charts.'
        }
    }
    $outward=[regex]::Matches($record,'EBM_R48_RAMP_LAND\b[^\r\n]+')
    $returns=[regex]::Matches($record,'EBM_R48_RAMP_BACK\b[^\r\n]+')
    if ($outward.Count -ne 6 -or $returns.Count -ne 6 -or $record -match 'EBM_WORLD_FALL|TravelFailure:|LoadMapFailure') {
        throw 'Failed ramp traversal.'
    }
    $travelled=0.
    for ($i=0;$i -lt 6;$i++) {
        if ($outward[$i].Value -cnotmatch 'guide_cm=(\d+\.\d{2}) distance_cm=(\d+\.\d{2}) ' -or
            [double]$Matches[1] -lt 1680. -or [double]$Matches[1] -gt 1720. -or
            [double]$Matches[2] -lt 2390. -or [double]$Matches[2] -gt 2510.) {
            throw "Unexpected walk to terrain at $i."
        }
        $descent=[double]$Matches[2]
        if ($WalkMap) {
            $metresToDeck=[double]$Matches[1]/100.
            if ($marks[$i].Value -cnotmatch 'guide_cm=(\d+\.\d{2}) pin_cm=(\d+\.\d{3}) turn_deg=(\d+\.\d{3}) ' -or
                [double]$Matches[1] -lt 1680. -or [double]$Matches[1] -gt 1720. -or
                [Math]::Abs([double]$Matches[1]/100. - $metresToDeck) -gt .0201 -or
                [double]$Matches[2] -gt 2. -or [double]$Matches[3] -gt .5) {
                throw "Unexpected pedestrian marker at $i."
            }
        }
        if ($returns[$i].Value -cnotmatch 'distance_cm=(\d+\.\d{2}) samples=(\d+) error_cm=(\d+\.\d{2})$' -or
            [double]$Matches[1] -lt 4780. -or [double]$Matches[1] -gt 5020. -or
            [Math]::Abs([double]$Matches[1]/2. - $descent) -gt 60. -or
            [int]$Matches[2] -lt 30 -or [int]$Matches[2] -gt 100000 -or [double]$Matches[3] -gt 9.) {
            throw "Unexpected return to the platform at $i."
        }
        $travelled+=[double]$Matches[1]
    }
    Write-Host "Six ramp returns, horizontal travel $travelled cm. Check terrain and guide at each landing."
}
if ($Mode -eq 'Platforms') {
    $distances=0.
    $crossings=[regex]::Matches($record,'EBM_R48_CROSS\b[^\r\n]+')
    $reverses=[regex]::Matches($record,'EBM_R48_BAY\b[^\r\n]+')
    if ($crossings.Count -ne 6 -or $reverses.Count -ne 6) { throw 'Missing a station crossing.' }
    $fromB=0.
    foreach ($walk in $reverses) {
        if ($walk.Value -cnotmatch 'distance_cm=([0-9]+\.[0-9]{2}) samples=(\d+)$' -or
            [double]$Matches[1] -lt 944 -or [double]$Matches[1] -gt 1100 -or
            [int]$Matches[2] -lt 10 -or [int]$Matches[2] -gt 100000) {
            throw 'Invalid exit from coach B.'
        }
        $fromB+=[double]$Matches[1]
    }
    Write-Host "All six coach B exits and return walks, total horizontal travel $fromB cm"
    foreach ($walk in $crossings) {
        if ($walk.Value -cnotmatch 'distance_cm=([0-9]+\.[0-9]{2}) samples=(\d+)\b' -or
            [double]$Matches[1] -lt 944 -or [double]$Matches[1] -gt 1100 -or
            [int]$Matches[2] -lt 10) { throw 'Unexpected walk distance or step count.' }
        $distances+=[double]$Matches[1]
    }
    if ($Signals -and ($swaps.Count -ne 3 -or
        $swaps[1].Index -lt $crossings[4].Index -or $swaps[1].Index -gt $crossings[5].Index -or
        $swaps[2].Index -lt $crossings[5].Index)) { throw 'Expected both terminal reversals.' }
    Write-Host "All six platform crossings, total horizontal travel $distances cm"
}
if ($Mode -eq 'Film') {
    for ($i=0;$i -lt 6;$i++) {
        $event=$events[$firstCut+$i].Value
        if ($event -cnotmatch 'start_cm=([0-9.]+) end_cm=([0-9.]+)' -or
            [Math]::Abs([double]$Matches[1]-$positions[$i]) -gt .01 -or
            [Math]::Abs([double]$Matches[2]-$ends[$i]) -gt .01) {
            throw "Unexpected train position in shot $($i+1)."
        }
    }
    if ($Signals -and ($swaps.Count -ne 2 -or $swaps[1].Index -lt $events[$firstCut+4].Index -or
        $swaps[1].Index -gt $events[$firstCut+5].Index)) { throw 'Expected summit reversal during the last clip.' }
    if (!$ViewFolder -or !(Test-Path -LiteralPath $ViewFolder -PathType Container) -or
        !(Test-Path -LiteralPath (Join-Path $ViewFolder 'Journey.csv') -PathType Leaf) -or
        @(Get-ChildItem -LiteralPath $ViewFolder -File -Filter '*.png' -Force).Count -ne 576) {
        throw 'Missing footage or telemetry.'
    }
    Write-Host 'All six shots found. Verify 576 frames and per-frame door and train movement before encoding.'
}
$travel=[regex]::Matches($record,'EBM_R48_LINK [^\r\n]*')
if ($loop) {
    if (!$Coil -or $Stock -ne 'Polaris' -or $Approach -ne 'Direct' -or $travel.Count -ne 14 -or
        $RouteCm -lt 1000 -or $RouteCm -gt 24000 -or $record -match 'EBM_WORLD_FALL|TravelFailure:|LoadMapFailure' -or
        [regex]::Matches($record,'COIL active bones=47 clips=15\b').Count -lt 7 -or
        $travel[0].Value -cnotmatch '^EBM_R48_LINK LAND gate=hire returns=0 money=12 grounded=1\b' -or
        $travel[13].Value -cnotmatch '^EBM_R48_LINK COMPLETE gate=hire returns=3 money=0 home=1 walked_cm=0\.00 calls=50\b') {
        throw 'Incomplete three-visit connection.'
    }
    $previous=0.
    $cruise=939329.30/1844.
    for ($j=0;$j -lt 3;$j++) {
        $idx=1+4*$j
        $visit=$j+1
        $before=12-4*$j
        $after=$before-4
        $called=if ($j) {20*$j-10} else {0}
        $lastCall=20*$j+10
        $small=$j%2
        if ($travel[$idx].Value -cnotmatch "^EBM_R48_LINK DEPART gate=hire money=$before next=(\d+\.\d{3})\b") {
            throw "Missing departure $visit."
        }
        $next=[double]$Matches[1]
        if ($travel[$idx+1].Value -cnotmatch "^EBM_R48_LINK ARRIVE stop=0 money=$before visit=$visit away=(\d+\.\d{3}) calls=$called cm=(\d+\.\d{2}) speed=(\d+\.\d{3}) small=$small\b") {
            throw "Bad arrival $visit."
        }
        $away=[double]$Matches[1]
        $cm=[double]$Matches[2]
        $speed=[double]$Matches[3]
        if ($j -eq 0) {
            if ($cm -ne 0. -or $away -ne 0. -or $speed -ne 0. -or $next -ne 0.) {
                throw 'Wrong initial service.'
            }
        } else {
            # Independent reconstruction from the previous remaining dwell
            # and active village time. Allow for rounded log fields.
            $time=$away-$previous-1.6
            $u=$time/12.
            $position=if ($time -ge 12.) { $cruise*($time-6.) } else { 12.*$cruise*$u*$u*$u*(1.-.5*$u) }
            $velocity=if ($time -ge 12.) { $cruise } else { $cruise*$u*$u*(3.-2.*$u) }
            if ($away -lt 30. -or $away -gt 45. -or $time -le 0. -or $cm -le 0. -or $speed -le 0. -or
                [Math]::Abs($cm-$position) -gt .30 -or [Math]::Abs($speed-$velocity) -gt .04 -or
                [Math]::Abs($next-($previous+3984.-$away)) -gt .002) {
                throw "Service clock or position reset at visit $visit."
            }
        }
        if ($travel[$idx+2].Value -cnotmatch "^EBM_R48_LINK BACK gate=hire money=$after calls=$lastCall remaining=(\d+\.\d{6}) small=$(1-$small)\b") {
            throw "Missing return $visit."
        }
        $previous=[double]$Matches[1]
        $startEvent=$j*$blockSize
        $lastEvent=$startEvent+$blockSize-1
        if ($previous -le 0. -or $previous -gt 24. -or
            $travel[$idx+3].Value -cnotmatch "^EBM_R48_LINK LAND gate=hire returns=$visit money=$after grounded=1\b" -or
            $events[$startEvent].Index -le $travel[$idx+1].Index -or $events[$lastEvent].Index -ge $travel[$idx+2].Index -or
            ($Signals -and ($swaps[3*$j].Index -le $travel[$idx+1].Index -or
                            $swaps[3*$j+2].Index -ge $travel[$idx+2].Index))) {
            throw "Transfers or events out of sequence at visit $visit."
        }
    }
    Write-Host 'Three High Ridge returns PASS. Six paid legs, 50 calls including 20 while waiting, GBP 0.'
} elseif ($link) {
    if (!$Coil -or $Stock -ne 'Polaris' -or $travel.Count -ne 6 -or
        $RouteCm -lt 1000 -or $RouteCm -gt 24000 -or $record -match 'EBM_WORLD_FALL|TravelFailure:|LoadMapFailure' -or
        [regex]::Matches($record,'COIL active bones=47 clips=15\b').Count -lt 3) {
        throw 'Incomplete or failed connection.'
    }
    $gate=if ($Approach -eq 'Direct') {'hire'} else {'outside'}
    $steps=@('LAND gate=hire returns=0 money=12 grounded=1\b',
        "DEPART gate=$gate money=12\b",'ARRIVE stop=0 money=12\b',"BACK gate=$gate money=8\b",
        "LAND gate=$gate returns=1 money=8 grounded=1\b",
        "COMPLETE gate=$gate returns=1 money=8 home=1 walked_cm=(\d+\.\d{2})\b")
    for ($k=0;$k -lt 6;$k++) {
        if ($travel[$k].Value -cnotmatch ('^EBM_R48_LINK '+$steps[$k])) {
            throw "Invalid connection stage $k."
        }
    }
    $walked=[double]$Matches[1]
    if (($Approach -eq 'Direct' -and $walked -ne 0.) -or
        ($Approach -eq 'Walk' -and ($walked -lt 1.55*$RouteCm -or $walked -gt 2.55*$RouteCm)) -or
        $travel[2].Index -gt $events[0].Index -or $travel[3].Index -lt $events[$events.Count-1].Index) {
        throw 'Invalid walking distance or train sequence.'
    }
    Write-Host "High Ridge return PASS. Gate $gate. Walking cm $walked. Trial pounds 8."
} elseif ($travel.Count) { throw 'Unexpected connection travel.' }
$cards=[regex]::Matches($record,'EBM_R48_CARD\b[^\r\n]*')
if ($walkExit) {
    $pointer=if ($Approach -eq 'Direct') {'mouse'} else {'touch'}
    if ($cards.Count -ne 1 -or $cards[0].Index -le $travel[0].Index -or $cards[0].Index -ge $travel[1].Index -or
        $cards[0].Value -cne "EBM_R48_CARD gate=$gate sample=$pointer drag=0 transfer=1 money=12") {
        throw 'Missing or invalid release on the High Ridge card.'
    }
} elseif ($cards.Count) { throw 'Unexpected scripted gate tap.' }
$landings=[regex]::Matches($record,'EBM_R48_EXIT_LAND\b[^\r\n]*')
if ($walkExit) {
    if ($landings.Count -ne 1 -or $landings[0].Index -le $events[$events.Count-1].Index -or
        $landings[0].Index -ge $travel[3].Index -or
        $landings[0].Value -cnotmatch '^EBM_R48_EXIT_LAND stop=0 terrain=1 blocked=1 board=0 money=8 distance_cm=(\d+\.\d{2}) samples=(\d+) error_cm=(\d+\.\d{2})$' -or
        [double]$Matches[1] -lt 2390. -or [double]$Matches[1] -gt 2510. -or
        [int]$Matches[2] -lt 12 -or [int]$Matches[2] -gt 100000 -or [double]$Matches[3] -gt 9.) {
        throw 'Invalid Zermatt ramp transfer.'
    }
    Write-Host "Exit via Zermatt landing PASS. Walked $($Matches[1]) cm from A before return."
} elseif ($landings.Count) { throw 'Unexpected ramp transfer.' }
$gateEvents=[regex]::Matches($record,'EBM_R48_GATE(?:_PASS)?\b[^\r\n]*')
if ($inspectGate) {
    if ($Approach -ne 'Direct' -or $gateEvents.Count -ne 4 -or $RoutePoints -lt 5 -or $RoutePoints -gt 1024 -or
        $gateEvents[0].Index -le $travel[0].Index -or $gateEvents[3].Index -ge $travel[1].Index -or
        $gateEvents[3].Value -cnotmatch '^EBM_R48_GATE_PASS frames=3 key=2 pad=1 bare=1 blocked=1 moved=0 money=12 closed=1\b') {
        throw 'Missing or misplaced atlas inspection.'
    }
    $stems=@('01-World','02-Entrances','03-OuterPin')
    $views=@('world','gates','outer')
    $focus=0.
    for ($j=0;$j -lt $stems.Count;$j++) {
        $pin=if ($j -eq 2) {1} else {0}
        if ($gateEvents[$j].Value -cnotmatch "^EBM_R48_GATE frame=$($j+1) view=$($views[$j]) points=$RoutePoints zoom=(\d+\.\d{4}) pin=$pin money=12 file=$($stems[$j])\.png\b") {
            throw "Wrong atlas evidence $j."
        }
        $zoom=[double]$Matches[1]
        if (($j -eq 0 -and $zoom -ne 1.) -or ($j -eq 1 -and ($zoom -le 1. -or $zoom -gt 45.)) -or
            ($j -eq 2 -and $zoom -ne $focus)) { throw 'Incorrect atlas focus.' }
        $focus=$zoom
    }
} elseif ($gateEvents.Count) { throw 'Unexpected village atlas evidence.' }
if ($Mode -eq 'Timetable') {
    $due=@(350.950,842.268,1349.780,1661.334,1980.000,303.666,615.220,1122.732,1614.050,1980.000)
    $records=@($events | Where-Object { $_.Value.StartsWith('EBM_R48_TIME ') })
    if ($records.Count -ne 10) { throw 'Expected ten timed arrivals.' }
    for ($j=0;$j -lt 10;$j++) {
        if ($j % 5 -eq 0) { $prior=0; $priorWall=0. }
        $data=$records[$j].Value
        if ($data -cnotmatch ' game=([\d.]+) wall=([\d.]+) frames=(\d+) peak=([\d.]+)\b') {
            throw 'Missing timetable numbers.'
        }
        $game=[double]$Matches[1]
        $wall=[double]$Matches[2]
        $frames=[long]$Matches[3]
        $peak=[double]$Matches[4]
        if ($game -lt $due[$j]-.003 -or $game -gt $due[$j]+.505 -or
            [Math]::Abs($wall-$game) -gt (2.01+.025*$game) -or $wall -le $priorWall -or
            $frames -le $prior -or $frames -lt 2.*$game -or [Math]::Abs($peak-509.398) -gt .01) {
            throw "Timetable mismatch at call $($j+1). Keep the original receipt."
        }
        $prior=$frames
        $priorWall=$wall
        Write-Host $data
    }
    if ($events[-1].Value -cnotmatch 'seconds=(\d+\.\d+)\b' -or
        [double]$Matches[1] -lt 4007.99 -or [double]$Matches[1] -gt 4015.) {
        throw 'Unexpected return time.'
    }
}
if ($inspectGate -or $Mode -in @('Profile','Views','RouteMap','Panorama','Platforms')) {
    if (!$ViewFolder -or !(Test-Path -LiteralPath $ViewFolder -PathType Container)) {
        throw 'Views requires the fresh game screenshot folder.'
    }
    $items=@(Get-ChildItem -LiteralPath $ViewFolder -File -Filter '*.png' -Force)
    if ($items.Count -ne $stems.Count) {
        if ($inspectGate) { throw 'Expected world, railway entrances and outside pin.' }
        if ($Mode -eq 'Panorama') { throw 'Expected four Matterhorn views.' }
        if ($Mode -eq 'RouteMap') { throw 'Expected both platforms and two moving maps.' }
        if ($WalkMap) { throw 'Expected six landings, six maps and twelve platform images.' }
        if ($ramps) { throw 'Expected landing and two platform images at each station.' }
        if ($Mode -eq 'Platforms') { throw 'Expected two player views per station.' }
        if ($Mode -eq 'Views') { throw 'Expected exactly ten game screenshots.' }
        throw 'Expected exactly six profile screenshots.'
    }
    $hashes=@{}
    $dimensions=''
    foreach ($stem in $stems) {
        $path=Join-Path $ViewFolder "$stem.png"
        $f=Get-Item -LiteralPath $path -Force
        if ($f.Length -lt 2048 -or $f.Length -gt 128MB -or
            ($f.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Invalid capture $stem" }
        $bytes=[IO.File]::ReadAllBytes($f.FullName)
        if ([BitConverter]::ToString($bytes,0,16) -ne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52' -or
            [BitConverter]::ToString($bytes,$bytes.Length-12,12) -ne '00-00-00-00-49-45-4E-44-AE-42-60-82') {
            throw "Malformed PNG $stem"
        }
        $w=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,16))
        $h=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,20))
        if ($w -lt 640 -or $h -lt 360 -or $w -gt 8192 -or $h -gt 8192 -or
            ($dimensions -and $dimensions -ne "$w x $h")) { throw "Unexpected resolution for $stem" }
        $dimensions="$w x $h"
        $digest=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
        if ($hashes.ContainsKey($digest)) { throw "Duplicate image at $stem" }
        $hashes.Add($digest,$stem)
        Write-Host "$stem.png   $dimensions   $digest"
    }
    if ($inspectGate) {
        Write-Host 'Three unique atlas PNG containers found. Review the entrances, pin and player position.'
    } elseif ($Mode -eq 'Panorama') {
        Write-Host 'Four unique Matterhorn PNG containers found. Review visibility, light and the window frames.'
    } elseif ($Mode -eq 'RouteMap') {
        Write-Host 'Four unique PNG containers found. Check map and labels visually.'
    } elseif ($WalkMap) {
        Write-Host 'Twenty-four unique PNG containers found. Compare each chart with the player at the ramp.'
    } elseif ($ramps) {
        Write-Host 'Eighteen unique PNG containers found. Check the handrails, landing and boarding marks.'
    } elseif ($Mode -eq 'Platforms') {
        Write-Host 'Twelve unique PNG containers found. Check each door marking and sign in game.'
    } elseif ($Mode -eq 'Views') {
        Write-Host 'Ten unique PNG containers found. Inspect exposure and composition manually.'
    } else {
        $intervals=@(Get-ChildItem -LiteralPath $ViewFolder -File -Filter '*.us' -Force)
        if ($intervals.Count -ne $stems.Count) { throw 'Missing or extra interval file.' }
        $rows=@()
        for ($j=0; $j -lt $stems.Count; ++$j) {
            $stem=$stems[$j]
            $path=Join-Path $ViewFolder "$stem.us"
            $f=Get-Item -LiteralPath $path -Force
            if (($f.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $f.Length -gt 1MB) {
                throw "Invalid frame data $stem"
            }
            $raw=[IO.File]::ReadAllLines($path)
            $expected=[int][regex]::Match($events[$firstWindow+$j].Value,'count=(\d+)').Groups[1].Value
            if ($raw.Count -ne $expected -or $expected -lt 16 -or $expected -gt 65536) {
                throw "Wrong frame count $stem"
            }
            $timings=[int[]]::new($expected)
            $wall=[long]0
            $hitches=0
            for ($k=0; $k -lt $expected; ++$k) {
                if ($raw[$k] -cnotmatch '^[1-9][0-9]{0,7}$' -or [int]$raw[$k] -gt 30000000) {
                    throw "Invalid frame interval $stem"
                }
                $timings[$k]=[int]$raw[$k]
                $wall+=$timings[$k]
                if ($timings[$k] -gt 50000) { ++$hitches }
            }
            [Array]::Sort($timings)
            $rows+=[pscustomobject]@{
                Sample=$stem
                Frames=$expected
                Seconds=[Math]::Round($wall/1000000.0,3)
                FPS=[Math]::Round($expected*1000000.0/$wall,2)
                P50ms=$timings[[int][Math]::Ceiling($expected*.50)-1]/1000.0
                P95ms=$timings[[int][Math]::Ceiling($expected*.95)-1]/1000.0
                P99ms=$timings[[int][Math]::Ceiling($expected*.99)-1]/1000.0
                MaxMs=$timings[-1]/1000.0
                Over50ms=$hitches
            }
        }
        Write-Host "R48 game-thread frame intervals, actual window $dimensions"
        $rows | Format-Table -AutoSize | Out-String -Width 220 | Write-Host
        Write-Host ('R48_PROFILE_JSON '+(ConvertTo-Json -InputObject $rows -Compress))
    }
}
if ($SeatScan) {
    if ($Mode -eq 'Platforms') {
        # Calibration for the fitted seat only. Retain signed measurements.
        $seen=0
        foreach ($event in $events) {
            if (!$event.Value.StartsWith('EBM_R48_FOOT ')) { continue }
            if ($event.Value -cnotmatch 'aisle_cm=(-?\d+\.\d+) window_cm=(-?\d+\.\d+) cushion_cm=(-?\d+\.\d+) top_cm=(\d+\.\d+) car=B$' -or
                [Math]::Abs([double]$Matches[1]) -gt .5 -or [Math]::Abs([double]$Matches[2]) -gt .5 -or
                [Math]::Abs([double]$Matches[3]) -gt .5 -or [double]$Matches[4] -lt 225. -or [double]$Matches[4] -gt 229.) {
                throw 'Coach B fit outside the comparison range. Review the signed readings.'
            }
            ++$seen
        }
        if ($seen -ne 12) { throw 'Expected twelve contacts in coach B.' }
        Write-Host 'Coach B seat check, twelve samples in range.'
    }
    Write-Host 'Signed clearances in cm. Positive is above the model surface. Inspect with the third passenger view.'
    foreach ($event in $events) {
        if ($event.Value -cmatch '^EBM_R48_FOOT ') { Write-Host $event.Value }
    }
}
Write-Host "R48 $Mode log sequence matches all $($events.Count) expected events."
