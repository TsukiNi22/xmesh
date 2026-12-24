/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Tokens.cpp

File Description:
##  Tokens in memory, the expired ones dropped on the way
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/Tokens.hpp"
#include "x/security/crypto/random.hpp"
#include <utility>

xmesh::compute::Tokens::Tokens(const std::chrono::seconds lifetime, std::function<std::chrono::steady_clock::time_point(void)> now)
: _lifetime{lifetime}, _now{std::move(now)}
{
    /* Nothing */
}

_nodiscard std::string xmesh::compute::Tokens::issue(std::string_view device, const bool trusted)
{
    const std::lock_guard lock(this->_lock);
    const std::chrono::steady_clock::time_point now = this->_now();
    const std::string token = x::security::random_id(32);

    std::erase_if(this->_tokens, [now](const std::pair<const std::string, xmesh::compute::Tokens::Token>& entry) {return entry.second.expiry <= now;});
    this->_tokens[token] = {std::string(device), now + this->_lifetime, trusted};
    return token;
}

_nodiscard std::optional<std::string> xmesh::compute::Tokens::device(std::string_view token)
{
    const std::lock_guard lock(this->_lock);
    const auto it = this->_tokens.find(token);

    if (it == this->_tokens.end() || it->second.expiry <= this->_now()) return std::nullopt;
    return it->second.device;
}

void xmesh::compute::Tokens::revoke(std::string_view device)
{
    const std::lock_guard lock(this->_lock);

    std::erase_if(this->_tokens, [device](const std::pair<const std::string, xmesh::compute::Tokens::Token>& entry) {return entry.second.device == device;});
}

void xmesh::compute::Tokens::review(const std::function<bool(const std::string& device, bool& trusted)>& kept)
{
    const std::lock_guard lock(this->_lock);

    std::erase_if(this->_tokens, [&kept](std::pair<const std::string, xmesh::compute::Tokens::Token>& entry) {return !kept(entry.second.device, entry.second.trusted);});
}
