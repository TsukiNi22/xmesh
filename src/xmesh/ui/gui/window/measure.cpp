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
##  @file measure.cpp

File Description:
##  Measure panel: lengths, area and volume of the points clicked on the model
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/measure.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/controls.hpp"
#include <QVBoxLayout>

_cold QWidget* xmesh::ui::MainWindow::measurePanel_(void)
{
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(this->tr_("measure.title"), body);
    QPushButton* undo = x::ui::make_button(this->tr_("measure.undo"), x::ui::ButtonKind::Ghost);
    QPushButton* whole = x::ui::make_button(this->tr_("measure.whole"));

    body->addWidget(x::ui::make_label(this->tr_("measure.hint"), x::ui::Role::Muted));
    this->_measuring = new QCheckBox(this->tr_("measure.start"));
    this->_heightNext = new QCheckBox(this->tr_("measure.height.pick"));
    this->_heightNext->setEnabled(false);
    body->addWidget(this->_measuring);
    body->addWidget(this->_heightNext);
    this->_measured = x::ui::make_label("", x::ui::Role::Body);
    this->_measured->setTextInteractionFlags(Qt::TextSelectableByMouse);
    body->addWidget(this->_measured);
    body->addWidget(undo);
    body->addWidget(whole);

    // The points of a measure and those of a scale never mix
    QObject::connect(this->_measuring, &QCheckBox::toggled, this, [this](const bool on) {
        this->_heightNext->setEnabled(on);
        this->_heightNext->setChecked(false);
        this->_points.clear();
        this->marks_();
    });
    QObject::connect(undo, &QPushButton::clicked, this, [this]() {
        if (!this->_measuring->isChecked() || this->_points.empty()) return;
        if (this->_heightPoint) this->_heightPoint.reset();
        else this->_points.pop_back();
        this->marks_();
    });
    QObject::connect(whole, &QPushButton::clicked, this, [this]() {this->measureModel_();});
    return card;
}

/* What the picked points measure, written again at each change */
void xmesh::ui::MainWindow::measurePoints_(void)
{
    if (this->_points.empty()) this->_heightPoint.reset();
    this->_measured->clear();
    if (!this->_measuring->isChecked() || this->_points.size() < 2 || !this->_project) return;

    this->guard_([this]() {
        const bool scaled = this->_project->estimate().source != xmesh::scale::Source::None;
        const std::optional<xmesh::geometry::Vec3> height = this->_points.size() >= 3 ? this->_heightPoint : std::nullopt;
        const xmesh::mesh::Measure measure = xmesh::mesh::measure(this->_points, height);

        this->showFigures_(xmesh::mesh::measure_lines(measure, scaled), scaled);
    });
}

void xmesh::ui::MainWindow::measureModel_(void)
{
    if (!this->_project || !this->_view->mesh()) return;

    this->guard_([this]() {
        const bool scaled = this->_project->estimate().source != xmesh::scale::Source::None;
        const xmesh::mesh::Figures figures = xmesh::mesh::figures(*this->_view->mesh());

        this->showFigures_(xmesh::mesh::figure_lines(figures, scaled), scaled);
        if (!figures.volume) this->_measured->setText(this->_measured->text() + '\n' + this->tr_("measure.open"));
    });
}

void xmesh::ui::MainWindow::showFigures_(const std::vector<xmesh::mesh::Line>& lines, const bool scaled)
{
    QStringList text;

    for (const auto &[name, value]: lines) {
        const std::string key = "figure." + name;

        text << this->tr_(key.c_str()) + ": " + QString::fromStdString(value);
    }
    if (!scaled) text << this->tr_("facts.unscaled");
    this->_measured->setText(text.join('\n'));
}
