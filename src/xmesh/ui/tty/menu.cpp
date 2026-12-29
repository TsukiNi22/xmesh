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
##  @file menu.cpp

File Description:
##  Numbered menu of the projects and of one project
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/summary.hpp"
#include "xmesh/core/project/compare.hpp"
#include "xmesh/core/mesh/floorplan.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/capture/import.hpp"
#include "xmesh/core/export/splat.hpp"
#include "xmesh/core/mesh/measure.hpp"
#include "xmesh/core/project/edit.hpp"
#include "xmesh/core/export/plan.hpp"
#include "xmesh/ui/tty/tty.hpp"
#include <iostream>
#include <charconv>
#include <optional>

// nullopt: end of the input
static std::optional<std::string> ask(const std::string& question)
{
    std::string answer;

    std::cout << question << "> " << std::flush;
    if (!std::getline(std::cin, answer)) return std::nullopt;
    return answer;
}

static void import_files(const xmesh::project::Context& context, const xmesh::project::Project& project)
{
    const std::optional<std::string> source = ask("photo, video or folder to import");

    if (!source || source->empty()) return;

    xmesh::capture::VideoOptions video;
    video.ffmpeg = context.ffmpeg();

    const xmesh::capture::ImportReport report = xmesh::capture::import_media({*source}, project.capture(), video);

    for (const std::string& skipped: report.skipped)
        std::cout << "skipped " << skipped << std::endl;
    std::cout << report.added << " photos added" << std::endl;
}

static void export_model(const xmesh::project::Context& context, const xmesh::project::Project& project)
{
    const std::optional<std::string> file = ask("file to write (.glb, .obj, .ply, .stl or .splat)");

    if (!file || file->empty()) return;

    if (std::filesystem::path(*file).extension() == ".splat") {
        xmesh::io::save_splats(project.loadSplats(), *file);
        std::cout << "wrote " << *file << std::endl;
        return;
    }

    std::optional<xmesh::io::Unit> unit;
    if (!context.settings.unit.empty()) unit = xmesh::io::unit_named(context.settings.unit);

    for (const std::filesystem::path& written: xmesh::io::save_mesh(project.loadModel(), *file, unit))
        std::cout << "wrote " << written.string() << std::endl;
}

static void clean_model(const xmesh::project::Project& project)
{
    const std::optional<std::string> letters = ask("steps: f floor, p pieces, h holes, s smooth, o solid [ph], u undo");

    if (!letters) return;
    if (*letters == "u") {
        project.revert();
        return;
    }

    xmesh::project::CleanRequest request;

    for (const char letter: letters->empty() ? std::string("ph") : *letters) {
        switch (letter) {
            case 'f': request.floor = true;  break;
            case 'p': request.pieces = true; break;
            case 'h': request.holes = true;  break;
            case 's': request.smooth = true; break;
            case 'o': request.solid = true;  break;
            default: std::cout << "no such step: " << letter << std::endl; return;
        }
    }

    const xmesh::project::CleanReport report = xmesh::project::clean(project, request);

    for (const std::string& note: report.notes)
        std::cout << note << std::endl;
    std::cout << report.before << " -> " << report.after << " triangles" << std::endl;
}

// Picked points need a view or their coordinates (xmesh measure --points): the whole model only here
static void measure_model(const xmesh::project::Project& project)
{
    const bool scaled = project.estimate().source != xmesh::scale::Source::None;
    const xmesh::mesh::Figures figures = xmesh::mesh::figures(project.loadModel());

    for (const auto &[name, value]: xmesh::mesh::figure_lines(figures, scaled))
        std::cout << name << ": " << value << std::endl;
    if (!figures.volume) std::cout << "volume: none, the model is open (l, then o closes it)" << std::endl;
    if (!scaled) std::cout << "the model is unscaled" << std::endl;
}

static void floor_plan(const xmesh::project::Project& project)
{
    const std::optional<std::string> file = ask("plan to write (.svg or .pdf)");

    if (!file || file->empty()) return;
    xmesh::io::save_plan(xmesh::mesh::floor_plan(project.loadModel()), *file);
    std::cout << "wrote " << *file << std::endl;
}

static void compare_scans(const xmesh::project::Context& context, const xmesh::project::Project& project)
{
    const std::optional<std::string> name = ask("project of the second scan");

    if (!name || name->empty()) return;

    const xmesh::project::Project other = xmesh::project::open_project(context.root(), *name);
    const xmesh::project::Comparison comparison = xmesh::project::compare(project, other);

    for (const auto &[line, text]: xmesh::project::comparison_lines(comparison))
        std::cout << line << ": " << text << std::endl;
    std::cout << "coloured copies in " << project.compareFolder().string() << std::endl;
}

// Returns when the project is left or deleted
static void project_menu(const xmesh::project::Context& context, const std::string& name)
{
    while (true) {
        const xmesh::project::Project project = xmesh::project::open_project(context.root(), name);

        std::cout << std::endl << xmesh::project::summary_text(xmesh::project::summarize(project, false))
            // Two lines: whole on a terminal of 80 columns
            << "i import   c capture     b build      g splats     l clean up   s show sizes" << std::endl
            << "m measure  p floor plan  o compare    e export     d delete     q back"
            << std::endl;

        const std::optional<std::string> choice = ask(name);

        if (!choice || *choice == "q") return;
        try {
            if (*choice == "i") import_files(context, project);
            else if (*choice == "c") (void)xmesh::ui::run_capture(context, project, "", 1.0, 40);
            else if (*choice == "b") (void)xmesh::ui::run_build(context, project, context.settings);
            else if (*choice == "g") (void)xmesh::ui::run_splats(context, project, context.settings);
            else if (*choice == "l") clean_model(project);
            else if (*choice == "s") std::cout << xmesh::project::summary_text(xmesh::project::summarize(project, true));
            else if (*choice == "m") measure_model(project);
            else if (*choice == "p") floor_plan(project);
            else if (*choice == "o") compare_scans(context, project);
            else if (*choice == "e") export_model(context, project);
            else if (*choice == "d") {
                if (ask("delete " + name + " and everything in it? [y/N]") != "y") continue;
                xmesh::project::remove_project(context.root(), name);
                return;
            } else if (!choice->empty()) std::cout << "no such choice: " << *choice << std::endl;
        } catch (const utils::exception::IException& e) {
            std::cerr << e.formated() << std::endl;
        } catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
}

int xmesh::ui::run_tty(xmesh::project::Context& context)
{
    while (true) {
        const std::vector<std::string> names = xmesh::project::list_projects(context.root());

        std::cout << std::endl << "projects in " << context.root().string() << std::endl;
        for (std::size_t i = 0; i < names.size(); ++i)
            std::cout << "  " << i + 1 << "  " << names[i] << std::endl;
        if (names.empty()) std::cout << "  none yet: n makes the first one" << std::endl;
        std::cout << (names.empty() ? "n new  q quit" : "number to open  n new  q quit") << std::endl;

        const std::optional<std::string> choice = ask("xmesh");
        std::size_t number = 0;

        if (!choice || *choice == "q") return OK;
        try {
            if (*choice == "n") {
                const std::optional<std::string> name = ask("name");

                if (!name || name->empty()) continue;
                (void)xmesh::project::create_project(context.root(), *name, xmesh::capture::Mode::Import);
                project_menu(context, *name);
            } else if (std::from_chars(choice->data(), choice->data() + choice->size(), number).ec == std::errc()
                    && number >= 1 && number <= names.size()) {
                project_menu(context, names[number - 1]);
            } else if (!choice->empty()) std::cout << "no such choice: " << *choice << std::endl;
        } catch (const utils::exception::IException& e) {
            std::cerr << e.formated() << std::endl;
        } catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
}
