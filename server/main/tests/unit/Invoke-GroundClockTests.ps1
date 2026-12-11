param([string]$Executable,[ValidateSet('Controlled','WitnessBefore','WitnessAfter')][string[]]$Mode=@('WitnessBefore','WitnessAfter','Controlled'),
      [ValidateRange(1,1000)][int]$Repetitions=1,[ValidateRange(1,16)][int]$Parallelism=1,[string]$ReportPath)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../shared/TestProcessPolicy.ps1')
$exe=(Get-Item -LiteralPath $Executable).FullName
$report=if($ReportPath){[IO.Path]::GetFullPath($ReportPath)}else{$null}
$pending=[Collections.Generic.Queue[object]]::new()
foreach($name in $Mode){for($i=1;$i -le $Repetitions;++$i){$pending.Enqueue(@{Mode=$name;Sample=$i})}}
$active=[Collections.Generic.List[object]]::new();$results=[Collections.Generic.List[object]]::new()
try {
while($pending.Count -or $active.Count){
 while($pending.Count -and $active.Count -lt $Parallelism){
  $case=$pending.Dequeue();$directory=Join-Path ([IO.Path]::GetTempPath()) ('mainsvrt-ground-clock-'+[Guid]::NewGuid().ToString('N'))
  [void][IO.Directory]::CreateDirectory($directory)
  $start=[Diagnostics.ProcessStartInfo]::new($exe);$start.WorkingDirectory=$directory
  $start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
  foreach($key in @($start.Environment.Keys)){if($key -like 'MAINSVRT_TEST_*'){$start.Environment.Remove($key)|Out-Null}}
  if($case.Mode -eq 'Controlled'){$start.Environment['MAINSVRT_TEST_GROUND_ITEMS_ONLY']='1'}
  else{$start.Environment['MAINSVRT_TEST_GROUND_CLOCK_WITNESS']='1';if($case.Mode -eq 'WitnessAfter'){$start.Environment['MAINSVRT_TEST_GROUND_AI_AFTER_SEED']='1'}}
  Assert-TestNetworkLaunch $exe
  $process=[Diagnostics.Process]::Start($start)
  $active.Add(@{Case=$case;Directory=$directory;Process=$process;Out=$process.StandardOutput.ReadToEndAsync();Err=$process.StandardError.ReadToEndAsync();Started=[Diagnostics.Stopwatch]::StartNew()})
 }
 foreach($job in @($active)){
  if(!$job.Process.HasExited){if($job.Started.ElapsedMilliseconds -gt 60000){$job.Process.Kill();throw "Ground fixture timed out: $($job.Directory)"};continue}
  $stdout=$job.Out.GetAwaiter().GetResult();$stderr=$job.Err.GetAwaiter().GetResult()
  [IO.File]::WriteAllText((Join-Path $job.Directory 'stdout.txt'),$stdout);[IO.File]::WriteAllText((Join-Path $job.Directory 'stderr.txt'),$stderr)
  $marker=switch($job.Case.Mode){Controlled{'PASS focused controlled GroundItems and Money fixture clocks'} WitnessBefore{'PASS causal AI-before-seed exact GroundItems kill'} WitnessAfter{'PASS causal AI-after-seed exact GroundItems miss'}}
  $passed=$job.Process.ExitCode -eq 0 -and $stdout.Contains($marker) -and $stderr -notmatch '(?m)^FAIL:'
  $results.Add([pscustomobject]@{Mode=$job.Case.Mode;Sample=$job.Case.Sample;Passed=$passed;ExitCode=$job.Process.ExitCode;Directory=$job.Directory;
   StdoutSha256=(Get-FileHash -LiteralPath (Join-Path $job.Directory 'stdout.txt') -Algorithm SHA256).Hash;
   StderrSha256=(Get-FileHash -LiteralPath (Join-Path $job.Directory 'stderr.txt') -Algorithm SHA256).Hash})
  if($passed){"PASS $($job.Case.Mode) sample$($job.Case.Sample)"}else{"FAIL $($job.Case.Mode) sample$($job.Case.Sample): $($job.Directory)";$stderr}
  $job.Process.Dispose();[void]$active.Remove($job)
 }
 if($active.Count){Start-Sleep -Milliseconds 20}
}
} finally {
 foreach($job in @($active)) {
  if(!$job.Process.HasExited){$job.Process.Kill();$job.Process.WaitForExit()}
  $job.Process.Dispose()
 }
}
if($report){[IO.File]::WriteAllText($report,($results|ConvertTo-Json -Depth 5))}
if(@($results|Where-Object {!$_.Passed}).Count){throw 'One or more ground clock cases failed.'}
