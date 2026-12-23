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
##  @file edit.cpp

File Description:
##  Cleanup panel: the steps, the merge of a second pass and the photo without the object
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/masks.hpp"
#include "xmesh/core/project/edit.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/controls.hpp"
#include <QInputDialog>
#include <QFileDialog>
#include <QVBoxLayout>
#include <algorithm>

_cold QWidget* xmesh::ui::MainWindow::editPanel_(void)
{
    static constexpr std::array<const char*, 6> keys = {"edit.crop", "edit.floor", "edit.pieces", "edit.holes", "edit.smooth", "edit.solid"};

    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(this->tr_("edit.title"), body);

    for (std::size_t i = 0; i < keys.size(); ++i) {
        this->_steps[i] = new QCheckBox(this->tr_(keys[i]));
        body->addWidget(this->_steps[i]);
    }
    this->_faces = new QSpinBox();
    this->_faces->setRange(0, 10000000);
    this->_faces->setSingleStep(10000);
    this->_faces->setSpecialValueText(this->tr_("edit.faces.all")); // shown at 0
    this->_faces->setAccessibleName(this->tr_("edit.faces"));
    body->addWidget(x::ui::make_label(this->tr_("edit.faces"), x::ui::Role::Muted));
    body->addWidget(this->_faces);

    QPushButton* clean = x::ui::make_button(this->tr_("edit.clean"));
    QPushButton* merge = x::ui::make_button(this->tr_("edit.merge"));

    this->_revert = x::ui::make_button(this->tr_("edit.revert"), x::ui::ButtonKind::Ghost);
    QObject::connect(clean, &QPushButton::clicked, this, [this]() {this->clean_();});
    QObject::connect(merge, &QPushButton::clicked, this, [this]() {this->merge_();});
    QObject::connect(this->_revert, &QPushButton::clicked, this, [this]() {this->revert_();});
    body->addWidget(clean);
    body->addWidget(merge);
    body->addWidget(this->_revert);
    return card;
}

void xmesh::ui::MainWindow::clean_(void)
{
    if (!this->_project || this->_job) return;

    xmesh::project::CleanRequest request;

    request.floor = this->_steps[1]->isChecked();
    request.pieces = this->_steps[2]->isChecked();
    request.holes = this->_steps[3]->isChecked();
    request.smooth = this->_steps[4]->isChecked();
    request.solid = this->_steps[5]->isChecked();
    request.faces = static_cast<std::size_t>(this->_faces->value());

    // The box around the points picked on the model
    if (this->_steps[0]->isChecked()) {
        if (this->_points.size() < 2) {
            this->say_(this->tr_("edit.need"), x::ui::Tone::Warn);
            return;
        }

        xmesh::mesh::Bounds box = {this->_points.front(), this->_points.front()};

        for (const xmesh::geometry::Vec3& p: this->_points) {
            box.low = {std::min(box.low.x, p.x), std::min(box.low.y, p.y), std::min(box.low.z, p.z)};
            box.high = {std::max(box.high.x, p.x), std::max(box.high.y, p.y), std::max(box.high.z, p.z)};
        }
        request.crop = box;
    }
    if (request.empty()) {
        this->say_(this->tr_("edit.need"), x::ui::Tone::Warn);
        return;
    }
    this->guard_([this, &request]() {
        this->_points.clear();
        this->marks_();
        this->start_(this->_project->name(), xmesh::project::make_clean_job(this->_project->folder(), request),
            [this]() {this->say_(this->tr_("edit.done"));});
    });
}

_nodiscard std::optional<xmesh::project::Project> xmesh::ui::MainWindow::pickOther_(const QString& title, const QString& prompt)
{
    QStringList others;
    bool accepted = false;

    for (const std::string& name: xmesh::project::list_projects(this->_context.root())) {
        if (name != this->_project->name() && xmesh::project::open_project(this->_context.root(), name).hasModel())
            others << QString::fromStdString(name);
    }
    if (others.isEmpty()) {
        this->say_(this->tr_("pick.none"), x::ui::Tone::Warn);
        return std::nullopt;
    }

    const QString name = QInputDialog::getItem(this, title, prompt, others, 0, false, &accepted);

    if (!accepted) return std::nullopt;
    return xmesh::project::open_project(this->_context.root(), name.toStdString());
}

void xmesh::ui::MainWindow::merge_(void)
{
    if (!this->_project || this->_job) return;

    this->guard_([this]() {
        const std::optional<xmesh::project::Project> other = this->pickOther_(this->tr_("edit.merge"), this->tr_("edit.merge.pick"));

        if (!other) return;
        this->start_(this->_project->name(), xmesh::project::make_merge_job(this->_project->folder(), other->folder()),
            [this]() {this->say_(this->tr_("edit.merge.done"));});
    });
}

void xmesh::ui::MainWindow::revert_(void)
{
    if (!this->_project || this->_job) return;

    this->guard_([this]() {
        this->_comparison.reset(); // it was made on the model that is left
        this->_project->revert();
        this->_points.clear();
        this->show_(true);
    });
}

void xmesh::ui::MainWindow::background_(void)
{
    if (!this->_project || this->_job) return;

    const QString file = QFileDialog::getOpenFileName(this, this->tr_("capture.background"), {},
        this->tr_("capture.files") + " (*.jpg *.jpeg *.png)");

    if (file.isEmpty()) return;

    this->guard_([this, &file]() {
        const xmesh::capture::Capture capture = this->_project->capture();

        xmesh::capture::set_background(capture, file.toStdString());

        // Every mask made without this photo is made again
        x::app::JobWork work = [capture](x::app::JobControl& control) {
            (void)xmesh::capture::make_masks(capture, true, [&control](const std::size_t done, const std::size_t total) {
                control.progress(done, total, "masks");
            }, control.token());
        };

        this->start_(this->_project->name(), std::make_unique<x::app::Job>("masks", std::move(work)),
            [this]() {this->say_(this->tr_("capture.background.done"));});
    });
}
