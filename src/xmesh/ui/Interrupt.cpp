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
##  @file Interrupt.cpp

File Description:
##  A signal handler can only set a flag: a thread watches it
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/ui/Interrupt.hpp"
#include <csignal>
#include <chrono>

static volatile std::sig_atomic_t interrupted = 0;

static void on_interrupt(_unused int signal)
{
    interrupted = 1;
}

xmesh::ui::Interrupt::Interrupt(void)
{
    interrupted = 0;
    this->_previous = std::signal(SIGINT, on_interrupt);
    this->_watcher = std::jthread([this](std::stop_token end) {
        while (!end.stop_requested() && interrupted == 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (interrupted != 0) (void)this->_source.request_stop();
    });
}

xmesh::ui::Interrupt::~Interrupt()
{
    if (this->_previous != SIG_ERR) (void)std::signal(SIGINT, this->_previous);
}
