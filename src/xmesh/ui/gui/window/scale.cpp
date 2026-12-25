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
##  @file scale.cpp

File Description:
##  Scale panel: points clicked on the model, or a printed marker
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/controls.hpp"
#include "x/app/paths/files.hpp"
#include <QFileDialog>
#include <QToolButton>
#include <QVBoxLayout>
#include <format>

// A page of the stack: the hint of a method, its own widgets are added under
static QWidget* method_page(const QString& hint, QVBoxLayout*& body)
{
    QWidget* page = new QWidget();

    body = new QVBoxLayout(page);
    body->setContentsMargins(0, 0, 0, 0);
    body->addWidget(x::ui::make_label(hint, x::ui::Role::Muted));
    return page;
}

_cold QWidget* xmesh::ui::MainWindow::scalePanel_(void)
{
    QVBoxLayout* body = nullptr;
    QVBoxLayout* page = nullptr;
    QFrame* card = x::ui::make_panel(this->tr_("scale.title"), body);
    const x::ui::Choices methods = {{"distance", this->tr_("scale.distance")},
        {"reference", this->tr_("scale.reference")}, {"marker", this->tr_("scale.marker")}};

    QWidget* choices = x::ui::make_segmented(methods, this->_method, [this](const QString& id) {
        this->_method = id;
        this->_measuring->setChecked(false);
        this->_points.clear();
        this->_methods->setCurrentIndex(id == "distance" ? 0 : id == "reference" ? 1 : 2);
        this->marks_();
    });

    body->addWidget(choices);
    // Without OpenCV no marker is read: the method is greyed, with the reason
    if (!xmesh::vision::available()) {
        QToolButton* marker = choices->findChild<QToolButton*>("marker");

        if (marker != nullptr) {
            marker->setEnabled(false);
            marker->setToolTip(this->tr_("scale.marker.missing"));
        }
        body->addWidget(x::ui::make_label(this->tr_("scale.marker.missing"), x::ui::Role::Muted));
    }
    this->_methods = new QStackedWidget();

    this->_methods->addWidget(method_page(this->tr_("scale.distance.hint"), page));
    this->_length = new QDoubleSpinBox();
    this->_length->setRange(0.1, 100000);
    this->_length->setValue(10);
    this->_length->setSuffix(" cm");
    this->_length->setAccessibleName(this->tr_("scale.distance"));
    page->addWidget(this->_length);
    page->addStretch();

    this->_methods->addWidget(method_page(this->tr_("scale.reference.hint"), page));
    page->addWidget(x::ui::make_segmented({{"card", this->tr_("scale.card")}, {"a4", "A4"}}, this->_reference,
        [this](const QString& id) {this->_reference = id;}));
    page->addStretch();

    this->_methods->addWidget(method_page(this->tr_("scale.marker.hint"), page));
    this->_marker = new QDoubleSpinBox();
    this->_marker->setRange(5, 2000);
    this->_marker->setValue(100);
    this->_marker->setSuffix(" mm");
    this->_marker->setAccessibleName(this->tr_("scale.marker"));
    page->addWidget(this->_marker);
    if (xmesh::vision::available()) {
        QPushButton* sheet = x::ui::make_button(this->tr_("scale.save"));

        QObject::connect(sheet, &QPushButton::clicked, this, [this]() {this->markerSheet_();});
        page->addWidget(sheet);
    }
    page->addStretch();

    this->_methods->setCurrentIndex(this->_method == "distance" ? 0 : this->_method == "reference" ? 1 : 2);
    body->addWidget(this->_methods);

    this->_count = x::ui::make_label("", x::ui::Role::Muted);
    body->addWidget(this->_count);

    QPushButton* clear = x::ui::make_button(this->tr_("scale.clear"), x::ui::ButtonKind::Ghost);
    QPushButton* apply = x::ui::make_button(this->tr_("scale.apply"));

    QObject::connect(clear, &QPushButton::clicked, this, [this]() {
        this->_points.clear();
        this->marks_();
    });
    QObject::connect(apply, &QPushButton::clicked, this, [this]() {this->apply_();});
    body->addWidget(clear);
    body->addWidget(apply);
    return card;
}

void xmesh::ui::MainWindow::picked_(const xmesh::geometry::Vec3& point)
{
    const std::size_t wanted = this->_method == "distance" ? 2 : this->_method == "reference" ? 4 : 0;

    if (this->_measuring->isChecked()) {
        if (!this->_measure->isEnabled()) return;
        if (this->_heightNext->isChecked() && this->_points.size() >= 3) this->_heightPoint = point;
        else this->_points.push_back(point);
        this->_heightNext->setChecked(false);
        this->marks_();
        return;
    }
    if (wanted == 0 || !this->_scale->isEnabled()) return;
    if (this->_points.size() >= wanted) this->_points.clear(); // one too many: a new measure starts
    this->_points.push_back(point);
    this->marks_();
}

void xmesh::ui::MainWindow::marks_(void)
{
    const std::string count = std::to_string(this->_points.size());

    this->_count->setText(QString::fromStdString(this->_texts.get("scale.points", {{"n", count}})));
    this->measurePoints_();
    if (this->_points.empty()) {
        this->_view->setMarks({}, false);
        return;
    }

    xmesh::ui::Mark mark = {this->_points, ""};

    if (this->_measuring->isChecked()) {
        std::vector<xmesh::ui::Mark> marks;

        if (mark.points.size() >= 3) mark.points.push_back(this->_points.front()); // the outline of the area
        marks.push_back(std::move(mark));
        if (this->_heightPoint) marks.push_back({{*this->_heightPoint}, ""});
        this->_view->setMarks(std::move(marks), false);
        return;
    }

    // What the model says now, to compare with the real distance
    if (this->_method == "distance" && this->_points.size() == 2 && this->_project
        && this->_project->estimate().source != xmesh::scale::Source::None)
        mark.label = std::format("{:.1f} cm", (this->_points[1] - this->_points[0]).length() * 100);
    this->_view->setMarks({mark}, this->_method == "reference");
}

void xmesh::ui::MainWindow::apply_(void)
{
    if (!this->_project) return;

    // Reading the photos takes about a second each: a job, with its progress and its cancel
    if (this->_method == "marker") {
        if (this->_job) return this->say_(this->tr_("job.busy"), x::ui::Tone::Warn);
        this->guard_([this]() {
            this->start_(this->_project->name(), xmesh::project::make_marker_job(this->_project->folder(), this->_marker->value()),
                [this]() {this->say_(this->tr_("scale.done"));});
        });
        return;
    }

    this->guard_([this]() {
        if (this->_method == "distance") {
            if (this->_points.size() != 2) return;

            const xmesh::scale::Segment segment = {this->_points[0], this->_points[1], this->_length->value() / 100};

            (void)this->_project->rescale({&segment, 1}, xmesh::scale::Source::Distance);
        } else {
            if (this->_points.size() != 4) return;

            const std::vector<xmesh::scale::Segment> segments = xmesh::scale::reference_segments(this->_points,
                xmesh::scale::reference_named(this->_reference.toStdString()));

            (void)this->_project->rescale(segments, xmesh::scale::Source::Reference);
        }
        this->_points.clear();
        this->show_(false); // the model changed size: framed again
        this->marks_();
        this->say_(this->tr_("scale.done"));
    });
}

void xmesh::ui::MainWindow::markerSheet_(void)
{
    const QString file = QFileDialog::getSaveFileName(this, this->tr_("scale.save"), "marker.svg", "SVG (*.svg)");

    if (file.isEmpty()) return;
    // The dialog has asked before an overwrite
    this->guard_([this, &file]() {
        x::app::write_file(file.toStdString(), xmesh::vision::marker_svg(0, this->_marker->value()), x::app::Access::Shared);
        this->say_(this->tr_("scale.saved"));
    });
}
