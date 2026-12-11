# This module never adds firewall rules, changes profiles, or launches a process.
function Get-TestImagePoolManifest {
    $repository=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
    $common=& git -C $repository rev-parse --path-format=absolute --git-common-dir
    if($LASTEXITCODE-ne0){throw 'Cannot locate the shared test-image pool.'}
    return Join-Path (Split-Path $common.Trim()) 'obj/network-test-image-pool.json'
}

function Test-TestImagePrivatePath([string]$Path){
    $full=[IO.Path]::GetFullPath($Path)
    $temp=[IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\','/')+[IO.Path]::DirectorySeparatorChar
    if($full.StartsWith($temp,[StringComparison]::OrdinalIgnoreCase)){
        $relative=$full.Substring($temp.Length)
        return $relative-match'^(mainsvrt|dbsvrt|authsvrt)-[^\\/]+[\\/]'
    }
    return $full-match'(?i)[\\/](MainSvrT|DataSvrT|AuthSvrT)(-[^\\/]+-worktree)?[\\/]obj[\\/]'
}

function Assert-TestImagePrivatePath([string]$Path){
    if(!(Test-TestImagePrivatePath $Path)){throw "Not a private test-image path: $Path"}
    $item=Get-Item -LiteralPath $Path -Force -ErrorAction Stop
    while($item){
        if($item.Attributes-band[IO.FileAttributes]::ReparsePoint){throw "Reparse point is not a test-image slot: $Path"}
        if($item.LinkType-eq'HardLink'){throw "Hard-linked files cannot be test-image slots: $Path"}
        $item=if($item-is[IO.FileInfo]){$item.Directory}else{$item.Parent}
    }
}

function Test-TestFirewallCoverage([string]$Executable,[string[]]$Profiles,[object[]]$Rules){
    if(!$Profiles.Count){return $false}
    $path=[IO.Path]::GetFullPath($Executable)
    foreach($networkProfile in $Profiles){
        foreach($protocol in @('TCP','UDP')){
            $covered=$false
            foreach($rule in $Rules){
                if(![StringComparer]::OrdinalIgnoreCase.Equals($path,[string]$rule.Program)){continue}
                if(!$rule.Unrestricted-or!$rule.Enabled-or$rule.Direction-ne'Inbound'-or$rule.Action-ne'Allow'){continue}
                if('Any'-notin$rule.Profiles-and$networkProfile-notin$rule.Profiles){continue}
                if($rule.Protocol-notin@('Any','256',$protocol,$(if($protocol-eq'TCP'){'6'}else{'17'}))){continue}
                $covered=$true;break
            }
            if(!$covered){return $false}
        }
    }
    return $true
}

function Get-TestFirewallSnapshot([string]$Executable){
    if(!$IsWindows){throw 'Windows firewall policy cannot be verified on this host.'}
    $profiles=@(Get-NetConnectionProfile -ErrorAction Stop|ForEach-Object{
        switch([string]$_.NetworkCategory){'Public'{'Public'} 'Private'{'Private'} 'DomainAuthenticated'{'Domain'} default{throw 'Unknown active network profile.'}}
    }|Sort-Object -Unique)
    if(!$profiles.Count){throw 'No active network profile could be verified; test not started.'}
    $policies=@(Get-NetFirewallProfile -PolicyStore ActiveStore -ErrorAction Stop)
    foreach($networkProfile in $profiles){
        $effective=@($policies|Where-Object {[string]$_.Name-eq$networkProfile})
        if($effective.Count-ne1-or[string]$effective[0].Enabled-ne'True'-or[string]$effective[0].AllowInboundRules-ne'True'-or[string]$effective[0].AllowLocalFirewallRules-ne'True'){
            throw "Effective $networkProfile profile does not permit the audited local inbound rules."
        }
    }
    $rules=@(foreach($filter in @(Get-NetFirewallApplicationFilter -PolicyStore ActiveStore -Program $Executable -ErrorAction Stop)){
        foreach($rule in @($filter|Get-NetFirewallRule -ErrorAction Stop)){
            if([string]$rule.Enabled-ne'True'-or[string]$rule.Direction-ne'Inbound'){continue}
            $port=$rule|Get-NetFirewallPortFilter -ErrorAction Stop
            $address=$rule|Get-NetFirewallAddressFilter -ErrorAction Stop
            $service=$rule|Get-NetFirewallServiceFilter -ErrorAction Stop
            $interface=$rule|Get-NetFirewallInterfaceFilter -ErrorAction Stop
            $kind=$rule|Get-NetFirewallInterfaceTypeFilter -ErrorAction Stop
            $security=$rule|Get-NetFirewallSecurityFilter -ErrorAction Stop
            $broad=$true
            foreach($value in @($port.LocalPort,$port.RemotePort,$address.LocalAddress,$address.RemoteAddress,$service.Service,$interface.InterfaceAlias,$kind.InterfaceType)){
                if(@($value).Count-ne1-or[string]$value-ne'Any'){$broad=$false}
            }
            foreach($value in @($security.LocalUser,$security.RemoteUser,$security.RemoteMachine)){
                if([string]$value-ne'Any'){$broad=$false}
            }
            if([string]$security.Authentication-ne'NotRequired'-or[string]$security.Encryption-ne'NotRequired'-or$security.OverrideBlockRules){$broad=$false}
            if($rule.Owner-or$filter.Package-or$rule.PolicyAppId-or[string]$rule.PrimaryStatus-ne'OK'){$broad=$false}
            if([string]$port.DynamicTarget-notin@('Any','0','None')-or@($address.RemoteDynamicKeywordAddresses|Where-Object {$_}).Count){$broad=$false}
            [pscustomobject]@{Name=$rule.Name;Program=[Environment]::ExpandEnvironmentVariables([string]$filter.Program);Enabled=$true;Direction='Inbound';Action=[string]$rule.Action;
                Profiles=@(([string]$rule.Profile)-split',\s*');Protocol=[string]$port.Protocol;Unrestricted=$broad}
        }
    })
    $blocks=@($rules|Where-Object {$_.Action-eq'Block'-and('Any'-in$_.Profiles-or@($_.Profiles|Where-Object {$_-in$profiles}).Count)})
    if($blocks.Count){throw 'An enabled inbound program Block rule overlaps an active profile.'}
    return [pscustomobject]@{Executable=$Executable;Profiles=$profiles;Rules=$rules;Policies=$policies;ReadAt=[DateTimeOffset]::UtcNow.ToString('o')}
}

function Assert-TestNetworkLaunch([string]$Executable){
    $path=(Get-Item -LiteralPath $Executable -ErrorAction Stop).FullName
    try{$snapshot=Get-TestFirewallSnapshot $path}catch{throw "No test executable started: firewall coverage lookup failed for '$path'. $($_.Exception.Message)"}
    if(!(Test-TestFirewallCoverage $path $snapshot.Profiles $snapshot.Rules)){
        throw "No test executable started: '$path' lacks verified existing TCP/UDP application rules for every active network profile. No firewall settings were changed."
    }
}

function Get-TestImageProcesses([string[]]$Paths){
    return @(Get-CimInstance Win32_Process -ErrorAction Stop|Where-Object{
        $candidate=$_.ExecutablePath
        $candidate-and@($Paths|Where-Object{[StringComparer]::OrdinalIgnoreCase.Equals($_,$candidate)}).Count
    })
}

function Restore-TestImageFiles([object[]]$Files){
    $reverse=@($Files);[array]::Reverse($reverse)
    foreach($entry in $reverse){
        if(!$entry.Existed-and!(Test-Path -LiteralPath $entry.Target)){continue}
        Assert-TestImagePrivatePath $entry.Target
        if($entry.Existed){
            if((Get-FileHash -LiteralPath $entry.Backup).Hash-cne$entry.OldHash){throw 'Test-image backup hash changed; restoration stopped.'}
            Copy-Item -LiteralPath $entry.Backup -Destination $entry.Target -Force
            [IO.File]::SetLastWriteTimeUtc($entry.Target,[datetime]$entry.LastWriteTimeUtc)
            [IO.File]::SetCreationTimeUtc($entry.Target,[datetime]$entry.CreationTimeUtc)
            [IO.File]::SetAttributes($entry.Target,[IO.FileAttributes]$entry.Attributes)
            if((Get-FileHash -LiteralPath $entry.Target).Hash-cne$entry.OldHash){throw 'Restored test-image hash differs.'}
        }else{
            Remove-Item -LiteralPath $entry.Target -Force
        }
    }
}

function Write-TestImageJournal($Bundle,[string]$State){
    $temporary=$Bundle.Journal+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
    $bytes=[Text.UTF8Encoding]::new($false).GetBytes((@{state=$State;files=$Bundle.Files.ToArray()}|ConvertTo-Json -Depth 8))
    $stream=[IO.File]::Open($temporary,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$stream.Write($bytes,0,$bytes.Length);$stream.Flush($true)}finally{$stream.Dispose()}
    if(Test-Path -LiteralPath $Bundle.Journal){[IO.File]::Replace($temporary,$Bundle.Journal,$Bundle.Journal+'.previous')}
    else{[IO.File]::Move($temporary,$Bundle.Journal)}
}

function Exit-TestImageBundle($Bundle){
    if(!$Bundle){return}
    try{
        if((Get-TestImageProcesses $Bundle.SlotPaths).Count){throw 'An image-slot process is still running; restoration and reuse refused.'}
        Restore-TestImageFiles $Bundle.Files.ToArray()
        Write-TestImageJournal $Bundle 'restored'
    }finally{$Bundle.Lease.Dispose();$Bundle.ManifestLease.Dispose()}
}

function Enter-TestImageBundle([System.Collections.IDictionary]$Sources,[string]$SnapshotDirectory,[string]$PoolManifest=(Get-TestImagePoolManifest)){
    if(!$Sources.Count){throw 'No image roles were requested.'}
    if(![StringComparer]::OrdinalIgnoreCase.Equals([IO.Path]::GetFullPath($PoolManifest),[IO.Path]::GetFullPath((Get-TestImagePoolManifest)))){throw 'Only the canonical shared image-pool manifest is accepted.'}
    if(!(Test-Path -LiteralPath $PoolManifest -PathType Leaf)){throw "No test executable started: configure the bounded, already-covered image pool at '$PoolManifest'."}
    $pool=Get-Content -LiteralPath $PoolManifest -Raw|ConvertFrom-Json -AsHashtable
    if($pool.schema-ne1-or$pool.slots.Count-lt1-or$pool.slots.Count-gt4){throw 'Invalid bounded image-pool manifest.'}
    $allPaths=@($pool.slots|ForEach-Object{$_.roles.Values}|ForEach-Object{[IO.Path]::GetFullPath($_)})
    if(@($allPaths|Sort-Object -Unique).Count-ne$allPaths.Count){throw 'An image path is shared by multiple pool slots or roles.'}
    $directories=@{}
    foreach($slot in $pool.slots){foreach($path in $slot.roles.Values){
        $parent=[IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($path))
        if($directories.ContainsKey($parent)-and$directories[$parent]-ne$slot.id){throw 'Executable directories cannot be shared across image slots.'}
        $directories[$parent]=$slot.id
    }}
    [void][IO.Directory]::CreateDirectory($SnapshotDirectory)
    $leaseRoot=Join-Path (Split-Path $PoolManifest) 'network-test-image-leases'
    [void][IO.Directory]::CreateDirectory($leaseRoot)
    $selected=$null;$lease=$null
    foreach($slot in $pool.slots){
        if(@($Sources.Keys|Where-Object{!$slot.roles.ContainsKey($_)}).Count){continue}
        if([string]$slot.id-notmatch'^[0-3]$'){throw 'Invalid image-slot number.'}
        try{$lease=[IO.File]::Open((Join-Path $leaseRoot ("slot-$($slot.id).lock")),[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)}catch [IO.IOException]{continue}
        $selected=$slot;break
    }
    if(!$selected){throw 'No compatible image slot is free; no test executable started.'}
    $bundle=[pscustomobject]@{Lease=$lease;ManifestLease=$null;Slot=$selected.id;SlotPaths=@($selected.roles.Values);Images=[ordered]@{};Inputs=[Collections.Generic.List[object]]::new();Files=[Collections.Generic.List[object]]::new();Journal=(Join-Path $leaseRoot ("slot-$($selected.id)-journal.json"))}
    try{
        $bundle.ManifestLease=[IO.File]::Open($PoolManifest,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
        $lockedPool=Get-Content -LiteralPath $PoolManifest -Raw|ConvertFrom-Json -AsHashtable
        if(($lockedPool|ConvertTo-Json -Depth 8 -Compress)-cne($pool|ConvertTo-Json -Depth 8 -Compress)){throw 'Image-pool manifest changed while acquiring its lease.'}
        if(Test-Path -LiteralPath $bundle.Journal){
            $old=Get-Content -LiteralPath $bundle.Journal -Raw|ConvertFrom-Json
            if($old.state-ne'restored'){throw 'A prior image lease needs explicit restoration; no executable started.'}
        }
        $paths=@($Sources.Keys|ForEach-Object{[IO.Path]::GetFullPath($selected.roles[$_])})
        if((Get-TestImageProcesses $bundle.SlotPaths).Count){throw 'An existing process occupies a selected image slot.'}
        foreach($path in $paths){Assert-TestImagePrivatePath $path;Assert-TestNetworkLaunch $path}
        # Validate every package destination before creating backups or replacing bytes.
        $destinations=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        foreach($role in $Sources.Keys){
            $spec=$Sources[$role];$source=if($spec-is[string]){$spec}else{$spec.Executable}
            $source=(Get-Item -LiteralPath $source -ErrorAction Stop).FullName
            $target=[IO.Path]::GetFullPath($selected.roles[$role])
            $package=@($source)+$(if($spec-isnot[string]){@($spec.Dependencies)}else{@()})
            foreach($packageSource in $package){
                if(!$packageSource){continue}
                $packageSource=(Get-Item -LiteralPath $packageSource -ErrorAction Stop).FullName
                $destination=if([StringComparer]::OrdinalIgnoreCase.Equals($packageSource,$source)){$target}else{Join-Path (Split-Path $target) ([IO.Path]::GetFileName($packageSource))}
                if(!$destinations.Add($destination)){throw 'Package destinations overlap; no image bytes were replaced.'}
            }
        }
        $copies=[Collections.Generic.List[object]]::new()
        foreach($role in $Sources.Keys){
            $spec=$Sources[$role]
            $source=if($spec-is[string]){$spec}else{$spec.Executable}
            $source=(Get-Item -LiteralPath $source -ErrorAction Stop).FullName
            $target=[IO.Path]::GetFullPath($selected.roles[$role])
            $package=@($source)+$(if($spec-isnot[string]){@($spec.Dependencies)}else{@()})
            $saved=[Collections.Generic.List[object]]::new()
            foreach($packageSource in $package){
                if(!$packageSource){continue}
                $packageSource=(Get-Item -LiteralPath $packageSource -ErrorAction Stop).FullName
                $destination=if($packageSource-ceq$source){$target}else{Join-Path (Split-Path $target) ([IO.Path]::GetFileName($packageSource))}
                $capture=Join-Path $SnapshotDirectory ("image-inputs/$role/"+[IO.Path]::GetFileName($packageSource))
                if(Test-Path -LiteralPath $capture){throw 'An immutable input snapshot already exists; use a new trace directory.'}
                [void][IO.Directory]::CreateDirectory((Split-Path $capture))
                $hash=(Get-FileHash -LiteralPath $packageSource).Hash
                Copy-Item -LiteralPath $packageSource -Destination $capture -Force
                if((Get-FileHash -LiteralPath $capture).Hash-cne$hash-or(Get-FileHash -LiteralPath $packageSource).Hash-cne$hash){throw 'Image source changed while snapshotting.'}
                if(Test-Path -LiteralPath $destination){
                    Assert-TestImagePrivatePath $destination
                    $old=Get-Item -LiteralPath $destination
                    $backup=Join-Path $SnapshotDirectory ("image-slot-backups/$role/"+$old.Name)
                    [void][IO.Directory]::CreateDirectory((Split-Path $backup))
                    $backupStream=[IO.File]::Open($backup,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
                    try{$oldStream=[IO.File]::OpenRead($destination);try{$oldStream.CopyTo($backupStream);$backupStream.Flush($true)}finally{$oldStream.Dispose()}}finally{$backupStream.Dispose()}
                    $entry=@{Target=$destination;Existed=$true;Backup=$backup;OldHash=(Get-FileHash -LiteralPath $destination).Hash;LastWriteTimeUtc=$old.LastWriteTimeUtc.ToString('o');CreationTimeUtc=$old.CreationTimeUtc.ToString('o');Attributes=[int]$old.Attributes}
                    if((Get-FileHash -LiteralPath $backup).Hash-cne$entry.OldHash){throw 'Private image changed while backing up; no replacement started.'}
                }else{
                    if(!(Test-TestImagePrivatePath $destination)){throw 'Dependency destination is outside a private image slot.'}
                    $entry=@{Target=$destination;Existed=$false}
                }
                $bundle.Files.Add($entry)
                $copies.Add(@{Capture=$capture;Destination=$destination;Hash=$hash})
                $saved.Add(@{source=$packageSource;copy=$destination;snapshot=$capture;sha256=$hash})
            }
            $bundle.Images[$role]=$target
            $bundle.Inputs.Add(@{build=$role;source=$source;copy=$target;snapshot=$saved[0].snapshot;sha256=$saved[0].sha256;dependencies=@($saved|Select-Object -Skip 1)})
        }
        # One durable complete recovery record precedes the first replacement.
        Write-TestImageJournal $bundle 'active'
        foreach($copy in $copies){
            Copy-Item -LiteralPath $copy.Capture -Destination $copy.Destination -Force
            if((Get-FileHash -LiteralPath $copy.Destination).Hash-cne$copy.Hash){throw 'Image-slot copy hash differs.'}
        }
        [IO.File]::WriteAllText((Join-Path $SnapshotDirectory 'input-images.json'),($bundle.Inputs.ToArray()|ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))
        return $bundle
    }catch{
        if($bundle.Files.Count){Exit-TestImageBundle $bundle}else{$lease.Dispose();if($bundle.ManifestLease){$bundle.ManifestLease.Dispose()}}
        throw
    }
}
