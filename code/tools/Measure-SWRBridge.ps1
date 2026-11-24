<#
.SYNOPSIS
    Record the SWR bridge detector voltages against an external wattmeter.

.DESCRIPTION
    A bench helper for calibrating the SWR bridge. It talks to the radio over the
    CAT port and does the typing for you:

      1. Puts the radio in CW mode and reads the no-RF voltage on both
         detectors (CAT BR0; then BR1; twenty times, then BR;).
      2. For each power level you choose: keys a steady carrier for about three
         seconds (CAT TX; ... RX;), reads the detector voltages while it is
         keyed (BR0; ... BR;), unkeys, then asks what your wattmeter read, in
         dBm (40 dBm is 10 W, 23 dBm is 0.2 W). The CSV has both dBm and watts.
      3. Appends every reading to a CSV file.

    You set the power on the radio between readings, with its own power control.

    Before you start: a dummy load (or one of the reflection standards) on the
    antenna port, the wattmeter between the radio and the load, the ATU in
    bypass, and the radio on the band you want to measure.

    Needs nothing beyond Windows PowerShell 5.1.

.PARAMETER Port
    The CAT serial port, e.g. COM4. Autodetected if omitted: with the Teensy's
    USB type set to Dual Serial the radio shows two ports and CAT is the higher
    numbered one.

.PARAMETER Out
    The CSV file to append to. Default: swr_bridge_<date>_<time>.csv in the
    current folder.

.PARAMETER KeySeconds
    How long to key the carrier for each reading. Default 3.

.EXAMPLE
    .\Measure-SWRBridge.ps1
.EXAMPLE
    .\Measure-SWRBridge.ps1 -Port COM4 -Out C:\temp\bridge_20m.csv
#>
param(
    [string]$Port,
    [string]$Out,
    [double]$KeySeconds = 3
)

$ErrorActionPreference = 'Stop'
$TeensyVid = 'VID_16C0'   # PJRC
$ClipMV    = 3290         # a mean this close to the 3300 mV full scale is clipped

function Get-PortSortKey {
    param([string]$Name)
    if ($Name -match '(\d+)') { return [int]$Matches[1] }
    return [int]::MaxValue
}

function Find-CatPort {
    $found = @()
    try {
        $found = @(Get-CimInstance -ClassName Win32_PnPEntity -ErrorAction Stop |
            Where-Object { $_.PNPDeviceID -like "*$TeensyVid*" } |
            ForEach-Object { if ($_.Name -match '\(COM(\d+)\)') { "COM$($Matches[1])" } })
    } catch { }
    $found = @($found | Sort-Object { Get-PortSortKey $_ })
    if ($found.Count -eq 0) { throw "No Teensy serial port found. Is the radio plugged in? Use -Port COMx." }
    # Dual Serial: Serial first, then the CAT port. One port: shared.
    return $found[$found.Count - 1]
}

if (-not $Port) { $Port = Find-CatPort }
if (-not $Out)  { $Out = Join-Path (Get-Location) ("swr_bridge_{0}.csv" -f (Get-Date -Format 'yyyyMMdd_HHmm')) }

$serial = New-Object System.IO.Ports.SerialPort $Port, 38400, 'None', 8, 'One'
$serial.ReadTimeout = 1000
$serial.WriteTimeout = 1000
$serial.Open()
$serial.DiscardInBuffer()

function Send-Cat {
    # Send one command; return the reply up to and including ';', or '' if none
    param([string]$Cmd, [int]$WaitMs = 300, [string]$Expect = '')
    $serial.DiscardInBuffer()
    $serial.Write($Cmd)
    $reply = ''
    $deadline = (Get-Date).AddMilliseconds($WaitMs)
    while ((Get-Date) -lt $deadline) {
        if ($serial.BytesToRead -gt 0) {
            $reply += $serial.ReadExisting()
            if ($Expect) { if ($reply -match $Expect) { break } }
            elseif ($reply.Contains(';')) { break }
        } else {
            Start-Sleep -Milliseconds 10
        }
    }
    return $reply.Trim()
}

function Read-Bridge {
    # BR<n>,<fwd mean>,<fwd sd>,<ref mean>,<ref sd>;
    $r = Send-Cat 'BR;' 1000 'BR\d+,[^;]*;'
    if ($r -notmatch 'BR(\d+),([-\d.]+),([-\d.]+),([-\d.]+),([-\d.]+);') {
        throw "Unexpected reply to BR;: '$r'"
    }
    return [pscustomobject]@{
        N = [int]$Matches[1]
        FwdMV = [double]$Matches[2]; FwdSD = [double]$Matches[3]
        RefMV = [double]$Matches[4]; RefSD = [double]$Matches[5]
    }
}

function Get-FrequencyHz {
    $r = Send-Cat 'FA;' 1000 'FA\d+;'
    if ($r -match 'FA(\d+);') { return [long]$Matches[1] }
    return 0
}

function Write-Row {
    param($Kind, $Load, $Dbm, $Watts, $B, $FreqHz)
    if (-not (Test-Path $Out)) {
        'time,kind,freq_hz,load_ohms,meter_dbm,meter_w,n,fwd_mv,fwd_sd_mv,ref_mv,ref_sd_mv' |
            Out-File -FilePath $Out -Encoding ascii
    }
    $inv = [Globalization.CultureInfo]::InvariantCulture
    $wText = ''
    if ($Watts -ne '') { $wText = ([double]$Watts).ToString('G5', $inv) }
    $line = [string]::Format($inv, '{0},{1},{2},{3},{4},{5},{6},{7:F1},{8:F1},{9:F1},{10:F1}',
        (Get-Date -Format 's'), $Kind, $FreqHz, $Load, $Dbm, $wText, $B.N, $B.FwdMV, $B.FwdSD, $B.RefMV, $B.RefSD)
    $line | Out-File -FilePath $Out -Encoding ascii -Append
}

try {
    Write-Host "CAT port $Port. Saving to $Out"

    # Check the radio answers, and that it is in CW mode (TX; keys a steady carrier there)
    $null = Read-Bridge
    if ((Send-Cat 'MD;' 1000 'MD\d;') -notmatch 'MD3;') {
        $null = Send-Cat 'MD3;'
        Start-Sleep -Milliseconds 300
        if ((Send-Cat 'MD;' 1000 'MD\d;') -notmatch 'MD3;') { throw "Could not put the radio in CW mode. Select CW on the radio and run this again." }
        Write-Host "Switched the radio to CW."
    }
    $freq = Get-FrequencyHz
    Write-Host ("Frequency {0:N3} MHz" -f ($freq / 1e6))

    # 1. The no-RF voltage, while receiving
    $null = Send-Cat 'BR0;'
    for ($i = 0; $i -lt 20; $i++) { $null = Send-Cat 'BR1;' 50 }
    $z = Read-Bridge
    Write-Host ("Receive (no RF): forward {0:F1} mV, reflected {1:F1} mV" -f $z.FwdMV, $z.RefMV)
    Write-Row 'zero' '' '' '' $z $freq

    # 2. Keyed readings
    $load = '50'
    while ($true) {
        Write-Host ''
        $a = Read-Host "Set the power on the radio, then press Enter to key it (or type q to finish)"
        if ($a -match '^\s*q') { break }

        $freq = Get-FrequencyHz
        $null = Send-Cat 'TX;'
        Start-Sleep -Milliseconds 700          # let the carrier settle
        $null = Send-Cat 'BR0;'
        Start-Sleep -Milliseconds ([int](($KeySeconds - 0.7) * 1000))
        $b = Read-Bridge
        $null = Send-Cat 'RX;'

        if ($b.N -eq 0) {
            Write-Host "No readings: the radio did not transmit. Check that it is in CW mode and not in a menu." -ForegroundColor Yellow
            continue
        }
        Write-Host ("Forward {0:F1} mV (sd {1:F1}), reflected {2:F1} mV (sd {3:F1}), {4} readings" -f `
            $b.FwdMV, $b.FwdSD, $b.RefMV, $b.RefSD, $b.N)
        if ($b.FwdMV -ge $ClipMV -or $b.RefMV -ge $ClipMV) {
            Write-Host "A detector is at the ADC's 3.3 V limit (clipped). Turn its pot down, or use less power." -ForegroundColor Yellow
        }

        $dbm = ''
        $w = ''
        while ($true) {
            $dbm = Read-Host "What did the wattmeter read, in dBm? (Enter if you didn't see it)"
            if (-not $dbm) { break }
            $v = 0.0
            if ([double]::TryParse($dbm.Trim(), [Globalization.NumberStyles]::Float,
                                   [Globalization.CultureInfo]::InvariantCulture, [ref]$v)) {
                $dbm = $v
                $w = [math]::Pow(10, ($v - 30) / 10)
                Write-Host ("  = {0:G4} W" -f $w)
                break
            }
            Write-Host "Type a number, e.g. 40.0 for 10 W"
        }
        $l = Read-Host "Load in ohms [$load]"
        if ($l) { $load = $l }
        Write-Row 'tx' $load $dbm $w $b $freq
        Write-Host "Saved."
    }
}
finally {
    if ($serial.IsOpen) {
        try { $null = Send-Cat 'RX;' } catch { }   # never leave the radio keyed
        $serial.Close()
    }
}
Write-Host "Readings are in $Out"
