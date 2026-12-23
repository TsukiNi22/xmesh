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
##  @file Interrupt.hpp

File Description:
##  Ctrl+C turned into a stop request, so a long work ends cleanly
\**************************************************************/

#ifndef XMESH_INTERRUPT_H
    #define XMESH_INTERRUPT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <stop_token>      // std::stop_source, std::stop_token
    #include <thread>          // std::jthread

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// While one is alive SIGINT only asks to stop; one at a time
class Interrupt {
    private:
        std::stop_source _source;
        void (*_previous)(int) = nullptr;
        std::jthread _watcher; // last: stopped before the source is gone

    public:
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::stop_token token(void) const {return this->_source.get_token();};
        _nodiscard inline bool asked(void) const            {return this->_source.stop_requested();};

        // ---------- Constructor --------- //
        Interrupt(void);
        Interrupt(const xmesh::ui::Interrupt&) = delete;
        xmesh::ui::Interrupt& operator=(const xmesh::ui::Interrupt&) = delete;

        // ----------- Destructor --------- //
        ~Interrupt();
};

} // namespace end

#endif /* XMESH_INTERRUPT_H */
