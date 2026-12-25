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
##  @file Engine.hpp

File Description:
##  The one interface of the reconstruction engines: an engine only plans the programs to run
\**************************************************************/

#ifndef XMESH_ENGINE_H
    #define XMESH_ENGINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <functional>       // std::function
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <map>              // std::map

namespace xmesh::recon { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Role {
    Poses,   // cameras and undistorted images
    Surface, // mesh from the result of a Poses engine
    Full,    // mesh from the images, with its own cameras
    Splat,   // Gaussian splats from the result of a Poses engine
};

enum class Quality {
    Preview,
    Normal,
    High,
};

//----------------------------------------------------------------//
/* STRUCT */
// One program to run. The plan is data: the pipeline runs it, the tests read it
struct Step {
    std::string name; // unique in a plan: the resume of a job goes by it
    std::string program;
    std::vector<std::string> arguments;
    std::filesystem::path output; // must exist once done, "" = not checked
    std::vector<std::filesystem::path> folders; // made before the program runs
    std::function<void(void)> finish; // run after the program, before the check of the output
};

struct Options {
    xmesh::recon::Quality quality = xmesh::recon::Quality::Normal;
    std::size_t maxImageSize = 0; // longest side of the dense images, 0 = of the quality
    bool gpu = true;
    bool sequential = false; // frames of a video: matched with their neighbours
    bool masks = false; // a mask per image in the masks folder
    bool singleCamera = true; // every image taken with the same lens and zoom
    std::size_t splatSteps = 30000;
};

struct Workspace {
    std::filesystem::path images;
    std::filesystem::path masks;
    std::filesystem::path work; // everything the engines write
    std::filesystem::path painted = {}; // photos with the background black for the dense steps, empty: none

    _nodiscard inline std::filesystem::path sparse(void) const {return this->work / "sparse";};
    _nodiscard inline std::filesystem::path dense(void) const  {return this->work / "dense";};
    _nodiscard inline std::filesystem::path text(void) const   {return this->work / "text";}; // cameras of the undistorted images
    _nodiscard inline std::filesystem::path mvs(void) const    {return this->work / "mvs";};
    _nodiscard inline std::filesystem::path splat(void) const  {return this->work / "splat";};
};

// What is installed on the computer
struct Toolbox {
    std::map<std::string, std::string> programs; // <name, path>, absent = looked up in PATH
    bool renamedOptions = true; // COLMAP 3.13 or later: FeatureExtraction.* instead of SiftExtraction.*
    // Of brush: {dataset}, {folder}, {steps}. It must leave {folder}/splat.ply. Older releases name the step count --total-steps
    std::vector<std::string> splatArguments = {"{dataset}", "--total-train-iters", "{steps}", "--export-every", "{steps}",
        "--export-path", "{folder}", "--export-name", "splat.ply"};

    _nodiscard inline std::string program(const std::string& name) const {return this->programs.contains(name) ? this->programs.at(name) : name;};
};

//----------------------------------------------------------------//
/* CLASS */
class IEngine {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::string_view name(void) const = 0;
        _nodiscard virtual xmesh::recon::Role role(void) const = 0;
        _nodiscard virtual std::vector<std::string> programs(void) const = 0; // names looked up by the doctor
        _nodiscard virtual std::vector<xmesh::recon::Step> plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const = 0;
        _nodiscard virtual std::filesystem::path result(const xmesh::recon::Workspace& space) const = 0;

        // ----------- Destructor --------- //
        virtual ~IEngine() = default;
};

} // namespace end

#endif /* XMESH_ENGINE_H */
