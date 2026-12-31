# Run from the PFH root in PowerShell 7 with the M1 diagnostic page visible.
param([Parameter(Mandatory)][string]$Hdc)
$h = (Resolve-Path -LiteralPath $Hdc).Path
$hap = 'src/entry/build/default/outputs/default/entry-default-signed.hap'
$ErrorActionPreference = 'Stop'
function Assert-PfhFocus {
    $focus = (& $h shell hidumper -s WindowManagerService -a '-a' | Select-String '^Focus window: (\d+)' | Select-Object -First 1)
    if (!$focus) { throw 'No focused window' }
    $id = $focus.Matches[0].Groups[1].Value
    if (!(& $h shell aa dump -l | Select-String "Mission ID #$id  mission name #\[#com\.knofca\.pfh:")) {
        throw 'PFH must be in foreground'
    }
}
function Invoke-PfhTap($x,$y=1805) {
    & $h shell uitest uiInput click $x $y
}
Assert-PfhFocus
$stamp = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
$outFile=(Join-Path $PWD "build/m1-live-$stamp.log")
$proc=Start-Process -FilePath $h -ArgumentList @('shell','hilog','-T','PFHM1') -RedirectStandardOutput $outFile -WindowStyle Hidden -PassThru
try{
Start-Sleep 1
$cases='stall','overflow','late','surface','route','cross','cancel','background','focus'
$ErrorActionPreference='Stop'
$pidPfh=(& $h shell pidof com.knofca.pfh).Trim()
if(!$pidPfh -or (& $h shell param get const.product.model).Trim() -ne 'DAL-W20'){throw 'DAL-W20 PFH required'}
function Read-PfhLog { Get-Content $outFile | Where-Object {$_ -match " $pidPfh .*PFHM1:"} | ForEach-Object {($_ -split 'PFHM1: ')[1].Trim()} }
$path="build/m1-probes-$stamp.json"
$data=@{model=(& $h shell param get const.product.model).Trim(); hap=(Get-FileHash $hap).Hash}
if (!(Read-PfhLog | Select-String '^view 3036 x 1400$')) { throw 'Restart PFH at the original landscape display scale' }
foreach($case in $cases){
 Assert-PfhFocus
 $skip=@(Read-PfhLog).Count
 Invoke-PfhTap 890 1680 | Out-Null
 Start-Sleep -Milliseconds 260
 switch($case){
 'stall'{Invoke-PfhTap 1130;Start-Sleep -Milliseconds 1150;Invoke-PfhTap 890 1680}
 'overflow'{Invoke-PfhTap 1320;Invoke-PfhTap 890 1680}
 'late'{Invoke-PfhTap 1520}
 'surface'{Invoke-PfhTap 1880 1680;Start-Sleep 1}
 'route'{Invoke-PfhTap 1750;Start-Sleep 1}
 'background'{& $h shell uitest uiInput keyEvent Home;Start-Sleep 1;& $h shell aa start -a EntryAbility -b com.knofca.pfh;Start-Sleep 1}
 'focus'{& $h shell uitest uiInput swipe 2550 2 2550 1110 2000;Start-Sleep 1;& $h shell uitest uiInput keyEvent Back;Start-Sleep 1}
 'cross'{& $h shell uinput -T -m 700 740 2300 740 2300 1010 700 1010 700}
 'cancel'{& $h shell uitest uiInput swipe 620 820 105 820 1800;Invoke-PfhTap 2040}
 }
 if($case -in 'surface','route','background','focus'){Assert-PfhFocus;Invoke-PfhTap 1640 1680 | Out-Null}
 Start-Sleep -Milliseconds 360
 Assert-PfhFocus
 Invoke-PfhTap 2150 1680 | Out-Null
 Start-Sleep -Milliseconds 500; $events=@(Read-PfhLog | Select-Object -Skip $skip)
 $case; $events -join ' | '
 $data[$case]=$events
 $data | ConvertTo-Json -Depth 5 | Set-Content $path
}
}finally{if(!$proc.HasExited){$proc.Kill()}}
foreach ($case in $cases) {
    node tests/m1-probe.mjs $case $path
    if ($LASTEXITCODE) { throw "Failed $case in $path" }
}
Write-Output $path
