[CmdletBinding()]
param([Parameter(Mandatory)][string[]]$Executable)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '../shared/TestProcessPolicy.ps1')
$sqlcmd = (Get-Command sqlcmd -CommandType Application).Source
function Invoke-CensusSql([string]$Catalog,[string]$Query) {
    $rows = & $sqlcmd -S 'lpc:.\SQLEXPRESS' -E -C -l 5 -t 20 -b -h -1 -W -s '|' -d $Catalog -Q "SET NOCOUNT ON; $Query"
    if ($LASTEXITCODE -ne 0) { throw "Census SQL failed: $($rows -join '; ')" }
    $rows
}
$results = @()
foreach ($inputPath in $Executable) {
    $path = (Get-Item -LiteralPath $inputPath).FullName
    Assert-TestNetworkLaunch $path
    $id = [guid]::NewGuid().ToString('N')
    $catalog = "MainCensus$id"; $dsn = "MainCensus$($id.Substring(0,20))"
    $directory = Join-Path $env:TEMP "mainsvrt-census-sql-$id"
    [void][IO.Directory]::CreateDirectory((Join-Path $directory 'Log'))
    $createdCatalog = $false; $createdDsn = $false; $process = $null; $client = $null; $reservation = $null
    try {
        Invoke-CensusSql master "CREATE DATABASE [$catalog];"; $createdCatalog = $true
        Invoke-CensusSql $catalog @'
CREATE TABLE dbo.Item(IID int PRIMARY KEY,PID int NOT NULL,Marker int NOT NULL);
INSERT dbo.Item VALUES(4660,8125,73),(4661,8126,91);
CREATE TABLE dbo.Player(PID int PRIMARY KEY,Marker int NOT NULL);
INSERT dbo.Player VALUES(8125,41),(8126,59);
CREATE TABLE dbo.Mail([Type] int NOT NULL,TimetE int NOT NULL);
CREATE TABLE dbo.Log(LoggedAt datetime,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
CREATE TABLE dbo.[Statistics](ReportID int IDENTITY PRIMARY KEY,Knight int,Mage int,Archer int,TotalUser int,FishTrap int,PrivateShop int,Currency int);
INSERT dbo.[Statistics] VALUES(99,98,97,96,95,94,-93);
'@
        Add-OdbcDsn -Name $dsn -DsnType User -Platform '32-bit' -DriverName 'ODBC Driver 17 for SQL Server' -SetPropertyValue @(
            'Server=.\SQLEXPRESS',"Database=$catalog",'Trusted_Connection=Yes'); $createdDsn = $true
        $reservation = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,0); $reservation.Start()
        $port = $reservation.LocalEndpoint.Port
        [IO.File]::WriteAllLines((Join-Path $directory 'DBConfig.txt'),@(('ODBC = "{0}"' -f $dsn),"Port = $port",
            'NumberOfThreads = 2','Country = 1','System = 0','SubNet = (("127.0.0.1" "255.255.255.255"))'),[Text.Encoding]::ASCII)
        $reservation.Stop(); $reservation = $null
        Assert-TestNetworkLaunch $path
        $process = Start-Process -FilePath $path -WorkingDirectory $directory -WindowStyle Hidden -PassThru
        $timer = [Diagnostics.Stopwatch]::StartNew()
        do {
            $listener = Get-NetTCPConnection -OwningProcess $process.Id -LocalPort $port -State Listen -ErrorAction SilentlyContinue
            if ($listener) { break }; Start-Sleep -Milliseconds 100
        } while ($timer.ElapsedMilliseconds -lt 12000 -and !$process.HasExited)
        if (!$listener) { throw 'Data census fixture did not listen.' }
        $client = [Net.Sockets.TcpClient]::new(); $client.ReceiveTimeout = 5000; $client.Connect([Net.IPAddress]::Loopback,$port)
        $stream = $client.GetStream(); $greeting = [byte[]]::new(21); $stream.ReadExactly($greeting,0,21)
        if ($greeting[2] -ne 1 -or $greeting[3] -ne 6 -or [BitConverter]::ToUInt32($greeting,8) -ne 4661) { throw 'Unexpected Data version.' }
        [IO.File]::WriteAllBytes((Join-Path $directory 'data-version.bin'),$greeting)
        $rowsExpected = @('99|98|97|96|95|94|-93')
        $rowCases = @(@(1,0,0,1,0,0,0),@(3,3,2,8,3,3,-7))
        $sent = @()
        for ($index=0; $index -lt $rowCases.Count; ++$index) {
            $fields = $rowCases[$index]; $packet = [byte[]]@(31,0,74)
            foreach ($field in $fields) { $packet += [BitConverter]::GetBytes([int]$field) }
            $stream.Write($packet,0,$packet.Length); $sent += [Convert]::ToHexString($packet)
            [IO.File]::WriteAllBytes((Join-Path $directory "main-to-data-$index.bin"),$packet)
            $rowsExpected += ($fields -join '|')
            $timer.Restart()
            do {
                $actual = @(Invoke-CensusSql $catalog 'SELECT Knight,Mage,Archer,TotalUser,FishTrap,PrivateShop,Currency FROM dbo.[Statistics] ORDER BY ReportID;')
                if (($actual -join ',') -ceq ($rowsExpected -join ',')) { break }
                Start-Sleep -Milliseconds 50
            } while ($timer.ElapsedMilliseconds -lt 8000)
            if (($actual -join ',') -cne ($rowsExpected -join ',')) { throw "Statistics rows differed: $($actual -join ',')" }
            if ($client.Client.Poll(250000,[Net.Sockets.SelectMode]::SelectRead)) { throw 'DB74 produced an acknowledgment or closed connection.' }
        }
        $sentinel = @(Invoke-CensusSql $catalog "SELECT 'Player',PID,Marker FROM dbo.Player ORDER BY PID; SELECT 'Item',IID,PID,Marker FROM dbo.Item ORDER BY IID; SELECT 'Log',COUNT(*) FROM dbo.Log;")
        $expectedSentinel = @('Player|8125|41','Player|8126|59','Item|4660|8125|73','Item|4661|8126|91','Log|0')
        if (($sentinel -join ',') -cne ($expectedSentinel -join ',')) { throw 'DB74 changed user/item sentinels or wrote a SQL audit.' }
        [IO.File]::WriteAllLines((Join-Path $directory 'statistics-rows.txt'),$actual)
        [IO.File]::WriteAllLines((Join-Path $directory 'sentinels.txt'),$sentinel)
        $results += @{image=$path;sha256=(Get-FileHash $path).Hash;directory=$directory;frames=$sent;rows=$actual;sentinels=$sentinel;result='PASS'}
        "PASS census Statistics SQL and silence: $path ($directory)"
    } finally {
        if ($client) { $client.Dispose() }
        if ($process) { if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }; $process.Dispose() }
        if ($reservation) { $reservation.Stop() }
        if ($createdDsn) { Remove-OdbcDsn -Name $dsn -DsnType User -Platform '32-bit' }
        if ($createdCatalog) { Invoke-CensusSql master "DROP DATABASE [$catalog];" }
    }
}
$output = Join-Path $env:TEMP ('mainsvrt-census-sql-results-'+[guid]::NewGuid().ToString('N')+'.json')
[IO.File]::WriteAllText($output,($results | ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))
"Results $output"
