#pragma once

#include "mainsvrt/world/PrivateShop.h"
#include "mainsvrt/protocol/CharacterInventory.h"

namespace mainsvrt {
namespace protocol {
namespace client_to_main {
namespace privateShop {
namespace edit { constexpr std::uint8_t add = 0, remove = 1, title = 2; }
namespace query { constexpr std::uint8_t listings = 0, title = 1; }
}
}
namespace main_to_client {
namespace privateShop {
namespace snapshot { constexpr std::uint8_t listings = 0, title = 1; }
namespace action { constexpr std::uint8_t shop = 11; }
namespace message { constexpr std::uint8_t capacity = 40, stockChanged = 47, revisionChanged = 48, closed = 50, terrain = 84; }
namespace itemMessage { constexpr std::uint8_t missing = 45, quantity = 46; }
namespace control { constexpr std::uint8_t unavailable = 10; }
namespace item { constexpr std::uint8_t reason = 26; }
}
}
namespace main_to_db {
namespace privateShop { constexpr std::uint8_t itemReason = 26; }
}

struct ShopEditRequest {
    std::uint8_t mode = 0;
    std::uint32_t itemId = 0;
    std::int32_t quantity = 0;
    std::int32_t price = 0;
    std::string title;
};
struct ShopPurchaseRow { std::uint32_t itemId; std::int32_t quantity; };
struct ShopPurchaseRequest {
    std::uint32_t sellerId = 0;
    std::uint32_t revision = 0;
    std::vector<ShopPurchaseRow> rows;
};
bool DecodeShopEdit(std::uint8_t row, const std::uint8_t* data, std::size_t size, ShopEditRequest& request);
bool DecodeShopQuery(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint8_t& mode, std::uint32_t& seller);
bool DecodeShopPurchase(std::uint8_t row, const std::uint8_t* data, std::size_t size, ShopPurchaseRequest& request);
PrivateShop::Listing MakeShopListing(const InventoryItem& item, std::uint32_t quantity, std::int32_t price);
std::int32_t ShopListingQuantity(const PrivateShop::Listing& listing) noexcept;
bool ReduceShopListing(PrivateShop::Listing& listing, std::int32_t quantity) noexcept;
std::vector<std::uint8_t> EncodeShopSnapshot(std::uint32_t seller, const PrivateShop& shop);
std::vector<std::uint8_t> EncodeShopTitle(std::uint32_t seller, const std::string& title);
std::vector<std::uint8_t> EncodeShopAction(std::uint32_t seller, std::uint8_t mode, const std::string& title);
std::array<std::uint8_t, 4> EncodeShopMessage(std::uint8_t code, bool control = false);
std::array<std::uint8_t, 8> EncodeShopItemMessage(std::uint8_t code, std::uint32_t item);
std::array<std::uint8_t, 8> EncodeShopItemRemoval(std::uint32_t item);
} // namespace protocol
} // namespace mainsvrt
