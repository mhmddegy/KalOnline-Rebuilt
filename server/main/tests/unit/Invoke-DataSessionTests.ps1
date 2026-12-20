[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$DataExecutable,
    [Parameter(Mandatory)][string]$DebugExecutable,
    [Parameter(Mandatory)][string]$ReleaseExecutable,
    [string]$AuthFixtureExecutable,
    [switch]$VerifyAuthHandoff,
    [switch]$VerifyAuthKick,
    [switch]$VerifySavedDestinationEdits,
    [switch]$VerifySavedDestinationCreate,
    [switch]$VerifySavedPositionTravel,
    [switch]$VerifyCharacterCreate,
    [switch]$VerifyMailboxList,
    [switch]$VerifyMailboxBody,
    [switch]$VerifyMailboxDelete,
    [switch]$VerifyMailboxAttachment,
    [switch]$VerifyMailboxReturn,
    [switch]$VerifyMailboxClaim,
    [switch]$VerifyMailboxSend,
    [switch]$VerifyMailboxAttachmentSend,
    [switch]$VerifyFriendRoster,
    [switch]$VerifyFriendRemoval,
    [switch]$VerifyFriendAddition,
    [switch]$VerifyShortcutPreferences,
    [switch]$VerifyHpRefresh,
    [switch]$VerifyMpRefresh,
    [switch]$VerifyPayableMailboxClaim,
    [switch]$VerifyPricedMailboxSale,
    [switch]$VerifyProceedsRedemption,
    [switch]$VerifyMailboxStackAttachments,
    [switch]$VerifyPartialStorage,
    [switch]$VerifyStatAllocation,
    [switch]$VerifySkillProgression,
    [switch]$VerifyVitalityProgression,
    [switch]$VerifyGenericSkillProgression,
    [switch]$VerifyWeaponLoad,
    [switch]$VerifyManualEquipment,
    [switch]$VerifyMonsterExperience,
    [switch]$VerifyThunder,
    [switch]$VerifyGroundItems,
    [switch]$VerifyMonsterMoney,
    [switch]$VerifyMonsterAcquisition,
    [switch]$VerifyNpcMerchant,
    [switch]$VerifyItemDrop,
    [switch]$VerifyQuestInteraction,
    [switch]$VerifyArmor,
    [switch]$VerifyShieldTwoHand,
    [switch]$VerifyQuestPointRewards,
    [switch]$VerifyQuestExperience,
    [switch]$VerifyLearnedBlocking,
    [switch]$VerifyQuestTeleport,
    [switch]$VerifyUpperSlash,
    [switch]$VerifyMageFire,
    [switch]$VerifyQuestGeneralState,
    [switch]$VerifyPlayerAutosave,
    [switch]$VerifyPlayerTrade,
    [switch]$VerifyPlayerCombat,
    [switch]$VerifyPlayerLethal,
    [switch]$VerifyPkVictimSql,
    [switch]$VerifyPkDropSql,
    [switch]$VerifyPrivateShop,
    [switch]$VerifyKnightPhysicalPassive,
    [switch]$VerifyKnightFatalPassiveSql,
    [switch]$VerifyPartyExperience,
    [switch]$VerifyEquipmentTransfers,
    [switch]$VerifyMagePlayerFire,
    [switch]$VerifyMageHealingSql,
    [switch]$VerifyCocoonTransformSql,
    [switch]$VerifyArcherBow,
    [switch]$VerifyItemDestruction,
    [switch]$VerifyPartyLoot,
    [switch]$MentoringSettlement,
    [switch]$VerifyArcherPassive,
    [switch]$VerifyBatchStorage,
    [switch]$VerifyItemOperation57,
    [switch]$VerifyItemProtection99,
    [switch]$VerifyItemCharming,
    [switch]$VerifyItemPrefixChange,
    [switch]$VerifyOrnament,
    [switch]$VerifyOrnamentModifiers,
    [switch]$VerifyGuildEntry,
    [switch]$VerifyGuildRankPermissions,
    [switch]$VerifyGuildExperience,
    [switch]$VerifyGuildRename,
    [switch]$VerifyGuildAppointment,
    [switch]$VerifyPlayerRename,
    [switch]$VerifyPaidDeathBuff,
    [switch]$VerifyPaidEpochPotion,
    [switch]$VerifyAuthReward,
    [ValidateSet(30,31,32)][int]$PaidEpochPotionType=30,
    [switch]$VerifyPaidSelfRevival,
    [ValidateSet(80,100)][int]$PaidSelfRevivalPercent=100,
    [switch]$VerifyEventExchange,
    [switch]$VerifySponsorEvent,
    [switch]$VerifyDiceEvent,
    [switch]$VerifyAppearanceEvent,
    [switch]$VerifyGearPrefixes,
    [switch]$VerifyGeneratedQuest,
    [ValidateSet('weapon','armor','general','questcommon','questcommon-paid-country2','money-new','money-merge','nonplural-chain')][string]$GeneratedQuestProfile = 'general',
    [switch]$VerifyGuildSecession,
    [switch]$VerifyGuildMemberRemoval,
    [switch]$VerifyGuildDissolution,
    [switch]$VerifyGuildCreation,
    [switch]$VerifyMentoringSql,
    [switch]$VerifyPaidChat,
    [switch]$VerifyGuildAllianceSql,
    [switch]$VerifyAllianceFormationSql,
    [switch]$VerifyGeneratedGearLoot,
    [ValidateSet('zero','missing')][string]$GeneratedGearLootProfile = 'zero',
    [switch]$VerifyGuildInvitation,
    [switch]$VerifyPairedPvp,
    [ValidateSet('lifecycle','defeat')][string]$PairedPvpProfile = 'lifecycle',
    [switch]$VerifyCooking,
    [ValidateSet('mode0-single','mode1-free')][string]$CookingProfile='mode0-single',
    [switch]$VerifyStatRespec,
    [ValidateSet('361','501','none')][string]$StatRespecProfile='361',
    [switch]$VerifySkillReset,
    [ValidateSet('bulk','fallback','cascade','baseline4')][string]$SkillResetProfile='bulk',
    [switch]$VerifySpecialtyChange,
    [ValidateSet('archer-even','archer-odd','archer-repeat')][string]$SpecialtyChangeProfile='archer-even',
    [switch]$VerifyItemEnforceMix,
    [ValidateSet('enforce-success','enforce-failure','mix-success','mix-failure','alternate-success','alternate-failure','enhancement')][string]$ItemEnforceMixProfile='enforce-success',
    [switch]$VerifyRewardBoxes,
    [ValidateSet('small-regular','small-alternate','large-regular','large-alternate')][string]$RewardBoxesProfile='small-regular',
    [switch]$VerifyMora,
    [ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$MoraProfile='query-created',
    [switch]$VerifyDataSqlAudit
)

$ErrorActionPreference = 'Stop'
if ($VerifyKnightFatalPassiveSql) {
    if ($VerifyDataSqlAudit) { throw 'Fatal passive SQL audit mode is not yet supported.' }
    if ($VerifyKnightPhysicalPassive) { throw 'Run fatal and physical passive cases separately.' }
    $otherFatalModes=@($PSBoundParameters.Keys|Where-Object { $_.StartsWith('Verify') -and $_ -notin @('VerifyKnightFatalPassiveSql','VerifyDataSqlAudit') })
    if ($otherFatalModes.Count -or !$AuthFixtureExecutable) { throw 'Fatal passive SQL requires a separate catalog and Auth fixture.' }
    $VerifyKnightPhysicalPassive=[switch]::new($true)
}
if ($VerifyPkDropSql) { $VerifyPkVictimSql=[switch]::new($true) }
if ($VerifyPkVictimSql) {
    if ($VerifyDataSqlAudit) { throw 'PK-victim SQL audit mode is not yet implemented.' }
    if ($VerifyPlayerLethal) { throw 'Run PK-victim SQL separately from neutral lethal verification.' }
    $otherPkModes=@($PSBoundParameters.Keys|Where-Object { $_.StartsWith('Verify') -and $_ -notin @('VerifyPkVictimSql','VerifyPkDropSql','VerifyDataSqlAudit') })
    if ($otherPkModes.Count) { throw 'PK-victim SQL requires a separate disposable catalog.' }
    $VerifyPlayerLethal=[switch]::new($true)
}

if ($MentoringSettlement -and (!$VerifyPartyLoot -or !$VerifyDataSqlAudit)) { throw '-MentoringSettlement requires -VerifyPartyLoot and -VerifyDataSqlAudit.' }
if($VerifyMageHealingSql){$VerifyMagePlayerFire=[switch]::new($true)}
if($VerifyCocoonTransformSql -and $VerifyMageHealingSql){throw 'Run cocoon and healing SQL cases independently.'}
if($VerifyCocoonTransformSql){$VerifyMagePlayerFire=[switch]::new($true)}
if($PSBoundParameters.ContainsKey('MoraProfile') -and !$VerifyMora){throw '-MoraProfile requires -VerifyMora.'}
$MoraProfile=$MoraProfile.ToLowerInvariant()
if($VerifyMora -and !$VerifyDataSqlAudit){throw 'Mora SQL requires -VerifyDataSqlAudit.'}
if($PSBoundParameters.ContainsKey('RewardBoxesProfile') -and !$VerifyRewardBoxes){throw '-RewardBoxesProfile requires -VerifyRewardBoxes.'}
$RewardBoxesProfile=$RewardBoxesProfile.ToLowerInvariant()
if($VerifyRewardBoxes -and !$VerifyDataSqlAudit){throw 'Reward boxes SQL requires -VerifyDataSqlAudit.'}
if($PSBoundParameters.ContainsKey('GeneratedQuestProfile') -and !$VerifyGeneratedQuest){throw '-GeneratedQuestProfile requires -VerifyGeneratedQuest.'}
$GeneratedQuestProfile=$GeneratedQuestProfile.ToLowerInvariant()
$paidCountryTwoGeneratedQuest = $VerifyGeneratedQuest -and $GeneratedQuestProfile -ceq 'questcommon-paid-country2'
if ($paidCountryTwoGeneratedQuest -and !$VerifyDataSqlAudit) { throw 'Paid country-2 generated quest requires -VerifyDataSqlAudit.' }
if($PSBoundParameters.ContainsKey('GeneratedGearLootProfile') -and !$VerifyGeneratedGearLoot){throw '-GeneratedGearLootProfile requires -VerifyGeneratedGearLoot.'}
$GeneratedGearLootProfile=$GeneratedGearLootProfile.ToLowerInvariant()
if($PSBoundParameters.ContainsKey('PairedPvpProfile') -and !$VerifyPairedPvp){throw '-PairedPvpProfile requires -VerifyPairedPvp.'}
$PairedPvpProfile=$PairedPvpProfile.ToLowerInvariant()
if($PSBoundParameters.ContainsKey('CookingProfile') -and !$VerifyCooking){throw '-CookingProfile requires -VerifyCooking.'}
if($PSBoundParameters.ContainsKey('StatRespecProfile') -and !$VerifyStatRespec){throw '-StatRespecProfile requires -VerifyStatRespec.'}
$CookingProfile=$CookingProfile.ToLowerInvariant()
$StatRespecProfile=$StatRespecProfile.ToLowerInvariant()
if($PSBoundParameters.ContainsKey('SkillResetProfile') -and !$VerifySkillReset){throw '-SkillResetProfile requires -VerifySkillReset.'}
if($PSBoundParameters.ContainsKey('SpecialtyChangeProfile') -and !$VerifySpecialtyChange){throw '-SpecialtyChangeProfile requires -VerifySpecialtyChange.'}
$SkillResetProfile=$SkillResetProfile.ToLowerInvariant()
$SpecialtyChangeProfile=$SpecialtyChangeProfile.ToLowerInvariant()
if($PSBoundParameters.ContainsKey('ItemEnforceMixProfile') -and !$VerifyItemEnforceMix){throw '-ItemEnforceMixProfile requires -VerifyItemEnforceMix.'}
$ItemEnforceMixProfile=$ItemEnforceMixProfile.ToLowerInvariant()
if(($VerifySkillReset-or$VerifySpecialtyChange-or$VerifyItemEnforceMix)-and!$VerifyDataSqlAudit){throw 'Skill/specialty/recipe SQL modes require -VerifyDataSqlAudit for exact nine-field audits.'}
foreach($independentMode in @('VerifyGuildEntry','VerifyGuildRankPermissions','VerifyGuildExperience','VerifyGuildRename','VerifyGuildAppointment','VerifyPlayerRename','VerifyPaidDeathBuff','VerifyPaidEpochPotion','VerifyAuthReward','VerifyPaidSelfRevival','VerifyEventExchange','VerifySponsorEvent','VerifyDiceEvent','VerifyAppearanceEvent','VerifyGearPrefixes','VerifyGeneratedQuest','VerifyGuildSecession','VerifyGuildMemberRemoval','VerifyGuildDissolution','VerifyGuildCreation','VerifyMentoringSql','VerifyPaidChat','VerifyGuildAllianceSql','VerifyAllianceFormationSql','VerifyGeneratedGearLoot','VerifyPairedPvp','VerifyGuildInvitation','VerifyCooking','VerifyStatRespec','VerifySkillReset','VerifySpecialtyChange','VerifyItemEnforceMix','VerifyRewardBoxes','VerifyMora')) {
    if(Get-Variable -Name $independentMode -ValueOnly) {
        if(!$AuthFixtureExecutable){throw "$independentMode requires -AuthFixtureExecutable."}
        $others=@($PSBoundParameters.Keys|Where-Object{$_.StartsWith('Verify') -and $_ -notin @($independentMode,'VerifyDataSqlAudit')})
        if($others.Count){throw "$independentMode uses an independent catalog and clock; run it as a separate gameplay group."}
    }
}
if ($VerifyAuthReward) { if (!$VerifyDataSqlAudit) { throw 'VerifyAuthReward requires -VerifyDataSqlAudit.' }; $VerifyPaidEpochPotion = [switch]::new($true); $PaidEpochPotionType = 30 }
if ($VerifyPaidSelfRevival -or $VerifyPaidEpochPotion) { $VerifyPaidDeathBuff = [switch]::new($true) }
if ($VerifyGuildRankPermissions) { $VerifyGuildEntry = [switch]::new($true) }
if ($VerifyGuildExperience) { $VerifyGuildEntry = [switch]::new($true) }
if ($VerifyGuildRename) { $VerifyGuildEntry = [switch]::new($true) }
if ($VerifyGuildAppointment) { $VerifyGuildEntry = [switch]::new($true) }
if ($VerifyAllianceFormationSql) { $VerifyGuildSecession = [switch]::new($true) }
if ($VerifyGuildAllianceSql) { $VerifyGuildSecession = [switch]::new($true) }
if ($VerifyPaidChat) { $VerifyGuildSecession = [switch]::new($true) }
if ($VerifyMentoringSql) { $VerifyGuildCreation = [switch]::new($true) }
if ($VerifyGuildCreation) { $VerifyGuildSecession = [switch]::new($true) }
if ($VerifyGuildDissolution) { $VerifyGuildMemberRemoval = [switch]::new($true) }
if ($VerifyGuildMemberRemoval) { $VerifyGuildSecession = [switch]::new($true) }
if ($VerifyOrnamentModifiers) { $VerifyOrnament = [switch]::new($true) }
if ($VerifyOrnament) {
    if (!$AuthFixtureExecutable) { throw 'Ornament selection reload requires -AuthFixtureExecutable.' }
    $otherOrnamentOptions=@($PSBoundParameters.Keys|Where-Object{$_.StartsWith('Verify') -and $_ -notin @('VerifyOrnament','VerifyOrnamentModifiers','VerifyDataSqlAudit')})
    if ($otherOrnamentOptions.Count) { throw 'Ornament uses an independent item catalog and clock. Run -VerifyOrnament as a separate gameplay group.' }
}
if ($VerifyItemCharming) {
    if (!$AuthFixtureExecutable) { throw 'Charm82 selection reload requires -AuthFixtureExecutable.' }
    $otherCharmOptions=@($PSBoundParameters.Keys|Where-Object{$_.StartsWith('Verify') -and $_ -notin @('VerifyItemCharming','VerifyDataSqlAudit')})
    if ($otherCharmOptions.Count) { throw 'Charm82 uses an independent charm catalog and clock. Run -VerifyItemCharming as a separate gameplay group.' }
}
if ($VerifyItemPrefixChange) {
    if (!$AuthFixtureExecutable) { throw 'Prefix88 selection reload requires -AuthFixtureExecutable.' }
    $otherPrefixOptions=@($PSBoundParameters.Keys|Where-Object{$_.StartsWith('Verify') -and $_ -notin @('VerifyItemPrefixChange','VerifyDataSqlAudit')})
    if ($otherPrefixOptions.Count) { throw 'Prefix88 uses an independent signed-prefix catalog and clock. Run -VerifyItemPrefixChange as a separate gameplay group.' }
}
if($VerifyArcherPassive -and ($VerifyArcherBow -or $VerifyPartyLoot -or $VerifyPartyExperience -or $VerifyMageFire -or $VerifyPlayerCombat -or $VerifyPlayerLethal -or $VerifyKnightPhysicalPassive -or $VerifyMonsterExperience -or $VerifyThunder -or $VerifyGroundItems -or $VerifyMonsterMoney -or $VerifyMonsterAcquisition -or $VerifyQuestGeneralState -or $VerifyPlayerAutosave)){
    throw 'Archer passive uses a separate seeded bow arena/clock; run it separately from other combat/timer fixture groups.'
}
. (Join-Path $PSScriptRoot '../parity/BootstrapTestSupport.ps1')
. (Join-Path $PSScriptRoot '../shared/TestProcessPolicy.ps1')
if($VerifyItemOperation57-and($VerifyItemProtection99-or$VerifyBatchStorage-or$VerifyArcherPassive-or$VerifyArcherBow-or$VerifyPartyLoot-or$VerifyPartyExperience-or$VerifyMagePlayerFire-or$VerifyMageFire-or$VerifyPlayerCombat-or$VerifyPlayerLethal-or$VerifyPlayerTrade-or$VerifyPrivateShop-or$VerifyEquipmentTransfers-or$VerifyItemDestruction-or$VerifyArmor-or$VerifyShieldTwoHand-or$VerifyWeaponLoad-or$VerifyManualEquipment-or$VerifyMonsterExperience-or$VerifyThunder-or$VerifyGroundItems-or$VerifyMonsterMoney-or$VerifyMonsterAcquisition-or$VerifyQuestGeneralState-or$VerifyPlayerAutosave)){
    throw 'Item operation57 uses an independent repair item catalog and clock. Run -VerifyItemOperation57 as a separate gameplay group.'
}
if($VerifyItemOperation57-and!$AuthFixtureExecutable){throw 'Item operation57 selection reload requires -AuthFixtureExecutable.'}
if ($VerifyItemProtection99 -and ($VerifyItemOperation57 -or $VerifyBatchStorage -or $VerifyArcherPassive -or $VerifyArcherBow -or $VerifyPartyLoot -or $VerifyPartyExperience -or $VerifyMagePlayerFire -or $VerifyMageFire -or $VerifyPlayerCombat -or $VerifyPlayerLethal -or $VerifyPlayerTrade -or $VerifyPrivateShop -or $VerifyEquipmentTransfers -or $VerifyItemDestruction -or $VerifyArmor -or $VerifyShieldTwoHand -or $VerifyWeaponLoad -or $VerifyManualEquipment -or $VerifyMonsterExperience -or $VerifyThunder -or $VerifyGroundItems -or $VerifyMonsterMoney -or $VerifyMonsterAcquisition -or $VerifyQuestGeneralState -or $VerifyPlayerAutosave)) {
    throw 'Protection99 uses an independent positive item catalog and clock. Run -VerifyItemProtection99 as a separate gameplay group.'
}
if ($VerifyItemProtection99 -and !$AuthFixtureExecutable) { throw 'Protection99 selection reload requires -AuthFixtureExecutable.' }

if ($VerifyMonsterAcquisition -and ($VerifyMonsterExperience -or $VerifyThunder -or $VerifyGroundItems -or $VerifyMonsterMoney)) {
    throw 'The acquisition fixture uses an independently seeded monster arena. Run -VerifyMonsterAcquisition separately from the other monster-flow switches.'
}

if ($VerifyBatchStorage -and ($VerifyPartialStorage -or $VerifyEquipmentTransfers -or $VerifyItemDestruction -or
    $VerifyPlayerTrade -or $VerifyPrivateShop -or $VerifyArmor -or $VerifyShieldTwoHand -or $VerifyPartyExperience -or
    $VerifyPartyLoot -or $VerifyArcherBow -or $VerifyArcherPassive -or $VerifyMageFire -or $VerifyMagePlayerFire -or $VerifyPlayerCombat -or $VerifyPlayerLethal -or
    $VerifyQuestGeneralState -or $VerifyPlayerAutosave)) {
    throw 'Batch storage uses a separate rich-prefix/quantity/Money catalog and controlled clock. Run -VerifyBatchStorage as its own authored group.'
}
if ($VerifyMagePlayerFire -and ($VerifyMageFire -or $VerifyPlayerCombat -or $VerifyPlayerLethal -or $VerifyPrivateShop -or
    $VerifyUpperSlash -or $VerifyKnightPhysicalPassive -or $VerifyPartyExperience -or $VerifyArcherBow -or
    $VerifyPlayerAutosave -or $VerifyMonsterExperience -or $VerifyThunder -or $VerifyLearnedBlocking -or $VerifyEquipmentTransfers)) {
    throw 'Player Fire uses its own authored skill catalog, PK calendar and controlled combat clock. Run -VerifyMagePlayerFire as a separate group.'
}
if ($VerifyArcherBow -and ($VerifyMonsterExperience -or $VerifyThunder -or $VerifyGroundItems -or
    $VerifyMonsterMoney -or $VerifyMonsterAcquisition -or $VerifyArmor -or $VerifyShieldTwoHand -or
    $VerifyLearnedBlocking -or $VerifyUpperSlash -or $VerifyMageFire -or $VerifyQuestGeneralState -or $VerifyPlayerAutosave -or $VerifyPartyExperience -or $VerifyPartyLoot)) {
    throw 'Archer bow uses its own seeded monster arena and clock. Run -VerifyArcherBow separately from other combat/timer fixture groups.'
}

if ($VerifyPartyLoot -and ($VerifyMonsterExperience -or $VerifyThunder -or $VerifyGroundItems -or
    $VerifyMonsterMoney -or $VerifyMonsterAcquisition -or $VerifyArmor -or $VerifyShieldTwoHand -or
    $VerifyLearnedBlocking -or $VerifyUpperSlash -or $VerifyMageFire -or $VerifyQuestGeneralState -or
    $VerifyPlayerAutosave -or $VerifyPartyExperience -or $VerifyArcherBow)) {
    throw 'Party loot uses its own seeded kill/drop clock. Run -VerifyPartyLoot separately from the other combat/timer groups.'
}

if ($VerifyPlayerCombat -and $VerifyPlayerLethal) {
    throw 'Lethal and nonlethal combat use different authored sword catalogs and the same identities. Run them separately.'
}

if ($VerifyItemDestruction -and ($VerifyEquipmentTransfers -or $VerifyPlayerTrade -or $VerifyPrivateShop -or $VerifyArmor -or $VerifyShieldTwoHand)) {
    throw 'Item destruction defines Prefix7 and its own deletion audits. Run it separately from equipment transfer, trade, shop and unknown-prefix armor groups.'
}

if ($VerifyEquipmentTransfers -and ($VerifyPlayerTrade -or $VerifyPrivateShop)) {
    throw 'Equipment-transfer audit rows have their own nine-class catalog. Run -VerifyEquipmentTransfers separately from the inherited General trade/shop audit groups.'
}

if ($VerifyPrivateShop -and $VerifyPlayerTrade) {
    throw 'The shop foreign-prefix fallback fixture requires Prefix7 to remain undefined; run -VerifyPrivateShop separately from -VerifyPlayerTrade.'
}
if ($VerifyPlayerTrade -and ($VerifyArmor -or $VerifyShieldTwoHand)) {
    throw 'The trade fixture defines Prefix7; the armor fixtures deliberately leave Prefix7 undefined to verify fallback. Run -VerifyPlayerTrade separately from -VerifyArmor and -VerifyShieldTwoHand.'
}

if ($VerifyQuestGeneralState -and ($VerifyMonsterExperience -or $VerifyThunder -or $VerifyGroundItems -or
    $VerifyMonsterMoney -or $VerifyMonsterAcquisition -or $VerifyArmor -or $VerifyShieldTwoHand -or
    $VerifyLearnedBlocking -or $VerifyUpperSlash -or $VerifyMageFire)) {
    throw 'The FishTrap fixture requires its own seeded world. Run -VerifyQuestGeneralState separately from monster-arena switches; -VerifyPlayerAutosave can share its group.'
}

$dataPath = (Get-Item -LiteralPath $DataExecutable).FullName
$authPath = if ($AuthFixtureExecutable) { (Get-Item -LiteralPath $AuthFixtureExecutable).FullName }
if ($VerifyDataSqlAudit -and (!$authPath -or !($VerifyItemDrop -or $VerifyNpcMerchant -or $VerifyQuestInteraction -or $VerifyArmor -or $VerifyShieldTwoHand -or $VerifyQuestPointRewards -or $VerifyQuestExperience -or $VerifyLearnedBlocking -or $VerifyQuestTeleport -or $VerifyUpperSlash -or $VerifyMageFire -or $VerifyQuestGeneralState -or $VerifyPlayerAutosave -or $VerifyPlayerTrade -or $VerifyPlayerCombat -or $VerifyPlayerLethal -or $VerifyPrivateShop -or $VerifyKnightPhysicalPassive -or $VerifyPartyExperience -or $VerifyEquipmentTransfers -or $VerifyArcherBow -or $VerifyItemDestruction -or $VerifyMagePlayerFire -or $VerifyPartyLoot -or $VerifyArcherPassive -or $VerifyBatchStorage -or $VerifyItemOperation57 -or $VerifyItemProtection99 -or $VerifyItemCharming -or $VerifyItemPrefixChange -or $VerifyOrnament -or $VerifyGuildEntry -or $VerifyGearPrefixes -or $VerifyGeneratedQuest -or $VerifyGuildSecession -or $VerifyGeneratedGearLoot -or $VerifyPairedPvp -or $VerifyGuildInvitation -or $VerifyCooking -or $VerifyStatRespec -or $VerifySkillReset -or $VerifySpecialtyChange -or $VerifyItemEnforceMix -or
    $VerifyAuthReward -or $VerifyRewardBoxes -or $VerifyMora -or $VerifyPlayerRename -or
    $VerifyPaidDeathBuff -or $VerifyEventExchange -or $VerifySponsorEvent -or $VerifyDiceEvent -or $VerifyAppearanceEvent))) {
    throw 'SQL audit verification requires -AuthFixtureExecutable and an audit-supported gameplay mode, including -VerifyRewardBoxes or -VerifyMora.'
}
if (($VerifyAuthHandoff -or $VerifyAuthKick -or $VerifyPlayerAutosave -or $VerifyPlayerTrade -or $VerifyPlayerCombat -or $VerifyPlayerLethal -or $VerifyPrivateShop -or $VerifyKnightPhysicalPassive -or $VerifyPartyExperience -or $VerifyEquipmentTransfers -or $VerifyArcherBow -or $VerifyItemDestruction -or $VerifyMagePlayerFire -or $VerifyPartyLoot -or $VerifyArcherPassive -or $VerifyBatchStorage) -and !$authPath) {
    throw 'Auth handoff, kick and autosave verification require -AuthFixtureExecutable.'
}
if ($VerifyAuthHandoff) {
    . (Join-Path $PSScriptRoot 'AuthHandoffRelay.ps1')
}
if ($VerifyStatAllocation) {
    . (Join-Path $PSScriptRoot 'StatAllocationFixture.ps1')
}
if ($VerifySkillProgression) {
    . (Join-Path $PSScriptRoot 'SkillProgressionFixture.ps1')
}
if ($VerifyVitalityProgression) {
    . (Join-Path $PSScriptRoot 'VitalityProgressionFixture.ps1')
}
if ($VerifyGenericSkillProgression) {
    . (Join-Path $PSScriptRoot 'GenericSkillProgressionFixture.ps1')
}
$exerciseWeaponLoad = $VerifyWeaponLoad -or $VerifyManualEquipment
if ($exerciseWeaponLoad) {
    . (Join-Path $PSScriptRoot 'WeaponLoadFixture.ps1')
}
if ($VerifyMonsterExperience) {
    . (Join-Path $PSScriptRoot 'MonsterExperienceFixture.ps1')
}
if ($VerifyThunder) {
    . (Join-Path $PSScriptRoot 'ThunderFixture.ps1')
}
if ($VerifyGroundItems) {
    . (Join-Path $PSScriptRoot 'GroundItemFixture.ps1')
}
if ($VerifyMonsterMoney) {
    . (Join-Path $PSScriptRoot 'MonsterMoneyFixture.ps1')
}
if ($VerifyMonsterAcquisition) {
    . (Join-Path $PSScriptRoot 'MonsterAcquisitionFixture.ps1')
}
if ($VerifyNpcMerchant) {
    . (Join-Path $PSScriptRoot 'NpcMerchantFixture.ps1')
}
if ($VerifyItemDrop) { . (Join-Path $PSScriptRoot 'ItemDropFixture.ps1') }
if ($VerifyQuestInteraction) { . (Join-Path $PSScriptRoot 'QuestFixture.ps1') }
if ($VerifyArmor) { . (Join-Path $PSScriptRoot 'ArmorFixture.ps1') }
if ($VerifyShieldTwoHand) { . (Join-Path $PSScriptRoot 'ShieldFixture.ps1') }
if ($VerifyQuestPointRewards) { . (Join-Path $PSScriptRoot 'QuestPointFixture.ps1') }
if ($VerifyQuestExperience) { . (Join-Path $PSScriptRoot 'QuestExperienceFixture.ps1') }
if ($VerifyLearnedBlocking) { . (Join-Path $PSScriptRoot 'BlockFixture.ps1') }
if ($VerifyQuestTeleport) { . (Join-Path $PSScriptRoot 'QuestTeleportFixture.ps1') }
if ($VerifyUpperSlash) { . (Join-Path $PSScriptRoot 'UpperSlashFixture.ps1') }
if ($VerifyMageFire) { . (Join-Path $PSScriptRoot 'MageFireFixture.ps1') }
if ($VerifyQuestGeneralState) { . (Join-Path $PSScriptRoot 'QuestGeneralStateFixture.ps1') }
if ($VerifyPlayerAutosave) { . (Join-Path $PSScriptRoot 'PlayerAutosaveFixture.ps1') }
if ($VerifyPlayerTrade) { . (Join-Path $PSScriptRoot 'PlayerTradeFixture.ps1') }
if ($VerifyPlayerCombat) { . (Join-Path $PSScriptRoot 'PlayerCombatFixture.ps1') }
if ($VerifyPlayerLethal) { . (Join-Path $PSScriptRoot 'PlayerLethalFixture.ps1') }
if ($VerifyPrivateShop) { . (Join-Path $PSScriptRoot 'PrivateShopFixture.ps1') }
if ($VerifyArcherPassive) { . (Join-Path $PSScriptRoot 'ArcherPassiveFixture.ps1') }
if ($VerifyKnightPhysicalPassive) { . (Join-Path $PSScriptRoot 'KnightPhysicalPassiveFixture.ps1') }
if ($VerifyPartyExperience) { . (Join-Path $PSScriptRoot 'PartyExperienceFixture.ps1') }
if ($VerifyEquipmentTransfers) { . (Join-Path $PSScriptRoot 'EquipmentTransferFixture.ps1') }
if ($VerifyMagePlayerFire) { . (Join-Path $PSScriptRoot 'MagePlayerFireFixture.ps1') }
if ($VerifyMageHealingSql) { . (Join-Path $PSScriptRoot 'MageHealingSqlFixture.ps1') }
if ($VerifyCocoonTransformSql) { . (Join-Path $PSScriptRoot 'CocoonTransformSqlFixture.ps1') }
if ($VerifyArcherBow) { . (Join-Path $PSScriptRoot 'ArcherBowFixture.ps1') }
if ($VerifyItemDestruction) { . (Join-Path $PSScriptRoot 'ItemDestructionFixture.ps1') }
if ($VerifyItemOperation57) { . (Join-Path $PSScriptRoot 'ItemOperation57Fixture.ps1') }
if ($VerifyItemProtection99) { . (Join-Path $PSScriptRoot 'Protection99Fixture.ps1') }
if ($VerifyItemCharming) { . (Join-Path $PSScriptRoot 'Charm82Fixture.ps1') }
if ($VerifyItemPrefixChange) { . (Join-Path $PSScriptRoot 'Prefix88Fixture.ps1') }
if ($VerifyOrnament) { . (Join-Path $PSScriptRoot 'OrnamentFixture.ps1') }
if ($VerifyGuildEntry) { . (Join-Path $PSScriptRoot 'GuildEntryFixture.ps1') }
if ($VerifyGuildRankPermissions) { . (Join-Path $PSScriptRoot 'GuildRankPermissionsFixture.ps1') }
if ($VerifyGuildExperience) { . (Join-Path $PSScriptRoot 'GuildExperienceFixture.ps1') }
if ($VerifyGuildRename) { . (Join-Path $PSScriptRoot 'GuildRenameFixture.ps1') }
if ($VerifyGuildAppointment) { . (Join-Path $PSScriptRoot 'GuildAppointmentFixture.ps1') }
if ($VerifyPlayerRename) { . (Join-Path $PSScriptRoot 'PlayerRenameFixture.ps1') }
if ($VerifyPaidDeathBuff) { . (Join-Path $PSScriptRoot 'PaidDeathBuffFixture.ps1') }
if ($VerifyPaidSelfRevival) { . (Join-Path $PSScriptRoot 'PaidSelfRevivalSqlFixture.ps1') }
if ($VerifyPaidEpochPotion) { . (Join-Path $PSScriptRoot 'PaidEpochPotionSqlFixture.ps1') }
if ($VerifyAuthReward) { . (Join-Path $PSScriptRoot 'AuthRewardSqlFixture.ps1') }
if ($VerifyEventExchange) { . (Join-Path $PSScriptRoot 'EventExchangeFixture.ps1') }
if ($VerifySponsorEvent) { . (Join-Path $PSScriptRoot 'SponsorEventFixture.ps1') }
if ($VerifyDiceEvent) { . (Join-Path $PSScriptRoot 'DiceEventFixture.ps1') }
if ($VerifyAppearanceEvent) { . (Join-Path $PSScriptRoot 'AppearanceEventFixture.ps1') }
if ($VerifyGearPrefixes) { . (Join-Path $PSScriptRoot 'GearPrefixFixture.ps1') }
if ($VerifyGeneratedQuest) { . (Join-Path $PSScriptRoot 'GeneratedQuestFixture.ps1') }
if ($VerifyGuildSecession) { . (Join-Path $PSScriptRoot 'GuildSecessionFixture.ps1') }
if ($VerifyGuildMemberRemoval) { . (Join-Path $PSScriptRoot 'GuildRemovalFixture.ps1') }
if ($VerifyGuildDissolution) { . (Join-Path $PSScriptRoot 'GuildDissolutionFixture.ps1') }
if ($VerifyGuildCreation -or $VerifyPaidChat -or $VerifyGuildAllianceSql -or $VerifyAllianceFormationSql) { . (Join-Path $PSScriptRoot 'GuildCreationSqlFixture.ps1') }
if ($VerifyMentoringSql) { . (Join-Path $PSScriptRoot 'MentoringFixture.ps1') }
if ($VerifyAllianceFormationSql) { . (Join-Path $PSScriptRoot 'GuildAllianceFormationSqlFixture.ps1') }
if ($VerifyGuildAllianceSql) { . (Join-Path $PSScriptRoot 'GuildAllianceSqlFixture.ps1') }
if ($VerifyPaidChat) { . (Join-Path $PSScriptRoot 'PaidChatSqlFixture.ps1') }
if ($VerifyGeneratedGearLoot) { . (Join-Path $PSScriptRoot 'GeneratedGearLootFixture.ps1') }
if ($VerifyPairedPvp) { . (Join-Path $PSScriptRoot 'PairedPvpFixture.ps1') }
if ($VerifyGuildInvitation) { . (Join-Path $PSScriptRoot 'GuildInvitationFixture.ps1') }
if ($VerifyCooking) { . (Join-Path $PSScriptRoot 'CookingFixture.ps1') }
if ($VerifyStatRespec) { . (Join-Path $PSScriptRoot 'StatRespecFixture.ps1') }
if ($VerifySkillReset) { . (Join-Path $PSScriptRoot 'SkillResetFixture.ps1') }
if ($VerifySpecialtyChange) { . (Join-Path $PSScriptRoot 'SpecialtyChangeFixture.ps1') }
if ($VerifyItemEnforceMix) { . (Join-Path $PSScriptRoot 'ItemEnforceMixFixture.ps1') }
if ($VerifyRewardBoxes) { . (Join-Path $PSScriptRoot 'RewardBoxesFixture.ps1') }
if ($VerifyMora) { . (Join-Path $PSScriptRoot 'MoraFixture.ps1') }
if ($VerifyPartyLoot) { . (Join-Path $PSScriptRoot 'PartyLootFixture.ps1') }
if ($MentoringSettlement) { . (Join-Path $PSScriptRoot 'MentoringSettlementFixture.ps1') }
if ($VerifyBatchStorage) { . (Join-Path $PSScriptRoot 'BatchStorageFixture.ps1') }
$harnesses = [ordered]@{
    Debug = (Get-Item -LiteralPath $DebugExecutable).FullName
    Release = (Get-Item -LiteralPath $ReleaseExecutable).FullName
}
$imageSources = [ordered]@{DataPeer = $dataPath}
if ($authPath) { $imageSources.AuthPeer = $authPath }
$harnessRoles = [ordered]@{}
foreach ($harness in $harnesses.GetEnumerator()) {
    $configuration = Split-Path (Split-Path $harness.Value) -Leaf
    if ($configuration -notin @('Debug', 'Release')) {
        throw 'Each Main harness source must be selected from a Debug or Release build directory.'
    }
    $configuration = if ($configuration -ieq 'Debug') { 'Debug' } else { 'Release' }
    $role = 'MainConfig' + $configuration
    if ($imageSources.Contains($role) -and
        (Get-FileHash -LiteralPath $imageSources[$role]).Hash -cne (Get-FileHash -LiteralPath $harness.Value).Hash) {
        throw "Different source images cannot share the $role test-image role."
    }
    $imageSources[$role] = $harness.Value
    $harnessRoles[$harness.Key] = $role
}
$sqlcmd = (Get-Command sqlcmd -CommandType Application).Source
$sqlServer = 'lpc:.\SQLEXPRESS'
$schema = Join-Path $PSScriptRoot 'DataSessionFixture.sql'
$attachmentCount = [int]$VerifyMailboxAttachmentSend.IsPresent + [int]$VerifyPricedMailboxSale.IsPresent +
    2 * [int]$VerifyMailboxStackAttachments.IsPresent
$sendAttachment = $attachmentCount -gt 0
$exerciseMailboxList = $VerifyMailboxList -or $VerifyMailboxBody -or $VerifyMailboxDelete -or
    $VerifyMailboxAttachment -or $VerifyMailboxReturn -or $VerifyMailboxClaim -or $VerifyMailboxSend -or
    $sendAttachment -or $VerifyPayableMailboxClaim -or $VerifyProceedsRedemption
$exerciseFriendRoster = $VerifyFriendRoster -or $VerifyFriendRemoval -or $VerifyFriendAddition
$shortcutSeed = [Convert]::ToHexString([byte[]](0..39))
$shortcutSaved = [Convert]::ToHexString([byte[]](0..39 | ForEach-Object { (0xF0 + $_) -band 0xFF }))
$shortcutSentinel = '5A' * 40

function Invoke-SessionFixtureSql([string]$Database, [string[]]$Operation) {
    $rows = & $sqlcmd -S $sqlServer -E -C -l 5 -t 20 -b -h -1 -W -s '|' -w 4096 -d $Database @Operation
    if ($LASTEXITCODE -ne 0) {
        throw "SQL Server fixture command failed for ${Database}: $($rows -join [Environment]::NewLine)"
    }
    $rows
}

function Wait-SessionListener([Diagnostics.Process]$Process, [int]$Port, [string]$Peer) {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.ElapsedMilliseconds -lt 12000 -and !$Process.HasExited) {
        $listener = Get-NetTCPConnection -OwningProcess $Process.Id -LocalPort $Port -State Listen -ErrorAction SilentlyContinue
        if ($listener) { return }
        Start-Sleep -Milliseconds 100
    }
    throw "$Peer fixture process $($Process.Id) did not open loopback port $Port."
}

function New-SessionPortReservation {
    $socket = [Net.Sockets.Socket]::new([Net.Sockets.AddressFamily]::InterNetwork,
        [Net.Sockets.SocketType]::Stream, [Net.Sockets.ProtocolType]::Tcp)
    try {
        $socket.ExclusiveAddressUse = $true
        $socket.Bind([Net.IPEndPoint]::new([Net.IPAddress]::Loopback, 0))
        $socket
    } catch {
        $socket.Dispose()
        throw
    }
}

function Get-InitialFixtureWallet([int]$Attachments, [bool]$Payable) {
    $initial = if ($Attachments -gt 0) { 70 + 100 * $Attachments } else { 120 }
    $initial + 60 * [int]$Payable
}

function Run-SessionHarness([string]$Executable, [string]$Label, [string]$Directory, [int]$Port,
                            [int]$AuthPort, [string]$RelayEventPrefix, [bool]$ExerciseAuthKick,
                            [bool]$ExerciseSavedDestinationEdits, [bool]$ExerciseSavedDestinationCreate,
                            [bool]$ExerciseSavedPositionTravel, [bool]$ExerciseCharacterCreate,
                            [bool]$ExerciseMailboxList, [bool]$ExerciseMailboxBody,
                            [bool]$ExerciseMailboxDelete, [bool]$ExerciseMailboxAttachment, [bool]$ExerciseMailboxReturn,
                            [bool]$ExerciseMailboxClaim, [bool]$ExerciseMailboxSend, [bool]$ExerciseMailboxAttachmentSend,
                            [bool]$ExerciseFriendRoster, [bool]$ExerciseFriendRemoval,
                            [bool]$ExerciseFriendAddition, [bool]$ExerciseShortcutPreferences,
                            [bool]$ShortcutMissing, [bool]$ExerciseHpRefresh, [bool]$ExerciseMpRefresh, [bool]$ExercisePayableMailboxClaim,
                            [bool]$ExercisePricedMailboxSale, [bool]$ExerciseProceedsRedemption, [bool]$ExerciseStackMail,
                            [bool]$ExercisePartialStorage, [bool]$ExerciseStatAllocation, [bool]$ExerciseSkillProgression,
                            [bool]$ExerciseVitalityProgression, [bool]$ExerciseGenericSkillProgression,
                            [bool]$ExerciseWeaponLoad, [bool]$ExerciseManualEquipment, [bool]$ExerciseMonsterExperience,
                            [bool]$ExerciseThunder, [bool]$ExerciseGroundItems, [bool]$ExerciseMonsterMoney,
                            [bool]$ExerciseMonsterAcquisition, [bool]$ExerciseNpcMerchant, [bool]$ExerciseItemDrop,
                            [bool]$ExerciseQuestInteraction, [bool]$ExerciseArmor, [bool]$ExerciseShieldTwoHand, [bool]$ExerciseQuestPointRewards, [bool]$ExerciseQuestExperience, [bool]$ExerciseLearnedBlocking, [bool]$ExerciseQuestTeleport, [bool]$ExerciseUpperSlash, [bool]$ExerciseQuestGeneralState, [bool]$ExercisePlayerAutosave, [bool]$ExercisePlayerTrade, [bool]$ExercisePlayerCombat, [bool]$ExercisePlayerLethal, [bool]$ExercisePrivateShop, [bool]$ExerciseMageFire, [bool]$ExerciseKnightPhysicalPassive, [bool]$ExercisePartyExperience, [bool]$ExerciseEquipmentTransfers, [bool]$ExerciseArcherBow, [bool]$ExerciseItemDestruction, [bool]$ExerciseMagePlayerFire, [bool]$ExercisePartyLoot, [bool]$ExerciseArcherPassive, [bool]$ExerciseBatchStorage, [bool]$ExerciseItemOperation57, [bool]$ExerciseItemProtection99, [bool]$ExerciseItemCharming, [bool]$ExerciseItemPrefixChange, [bool]$ExerciseOrnament, [bool]$ExerciseOrnamentModifiers, [bool]$ExerciseGuildEntry, [bool]$ExerciseGearPrefixes, [bool]$ExerciseGeneratedQuest, [string]$GeneratedQuestProfile, [bool]$ExerciseGuildSecession, [bool]$ExerciseGeneratedGearLoot, [string]$GeneratedGearLootProfile, [bool]$ExercisePairedPvp, [string]$PairedPvpProfile, [bool]$ExerciseGuildInvitation, [bool]$ExerciseCooking, [string]$CookingProfile, [bool]$ExerciseStatRespec, [string]$StatRespecProfile, [bool]$ExerciseSkillReset, [string]$SkillResetProfile, [bool]$ExerciseSpecialtyChange, [string]$SpecialtyChangeProfile, [bool]$ExerciseItemEnforceMix, [string]$ItemEnforceMixProfile, [bool]$ExerciseRewardBoxes, [string]$RewardBoxesProfile, [bool]$ExerciseMora, [string]$MoraProfile, [bool]$ExercisePlayerRename, [bool]$ExercisePaidDeathBuff, [bool]$ExerciseEventExchange, [bool]$ExerciseDiceEvent, [bool]$ExerciseAppearanceEvent) {
    [void][IO.Directory]::CreateDirectory($Directory)
    $stdout = Join-Path $Directory 'stdout.txt'
    $stderr = Join-Path $Directory 'stderr.txt'
    $environment = @{
        MAINSVRT_TEST_DATA_PORT = [string]$Port
        MAINSVRT_TEST_AUTH_PORT = $null
        MAINSVRT_TEST_AUTH_RELAY_EVENT_PREFIX = $null
        MAINSVRT_TEST_AUTH_KICK = $null
        MAINSVRT_TEST_SAVED_DESTINATION_EDITS = $null
        MAINSVRT_TEST_SAVED_DESTINATION_CREATE = $null
        MAINSVRT_TEST_SAVED_POSITION_TRAVEL = $null
        MAINSVRT_TEST_HP_REFRESH = $null
        MAINSVRT_TEST_MP_REFRESH = $null
        MAINSVRT_TEST_CHARACTER_CREATE = $null
        MAINSVRT_TEST_ROSTER_CREATION_ONLY = $null
        MAINSVRT_TEST_MAILBOX_LIST = $null
        MAINSVRT_TEST_MAILBOX_BODY = $null
        MAINSVRT_TEST_MAILBOX_DELETE = $null
        MAINSVRT_TEST_MAILBOX_ATTACHMENT = $null
        MAINSVRT_TEST_MAILBOX_RETURN = $null
        MAINSVRT_TEST_MAILBOX_CLAIM = $null
        MAINSVRT_TEST_PAYABLE_MAILBOX_CLAIM = $null
        MAINSVRT_TEST_MAILBOX_SEND = $null
        MAINSVRT_TEST_MAILBOX_ATTACHMENT_SEND = $null
        MAINSVRT_TEST_PRICED_MAILBOX_SALE = $null
        MAINSVRT_TEST_PROCEEDS_REDEMPTION = $null
        MAINSVRT_TEST_MAILBOX_STACK_ATTACHMENTS = $null
        MAINSVRT_TEST_PARTIAL_STORAGE = $null
        MAINSVRT_TEST_STAT_ALLOCATION = $null
        MAINSVRT_TEST_SKILL_PROGRESSION = $null
        MAINSVRT_TEST_VITALITY_PROGRESSION = $null
        MAINSVRT_TEST_GENERIC_SKILL_PROGRESSION = $null
        MAINSVRT_TEST_WEAPON_PERSISTENCE = $null
        MAINSVRT_TEST_MANUAL_EQUIPMENT = $null
        MAINSVRT_TEST_MONSTER_EXPERIENCE = $null
        MAINSVRT_TEST_THUNDER = $null
        MAINSVRT_TEST_SQL_THUNDER = $null
        MAINSVRT_TEST_GROUND_ITEMS = $null
        MAINSVRT_TEST_SQL_GROUND_ITEMS = $null
        MAINSVRT_TEST_MONSTER_MONEY = $null
        MAINSVRT_TEST_SQL_MONSTER_MONEY = $null
        MAINSVRT_TEST_MONSTER_ACQUISITION = $null
        MAINSVRT_TEST_SQL_MONSTER_ACQUISITION = $null
        MAINSVRT_TEST_NPC_MERCHANT = $null
        MAINSVRT_TEST_SQL_NPC_MERCHANT = $null
        MAINSVRT_TEST_FRIEND_ROSTER = $null
        MAINSVRT_TEST_FRIEND_REMOVE = $null
        MAINSVRT_TEST_FRIEND_ADD = $null
        MAINSVRT_TEST_SHORTCUT_PREFERENCES = $null
        MAINSVRT_TEST_SHORTCUT_MISSING = $null
    }
    if ($AuthPort) { $environment.MAINSVRT_TEST_AUTH_PORT = [string]$AuthPort }
    if ($RelayEventPrefix) { $environment.MAINSVRT_TEST_AUTH_RELAY_EVENT_PREFIX = $RelayEventPrefix }
    if ($ExerciseAuthKick) { $environment.MAINSVRT_TEST_AUTH_KICK = '1' }
    if ($ExerciseSavedDestinationEdits) { $environment.MAINSVRT_TEST_SAVED_DESTINATION_EDITS = '1' }
    if ($ExerciseSavedDestinationCreate) { $environment.MAINSVRT_TEST_SAVED_DESTINATION_CREATE = '1' }
    if ($ExerciseSavedPositionTravel) { $environment.MAINSVRT_TEST_SAVED_POSITION_TRAVEL = '1' }
    if ($ExerciseHpRefresh) { $environment.MAINSVRT_TEST_HP_REFRESH = '1' }
    if ($ExerciseMpRefresh) { $environment.MAINSVRT_TEST_MP_REFRESH = '1' }
    if ($ExerciseCharacterCreate) { $environment.MAINSVRT_TEST_CHARACTER_CREATE = '1' }
    if ($ExerciseMailboxList) { $environment.MAINSVRT_TEST_MAILBOX_LIST = '1' }
    if ($ExerciseMailboxBody) { $environment.MAINSVRT_TEST_MAILBOX_BODY = '1' }
    if ($ExerciseMailboxDelete) { $environment.MAINSVRT_TEST_MAILBOX_DELETE = '1' }
    if ($ExerciseMailboxAttachment) { $environment.MAINSVRT_TEST_MAILBOX_ATTACHMENT = '1' }
    if ($ExerciseMailboxReturn) { $environment.MAINSVRT_TEST_MAILBOX_RETURN = '1' }
    if ($ExerciseMailboxClaim) { $environment.MAINSVRT_TEST_MAILBOX_CLAIM = '1' }
    if ($ExercisePayableMailboxClaim) { $environment.MAINSVRT_TEST_PAYABLE_MAILBOX_CLAIM = '1' }
    if ($ExerciseMailboxSend) { $environment.MAINSVRT_TEST_MAILBOX_SEND = '1' }
    if ($ExerciseMailboxAttachmentSend) { $environment.MAINSVRT_TEST_MAILBOX_ATTACHMENT_SEND = '1' }
    if ($ExercisePricedMailboxSale) { $environment.MAINSVRT_TEST_PRICED_MAILBOX_SALE = '1' }
    if ($ExerciseProceedsRedemption) { $environment.MAINSVRT_TEST_PROCEEDS_REDEMPTION = '1' }
    if ($ExerciseStackMail) { $environment.MAINSVRT_TEST_MAILBOX_STACK_ATTACHMENTS = '1' }
    if ($ExercisePartialStorage) { $environment.MAINSVRT_TEST_PARTIAL_STORAGE = '1' }
    if ($ExerciseStatAllocation) { $environment.MAINSVRT_TEST_STAT_ALLOCATION = '1' }
    if ($ExerciseSkillProgression) { $environment.MAINSVRT_TEST_SKILL_PROGRESSION = '1' }
    if ($ExerciseVitalityProgression) { $environment.MAINSVRT_TEST_VITALITY_PROGRESSION = '1' }
    if ($ExerciseGenericSkillProgression) { $environment.MAINSVRT_TEST_GENERIC_SKILL_PROGRESSION = '1' }
    if ($ExerciseWeaponLoad) { $environment.MAINSVRT_TEST_WEAPON_PERSISTENCE = '1' }
    if ($ExerciseManualEquipment) { $environment.MAINSVRT_TEST_MANUAL_EQUIPMENT = '1' }
    if ($ExerciseMonsterExperience) { $environment.MAINSVRT_TEST_MONSTER_EXPERIENCE = '1' }
    if ($ExerciseThunder) { $environment.MAINSVRT_TEST_SQL_THUNDER = '1' }
    if ($ExerciseGroundItems) { $environment.MAINSVRT_TEST_SQL_GROUND_ITEMS = '1' }
    if ($ExerciseMonsterMoney) { $environment.MAINSVRT_TEST_SQL_MONSTER_MONEY = '1' }
    if ($ExerciseMonsterAcquisition) { $environment.MAINSVRT_TEST_SQL_MONSTER_ACQUISITION = '1' }
    if ($ExerciseNpcMerchant) { $environment.MAINSVRT_TEST_SQL_NPC_MERCHANT = '1' }
    $environment.MAINSVRT_TEST_ITEM_DROP = $null
    $environment.MAINSVRT_TEST_SQL_ITEM_DROP = if ($ExerciseItemDrop) { '1' } else { $null }
    $environment.MAINSVRT_TEST_QUEST_INTERACTION = $null
    $environment.MAINSVRT_TEST_SQL_QUEST_INTERACTION = if ($ExerciseQuestInteraction) { '1' } else { $null }
    $environment.MAINSVRT_TEST_ARMOR = $null
    $environment.MAINSVRT_TEST_SQL_ARMOR = if ($ExerciseArmor) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SHIELD_TWOHAND = $null
    $environment.MAINSVRT_TEST_SQL_SHIELD_TWOHAND = if ($ExerciseShieldTwoHand) { '1' } else { $null }
    $environment.MAINSVRT_TEST_QUEST_EXPERIENCE = $null
    $environment.MAINSVRT_TEST_SQL_QUEST_TELEPORT = if ($ExerciseQuestTeleport) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_QUEST_EXPERIENCE = if ($ExerciseQuestExperience) { '1' } else { $null }
    $environment.MAINSVRT_TEST_QUEST_POINT_REWARDS = $null
    $environment.MAINSVRT_TEST_SQL_QUEST_POINT_REWARDS = if ($ExerciseQuestPointRewards) { '1' } else { $null }
    $environment.MAINSVRT_TEST_LEARNED_BLOCKING = $null
    $environment.MAINSVRT_TEST_SQL_QUEST_GENERAL_STATE = if ($ExerciseQuestGeneralState) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_UPPER_SLASH = if ($ExerciseUpperSlash) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_MAGE_FIRE = if ($ExerciseMageFire) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PLAYER_AUTOSAVE = if ($ExercisePlayerAutosave) { '1' } else { $null }
    $environment.MAINSVRT_TEST_PLAYER_TRADE = $null
    $environment.MAINSVRT_TEST_SQL_PLAYER_TRADE = if ($ExercisePlayerTrade) { '1' } else { $null }
    $environment.MAINSVRT_TEST_KNIGHT_PHYSICAL_PASSIVE = $null
    $environment.MAINSVRT_TEST_ARCHER_PASSIVE = $null
    $environment.MAINSVRT_TEST_SQL_ARCHER_PASSIVE = if ($ExerciseArcherPassive) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_KNIGHT_PHYSICAL_PASSIVE = if ($ExerciseKnightPhysicalPassive) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_KNIGHT_FATAL_PASSIVE = if ($VerifyKnightFatalPassiveSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_PLAYER_COMBAT = $null
    $environment.MAINSVRT_TEST_SQL_PLAYER_COMBAT = if ($ExercisePlayerCombat) { '1' } else { $null }
    $environment.MAINSVRT_TEST_PLAYER_LETHAL = $null
    $environment.MAINSVRT_TEST_SQL_PLAYER_LETHAL = if ($ExercisePlayerLethal) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PK_VICTIM = if ($VerifyPkVictimSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PK_DROP = if ($VerifyPkDropSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_PARTY_EXPERIENCE = $null
    $environment.MAINSVRT_TEST_SQL_PARTY_EXPERIENCE = if ($ExercisePartyExperience) { '1' } else { $null }
    $environment.MAINSVRT_TEST_EQUIPMENT_TRANSFERS = $null
    $environment.MAINSVRT_TEST_ARCHER_BOW = $null
    $environment.MAINSVRT_TEST_SQL_MAGE_PLAYER_FIRE = if ($ExerciseMagePlayerFire) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_MAGE_HEALING = if ($ExerciseMagePlayerFire -and $VerifyMageHealingSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_COCOON_TRANSFORM = if ($ExerciseMagePlayerFire -and $VerifyCocoonTransformSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ARCHER_BOW = if ($ExerciseArcherBow) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_EQUIPMENT_TRANSFERS = if ($ExerciseEquipmentTransfers) { '1' } else { $null }
    $environment.MAINSVRT_TEST_ITEM_DESTRUCTION = $null
    $environment.MAINSVRT_TEST_SQL_ITEM_DESTRUCTION = if ($ExerciseItemDestruction) { '1' } else { $null }
    $environment.MAINSVRT_TEST_ITEM_OPERATION57 = $null
    $environment.MAINSVRT_TEST_SQL_ITEM_OPERATION57 = if ($ExerciseItemOperation57) { '1' } else { $null }
    $environment.MAINSVRT_TEST_ITEM_PROTECTION99 = $null
    $environment.MAINSVRT_TEST_SQL_ITEM_PROTECTION99 = if ($ExerciseItemProtection99) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ITEM_CHARMING = if ($ExerciseItemCharming) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ITEM_PREFIX_CHANGE = if ($ExerciseItemPrefixChange) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ORNAMENT = if ($ExerciseOrnament) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ORNAMENT_MODIFIERS = if ($ExerciseOrnamentModifiers) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_ENTRY = if ($ExerciseGuildEntry) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_RANK_PERMISSIONS = if ($ExerciseGuildEntry -and $VerifyGuildRankPermissions) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_EXPERIENCE = if ($ExerciseGuildEntry -and $VerifyGuildExperience) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_RENAME = if ($ExerciseGuildEntry -and $VerifyGuildRename) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_APPOINTMENT = if ($ExerciseGuildEntry -and $VerifyGuildAppointment) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PLAYER_RENAME = if ($ExercisePlayerRename) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PAID_DEATH_BUFF = if ($ExercisePaidDeathBuff) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_AUTH_REWARD = if ($ExercisePaidDeathBuff -and $VerifyAuthReward) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PAID_EPOCH = if ($ExercisePaidDeathBuff -and $VerifyPaidEpochPotion) { [string]$PaidEpochPotionType } else { $null }
    $environment.MAINSVRT_TEST_SQL_SELF_REVIVAL = if ($ExercisePaidDeathBuff -and $VerifyPaidSelfRevival) { [string]$PaidSelfRevivalPercent } else { $null }
    $environment.MAINSVRT_TEST_SQL_SPONSOR_EVENT = if ($VerifySponsorEvent) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_EVENT_EXCHANGE = if ($ExerciseEventExchange) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_DICE_EVENT = if ($ExerciseDiceEvent) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_APPEARANCE_EVENT = if ($ExerciseAppearanceEvent) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GEAR_PREFIXES = if ($ExerciseGearPrefixes) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GENERATED_GEAR_LOOT = if ($ExerciseGeneratedGearLoot) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GENERATED_GEAR_LOOT_PROFILE = if ($ExerciseGeneratedGearLoot) { $GeneratedGearLootProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_PAIRED_PVP = if ($ExercisePairedPvp) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PAIRED_PVP_PROFILE = if ($ExercisePairedPvp) { $PairedPvpProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_INVITATION = if ($ExerciseGuildInvitation) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_COOKING = if ($ExerciseCooking) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_COOKING_PROFILE = if ($ExerciseCooking) { $CookingProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_STAT_RESPEC = if ($ExerciseStatRespec) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_STAT_RESPEC_PROFILE = if ($ExerciseStatRespec) { $StatRespecProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_SKILL_RESET = if ($ExerciseSkillReset) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_SKILL_RESET_PROFILE = if ($ExerciseSkillReset) { $SkillResetProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_SPECIALTY_CHANGE = if ($ExerciseSpecialtyChange) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_SPECIALTY_CHANGE_PROFILE = if ($ExerciseSpecialtyChange) { $SpecialtyChangeProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_ITEM_ENFORCE_MIX = if ($ExerciseItemEnforceMix) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_REWARD_BOXES = if ($ExerciseRewardBoxes) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_MORA = if ($ExerciseMora) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ITEM_ENFORCE_MIX_PROFILE = if ($ExerciseItemEnforceMix) { $ItemEnforceMixProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_REWARD_BOXES_PROFILE = if ($ExerciseRewardBoxes) { $RewardBoxesProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_MORA_PROFILE = if ($ExerciseMora) { $MoraProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_GENERATED_QUEST = if ($ExerciseGeneratedQuest) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GENERATED_QUEST_PROFILE = if ($ExerciseGeneratedQuest) { $GeneratedQuestProfile } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_SECESSION = if ($ExerciseGuildSecession) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_CREATION = if ($ExerciseGuildSecession -and $VerifyGuildCreation) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_MENTORING = if ($ExerciseGuildSecession -and $VerifyMentoringSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PAID_CHAT = if ($ExerciseGuildSecession -and $VerifyPaidChat) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_ALLIANCE = if ($ExerciseGuildSecession -and $VerifyGuildAllianceSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_ALLIANCE_FORMATION = if ($ExerciseGuildSecession -and $VerifyAllianceFormationSql) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_REMOVAL = if ($ExerciseGuildSecession -and $VerifyGuildMemberRemoval -and -not $VerifyGuildDissolution) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_GUILD_DISSOLUTION = if ($ExerciseGuildSecession -and $VerifyGuildDissolution) { '1' } else { $null }
    $environment.MAINSVRT_TEST_PARTY_LOOT = $null
    $environment.MAINSVRT_TEST_SQL_BATCH_STORAGE = if ($ExerciseBatchStorage) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_PARTY_LOOT = if ($ExercisePartyLoot) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_MENTOR_SETTLEMENT = if ($ExercisePartyLoot -and $MentoringSettlement) { '1' } else { $null }
    $environment.MAINSVRT_TEST_PRIVATE_SHOP = $null
    $environment.MAINSVRT_TEST_SQL_PRIVATE_SHOP = if ($ExercisePrivateShop) { '1' } else { $null }
    $environment.MAINSVRT_TEST_SQL_LEARNED_BLOCKING = if ($ExerciseLearnedBlocking) { '1' } else { $null }
    if ($ExerciseFriendRoster) { $environment.MAINSVRT_TEST_FRIEND_ROSTER = '1' }
    if ($ExerciseFriendRemoval) { $environment.MAINSVRT_TEST_FRIEND_REMOVE = '1' }
    if ($ExerciseFriendAddition) { $environment.MAINSVRT_TEST_FRIEND_ADD = '1' }
    if ($ExerciseShortcutPreferences) { $environment.MAINSVRT_TEST_SHORTCUT_PREFERENCES = '1' }
    if ($ShortcutMissing) { $environment.MAINSVRT_TEST_SHORTCUT_MISSING = '1' }
    $moraGateToken=if($ExerciseMora){[guid]::NewGuid().ToString('N')}else{$null}
    $environment.MAINSVRT_TEST_SQL_MORA_GATE=$moraGateToken
    Assert-TestNetworkLaunch $Executable
    $process = Start-Process -FilePath $Executable -WorkingDirectory $Directory -WindowStyle Hidden -PassThru `
        -RedirectStandardOutput $stdout -RedirectStandardError $stderr `
        -Environment $environment
    try {
        $exited=$false
        if($ExerciseMora){
            $observed=[Collections.Generic.HashSet[string]]::new();$deadline=[Diagnostics.Stopwatch]::StartNew()
            while(!$process.WaitForExit(50)-and$deadline.ElapsedMilliseconds-lt45000){
                foreach($phase in @('before','after')){
                    $stem=Join-Path $Directory ("mora-sql-$moraGateToken-$phase")
                    if($observed.Contains($phase)-or!(Test-Path -LiteralPath ($stem+'.request'))){continue}
                    $row=[IO.File]::ReadAllText($stem+'.request');$fields=$row.Split('|')
                    $raw=[uint32]0;$fresh=[uint32]0
                    if($fields.Count-ne3-or$fields[0]-cne$MoraProfile-or![uint32]::TryParse($fields[1],[ref]$raw)-or![uint32]::TryParse($fields[2],[ref]$fresh)-or$raw-ne(Get-SessionMoraRawTick $MoraProfile)){throw 'Mora SQL phase identity/rawtick mismatch'}
                    if($phase-eq'after'){Wait-SessionMoraEventCompletion $catalog $MoraProfile|Write-Host}
                    Assert-SessionMoraPhase $catalog $MoraProfile $(if($phase-eq'after'){'after-retirement'}else{'before-retirement'}) -RewardId $fresh|Write-Host
                    [IO.File]::WriteAllText($stem+'.ack.tmp',$row+'|PASS',[Text.UTF8Encoding]::new($false))
                    [IO.File]::Move($stem+'.ack.tmp',$stem+'.ack')
                    [void]$observed.Add($phase)
                }
            }
            $exited=$process.HasExited
            if($exited-and$process.ExitCode-eq0-and$observed.Count-ne2){throw 'Mora SQL phases were not both observed'}
        }else{$exited=$process.WaitForExit(45000)}
        if (!$exited) {
            if ($ExerciseItemCharming) { Write-SessionCharm82Failure $catalog $Directory $Label }
            if ($ExerciseItemPrefixChange) { Write-SessionPrefix88Failure $catalog $Directory $Label }
            if ($ExerciseOrnament) { Write-SessionOrnamentFailure $catalog $Directory $Label }
            if ($ExerciseGuildEntry) { Write-SessionGuildEntryFailure $catalog $Directory $Label }
            if ($ExerciseGearPrefixes) { Write-SessionGearPrefixFailure $catalog $Directory $Label }
            if ($ExerciseGeneratedQuest) { Write-SessionGeneratedQuestFailure $catalog $Directory $Label }
            if ($ExerciseGeneratedGearLoot) { Write-SessionGeneratedGearLootFailure $catalog $Directory $Label }
            if ($ExercisePairedPvp) { Write-SessionPairedPvpFailure $catalog $Directory $Label }
            if ($ExerciseGuildInvitation) { Write-SessionGuildInvitationFailure $catalog $Directory $Label }
            if ($ExerciseCooking) { Write-SessionCookingFailure $catalog $Directory $Label }
            if ($ExerciseStatRespec) { Write-SessionStatRespecFailure $catalog $Directory $Label }
            if ($ExerciseSkillReset) { Write-SessionSkillResetFailure $catalog $Directory $Label }
            if ($ExerciseSpecialtyChange) { Write-SessionSpecialtyChangeFailure $catalog $Directory $Label }
            if ($ExerciseItemEnforceMix) { Write-SessionItemEnforceMixFailure $catalog $Directory $Label }
            if ($ExerciseRewardBoxes) { Write-SessionRewardBoxesFailure $catalog $Directory $Label }
            if ($ExerciseMora) { Write-SessionMoraFailure $catalog $Directory $Label }
            if ($ExerciseGuildSecession) { if($VerifyAllianceFormationSql){Write-SessionGuildAllianceFormationFailure $catalog $Directory $Label}elseif($VerifyGuildAllianceSql){Write-SessionGuildAllianceFailure $catalog $Directory $Label}elseif($VerifyPaidChat){Write-SessionPaidChatFailure $catalog $Directory $Label}elseif($VerifyGuildCreation){Write-SessionGuildCreationFailure $catalog $Directory $Label}else{Write-SessionGuildSecessionFailure $catalog $Directory $Label} }
            throw "$Label session harness timed out. See $stdout and $stderr."
        }
        $output = @(Get-Content -LiteralPath $stdout)
        if ($process.ExitCode -ne 0 -or $output -cnotcontains 'PASS DataSvrT-backed client session') {
            if ($ExerciseBatchStorage) { Write-SessionBatchStorageFailure $catalog $Directory $Label }
            if ($ExerciseItemCharming) { Write-SessionCharm82Failure $catalog $Directory $Label }
            if ($ExerciseItemPrefixChange) { Write-SessionPrefix88Failure $catalog $Directory $Label }
            if ($ExerciseOrnament) { Write-SessionOrnamentFailure $catalog $Directory $Label }
            if ($ExerciseGuildEntry) { Write-SessionGuildEntryFailure $catalog $Directory $Label }
            if ($ExerciseGearPrefixes) { Write-SessionGearPrefixFailure $catalog $Directory $Label }
            if ($ExerciseGeneratedQuest) { Write-SessionGeneratedQuestFailure $catalog $Directory $Label }
            if ($ExerciseGeneratedGearLoot) { Write-SessionGeneratedGearLootFailure $catalog $Directory $Label }
            if ($ExercisePairedPvp) { Write-SessionPairedPvpFailure $catalog $Directory $Label }
            if ($ExerciseGuildInvitation) { Write-SessionGuildInvitationFailure $catalog $Directory $Label }
            if ($ExerciseCooking) { Write-SessionCookingFailure $catalog $Directory $Label }
            if ($ExerciseStatRespec) { Write-SessionStatRespecFailure $catalog $Directory $Label }
            if ($ExerciseSkillReset) { Write-SessionSkillResetFailure $catalog $Directory $Label }
            if ($ExerciseSpecialtyChange) { Write-SessionSpecialtyChangeFailure $catalog $Directory $Label }
            if ($ExerciseItemEnforceMix) { Write-SessionItemEnforceMixFailure $catalog $Directory $Label }
            if ($ExerciseRewardBoxes) { Write-SessionRewardBoxesFailure $catalog $Directory $Label }
            if ($ExerciseMora) { Write-SessionMoraFailure $catalog $Directory $Label }
            if ($ExerciseGuildSecession) { if($VerifyAllianceFormationSql){Write-SessionGuildAllianceFormationFailure $catalog $Directory $Label}elseif($VerifyGuildAllianceSql){Write-SessionGuildAllianceFailure $catalog $Directory $Label}elseif($VerifyPaidChat){Write-SessionPaidChatFailure $catalog $Directory $Label}elseif($VerifyGuildCreation){Write-SessionGuildCreationFailure $catalog $Directory $Label}else{Write-SessionGuildSecessionFailure $catalog $Directory $Label} }
            throw "$Label session harness did not pass its real DataSvrT path. See $stdout and $stderr."
        }
        if ($output -cnotcontains 'PASS live account storage') {
            throw "$Label session harness did not verify account storage ownership. See $stdout and $stderr."
        }
        if ($output -cnotcontains 'PASS live account storage list') {
            throw "$Label session harness did not verify the entered client storage list. See $stdout and $stderr."
        }
        if ($output -cnotcontains 'PASS live whole storage withdrawal') {
            throw "$Label session harness did not verify the whole storage withdrawal. See $stdout and $stderr."
        }
        if ($output -cnotcontains 'PASS live whole storage deposit') {
            throw "$Label session harness did not verify the whole storage deposit. See $stdout and $stderr."
        }
        if ($output -cnotcontains 'PASS live quest snapshot') {
            throw "$Label session harness did not verify the owned quest snapshot. See $stdout and $stderr."
        }
        if ($AuthPort -and $output -cnotcontains 'PASS AuthSvrT-backed client session') {
            throw "$Label session harness did not pass its real AuthSvrT path. See $stdout and $stderr."
        }
        if ($RelayEventPrefix -and $output -cnotcontains 'PASS live Auth account handoff') {
            throw "$Label session harness did not complete the live Auth handoff. See $stdout and $stderr."
        }
        if ($ExerciseAuthKick -and $output -cnotcontains 'PASS live Auth account kick') {
            throw "$Label session harness did not complete the live Auth kick. See $stdout and $stderr."
        }
        if ($ExerciseSavedDestinationEdits -and $output -cnotcontains 'PASS live saved destination edits') {
            throw "$Label session harness did not complete the live saved destination edits. See $stdout and $stderr."
        }
        if ($ExerciseSavedDestinationCreate -and $output -cnotcontains 'PASS live saved destination create') {
            throw "$Label session harness did not complete the live saved destination create. See $stdout and $stderr."
        }
        if ($ExerciseSavedPositionTravel -and $output -cnotcontains 'PASS live saved-position travel') {
            throw "$Label session harness did not complete live saved-position travel. See $stdout and $stderr."
        }
        if ($ExerciseHpRefresh -and $output -cnotcontains 'PASS live HP refresh') {
            throw "$Label session harness did not verify live HP refresh. See $stdout and $stderr."
        }
        if ($ExerciseMpRefresh -and $output -cnotcontains 'PASS live MP refresh') {
            throw "$Label session harness did not verify live MP refresh. See $stdout and $stderr."
        }
        if ($ExerciseStatAllocation -and $output -cnotcontains 'PASS live stat allocation') {
            throw "$Label session harness did not verify live stat allocation. See $stdout and $stderr."
        }
        if ($ExerciseSkillProgression -and $output -cnotcontains 'PASS live skill progression') {
            throw "$Label session harness did not verify live skill progression. See $stdout and $stderr."
        }
        if ($ExerciseVitalityProgression -and $output -cnotcontains 'PASS live vitality progression') {
            throw "$Label session harness did not verify live Vitality progression. See $stdout and $stderr."
        }
        if ($ExerciseGenericSkillProgression -and $output -cnotcontains 'PASS live generic skill progression') {
            throw "$Label session harness did not verify live generic skill progression. See $stdout and $stderr."
        }
        if ($ExerciseWeaponLoad -and $output -cnotcontains 'PASS live weapon load') {
            throw "$Label session harness did not verify live weapon wear correction. See $stdout and $stderr."
        }
        if ($ExerciseManualEquipment -and $output -cnotcontains 'PASS live manual equipment') {
            throw "$Label session harness did not verify live manual equipment. See $stdout and $stderr."
        }
        if ($ExerciseMonsterExperience -and $output -cnotcontains 'PASS live monster experience') {
            throw "$Label session harness did not verify live monster experience and promotion. See $stdout and $stderr."
        }
        if ($ExerciseThunder -and $output -cnotcontains 'PASS live Thunder skill execution') {
            throw "$Label session harness did not verify live Thunder and its durable MP and experience. See $stdout and $stderr."
        }
        if ($ExerciseGroundItems -and $output -cnotcontains 'PASS live ground item pickup and persistence') {
            throw "$Label session harness did not verify live ground pickups and their durable rows. See $stdout and $stderr."
        }
        if ($ExerciseMonsterMoney -and $output -cnotcontains 'PASS live monster Money pickup and persistence') {
            throw "$Label session harness did not verify live monster Money pickups and the durable wallet. See $stdout and $stderr."
        }
        if ($ExerciseMonsterAcquisition -and $output -cnotcontains 'PASS live monster acquisition and persistence') {
            throw "$Label session harness did not verify unprovoked monster acquisition and the durable HP loss. See $stdout and $stderr."
        }
        if ($ExerciseNpcMerchant -and $output -cnotcontains 'PASS live NPC merchant and persistence') {
            throw "$Label session harness did not verify NPC merchant purchase, sale and durable inventory. See $stdout and $stderr."
        }
        if ($ExerciseItemDrop -and $output -cnotcontains 'PASS live player item drops and persistence') {
            throw "$Label session harness did not verify whole/split player drops and durable cross-player pickup. See $stdout and $stderr."
        }
        if ($ExerciseQuestInteraction -and $output -cnotcontains 'PASS live quest interaction and persistence') {
            throw "$Label session harness did not verify quest start, consumption, progress, reward, completion and durable reload. See $stdout and $stderr."
        }
        if($ExerciseQuestGeneralState -and $output -cnotcontains 'PASS live quest general state, FishTrap reward and state-reset selection reload') {
            throw "$Label harness did not complete the owned state/timer and normal selection flow. See $stdout and $stderr."
        }
        if ($ExerciseItemDestruction -and $output -cnotcontains 'PASS live owned-item destruction, stale listings and wallet reload') {
            throw "$Label did not finish the owned-item destruction, stale-listing and wallet-reload contract. See $stdout and $stderr."
        }
        if ($ExercisePartyExperience -and $output -cnotcontains 'PASS live party experience and selection reload') {
            throw "$Label did not finish the live party experience and selection reload contract. See $stdout and $stderr."
        }
        if ($ExerciseBatchStorage -and $output -cnotcontains 'PASS live batch account storage, fees and selection reload') { throw 'Missing live batch-storage acceptance marker.' }
        if ($ExerciseMagePlayerFire) { $marker=if($VerifyCocoonTransformSql){'PASS live cocoon SQL and cold reload'}elseif($VerifyMageHealingSql){'PASS live mage healing SQL and cold reload'}else{'PASS live player Fire PK combat KO revival and selection reload'}; if($output -cnotcontains $marker){throw "Missing live mage acceptance marker '$marker'."} }
        if ($ExerciseArcherPassive -and $output -cnotcontains 'PASS live archer physical passive and selection reload') { throw 'Missing live archer passive acceptance marker.' }
        if ($ExerciseItemOperation57 -and $output -cnotcontains 'PASS live item operation57 repair and selection reload') { throw 'Missing live item operation57 acceptance marker.' }
        if ($ExerciseItemProtection99 -and $output -cnotcontains 'PASS live item protection99 and selection reload') { throw 'Missing live protection99 acceptance marker.' }
        if ($ExerciseItemCharming -and $output -cnotcontains 'PASS live item charming and selection reload') { throw 'Missing live charm82 acceptance marker.' }
        if($ExerciseGeneratedQuest -and $output -cnotcontains 'PASS live generated quest item and selection reload'){throw 'Missing generated quest acceptance marker.'}
        if($ExerciseGeneratedGearLoot -and $output -cnotcontains 'PASS live generated gear loot and selection reload'){throw 'Missing generated gear loot acceptance marker.'}
        if($ExercisePairedPvp -and $output -cnotcontains 'PASS live paired pvp and selection reload'){throw 'Missing paired PvP acceptance marker.'}
        if($ExerciseGuildInvitation -and $output -cnotcontains 'PASS live guild invitation and selection reload'){throw 'Missing guild invitation acceptance marker.'}
        if($ExerciseCooking -and $output -cnotcontains 'PASS live cooking and selection reload'){throw 'Missing cooking acceptance marker.'}
        if($ExerciseStatRespec -and $output -cnotcontains 'PASS live stat respec and selection reload'){throw 'Missing stat respec acceptance marker.'}
        if($ExercisePlayerRename -and $output -cnotcontains 'PASS live player rename and cold selection reload'){throw 'Missing player rename acceptance marker.'}
        if($ExercisePaidDeathBuff){$marker=if($VerifyAuthReward){'PASS live Auth14 SQL reward and cold reload'}elseif($VerifyPaidEpochPotion){'PASS live paid epoch potion and cold reload'}elseif($VerifyPaidSelfRevival){'PASS live paid self revival and cold reload'}else{'PASS live paid death buffs and cold selection reload'};if($output -cnotcontains $marker){throw "Missing paid revival/buff acceptance marker '$marker'."}}
        if($VerifySponsorEvent -and $output -cnotcontains 'PASS live sponsor Data38 Auth11 SQL'){throw 'Missing sponsor event acceptance marker.'}
        if($ExerciseEventExchange -and $output -cnotcontains 'PASS live event exchange and cold selection reload'){throw 'Missing event exchange acceptance marker.'}
        if($ExerciseDiceEvent -and $output -cnotcontains 'PASS live dice event and cold selection reload'){throw 'Missing dice event acceptance marker.'}
        if($ExerciseAppearanceEvent -and $output -cnotcontains 'PASS live appearance event and cold selection reload'){throw 'Missing appearance event acceptance marker.'}
        if($ExerciseSkillReset -and $output -cnotcontains 'PASS live skill reset and selection reload'){throw 'Missing skill reset SQL acceptance marker.'}
        if($ExerciseSpecialtyChange -and $output -cnotcontains 'PASS live specialty change and selection reload'){throw 'Missing specialty SQL acceptance marker.'}
        if($ExerciseItemEnforceMix -and $output -cnotcontains 'PASS live item enforce mix and selection reload'){throw 'Missing item recipe SQL acceptance marker.'}
        if($ExerciseRewardBoxes -and $output -cnotcontains 'PASS live reward boxes and selection reload'){throw 'Missing item reward box SQL acceptance marker.'}
        if($ExerciseMora -and $output -cnotcontains 'PASS live mora and selection reload'){throw 'Missing item Mora SQL acceptance marker.'}
        if($ExerciseGuildSecession){$marker=if($VerifyMentoringSql){'PASS live mentoring SQL and cold reload'}elseif($VerifyAllianceFormationSql){'PASS live alliance formation SQL and cold reload'}elseif($VerifyGuildAllianceSql){'PASS live guild alliance SQL and cached reload'}elseif($VerifyPaidChat){'PASS live paid chat and cold reload'}elseif($VerifyGuildCreation){'PASS live six-player guild creation and cold reload'}elseif($VerifyGuildDissolution){'PASS live guild dissolution and cold selection reload'}elseif($VerifyGuildMemberRemoval){'PASS live guild removal and cold selection reload'}else{'PASS live guild secession and selection reload'};if($output -cnotcontains $marker){throw "Missing guild acceptance marker '$marker'."}}
        if ($ExerciseGuildEntry) {
            $guildMarker = if ($VerifyGuildAppointment) { 'PASS live guild appointment and cold selection reload' }
                elseif ($VerifyGuildRename) { 'PASS live guild rename and cold selection reload' }
                elseif ($VerifyGuildExperience) { 'PASS live guild experience and cold selection reload' }
                elseif ($VerifyGuildRankPermissions) { 'PASS live guild rank permissions and cold selection reload' }
                else { 'PASS live guild cold cache entry and queries' }
            if ($output -cnotcontains $guildMarker) { throw "Missing acceptance marker '$guildMarker'." }
        }
        if($ExerciseGearPrefixes -and $output -cnotcontains 'PASS live gear prefix wear and selection reload'){throw 'Missing live gear prefix acceptance marker.'}
        if ($ExerciseOrnament) {
            $ornamentMarker = if ($ExerciseOrnamentModifiers) { 'PASS live ornament modifiers wear prefix and selection reload' } else { 'PASS live ornament wear prefix and selection reload' }
            if ($output -cnotcontains $ornamentMarker) { throw 'Missing live ornament acceptance marker.' }
        }
        if ($ExerciseItemPrefixChange -and $output -cnotcontains 'PASS live item prefix change and selection reload') { throw 'Missing live prefix88 acceptance marker.' }
        if ($ExercisePartyLoot -and $output -cnotcontains 'PASS live party loot and selection reload') { throw 'Missing live party loot acceptance marker.' }
        if ($ExerciseArcherBow -and $output -cnotcontains 'PASS live archer bow combat and selection reload') { throw 'Missing live bow acceptance marker.' }
        if ($ExerciseEquipmentTransfers -and $output -cnotcontains 'PASS live nine-class equipment trade, shop and reload') {
            throw "$Label did not finish the live nine-class equipment trade, shop and reload contract. See $stdout and $stderr."
        }
        if ($ExercisePrivateShop -and $output -cnotcontains 'PASS live private shop and selection reload') {
            throw "$Label did not finish the live private-shop selection reload contract. See $stdout and $stderr."
        }
        if ($ExercisePlayerTrade -and $output -cnotcontains 'PASS live player trade and selection reload') {
            throw "$Label harness did not verify connected player trade and normal selection reload. See $stdout and $stderr."
        }
        if ($ExercisePlayerLethal -and $output -cnotcontains $(if ($VerifyPkVictimSql) { 'PASS live PK victim KO and marker reload' } else { 'PASS live lethal player KO, marker reload and revival' })) {
            throw "Lethal combat marker missing. See $stdout and $stderr."
        }
        if ($ExerciseKnightPhysicalPassive -and $output -cnotcontains 'PASS live knight physical passive and selection reload') {
            throw "$Label did not finish the live knight physical passive and selection reload contract. See $stdout and $stderr."
        }
        if ($ExercisePlayerCombat -and $output -cnotcontains 'PASS live player combat and selection reload') {
            throw "$Label did not finish the live player combat and selection reload contract. See $stdout and $stderr."
        }
        if ($ExercisePlayerAutosave -and $output -cnotcontains 'PASS live periodic player autosave and selection reload') {
            throw "$Label harness did not verify periodic autosave and normal reload. See $stdout and $stderr."
        }
        if ($ExerciseUpperSlash -and $output -cnotcontains 'PASS live UpperSlash skill, combat and selection reload') {
            throw "$Label harness did not verify UpperSlash progression, exact combat and normal reload. See $stdout and $stderr."
        }
        if ($ExerciseMageFire -and $output -cnotcontains 'PASS live mage Fire skill, combat and selection reload') {
            throw "$Label harness did not verify MageFire progression, exact combat and normal reload. See $stdout and $stderr."
        }
        if ($ExerciseLearnedBlocking -and $output -cnotcontains 'PASS live learned blocking and skill reload') {
            throw "$Label session harness did not verify normal learned blocking, measured HP and durable skill reload. See $stdout and $stderr."
        }
        if ($ExerciseShieldTwoHand -and $output -cnotcontains 'PASS live shield and two-hand equipment, damage and reload') {
            throw "$Label session harness did not verify shield/two-hand conflicts, measured defense and durable reload. See $stdout and $stderr."
        }
        if ($ExerciseQuestPointRewards -and $output -cnotcontains 'PASS live quest point rewards and selection reload') {
            throw "$Label session harness did not verify ordered quest point rewards and durable selection reload. See $stdout and $stderr."
        }
        if ($ExerciseQuestTeleport -and $output -cnotcontains 'PASS live quest teleport and selection reload') {
            throw "$Label harness did not verify quest teleport and durable selection reload. See $stdout and $stderr."
        }
        if ($ExerciseQuestExperience -and $output -cnotcontains 'PASS live quest EXP promotion and selection reload') {
            throw "$Label harness did not verify quest EXP promotion and durable selection reload. See $stdout and $stderr."
        }
        if ($ExerciseArmor -and $output -cnotcontains 'PASS live ordinary armor wear, damage and reload') {
            throw "$Label session harness did not verify ordinary armor wear, incoming damage and durable reload. See $stdout and $stderr."
        }
        if ($ExerciseCharacterCreate -and $output -cnotcontains 'PASS live character creation and rejection') {
            throw "$Label session harness did not verify live character creation and rejection. See $stdout and $stderr."
        }
        if ($ExerciseMailboxList -and $output -cnotcontains 'PASS live mailbox list') {
            throw "$Label session harness did not complete the live mailbox list. See $stdout and $stderr."
        }
        if ($ExerciseMailboxBody -and $output -cnotcontains 'PASS live mailbox body') {
            throw "$Label session harness did not complete the live mailbox body. See $stdout and $stderr."
        }
        if ($ExerciseMailboxDelete -and $output -cnotcontains 'PASS live mailbox deletion') {
            throw "$Label session harness did not complete the live mailbox deletion. See $stdout and $stderr."
        }
        if ($ExerciseMailboxAttachment -and $output -cnotcontains 'PASS live mailbox attachment preview') {
            throw "$Label session harness did not complete the live mailbox attachment preview. See $stdout and $stderr."
        }
        if ($ExerciseMailboxReturn -and $output -cnotcontains 'PASS live mailbox return') {
            throw "$Label session harness did not complete the live mailbox return. See $stdout and $stderr."
        }
        if ($ExerciseMailboxClaim -and $output -cnotcontains 'PASS live mailbox claim') {
            throw "$Label session harness did not complete the live mailbox claim. See $stdout and $stderr."
        }
        if ($ExercisePayableMailboxClaim -and $output -cnotcontains 'PASS live payable mailbox claims') {
            throw "$Label session harness did not complete both payable mailbox claims. See $stdout and $stderr."
        }
        if ($ExerciseMailboxSend -and $output -cnotcontains 'PASS live mailbox send') {
            throw "$Label session harness did not complete the live mailbox send. See $stdout and $stderr."
        }
        if ($ExerciseMailboxAttachmentSend -and $output -cnotcontains 'PASS live mailbox attachment send and claim') {
            throw "$Label session harness did not verify attachment delivery, preview and claim. See $stdout and $stderr."
        }
        if ($ExercisePricedMailboxSale -and $output -cnotcontains 'PASS live priced mailbox sale') {
            throw "$Label session harness did not complete the live priced attachment sale. See $stdout and $stderr."
        }
        if ($ExerciseProceedsRedemption -and $output -cnotcontains 'PASS live seller proceeds redemption') {
            throw "$Label session harness did not redeem both forms of seller proceeds. See $stdout and $stderr."
        }
        if ($ExerciseStackMail -and $output -cnotcontains 'PASS live whole and split stack mail') {
            throw "$Label session harness did not send and claim both forms of stack mail. See $stdout and $stderr."
        }
        if ($ExercisePartialStorage -and $output -cnotcontains 'PASS live partial and merged storage') {
            throw "$Label session harness did not complete the partial and merged storage transfers. See $stdout and $stderr."
        }
        if ($ExerciseFriendRoster -and $output -cnotcontains 'PASS live friend roster') {
            throw "$Label session harness did not complete the live friend roster. See $stdout and $stderr."
        }
        if ($ExerciseFriendRemoval -and $output -cnotcontains 'PASS live friend removal') {
            throw "$Label session harness did not complete the live friend removal. See $stdout and $stderr."
        }
        if ($ExerciseFriendAddition -and $output -cnotcontains 'PASS live friend addition') {
            throw "$Label session harness did not complete the live friend addition. See $stdout and $stderr."
        }
        if ($ExerciseShortcutPreferences -and $output -cnotcontains 'PASS live shortcut preferences') {
            throw "$Label session harness did not complete the live shortcut preferences. See $stdout and $stderr."
        }
        "PASS $Label DataSvrT-backed client session"
        "PASS $Label read only the owned DataSvrT account storage row"
        "PASS $Label returned the exact owned account storage list to the entered client"
        "PASS $Label withdrew the entire owned storage item through the entered client"
        "PASS $Label deposited the entire owned inventory item and applied the storage fee"
        "PASS $Label returned the exact owned quest flags during character loading"
        if ($AuthPort) { "PASS $Label AuthSvrT-backed client session" }
        if ($ExerciseAuthKick) { "PASS $Label duplicate login kicked the original Auth account" }
        if ($ExerciseMailboxList) { "PASS $Label read the DataSvrT mailbox list on entry and refresh" }
        if ($ExerciseMailboxBody) { "PASS $Label read the exact DataSvrT mailbox body" }
        if ($ExerciseMailboxAttachment) { "PASS $Label previewed the exact mailbox attachment twice" }
        if ($ExerciseFriendRoster) { "PASS $Label read only the owned DataSvrT friends and their offline presence" }
    } finally {
        if (!$process.HasExited) {
            $process.Kill()
            [void]$process.WaitForExit(5000)
        }
        $process.Dispose()
    }
}

function Stop-SessionDataFixture([Diagnostics.Process]$Process) {
    if (!$Process.HasExited) {
        $window = [MainSvrTBootstrap.User32]::FindWindow($Process.Id, 'DBSVRT')
        if ($window -eq [IntPtr]::Zero) {
            $window = [MainSvrTBootstrap.User32]::FindWindow($Process.Id, 'DBSvr')
        }
        if ($window -ne [IntPtr]::Zero) {
            [void][MainSvrTBootstrap.User32]::PostMessage($window, 0x111, [IntPtr]0x8009, [IntPtr]1)
        }
        if (!$Process.WaitForExit(5000)) {
            $Process.Kill()
            if (!$Process.WaitForExit(5000)) {
                throw "DataSvrT fixture process $($Process.Id) did not exit."
            }
        }
    }
}

$snapshot = @'
SET NOCOUNT ON;
SELECT 'Player', * FROM dbo.Player ORDER BY PID;
SELECT 'ReservedName', [Name] FROM dbo.ReservedName ORDER BY [Name];
SELECT 'Item', * FROM dbo.Item ORDER BY IID;
SELECT 'PlayerDeleted', * FROM dbo.PlayerDeleted ORDER BY UID, PID;
SELECT 'Skill', * FROM dbo.Skill ORDER BY PID, [Index];
SELECT 'Quest', * FROM dbo.Quest ORDER BY PID, Quest;
SELECT 'MLM', * FROM dbo.MLM ORDER BY PID, Relation, RPID;
SELECT 'MLMMsg', * FROM dbo.MLMMsg ORDER BY PID;
SELECT 'BuffRemain', * FROM dbo.BuffRemain ORDER BY PID, [Type];
SELECT 'GuildCastle', * FROM dbo.GuildCastle ORDER BY CID;
SELECT 'GuildWar', * FROM dbo.GuildWar ORDER BY GID1, GID2, PID;
SELECT 'Mail', * FROM dbo.Mail ORDER BY MID;
SELECT 'Friend', * FROM dbo.Friend ORDER BY PID, FPID;
SELECT 'PKBulletin', * FROM dbo.PKBulletin ORDER BY [Index];
SELECT 'Teleport', * FROM dbo.Teleport ORDER BY PID, LocName;
SELECT 'Shortcut', PID, CONVERT(varchar(80), [Keys], 2) FROM dbo.Shortcut ORDER BY PID;
'@

$finalPosition = if ($VerifySavedPositionTravel) { @{ Map = 31; X = 128; Y = 128; Z = 37 } }
    else { @{ Map = 0; X = 97; Y = 129; Z = 6 } }

$saveAudit = @"
SET NOCOUNT ON;
SELECT COUNT(*), COUNT(CASE WHEN PID = 4321 AND [Map] = 0 AND X = 96 AND Y = 128 AND Z = 0 THEN 1 END),
    COUNT(CASE WHEN PID = 4321 AND [Map] = $($finalPosition.Map) AND X = $($finalPosition.X)
               AND Y = $($finalPosition.Y) AND Z = $($finalPosition.Z) THEN 1 END)
FROM dbo.PlayerSaveAudit;
"@

$restorePosition = @"
SET NOCOUNT ON;
UPDATE dbo.Player SET [Map] = 0, X = 96, Y = 128, Z = 0
WHERE PID = 4321 AND UID = 1234 AND [Map] = $($finalPosition.Map) AND X = $($finalPosition.X)
      AND Y = $($finalPosition.Y) AND Z = $($finalPosition.Z);
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture character position could not be restored.', 1;
"@

$rosterAudit = @'
SET NOCOUNT ON;
SELECT PID, OldUID, NewUID FROM dbo.PlayerRosterAudit ORDER BY AuditID;
'@

$authAudit = @'
SET NOCOUNT ON;
SELECT COUNT(*),
       COUNT(CASE WHEN MainType=8 AND LogType=0 AND ID2=0 AND IID=1 AND Val1=2130706433
                       AND Val2 BETWEEN 1 AND 65535 AND Val3=0 AND Val4=8 THEN 1 END),
       COUNT(CASE WHEN MainType=8 AND LogType=1 AND ID2=0 AND IID=1 AND Val1=2130706433
                       AND Val2 BETWEEN 1 AND 65535 AND Val3>=0
                       AND ((ID1=1234 AND Val4={WorldLogoutReason})
                            OR (ID1 IN (2345, 3456, 4567, 5678, 6789, 7890, 8901, 8902, 9010, 9020, 9023, 9025, 9027, 9029, 9031, 9033, 9034, 9036, 9038, 9040, 9042, 9046, 9044, 9050, 9052, 9054, 9058, 9060, 9061, 9063, 9064, 9068, 9069, 9084, 9071, 9080, 9081, 9090, 9091, 9110, 9120, 9121, 9140, 9141, 9130, 9131, 9170, 9160, 9162, 9163, 9164, 9180, 9190, 9210, 9230, 9260, 9261, 9290, 9300, 9301, 9291, 9340, 9341, 9342, 9343, 9344, 9345, 9310, 9460, 9360, 9361, 9480, 9500, 9490, 9440, 9540, 9560, 443210) AND Val4=0)) THEN 1 END),
       COUNT(CASE WHEN ID1=1234 THEN 1 END), COUNT(CASE WHEN ID1=2345 THEN 1 END),
       COUNT(CASE WHEN ID1=3456 THEN 1 END), COUNT(CASE WHEN ID1=4567 THEN 1 END),
       COUNT(CASE WHEN ID1=5678 THEN 1 END), COUNT(CASE WHEN ID1=6789 THEN 1 END),
       COUNT(CASE WHEN ID1=7890 THEN 1 END), COUNT(CASE WHEN ID1=8901 THEN 1 END),
       COUNT(CASE WHEN ID1=8902 THEN 1 END), COUNT(CASE WHEN ID1=9010 THEN 1 END),
       COUNT(CASE WHEN ID1=9020 THEN 1 END), COUNT(CASE WHEN ID1=9023 THEN 1 END),
       COUNT(CASE WHEN ID1=9025 THEN 1 END), COUNT(CASE WHEN ID1=9027 THEN 1 END),
       COUNT(CASE WHEN ID1=9029 THEN 1 END), COUNT(CASE WHEN ID1=9031 THEN 1 END),
       COUNT(CASE WHEN ID1=9033 THEN 1 END), COUNT(CASE WHEN ID1=9034 THEN 1 END),
       COUNT(CASE WHEN ID1=9036 THEN 1 END),
       COUNT(CASE WHEN ID1=9038 THEN 1 END),
       COUNT(CASE WHEN ID1=9040 THEN 1 END),
       COUNT(CASE WHEN ID1=9042 THEN 1 END),
       COUNT(CASE WHEN ID1=9046 THEN 1 END),
       COUNT(CASE WHEN ID1=9044 THEN 1 END),
       COUNT(CASE WHEN ID1=9050 THEN 1 END),
       COUNT(CASE WHEN ID1=9052 THEN 1 END),
       COUNT(CASE WHEN ID1=9054 THEN 1 END),
       COUNT(CASE WHEN ID1=9058 THEN 1 END),
       COUNT(CASE WHEN ID1=9060 THEN 1 END), COUNT(CASE WHEN ID1=9061 THEN 1 END),
       COUNT(CASE WHEN ID1=9063 THEN 1 END),
       COUNT(CASE WHEN ID1=9064 THEN 1 END),
       COUNT(CASE WHEN ID1=9068 THEN 1 END), COUNT(CASE WHEN ID1=9069 THEN 1 END),
       COUNT(CASE WHEN ID1=9084 THEN 1 END),
       COUNT(CASE WHEN ID1=9071 THEN 1 END),
       COUNT(CASE WHEN ID1=9080 THEN 1 END), COUNT(CASE WHEN ID1=9081 THEN 1 END),
       COUNT(CASE WHEN ID1=9090 THEN 1 END), COUNT(CASE WHEN ID1=9091 THEN 1 END),
       COUNT(CASE WHEN ID1=9110 THEN 1 END),
       COUNT(CASE WHEN ID1=9120 THEN 1 END), COUNT(CASE WHEN ID1=9121 THEN 1 END), COUNT(CASE WHEN ID1=9140 THEN 1 END), COUNT(CASE WHEN ID1=9141 THEN 1 END),
       COUNT(CASE WHEN ID1=9130 THEN 1 END), COUNT(CASE WHEN ID1=9131 THEN 1 END), COUNT(CASE WHEN ID1=9170 THEN 1 END), COUNT(CASE WHEN ID1=9160 THEN 1 END), COUNT(CASE WHEN ID1=9162 THEN 1 END), COUNT(CASE WHEN ID1=9163 THEN 1 END), COUNT(CASE WHEN ID1=9164 THEN 1 END), COUNT(CASE WHEN ID1=9180 THEN 1 END), COUNT(CASE WHEN ID1=9190 THEN 1 END), COUNT(CASE WHEN ID1=9210 THEN 1 END), COUNT(CASE WHEN ID1=9230 THEN 1 END), COUNT(CASE WHEN ID1=9260 THEN 1 END), COUNT(CASE WHEN ID1=9261 THEN 1 END), COUNT(CASE WHEN ID1=9290 THEN 1 END), COUNT(CASE WHEN ID1=9300 THEN 1 END), COUNT(CASE WHEN ID1=9301 THEN 1 END), COUNT(CASE WHEN ID1=9291 THEN 1 END), COUNT(CASE WHEN ID1=9310 THEN 1 END), COUNT(CASE WHEN ID1=9460 THEN 1 END), COUNT(CASE WHEN ID1=9360 THEN 1 END), COUNT(CASE WHEN ID1=9361 THEN 1 END), COUNT(CASE WHEN ID1=9480 THEN 1 END), COUNT(CASE WHEN ID1=9500 THEN 1 END), COUNT(CASE WHEN ID1=9490 THEN 1 END), COUNT(CASE WHEN ID1=9440 THEN 1 END), COUNT(CASE WHEN ID1=9442 THEN 1 END), COUNT(CASE WHEN ID1=9540 THEN 1 END), COUNT(CASE WHEN ID1=9541 THEN 1 END), COUNT(CASE WHEN ID1=9560 THEN 1 END), COUNT(CASE WHEN ID1=9561 THEN 1 END),
       COUNT(CASE WHEN ID1=443210 THEN 1 END), COUNT(CASE WHEN ID1=9340 THEN 1 END), COUNT(CASE WHEN ID1=9341 THEN 1 END), COUNT(CASE WHEN ID1=9342 THEN 1 END), COUNT(CASE WHEN ID1=9343 THEN 1 END), COUNT(CASE WHEN ID1=9344 THEN 1 END), COUNT(CASE WHEN ID1=9345 THEN 1 END)
FROM dbo.Log WHERE MainType=8;
SELECT COUNT(*) FROM (
    SELECT ID1, Val2
    FROM dbo.Log
    WHERE MainType=8
    GROUP BY ID1, Val2
    HAVING SUM(CASE WHEN LogType=0 THEN 1 ELSE -1 END) <> 0
) AS unpaired;
'@
$worldLogoutReason = if ($VerifyAuthKick) { 3 } else { 0 }
$authAudit = $authAudit.Replace('{WorldLogoutReason}', [string]$worldLogoutReason)

function Assert-SessionAuthAudit([string]$Database, [int]$WorldPairs, [int]$RosterPairs, [int]$SellerPairs,
                                 [int]$StoragePairs, [int]$StatPairs, [int]$SkillPairs, [int]$VitalityPairs,
                                 [int]$GenericSkillPairsPerAccount, [int]$WeaponPairs, [int]$ExperiencePairs,
                                 [int]$ThunderPairs, [int]$GroundItemPairs, [int]$MonsterMoneyPairs,
                                 [int]$AcquisitionPairs, [int]$NpcMerchantPairs, [int]$ItemDropPairs,
                                 [int]$QuestInteractionPairs, [int]$ArmorPairs, [int]$ShieldTwoHandPairs, [int]$QuestPointPairs, [int]$QuestExpPairs, [int]$LearnedBlockingPairs, [int]$QuestTeleportPairs, [int]$UpperSlashPairs, [int]$QuestGeneralStatePairs, [int]$PlayerAutosavePairs, [int]$PlayerTradePairsPerAccount, [int]$PlayerCombatFirstPairs, [int]$PlayerCombatSecondPairs, [int]$PrivateShopPairsPerAccount, [int]$MageFirePairs, [int]$KnightPhysicalPassivePairs, [int]$PartyExperiencePairsPerAccount, [int]$EquipmentOwnerPairs, [int]$EquipmentBuyerPairs, [int]$ArcherBowPairs, [int]$DestructionOwnerPairs, [int]$DestructionPeerPairs, [int]$MagePlayerPairs, [int]$PartyLootPairsPerAccount, [int]$ArcherPassivePairs, [int]$BatchStoragePasses, [int]$ItemOperation57Pairs, [int]$ItemProtection99Pairs, [int]$ItemCharmingPairs, [int]$ItemPrefixChangePairs, [int]$OrnamentPasses, [int]$GuildEntryPasses, [int]$GearPrefixPasses, [int]$GeneratedQuestPasses, [int]$GuildSecessionPasses, [int]$GeneratedGearLootPasses, [string]$Label, [int]$GuildInvitationPasses, [int]$CookingPasses, [int]$StatRespecPasses, [int]$SkillResetPasses, [int]$SpecialtyChangePasses, [int]$ItemEnforceMixOwnerPairs, [int]$ItemEnforceMixForeignPairs, [int]$RewardBoxesOwnerPairs, [int]$RewardBoxesForeignPairs, [int]$MoraOwnerPairs, [int]$MoraForeignPairs, [int]$SponsorPasses) {
    $mentoringPasses=if($VerifyMentoringSql){$GuildSecessionPasses}else{0}
    $creationPasses=if($VerifyGuildCreation -and !$VerifyMentoringSql){$GuildSecessionPasses}else{0}
    $paidChatPasses=if($VerifyPaidChat){$GuildSecessionPasses}else{0}
    $alliancePasses=if($VerifyGuildAllianceSql){$GuildSecessionPasses}else{0}
    $formationPasses=if($VerifyAllianceFormationSql){$GuildSecessionPasses}else{0}
    if($VerifyGuildCreation -or $VerifyPaidChat -or $VerifyGuildAllianceSql -or $VerifyAllianceFormationSql){$GuildSecessionPasses=0}
    if($ItemEnforceMixForeignPairs-ne0){throw 'Recipe foreign actor must never authenticate.'}
    if($RewardBoxesForeignPairs-ne0){throw 'Box foreign actor must never authenticate.'}
    if($MoraForeignPairs-ne0){throw 'Mora foreign actor must never authenticate.'}
    $expectedPairs = $WorldPairs + $RosterPairs + $SellerPairs + $StoragePairs + $StatPairs +
        $SkillPairs + $VitalityPairs + 2 * $GenericSkillPairsPerAccount + $WeaponPairs + $ExperiencePairs + $ThunderPairs + $GroundItemPairs + $MonsterMoneyPairs + $AcquisitionPairs + $NpcMerchantPairs + 2 * $ItemDropPairs + $QuestInteractionPairs + $ArmorPairs + $ShieldTwoHandPairs + $QuestPointPairs + $QuestExpPairs + $LearnedBlockingPairs + $QuestTeleportPairs + $UpperSlashPairs + $QuestGeneralStatePairs + $PlayerAutosavePairs + 2 * $PlayerTradePairsPerAccount + $PlayerCombatFirstPairs + $PlayerCombatSecondPairs + 2 * $PrivateShopPairsPerAccount + $MageFirePairs + $KnightPhysicalPassivePairs + 2 * $PartyExperiencePairsPerAccount + $EquipmentOwnerPairs + $EquipmentBuyerPairs + $ArcherBowPairs + $DestructionOwnerPairs + $DestructionPeerPairs + 3 * $MagePlayerPairs + 2 * $PartyLootPairsPerAccount + $ArcherPassivePairs + 6 * $BatchStoragePasses + $ItemOperation57Pairs + $ItemProtection99Pairs + $ItemCharmingPairs + $ItemPrefixChangePairs + 3 * $OrnamentPasses + 2 * $GuildEntryPasses + 3 * $GearPrefixPasses + 2 * $GeneratedQuestPasses + 4 * $GuildSecessionPasses + 2 * $GeneratedGearLootPasses + 4 * $GuildInvitationPasses + 3 * $CookingPasses + 2 * $StatRespecPasses + 2 * $SkillResetPasses + 2 * $SpecialtyChangePasses + $ItemEnforceMixOwnerPairs + $ItemEnforceMixForeignPairs + $RewardBoxesOwnerPairs + $RewardBoxesForeignPairs + $MoraOwnerPairs + $MoraForeignPairs + 3 * $mentoringPasses + 7 * $creationPasses + 5 * $paidChatPasses + 4 * $alliancePasses + 4 * $formationPasses + $SponsorPasses
    $expectedRows = 2 * $expectedPairs
    $worldRows = 2 * $WorldPairs
    $rosterRows = 2 * $RosterPairs
    $sellerRows = 2 * $SellerPairs
    $storageRows = 2 * $StoragePairs
    $statRows = 2 * $StatPairs
    $skillRows = 2 * $SkillPairs
    $vitalityRows = 2 * $VitalityPairs
    $genericSkillRows = 2 * $GenericSkillPairsPerAccount
    $weaponRows = 2 * $WeaponPairs
    $experienceRows = 2 * $ExperiencePairs
    $thunderRows = 2 * $ThunderPairs
    $groundItemRows = 2 * $GroundItemPairs
    $monsterMoneyRows = 2 * $MonsterMoneyPairs
    $acquisitionRows = 2 * $AcquisitionPairs
    $npcMerchantRows = 2 * $NpcMerchantPairs
    $itemDropRows = 2 * $ItemDropPairs
    $questInteractionRows = 2 * $QuestInteractionPairs
    $armorRows = 2 * $ArmorPairs
    $shieldTwoHandRows = 2 * $ShieldTwoHandPairs
    $questPointRows = 2 * $QuestPointPairs
    $questTeleportRows = 2 * $QuestTeleportPairs
    $questExpRows = 2 * $QuestExpPairs
    $questGeneralStateRows = 2 * $QuestGeneralStatePairs
    $upperRows = 2 * $UpperSlashPairs
    $mageRows = 2 * $MageFirePairs
    $autosaveRows = 2 * $PlayerAutosavePairs
    $combatFirstRows = 2 * $PlayerCombatFirstPairs
    $combatSecondRows = 2 * $PlayerCombatSecondPairs
    $knightRows = 2 * $KnightPhysicalPassivePairs
    $equipmentOwnerRows = 2 * $EquipmentOwnerPairs
    $bowRows = 2 * $ArcherBowPairs
    $equipmentBuyerRows = 2 * $EquipmentBuyerPairs
    $destructionOwnerRows = 2 * $DestructionOwnerPairs
    if($VerifyMageHealingSql){$expectedPairs += $MagePlayerPairs; $expectedRows = 2 * $expectedPairs}
    if($VerifyCocoonTransformSql){$expectedPairs -= $MagePlayerPairs; $expectedRows = 2 * $expectedPairs}
    $magePlayerARows = $(if($VerifyMageHealingSql -or $VerifyCocoonTransformSql){4}else{2}) * $MagePlayerPairs
    $magePlayerBRows = $(if($VerifyCocoonTransformSql){0}else{4}) * $MagePlayerPairs
    $destructionPeerRows = 2 * $DestructionPeerPairs
    $archerPassiveRows = 2 * $ArcherPassivePairs
    $batchGearRows = 4 * $BatchStoragePasses
    $batchMoneyRows = 2 * $BatchStoragePasses
    $batchQuantityRows = 4 * $BatchStoragePasses
    $batchFlagsRows = 2 * $BatchStoragePasses
    $itemOperation57Rows = 2 * $ItemOperation57Pairs
    $itemProtection99Rows = 2 * $ItemProtection99Pairs
    $itemCharmingRows = 2 * $ItemCharmingPairs
    $itemPrefixChangeRows = 2 * $ItemPrefixChangePairs
    $ornamentOwnerRows = 4 * $OrnamentPasses
    $ornamentObserverRows = 2 * $OrnamentPasses
    $guildEntryRows = 4 * $GuildEntryPasses + 4 * $GuildSecessionPasses + 2 * $GuildInvitationPasses
    $guildSecessionMemberRows = 4 * $GuildSecessionPasses + 6 * $GuildInvitationPasses
    $generatedQuestRows = 4 * $GeneratedQuestPasses
    $generatedGearLootRows = 4 * $GeneratedGearLootPasses
    $gearPrefixOwnerRows = 4 * $GearPrefixPasses
    $gearPrefixObserverRows = 2 * $GearPrefixPasses
    $partyLootRows = 2 * $PartyLootPairsPerAccount
    $tradeRows = 2 * $PlayerTradePairsPerAccount
    $privateShopRows = 2 * $PrivateShopPairsPerAccount
    $partyExperienceRows = 2 * $PartyExperiencePairsPerAccount
    $blockingRows = 2 * $LearnedBlockingPairs
    $expected = "$expectedRows|$expectedPairs|$expectedPairs|$worldRows|$rosterRows|$sellerRows|$storageRows|$statRows|$skillRows|$vitalityRows|$genericSkillRows|$genericSkillRows|$weaponRows|$experienceRows|$thunderRows|$groundItemRows|$monsterMoneyRows|$acquisitionRows|$npcMerchantRows|$itemDropRows|$itemDropRows|$questInteractionRows|$armorRows|$shieldTwoHandRows|$questPointRows|$questExpRows|$blockingRows|$questTeleportRows|$upperRows|$questGeneralStateRows|$autosaveRows|$tradeRows|$tradeRows|$combatFirstRows|$combatSecondRows|$privateShopRows|$privateShopRows|$mageRows|$knightRows|$partyExperienceRows|$partyExperienceRows|$equipmentOwnerRows|$equipmentBuyerRows|$bowRows|$destructionOwnerRows|$destructionPeerRows|$magePlayerARows|$magePlayerBRows|$partyLootRows|$partyLootRows|$archerPassiveRows|$batchGearRows|$batchMoneyRows|$batchQuantityRows|$batchFlagsRows|$itemOperation57Rows|$itemProtection99Rows|$itemCharmingRows|$itemPrefixChangeRows|$ornamentOwnerRows|$ornamentObserverRows|$guildEntryRows|$gearPrefixOwnerRows|$gearPrefixObserverRows|$guildSecessionMemberRows|$generatedQuestRows|$generatedGearLootRows|$(4 * $CookingPasses)|$(2 * $CookingPasses)|$(4 * $StatRespecPasses)|$(4 * $SkillResetPasses)|$(4 * $SpecialtyChangePasses)|$(2 * $ItemEnforceMixOwnerPairs)|$(2 * $ItemEnforceMixForeignPairs)|$(2 * $RewardBoxesOwnerPairs)|$(2 * $RewardBoxesForeignPairs)|$(2 * $MoraOwnerPairs)|$(2 * $MoraForeignPairs)|$(2 * $SponsorPasses)|$(2 * $mentoringPasses + 4 * ($creationPasses+$paidChatPasses+$alliancePasses+$formationPasses))|$(2 * ($creationPasses+$paidChatPasses+$alliancePasses+$formationPasses))|$(2 * ($creationPasses+$paidChatPasses+$formationPasses))|$(2 * ($creationPasses+$paidChatPasses+$alliancePasses))|$(2 * $creationPasses)|$(4 * $mentoringPasses + 2 * $creationPasses)`n0"
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $authAudit))
        if (($rows -join "`n") -ceq $expected) {
            "PASS $Label Auth SQL recorded matched login and logout for the fixture accounts"
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label Auth SQL audit did not contain the expected account, endpoint, and logout pairs. Observed '$($rows -join ', ')'."
}

function Assert-SessionCharacterCreation([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT 'Player', PID, UID, [Name], Class, Face, Hair, Strength, Health, Intelligence, Wisdom, Dexterity,
       CurHP, CurMP, [Level]
FROM dbo.Player WHERE [Name] IN ('NewFixture', 'ReservedProbe') ORDER BY PID;
SELECT 'Skill', s.[Index], s.[Level]
FROM dbo.Skill AS s JOIN dbo.Player AS p ON p.PID = s.PID
WHERE p.[Name] = 'NewFixture' ORDER BY s.[Index];
SELECT 'Quest', q.Quest, q.Flag, q.[Clear]
FROM dbo.Quest AS q JOIN dbo.Player AS p ON p.PID = q.PID
WHERE p.[Name] = 'NewFixture' ORDER BY q.Quest;
'@))
    if (!$rows.Count -or $rows[0] -cnotmatch '^Player\|([1-9]\d*)\|') {
        throw "$Label DataSvrT did not create a character with a generated PID. Observed '$($rows -join ', ')'."
    }
    $createdPid = [int]$Matches[1]
    $expected = @(
        "Player|$createdPid|2345|NewFixture|1|3|5|9|12|18|17|9|152|222|1"
        'Skill|0|1'
        'Skill|1|1'
        'Skill|4|1'
        'Skill|11|1'
        'Quest|9001|1|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT creation did not match the expected owner, character, and seed rows. Observed '$($rows -join ', ')'."
    }

    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE FROM dbo.Quest WHERE PID = $createdPid;
IF @@ROWCOUNT <> 1 THROW 51000, 'The created character quest could not be reset.', 1;
DELETE FROM dbo.Skill WHERE PID = $createdPid;
IF @@ROWCOUNT <> 4 THROW 51000, 'The created character skills could not be reset.', 1;
DELETE FROM dbo.Player WHERE PID = $createdPid AND UID = 2345 AND [Name] = 'NewFixture';
IF @@ROWCOUNT <> 1 THROW 51000, 'The created character could not be reset.', 1;
COMMIT TRANSACTION;
"@)
    "PASS $Label DataSvrT created only the authorized character and its exact seed rows"
}

function Assert-SessionInventoryChanges([string]$Database, [string]$Label, [string[]]$Baseline,
                                        [bool]$Created, [bool]$Traveled, [bool]$Mailed, [int]$Attachments, [bool]$Payable) {
    $initialWallet = Get-InitialFixtureWallet $Attachments $Payable
    $walletBalance = $initialWallet - 60 - 5 * [int]$Mailed - 100 * $Attachments
    $items = $Baseline | Where-Object { $_.StartsWith('Item|', [StringComparison]::Ordinal) }
    $expected = @(switch -CaseSensitive ($items) {
        'Item|4321|4661|40001|0|0|1|0|0|197|0|0|0|0|0|0|0|0' { 'Item|1234|4661|40001|0|16|1|0|0|197|0|0|0|0|0|0|0|0' }
        'Item|1234|4662|40004|0|16|3|41|37|193|5|6|7|8|9|10|11|12' { 'Item|4321|4662|40004|0|0|3|41|37|193|5|6|7|8|9|10|11|12' }
        "Item|4321|4917|40005|0|0|$initialWallet|0|0|0|0|0|0|0|0|0|0|0" { "Item|4321|4917|40005|0|0|$walletBalance|0|0|0|0|0|0|0|0|0|0|0" }
        'Item|4321|5173|509|0|0|2|0|0|0|0|0|0|0|0|0|0|0' {
            if ($Created) { 'Item|4321|5173|509|0|0|1|0|0|0|0|0|0|0|0|0|0|0' }
            else { $_ }
        }
        'Item|4321|5429|511|0|0|2|0|0|0|0|0|0|0|0|0|0|0' {
            if ($Traveled) { 'Item|4321|5429|511|0|0|1|0|0|0|0|0|0|0|0|0|0|0' }
            else { $_ }
        }
        'Item|8420|8501|31|0|0|100001|0|0|0|0|0|0|0|0|0|0|0' { if($VerifyGuildCreation -and !$VerifyMentoringSql){'Item|8420|8501|31|0|0|1|0|0|0|0|0|0|0|0|0|0|0'}else{$_} }
        default { $_ }
    })
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT 'Item', * FROM dbo.Item ORDER BY IID;
'@))
    if ($VerifyMentoringSql) {
        $starters=@($rows | Where-Object { $_ -match '^Item\|8425\|([1-9]\d*)\|(6|7|8|9|10)\|0\|0\|1\|0\|0\|0\|0\|0\|0\|0\|0\|0\|0\|0$' })
        if ($starters.Count -ne 5 -or @($starters | ForEach-Object { ($_ -split '\|')[3] } | Sort-Object -Unique).Count -ne 5) {
            throw "$Label mentoring starter rows are missing or malformed."
        }
        $expected += $starters
    }
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        $wallet = @($rows | Where-Object { $_ -like 'Item|*|4917|*' })
        if (($wallet -join ', ') -cne "Item|4321|4917|40005|0|0|$walletBalance|0|0|0|0|0|0|0|0|0|0|0") {
            throw "$Label expected owned wallet IID 4917 to have balance $walletBalance. Observed '$($wallet -join ', ')'."
        }
        throw "$Label inventory changes did not match the expected item rows. Observed '$($rows -join ', ')'."
    }

    $restore = @(
        @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Item SET PID = 4321, Info = 0 WHERE IID = 4661 AND PID = 1234 AND Info = 16 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The owned fixture deposit could not be reset.', 1;
UPDATE dbo.Item SET PID = 1234, Info = 16 WHERE IID = 4662 AND PID = 4321 AND Info = 0 AND Num = 3;
IF @@ROWCOUNT <> 1 THROW 51000, 'The owned fixture withdrawal could not be reset.', 1;
'@
        @"
UPDATE dbo.Item SET Num = $initialWallet WHERE IID = 4917 AND PID = 4321 AND Info = 0 AND Num = $walletBalance;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture wallet balance could not be reset.', 1;
"@
        if ($Created) {
            @'
UPDATE dbo.Item SET Num = 2 WHERE IID = 5173 AND PID = 4321 AND [Index] = 509 AND Info = 0 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture saved destination item count could not be reset.', 1;
'@
        }
        if ($Traveled) {
            @'
UPDATE dbo.Item SET Num = 2 WHERE IID = 5429 AND PID = 4321 AND [Index] = 511 AND Info = 0 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture saved-position travel item count could not be reset.', 1;
'@
        }
        'COMMIT TRANSACTION;'
    ) -join "`n"
    Invoke-SessionFixtureSql $Database @('-Q', $restore)
    "PASS $Label DataSvrT moved the exact owned storage items and charged 60 from the wallet"
    if ($Mailed) { "PASS $Label DataSvrT persisted the five-unit postage debit" }
    if ($AttachmentMailed) { "PASS $Label DataSvrT persisted the 100-unit attachment postage debit" }
    if ($Created) { "PASS $Label DataSvrT consumed exactly one owned saved destination item" }
    if ($Traveled) { "PASS $Label DataSvrT consumed exactly one owned saved-position travel item" }
}

$hpRefreshFixture = @{ Vital = 'HP'; Column = 'CurHP'; Audit = 'HpRefreshAudit'; IID = 5685; Index = 40006; Version = 142; Final = 132 }
$mpRefreshFixture = @{ Vital = 'MP'; Column = 'CurMP'; Audit = 'MpRefreshAudit'; IID = 6197; Index = 40007; Version = 143; Final = 149 }

function Assert-SessionHandoffVitals([string]$Database, [string]$Label, [bool]$HpRefreshed, [bool]$MpRefreshed) {
    $expectedHp = if ($HpRefreshed) { $hpRefreshFixture.Final } else { 11 }
    $expectedMp = if ($MpRefreshed) { $mpRefreshFixture.Final } else { 11 }
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT UID, PID, CurHP, CurMP FROM dbo.Player WHERE PID IN (4321, 5432, 7401) ORDER BY PID;
'@))
    $expected = @("1234|4321|$expectedHp|$expectedMp", '2345|5432|10|10', '3456|7401|10|10')
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label expected the handoff owner to save HP $expectedHp / MP $expectedMp and other owners to retain 10/10. Observed '$($rows -join ', ')'."
    }
    if (!$HpRefreshed -or !$MpRefreshed) {
        # The item-refresh audits still require their final values before they restore their columns.
        $restoreHp = if ($HpRefreshed) { $expectedHp } else { 10 }
        $restoreMp = if ($MpRefreshed) { $expectedMp } else { 10 }
        Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
UPDATE dbo.Player SET CurHP = $restoreHp, CurMP = $restoreMp
WHERE UID = 1234 AND PID = 4321 AND CurHP = $expectedHp AND CurMP = $expectedMp;
IF @@ROWCOUNT <> 1 THROW 51000, 'The recovered handoff vitals could not be restored.', 1;
"@)
    }
    "PASS $Label DataSvrT saved the exact handoff owner vitals and preserved the other characters' vitals"
}

function Initialize-SessionRefreshFixture([string]$Database, [hashtable]$Fixture) {
    $audit = $Fixture.Audit
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
CREATE TABLE dbo.[$audit] (EventID int IDENTITY(1,1) NOT NULL, OldNum int NOT NULL, NewNum int NULL);
INSERT dbo.Item VALUES (4321, $($Fixture.IID), $($Fixture.Index), 0, 0, 2, 0, 0, $($Fixture.Version), 0, 0, 0, 0, 0, 0, 0, 0);
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @"
CREATE TRIGGER dbo.[Fixture$audit] ON dbo.Item AFTER UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.[$audit] (OldNum, NewNum)
    SELECT d.Num, i.Num FROM deleted AS d LEFT JOIN inserted AS i ON i.IID = d.IID
    WHERE d.IID = $($Fixture.IID);
END;
"@)
}

function Assert-SessionItemRefresh([string]$Database, [string]$Label, [hashtable]$Fixture) {
    $vital = $Fixture.Vital
    $column = $Fixture.Column
    $audit = $Fixture.Audit
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SELECT 'Player', PID, [$column] FROM dbo.Player WHERE PID IN (4321, 5432, 7401) ORDER BY PID;
SELECT 'RefreshItem', COUNT(*) FROM dbo.Item WHERE IID = $($Fixture.IID);
SELECT 'RefreshUse', OldNum, COALESCE(CONVERT(varchar(12), NewNum), 'deleted') FROM dbo.[$audit] ORDER BY EventID;
"@))
    $expected = @("Player|4321|$($Fixture.Final)", 'Player|5432|10', 'Player|7401|10',
        'RefreshItem|0', 'RefreshUse|2|1', 'RefreshUse|1|deleted')
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label expected $vital $($Fixture.Final) and exactly two owned refresh uses. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET [$column] = 10 WHERE PID = 4321 AND [$column] = $($Fixture.Final);
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture player $vital could not be reset.', 1;
INSERT dbo.Item VALUES (4321, $($Fixture.IID), $($Fixture.Index), 0, 0, 2, 0, 0, $($Fixture.Version), 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM dbo.[$audit];
COMMIT TRANSACTION;
"@)
    "PASS $Label DataSvrT saved the restored $vital and consumed exactly two owned refresh items"
}

function Assert-SessionStorageDepositLogs([string]$Directory, [int]$HarnessCount, [bool]$Mailed, [bool]$Payable) {
    $lines = @(Get-LogContents $Directory | Where-Object {
        $_ -cmatch '^(normal|error) LOG_DB\((?:-?\d+,){4}(4661|4917),' -and
            (!$Mailed -or $_ -cnotmatch '^normal LOG_DB\(4,49,4321,0,4917,') -and
            (!$Payable -or $_ -cnotmatch '^normal LOG_DB\((?:[34],51,4321,0,4917|14,48,4321,7401,4917,3),')
    })
    $expected = @(
        for ($index = 0; $index -lt $HarnessCount; ++$index) {
            'normal LOG_DB(5,15,4321,1234,4661,0,0,1,0)'
            'normal LOG_DB(4,15,4321,0,4917,40005,-60,0,0)'
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact ordered deposit and fee logs. Observed '$($lines -join ', ')'."
    }
    "PASS DataSvrT recorded the exact deposit and fee logs for both Win32 harnesses"
}

$seedPartialStorage = @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, Admin, [Name], Class, Specialty, [Level], Contribute, Exp, GID, GRole,
    Strength, Health, Intelligence, Wisdom, Dexterity, CurHP, CurMP, PUPoint, SUPoint, Killed,
    [Map], X, Y, Z, Face, Hair, RevivalId, Rage)
VALUES (4567, 7501, 0, 'StorageFixture', 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 10, 10, 0, 0, 0,
        0, 96, 128, 0, 0, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item VALUES
    (7501, 2997, 40010, 0, 8, 5, 0, 0, 211, 0, 0, 0, 0, 0, 0, 0, 0),
    (7501, 3253, 40011, 0, 0, 3, 0, 0, 212, 0, 0, 0, 0, 0, 0, 0, 0),
    (4567, 3509, 40011, 0, 16, 4, 0, 0, 212, 0, 0, 0, 0, 0, 0, 0, 0),
    (4567, 3765, 40012, 0, 24, 6, 0, 0, 213, 0, 0, 0, 0, 0, 0, 0, 0),
    (4567, 4021, 40013, 0, 24, 2, 0, 0, 214, 0, 0, 0, 0, 0, 0, 0, 0),
    (7501, 4277, 40013, 0, 8, 4, 0, 0, 214, 0, 0, 0, 0, 0, 0, 0, 0),
    (7501, 4533, 40005, 0, 0, 240, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
COMMIT TRANSACTION;
'@

function Assert-SessionPartialStorage([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT * FROM dbo.Item WHERE PID IN (4567, 7501) OR IID IN (3253, 4021) ORDER BY IID;
'@))
    [int]$depositId = 0
    [int]$withdrawalId = 0
    if ($rows.Count -ne 7 -or ![int]::TryParse(($rows[5] -split '\|')[1], [ref]$depositId) -or
        ![int]::TryParse(($rows[6] -split '\|')[1], [ref]$withdrawalId) -or $depositId -le 4917 -or $withdrawalId -le $depositId) {
        throw "$Label expected seven storage fixture rows including two newly allocated IIDs. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        '7501|2997|40010|0|8|3|0|0|211|0|0|0|0|0|0|0|0'
        '4567|3509|40011|0|16|7|0|0|212|0|0|0|0|0|0|0|0'
        '4567|3765|40012|0|24|4|0|0|213|0|0|0|0|0|0|0|0'
        '7501|4277|40013|0|8|6|0|0|214|0|0|0|0|0|0|0|0'
        '7501|4533|40005|0|0|120|0|0|0|0|0|0|0|0|0|0|0'
        "4567|$depositId|40010|0|24|2|0|0|211|0|0|0|0|0|0|0|0"
        "7501|$withdrawalId|40012|0|8|2|0|0|213|0|0|0|0|0|0|0|0"
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label exact partial storage owners, counts, flags or versions differ. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE (IID = $depositId AND PID = 4567 AND [Index] = 40010 AND Num = 2)
    OR (IID = $withdrawalId AND PID = 7501 AND [Index] = 40012 AND Num = 2);
IF @@ROWCOUNT <> 2 THROW 51000, 'The new stack rows could not be reset.', 1;
UPDATE dbo.Item SET Num = CASE IID WHEN 2997 THEN 5 WHEN 3509 THEN 4 WHEN 3765 THEN 6 WHEN 4277 THEN 4 ELSE 240 END
WHERE IID IN (2997, 3509, 3765, 4277, 4533) AND PID IN (7501, 4567);
IF @@ROWCOUNT <> 5 THROW 51000, 'The modified stack rows could not be reset.', 1;
INSERT dbo.Item VALUES
    (7501, 3253, 40011, 0, 0, 3, 0, 0, 212, 0, 0, 0, 0, 0, 0, 0, 0),
    (4567, 4021, 40013, 0, 24, 2, 0, 0, 214, 0, 0, 0, 0, 0, 0, 0, 0);
COMMIT TRANSACTION;
"@)
    "PASS $Label verified exact partial and merged stack inventory, account storage, ownership and fees"
}

function Assert-SessionPartialStorageLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(\d+,15,(?:7501|4567),' })
    $fees = @($lines | Where-Object { $_ -cmatch '^\w+ LOG_DB\(4,15,7501,0,4533,' })
    $pairs = @($lines | Where-Object { $_ -cnotmatch '^\w+ LOG_DB\(4,15,7501,0,4533,' })
    if ($pairs.Count -ne 8 * $HarnessCount -or $fees.Count -ne 2 * $HarnessCount) {
        throw "DataSvrT did not log eight stack changes and two fees per harness. Observed '$($lines -join ', ')'."
    }
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        $depositId = [int](($pairs[8 * $i] -split ',')[4])
        $withdrawalId = [int](($pairs[8 * $i + 5] -split ',')[4])
        "normal LOG_DB(2,15,4567,0,$depositId,40010,2,0,0)"
        'normal LOG_DB(4,15,7501,0,2997,40010,-2,0,0)'
        'normal LOG_DB(5,15,7501,4567,3509,0,0,3,1)'
        'normal LOG_DB(1,15,7501,0,3253,40011,3,54272,0)'
        'normal LOG_DB(6,15,7501,0,3765,0,0,-2,1)'
        "normal LOG_DB(2,15,7501,0,$withdrawalId,40012,2,0,0)"
        'normal LOG_DB(4,15,7501,0,4277,40013,2,0,0)'
        'normal LOG_DB(6,15,7501,0,4021,0,0,-2,2)'
    })
    if (($pairs -join "`n") -cne ($expected -join "`n") -or
        @($fees | Where-Object { $_ -cne 'normal LOG_DB(4,15,7501,0,4533,40005,-60,0,0)' }).Count) {
        throw "DataSvrT did not record the exact stack changes and fees. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT recorded the exact partial storage pairs and fees'
}

function Assert-SessionSavedDestinations([string]$Database, [string]$Label, [bool]$Edited, [bool]$Created,
                                         [bool]$Traveled) {
    $query = @'
SET NOCOUNT ON;
SELECT PID, LocName, [Map], X, Y, Z FROM dbo.Teleport ORDER BY PID, LocName;
'@
    $expected = @(
        if (!$Edited) { '4321|FixtureA|0|128|192|0' }
        if ($Created) { '4321|FixtureCreated|0|96|128|0' }
        if ($Edited) { '4321|FixtureRenamed|0|128|192|0' }
        else { '4321|FixtureZ|0|80|64|1' }
        if ($Traveled) { '4321|TravelProbe|31|128|128|11' }
        '5432|FixtureA|1|321|654|9'
        if ($Created) { '5432|FixtureCreated|3|777|888|6' }
        '5432|FixtureZ|2|987|456|7'
        if ($Traveled) { '5432|TravelProbe|4|333|444|22' }
    ) -join "`n"
    $restore = @(
        @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
'@
        if ($Edited) {
            @'
UPDATE dbo.Teleport SET LocName = 'FixtureA' WHERE PID = 4321 AND LocName = 'FixtureRenamed';
IF @@ROWCOUNT <> 1 THROW 51000, 'The renamed fixture destination could not be reset.', 1;
INSERT dbo.Teleport (PID, LocName, [Map], X, Y, Z) VALUES (4321, 'FixtureZ', 0, 80, 64, 1);
'@
        }
        if ($Created) {
            @'
DELETE FROM dbo.Teleport WHERE PID = 4321 AND LocName = 'FixtureCreated' AND [Map] = 0 AND X = 96 AND Y = 128 AND Z = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The created fixture destination could not be reset.', 1;
'@
        }
        'COMMIT TRANSACTION;'
    ) -join "`n"
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        if (($rows -join "`n") -ceq $expected) {
            if ($Edited -or $Created) { Invoke-SessionFixtureSql $Database @('-Q', $restore) }
            if ($Edited) { "PASS $Label DataSvrT renamed and deleted only the owned saved destinations" }
            if ($Created) { "PASS $Label DataSvrT stored the owned saved destination at the exact coordinates and preserved the same-name row" }
            if ($Traveled) { "PASS $Label DataSvrT preserved both owners' saved-position travel destinations" }
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label DataSvrT saved destination edits did not match the expected rows. Observed '$($rows -join ', ')'."
}

function Assert-SessionFriendChanges([string]$Database, [string]$Label, [bool]$Removed, [bool]$Added) {
    $query = @'
SET NOCOUNT ON;
SELECT PID, FPID, FName FROM dbo.Friend ORDER BY PID, FPID;
'@
    $expected = @(
        '4321|5432|FixtureRoster'
        if (!$Removed) { '4321|7311|OfflineFixture' }
        if ($Added) { '4321|7401|AddFixture' }
        '5432|6001|OtherOwner'
        '5432|7311|OtherSameFriend'
    ) -join "`n"
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        if (($rows -join "`n") -ceq $expected) {
            if ($Added) {
                Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
DELETE FROM dbo.Friend WHERE PID = 4321 AND FPID = 7401 AND FName = 'AddFixture';
IF @@ROWCOUNT <> 1 THROW 51000, 'The selected fixture addition could not be reset.', 1;
'@)
                "PASS $Label DataSvrT added only the selected owner's friend row"
            }
            if ($Removed) {
                Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Friend (PID, FPID, FName) VALUES (4321, 7311, 'OfflineFixture');
'@)
                "PASS $Label DataSvrT deleted only the owned friend row"
            }
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label DataSvrT friend changes did not match the expected rows. Observed '$($rows -join ', ')'."
}

$prepareMissingShortcut = @"
SET NOCOUNT ON;
DELETE FROM dbo.Shortcut WHERE PID = 4321 AND [Keys] = 0x$shortcutSeed;
IF @@ROWCOUNT <> 1 THROW 51000, 'The seeded fixture shortcut could not be removed.', 1;
"@

function Assert-SessionShortcutPreferences([string]$Database, [string]$Label, [bool]$Missing) {
    $query = @'
SET NOCOUNT ON;
SELECT PID, CONVERT(varchar(80), [Keys], 2) FROM dbo.Shortcut ORDER BY PID;
'@
    $expected = "4321|$shortcutSaved`n5432|$shortcutSentinel"
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        if (($rows -join "`n") -ceq $expected) {
            Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
UPDATE dbo.Shortcut SET [Keys] = 0x$shortcutSeed WHERE PID = 4321 AND [Keys] = 0x$shortcutSaved;
IF @@ROWCOUNT <> 1 THROW 51000, 'The saved fixture shortcut could not be reset.', 1;
"@)
            $operation = if ($Missing) { 'inserted' } else { 'updated' }
            "PASS $Label DataSvrT $operation the exact owned shortcut bytes and preserved the other player"
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label DataSvrT shortcut preferences did not match the expected rows. Observed '$($rows -join ', ')'."
}

$prepareMailboxBody = @'
SET NOCOUNT ON;
UPDATE dbo.Mail SET [Status] = 0, TimetE = 2147483647
WHERE MID = 53 AND RPID = 4321 AND [Status] = 1 AND TimetE = 2147483647 AND Msg = 0x410042FF;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture mail could not be prepared for a fresh read.', 1;
'@

function Assert-SessionMailboxBody([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds,
                                   [bool]$Deleted) {
    $earliestExpiry = $StartSeconds + 3600
    $latestExpiry = $EndSeconds + 3600
    $mailTable = if ($Deleted) { 'dbo.MailDeletionAudit' } else { 'dbo.Mail' }
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SELECT [Status], TimetE, CONVERT(varchar(1024), Msg, 2) FROM $mailTable WHERE MID = 53 AND RPID = 4321;
"@))
    $status, $expiryText, $body = ($rows -join "`n") -split '\|'
    [long]$expiry = 0
    if ($rows.Count -ne 1 -or $status -cne '1' -or $body -cne '410042FF' -or
            ![long]::TryParse($expiryText, [ref]$expiry) -or $expiry -lt $earliestExpiry -or $expiry -gt $latestExpiry) {
        throw "$Label expected the original mailbox body with read status and expiry in [$earliestExpiry, $latestExpiry]. Observed '$($rows -join ', ')'."
    }

    if (!$Deleted) {
        Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
UPDATE dbo.Mail SET [Status] = 1, TimetE = 2147483647
WHERE MID = 53 AND RPID = 4321 AND [Status] = 1 AND TimetE = $expiry AND Msg = 0x410042FF;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture mail could not be reset after its read was verified.', 1;
"@)
    }
    "PASS $Label marked the owned mail read with one-hour expiry and retained its body"
}

function Assert-SessionMailboxDeletion([string]$Database, [string]$Label) {
    $query = @'
SET NOCOUNT ON;
SELECT COUNT(*) FROM dbo.Mail WHERE MID = 53;
SELECT MID, RPID, CONVERT(varchar(1024), Msg, 2) FROM dbo.MailDeletionAudit ORDER BY MID;
'@
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        if (($rows -join "`n") -ceq "0`n53|4321|410042FF") {
            "PASS $Label deleted only the owned mailbox row"
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label expected deletion of just the owned mailbox row. Observed '$($rows -join ', ')'."
}

$restoreMailboxDeletion = @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
SET IDENTITY_INSERT dbo.Mail ON;
INSERT dbo.Mail (MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay, Msg)
SELECT MID, Priority, [Type], 1, SPID, SName, RPID, RName, TimetS, 2147483647, IID, Ver, [Index], Prefix, Num, Pay, Msg
FROM dbo.MailDeletionAudit WHERE MID = 53 AND RPID = 4321;
IF @@ROWCOUNT <> 1 THROW 51000, 'The deleted fixture mail could not be restored.', 1;
SET IDENTITY_INSERT dbo.Mail OFF;
DELETE dbo.MailDeletionAudit WHERE MID = 53 AND RPID = 4321;
COMMIT TRANSACTION;
'@

$seedMailboxAttachment = @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem,
                 XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale)
VALUES (0, 69, 466, 7, 270544960, 3, 41, 37, 197, 5, 6, 7, 8, 9, 10, 11, 12);
SET IDENTITY_INSERT dbo.Mail ON;
INSERT dbo.Mail (MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE,
                 IID, Ver, [Index], Prefix, Num, Pay, Msg)
VALUES (58, 3, 1, 0, 5432, 'FixtureRoster', 4321, 'FixtureCharacter', 123456789, 2147483647,
        69, 17, 466, 7, 3, 0, 0x410042FF);
SET IDENTITY_INSERT dbo.Mail OFF;
CREATE TABLE dbo.MailAttachmentReadAudit (
    OldStatus tinyint NOT NULL, NewStatus tinyint NOT NULL, OldExpiry int NOT NULL, NewExpiry int NOT NULL
);
COMMIT TRANSACTION;
'@

$createMailboxAttachmentAudit = @'
CREATE TRIGGER dbo.AuditFixtureAttachmentRead ON dbo.Mail AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MailAttachmentReadAudit (OldStatus, NewStatus, OldExpiry, NewExpiry)
        SELECT d.[Status], i.[Status], d.TimetE, i.TimetE
        FROM inserted AS i JOIN deleted AS d ON i.MID = d.MID
        WHERE i.MID = 58 AND i.RPID = 4321 AND i.[Status] = 1;
END;
'@

function Assert-SessionMailboxAttachment([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds,
                                          [bool]$Returned) {
    $audit = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT OldStatus, NewStatus, OldExpiry, NewExpiry FROM dbo.MailAttachmentReadAudit;
'@))
    $oldStatus, $newStatus, $oldExpiry, $expiryText = ($audit -join "`n") -split '\|'
    [long]$expiry = 0
    $earliestExpiry = $StartSeconds + 3600
    $latestExpiry = $EndSeconds + 3600
    if ($audit.Count -ne 1 -or $oldStatus -cne '0' -or $newStatus -cne '1' -or $oldExpiry -cne '2147483647' -or
            ![long]::TryParse($expiryText, [ref]$expiry) -or $expiry -lt $earliestExpiry -or $expiry -gt $latestExpiry) {
        throw "$Label expected one attachment read update with expiry in [$earliestExpiry, $latestExpiry]. Observed '$($audit -join ', ')'."
    }

    if (!$Returned) {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT [Status], TimetE, IID, CONVERT(varchar(1024), Msg, 2)
FROM dbo.Mail WHERE MID = 58 AND RPID = 4321 AND [Type] = 1;
'@))
        if ($rows.Count -ne 1 -or $rows[0] -cne "1|$expiry|69|410042FF") {
            throw "$Label expected the attachment to remain read with its original item and body. Observed '$($rows -join ', ')'."
        }
        Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
UPDATE dbo.Mail SET [Status] = 0, TimetE = 2147483647
WHERE MID = 58 AND RPID = 4321 AND [Type] = 1 AND [Status] = 1 AND TimetE = $expiry AND IID = 69;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture attachment mail could not be reset.', 1;
"@)
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
DELETE dbo.MailAttachmentReadAudit;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture attachment read audit must contain one row.', 1;
'@)
    "PASS $Label marked the owned attachment read and set expiry once across both previews"
}

function Assert-SessionMailboxReturn([string]$Database, [string]$Label) {
    $query = @'
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay,
       CONVERT(varchar(1024), Msg, 2) FROM dbo.Mail WHERE MID = 58;
'@
    $expected = '58|3|2|0|4321|FixtureCharacter|5432|FixtureRoster|123456789|2147483647|69|17|466|7|3|0|410042FF'
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        if ($rows.Count -eq 1 -and $rows[0] -ceq $expected) {
            Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
UPDATE dbo.Mail SET [Type] = 1, SPID = 5432, SName = 'FixtureRoster', RPID = 4321, RName = 'FixtureCharacter', Pay = 37
WHERE MID = 58 AND RPID = 5432 AND [Type] = 2 AND [Status] = 0 AND IID = 69 AND Pay = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The returned fixture attachment could not be reset.', 1;
'@)
            "PASS $Label swapped the mailbox parties, cleared payment and preserved the returned attachment"
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label DataSvrT did not persist the expected owned mail return. Observed '$($rows -join ', ')'."
}

$seedMailboxClaim = @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem,
                 XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale)
VALUES (0, 318, 40004, 0, 0, 1, 41, 37, 199, 5, 6, 7, 8, 9, 10, 11, 12);
-- The Mail index column stores the signed SQL representation of wire word 40004.
SET IDENTITY_INSERT dbo.Mail ON;
INSERT dbo.Mail (MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE,
                 IID, Ver, [Index], Prefix, Num, Pay, Msg)
VALUES (62, 3, 2, 1, 5432, 'FixtureRoster', 4321, 'FixtureCharacter', 123456789, 2147483647,
        318, 199, -25532, 0, 1, 0, 0x410042FF);
SET IDENTITY_INSERT dbo.Mail OFF;
CREATE TABLE dbo.MailClaimAudit (
    OldType tinyint NOT NULL, NewType tinyint NOT NULL, OldStatus tinyint NOT NULL, NewStatus tinyint NOT NULL,
    OldExpiry int NOT NULL, NewExpiry int NOT NULL
);
CREATE TABLE dbo.ItemClaimAudit (OldPID int NOT NULL, NewPID int NOT NULL);
COMMIT TRANSACTION;
'@

$createMailboxClaimAudit = @'
CREATE TRIGGER dbo.AuditFixtureMailboxClaim ON dbo.Mail AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MailClaimAudit (OldType, NewType, OldStatus, NewStatus, OldExpiry, NewExpiry)
        SELECT d.[Type], i.[Type], d.[Status], i.[Status], d.TimetE, i.TimetE
        FROM inserted AS i JOIN deleted AS d ON i.MID = d.MID
        WHERE i.MID = 62 AND (i.[Type] = 0 OR i.[Status] = 3);
END;
'@

$createItemClaimAudit = @'
CREATE TRIGGER dbo.AuditFixtureItemClaim ON dbo.Item AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.ItemClaimAudit (OldPID, NewPID)
        SELECT d.PID, i.PID FROM inserted AS i JOIN deleted AS d ON i.IID = d.IID
        WHERE i.IID = 318 AND i.PID = 4321;
END;
'@

function Assert-SessionMailboxClaim([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds) {
    $query = @'
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay,
       CONVERT(varchar(1024), Msg, 2) FROM dbo.Mail WHERE MID = 62;
SELECT * FROM dbo.Item WHERE IID = 318;
SELECT * FROM dbo.MailClaimAudit;
SELECT * FROM dbo.ItemClaimAudit;
'@
    $earliestExpiry = $StartSeconds + 86400
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        $latestExpiry = [Math]::Max($EndSeconds, [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()) + 86400
        [long]$expiry = 0
        if ($rows.Count -eq 4 -and [long]::TryParse(($rows[0] -split '\|')[9], [ref]$expiry) -and
                $expiry -ge $earliestExpiry -and $expiry -le $latestExpiry -and
                $rows[0] -ceq "62|3|0|1|5432|FixtureRoster|4321|FixtureCharacter|123456789|$expiry|0|199|0|0|0|0|410042FF" -and
                $rows[1] -ceq '4321|318|40004|0|0|1|41|37|199|5|6|7|8|9|10|11|12' -and
                $rows[2] -ceq "2|0|1|1|2147483647|$expiry" -and $rows[3] -ceq '0|4321') {
            Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Mail SET [Type] = 2, TimetE = 2147483647, IID = 318, [Index] = -25532, Num = 1
WHERE MID = 62 AND RPID = 4321 AND [Type] = 0 AND [Status] = 1 AND TimetE = $expiry AND IID = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The claimed fixture message could not be reset.', 1;
UPDATE dbo.Item SET PID = 0 WHERE IID = 318 AND PID = 4321 AND [Index] = 40004 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The claimed fixture item could not be detached.', 1;
DELETE dbo.MailClaimAudit;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture mail claim audit must contain one row.', 1;
DELETE dbo.ItemClaimAudit;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture item claim audit must contain one row.', 1;
COMMIT TRANSACTION;
"@)
            "PASS $Label transferred the existing attachment once and cleared the owned mail with one-day expiry"
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label DataSvrT did not persist one exact attachment claim with expiry in [$earliestExpiry, $latestExpiry]. Observed '$($rows -join ', ')'."
}

function Assert-SessionMailboxClaimLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^normal LOG_DB\((3|14),51,4321,\d+,318,' })
    $expected = @(
        for ($index = 0; $index -lt $HarnessCount; ++$index) {
            'normal LOG_DB(3,51,4321,4321,318,40004,1,0,0)'
            'normal LOG_DB(14,51,4321,5432,318,2,40004,0,1)'
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the expected owner and mail claim audits. Observed '$($lines -join ', ')'."
    }
    "PASS DataSvrT recorded both original attachment claim audits for each Win32 harness"
}

$createMailboxSendAudit = @'
CREATE TRIGGER dbo.AuditFixtureMailboxSend ON dbo.Mail AFTER INSERT, UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MailSendAudit (MID, OldStatus, NewStatus)
        SELECT i.MID, COALESCE(d.[Status], 255), i.[Status]
        FROM inserted AS i LEFT JOIN deleted AS d ON i.MID = d.MID
        WHERE i.SPID = 4321 AND i.RPID = 5432 AND i.Msg = 0x4669787475726553656E644F6E65 AND i.[Status] = 0;
END;
'@

$createMailboxPostageAudit = @'
CREATE TRIGGER dbo.AuditFixtureMailboxPostage ON dbo.Item AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MailPostageAudit (OldNum, NewNum)
        SELECT d.Num, i.Num FROM inserted AS i JOIN deleted AS d ON i.IID = d.IID
        WHERE i.IID = 4917 AND d.PID = 4321 AND i.PID = 4321 AND i.Num < d.Num;
END;
'@

function Assert-SessionMailboxSend([string]$Database, [string]$Label, [long]$StartSeconds) {
    $query = @'
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay,
       CONVERT(varchar(1024), Msg, 2) FROM dbo.Mail WHERE Msg = 0x4669787475726553656E644F6E65;
SELECT MID, OldStatus, NewStatus FROM dbo.MailSendAudit;
'@
    $timer = [Diagnostics.Stopwatch]::StartNew()
    do {
        $rows = @(Invoke-SessionFixtureSql $Database @('-Q', $query))
        [int]$mid = 0
        [long]$sentAt = 0
        if ($rows.Count -eq 2 -and [int]::TryParse(($rows[0] -split '\|')[0], [ref]$mid) -and $mid -gt 0 -and
                [long]::TryParse(($rows[0] -split '\|')[8], [ref]$sentAt) -and
                $sentAt -ge $StartSeconds -and $sentAt -le [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() -and
                $rows[0] -ceq "$mid|0|0|0|4321|FixtureCharacter|5432|FixtureRoster|$sentAt|$($sentAt + 2592000)|0|0|0|0|0|0|4669787475726553656E644F6E65" -and
                $rows[1] -ceq "$mid|2|0") {
            Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Mail WHERE MID = $mid AND SPID = 4321 AND RPID = 5432 AND [Type] = 0 AND [Status] = 0 AND Msg = 0x4669787475726553656E644F6E65;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture sent mail could not be removed.', 1;
DELETE dbo.MailDeletionAudit WHERE MID = $mid AND SPID = 4321 AND RPID = 5432 AND Msg = 0x4669787475726553656E644F6E65;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture sent mail deletion audit could not be removed.', 1;
DELETE dbo.MailSendAudit WHERE MID = $mid AND OldStatus = 2 AND NewStatus = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture sent mail publish audit must contain one row.', 1;
COMMIT TRANSACTION;
"@)
            "PASS $Label published one exact ordinary mail with a 30-day expiry"
            return
        }
        Start-Sleep -Milliseconds 100
    } while ($timer.ElapsedMilliseconds -lt 5000)
    throw "$Label expected one published ordinary fixture mail. Observed '$($rows -join ', ')'."
}

function Assert-SessionPayableMailboxClaim([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds,
                                          [int]$Balance, [bool]$PostageAudit) {
    $lastPrice = $Balance - 37
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT 'Original', MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE,
       IID, Ver, [Index], Prefix, Num, Pay, CONVERT(varchar(1024), Msg, 2) FROM dbo.Mail WHERE MID IN (65, 66) ORDER BY MID;
SELECT 'Proceeds', MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE,
       IID, Ver, [Index], Prefix, Num, Pay, DATALENGTH(Msg)
FROM dbo.Mail WHERE SPID = 4321 AND RPID = 7401 ORDER BY IID;
SELECT 'Item', * FROM dbo.Item WHERE IID IN (322, 323, 4917) ORDER BY IID;
'@))
    if ($rows.Count -ne 7) {
        throw "$Label expected two claim settlements, two proceeds messages and three item rows. Observed '$($rows -join ', ')'."
    }

    $first = $rows[0] -split '\|'
    $last = $rows[1] -split '\|'
    $partialProceeds = $rows[2] -split '\|'
    $fullProceeds = $rows[3] -split '\|'
    [long]$firstExpiry = 0
    [long]$lastExpiry = 0
    [int]$partialMid = 0
    [int]$fullMid = 0
    [long]$partialTime = 0
    [long]$fullTime = 0
    if (![long]::TryParse($first[10], [ref]$firstExpiry) -or ![long]::TryParse($last[10], [ref]$lastExpiry) -or
        ![int]::TryParse($partialProceeds[1], [ref]$partialMid) -or ![int]::TryParse($fullProceeds[1], [ref]$fullMid) -or
        ![long]::TryParse($partialProceeds[9], [ref]$partialTime) -or ![long]::TryParse($fullProceeds[9], [ref]$fullTime) -or
        $partialMid -le 66 -or $fullMid -le $partialMid -or $partialTime -lt $StartSeconds -or $fullTime -gt $EndSeconds -or
        $fullTime -lt $partialTime -or $firstExpiry -lt ($StartSeconds + 86400) -or $lastExpiry -gt ($EndSeconds + 86400) -or
        $lastExpiry -lt $firstExpiry) {
        throw "$Label received unexpected payable-claim timestamps or sequence. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        "Original|65|3|0|1|7401|AddFixture|4321|FixtureCharacter|123456789|$firstExpiry|0|193|0|0|0|0|5031"
        "Original|66|3|0|1|7401|AddFixture|4321|FixtureCharacter|123456789|$lastExpiry|0|193|0|0|0|0|5032"
        "Proceeds|$partialMid|0|3|0|4321|FixtureCharacter|7401|AddFixture|$partialTime|2147483647|0|0|31|0|37|0|0"
        "Proceeds|$fullMid|0|3|0|4321|FixtureCharacter|7401|AddFixture|$fullTime|2147483647|4917|0|0|0|$lastPrice|0|0"
        'Item|4321|322|40004|0|4|1|0|0|193|0|0|0|0|0|0|0|0'
        'Item|4321|323|40004|0|4|1|0|0|193|0|0|0|0|0|0|0|0'
        "Item|0|4917|40005|0|0|$lastPrice|0|0|0|0|0|0|0|0|0|0|0"
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label payable owner, wallet or proceeds fields differ. Observed '$($rows -join ', ')'."
    }

    $restoreAudit = if ($PostageAudit) {
        "DELETE dbo.MailPostageAudit WHERE OldNum = $Balance AND NewNum = $lastPrice;`n" +
        "IF @@ROWCOUNT <> 1 THROW 51000, 'The payable debit audit could not be reset.', 1;"
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Mail WHERE MID IN ($partialMid, $fullMid) AND SPID = 4321 AND RPID = 7401 AND [Type] = 3;
IF @@ROWCOUNT <> 2 THROW 51000, 'The payable proceeds messages could not be reset.', 1;
DELETE dbo.MailDeletionAudit WHERE MID IN ($partialMid, $fullMid) AND SPID = 4321 AND RPID = 7401;
IF @@ROWCOUNT <> 2 THROW 51000, 'The payable proceeds deletion audit could not be reset.', 1;
UPDATE dbo.Mail SET [Type] = 1, [Status] = 0, TimetE = 2147483647,
    IID = CASE MID WHEN 65 THEN 322 ELSE 323 END, Num = 1, Pay = CASE MID WHEN 65 THEN 37 ELSE $lastPrice END
WHERE MID IN (65, 66) AND SPID = 7401 AND RPID = 4321 AND [Type] = 0 AND [Status] = 1 AND IID = 0;
IF @@ROWCOUNT <> 2 THROW 51000, 'The original payable messages could not be reset.', 1;
UPDATE dbo.Item SET PID = 0 WHERE IID IN (322, 323) AND PID = 4321 AND Num = 1;
IF @@ROWCOUNT <> 2 THROW 51000, 'The purchased fixture attachments could not be reset.', 1;
UPDATE dbo.Item SET PID = 4321, Num = $Balance WHERE IID = 4917 AND PID = 0 AND Num = $lastPrice;
IF @@ROWCOUNT <> 1 THROW 51000, 'The detached wallet could not be reset.', 1;
$restoreAudit
COMMIT TRANSACTION;
"@)
    "PASS $Label verified partial payment, exact wallet detachment and both seller proceeds messages"
}

function Assert-SessionMailboxPostage([string]$Database, [string]$Label, [bool]$Plain, [int]$Attachments, [bool]$Payable) {
    $initial = Get-InitialFixtureWallet $Attachments $Payable
    $afterStorage = $initial - 60
    $afterPlain = $afterStorage - 5 * [int]$Plain
    $expected = @(
        "$initial|$afterStorage"
        if ($Plain) { "$afterStorage|$afterPlain" }
        for ($index = 0; $index -lt $Attachments; ++$index) {
            $old = $afterPlain - 100 * $index
            "$old|$($old - 100)"
        }
        "4321|$($afterPlain - 100 * $Attachments)"
    )
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT OldNum, NewNum FROM dbo.MailPostageAudit ORDER BY OldNum DESC;
SELECT PID, Num FROM dbo.Item WHERE IID = 4917;
'@))
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label expected wallet IID 4917 and exact storage and postage debits '$($expected -join ', ')'. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', 'SET NOCOUNT ON; DELETE dbo.MailPostageAudit;')
}

function Initialize-SessionMailboxAttachmentSend([string]$Database, [bool]$Attached, [bool]$Priced, [bool]$Stack) {
    $wallet = Get-InitialFixtureWallet ([int]$Attached + [int]$Priced + 2 * [int]$Stack) $false
    $items = @(
        if ($Attached) { '(4321, 4149, 40004, 0, 0, 1, 41, 37, 213, 5, 6, 7, 8, 9, 10, 11, 12)' }
        if ($Priced) {
            '(4321, 4405, 40004, 0, 0, 1, 41, 37, 213, 5, 6, 7, 8, 9, 10, 11, 12)'
            '(5432, 5941, 40005, 0, 0, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)'
        }
        if ($Stack) {
            '(4321, 3637, 40009, 0, 0, 4, 0, 0, 207, 0, 0, 0, 0, 0, 0, 0, 0)'
            '(4321, 3893, 40008, 0, 0, 5, 0, 0, 205, 0, 0, 0, 0, 0, 0, 0, 0)'
        }
    ) -join ",`n    "
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Item SET Num = $wallet WHERE IID = 4917 AND PID = 4321 AND Num = 120;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture attachment postage wallet could not be funded.', 1;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem,
                 XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale)
VALUES $items;
CREATE TABLE dbo.MailAttachmentSendAudit (
    MID int NOT NULL, OldType tinyint NOT NULL, NewType tinyint NOT NULL, OldStatus tinyint NOT NULL, NewStatus tinyint NOT NULL,
    OldExpiry int NOT NULL, NewExpiry int NOT NULL, OldIID int NOT NULL, NewIID int NOT NULL,
    OldPay int NOT NULL, NewPay int NOT NULL
);
CREATE TABLE dbo.ItemAttachmentSendAudit (IID int NOT NULL, OldPID int NOT NULL, NewPID int NOT NULL);
COMMIT TRANSACTION;
"@)
}

$createMailboxAttachmentSendAudit = @'
CREATE TRIGGER dbo.AuditFixtureMailboxAttachmentSend ON dbo.Mail AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MailAttachmentSendAudit (MID, OldType, NewType, OldStatus, NewStatus, OldExpiry, NewExpiry, OldIID, NewIID, OldPay, NewPay)
        SELECT i.MID, d.[Type], i.[Type], d.[Status], i.[Status], d.TimetE, i.TimetE, d.IID, i.IID, d.Pay, i.Pay
        FROM inserted AS i JOIN deleted AS d ON i.MID = d.MID
        WHERE i.SPID = 4321 AND i.RPID = 5432
          AND i.Msg IN (0x466978747572654174746163686D656E74, 0x466978747572655072696365644174746163686D656E74,
                        0x4669787475726557686F6C65537461636B, 0x4669787475726553706C6974537461636B);
END;
'@

$createItemAttachmentSendAudit = @'
CREATE TRIGGER dbo.AuditFixtureItemAttachmentSend ON dbo.Item AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.ItemAttachmentSendAudit (IID, OldPID, NewPID)
        SELECT i.IID, d.PID, i.PID FROM inserted AS i JOIN deleted AS d ON i.IID = d.IID
        WHERE i.IID IN (4149, 4405) AND (d.PID <> 5432 OR i.PID <> 4321);
END;
'@

function Assert-SessionMailboxAttachmentSend([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds,
                                             [bool]$Priced) {
    $iid = if ($Priced) { 4405 } else { 4149 }
    $body = if ($Priced) { '466978747572655072696365644174746163686D656E74' } else { '466978747572654174746163686D656E74' }
    $price = if ($Priced) { 37 } else { 0 }
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay,
       CONVERT(varchar(1024), Msg, 2) FROM dbo.Mail WHERE Msg = 0x$body;
SELECT * FROM dbo.Item WHERE IID = $iid;
SELECT a.* FROM dbo.MailAttachmentSendAudit AS a JOIN dbo.Mail AS m ON a.MID = m.MID
    WHERE m.Msg = 0x$body ORDER BY OldStatus DESC, OldType DESC, NewType DESC;
SELECT OldPID, NewPID FROM dbo.ItemAttachmentSendAudit WHERE IID = $iid ORDER BY OldPID DESC;
"@))
    [int]$mid = 0
    [long]$sentAt = 0
    [long]$readExpiry = 0
    [long]$claimExpiry = 0
    if ($rows.Count -ne 7 -or ![int]::TryParse(($rows[0] -split '\|')[0], [ref]$mid) -or $mid -le 55 -or
            ![long]::TryParse(($rows[0] -split '\|')[8], [ref]$sentAt) -or
            ![long]::TryParse(($rows[0] -split '\|')[9], [ref]$claimExpiry) -or
            ![long]::TryParse(($rows[4] -split '\|')[6], [ref]$readExpiry) -or
            $sentAt -lt $StartSeconds -or $sentAt -gt $EndSeconds -or
            $readExpiry -lt ($sentAt + 3600) -or $readExpiry -gt ($EndSeconds + 3600) -or
            $claimExpiry -lt ($readExpiry - 3600 + 86400) -or $claimExpiry -gt ($EndSeconds + 86400)) {
        throw "$Label did not persist one delivered, read and claimed attachment with the expected lifetimes. Observed '$($rows -join ', ')'."
    }
    $stagedExpiry = $sentAt + $(if ($Priced) { 3600 } else { 172800 })
    $expected = @(
        "$mid|0|0|1|4321|FixtureCharacter|5432|FixtureRoster|$sentAt|$claimExpiry|0|213|0|0|0|0|$body"
        "5432|$iid|40004|0|0|1|41|37|213|5|6|7|8|9|10|11|12"
        "$mid|1|1|2|0|$stagedExpiry|$stagedExpiry|$iid|$iid|$price|$price"
        "$mid|1|0|1|1|$readExpiry|$claimExpiry|$iid|0|$price|0"
        "$mid|1|1|0|1|$stagedExpiry|$readExpiry|$iid|$iid|$price|$price"
        '4321|0'
        '0|5432'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label expected the exact publication, preview, claim and owner transfers. Observed '$($rows -join ', ')'."
    }
    $restoreProceeds = ''
    if ($Priced) {
        $proceeds = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay, DATALENGTH(Msg)
    FROM dbo.Mail WHERE SPID = 5432 AND RPID = 4321 AND [Type] = 3;
SELECT * FROM dbo.Item WHERE IID = 5941;
'@))
        [int]$proceedsMid = 0
        [long]$paidAt = 0
        if ($proceeds.Count -ne 2 -or ![int]::TryParse(($proceeds[0] -split '\|')[0], [ref]$proceedsMid) -or
            ![long]::TryParse(($proceeds[0] -split '\|')[8], [ref]$paidAt) -or $proceedsMid -le $mid -or
            $paidAt -ne ($claimExpiry - 86400) -or
            $proceeds[0] -cne "$proceedsMid|0|3|0|5432|FixtureRoster|4321|FixtureCharacter|$paidAt|2147483647|0|0|31|0|37|0|0" -or
            $proceeds[1] -cne '5432|5941|40005|0|0|43|0|0|0|0|0|0|0|0|0|0|0') {
            throw "$Label expected one exact seller proceeds message and the buyer's remaining wallet. Observed '$($proceeds -join ', ')'."
        }
        $restoreProceeds = @"
DELETE dbo.Mail WHERE MID = $proceedsMid AND SPID = 5432 AND RPID = 4321 AND [Type] = 3 AND Num = 37;
IF @@ROWCOUNT <> 1 THROW 51000, 'The seller proceeds could not be reset.', 1;
DELETE dbo.MailDeletionAudit WHERE MID = $proceedsMid AND SPID = 5432 AND RPID = 4321 AND [Type] = 3;
IF @@ROWCOUNT <> 1 THROW 51000, 'The seller proceeds deletion could not be reset.', 1;
UPDATE dbo.Item SET Num = 80 WHERE IID = 5941 AND PID = 5432 AND Num = 43;
IF @@ROWCOUNT <> 1 THROW 51000, 'The buyer wallet could not be reset.', 1;
"@
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Mail WHERE MID = $mid AND SPID = 4321 AND RPID = 5432 AND [Type] = 0 AND [Status] = 1
    AND Msg = 0x$body;
IF @@ROWCOUNT <> 1 THROW 51000, 'The claimed fixture delivery could not be removed.', 1;
DELETE dbo.MailDeletionAudit WHERE MID = $mid AND SPID = 4321 AND RPID = 5432 AND Msg = 0x$body;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture delivery deletion audit could not be removed.', 1;
UPDATE dbo.Item SET PID = 4321 WHERE IID = $iid AND PID = 5432 AND [Index] = 40004 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The sent fixture item could not be returned to its original owner.', 1;
DELETE dbo.MailAttachmentSendAudit WHERE MID = $mid;
DELETE dbo.ItemAttachmentSendAudit WHERE IID = $iid;
$restoreProceeds
COMMIT TRANSACTION;
"@)
    if ($Priced) { "PASS $Label verified the one-hour priced attachment sale and precise seller proceeds" }
    else { "PASS $Label published, previewed and claimed one exact attachment through both live characters" }
}

function Assert-SessionMailboxSendLogs([string]$Directory, [int]$HarnessCount, [bool]$Plain, [int]$AttachmentCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^normal LOG_DB\(4,49,4321,0,4917,' })
    $expected = @(
        for ($index = 0; $index -lt $HarnessCount; ++$index) {
            if ($Plain) { 'normal LOG_DB(4,49,4321,0,4917,40005,-5,0,0)' }
            for ($attachment = 0; $attachment -lt $AttachmentCount; ++$attachment) {
                'normal LOG_DB(4,49,4321,0,4917,40005,-100,0,0)'
            }
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the ordered reason-49 postage audits. Observed '$($lines -join ', ')'."
    }
    "PASS DataSvrT recorded the exact postage audit for both Win32 harnesses"
}

function Assert-SessionMailboxAttachmentSendLogs([string]$Directory, [int]$HarnessCount, [bool]$Priced) {
    $iid = if ($Priced) { 4405 } else { 4149 }
    $price = if ($Priced) { 37 } else { 0 }
    $lines = @(Get-LogContents $Directory | Where-Object {
        $_ -cmatch "^(normal|error) LOG_DB\((?:-?\d+,){4}$iid," -or
        ($Priced -and $_ -cmatch '^(normal|error) LOG_DB\((?:4,51,5432,0,5941|14,48,5432,4321,0),')
    })
    $expected = @(
        for ($index = 0; $index -lt $HarnessCount; ++$index) {
            "normal LOG_DB(3,50,4321,0,$iid,40004,1,0,0)"
            "normal LOG_DB(14,48,4321,5432,$iid,1,0,1,$price)"
            "normal LOG_DB(3,51,5432,5432,$iid,40004,1,0,0)"
            if ($Priced) {
                'normal LOG_DB(4,51,5432,0,5941,40005,-37,0,0)'
                'normal LOG_DB(14,48,5432,4321,0,3,31,37,0)'
            }
            "normal LOG_DB(14,51,5432,4321,$iid,1,0,0,1)"
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact detach, send and claim audits. Observed '$($lines -join ', ')'."
    }
    "PASS DataSvrT recorded the exact attachment detach, send and claim audits"
}

function Assert-SessionStackMail([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay,
       CONVERT(varchar(1024), Msg, 2) FROM dbo.Mail
WHERE Msg IN (0x4669787475726557686F6C65537461636B, 0x4669787475726553706C6974537461636B) ORDER BY MID;
SELECT * FROM dbo.Item WHERE IID IN (3637, 3893) ORDER BY IID;
SELECT * FROM dbo.Item WHERE PID = 5432 AND [Index] = 40008 ORDER BY IID;
SELECT a.* FROM dbo.MailAttachmentSendAudit AS a JOIN dbo.Mail AS m ON a.MID = m.MID
WHERE m.Msg IN (0x4669787475726557686F6C65537461636B, 0x4669787475726553706C6974537461636B)
ORDER BY a.MID, a.OldStatus DESC, a.OldType DESC, a.NewType DESC;
'@))
    if ($rows.Count -ne 11) {
        throw "$Label expected two converted stack mails, three item rows and six transitions. Observed '$($rows -join ', ')'."
    }
    $whole = $rows[0] -split '\|'
    $split = $rows[1] -split '\|'
    $newItem = $rows[4] -split '\|'
    [int]$allocatedId = 0
    if (![int]::TryParse($newItem[1], [ref]$allocatedId) -or $allocatedId -le 4917) {
        throw "$Label expected a fresh IID for the received split. Observed '$($rows[4])'."
    }
    $expected = @(
        "$($whole[0])|0|0|1|4321|FixtureCharacter|5432|FixtureRoster|$($whole[8])|$($whole[9])|0|207|0|0|0|0|4669787475726557686F6C65537461636B"
        "$($split[0])|0|0|1|4321|FixtureCharacter|5432|FixtureRoster|$($split[8])|$($split[9])|0|205|0|0|0|0|4669787475726553706C6974537461636B"
        '5432|3637|40009|0|0|4|0|0|207|0|0|0|0|0|0|0|0'
        '4321|3893|40008|0|0|3|0|0|205|0|0|0|0|0|0|0|0'
        "5432|$allocatedId|40008|0|0|2|0|0|0|0|0|0|0|0|0|0|0"
        for ($i = 0; $i -lt 2; ++$i) {
            $mail = if ($i -eq 0) { $whole } else { $split }
            $mid = [int]$mail[0]
            $oldId = if ($i -eq 0) { 3637 } else { 0 }
            $sentAt = [long]$mail[8]
            $claimedExpiry = [long]$mail[9]
            $readExpiry = [long](($rows[7 + 3 * $i] -split '\|')[6])
            if ($mid -le 55 -or $sentAt -lt $StartSeconds -or $sentAt -gt $EndSeconds -or
                $readExpiry -lt ($sentAt + 3600) -or $readExpiry -gt ($EndSeconds + 3600) -or
                $claimedExpiry -lt ($readExpiry - 3600 + 86400) -or $claimedExpiry -gt ($EndSeconds + 86400)) {
                throw "$Label stack mail $mid does not have the expected send, read and claim expiries."
            }
            $publishedExpiry = $sentAt + 172800
            "$mid|1|1|2|0|$publishedExpiry|$publishedExpiry|$oldId|$oldId|0|0"
            "$mid|1|0|1|1|$readExpiry|$claimedExpiry|$oldId|0|0|0"
            "$mid|1|1|0|1|$publishedExpiry|$readExpiry|$oldId|$oldId|0|0"
        }
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label expected the exact whole and split attachment transitions and quantities. Observed '$($rows -join ', ')'."
    }
    $mids = "$([int]$whole[0]), $([int]$split[0])"
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE IID = $allocatedId AND PID = 5432 AND [Index] = 40008 AND Num = 2;
IF @@ROWCOUNT <> 1 THROW 51000, 'The generated split stack could not be reset.', 1;
UPDATE dbo.Item SET PID = 4321 WHERE IID = 3637 AND PID = 5432 AND [Index] = 40009 AND Num = 4;
IF @@ROWCOUNT <> 1 THROW 51000, 'The whole stack could not be returned.', 1;
UPDATE dbo.Item SET Num = 5 WHERE IID = 3893 AND PID = 4321 AND [Index] = 40008 AND Num = 3;
IF @@ROWCOUNT <> 1 THROW 51000, 'The source split stack could not be reset.', 1;
DELETE dbo.Mail WHERE MID IN ($mids) AND SPID = 4321 AND RPID = 5432 AND [Type] = 0 AND [Status] = 1;
IF @@ROWCOUNT <> 2 THROW 51000, 'The converted stack mail could not be reset.', 1;
DELETE dbo.MailDeletionAudit WHERE MID IN ($mids) AND SPID = 4321 AND RPID = 5432;
IF @@ROWCOUNT <> 2 THROW 51000, 'The stack mail deletion audit could not be reset.', 1;
DELETE dbo.MailAttachmentSendAudit WHERE MID IN ($mids);
IF @@ROWCOUNT <> 6 THROW 51000, 'The stack publication and claim audits could not be reset.', 1;
COMMIT TRANSACTION;
"@)
    "PASS $Label verified exact whole and split mail transitions and persisted sender and recipient quantities"
}

function Assert-SessionStackMailLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object {
        $_ -cmatch '^(normal|error) LOG_DB\((?:(?:3|4),50,4321,0,(?:3637|3893)|14,48,4321,5432,(?:3637|3893)|3,51,5432,5432,3637|2,51,5432,0,\d+,40008|14,51,5432,4321,(?:3637,1,0|0,1,40008)),'
    })
    if ($lines.Count -ne 8 * $HarnessCount) {
        throw "DataSvrT did not log eight stack operations per harness. Observed '$($lines -join ', ')'."
    }
    $expected = @(
        for ($i = 0; $i -lt $HarnessCount; ++$i) {
            $generatedId = [int](($lines[8 * $i + 6] -split ',')[4])
            'normal LOG_DB(3,50,4321,0,3637,40009,0,0,0)'
            'normal LOG_DB(14,48,4321,5432,3637,1,0,4,0)'
            'normal LOG_DB(4,50,4321,0,3893,40008,-2,0,0)'
            'normal LOG_DB(14,48,4321,5432,3893,1,40008,2,0)'
            'normal LOG_DB(3,51,5432,5432,3637,40009,4,0,0)'
            'normal LOG_DB(14,51,5432,4321,3637,1,0,0,4)'
            "normal LOG_DB(2,51,5432,0,$generatedId,40008,2,0,0)"
            'normal LOG_DB(14,51,5432,4321,0,1,40008,0,2)'
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact stack send and claim order. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT recorded the exact whole and split stack send and claim audits'
}

function Assert-SessionPayableMailboxClaimLogs([string]$Directory, [int]$HarnessCount, [int]$LastPrice) {
    $lines = @(Get-LogContents $Directory | Where-Object {
        $_ -cmatch '^(normal|error) LOG_DB\((?:(?:3|14),51,4321,\d+,(?:322|323)|[34],51,4321,\d+,4917|14,48,4321,7401,\d+),'
    })
    $expected = @(
        for ($index = 0; $index -lt $HarnessCount; ++$index) {
            'normal LOG_DB(3,51,4321,4321,322,40004,1,0,0)'
            'normal LOG_DB(4,51,4321,0,4917,40005,-37,0,0)'
            'normal LOG_DB(14,48,4321,7401,0,3,31,37,0)'
            'normal LOG_DB(14,51,4321,7401,322,1,0,0,1)'
            'normal LOG_DB(3,51,4321,4321,323,40004,1,0,0)'
            'normal LOG_DB(3,51,4321,0,4917,40005,0,0,0)'
            "normal LOG_DB(14,48,4321,7401,4917,3,0,$LastPrice,0)"
            'normal LOG_DB(14,51,4321,7401,323,1,0,0,1)'
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact payable claim audits. Observed '$($lines -join ', ')'."
    }
    "PASS DataSvrT recorded both ordered four-entry payable claim audits for both Win32 harnesses"
}

$seedProceedsRedemption = @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
INSERT dbo.Item VALUES (0, 6401, 31, 0, 0, 28, 0, 0, 145, 0, 0, 0, 0, 0, 0, 0, 0);
SET IDENTITY_INSERT dbo.Mail ON;
INSERT dbo.Mail (MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay, Msg)
VALUES
    (67, 0, 3, 0, 5432, 'FixtureRoster', 7401, 'AddFixture', 123456789, 2147483647, 0, 0, 31, 0, 37, 0, 0x),
    (68, 0, 3, 0, 5432, 'FixtureRoster', 7401, 'AddFixture', 123456789, 2147483647, 6401, 0, 0, 0, 28, 0, 0x);
SET IDENTITY_INSERT dbo.Mail OFF;
COMMIT TRANSACTION;
'@

function Assert-SessionProceedsRedemption([string]$Database, [string]$Label, [long]$StartSeconds, [long]$EndSeconds) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay, DATALENGTH(Msg)
    FROM dbo.Mail WHERE MID IN (67, 68) ORDER BY MID;
SELECT * FROM dbo.Item WHERE IID IN (6401, 6402) OR PID = 7401 ORDER BY IID;
'@))
    [long]$generatedExpiry = 0
    [long]$detachedExpiry = 0
    if ($rows.Count -ne 3 -or ![long]::TryParse(($rows[0] -split '\|')[9], [ref]$generatedExpiry) -or
        ![long]::TryParse(($rows[1] -split '\|')[9], [ref]$detachedExpiry) -or
        $generatedExpiry -lt ($StartSeconds + 86400) -or $detachedExpiry -gt ($EndSeconds + 86400) -or
        $detachedExpiry -lt $generatedExpiry) {
        throw "$Label did not persist both proceeds claims with valid ordered expiry times. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        "67|0|0|1|5432|FixtureRoster|7401|AddFixture|123456789|$generatedExpiry|0|0|0|0|0|0|0"
        "68|0|0|1|5432|FixtureRoster|7401|AddFixture|123456789|$detachedExpiry|0|0|0|0|0|0|0"
        '7401|6402|31|0|0|65|0|0|0|0|0|0|0|0|0|0|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label expected one generated and credited wallet and no detached source. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE IID = 6402 AND PID = 7401 AND Num = 65;
IF @@ROWCOUNT <> 1 THROW 51000, 'The generated seller wallet could not be reset.', 1;
INSERT dbo.Item VALUES (0, 6401, 31, 0, 0, 28, 0, 0, 145, 0, 0, 0, 0, 0, 0, 0, 0);
UPDATE dbo.Mail SET [Type] = 3, [Status] = 0, TimetE = 2147483647,
    IID = CASE MID WHEN 67 THEN 0 ELSE 6401 END, [Index] = CASE MID WHEN 67 THEN 31 ELSE 0 END,
    Num = CASE MID WHEN 67 THEN 37 ELSE 28 END
WHERE MID IN (67, 68) AND SPID = 5432 AND RPID = 7401 AND [Type] = 0 AND [Status] = 1 AND IID = 0;
IF @@ROWCOUNT <> 2 THROW 51000, 'The cleared proceeds messages could not be reset.', 1;
COMMIT TRANSACTION;
'@)
    "PASS $Label created the seller wallet, merged detached proceeds, erased the source and converted both messages"
}

function Assert-SessionProceedsRedemptionLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object {
        $_ -cmatch '^(normal|error) LOG_DB\((?:1|2|4|14),51,7401,'
    })
    $expected = @(
        for ($index = 0; $index -lt $HarnessCount; ++$index) {
            'normal LOG_DB(2,51,7401,0,6402,31,37,0,0)'
            'normal LOG_DB(14,51,7401,5432,0,3,31,0,37)'
            'normal LOG_DB(4,51,7401,0,6402,31,28,0,0)'
            'normal LOG_DB(1,51,7401,0,6401,31,28,37120,0)'
            'normal LOG_DB(14,51,7401,5432,6401,3,0,0,28)'
        }
    )
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact proceeds redemption audit order. Observed '$($lines -join ', ')'."
    }
    "PASS DataSvrT recorded the exact wallet and mailbox audits for both proceeds forms"
}

$id = [Guid]::NewGuid().ToString('N')
$catalog = 'MainSvrTDataSession' + $id
$dsn = 'MainSvrTData' + $id.Substring(0, 20)
$root = Join-Path ([IO.Path]::GetTempPath()) ('mainsvrt-data-session-' + $id)
$dataDirectory = Join-Path $root 'Data'
[void][IO.Directory]::CreateDirectory((Join-Path $dataDirectory 'Log'))
"Trace directory $root"

$createdCatalog = $false
$createdDsn = $false
$reservation = $null
$dataProcess = $null
$authProcess = $null
$authPort = 0
$imageBundle = $null
try {
    # Acquire and preflight every selected image before SQL/DSN/listener work.
    $imageBundle = Enter-TestImageBundle -Sources $imageSources -SnapshotDirectory $root
    [IO.File]::WriteAllText((Join-Path $root 'fixture-images.json'),
        (@{immutableInputs = @($imageBundle.Inputs.ToArray()); harnessSources = $harnesses; harnessRoles = $harnessRoles} | ConvertTo-Json -Depth 8),
        [Text.UTF8Encoding]::new($false))
    $dataPath = $imageBundle.Images.DataPeer
    if ($authPath) { $authPath = $imageBundle.Images.AuthPeer }
    foreach ($label in @($harnesses.Keys)) { $harnesses[$label] = $imageBundle.Images[$harnessRoles[$label]] }
    Invoke-SessionFixtureSql 'master' @('-Q', "CREATE DATABASE [$catalog];")
    $createdCatalog = $true
    Invoke-SessionFixtureSql $catalog @('-i', $schema)
    if ($VerifyStatAllocation) { Initialize-SessionStatAllocation $catalog }
    if ($VerifySkillProgression) { Initialize-SessionSkillProgression $catalog }
    if ($VerifyVitalityProgression) { Initialize-SessionVitalityProgression $catalog }
    if ($VerifyGenericSkillProgression) { Initialize-SessionGenericSkillProgression $catalog }
    if ($exerciseWeaponLoad) { Initialize-SessionWeaponLoad $catalog $VerifyManualEquipment.IsPresent }
    if ($VerifyMonsterExperience) { Initialize-SessionMonsterExperience $catalog }
    if ($VerifyThunder) { Initialize-SessionThunder $catalog }
    if ($VerifyGroundItems) { Initialize-SessionGroundItems $catalog }
    if ($VerifyMonsterMoney) { Initialize-SessionMonsterMoney $catalog }
    if ($VerifyMonsterAcquisition) { Initialize-SessionMonsterAcquisition $catalog }
    if ($VerifyNpcMerchant) { Initialize-SessionNpcMerchant $catalog }
    if ($VerifyItemDrop) { Initialize-SessionItemDrop $catalog }
    if ($VerifyQuestInteraction) { Initialize-SessionQuestInteraction $catalog }
    if ($VerifyArmor) { Initialize-SessionArmor $catalog }
    if ($VerifyShieldTwoHand) { Initialize-SessionShieldTwoHand $catalog }
    if ($VerifyQuestPointRewards) { Initialize-SessionQuestPointRewards $catalog }
    if ($VerifyQuestExperience) { Initialize-SessionQuestExperience $catalog }
    if ($VerifyLearnedBlocking) { Initialize-SessionLearnedBlocking $catalog }
    if ($VerifyQuestTeleport) { Initialize-SessionQuestTeleport $catalog }
    if ($VerifyUpperSlash) { Initialize-SessionUpperSlash $catalog }
    if ($VerifyMageFire) { Initialize-SessionMageFire $catalog }
    if ($VerifyQuestGeneralState) { Initialize-SessionQuestGeneralState $catalog }
    if ($VerifyPlayerAutosave) { Initialize-SessionPlayerAutosave $catalog }
    if ($VerifyPlayerTrade) { Initialize-SessionPlayerTrade $catalog }
    if ($VerifyPlayerCombat) { Initialize-SessionPlayerCombat $catalog }
    if ($VerifyPlayerLethal) { Initialize-SessionPlayerLethal $catalog; if ($VerifyPkVictimSql) { Initialize-SessionPkVictim $catalog $VerifyPkDropSql.IsPresent } }
    if ($VerifyPrivateShop) { Initialize-SessionPrivateShop $catalog }
    if ($VerifyArcherPassive) { Initialize-SessionArcherPassive $catalog }
    if ($VerifyKnightPhysicalPassive) { Initialize-SessionKnightPhysicalPassive $catalog; if ($VerifyKnightFatalPassiveSql) { Initialize-SessionKnightFatalPassive $catalog } }
    if ($VerifyPartyExperience) { Initialize-SessionPartyExperience $catalog }
    if ($VerifyEquipmentTransfers) { Initialize-SessionEquipmentTransfers $catalog }
    if ($VerifyCocoonTransformSql) { Initialize-SessionCocoonTransform $catalog } elseif ($VerifyMageHealingSql) { Initialize-SessionMageHealing $catalog } elseif ($VerifyMagePlayerFire) { Initialize-SessionMagePlayerFire $catalog }
    if ($VerifyArcherBow) { Initialize-SessionArcherBow $catalog }
    if ($VerifyItemDestruction) { Initialize-SessionItemDestruction $catalog }
    if ($VerifyItemOperation57) { Initialize-SessionItemOperation57 $catalog }
    if ($VerifyItemProtection99) { Initialize-SessionProtection99 $catalog }
    if ($VerifyItemCharming) { Initialize-SessionCharm82 $catalog }
    if ($VerifyItemPrefixChange) { Initialize-SessionPrefix88 $catalog }
    if ($VerifyOrnament) { Initialize-SessionOrnament $catalog }
    if ($VerifyGuildEntry) { Initialize-SessionGuildEntry $catalog }
    if ($VerifyGuildRankPermissions) { Initialize-SessionGuildRankPermissions $catalog }
    if ($VerifyGuildExperience) { Initialize-SessionGuildExperience $catalog }
    if ($VerifyGuildRename) { Initialize-SessionGuildRename $catalog }
    if ($VerifyGuildAppointment) { Initialize-SessionGuildAppointment $catalog }
    if ($VerifyPlayerRename) { Initialize-SessionPlayerRename $catalog }
    if ($VerifyAuthReward) { Initialize-SessionAuthReward $catalog } elseif ($VerifyPaidEpochPotion) { Initialize-SessionPaidEpochPotion $catalog $PaidEpochPotionType } elseif ($VerifyPaidSelfRevival) { Initialize-SessionPaidSelfRevival $catalog $PaidSelfRevivalPercent } elseif ($VerifyPaidDeathBuff) { Initialize-SessionPaidDeathBuff $catalog }
    if ($VerifyEventExchange) { Initialize-SessionEventExchange $catalog }
    if ($VerifySponsorEvent) { Initialize-SessionSponsorEvent $catalog }
    if ($VerifyDiceEvent) { Initialize-SessionDiceEvent $catalog }
    if ($VerifyAppearanceEvent) { Initialize-SessionAppearanceEvent $catalog }
    if ($VerifyGearPrefixes) { Initialize-SessionGearPrefixes $catalog }
    if ($VerifyGeneratedQuest) { Initialize-SessionGeneratedQuest $catalog $GeneratedQuestProfile }
    if ($VerifyGeneratedGearLoot) { Initialize-SessionGeneratedGearLoot $catalog $GeneratedGearLootProfile }
    if ($VerifyPairedPvp) { Initialize-SessionPairedPvp $catalog $PairedPvpProfile }
    if ($VerifyGuildInvitation) { Initialize-SessionGuildInvitation $catalog }
    if ($VerifyStatRespec) { Initialize-SessionStatRespec $catalog $StatRespecProfile }
    if ($VerifySkillReset) { Initialize-SessionSkillReset $catalog $SkillResetProfile }
    if ($VerifySpecialtyChange) { Initialize-SessionSpecialtyChange $catalog $SpecialtyChangeProfile }
    if ($VerifyItemEnforceMix) { Initialize-SessionItemEnforceMix $catalog $ItemEnforceMixProfile }
    if ($VerifyRewardBoxes) { Initialize-SessionRewardBoxes $catalog $RewardBoxesProfile }
    if ($VerifyMora) { Initialize-SessionMora $catalog $MoraProfile }
    if ($VerifyCooking) { Initialize-SessionCooking $catalog $CookingProfile }
    if ($VerifyAllianceFormationSql) { Initialize-SessionGuildAllianceFormation $catalog } elseif ($VerifyGuildAllianceSql) { Initialize-SessionGuildAlliance $catalog } elseif ($VerifyPaidChat) { Initialize-SessionPaidChat $catalog } elseif ($VerifyGuildCreation) { Initialize-SessionGuildCreation $catalog } elseif ($VerifyGuildSecession) { Initialize-SessionGuildSecession $catalog }
    if ($VerifyMentoringSql) { Initialize-SessionMentoring $catalog }
    if ($VerifyGuildMemberRemoval) { Initialize-SessionGuildRemoval $catalog }
    if ($VerifyPartyLoot) { Initialize-SessionPartyLoot $catalog }
    if ($MentoringSettlement) { Initialize-SessionMentoringSettlement $catalog }
    if ($VerifyBatchStorage) { Initialize-SessionBatchStorage $catalog }
    if ($VerifyPartialStorage) {
        Invoke-SessionFixtureSql $catalog @('-Q', $seedPartialStorage)
    }
    if ($VerifyProceedsRedemption) {
        Invoke-SessionFixtureSql $catalog @('-Q', $seedProceedsRedemption)
    }
    if ($VerifyMailboxAttachment -or $VerifyMailboxReturn) {
        Invoke-SessionFixtureSql $catalog @('-Q', $seedMailboxAttachment)
    }
    if ($VerifyMailboxAttachment) {
        Invoke-SessionFixtureSql $catalog @('-Q', $createMailboxAttachmentAudit)
    }
    if ($VerifyMailboxReturn) {
        Invoke-SessionFixtureSql $catalog @('-Q', @'
SET NOCOUNT ON;
UPDATE dbo.Mail SET Pay = 37 WHERE MID = 58 AND RPID = 4321 AND [Type] = 1 AND [Status] = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture mail payment could not be prepared for return.', 1;
'@)
    }
    if ($VerifyMailboxClaim) {
        Invoke-SessionFixtureSql $catalog @('-Q', $seedMailboxClaim)
        Invoke-SessionFixtureSql $catalog @('-Q', $createMailboxClaimAudit)
        Invoke-SessionFixtureSql $catalog @('-Q', $createItemClaimAudit)
    }
    if ($VerifyMailboxSend) {
        Invoke-SessionFixtureSql $catalog @('-Q', @'
SET NOCOUNT ON;
CREATE TABLE dbo.MailSendAudit (MID int NOT NULL, OldStatus tinyint NOT NULL, NewStatus tinyint NOT NULL);
'@)
        Invoke-SessionFixtureSql $catalog @('-Q', $createMailboxSendAudit)
    }
    if ($sendAttachment) {
        Initialize-SessionMailboxAttachmentSend $catalog $VerifyMailboxAttachmentSend.IsPresent `
            $VerifyPricedMailboxSale.IsPresent $VerifyMailboxStackAttachments.IsPresent
        Invoke-SessionFixtureSql $catalog @('-Q', $createMailboxAttachmentSendAudit)
        Invoke-SessionFixtureSql $catalog @('-Q', $createItemAttachmentSendAudit)
    }
    if ($VerifyMailboxSend -or $sendAttachment) {
        Invoke-SessionFixtureSql $catalog @('-Q', 'SET NOCOUNT ON; CREATE TABLE dbo.MailPostageAudit (OldNum int NOT NULL, NewNum int NOT NULL);')
        Invoke-SessionFixtureSql $catalog @('-Q', $createMailboxPostageAudit)
    }
    if ($VerifySavedDestinationCreate) {
        Invoke-SessionFixtureSql $catalog @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Teleport (PID, LocName, [Map], X, Y, Z) VALUES (5432, 'FixtureCreated', 3, 777, 888, 6);
INSERT dbo.Item (
    PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem,
    XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale
) VALUES (4321, 5173, 509, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
'@)
    }
    if ($VerifySavedPositionTravel) {
        Invoke-SessionFixtureSql $catalog @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Teleport (PID, LocName, [Map], X, Y, Z) VALUES
    (4321, 'TravelProbe', 31, 128, 128, 11),
    (5432, 'TravelProbe', 4, 333, 444, 22);
INSERT dbo.Item (
    PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem,
    XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale
) VALUES (4321, 5429, 511, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
'@)
    }
    if ($authPath) {
        Invoke-SessionFixtureSql $catalog @('-i', (Join-Path $PSScriptRoot 'AuthSessionFixture.sql'))
        if ($VerifyStatAllocation) { Initialize-SessionStatAuth $catalog }
        if ($VerifySkillProgression) { Initialize-SessionSkillAuth $catalog }
        if ($VerifyVitalityProgression) { Initialize-SessionVitalityAuth $catalog }
        if ($VerifyGenericSkillProgression) { Initialize-SessionGenericSkillAuth $catalog }
        if ($exerciseWeaponLoad) { Initialize-SessionWeaponAuth $catalog }
        if ($VerifyMonsterExperience) { Initialize-SessionMonsterExperienceAuth $catalog }
        if ($VerifyThunder) { Initialize-SessionThunderAuth $catalog }
        if ($VerifyGroundItems) { Initialize-SessionGroundItemsAuth $catalog }
        if ($VerifyMonsterMoney) { Initialize-SessionMonsterMoneyAuth $catalog }
        if ($VerifyMonsterAcquisition) { Initialize-SessionMonsterAcquisitionAuth $catalog }
        if ($VerifyNpcMerchant) { Initialize-SessionNpcMerchantAuth $catalog }
        if ($VerifyItemDrop) { Initialize-SessionItemDropAuth $catalog }
        if ($VerifyQuestInteraction) { Initialize-SessionQuestInteractionAuth $catalog }
        if ($VerifyArmor) { Initialize-SessionArmorAuth $catalog }
        if ($VerifyShieldTwoHand) { Initialize-SessionShieldTwoHandAuth $catalog }
        if ($VerifyQuestPointRewards) { Initialize-SessionQuestPointRewardsAuth $catalog }
        if ($VerifyQuestExperience) { Initialize-SessionQuestExperienceAuth $catalog }
        if ($VerifyLearnedBlocking) { Initialize-SessionLearnedBlockingAuth $catalog }
        if ($VerifyQuestTeleport) { Initialize-SessionQuestTeleportAuth $catalog }
        if ($VerifyUpperSlash) { Initialize-SessionUpperSlashAuth $catalog }
        if ($VerifyMageFire) { Initialize-SessionMageFireAuth $catalog }
        if ($VerifyQuestGeneralState) { Initialize-SessionQuestGeneralStateAuth $catalog }
        if ($VerifyPlayerAutosave) { Initialize-SessionPlayerAutosaveAuth $catalog }
        if ($VerifyPlayerTrade) { Initialize-SessionPlayerTradeAuth $catalog }
        if ($VerifyPlayerCombat) { Initialize-SessionPlayerCombatAuth $catalog }
        if ($VerifyPlayerLethal) { Initialize-SessionPlayerLethalAuth $catalog }
        if ($VerifyPrivateShop) { Initialize-SessionPrivateShopAuth $catalog }
        if ($VerifyArcherPassive) { Initialize-SessionArcherPassiveAuth $catalog }
        if ($VerifyKnightPhysicalPassive) { Initialize-SessionKnightPhysicalPassiveAuth $catalog }
        if ($VerifyPartyExperience) { Initialize-SessionPartyExperienceAuth $catalog }
        if ($VerifyEquipmentTransfers) { Initialize-SessionEquipmentTransfersAuth $catalog }
        if ($VerifyCocoonTransformSql) { Initialize-SessionCocoonTransformAuth $catalog } elseif ($VerifyMagePlayerFire) { Initialize-SessionMagePlayerFireAuth $catalog }
        if ($VerifyArcherBow) { Initialize-SessionArcherBowAuth $catalog }
        if ($VerifyItemDestruction) { Initialize-SessionItemDestructionAuth $catalog }
        if ($VerifyItemOperation57) { Initialize-SessionItemOperation57Auth $catalog }
        if ($VerifyItemProtection99) { Initialize-SessionProtection99Auth $catalog }
        if ($VerifyItemCharming) { Initialize-SessionCharm82Auth $catalog }
        if ($VerifyItemPrefixChange) { Initialize-SessionPrefix88Auth $catalog }
        if ($VerifyOrnament) { Initialize-SessionOrnamentAuth $catalog }
        if ($VerifyGuildEntry) { Initialize-SessionGuildEntryAuth $catalog }
        if ($VerifyGearPrefixes) { Initialize-SessionGearPrefixAuth $catalog }
        if ($VerifyGeneratedQuest) { Initialize-SessionGeneratedQuestAuth $catalog }
        if ($VerifyGeneratedGearLoot) { Initialize-SessionGeneratedGearLootAuth $catalog }
        if ($VerifyPairedPvp) { Initialize-SessionPairedPvpAuth $catalog }
        if ($VerifyGuildInvitation) { Initialize-SessionGuildInvitationAuth $catalog }
        if ($VerifyStatRespec) { Initialize-SessionStatRespecAuth $catalog }
        if ($VerifyPlayerRename) { Initialize-SessionPlayerRenameAuth $catalog }
        if ($VerifyPaidDeathBuff) { Initialize-SessionPaidDeathBuffAuth $catalog }
        if ($VerifyEventExchange) { Initialize-SessionEventExchangeAuth $catalog }
        if ($VerifySponsorEvent) { Initialize-SessionSponsorEventAuth $catalog }
        if ($VerifyDiceEvent) { Initialize-SessionDiceEventAuth $catalog }
        if ($VerifyAppearanceEvent) { Initialize-SessionAppearanceEventAuth $catalog }
        if ($VerifySkillReset) { Initialize-SessionSkillResetAuth $catalog }
        if ($VerifySpecialtyChange) { Initialize-SessionSpecialtyChangeAuth $catalog }
        if ($VerifyItemEnforceMix) { Initialize-SessionItemEnforceMixAuth $catalog }
        if ($VerifyRewardBoxes) { Initialize-SessionRewardBoxesAuth $catalog }
        if ($VerifyMora) { Initialize-SessionMoraAuth $catalog }
        if ($VerifyCooking) { Initialize-SessionCookingAuth $catalog }
        if ($VerifyGuildCreation -or $VerifyPaidChat -or $VerifyGuildAllianceSql -or $VerifyAllianceFormationSql) { Initialize-SessionGuildCreationAuth $catalog } elseif ($VerifyGuildSecession) { Initialize-SessionGuildSecessionAuth $catalog }
        if ($VerifyPartyLoot) { Initialize-SessionPartyLootAuth $catalog }
        if ($VerifyBatchStorage) { Initialize-SessionBatchStorageAuth $catalog }
        if ($VerifyPartialStorage) {
            Invoke-SessionFixtureSql $catalog @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (4567, 'partialacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
        }
        if ($VerifyProceedsRedemption) {
            Invoke-SessionFixtureSql $catalog @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (3456, 'proceedsacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
        }
        $snapshot += "`nSELECT 'AuthAccount', UID, ID, PWD, Birth, [Type], ExpTime FROM dbo.Login ORDER BY UID;"
    }
    if ($VerifyHpRefresh) { Initialize-SessionRefreshFixture $catalog $hpRefreshFixture }
    if ($VerifyMpRefresh) { Initialize-SessionRefreshFixture $catalog $mpRefreshFixture }
    if ($VerifyPayableMailboxClaim) {
        $fundedWallet = Get-InitialFixtureWallet $attachmentCount $true
        $prePayableBalance = $fundedWallet - 60 - 5 * [int]$VerifyMailboxSend.IsPresent - 100 * $attachmentCount
        $lastPayablePrice = $prePayableBalance - 37
        Invoke-SessionFixtureSql $catalog @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Item SET Num = $fundedWallet WHERE IID = 4917 AND PID = 4321 AND Num = $($fundedWallet - 60);
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture payable wallet could not be funded.', 1;
INSERT dbo.Item VALUES
    (0, 322, 40004, 0, 4, 1, 0, 0, 193, 0, 0, 0, 0, 0, 0, 0, 0),
    (0, 323, 40004, 0, 4, 1, 0, 0, 193, 0, 0, 0, 0, 0, 0, 0, 0);
SET IDENTITY_INSERT dbo.Mail ON;
INSERT dbo.Mail (MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay, Msg)
VALUES
    (65, 3, 1, 0, 7401, 'AddFixture', 4321, 'FixtureCharacter', 123456789, 2147483647, 322, 193, 0, 0, 1, 37, 0x5031),
    (66, 3, 1, 0, 7401, 'AddFixture', 4321, 'FixtureCharacter', 123456789, 2147483647, 323, 193, 0, 0, 1, $lastPayablePrice, 0x5032);
SET IDENTITY_INSERT dbo.Mail OFF;
COMMIT TRANSACTION;
"@)
    }
    $before = @(Invoke-SessionFixtureSql $catalog @('-Q', $snapshot))

    Add-OdbcDsn -Name $dsn -DsnType User -Platform '32-bit' -DriverName 'ODBC Driver 17 for SQL Server' -SetPropertyValue @(
        "Server=$sqlServer", "Database=$catalog", 'Trusted_Connection=Yes')
    $createdDsn = $true
    $reservation = New-SessionPortReservation
    $port = $reservation.LocalEndPoint.Port
    $systemBits = @(0)
    if ($VerifyPlayerAutosave -or $VerifyPartyExperience -or $VerifyArcherBow -or $VerifyMagePlayerFire -or $VerifyPartyLoot -or $VerifyArcherPassive -or $VerifyBatchStorage -or $VerifyCooking -or $VerifySkillReset -or $VerifySpecialtyChange -or $VerifyItemEnforceMix -or $VerifyRewardBoxes -or $VerifyMora) { $systemBits += 1 }
    if ($exerciseFriendRoster) { $systemBits += 6 }
    if ($exerciseMailboxList) { $systemBits += 10 }
    $system = "System = '$($systemBits -join ', ')'"
    $fixtureCountry = if ($VerifyAppearanceEvent -or $VerifyPaidChat -or $VerifyPaidEpochPotion -or $paidCountryTwoGeneratedQuest) { 2 } else { 1 }
    $config = @("ODBC = ""$dsn""", "Port = $port", 'NumberOfThreads = 2', "Country = $fixtureCountry", $system,
        'SubNet = (("127.0.0.1" "255.255.255.255"))')
    if($VerifyAuthReward){$config+="Event = '8'"}
    if($VerifyMora){$config+="Event = '2'"}
    if($VerifyEventExchange){$config+="Event = '7'"}
    if($VerifySponsorEvent){$config+="Event = '3'"}
    if($VerifyDiceEvent){$config+="Event = '1'"}
    if($VerifyAppearanceEvent){$config+="Event = '4'"}
    [IO.File]::WriteAllLines((Join-Path $dataDirectory 'DBConfig.txt'), $config, [Text.Encoding]::ASCII)
    $reservation.Dispose()
    $reservation = $null
    Assert-TestNetworkLaunch $dataPath
    $dataProcess = Start-Process -FilePath $dataPath -WorkingDirectory $dataDirectory -WindowStyle Hidden -PassThru
    Wait-SessionListener $dataProcess $port 'DataSvrT'

    if ($authPath) {
        $authDirectory = Join-Path $root 'Auth'
        [void][IO.Directory]::CreateDirectory((Join-Path $authDirectory 'AuL'))
        $reservation = New-SessionPortReservation
        $authPort = $reservation.LocalEndPoint.Port
        [IO.File]::WriteAllLines((Join-Path $authDirectory 'AuthConfig.txt'),
            @("Country = $fixtureCountry", "Port = $authPort"), [Text.Encoding]::ASCII)
        $reservation.Dispose()
        $reservation = $null
        $authEnvironment = @{
            AUTHSVRT_GAME_COPY_CAPTURE_PORT = [string]$authPort
            AUTHSVRT_GAME_COPY_CAPTURE_DSN = $dsn
            AUTHSVRT_SHUTDOWN_CAPTURE_ODBC = $null
        }
        Assert-TestNetworkLaunch $authPath
        $authProcess = Start-Process -FilePath $authPath -WorkingDirectory $authDirectory -WindowStyle Hidden -PassThru `
            -RedirectStandardOutput (Join-Path $authDirectory 'stdout.txt') `
            -RedirectStandardError (Join-Path $authDirectory 'stderr.txt') -Environment $authEnvironment
        Wait-SessionListener $authProcess $authPort 'AuthSvrT'
    }

    $expectedSaves = 0
    $expectedWorldAuthPairs = 0
    $expectedRosterAuthPairs = 0
    $expectedSellerAuthPairs = 0
    $expectedStorageAuthPairs = 0
    $expectedStatAuthPairs = 0
    $expectedSkillAuthPairs = 0
    $expectedVitalityAuthPairs = 0
    $expectedGenericSkillAuthPairsPerAccount = 0
    $expectedWeaponAuthPairs = 0
    $expectedExperienceAuthPairs = 0
    $expectedThunderAuthPairs = 0
    $expectedGroundItemAuthPairs = 0
    $groundItemInsertedIds = @()
    $expectedMonsterMoneyAuthPairs = 0
    $monsterMoneyInsertedIds = @()
    $expectedAcquisitionAuthPairs = 0
    $expectedNpcMerchantAuthPairs = 0
    $npcMerchantInsertedIds = @()
    $expectedItemDropAuthPairs = 0
    $expectedArmorAuthPairs = 0
    $expectedShieldTwoHandAuthPairs = 0
    $expectedQuestPointAuthPairs = 0
    $expectedQuestTeleportAuthPairs = 0
    $expectedQuestExpAuthPairs = 0
    $questExpPasses = 0
    $questPointPasses = 0
    $expectedBlockingAuthPairs = 0
    $upperPasses = 0
    $magePasses = 0
    $expectedUpperAuthPairs = 0
    $expectedMageAuthPairs = 0
    $expectedQuestGeneralStateAuthPairs = 0
    $script:questGeneralStateRewardIds = @()
    $expectedAutosaveAuthPairs = 0
    $expectedTradeAuthPairsPerAccount = 0
    $expectedPrivateShopAuthPairsPerAccount = 0
    $expectedPartyExperienceAuthPairsPerAccount = 0
    $partyExperiencePasses = 0
    $batchStorageAllocations = @()
    $expectedBatchStoragePasses = 0
    $partyLootPasses = 0
    $expectedPartyLootAuthPairsPerAccount = 0
    $tradeFreshIds = @()
    $expectedCombatFirstAuthPairs = 0
    $expectedCombatSecondAuthPairs = 0
    $privateShopFreshIds = @()
    $magePlayerPasses = 0
    $expectedMagePlayerPairs = 0
    $expectedKnightAuthPairs = 0
    $archerPassivePasses = 0
    $expectedArcherPassiveAuthPairs = 0
    $knightPasses = 0
    $bowPasses = 0
    $expectedBowAuthPairs = 0
    $equipmentPasses = 0
    $destructionPasses = 0
    $itemOperation57Passes = 0
    $expectedItemOperation57AuthPairs = 0
    $protection99Passes = 0
    $charm82Passes = 0
    $prefix88Passes = 0
    $ornamentPasses = 0
    $expectedOrnamentPasses = 0
    $guildEntryPasses = 0
    $gearPrefixPasses = 0
    $expectedGuildEntryPasses = 0
    $expectedGearPrefixPasses = 0
    $generatedQuestRewardIds = @()
    $generatedGearLootRewardIds = @()
    $expectedGeneratedGearLootPasses = 0
    $expectedGeneratedQuestPasses = 0
    $guildSecessionPasses = 0
    $expectedGuildSecessionPasses = 0
    $cookingRewardIds = @()
    $expectedCookingPasses = 0
    $expectedSponsorPasses = 0
    $expectedStatRespecPasses = 0
    $expectedSkillResetPasses = 0
    $expectedSpecialtyChangePasses = 0
    $expectedItemEnforceMixOwnerPairs = 0
    $expectedItemEnforceMixForeignPairs = 0
    $expectedRewardBoxesOwnerPairs = 0
    $expectedRewardBoxesForeignPairs = 0
    $expectedMoraOwnerPairs = 0
    $expectedMoraForeignPairs = 0
    $itemEnforceMixFreshIds = [Collections.Generic.List[int]]::new()
    $rewardBoxesFreshIds = [Collections.Generic.List[int]]::new()
    $moraFreshIds = [Collections.Generic.List[int]]::new()
    $expectedGuildInvitationPasses = 0
    $expectedItemProtection99AuthPairs = 0
    $expectedItemCharmingAuthPairs = 0
    $expectedItemPrefixChangeAuthPairs = 0
    $expectedDestructionOwnerAuthPairs = 0
    $expectedDestructionPeerAuthPairs = 0
    $expectedEquipmentOwnerAuthPairs = 0
    $expectedEquipmentBuyerAuthPairs = 0
    $blockingPasses = 0
    $itemDropSplitIds = @()
    $expectedQuestInteractionAuthPairs = 0
    $questInteractionRewardIds = @()
    $expectedRosterMutations = @()
    foreach ($harness in $harnesses.GetEnumerator()) {
        $relay = $null
        $harnessAuthPort = $authPort
        $relayEventPrefix = $null
        $shortcutMissing = $VerifyShortcutPreferences -and ($harness.Key -ceq 'Release')
        try {
            if ($VerifyAuthHandoff) {
                $relayEventPrefix = 'MainSvrTAuthHandoff' + $id + $harness.Key
                $relay = [MainSvrTTest.AuthHandoffRelay]::new($authPort, $relayEventPrefix, [byte]$worldLogoutReason)
                $harnessAuthPort = $relay.Port
            }
            if ($VerifyMailboxBody) {
                Invoke-SessionFixtureSql $catalog @('-Q', $prepareMailboxBody)
            }
            if ($VerifyMailboxBody -or $VerifyMailboxAttachment -or $VerifyMailboxClaim -or $VerifyMailboxSend -or
                $sendAttachment -or $VerifyPayableMailboxClaim -or $VerifyProceedsRedemption) {
                $mailboxStartSeconds = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
            }
            if ($shortcutMissing) {
                Invoke-SessionFixtureSql $catalog @('-Q', $prepareMissingShortcut)
            }
            Run-SessionHarness $harness.Value $harness.Key (Join-Path $root $harness.Key) $port $harnessAuthPort `
                $relayEventPrefix $VerifyAuthKick.IsPresent $VerifySavedDestinationEdits.IsPresent `
                $VerifySavedDestinationCreate.IsPresent $VerifySavedPositionTravel.IsPresent $VerifyCharacterCreate.IsPresent `
                $exerciseMailboxList $VerifyMailboxBody.IsPresent $VerifyMailboxDelete.IsPresent $VerifyMailboxAttachment.IsPresent `
                $VerifyMailboxReturn.IsPresent $VerifyMailboxClaim.IsPresent $VerifyMailboxSend.IsPresent $VerifyMailboxAttachmentSend.IsPresent `
                $exerciseFriendRoster $VerifyFriendRemoval.IsPresent $VerifyFriendAddition.IsPresent `
                $VerifyShortcutPreferences.IsPresent $shortcutMissing $VerifyHpRefresh.IsPresent $VerifyMpRefresh.IsPresent `
                $VerifyPayableMailboxClaim.IsPresent $VerifyPricedMailboxSale.IsPresent $VerifyProceedsRedemption.IsPresent `
                $VerifyMailboxStackAttachments.IsPresent $VerifyPartialStorage.IsPresent $VerifyStatAllocation.IsPresent `
                $VerifySkillProgression.IsPresent $VerifyVitalityProgression.IsPresent $VerifyGenericSkillProgression.IsPresent `
                $exerciseWeaponLoad $VerifyManualEquipment.IsPresent $VerifyMonsterExperience.IsPresent $VerifyThunder.IsPresent `
                $VerifyGroundItems.IsPresent $VerifyMonsterMoney.IsPresent $VerifyMonsterAcquisition.IsPresent $VerifyNpcMerchant.IsPresent $VerifyItemDrop.IsPresent $VerifyQuestInteraction.IsPresent $VerifyArmor.IsPresent $VerifyShieldTwoHand.IsPresent $VerifyQuestPointRewards.IsPresent $VerifyQuestExperience.IsPresent $VerifyLearnedBlocking.IsPresent $VerifyQuestTeleport.IsPresent $VerifyUpperSlash.IsPresent $VerifyQuestGeneralState.IsPresent $VerifyPlayerAutosave.IsPresent $VerifyPlayerTrade.IsPresent $VerifyPlayerCombat.IsPresent $VerifyPlayerLethal.IsPresent $VerifyPrivateShop.IsPresent $VerifyMageFire.IsPresent $VerifyKnightPhysicalPassive.IsPresent $VerifyPartyExperience.IsPresent $VerifyEquipmentTransfers.IsPresent $VerifyArcherBow.IsPresent $VerifyItemDestruction.IsPresent $VerifyMagePlayerFire.IsPresent $VerifyPartyLoot.IsPresent $VerifyArcherPassive.IsPresent $VerifyBatchStorage.IsPresent $VerifyItemOperation57.IsPresent $VerifyItemProtection99.IsPresent $VerifyItemCharming.IsPresent $VerifyItemPrefixChange.IsPresent $VerifyOrnament.IsPresent $VerifyOrnamentModifiers.IsPresent $VerifyGuildEntry.IsPresent $VerifyGearPrefixes.IsPresent $VerifyGeneratedQuest.IsPresent $GeneratedQuestProfile $VerifyGuildSecession.IsPresent $VerifyGeneratedGearLoot.IsPresent $GeneratedGearLootProfile $VerifyPairedPvp.IsPresent $PairedPvpProfile $VerifyGuildInvitation.IsPresent $VerifyCooking.IsPresent $CookingProfile $VerifyStatRespec.IsPresent $StatRespecProfile $VerifySkillReset.IsPresent $SkillResetProfile $VerifySpecialtyChange.IsPresent $SpecialtyChangeProfile $VerifyItemEnforceMix.IsPresent $ItemEnforceMixProfile $VerifyRewardBoxes.IsPresent $RewardBoxesProfile $VerifyMora.IsPresent $MoraProfile $VerifyPlayerRename.IsPresent $VerifyPaidDeathBuff.IsPresent $VerifyEventExchange.IsPresent $VerifyDiceEvent.IsPresent $VerifyAppearanceEvent.IsPresent
            $mailboxEndSeconds = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
            if ($VerifyMailboxDelete) {
                Assert-SessionMailboxDeletion $catalog $harness.Key
            }
            if ($VerifyMailboxBody) {
                Assert-SessionMailboxBody $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds $VerifyMailboxDelete.IsPresent
            }
            if ($VerifyMailboxDelete) {
                Invoke-SessionFixtureSql $catalog @('-Q', $restoreMailboxDeletion)
            }
            if ($VerifyMailboxReturn) {
                Assert-SessionMailboxReturn $catalog $harness.Key
            }
            if ($VerifyMailboxAttachment) {
                Assert-SessionMailboxAttachment $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds $VerifyMailboxReturn.IsPresent
            }
            if ($VerifyMailboxClaim) {
                Assert-SessionMailboxClaim $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds
            }
            if ($VerifyMailboxSend) {
                Assert-SessionMailboxSend $catalog $harness.Key $mailboxStartSeconds
            }
            if ($VerifyMailboxAttachmentSend) {
                Assert-SessionMailboxAttachmentSend $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds $false
            }
            if ($VerifyPricedMailboxSale) {
                Assert-SessionMailboxAttachmentSend $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds $true
            }
            if ($VerifyMailboxStackAttachments) {
                Assert-SessionStackMail $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds
            }
            if ($VerifyPayableMailboxClaim) {
                Assert-SessionPayableMailboxClaim $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds `
                    $prePayableBalance ($VerifyMailboxSend -or $sendAttachment)
            }
            if ($VerifyProceedsRedemption) {
                Assert-SessionProceedsRedemption $catalog $harness.Key $mailboxStartSeconds $mailboxEndSeconds
            }
            if ($VerifyMailboxSend -or $sendAttachment) {
                Assert-SessionMailboxPostage $catalog $harness.Key $VerifyMailboxSend.IsPresent `
                    $attachmentCount $VerifyPayableMailboxClaim.IsPresent
            }
            if ($relay) {
                $relay.AssertCompleted()
                "PASS $($harness.Key) Auth registry restored and released the original account"
            }
        } finally {
            if ($relay) { $relay.Dispose() }
        }
        if ($VerifyAuthHandoff) {
            Assert-SessionHandoffVitals $catalog $harness.Key $VerifyHpRefresh.IsPresent $VerifyMpRefresh.IsPresent
        }
        if ($VerifyHpRefresh) { Assert-SessionItemRefresh $catalog $harness.Key $hpRefreshFixture }
        if ($VerifyMpRefresh) { Assert-SessionItemRefresh $catalog $harness.Key $mpRefreshFixture }
        if ($VerifyPartialStorage) { Assert-SessionPartialStorage $catalog $harness.Key }
        if ($VerifyStatAllocation) { Assert-SessionStatAllocation $catalog $harness.Key }
        if ($VerifySkillProgression) { Assert-SessionSkillProgression $catalog $harness.Key }
        if ($VerifyVitalityProgression) { Assert-SessionVitalityProgression $catalog $harness.Key }
        if ($VerifyGenericSkillProgression) { Assert-SessionGenericSkillProgression $catalog $harness.Key }
        if ($exerciseWeaponLoad) { Assert-SessionWeaponLoad $catalog $harness.Key $VerifyManualEquipment.IsPresent }
        if ($VerifyMonsterExperience) { Assert-SessionMonsterExperience $catalog $harness.Key }
        if ($VerifyThunder) { Assert-SessionThunder $catalog $harness.Key }
        if ($VerifyGroundItems) {
            $groundItemInsertedIds += Assert-SessionGroundItems $catalog $harness.Key $before
            "PASS $($harness.Key) DataSvrT persisted one ground insertion, one stack increment, and EXP12 with the foreign owner preserved"
        }
        if ($VerifyMonsterMoney) {
            $monsterMoneyInsertedIds += Assert-SessionMonsterMoney $catalog $harness.Key $before
            "PASS $($harness.Key) DataSvrT persisted the new wallet, its credit to74, and EXP12 with the foreign owner preserved"
        }
        if ($VerifyMonsterAcquisition) { Assert-SessionMonsterAcquisition $catalog $harness.Key }
        if ($VerifyNpcMerchant) {
            $npcMerchantInsertedIds += Assert-SessionNpcMerchant $catalog $harness.Key $before
            "PASS $($harness.Key) DataSvrT persisted purchased merchandise, its partial sale, and wallet75 with foreign rows preserved"
        }
        if ($VerifyItemDrop) {
            $itemDropSplitIds += Assert-SessionItemDrop $catalog $harness.Key $before
            "PASS $($harness.Key) DataSvrT persisted whole and split player drops, retained metadata and wallet300 with the sentinel unchanged"
        }
        if ($VerifyQuestInteraction) {
            $questInteractionRewardIds += Assert-SessionQuestInteraction $catalog $harness.Key $before
            "PASS $($harness.Key) DataSvrT persisted quest start, item consumption, progress, reward and clear with other-owner rows preserved"
        }
        if ($VerifyArmor) { Assert-SessionArmor $catalog $harness.Key }
        if ($VerifyShieldTwoHand) { Assert-SessionShieldTwoHand $catalog $harness.Key }
        if ($VerifyQuestPointRewards) { Assert-SessionQuestPointRewards $catalog $harness.Key; ++$questPointPasses }
        if ($VerifyQuestExperience) { Assert-SessionQuestExperience $catalog $harness.Key; ++$questExpPasses }
        if ($VerifyLearnedBlocking) { Assert-SessionLearnedBlocking $catalog $harness.Key; ++$blockingPasses }
        if ($VerifyQuestTeleport) { Assert-SessionQuestTeleport $catalog $harness.Key }
        if ($VerifyUpperSlash) { Assert-SessionUpperSlash $catalog $harness.Key; ++$upperPasses }
        if ($VerifyMageFire) { Assert-SessionMageFire $catalog $harness.Key; ++$magePasses }
        if ($VerifyQuestGeneralState) { Assert-SessionQuestGeneralState $catalog $harness.Key }
        if ($VerifyPlayerAutosave) { Assert-SessionPlayerAutosave $catalog $harness.Key }
        if ($VerifyPlayerTrade) { $tradeFreshIds += Assert-SessionPlayerTrade $catalog $harness.Key }
        if ($VerifyPlayerCombat) { Assert-SessionPlayerCombat $catalog $harness.Key }
        if ($VerifyPlayerLethal) { if ($VerifyPkDropSql) { Assert-SessionPkVictimDrop $catalog $harness.Key } elseif ($VerifyPkVictimSql) { Assert-SessionPkVictim $catalog $harness.Key } else { Assert-SessionPlayerLethal $catalog $harness.Key } }
        if ($VerifyPrivateShop) { $privateShopFreshIds += Assert-SessionPrivateShop $catalog $harness.Key }
        if ($VerifyArcherPassive) { Assert-SessionArcherPassive $catalog $harness.Key $dataDirectory; ++$archerPassivePasses }
        if ($VerifyKnightPhysicalPassive) { Assert-SessionKnightPhysicalPassive $catalog $harness.Key; ++$knightPasses }
        if ($VerifyPartyExperience) { Assert-SessionPartyExperience $catalog $harness.Key; ++$partyExperiencePasses }
        if ($VerifyEquipmentTransfers) { Assert-SessionEquipmentTransfers $catalog $harness.Key; ++$equipmentPasses }
        if ($VerifyCocoonTransformSql) { Assert-SessionCocoonTransform $catalog $harness.Key $dataDirectory; ++$magePlayerPasses } elseif ($VerifyMageHealingSql) { Assert-SessionMageHealing $catalog $harness.Key $dataDirectory; ++$magePlayerPasses } elseif ($VerifyMagePlayerFire) { Assert-SessionMagePlayerFire $catalog $harness.Key; ++$magePlayerPasses }
        if ($VerifyArcherBow) { Assert-SessionArcherBow $catalog $harness.Key; ++$bowPasses }
        if ($VerifyItemDestruction) { Assert-SessionItemDestruction $catalog $harness.Key; ++$destructionPasses }
        if ($VerifyBatchStorage) { $batchStorageAllocations += Assert-SessionBatchStorage $catalog $harness.Key }
        if ($VerifyItemOperation57) { Assert-SessionItemOperation57 $catalog $harness.Key $dataDirectory; ++$itemOperation57Passes }
        if ($VerifyItemProtection99) { Assert-SessionProtection99 $catalog $harness.Key $dataDirectory; ++$protection99Passes }
        if ($VerifyItemCharming) { Assert-SessionCharm82 $catalog $harness.Key $dataDirectory; ++$charm82Passes }
        if ($VerifyItemPrefixChange) { Assert-SessionPrefix88 $catalog $harness.Key $dataDirectory; ++$prefix88Passes }
        if ($VerifyOrnament) { Assert-SessionOrnament $catalog $harness.Key $dataDirectory; ++$ornamentPasses }
        if ($VerifyPartyLoot) { if ($MentoringSettlement) { Assert-SessionMentoringSettlement $catalog $harness.Key $dataDirectory } else { Assert-SessionPartyLoot $catalog $harness.Key $dataDirectory }; ++$partyLootPasses }
        # Generated quest changes its item catalog (source deletion/fresh grant).
        # Assert all actual17/29 fields, mutations and quest state first, then
        # restore ONLY that catalog like the existing QuestInteraction fixture.
        # The unchanged generic validator still checks every restored catalog
        # row and its own three baseline effects before strict baseline resets.
        if($VerifyGeneratedQuest){try{$generatedQuestRewardIds+=Assert-SessionGeneratedQuest $catalog $harness.Key $GeneratedQuestProfile $dataDirectory}catch{Write-SessionGeneratedQuestFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        # The generated loot catalog also validates its actual changed rows before
        # restoring only its actors for the unchanged generic full-table check.
        if($VerifyGeneratedGearLoot){try{$generatedGearLootRewardIds+=Assert-SessionGeneratedGearLoot $catalog $harness.Key $GeneratedGearLootProfile $dataDirectory}catch{Write-SessionGeneratedGearLootFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        # Validate actual catalog mutations/full29 and foreign fields before
        # resetting only owned catalog rows. Only generic IID4661/4662/4917 and
        # Player4321 are temporarily deferred to their unchanged exact validators.
        if($VerifyCooking){try{$cookingRewardIds+=Assert-SessionCooking $catalog $harness.Key $CookingProfile $dataDirectory}catch{Write-SessionCookingFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyStatRespec){try{Write-SessionStatRespecFailure $catalog $dataDirectory $harness.Key;Assert-SessionStatRespec $catalog $harness.Key $StatRespecProfile $dataDirectory}catch{Write-SessionStatRespecFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyPlayerRename){Assert-SessionPlayerRename $catalog $harness.Key $dataDirectory}
        if($VerifyAuthReward){Assert-SessionAuthReward $catalog $harness.Key $dataDirectory}elseif($VerifyPaidEpochPotion){Assert-SessionPaidEpochPotion $catalog $harness.Key $dataDirectory $PaidEpochPotionType}elseif($VerifyPaidSelfRevival){Assert-SessionPaidSelfRevival $catalog $harness.Key $dataDirectory $PaidSelfRevivalPercent}elseif($VerifyPaidDeathBuff){Assert-SessionPaidDeathBuff $catalog $harness.Key $dataDirectory}
        if($VerifyEventExchange){Assert-SessionEventExchange $catalog $harness.Key (Join-Path $root $harness.Key) $dataDirectory}
        if($VerifySponsorEvent){Assert-SessionSponsorEvent $catalog $harness.Key (Join-Path $root $harness.Key) $dataDirectory}
        if($VerifyDiceEvent){Assert-SessionDiceEvent $catalog $harness.Key (Join-Path $root $harness.Key) $dataDirectory}
        if($VerifyAppearanceEvent){Assert-SessionAppearanceEvent $catalog $harness.Key $dataDirectory}
        if($VerifyGuildRename){Assert-SessionGuildRename $catalog $harness.Key $dataDirectory}
        # Actual immediate Data1 and loaded-only reload finished in native.
        # Preserve all full29/17/Skill/audit history BEFORE dedicated resets.
        # Only generic IID4661/4662/4917 and Player4321 are deferred to their
        # unchanged strict validators, then unrestricted global equality below.
        if($VerifySkillReset){try{Write-SessionSkillResetFailure $catalog $dataDirectory $harness.Key;Assert-SessionSkillReset $catalog $harness.Key $SkillResetProfile $dataDirectory}catch{Write-SessionSkillResetFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifySpecialtyChange){try{Assert-SessionSpecialtyChange $catalog $harness.Key $SpecialtyChangeProfile $dataDirectory}catch{Write-SessionSpecialtyChangeFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyItemEnforceMix){try{Write-SessionItemEnforceMixFailure $catalog $dataDirectory $harness.Key;$fresh=Assert-SessionItemEnforceMix $catalog $harness.Key $ItemEnforceMixProfile $dataDirectory;$itemEnforceMixFreshIds.Add([int]$fresh)}catch{Write-SessionItemEnforceMixFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyRewardBoxes){try{Write-SessionRewardBoxesFailure $catalog $dataDirectory $harness.Key;$fresh=Assert-SessionRewardBoxes $catalog $harness.Key $RewardBoxesProfile $dataDirectory;$rewardBoxesFreshIds.Add([int]$fresh)}catch{Write-SessionRewardBoxesFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyMora){try{$moraFresh=Get-SessionMoraFresh $catalog $MoraProfile;Assert-SessionMora $catalog $harness.Key $MoraProfile $dataDirectory -RewardId $moraFresh|Write-Host;$moraFreshIds.Add([int]$moraFresh)}catch{Write-SessionMoraFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyPaidChat){try{Assert-SessionPaidChat $catalog $harness.Key $dataDirectory}catch{Write-SessionPaidChatFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        Assert-SessionInventoryChanges $catalog $harness.Key $before `
            $VerifySavedDestinationCreate.IsPresent $VerifySavedPositionTravel.IsPresent $VerifyMailboxSend.IsPresent `
            $attachmentCount $VerifyPayableMailboxClaim.IsPresent
        if($VerifyGuildRename){Assert-SessionGuildRenameGlobalItems $catalog $harness.Key}
        # The shared full-table validator checks and restores its exact baseline
        # deposit/withdrawal/wallet effects before the new catalogs compare state.
        if ($VerifyGuildEntry) {
            try {
                if ($VerifyGuildRankPermissions) { Assert-SessionGuildRankPermissions $catalog $harness.Key $dataDirectory }
                if ($VerifyGuildAppointment) { Assert-SessionGuildAppointment $catalog $harness.Key $dataDirectory }
                elseif ($VerifyGuildExperience) { Assert-SessionGuildExperience $catalog $harness.Key $dataDirectory }
                elseif (!$VerifyGuildRename) { Assert-SessionGuildEntry $catalog $harness.Key $dataDirectory }
                ++$guildEntryPasses
            } catch {
                Write-SessionGuildEntryFailure $catalog (Join-Path $root $harness.Key) $harness.Key
                throw
            }
        }
        if($VerifyGearPrefixes){try{Assert-SessionGearPrefixes $catalog $harness.Key $dataDirectory;++$gearPrefixPasses}catch{Write-SessionGearPrefixFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if($VerifyGuildSecession){try{if($VerifyMentoringSql){Assert-SessionMentoring $catalog $harness.Key $dataDirectory}elseif($VerifyAllianceFormationSql){Assert-SessionGuildAllianceFormation $catalog $harness.Key $dataDirectory (Join-Path $root $harness.Key)}elseif($VerifyGuildAllianceSql){Assert-SessionGuildAlliance $catalog $harness.Key $dataDirectory}elseif($VerifyPaidChat){"PASS $($harness.Key) paid chat SQL checked above"}elseif($VerifyGuildCreation){Assert-SessionGuildCreation $catalog $harness.Key $dataDirectory}elseif($VerifyGuildDissolution){Assert-SessionGuildDissolution $catalog $harness.Key $dataDirectory (Join-Path $root $harness.Key)}elseif($VerifyGuildMemberRemoval){Assert-SessionGuildRemoval $catalog $harness.Key $dataDirectory (Join-Path $root $harness.Key)}else{Assert-SessionGuildSecession $catalog $harness.Key $dataDirectory (Join-Path $root $harness.Key)};++$guildSecessionPasses}catch{if($VerifyAllianceFormationSql){Write-SessionGuildAllianceFormationFailure $catalog (Join-Path $root $harness.Key) $harness.Key}elseif($VerifyGuildAllianceSql){Write-SessionGuildAllianceFailure $catalog (Join-Path $root $harness.Key) $harness.Key}elseif($VerifyPaidChat){Write-SessionPaidChatFailure $catalog (Join-Path $root $harness.Key) $harness.Key}elseif($VerifyGuildCreation){Write-SessionGuildCreationFailure $catalog (Join-Path $root $harness.Key) $harness.Key}else{Write-SessionGuildSecessionFailure $catalog (Join-Path $root $harness.Key) $harness.Key};throw}}
        if($VerifyGuildInvitation){try{Assert-SessionGuildInvitation $catalog $harness.Key $dataDirectory}catch{Write-SessionGuildInvitationFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        if ($VerifySavedDestinationEdits -or $VerifySavedDestinationCreate -or $VerifySavedPositionTravel) {
            Assert-SessionSavedDestinations $catalog $harness.Key $VerifySavedDestinationEdits.IsPresent `
                $VerifySavedDestinationCreate.IsPresent $VerifySavedPositionTravel.IsPresent
        }
        if ($VerifyFriendRemoval -or $VerifyFriendAddition) {
            Assert-SessionFriendChanges $catalog $harness.Key $VerifyFriendRemoval.IsPresent $VerifyFriendAddition.IsPresent
        }
        if ($VerifyShortcutPreferences) {
            Assert-SessionShortcutPreferences $catalog $harness.Key $shortcutMissing
        }
        if ($VerifyCharacterCreate) {
            Assert-SessionCharacterCreation $catalog $harness.Key
        }
        $expectedSaves += 2
        $auditedSaves = @(Invoke-SessionFixtureSql $catalog @('-Q', $saveAudit))
        $expectedPositionSaves = $expectedSaves / 2
        if (($auditedSaves -join "`n") -cne "$expectedSaves|$expectedPositionSaves|$expectedPositionSaves") {
            throw "$($harness.Key) did not record the initial and final map positions. Observed '$($auditedSaves -join ', ')'."
        }
        Invoke-SessionFixtureSql $catalog @('-Q', $restorePosition)
        if($VerifyCooking){Assert-SessionCookingGlobalBaseline $catalog $harness.Key}
        if($VerifyStatRespec){Assert-SessionStatRespecGlobalBaseline $catalog $harness.Key}
        if($VerifySkillReset){Assert-SessionSkillResetGlobalBaseline $catalog $harness.Key}
        if($VerifySpecialtyChange){Assert-SessionSpecialtyChangeGlobalBaseline $catalog $harness.Key}
        if($VerifyItemEnforceMix){Assert-SessionItemEnforceMixGlobalBaseline $catalog $harness.Key}
        if($VerifyRewardBoxes){Assert-SessionRewardBoxesGlobalBaseline $catalog $harness.Key}
        if($VerifyMora){Assert-SessionMoraGlobalBaseline $catalog $harness.Key}
        # This catalog retains full global29/17 equality after the unchanged
        # generic full-table item check and position restoration.
        if($VerifyPairedPvp){try{Assert-SessionPairedPvp $catalog $harness.Key $PairedPvpProfile $dataDirectory}catch{Write-SessionPairedPvpFailure $catalog (Join-Path $root $harness.Key) $harness.Key;throw}}
        "PASS $($harness.Key) DataSvrT saved the initial and final map positions"
        $expectedRosterMutations += @('5432|2345|0', '5432|0|2345')
        $auditedRoster = @(Invoke-SessionFixtureSql $catalog @('-Q', $rosterAudit))
        if (($auditedRoster -join "`n") -cne ($expectedRosterMutations -join "`n")) {
            throw "$($harness.Key) did not delete and restore the owned character in order. Observed '$($auditedRoster -join ', ')'."
        }
        "PASS $($harness.Key) deleted and restored the owned fixture character"
        if ($authPort) {
            ++$expectedWorldAuthPairs
            $expectedRosterAuthPairs += 1 + [int]$VerifyCharacterCreate.IsPresent + [int]$sendAttachment
            $expectedSellerAuthPairs += [int]$VerifyProceedsRedemption.IsPresent
            $expectedStorageAuthPairs += [int]$VerifyPartialStorage.IsPresent
            $expectedStatAuthPairs += [int]$VerifyStatAllocation.IsPresent
            $expectedSkillAuthPairs += [int]$VerifySkillProgression.IsPresent
            $expectedVitalityAuthPairs += [int]$VerifyVitalityProgression.IsPresent
            $expectedGenericSkillAuthPairsPerAccount += [int]$VerifyGenericSkillProgression.IsPresent
            $expectedWeaponAuthPairs += [int]$exerciseWeaponLoad
            $expectedExperienceAuthPairs += [int]$VerifyMonsterExperience.IsPresent
            $expectedThunderAuthPairs += [int]$VerifyThunder.IsPresent
            $expectedGroundItemAuthPairs += [int]$VerifyGroundItems.IsPresent
            $expectedMonsterMoneyAuthPairs += [int]$VerifyMonsterMoney.IsPresent
            $expectedAcquisitionAuthPairs += [int]$VerifyMonsterAcquisition.IsPresent
            $expectedNpcMerchantAuthPairs += [int]$VerifyNpcMerchant.IsPresent
            $expectedItemDropAuthPairs += [int]$VerifyItemDrop.IsPresent
            $expectedQuestInteractionAuthPairs += 2 * [int]$VerifyQuestInteraction.IsPresent
            $expectedArmorAuthPairs += 2 * [int]$VerifyArmor.IsPresent
            $expectedShieldTwoHandAuthPairs += 2 * [int]$VerifyShieldTwoHand.IsPresent
            $expectedQuestPointAuthPairs += 2 * [int]$VerifyQuestPointRewards.IsPresent
            $expectedQuestTeleportAuthPairs += 2 * [int]$VerifyQuestTeleport.IsPresent
            $expectedQuestExpAuthPairs += 2 * [int]$VerifyQuestExperience.IsPresent
            $expectedUpperAuthPairs += 2 * [int]$VerifyUpperSlash.IsPresent
            $expectedMageAuthPairs += 2 * [int]$VerifyMageFire.IsPresent
            $expectedQuestGeneralStateAuthPairs += 2 * [int]$VerifyQuestGeneralState.IsPresent
            $expectedAutosaveAuthPairs += 2 * [int]$VerifyPlayerAutosave.IsPresent
            $expectedTradeAuthPairsPerAccount += 2 * [int]$VerifyPlayerTrade.IsPresent
            $expectedCombatFirstAuthPairs += 2 * [int]$VerifyPlayerCombat.IsPresent + [int]$VerifyPlayerLethal.IsPresent
            $expectedCombatSecondAuthPairs += [int]$VerifyPlayerCombat.IsPresent + $(if ($VerifyPkVictimSql) { 1 } else { 2 * [int]$VerifyPlayerLethal.IsPresent })
            if($VerifyPairedPvp){if($PairedPvpProfile-eq'lifecycle'){$expectedCombatFirstAuthPairs+=3;$expectedCombatSecondAuthPairs+=1}else{$expectedCombatFirstAuthPairs+=1;$expectedCombatSecondAuthPairs+=2}}
            $expectedPrivateShopAuthPairsPerAccount += 2 * [int]$VerifyPrivateShop.IsPresent
            $expectedMagePlayerPairs += [int]$VerifyMagePlayerFire.IsPresent
            $expectedArcherPassiveAuthPairs += 2 * [int]$VerifyArcherPassive.IsPresent
            $expectedItemOperation57AuthPairs += 2 * [int]$VerifyItemOperation57.IsPresent
            $expectedItemProtection99AuthPairs += 2 * [int]$VerifyItemProtection99.IsPresent
            $expectedItemCharmingAuthPairs += 2 * [int]$VerifyItemCharming.IsPresent
            $expectedItemPrefixChangeAuthPairs += 2 * [int]$VerifyItemPrefixChange.IsPresent
            $expectedOrnamentPasses += [int]$VerifyOrnament.IsPresent
            $expectedGuildEntryPasses += [int]$VerifyGuildEntry.IsPresent
            $expectedGearPrefixPasses += [int]$VerifyGearPrefixes.IsPresent
            $expectedGeneratedQuestPasses += [int]$VerifyGeneratedQuest.IsPresent
            $expectedGeneratedGearLootPasses += [int]$VerifyGeneratedGearLoot.IsPresent
            $expectedGuildSecessionPasses += [int]$VerifyGuildSecession.IsPresent
            $expectedGuildInvitationPasses += [int]$VerifyGuildInvitation.IsPresent
            $expectedCookingPasses += [int]$VerifyCooking.IsPresent
            $expectedSponsorPasses += [int]$VerifySponsorEvent.IsPresent
            $expectedStatRespecPasses += [int]$VerifyStatRespec.IsPresent + [int]$VerifyPlayerRename.IsPresent + [int]$VerifyPaidDeathBuff.IsPresent + [int]$VerifyEventExchange.IsPresent + [int]$VerifyDiceEvent.IsPresent + [int]$VerifyAppearanceEvent.IsPresent
            $expectedSkillResetPasses += [int]$VerifySkillReset.IsPresent
            $expectedSpecialtyChangePasses += [int]$VerifySpecialtyChange.IsPresent
            $expectedItemEnforceMixOwnerPairs += 2 * [int]$VerifyItemEnforceMix.IsPresent
            $expectedRewardBoxesOwnerPairs += 2 * [int]$VerifyRewardBoxes.IsPresent
            $expectedMoraOwnerPairs += 2 * [int]$VerifyMora.IsPresent
            $expectedKnightAuthPairs += 2 * [int]$VerifyKnightPhysicalPassive.IsPresent
            $expectedPartyExperienceAuthPairsPerAccount += 2 * [int]$VerifyPartyExperience.IsPresent
            $expectedBatchStoragePasses += [int]$VerifyBatchStorage.IsPresent
            $expectedPartyLootAuthPairsPerAccount += 2 * [int]$VerifyPartyLoot.IsPresent
            $expectedEquipmentOwnerAuthPairs += 2 * [int]$VerifyEquipmentTransfers.IsPresent
            $expectedEquipmentBuyerAuthPairs += [int]$VerifyEquipmentTransfers.IsPresent
            $expectedBowAuthPairs += 2 * [int]$VerifyArcherBow.IsPresent
            $expectedDestructionOwnerAuthPairs += 2 * [int]$VerifyItemDestruction.IsPresent
            $expectedDestructionPeerAuthPairs += [int]$VerifyItemDestruction.IsPresent
            $expectedBlockingAuthPairs += 2 * [int]$VerifyLearnedBlocking.IsPresent
            Assert-SessionAuthAudit $catalog $expectedWorldAuthPairs $expectedRosterAuthPairs $expectedSellerAuthPairs `
                $expectedStorageAuthPairs $expectedStatAuthPairs $expectedSkillAuthPairs $expectedVitalityAuthPairs `
                $expectedGenericSkillAuthPairsPerAccount $expectedWeaponAuthPairs $expectedExperienceAuthPairs `
                $expectedThunderAuthPairs $expectedGroundItemAuthPairs $expectedMonsterMoneyAuthPairs `
                $expectedAcquisitionAuthPairs $expectedNpcMerchantAuthPairs $expectedItemDropAuthPairs $expectedQuestInteractionAuthPairs $expectedArmorAuthPairs $expectedShieldTwoHandAuthPairs $expectedQuestPointAuthPairs $expectedQuestExpAuthPairs $expectedBlockingAuthPairs $expectedQuestTeleportAuthPairs $expectedUpperAuthPairs $expectedQuestGeneralStateAuthPairs $expectedAutosaveAuthPairs $expectedTradeAuthPairsPerAccount $expectedCombatFirstAuthPairs $expectedCombatSecondAuthPairs $expectedPrivateShopAuthPairsPerAccount $expectedMageAuthPairs $expectedKnightAuthPairs $expectedPartyExperienceAuthPairsPerAccount $expectedEquipmentOwnerAuthPairs $expectedEquipmentBuyerAuthPairs $expectedBowAuthPairs $expectedDestructionOwnerAuthPairs $expectedDestructionPeerAuthPairs $expectedMagePlayerPairs $expectedPartyLootAuthPairsPerAccount $expectedArcherPassiveAuthPairs $expectedBatchStoragePasses $expectedItemOperation57AuthPairs $expectedItemProtection99AuthPairs $expectedItemCharmingAuthPairs $expectedItemPrefixChangeAuthPairs $expectedOrnamentPasses $expectedGuildEntryPasses $expectedGearPrefixPasses $expectedGeneratedQuestPasses $expectedGuildSecessionPasses $expectedGeneratedGearLootPasses $harness.Key $expectedGuildInvitationPasses $expectedCookingPasses $expectedStatRespecPasses $expectedSkillResetPasses $expectedSpecialtyChangePasses $expectedItemEnforceMixOwnerPairs $expectedItemEnforceMixForeignPairs $expectedRewardBoxesOwnerPairs $expectedRewardBoxesForeignPairs $expectedMoraOwnerPairs $expectedMoraForeignPairs $expectedSponsorPasses
        }
        $after = @(Invoke-SessionFixtureSql $catalog @('-Q', $snapshot))
        if (($after -join "`n") -cne ($before -join "`n")) {
            throw "$($harness.Key) changed disposable SQL rows."
        }
        if ($exerciseMailboxList) {
            "PASS $($harness.Key) preserved the same-recipient and other-recipient mail sentinel rows"
        }
        "PASS $($harness.Key) disposable SQL rows unchanged"
    }
    Stop-SessionDataFixture $dataProcess
    Assert-SessionStorageDepositLogs (Join-Path $dataDirectory 'Log') $harnesses.Count `
        ($VerifyMailboxSend -or $sendAttachment) $VerifyPayableMailboxClaim.IsPresent
    if ($VerifyPartialStorage) {
        Assert-SessionPartialStorageLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyStatAllocation) {
        Assert-SessionStatAllocationLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifySkillProgression) {
        Assert-SessionSkillProgressionLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyVitalityProgression) {
        Assert-SessionVitalityProgressionLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyGenericSkillProgression) {
        Assert-SessionGenericSkillProgressionLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyMonsterExperience) {
        Assert-SessionMonsterExperienceLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyGroundItems) {
        Assert-SessionGroundItemLogs (Join-Path $dataDirectory 'Log') $groundItemInsertedIds
    }
    if ($VerifyMonsterMoney) {
        Assert-SessionMonsterMoneyLogs (Join-Path $dataDirectory 'Log') $monsterMoneyInsertedIds
    }
    if ($VerifyNpcMerchant) {
        Assert-SessionNpcMerchantLogs (Join-Path $dataDirectory 'Log') $npcMerchantInsertedIds
        if ($VerifyDataSqlAudit) { Assert-SessionNpcMerchantSqlLogs $catalog $npcMerchantInsertedIds }
    }
    if ($VerifyItemDrop) { Assert-SessionItemDropLogs (Join-Path $dataDirectory 'Log') $itemDropSplitIds }
    if ($VerifyItemDrop -and $VerifyDataSqlAudit) {
        Assert-SessionItemDropSqlLogs $catalog $itemDropSplitIds
    }
    if ($VerifyBatchStorage) { Assert-SessionBatchStorageLogs (Join-Path $dataDirectory 'Log') $batchStorageAllocations; if ($VerifyDataSqlAudit) { Assert-SessionBatchStorageSqlLogs $catalog $batchStorageAllocations } }
    if ($VerifyPartyLoot -and !$MentoringSettlement) {
        Assert-SessionPartyLootLogs $catalog (Join-Path $dataDirectory 'Log') $partyLootPasses
        if ($VerifyDataSqlAudit) { Assert-SessionPartyLootSqlLogs $catalog $partyLootPasses }
    }
    if ($VerifyPartyExperience) {
        Assert-SessionPartyExperienceLogs (Join-Path $dataDirectory 'Log') $partyExperiencePasses
        if ($VerifyDataSqlAudit) { Assert-SessionPartyExperienceSqlLogs $catalog $partyExperiencePasses }
    }
    if ($VerifyPrivateShop) {
        Assert-SessionPrivateShopLogs (Join-Path $dataDirectory 'Log') $privateShopFreshIds
        if ($VerifyDataSqlAudit) { Assert-SessionPrivateShopSqlLogs $catalog $privateShopFreshIds }
    }
    if ($VerifyPlayerTrade) {
        Assert-SessionPlayerTradeLogs (Join-Path $dataDirectory 'Log') $tradeFreshIds
        if ($VerifyDataSqlAudit) { Assert-SessionPlayerTradeSqlLogs $catalog $tradeFreshIds }
    }
    if ($VerifyMagePlayerFire -and !$VerifyMageHealingSql -and !$VerifyCocoonTransformSql) { Assert-SessionMagePlayerFireLogs (Join-Path $dataDirectory 'Log') $magePlayerPasses; if ($VerifyDataSqlAudit) { Assert-SessionMagePlayerFireSqlLogs $catalog $magePlayerPasses } }
    if ($VerifyPlayerLethal) {
        if (!$VerifyPkVictimSql) { Assert-SessionPlayerLethalLogs (Join-Path $dataDirectory 'Log'); Assert-SessionPlayerLethalSqlLogs $catalog }
    }
    if ($VerifyItemDestruction) {
        Assert-SessionItemDestructionLogs (Join-Path $dataDirectory 'Log') $destructionPasses
        if ($VerifyDataSqlAudit) { Assert-SessionItemDestructionSqlLogs $catalog $destructionPasses }
    }
    if ($VerifyItemOperation57) {
        Assert-SessionItemOperation57Logs (Join-Path $dataDirectory 'Log') $itemOperation57Passes
        if ($VerifyDataSqlAudit) { Assert-SessionItemOperation57SqlLogs $catalog $itemOperation57Passes }
    }
    if ($VerifyItemProtection99) {
        Assert-SessionProtection99Logs (Join-Path $dataDirectory 'Log') $protection99Passes
        if ($VerifyDataSqlAudit) { Assert-SessionProtection99SqlLogs $catalog $protection99Passes }
    }
    if ($VerifyItemCharming) {
        Assert-SessionCharm82Logs (Join-Path $dataDirectory 'Log') $charm82Passes
        if ($VerifyDataSqlAudit) { Assert-SessionCharm82SqlLogs $catalog $charm82Passes }
    }
    if($VerifyGeneratedQuest){Assert-SessionGeneratedQuestLogs (Join-Path $dataDirectory 'Log') $generatedQuestRewardIds $GeneratedQuestProfile;if($VerifyDataSqlAudit){Assert-SessionGeneratedQuestSqlLogs $catalog $generatedQuestRewardIds $GeneratedQuestProfile}}
    if($VerifyGeneratedGearLoot){Assert-SessionGeneratedGearLootLogs (Join-Path $dataDirectory 'Log') $generatedGearLootRewardIds;if($VerifyDataSqlAudit){Assert-SessionGeneratedGearLootSqlLogs $catalog $generatedGearLootRewardIds}}
    if($VerifyPairedPvp){Assert-SessionPairedPvpLogs (Join-Path $dataDirectory 'Log');if($VerifyDataSqlAudit){Assert-SessionPairedPvpSqlLogs $catalog}}
    if($VerifyGuildInvitation){Assert-SessionGuildInvitationLogs (Join-Path $dataDirectory 'Log');if($VerifyDataSqlAudit){Assert-SessionGuildInvitationSqlLogs $catalog}}
    if($VerifyCooking){Assert-SessionCookingLogs (Join-Path $dataDirectory 'Log') $cookingRewardIds $CookingProfile;if($VerifyDataSqlAudit){Assert-SessionCookingSqlLogs $catalog $cookingRewardIds $CookingProfile}}
    if($VerifyStatRespec){Assert-SessionStatRespecLogs (Join-Path $dataDirectory 'Log') $StatRespecProfile $expectedStatRespecPasses;if($VerifyDataSqlAudit){Assert-SessionStatRespecSqlLogs $catalog $StatRespecProfile $expectedStatRespecPasses}}
    if($VerifySkillReset){Assert-SessionSkillResetLogs (Join-Path $dataDirectory 'Log') $SkillResetProfile $expectedSkillResetPasses;if($VerifyDataSqlAudit){Assert-SessionSkillResetSqlLogs $catalog $SkillResetProfile $expectedSkillResetPasses}}
    if($VerifySpecialtyChange){Assert-SessionSpecialtyChangeLogs (Join-Path $dataDirectory 'Log') $SpecialtyChangeProfile $expectedSpecialtyChangePasses;if($VerifyDataSqlAudit){Assert-SessionSpecialtyChangeSqlLogs $catalog $SpecialtyChangeProfile $expectedSpecialtyChangePasses}}
    if($VerifyItemEnforceMix){Assert-SessionItemEnforceMixLogs (Join-Path $dataDirectory 'Log') $ItemEnforceMixProfile $itemEnforceMixFreshIds.ToArray();if($VerifyDataSqlAudit){Assert-SessionItemEnforceMixSqlLogs $catalog $ItemEnforceMixProfile $itemEnforceMixFreshIds.ToArray()}}
    if($VerifyRewardBoxes){Assert-SessionRewardBoxesLogs (Join-Path $dataDirectory 'Log') $RewardBoxesProfile $rewardBoxesFreshIds.ToArray();if($VerifyDataSqlAudit){Assert-SessionRewardBoxesSqlLogs $catalog $RewardBoxesProfile $rewardBoxesFreshIds.ToArray()}}
    if($VerifyMora){Assert-SessionMoraLogs (Join-Path $dataDirectory 'Log') $MoraProfile $moraFreshIds.ToArray();if($VerifyDataSqlAudit){Assert-SessionMoraSqlLogs $catalog $MoraProfile $moraFreshIds.ToArray()}}
    if($VerifyGuildSecession -and -not $VerifyGuildCreation -and -not $VerifyPaidChat -and -not $VerifyGuildAllianceSql -and -not $VerifyAllianceFormationSql){Assert-SessionGuildSecessionLogs (Join-Path $dataDirectory 'Log') $guildSecessionPasses;if($VerifyDataSqlAudit){Assert-SessionGuildSecessionSqlLogs $catalog $guildSecessionPasses}}
    if($VerifyGuildEntry -and !$VerifyGuildExperience){Assert-SessionGuildEntryLogs (Join-Path $dataDirectory 'Log');if($VerifyDataSqlAudit){Assert-SessionGuildEntrySqlLogs $catalog}}
    if($VerifyGearPrefixes){Assert-SessionGearPrefixLogs (Join-Path $dataDirectory 'Log') $gearPrefixPasses;if($VerifyDataSqlAudit){Assert-SessionGearPrefixSqlLogs $catalog $gearPrefixPasses}}
    if ($VerifyOrnament) {
        Assert-SessionOrnamentLogs (Join-Path $dataDirectory 'Log') $ornamentPasses
        if ($VerifyDataSqlAudit) { Assert-SessionOrnamentSqlLogs $catalog $ornamentPasses }
    }
    if ($VerifyItemPrefixChange) {
        Assert-SessionPrefix88Logs (Join-Path $dataDirectory 'Log') $prefix88Passes
        if ($VerifyDataSqlAudit) { Assert-SessionPrefix88SqlLogs $catalog $prefix88Passes }
    }
    if ($VerifyArcherBow) {
        Assert-SessionArcherBowLogs (Join-Path $dataDirectory 'Log') $bowPasses
        if ($VerifyDataSqlAudit) { Assert-SessionArcherBowSqlLogs $catalog $bowPasses }
    }
    if ($VerifyEquipmentTransfers) {
        Assert-SessionEquipmentTransfersLogs (Join-Path $dataDirectory 'Log') $equipmentPasses
        if ($VerifyDataSqlAudit) { Assert-SessionEquipmentTransfersSqlLogs $catalog $equipmentPasses }
    }
    if ($VerifyArcherPassive) {
        Assert-SessionArcherPassiveLogs (Join-Path $dataDirectory 'Log') $archerPassivePasses
        if ($VerifyDataSqlAudit) { Assert-SessionArcherPassiveSqlLogs $catalog $archerPassivePasses }
    }
    if ($VerifyKnightPhysicalPassive) {
        Assert-SessionKnightPhysicalPassiveLogs (Join-Path $dataDirectory 'Log') $knightPasses
        if ($VerifyDataSqlAudit) { Assert-SessionKnightPhysicalPassiveSqlLogs $catalog $knightPasses }
    }
    if ($VerifyPlayerCombat) {
        Assert-SessionPlayerCombatLogs (Join-Path $dataDirectory 'Log')
        Assert-SessionPlayerCombatSqlLogs $catalog
    }
    if ($VerifyPlayerAutosave) {
        Assert-SessionPlayerAutosaveLogs (Join-Path $dataDirectory 'Log')
        Assert-SessionPlayerAutosaveSqlLogs $catalog
    }
    if ($VerifyQuestPointRewards) {
        Assert-SessionQuestPointRewardLogs (Join-Path $dataDirectory 'Log') $questPointPasses
        if ($VerifyDataSqlAudit) { Assert-SessionQuestPointRewardSqlLogs $catalog $questPointPasses }
    }
    if ($VerifyQuestGeneralState -and $VerifyDataSqlAudit) { Assert-SessionQuestGeneralStateSqlLogs $catalog }
    if ($VerifyQuestTeleport -and $VerifyDataSqlAudit) { Assert-SessionQuestTeleportSqlLogs $catalog }
    if ($VerifyQuestExperience) {
        Assert-SessionQuestExperienceLogs (Join-Path $dataDirectory 'Log') $questExpPasses
        if ($VerifyDataSqlAudit) { Assert-SessionQuestExperienceSqlLogs $catalog $questExpPasses }
    }
    if ($VerifyQuestInteraction) {
        Assert-SessionQuestInteractionLogs (Join-Path $dataDirectory 'Log') $questInteractionRewardIds
        if ($VerifyDataSqlAudit) { Assert-SessionQuestInteractionSqlLogs $catalog $questInteractionRewardIds }
    }
    if ($VerifyUpperSlash) {
        Assert-SessionUpperSlashLogs (Join-Path $dataDirectory 'Log') $upperPasses
        if ($VerifyDataSqlAudit) { Assert-SessionUpperSlashSqlLogs $catalog $upperPasses }
    }
    if ($VerifyMageFire) {
        Assert-SessionMageFireLogs (Join-Path $dataDirectory 'Log') $magePasses
        if ($VerifyDataSqlAudit) { Assert-SessionMageFireSqlLogs $catalog $magePasses }
    }
    if ($VerifyLearnedBlocking) {
        Assert-SessionLearnedBlockingLogs (Join-Path $dataDirectory 'Log') $blockingPasses
        if ($VerifyDataSqlAudit) { Assert-SessionLearnedBlockingSqlLogs $catalog $blockingPasses }
    }
    if ($VerifyMailboxClaim) {
        Assert-SessionMailboxClaimLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyMailboxSend -or $sendAttachment) {
        Assert-SessionMailboxSendLogs (Join-Path $dataDirectory 'Log') $harnesses.Count $VerifyMailboxSend.IsPresent $attachmentCount
    }
    if ($VerifyMailboxAttachmentSend) {
        Assert-SessionMailboxAttachmentSendLogs (Join-Path $dataDirectory 'Log') $harnesses.Count $false
    }
    if ($VerifyPricedMailboxSale) {
        Assert-SessionMailboxAttachmentSendLogs (Join-Path $dataDirectory 'Log') $harnesses.Count $true
    }
    if ($VerifyMailboxStackAttachments) {
        Assert-SessionStackMailLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
    if ($VerifyPayableMailboxClaim) {
        Assert-SessionPayableMailboxClaimLogs (Join-Path $dataDirectory 'Log') $harnesses.Count $lastPayablePrice
    }
    if ($VerifyProceedsRedemption) {
        Assert-SessionProceedsRedemptionLogs (Join-Path $dataDirectory 'Log') $harnesses.Count
    }
 } catch {
    $fixtureFailure=$_
    # Preserve SQL diagnostics before process disposal/catalog removal on every
    # new-mode assertion failure, including Auth or final baseline checks.
    if($createdCatalog -and $VerifyGuildEntry){Write-SessionGuildEntryFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyGearPrefixes){Write-SessionGearPrefixFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyGeneratedQuest){Write-SessionGeneratedQuestFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyGeneratedGearLoot){Write-SessionGeneratedGearLootFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyPairedPvp){Write-SessionPairedPvpFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyGuildInvitation){Write-SessionGuildInvitationFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyCooking){Write-SessionCookingFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyStatRespec){Write-SessionStatRespecFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifySkillReset){Write-SessionSkillResetFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifySpecialtyChange){Write-SessionSpecialtyChangeFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyItemEnforceMix){Write-SessionItemEnforceMixFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyRewardBoxes){Write-SessionRewardBoxesFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyMora){Write-SessionMoraFailure $catalog $dataDirectory 'final-failure'}
    if($createdCatalog -and $VerifyGuildSecession){Write-SessionGuildSecessionFailure $catalog $dataDirectory 'final-failure'}
    throw $fixtureFailure
} finally {
    try {
        try {
            if ($authProcess) {
                try {
                    if (!$authProcess.HasExited) {
                        $authProcess.Kill()
                        if (!$authProcess.WaitForExit(5000)) {
                            throw "AuthSvrT fixture process $($authProcess.Id) did not exit."
                        }
                    }
                } finally {
                    $authProcess.Dispose()
                }
            }
        } finally {
            if ($dataProcess) {
                try { Stop-SessionDataFixture $dataProcess } finally { $dataProcess.Dispose() }
            }
        }
    } finally {
        try {
            if ($reservation) { $reservation.Dispose() }
            try {
                if ($createdDsn) { Remove-OdbcDsn -Name $dsn -DsnType User -Platform '32-bit' }
            } finally {
                if ($createdCatalog) { Invoke-SessionFixtureSql 'master' @('-Q', "DROP DATABASE [$catalog];") }
            }
        } finally { Exit-TestImageBundle $imageBundle }
    }
}
