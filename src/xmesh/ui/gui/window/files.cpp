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
##  @file files.cpp

File Description:
##  Export of the model and removal of a project
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/export/splat.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/controls.hpp"
#include <QFileDialog>
#include <QVBoxLayout>
#include <QFileInfo>

_cold QWidget* xmesh::ui::MainWindow::exportPanel_(void)
{
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(this->tr_("export.title"), body);
    const x::ui::Choices units = {{"auto", this->tr_("export.auto")}, {"m", "m"}, {"cm", "cm"}, {"mm", "mm"}};
    QPushButton* button = x::ui::make_button(this->tr_("export.button"));

    if (!this->_context.settings.unit.empty()) this->_unit = QString::fromStdString(this->_context.settings.unit);
    body->addWidget(x::ui::make_label(this->tr_("export.unit"), x::ui::Role::Muted));
    body->addWidget(x::ui::make_segmented(units, this->_unit, [this](const QString& id) {this->_unit = id;}));
    body->addWidget(button);
    QObject::connect(button, &QPushButton::clicked, this, [this]() {this->save_();});
    return card;
}

void xmesh::ui::MainWindow::save_(void)
{
    if (!this->_project) return;

    QString filter;
    QString file = QFileDialog::getSaveFileName(this, this->tr_("export.button"),
        QString::fromStdString(this->_project->name()),
        "GLB (*.glb);;OBJ (*.obj);;PLY (*.ply);;STL (*.stl);;SPLAT (*.splat);;Splats PLY (*.ply)",
        &filter, QFileDialog::DontConfirmOverwrite); // asked below: an OBJ is several files

    if (file.isEmpty()) return;
    if (QFileInfo(file).suffix().isEmpty())
        file += filter.startsWith("Splats") ? QString(".ply") : "." + filter.section(' ', 0, 0).toLower();

    const bool splats = filter.startsWith("Splats") || QFileInfo(file).suffix() == "splat";

    this->guard_([this, &file, splats]() {
        const std::optional<xmesh::io::Unit> unit = this->_unit == "auto"
            ? std::nullopt : std::optional{xmesh::io::unit_named(this->_unit.toStdString())};
        const std::filesystem::path target = file.toStdString();

        if (splats) {
            const std::vector<xmesh::io::Splat> trained = this->_project->loadSplats();

            if (std::filesystem::exists(target)
                && !x::ui::confirm(this, this->_texts, this->tr_("export.button"), this->tr_("export.replace"), true)) return;
            xmesh::io::save_splats(trained, target, true);
            this->say_(QString::fromStdString(this->_texts.get("export.done", {{"n", "1"}})));
            return;
        }

        const xmesh::mesh::Mesh mesh = this->_project->loadModel();
        std::vector<std::filesystem::path> written;

        try {
            written = xmesh::io::save_mesh(mesh, target, unit);
        } catch (const utils::exception::IException& e) {
            if (e.getCode() != utils::exception::InternalCode::InvalidArgument || !std::filesystem::exists(target)) throw;
            if (!x::ui::confirm(this, this->_texts, this->tr_("export.button"), this->tr_("export.replace"), true)) return;
            written = xmesh::io::save_mesh(mesh, target, unit, true);
        }

        const std::string count = std::to_string(written.size());

        this->say_(QString::fromStdString(this->_texts.get("export.done", {{"n", count}})));
    });
}

void xmesh::ui::MainWindow::remove_(void)
{
    if (!this->_project) return;

    const std::string name = this->_project->name();

    if (!x::ui::confirm(this, this->_texts, this->tr_("project.delete"),
        QString::fromStdString(this->_texts.get("project.delete.ask", {{"name", name}})), true)) return;

    this->guard_([this, &name]() {
        xmesh::project::remove_project(this->_context.root(), name);
        this->_comparison.reset(); // the name may be taken again
        this->_project.reset();
        this->_points.clear();
        this->show_(false);
        this->refresh_();
    });
}
