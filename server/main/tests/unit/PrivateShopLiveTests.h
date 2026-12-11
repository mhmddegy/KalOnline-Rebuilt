#pragma once

// Included after PrivateShopSessionTests.h and the ordinary client fixture helpers.
namespace private_shop_live {
constexpr std::uint32_t sellerUid=9068,buyerUid=9069,sellerPid=8149,buyerPid=8150;
constexpr std::uint32_t sellerX=21760,buyerX=21792,y=7168;
constexpr std::uint32_t stock=5520,sellerWallet=5521,wholeStock=5522,buyerWallet=5523;
constexpr std::uint16_t stockIndex=60070,wholeIndex=60071;
using private_shop_session::Id;
using private_shop_session::Item;
using private_shop_session::Listing;
using private_shop_session::Snapshot;
using private_shop_session::Action;
Bytes Inventory(bool seller,bool reloaded,std::uint32_t fresh){
    Bytes body{static_cast<std::uint8_t>(seller?(reloaded?2:3):(reloaded?3:1))};
    const auto add=[&](std::uint32_t iid,std::uint16_t index,std::uint32_t quantity){
        const auto row=Item(iid,index,quantity);body.insert(body.end(),row.begin(),row.end());
    };
    if(seller){add(stock,stockIndex,reloaded?3:5);add(sellerWallet,31,reloaded?130:100);if(!reloaded)add(wholeStock,wholeIndex,1);}
    else{if(reloaded)add(wholeStock,wholeIndex,1);add(buyerWallet,31,reloaded?970:1000);if(reloaded)add(fresh,stockIndex,2);}
    return Frame(4,body);
}
Bytes Properties(){
    Bytes body{0,0,0};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{149,149,157,157,16,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{21,33,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,0,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool seller,bool reloaded,std::uint32_t fresh){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(seller?"shopacct":"buyacct",scripted?"fixturepass":"secret")),"log in owned private-shop account"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve private-shop account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    Bytes selection=Id(viewer.pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selection)&&viewer.Read()==Inventory(seller,reloaded,fresh)&&viewer.Read()==Properties(),
          "load complete private-shop inventory and neutral properties"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load persisted private-shop map coordinates");
}
Bytes Scene(const MonsterViewer& viewer,std::uint32_t state){
    return PlayerScene(viewer.worldId,viewer.name,liveAppearance,viewer.x,0,state,false,1,0,viewer.y);
}
bool Enter(MonsterViewer& viewer,MonsterViewer* peer=nullptr){
    if(!CheckStep(viewer.Send(11,Bytes{1,0,0,0,0}),"enter ordinary private-shop participant")||
       !CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&liveAppearance,0,0,viewer.y))return false;
    if(peer&&!CheckStep(viewer.Read()==Scene(*peer,0x2000),"receive complete existing shop peer scene"))return false;
    return CheckStep(viewer.Read()==Frame(28,Bytes{0}),"complete private-shop world entry")&&
        (!peer||CheckStep(peer->Read()==Scene(viewer,0),"announce new shop participant before protection"));
}
bool Logout(MonsterViewer& viewer,SOCKET auth,MonsterViewer* peer=nullptr){
    if(!CheckStep(shutdown(viewer.client.value,SD_SEND)==0,"retire private-shop participant normally"))return false;
    if(peer&&!CheckStep(peer->Read()==Frame(55,Id(viewer.worldId)),"retirement removes shop actor without a synthetic close action"))return false;
    return (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release private-shop account",viewer.uid))&&
        CheckStep(SocketEnded(viewer.client.value),"finish private-shop transport retirement");
}
Bytes Quantity(std::uint32_t iid,std::uint32_t quantity){auto b=Id(iid);AppendNumber(b,quantity);b.push_back(26);return Frame(9,b);}
bool Sales(MonsterViewer& seller,MonsterViewer& buyer,std::uint32_t& fresh){
    Bytes title{2};AppendText(title,"Live shop");
    if(!CheckStep(seller.Send(58,title)&&private_shop_session::Add(seller,stock,5,10)&&private_shop_session::Add(seller,wholeStock,1,10)&&
        seller.Send(67,Bytes{1})&&seller.Read()==Action(seller.worldId,1,"Live shop")&&buyer.Read()==Action(seller.worldId,1,"Live shop"),
        "list two owned stacks and open a titled private shop"))return false;
    const auto initial=Snapshot(seller,0,{Listing(stock,stockIndex,5,10),Listing(wholeStock,wholeIndex,1,10)});
    if(!CheckStep(private_shop_session::Query(buyer,seller)&&buyer.Read()==initial,"read exact unsigned-IID ordered listing cache"))return false;
    if(!CheckStep(private_shop_session::Buy(buyer,seller,0,{{stock,2}})&&seller.Read()==Quantity(stock,3),
        "buy a partial General stack with reason26"))return false;
    const auto inserted=buyer.Read();fresh=inserted.size()==18?ReadNumber(inserted,3):0;
    if(!CheckStep(fresh>5529&&inserted==Frame(7,Item(fresh,stockIndex,2))&&buyer.Read()==Quantity(buyerWallet,980)&&
        seller.Read()==Quantity(sellerWallet,120),"bind fresh split IID and exact first payment"))return false;
    const auto remaining=Snapshot(seller,0,{Listing(stock,stockIndex,3,10),Listing(wholeStock,wholeIndex,1,10)});
    if(!CheckStep(buyer.Read()==remaining&&seller.Read()==remaining,"purchase emits buyer and seller snapshots without revision change"))return false;
    Bytes removed=Id(wholeStock);removed.push_back(26);
    if(!CheckStep(private_shop_session::Buy(buyer,seller,0,{{wholeStock,1}})&&seller.Read()==Frame(8,removed)&&
        buyer.Read()==Frame(7,Item(wholeStock,wholeIndex,1,4))&&buyer.Read()==Quantity(buyerWallet,970)&&seller.Read()==Quantity(sellerWallet,130),
        "retain whole IID and runtime Info4 while charging the second payment"))return false;
    const auto finalListing=Snapshot(seller,0,{Listing(stock,stockIndex,3,10)});
    return CheckStep(buyer.Read()==finalListing&&seller.Read()==finalListing,"remove exhausted listing while leaving shop open")&&
        GroundViewerQuiet(seller)&&GroundViewerQuiet(buyer);
}
} // namespace private_shop_live

bool DriveLivePrivateShop(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(std::uint32_t)>& finishConnected,const std::function<bool()>& finishBeforeReload){
    MonsterViewer seller{"ShopSeller","shopacct",private_shop_live::sellerPid,private_shop_live::sellerUid,false,2};
    seller.x=private_shop_live::sellerX;seller.y=private_shop_live::y;seller.z=0;
    MonsterViewer buyer{"ShopBuyer","buyacct",private_shop_live::buyerPid,private_shop_live::buyerUid,false,2};
    buyer.x=private_shop_live::buyerX;buyer.y=private_shop_live::y;buyer.z=0;
    std::uint32_t fresh=0;
    if(!private_shop_live::Load(port,auth,seller,true,false,0)||!private_shop_live::Enter(seller)||
       !private_shop_live::Load(port,auth,buyer,false,false,0)||!private_shop_live::Enter(buyer,&seller)||
       !private_shop_live::Sales(seller,buyer,fresh)||!finishConnected(fresh)||
       !private_shop_live::Logout(seller,auth,&buyer)||!private_shop_live::Logout(buyer,auth)||!finishBeforeReload())return false;
    MonsterViewer returnedSeller{"ShopSeller","shopacct",private_shop_live::sellerPid,private_shop_live::sellerUid,false,2};
    returnedSeller.x=private_shop_live::sellerX;returnedSeller.y=private_shop_live::y;returnedSeller.z=0;
    MonsterViewer returnedBuyer{"ShopBuyer","buyacct",private_shop_live::buyerPid,private_shop_live::buyerUid,false,2};
    returnedBuyer.x=private_shop_live::buyerX;returnedBuyer.y=private_shop_live::y;returnedBuyer.z=0;
    return private_shop_live::Load(port,auth,returnedSeller,true,true,fresh)&&private_shop_live::Load(port,auth,returnedBuyer,false,true,fresh)&&
        private_shop_live::Logout(returnedSeller,auth)&&private_shop_live::Logout(returnedBuyer,auth)&&
        CheckStep(listener.WorldPopulation()==0,"finish private-shop selection reload without extra entered saves");
}
