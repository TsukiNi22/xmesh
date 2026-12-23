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
##  @file errors.hpp

File Description:
##  Code of the exception thrown by a call
\**************************************************************/

#ifndef TESTS_ERRORS_H
    #define TESTS_ERRORS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #define _Exception
    #include <utils/utils.hpp>  // utils::exception::* (IException, InternalCode)
    #include <functional>       // std::function
    #include <optional>         // std::optional

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// nullopt: nothing was thrown
inline std::optional<utils::exception::InternalCode> code_of(const std::function<void(void)>& call)
{
    try {
        call();
    } catch (const utils::exception::IException& e) {
        return e.getCode();
    }
    return std::nullopt;
}

} // namespace end

#endif /* TESTS_ERRORS_H */
