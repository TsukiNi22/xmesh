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
##  @file TempDir.hpp

File Description:
##  Temporary directory removed at destruction, and files of the tests (portable)
\**************************************************************/

#ifndef TESTS_TEMPDIR_H
    #define TESTS_TEMPDIR_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include <filesystem>   // std::filesystem::path, std::filesystem::temp_directory_path
    #include <iterator>     // std::istreambuf_iterator
    #include <fstream>      // std::ifstream, std::ofstream
    #include <random>       // std::random_device
    #include <string>       // std::string, std::to_string

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* CLASS */

// A unique directory, removed with all it holds at destruction
class TempDir {
    private:
        std::filesystem::path _path;

    public:
        // ------------ Function ---------- //
        const std::filesystem::path& path(void) const                  {return this->_path;};
        std::filesystem::path operator/(const std::string& name) const {return this->_path / name;};

        // ---------- Constructor --------- //
        TempDir(void)
        {
            std::random_device random;

            do this->_path = std::filesystem::temp_directory_path() / ("xmesh-tests-" + std::to_string(random()));
            while (!std::filesystem::create_directory(this->_path));
        };
        TempDir(const tests::tools::TempDir&) = delete;
        tests::tools::TempDir& operator=(const tests::tools::TempDir&) = delete;

        // ----------- Destructor --------- //
        ~TempDir() {std::error_code error; std::filesystem::remove_all(this->_path, error);};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Write a file, its folders included
inline void put(const std::filesystem::path& file, const std::string& content)
{
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << content;
}

inline std::string content(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);

    return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

} // namespace end

#endif /* TESTS_TEMPDIR_H */
