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
##  @file Project.hpp

File Description:
##  A project: the folder of one scan (capture, work of the engines, model, scale)
\**************************************************************/

#ifndef XMESH_PROJECT_H
    #define XMESH_PROJECT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "x/app/settings/Document.hpp" // x::app::Document
    #include "../capture/Capture.hpp"      // xmesh::capture::Capture
    #include "../geometry/Vector.hpp"      // xmesh::geometry::Similarity
    #include "../recon/Engine.hpp"         // xmesh::recon::Workspace
    #include "../export/splat.hpp"         // xmesh::io::Splat
    #include "../scale/scale.hpp"          // xmesh::scale::Estimate, Segment
    #include "../mesh/Mesh.hpp"            // xmesh::mesh::Mesh
    #include <string_view>                 // std::string_view
    #include <filesystem>                  // std::filesystem::path
    #include <string>                      // std::string
    #include <vector>                      // std::vector
    #include <span>                        // std::span

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * The model is kept as the engines gave it (model/model.obj): orientation, scale and the other
 * edits are stored beside and applied on load, so nothing is lost by changing them
*/
class Project {
    private:
        std::filesystem::path _folder;
        x::app::Document _document; // project.json
    public:
        // ---------- Pre-Function -------- //
        /* files */
        _nodiscard xmesh::recon::Workspace workspace(void) const;
        /* scale */
        _nodiscard xmesh::geometry::Similarity transform(void) const; // model to what is shown and exported
        _nodiscard xmesh::scale::Estimate estimate(void) const;
        void setTransform(const xmesh::geometry::Similarity& transform, const xmesh::scale::Estimate& estimate);
        void setFactor(const double factor, const xmesh::scale::Estimate& estimate); // the orientation is kept
        // Distances measured on the shown model. Throws InvalidArgument: no usable segment
        xmesh::scale::Estimate rescale(std::span<const xmesh::scale::Segment> segments, const xmesh::scale::Source source);
        /* model */
        _nodiscard xmesh::mesh::Mesh loadModel(void) const; // edited if it was, transformed. Throws Read: not built yet
        void saveModel(const xmesh::mesh::Mesh& mesh) const; // as the engines gave it, not transformed: the edits are dropped
        // The shown model after an edit, kept beside the one of the engines
        void saveEdited(const xmesh::mesh::Mesh& mesh) const;
        /* splats */
        // Placed as the model is (the edits of the mesh do not apply). Throws Read: not trained yet
        _nodiscard std::vector<xmesh::io::Splat> loadSplats(void) const;
        // ------------ Function ---------- //
        /* files */
        _nodiscard inline xmesh::capture::Capture capture(void) const {return xmesh::capture::load_capture(this->captureFolder());}; // throws Read: no capture yet
        /* model */
        _nodiscard inline bool hasModel(void) const {return std::filesystem::is_regular_file(this->modelFile());};
        _nodiscard inline bool edited(void) const   {return std::filesystem::is_regular_file(this->editedFile());};
        inline void revert(void) const              {(void)std::filesystem::remove_all(this->editedFile().parent_path());}; // back to the model of the engines
        /* splats */
        _nodiscard inline bool hasSplats(void) const {return std::filesystem::is_regular_file(this->splatFile());};
        /* getter */
        _nodiscard inline const std::filesystem::path& folder(void) const   {return this->_folder;};
        _nodiscard inline std::string name(void) const                      {return this->_folder.filename().string();};
        _nodiscard inline std::filesystem::path captureFolder(void) const   {return this->_folder / "capture";};
        _nodiscard inline std::filesystem::path workFolder(void) const      {return this->_folder / "work";};
        _nodiscard inline std::filesystem::path compareFolder(void) const   {return this->_folder / "compare";};
        _nodiscard inline std::filesystem::path modelFile(void) const       {return this->_folder / "model" / "model.obj";};
        _nodiscard inline std::filesystem::path editedFile(void) const      {return this->_folder / "edited" / "model.obj";};
        _nodiscard inline std::filesystem::path splatFile(void) const       {return this->_folder / "model" / "splat.ply";};
        _nodiscard inline std::filesystem::path logFile(void) const         {return this->_folder / "build.log";};
        _nodiscard inline std::filesystem::path checkpointFile(void) const  {return this->_folder / "checkpoint.json";};
        _nodiscard inline std::filesystem::path splatCheckpoint(void) const {return this->_folder / "splat.json";};
        _nodiscard inline x::app::Document& document(void)                  {return this->_document;};
        // ---------- Constructor --------- //
        // Throws Read: no project in the folder. Throws Parser: damaged project.json
        explicit Project(const std::filesystem::path& folder);
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Letters, digits, '-', '_' and '.', not starting with a '.', 64 characters at most
_nodiscard bool valid_name(std::string_view name);
// Throws InvalidArgument: bad name or already used
_nodiscard xmesh::project::Project create_project(const std::filesystem::path& root, const std::string& name, const xmesh::capture::Mode mode);
// A new project from a .xcap. Throws InvalidArgument: bad name or already used. Throws Codec, Read: bad capture
_nodiscard xmesh::project::Project import_project(const std::filesystem::path& root, const std::string& name,
    const std::filesystem::path& archive);
// `wanted`, or `wanted`-2, -3... when used ("scan" when it is not a valid name)
_nodiscard std::string free_name(const std::filesystem::path& root, const std::string& wanted);
_nodiscard std::string timestamp(void); // local time, "2026-12-23 14:05:00"
// A name of `root` or the path of a project folder
_nodiscard xmesh::project::Project open_project(const std::filesystem::path& root, const std::string& name);
_nodiscard std::vector<std::string> list_projects(const std::filesystem::path& root); // sorted
// Deletes the whole folder: the caller has asked. Throws Read: not a project
void remove_project(const std::filesystem::path& root, const std::string& name);

} // namespace end

#endif /* XMESH_PROJECT_H */
