#pragma once

constexpr std::uint32_t questUid = 9036, questPid = 8117, questOtherUid = 9037, questOtherPid = 8118;
constexpr std::uint32_t questSourceIid = 5440, questOtherIid = 5441;
constexpr std::uint16_t questSourceIndex = 60020, questRewardIndex = 60021, questId = 15020;
constexpr std::uint32_t questOrigin = 7168;
constexpr std::uint32_t questReadbackSession = 0x7fff001eu, questOtherReadbackSession = 0x7fff001fu;

constexpr char questFixtureRecords[] = R"QUEST(
(quest (index 15020 1)
 (case (if (class 0) (level 1) (contribute 0) (quest 15020 0) (notclear 15020)) (then (link 15020 4)))
 (case (then (html 74567))))
(quest (index 15020 4) (linked 1) (case (then (save 15020 1) (html 74566))))
(quest (index 15020 2)
 (case (if (quest 15020 1) (item (60020 2))) (then (item (out 60020 2)) (save 15020 2) (html 74568)))
 (case (then (html 74569))))
(quest (index 15020 3)
 (case (if (quest 15020 2) (notclear 15020)) (then (item (in 60021 0 3)) (clear 15020 3) (html 74570)))
 (case (then (html 74571))))
(quest (index 15020 5) (case (then (save 15020 3) (clear 15020 3) (save 15020 2) (html 74572)
 (clear 15020 4) (html 74573))))
(quest (index 15020 6) (case (if) (then)) (case (then (html 999999))))
(quest (index 15020 7) (case (if (level 999)) (then (html 999999))))
(quest (index 15020 8) (case (then (item (in 60999 0 1)) (save 15021 1) (html 74574))))
(quest (index 15020 9) (case (then (item (out 60999 1)) (html 74575))))
(quest (index 15020 10)
 (case (if (class 1)) (then (html 999999)))
 (case (if (class 0) (contribute 0) (level 2)) (then (html 74576))))
)QUEST";

constexpr char questPointFixtureRecords[] = R"POINTS(
(quest (index 15022 1) (case (then (contribute 7) (supoint 3) (html 74600))))
(quest (index 15022 2) (case (then (contribute 2) (supoint 2) (html 74601))))
(quest (index 15022 3) (case (then (contribute 0) (supoint 0) (html 74602))))
(quest (index 15022 4) (case (then (contribute -10) (supoint -6) (html 74603))))
(quest (index 15022 5) (case (then (contribute 65536) (supoint 65536) (html 74604))))
(quest (index 15022 6) (case (if (contribute 65535)) (then (html 74606))) (case (then (html 74605))))
(quest (index 15022 7) (case (then (contribute 2147483647) (supoint 2147483647) (html 74607))))
(quest (index 15022 8) (case (if (contribute 0)) (then (html 74609))) (case (then (html 74608))))
(quest (index 15022 9) (case (then (contribute 2147483647) (supoint 2147483647) (html 74610))))
)POINTS";

constexpr char questExperienceFixtureRecords[] = R"EXPERIENCE(
(quest (index 15023 1) (case (then (exp 30) (html 74620))))
(quest (index 15023 2) (case (then (exp -10) (html 74621))))
(quest (index 15023 3) (case (then (exp 5) (html 74622))))
(quest (index 15023 4) (case (then (exp 0) (html 74623))))
)EXPERIENCE";

constexpr char questTeleportFixtureRecords[] = R"TELEPORT(
(quest (index 15024 1) (case (then (teleport 1 1248 224) (html 74640))))
(quest (index 15024 2) (case (then (teleport 2 1504 224) (html 74641))))
(quest (index 15024 3) (case (then (teleport -1 1248 224) (html 74642))))
(quest (index 15024 4) (case (then (teleport 32 1248 224) (html 74643))))
(quest (index 15024 5) (case (then (teleport 1 8192 224) (html 74644))))
(quest (index 15024 6) (case (then (teleport 31 -32 -32) (html 74645))))
(quest (index 15024 7) (case (then (teleport 1 -33 224) (html 74646))))
(quest (index 15024 8) (case (then (teleport 1 2147483647 224) (html 74647))))
(quest (index 15024 10) (case (then (teleport 1 14304 7136) (html 74640))))
(quest (index 15024 11) (case (then (teleport 1 4064 4064) (html 74640))))
(quest (index 15024 12) (case (then (teleport 2 4320 4064) (html 74641))))
)TELEPORT";

constexpr char questGeneralStateFixtureRecords[] = R"GSTATE(
(quest (index 15025 1) (case (then (gstate 5 1) (html 74900))))
(quest (index 15025 2) (case (then (gstate 5 0) (html 74901))))
(quest (index 15025 3) (case (if (gstate 37 1)) (then (html 74902))) (case (then (html 74903))))
(quest (index 15025 4) (case (then (gstate 8 1) (html 74904))))
(quest (index 15025 5) (case (then (gstate 8 0) (html 74905))))
(quest (index 6001 3) (case (then (html 74906))))
(quest (index 15025 6) (case (then (gstate 4 65537) (html 74907))))
(quest (index 15025 7) (case (then (gstate 5 65536) (html 74908))))
(quest (index 15025 8) (case (then (gstate -1 1) (html 74909))))
(quest (index 15025 9) (case (if (gstate 255 1)) (then (html 74910))) (case (then (html 74911))))
(quest (index 15025 10) (case (then (gstate 31 0) (html 74912))))
(quest (index 15025 11) (case (then (gstate 12 1) (html 74913))))
(quest (index 15025 12) (case (then (gstate 12 0) (html 74914))))
(quest (index 15025 13) (case (if (gstate 5 0)) (then (html 74915))) (case (then (html 74916))))
(quest (index 15025 14) (case (then (gstate 4 1) (html 74917))))
(quest (index 15025 15) (case (then (gstate 4 0) (html 74918))))
)GSTATE";
constexpr char questPartyFixtureRecords[] = R"PARTY(
(quest (index 15030 1) (case (if (party -1)) (then (html 74701))) (case (then (html 74801))))
(quest (index 15030 2) (case (if (party 0)) (then (html 74702))) (case (then (html 74802))))
(quest (index 15030 3) (case (if (party 1)) (then (html 74703))) (case (then (html 74803))))
(quest (index 15030 4) (case (if (party 2)) (then (html 74704))) (case (then (html 74804))))
(quest (index 15030 5) (case (if (party 3)) (then (html 74705))) (case (then (html 74805))))
(quest (index 15030 6) (case (if (party 6)) (then (html 74706))) (case (then (html 74806))))
(quest (index 15030 7) (case (if (party 7)) (then (html 74707))) (case (then (html 74807))))
(quest (index 15030 8) (case (if (party -2147483648)) (then (html 74708))) (case (then (html 74808))))
(quest (index 15030 9) (case (if (party 2147483647)) (then (html 74709))) (case (then (html 74809))))
(quest (index 15030 10) (case (then (teleport 0 4064 2016) (html 74710))))
(quest (index 15030 11) (case (then (teleport 0 2336 2016) (html 74711))))
)PARTY";
