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
##  One question at a time, and what a refused device is told
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/compute/question.hpp"
#include <utility>

void xmesh::compute::Gate::ask(const x::security::Device& device, std::function<void(const xmesh::compute::Answer)> answer)
{
    if (!this->_approve) return answer(xmesh::compute::Answer::Nobody);
    if (this->_asking->exchange(true)) return answer(xmesh::compute::Answer::Busy);
    this->_approve(device, [asking = this->_asking, answer = std::move(answer)](const xmesh::compute::Answer given) {
        asking->store(false);
        answer(given);
    });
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
