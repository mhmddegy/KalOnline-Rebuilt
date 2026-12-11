#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemTargetOperation.h"
#include "mainsvrt/world/ItemTargetOperation.h"

bool RunItemOperation57Tests()
{
    using namespace mainsvrt;
    // Literal Original repair bytes: IID6401, PID8261, endurance4.
    if (protocol::EncodeItemEnduranceNotice(6401,4) != std::array<std::uint8_t,8>{{8,0,91,1,25,0,0,4}} ||
        protocol::EncodeItemEnduranceWrite(6401,8261,4) != std::array<std::uint8_t,12>{{12,0,18,1,25,0,0,69,32,0,0,4}}) return false;
    for (unsigned row=0;row<256;++row) {
        std::array<std::uint8_t,8> encoded{{0,25,0,0,1,25,0,0}};
        for(auto& byte:encoded)byte=CClientHandshake::EncodeByte(static_cast<std::uint8_t>(row),byte);
        protocol::ItemTargetRequest request{};
        if(!protocol::DecodeItemTargetRequest(static_cast<std::uint8_t>(row),encoded.data(),encoded.size(),request)||
           request.source!=6400||request.target!=6401||
           protocol::DecodeItemTargetRequest(static_cast<std::uint8_t>(row),encoded.data(),7,request))return false;
    }
    protocol::ItemTargetRequest request{};
    if(protocol::DecodeItemTargetRequest(0,nullptr,8,request))return false;
    protocol::InventoryItem item{6401,60281,0,0,1,145,false};
    if(RepairItemEndurance(item)||IsSpentEquipment(item))return false;
    item.weapon={true,5,3,1,2,3,4,1,6,7,8};
    if(!RepairItemEndurance(item)||item.weapon.currentEndurance!=4||!RepairItemEndurance(item)||
       item.weapon.currentEndurance!=5||RepairItemEndurance(item))return false;
    if(item.weapon.extraAttack!=1||item.weapon.extraMagic!=2||item.weapon.extraDefense!=3||item.weapon.extraHit!=4||
       item.weapon.extraDodge!=1||item.weapon.protection!=6||item.weapon.upgradeLevel!=7||item.weapon.upgradeRate!=8)return false;
    item.weapon.currentEndurance=0;
    if(!IsSpentEquipment(item)||!RepairItemEndurance(item)||IsSpentEquipment(item))return false;
    item.weapon={};item.armor={true,5,0,1,2,3,4,1,6,0};
    if(!IsSpentEquipment(item)||!RepairItemEndurance(item)||item.armor.currentEndurance!=1||IsSpentEquipment(item))return false;
    item.armor.maximumEndurance=0;
    return !RepairItemEndurance(item)&&item.armor.currentEndurance==1;
}
