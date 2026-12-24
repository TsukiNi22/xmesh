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
##  @file Tokens.hpp

File Description:
##  Session tokens of the paired devices, given after the pairing and sent with each HTTP request
\**************************************************************/

#ifndef XMESH_TOKENS_H
    #define XMESH_TOKENS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <functional>      // std::function
    #include <optional>        // std::optional
    #include <chrono>          // std::chrono
    #include <string>          // std::string
    #include <mutex>           // std::mutex
    #include <map>             // std::map

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/* Kept in memory only: a restarted node asks its devices to authenticate again. Thread safe */
class Tokens {
    private:
        struct Token {
            std::string device;
            std::chrono::steady_clock::time_point expiry;
            bool trusted = false; // the device was when the token was given
        };

        std::map<std::string, Token, std::less<>> _tokens;
        std::chrono::seconds _lifetime;
        std::function<std::chrono::steady_clock::time_point(void)> _now;
        std::mutex _lock;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::string issue(std::string_view device, const bool trusted = false);
        _nodiscard std::optional<std::string> device(std::string_view token); // nullopt: unknown or expired
        void revoke(std::string_view device);
        // Keeps the tokens `kept` says yes to, which may update what is known of the trust
        void review(const std::function<bool(const std::string& device, bool& trusted)>& kept);

        // ---------- Constructor --------- //
        explicit Tokens(const std::chrono::seconds lifetime = std::chrono::hours(12),
            std::function<std::chrono::steady_clock::time_point(void)> now = std::chrono::steady_clock::now);
};

} // namespace end

#endif /* XMESH_TOKENS_H */
