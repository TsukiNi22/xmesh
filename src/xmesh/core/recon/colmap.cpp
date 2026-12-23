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
##  @file colmap.cpp

File Description:
##  COLMAP: camera poses, and its own dense stereo (CUDA) as the backend without OpenMVS
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/engines.hpp"
#include <system_error>

namespace {

class ColmapPoses final: public xmesh::recon::IEngine {
    private:
        xmesh::recon::Toolbox _tools;
    public:
        // ------------ Function ---------- //
        _nodiscard inline std::string_view name(void) const override                                        {return "colmap";};
        _nodiscard inline xmesh::recon::Role role(void) const override                                      {return xmesh::recon::Role::Poses;};
        _nodiscard inline std::vector<std::string> programs(void) const override                            {return {"colmap"};};
        _nodiscard inline std::filesystem::path result(const xmesh::recon::Workspace& space) const override {return space.text();};
        _nodiscard std::vector<xmesh::recon::Step> plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const override;

        // ---------- Constructor --------- //
        explicit ColmapPoses(const xmesh::recon::Toolbox& tools): _tools{tools} { /* Nothing */ };
};

class ColmapDense final: public xmesh::recon::IEngine {
    private:
        xmesh::recon::Toolbox _tools;
    public:
        // ------------ Function ---------- //
        _nodiscard inline std::string_view name(void) const override                                        {return "colmap-dense";};
        _nodiscard inline xmesh::recon::Role role(void) const override                                      {return xmesh::recon::Role::Surface;};
        _nodiscard inline std::vector<std::string> programs(void) const override                            {return {"colmap"};};
        _nodiscard inline std::filesystem::path result(const xmesh::recon::Workspace& space) const override {return space.dense() / "meshed-poisson.ply";};
        _nodiscard std::vector<xmesh::recon::Step> plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const override;

        // ---------- Constructor --------- //
        explicit ColmapDense(const xmesh::recon::Toolbox& tools): _tools{tools} { /* Nothing */ };
};

} // namespace

_nodiscard std::vector<xmesh::recon::Step> ColmapPoses::plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const
{
    const std::string program = this->_tools.program("colmap");
    const std::string database = (space.work / "database.db").string();
    const std::string extraction = this->_tools.renamedOptions ? "FeatureExtraction" : "SiftExtraction";
    const std::string matching = this->_tools.renamedOptions ? "FeatureMatching" : "SiftMatching";
    const std::string gpu = options.gpu ? "1" : "0";
    const std::string size = std::to_string(xmesh::recon::image_size(options));
    const std::filesystem::path sparse = space.sparse();
    std::vector<std::string> features = {
        "feature_extractor", "--database_path", database, "--image_path", space.images.string(),
        "--ImageReader.single_camera", options.singleCamera ? "1" : "0", "--" + extraction + ".use_gpu", gpu,
    };

    if (options.masks) features.insert(features.end(), {"--ImageReader.mask_path", space.masks.string()});
    return {
        {"colmap-features", program, features, space.work / "database.db", {space.work}, {}},
        {"colmap-matching", program,
            {options.sequential ? "sequential_matcher" : "exhaustive_matcher", "--database_path", database, "--" + matching + ".use_gpu", gpu},
            {}, {}, {}},
        {"colmap-mapping", program,
            {"mapper", "--database_path", database, "--image_path", space.images.string(), "--output_path", sparse.string()},
            sparse / "0", {sparse}, [sparse](void) {xmesh::recon::keep_largest_model(sparse);}},
        {"colmap-undistort", program,
            {"image_undistorter", "--image_path", (space.painted.empty() ? space.images : space.painted).string(), "--input_path", (sparse / "0").string(),
             "--output_path", space.dense().string(), "--output_type", "COLMAP", "--max_image_size", size},
            space.dense() / "images", {space.dense()}, {}},
        {"colmap-text", program,
            {"model_converter", "--input_path", (space.dense() / "sparse").string(), "--output_path", space.text().string(), "--output_type", "TXT"},
            space.text() / "images.txt", {space.text()}, {}},
    };
}

_nodiscard std::vector<xmesh::recon::Step> ColmapDense::plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const
{
    const std::string program = this->_tools.program("colmap");
    const std::string dense = space.dense().string();
    const std::filesystem::path fused = space.dense() / "fused.ply";

    if (!options.gpu) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::GpuUnavailable, "the dense stereo of COLMAP needs CUDA, use OpenMVS");
    }
    return {
        {"colmap-stereo", program, {"patch_match_stereo", "--workspace_path", dense, "--PatchMatchStereo.geom_consistency", "true"}, {}, {}, {}},
        {"colmap-fusion", program, {"stereo_fusion", "--workspace_path", dense, "--output_path", fused.string()}, fused, {}, {}},
        {"colmap-mesh", program, {"poisson_mesher", "--input_path", fused.string(), "--output_path", this->result(space).string()},
            this->result(space), {}, {}},
    };
}

_nodiscard std::unique_ptr<xmesh::recon::IEngine> xmesh::recon::make_colmap_poses(const xmesh::recon::Toolbox& tools) // xstyle: ignore CPP-SINGLE-STATEMENT (the class is private to this file)
{
    return std::make_unique<ColmapPoses>(tools);
}

_nodiscard std::unique_ptr<xmesh::recon::IEngine> xmesh::recon::make_colmap_dense(const xmesh::recon::Toolbox& tools) // xstyle: ignore CPP-SINGLE-STATEMENT (the class is private to this file)
{
    return std::make_unique<ColmapDense>(tools);
}

void xmesh::recon::keep_largest_model(const std::filesystem::path& sparse)
{
    std::error_code error;
    std::filesystem::path largest;
    std::uintmax_t size = 0;

    // The size of images.bin grows with the registered images
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(sparse, error)) {
        const std::uintmax_t found = std::filesystem::file_size(entry.path() / "images.bin", error);

        if (!error && found > size) {
            size = found;
            largest = entry.path();
        }
    }
    if (largest.empty() || largest == sparse / "0") return;
    std::filesystem::rename(sparse / "0", sparse / "part", error);
    std::filesystem::rename(largest, sparse / "0", error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, sparse.string() + ": " + error.message());
    std::filesystem::rename(sparse / "part", largest, error);
}
