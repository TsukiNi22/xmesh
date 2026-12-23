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
##  @file Worker.hpp

File Description:
##  One thread that runs tasks in order, and the bound of what waits for it
\**************************************************************/

#ifndef XMESH_WORKER_H
    #define XMESH_WORKER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include <condition_variable> // std::condition_variable, std::condition_variable_any
    #include <functional>         // std::function
    #include <cstddef>            // std::size_t
    #include <atomic>             // std::atomic
    #include <thread>             // std::jthread, std::stop_token
    #include <deque>              // std::deque
    #include <mutex>              // std::mutex

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Bytes queued for one client and not handled yet, bounded. Thread safe
class Backlog {
    private:
        std::atomic<std::size_t> _bytes = 0;
        std::size_t _limit;

    public:
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::size_t bytes(void) const {return this->_bytes.load();};
        /* tools */
        // false: past the limit, nothing is counted
        _nodiscard inline bool add(const std::size_t bytes)
        {
            std::size_t current = this->_bytes.load();

            do {
                if (bytes > this->_limit - current) return false;
            } while (!this->_bytes.compare_exchange_weak(current, current + bytes));
            return true;
        };
        inline void done(const std::size_t bytes) {this->_bytes -= bytes;}; // of an add() that returned true

        // ---------- Constructor --------- //
        explicit Backlog(const std::size_t limit): _limit{limit} { /* Nothing */ };
};

/*
 * Runs what would block the thread that receives: disk, digests, key derivation. Tasks run one at a time,
 * in the order they were posted, and do not throw. The destructor runs what is left then joins
*/
class Worker {
    private:
        std::deque<std::function<void(void)>> _tasks;
        std::mutex _lock;
        std::condition_variable_any _ready; // a task, or the end
        std::condition_variable _idle; // nothing left
        bool _busy = false;
        std::jthread _thread; // last: joined before what it reads is destroyed

        // ---------- Pre-Function -------- //
        void run_(const std::stop_token& stop);

    public:
        // ---------- Pre-Function -------- //
        void post(std::function<void(void)> task); // from any thread
        void wait(void); // until every posted task is done. Never from a task (only!)

        // ---------- Constructor --------- //
        Worker(void);
};

} // namespace end

#endif /* XMESH_WORKER_H */
