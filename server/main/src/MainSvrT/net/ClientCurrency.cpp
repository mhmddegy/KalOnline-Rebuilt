#include "mainsvrt/net/ClientListener.h"

namespace mainsvrt {

std::int32_t CClientListener::CurrencyChange() const noexcept
{
    return static_cast<std::int32_t>(currencyChange_.load(std::memory_order_relaxed));
}

void CClientListener::RecordCurrencyChange(std::int32_t amount) noexcept
{
    currencyChange_.fetch_add(static_cast<std::uint32_t>(amount), std::memory_order_relaxed);
}

} // namespace mainsvrt
