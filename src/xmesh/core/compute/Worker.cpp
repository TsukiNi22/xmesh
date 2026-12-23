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
##  @file Worker.cpp

File Description:
##  A queue and its thread
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/compute/Worker.hpp"
#include <utility>

xmesh::compute::Worker::Worker(void)
: _thread{[this](std::stop_token stop) {this->run_(stop);}}
{
    /* Nothing */
}

void xmesh::compute::Worker::post(std::function<void(void)> task)
{
    {
        const std::lock_guard lock(this->_lock);

        this->_tasks.push_back(std::move(task));
    }
    this->_ready.notify_one();
}

void xmesh::compute::Worker::wait(void)
{
    std::unique_lock lock(this->_lock);

    this->_idle.wait(lock, [this]() {return this->_tasks.empty() && !this->_busy;});
}

void xmesh::compute::Worker::run_(const std::stop_token& stop)
{
    std::unique_lock lock(this->_lock);

    while (true) {
        // Stopped with nothing left to run
        if (!this->_ready.wait(lock, stop, [this]() {return !this->_tasks.empty();})) break;

        std::function<void(void)> task = std::move(this->_tasks.front());

        this->_tasks.pop_front();
        this->_busy = true;
        lock.unlock();
        task();
        task = nullptr; // what it holds is released before wait() returns
        lock.lock();
        this->_busy = false;
        if (this->_tasks.empty()) this->_idle.notify_all();
    }
}
