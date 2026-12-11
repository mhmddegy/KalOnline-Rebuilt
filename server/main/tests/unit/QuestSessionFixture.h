#pragma once

MonsterViewer QuestViewer()
{
    MonsterViewer viewer{"QuestFixture", "questacct", questPid, questUid, false, 2};
    viewer.x = viewer.y = questOrigin;
    return viewer;
}

WorldFixtureLoad QuestInventory(unsigned source = 2, bool merge = false, bool capacity = false, bool divided = false)
{
    WorldFixtureLoad load;
    AppendWorldFixtureGeneral(load, questSourceIid, questSourceIndex, source, divided ? 8 : 0);
    if (divided) AppendWorldFixtureGeneral(load, 5445, questSourceIndex, 1, 128);
    if (merge) AppendWorldFixtureGeneral(load, 5444, questRewardIndex, 5);
    if (capacity) {
        for (unsigned slot = load.databaseRows.front(); slot < 60; ++slot) {
            AppendWorldFixtureGeneral(load, 10000 + slot, accountStorageItemIndex, 1);
        }
    }
    return load;
}

Bytes QuestRequest(std::uint16_t choice)
{
    Bytes bytes;
    AppendNumber(bytes, (std::uint32_t{questId} << 16) | choice);
    return bytes;
}

bool QuestPage(const MonsterViewer& viewer, std::uint32_t page)
{
    Bytes bytes;
    AppendNumber(bytes, page);
    return CheckStep(viewer.Read() == Frame(74, bytes), "receive the ordered quest HTML action");
}

bool QuestFlag(const MonsterViewer& viewer, SOCKET database, std::uint16_t id, std::uint8_t flag,
                std::uint8_t cleared, bool insert = false)
{
    Bytes bytes;
    AppendNumber(bytes, id, 2);
    bytes.insert(bytes.end(), {flag, cleared});
    Bytes write;
    AppendNumber(write, viewer.pid);
    write.insert(write.end(), bytes.begin(), bytes.end());
    return CheckStep(viewer.Read() == Frame(86, bytes) &&
                     (database == INVALID_SOCKET || ReadFrame(database) == Frame(insert ? 13 : 14, write)),
                     "send the exact quest notice then owned DB13/14 flag mutation");
}

bool QuestEntry(MonsterViewer& viewer, SOCKET database, std::uint32_t actor)
{
    if (!CheckStep(viewer.Send(11, Bytes{1, static_cast<std::uint8_t>(viewer.z), 0, 0, 0}),
                   "enter the ordinary authored quest scene") ||
        !CheckSelfScene(viewer.client.value, viewer.row, true, viewer.worldId, viewer.name, viewer.x, &liveAppearance,
                        0, 0, viewer.y) ||
        !CheckStep(viewer.Read() == StaticActorAnnouncement(actor, 206, 0, questOrigin + 64, questOrigin + 64, 0, 0xffff) &&
                   viewer.Read() == Frame(28, Bytes{0}), "announce the kind-three quest actor before entry acknowledgment")) {
        return false;
    }
    Bytes request;
    AppendNumber(request, viewer.worldId);
    AppendNumber(request, viewer.pid);
    return database == INVALID_SOCKET || CheckStep(ReadFrame(database) == Frame(70, request), "request the ordinary entry destinations");
}

bool DriveQuestPhases(MonsterViewer& viewer, SOCKET database, std::uint32_t actor, std::uint32_t sourceCount,
                       bool merge, std::uint32_t& reward)
{
    if (!CheckStep(viewer.Send(51, QuestRequest(4)) && viewer.Send(51, Bytes{1}) &&
                   viewer.Send(51, Bytes{0, 0, 0, 0}) && viewer.Send(51, QuestRequest(2)),
                   "skip a direct linked entry, short and absent keys, then test the pre-start requirement") ||
        !QuestPage(viewer, 74569) ||
        !CheckStep(viewer.Send(22, MerchantActorRequest(actor)), "start the quest through the kind-three NPC normal reply") ||
        !QuestFlag(viewer, database, questId, 1, 0, true) || !QuestPage(viewer, 74566) ||
        !CheckStep(viewer.Send(51, QuestRequest(1)), "repeat the start without duplicating its flag") || !QuestPage(viewer, 74567) ||
        !CheckStep(viewer.Send(51, QuestRequest(2)), "complete one sufficient owned-stack requirement") ||
        !ReadMerchantQuantity(viewer, database, questSourceIid, questSourceIndex, sourceCount - 2, -2, 16) ||
        !QuestFlag(viewer, database, questId, 2, 0) || !QuestPage(viewer, 74568) ||
        !CheckStep(viewer.Send(51, QuestRequest(2)) && viewer.Send(51, QuestRequest(3)), "ignore repeated progress before completing the reward") ||
        !QuestPage(viewer, 74569)) {
        return false;
    }
    if (merge) {
        reward = 5444;
        if (!ReadMerchantQuantity(viewer, database, reward, questRewardIndex, 8, 3, 16)) return false;
    } else if (!ReadNewMerchantItem(viewer, database, questRewardIndex, 3, 16, reward)) {
        return false;
    }
    return QuestFlag(viewer, database, questId, 3, 1) && QuestPage(viewer, 74570) &&
        CheckStep(viewer.Send(51, QuestRequest(3)), "repeat completion without a second reward") && QuestPage(viewer, 74571);
}

bool DriveScriptedQuest(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener,
                         std::uint32_t actor)
{
    for (unsigned mode = 0; mode != 4; ++mode) {
        auto viewer = QuestViewer();
        const auto source = mode == 2 ? 3u : mode == 3 ? 1u : 2u;
        const auto load = QuestInventory(source, mode == 1, mode == 2, mode == 3);
        if (!LoadScriptedWorldViewer(port, auth, database, viewer, arenaArmedStats, load) ||
            !CheckStep(viewer.Send(51, QuestRequest(1)) && viewer.Send(22, MerchantActorRequest(actor)),
                       "ignore both quest entry forms before world entry") ||
            !QuestEntry(viewer, database, actor) || !GroundViewerQuiet(viewer) || !SocketsQuiet(database)) return false;
        std::uint32_t reward = 0;
        if (mode == 3) {
            if (!CheckStep(viewer.Send(51, QuestRequest(1)), "start the separate insufficient-single-stack control") ||
                !QuestFlag(viewer, database, questId, 1, 0, true) || !QuestPage(viewer, 74566) ||
                !CheckStep(viewer.Send(51, QuestRequest(2)) && viewer.Send(51, QuestRequest(3)),
                           "reject two separate one-count stacks and unearned completion") ||
                !QuestPage(viewer, 74569) || !QuestPage(viewer, 74571)) return false;
        } else if (!DriveQuestPhases(viewer, database, actor, source, mode == 1, reward)) {
            return false;
        }
        if (mode == 0) {
            if (!CheckStep(viewer.Send(51, QuestRequest(5)), "continue actions after three equal/lower flag rejections") ||
                !QuestPage(viewer, 74572) || !QuestFlag(viewer, database, questId, 4, 1) || !QuestPage(viewer, 74573) ||
                !CheckStep(viewer.Send(51, QuestRequest(6)) && viewer.Send(51, QuestRequest(7)) &&
                           viewer.Send(51, QuestRequest(8)), "apply empty default, no-match, and failed-reward continuation") ||
                !QuestFlag(viewer, database, 15021, 1, 0, true) || !QuestPage(viewer, 74574) ||
                !CheckStep(viewer.Send(51, QuestRequest(9)) && viewer.Send(51, QuestRequest(10)),
                           "continue after a missing debit and select the next passing ordered case") ||
                !QuestPage(viewer, 74575) || !QuestPage(viewer, 74576)) return false;
        }
        if (!GroundViewerQuiet(viewer) || !SocketsQuiet(database) ||
            !LogoutScriptedWorldViewer(auth, database, viewer, arenaArmedStats) ||
            !CheckStep(listener.WorldPopulation() == 0 && SocketsQuiet(database), "retire each quest fixture without duplicate mutations")) return false;
    }
    return true;
}

bool DriveLiveQuestInteraction(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
                                std::uint32_t actor, std::uint32_t& reward)
{
    auto viewer = QuestViewer();
    viewer.z = 0;
    return EnterLiveArenaViewer(port, auth, viewer, QuestInventory(), {0, 0}) &&
        CheckStep(viewer.Read() == StaticActorAnnouncement(actor, 206, 0, questOrigin + 64, questOrigin + 64, 0, 0xffff) &&
                  viewer.Read() == Frame(28, Bytes{0}), "enter the live quest actor's inclusive 64-pixel range") &&
        DriveQuestPhases(viewer, INVALID_SOCKET, actor, 2, false, reward) && GroundViewerQuiet(viewer) &&
        CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                  (auth == INVALID_SOCKET || CheckAuthLogout(auth, viewer.sessionId, "log out the live quest account", questUid)) &&
                  SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0, "save and retire the completed live quest owner");
}

bool ReloadLiveQuestSelection(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener, std::uint32_t reward)
{
    auto viewer = QuestViewer();
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(viewer.client, port, viewer.row)) return false;
    viewer.requestRow = viewer.row;
    if (!CheckStep(viewer.Send(2, LoginCredentials(viewer.login, scriptedAuth ? "fixturepass" : "secret")),
                   "log in again to reload completed quest state through normal character selection")) return false;
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        viewer.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!CheckStep(viewer.sessionId && login[2] == 1 &&
                       SendFrame(auth, LoginResultFrame(viewer.sessionId, 1, viewer.uid)), "approve the quest reload login")) return false;
    }
    auto roster = CharacterRecord(viewer.pid, viewer.name, 0, viewer.level);
    roster.resize(roster.size() - 8);
    roster.insert(roster.end(), {60, 1, 1, 1, 5, 0, 0, 0});
    WorldFixtureLoad inventory;
    AppendWorldFixtureGeneral(inventory, reward, questRewardIndex, 3);
    Bytes quests{1};
    AppendNumber(quests, questId, 2);
    quests.insert(quests.end(), {3, 1});
    Bytes selection;
    AppendNumber(selection, viewer.pid);
    AppendNumber(selection, 0);
    return CheckCharacterRoster(INVALID_SOCKET, viewer.client.value, viewer.row, viewer.sessionId, viewer.uid, roster,
                                 nullptr, scriptedAuth ? expiration : 0) &&
        CheckStep(viewer.Send(10, selection), "select the quest owner after durable completion") &&
        CheckActivationSnapshots(viewer.client.value, viewer.row, Bytes{0}, quests, inventory.clientRows,
                                 questOrigin, true, questOrigin) &&
        CheckStep(viewer.Send(51, QuestRequest(3)),
                   "send the persisted S2C87 before reward inventory while loaded-only quest requests remain quiet") &&
        CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                  (!scriptedAuth || CheckAuthLogout(auth, viewer.sessionId, "retire the quest selection-only reload", questUid)) &&
                  SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0,
                   "retire the selection-only reload without a second property save or quest mutation");
}

bool MatchesQuestReadback(const mainsvrt::CharacterProfile& profile, bool other, std::uint32_t reward)
{
    const auto& properties = profile.properties;
    if (profile.name != (other ? "QuestOther" : "QuestFixture") || profile.characterClass || profile.face || profile.hair ||
        properties.level != 2 || properties.experience || properties.currentHp != 149 || properties.currentMp != 157 ||
        properties.strength != 60 || properties.health != 1 || properties.intelligence != 1 || properties.wisdom != 1 ||
        properties.dexterity != 5 || properties.map || properties.x != questOrigin || properties.y != questOrigin || properties.z ||
        !profile.skills.empty() || !profile.storage.empty() || profile.currencyItemId || profile.inventory.size() != 1 ||
        profile.questFlags.size() != 1 || profile.questFlags.front().questId != questId ||
        profile.questFlags.front().flag != (other ? 1 : 3) || profile.questFlags.front().cleared != (other ? 0 : 1)) return false;
    const auto& item = profile.inventory.front();
    return item.id == (other ? questOtherIid : reward) && item.index == (other ? questSourceIndex : questRewardIndex) &&
        item.quantity == (other ? 5u : 3u) && item.stackable && !item.currency && !item.info && !item.prefix && !item.version;
}
