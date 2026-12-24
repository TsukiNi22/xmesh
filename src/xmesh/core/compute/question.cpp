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
##  @file question.cpp

File Description:
##  The yes is typed on a line: y or yes then Enter, anything else and silence refuse
##  Own timed y/N until libx has one
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/compute/question.hpp"
#include <algorithm>
#include <utility>
#include <cctype>

static constexpr std::chrono::milliseconds KEY_WAIT{100}; // then the stop and the time left are looked at
static constexpr std::size_t LINE_LIMIT = 16; // more is no yes anyway

void xmesh::compute::Gate::ask(const x::security::Device& device, std::function<void(const xmesh::compute::Answer)> answer)
{
    if (!this->_approve) return answer(xmesh::compute::Answer::Nobody);
    if (this->_asking->exchange(true)) return answer(xmesh::compute::Answer::Busy);
    this->_approve(device, [asking = this->_asking, answer = std::move(answer)](const xmesh::compute::Answer given) {
        asking->store(false);
        answer(given);
    });
}

_nodiscard xmesh::compute::Answer xmesh::compute::read_answer(const xmesh::compute::Typed& typed, const xmesh::compute::Echo& echo,
    const std::chrono::milliseconds limit, const std::stop_token& stop)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + limit;
    std::string keys;
    std::string line;

    while (std::chrono::steady_clock::now() < end) {
        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());

        keys.clear();
        if (stop.stop_requested() || !typed(keys, std::clamp(left, std::chrono::milliseconds(1), KEY_WAIT)))
            return xmesh::compute::Answer::No;
        for (const char key: keys) {
            if (key == '\r' || key == '\n')
                return line == "y" || line == "yes" ? xmesh::compute::Answer::Yes : xmesh::compute::Answer::No;
            if ((key == '\x7F' || key == '\b') && !line.empty()) {
                line.pop_back();
                echo("\b \b");
            } else if (line.size() < LINE_LIMIT && std::isprint(static_cast<unsigned char>(key))) {
                line += static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
                echo(std::string_view(&key, 1));
            }
        }
    }
    return xmesh::compute::Answer::Silent;
}

_nodiscard std::string_view xmesh::compute::refusal(const xmesh::compute::Answer answer)
{
    switch (answer) {
        case xmesh::compute::Answer::Yes:    return "";
        case xmesh::compute::Answer::No:     return "refused on the PC";
        case xmesh::compute::Answer::Silent: return "no answer on the PC in time: enter the new code to ask again";
        case xmesh::compute::Answer::Busy:   return "another device waits for a yes on the PC: try again after it";
        case xmesh::compute::Answer::Nobody: return "no one can say yes on the PC: start xmesh serve in a terminal, or with --no-confirm";
    }
    return "refused on the PC";
}
