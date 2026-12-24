/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file question.hpp

File Description:
##  The local yes a new device needs: one question at a time, refused without an answer
\**************************************************************/

#ifndef XMESH_QUESTION_H
    #define XMESH_QUESTION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::Device
    #include <string_view>                           // std::string_view
    #include <functional>                            // std::function
    #include <stop_token>                            // std::stop_token
    #include <cstdint>                               // std::uint8_t
    #include <chrono>                                // std::chrono::milliseconds, seconds
    #include <memory>                                // std::shared_ptr
    #include <atomic>                                // std::atomic_bool
    #include <string>                                // std::string

//----------------------------------------------------------------//
/* DEFINE */
    #define XMESH_APPROVAL_WAIT std::chrono::seconds(60)

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Answer: std::uint8_t {
    Yes,
    No,
    Silent, // nothing typed in time
    Busy,   // another device waits for its answer
    Nobody, // no one can be asked
};

//----------------------------------------------------------------//
/* TYPEDEF */
// Must not block its caller: `answer` may be called later from any thread
using Approve = std::function<void(const x::security::Device& device,
    std::function<void(const xmesh::compute::Answer)> answer)>;
// Appends what was typed within `wait`, false: the input ended
using Typed = std::function<bool(std::string& out, const std::chrono::milliseconds wait)>;
using Echo = std::function<void(std::string_view bytes)>;

//----------------------------------------------------------------//
/* CLASS */

// One question at a time: a second device is refused while the first one waits
class Gate {
    private:
        xmesh::compute::Approve _approve; // empty: no one to ask
        std::shared_ptr<std::atomic_bool> _asking = std::make_shared<std::atomic_bool>(false); // held by the answer

    public:
        // ---------- Pre-Function -------- //
        // `answer` is always called, at once or when the one asked has answered
        void ask(const x::security::Device& device, std::function<void(const xmesh::compute::Answer)> answer);

        // ---------- Constructor --------- //
        explicit Gate(xmesh::compute::Approve approve): _approve{std::move(approve)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The line typed at a y/N question, on a raw input which does not echo. No when `stop` is asked
_nodiscard xmesh::compute::Answer read_answer(const xmesh::compute::Typed& typed, const xmesh::compute::Echo& echo,
    const std::chrono::milliseconds limit, const std::stop_token& stop);
// What the refused device is told. Empty for Yes
_nodiscard std::string_view refusal(const xmesh::compute::Answer answer);

} // namespace end

#endif /* XMESH_QUESTION_H */
