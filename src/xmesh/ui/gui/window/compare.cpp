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
##  @file compare.cpp

File Description:
##  Floor plan export and comparison of two scans in the window
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/floorplan.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "xmesh/core/export/plan.hpp"
#include "x/ui/widgets/controls.hpp"
#include <QSignalBlocker>
#include <QFileDialog>
#include <QVBoxLayout>
#include <QFileInfo>
#include <format>

static QDoubleSpinBox* make_length(const double largest, const int decimals, const QString& suffix, const QString& automatic)
{
    QDoubleSpinBox* box = new QDoubleSpinBox();

    box->setRange(0, largest);
    box->setDecimals(decimals);
    box->setSuffix(suffix);
    box->setSpecialValueText(automatic); // shown at 0
    return box;
}

// How far one side of a comparison is from the other
static QString figures(const x::design::Texts& texts, const char* side, const xmesh::mesh::Deviation& deviation, const bool scaled)
{
    return QString::fromStdString(texts.get("compare.figures", {
        {"side", x::ui::translate(texts, side).toStdString()},
        {"n", std::format("{:.0f}", deviation.within * 100.0)},
        {"median", xmesh::mesh::length_text(deviation.median, scaled)},
        {"high", xmesh::mesh::length_text(deviation.high, scaled)},
        {"largest", xmesh::mesh::length_text(deviation.largest, scaled)},
    }));
}

_cold QWidget* xmesh::ui::MainWindow::comparePanel_(void)
{
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(this->tr_("plan.title"), body);
    QPushButton* plan = x::ui::make_button(this->tr_("plan.export"));
    QPushButton* compare = x::ui::make_button(this->tr_("compare.start"));

    this->_cut = make_length(20, 2, " m", this->tr_("value.auto"));
    this->_cut->setSingleStep(0.1);
    this->_cut->setAccessibleName(this->tr_("plan.cut"));
    this->_tolerance = make_length(1000, 0, " mm", this->tr_("value.auto"));
    this->_tolerance->setAccessibleName(this->tr_("compare.tolerance"));
    this->_sides = new QComboBox();
    this->_sides->addItems({this->tr_("compare.model"), this->tr_("compare.changed"), this->tr_("compare.missing")});
    this->_sides->setAccessibleName(this->tr_("compare.start"));
    this->_differences = x::ui::make_label("", x::ui::Role::Body);
    this->_differences->setWordWrap(true);
    this->_differences->setWordWrap(true);
    this->_differences->setTextInteractionFlags(Qt::TextSelectableByMouse);

    body->addWidget(x::ui::make_label(this->tr_("plan.cut"), x::ui::Role::Muted));
    body->addWidget(this->_cut);
    body->addWidget(plan);
    body->addWidget(x::ui::make_label(this->tr_("compare.tolerance"), x::ui::Role::Muted));
    body->addWidget(this->_tolerance);
    body->addWidget(compare);
    body->addWidget(this->_sides);
    body->addWidget(this->_differences);
    QObject::connect(plan, &QPushButton::clicked, this, [this]() {this->exportPlan_();});
    QObject::connect(compare, &QPushButton::clicked, this, [this]() {this->compare_();});
    QObject::connect(this->_sides, &QComboBox::currentIndexChanged, this, [this]() {this->show_(true);});
    this->_sides->setVisible(false);
    this->_differences->setVisible(false);
    return card;
}

void xmesh::ui::MainWindow::exportPlan_(void)
{
    if (!this->_project) return;

    QString filter;
    QString file = QFileDialog::getSaveFileName(this, this->tr_("plan.export"),
        QString::fromStdString(this->_project->name()), "SVG (*.svg);;PDF (*.pdf)",
        &filter, QFileDialog::DontConfirmOverwrite); // asked below, once the suffix is known

    if (file.isEmpty()) return;
    if (QFileInfo(file).suffix().isEmpty()) file += "." + filter.section(' ', 0, 0).toLower();

    this->guard_([this, &file]() {
        const std::filesystem::path target = file.toStdString();
        const std::optional<double> height = this->_cut->value() > 0 ? std::optional{this->_cut->value()} : std::nullopt;
        const bool exists = std::filesystem::exists(target);

        if (exists && !x::ui::confirm(this, this->_texts, this->tr_("plan.export"), this->tr_("export.replace"), true)) return;
        xmesh::io::save_plan(xmesh::mesh::floor_plan(this->_project->loadModel(), height), target, exists);
        this->say_(this->tr_("plan.done"));
    });
}

void xmesh::ui::MainWindow::compare_(void)
{
    if (!this->_project || this->_job) return;

    this->guard_([this]() {
        const std::optional<xmesh::project::Project> other = this->pickOther_(this->tr_("compare.start"), this->tr_("compare.pick"));

        if (!other) return;

        const std::optional<double> tolerance = this->_tolerance->value() > 0
            ? std::optional{this->_tolerance->value() / 1000.0} : std::nullopt;
        const std::shared_ptr<xmesh::project::Comparison> result = std::make_shared<xmesh::project::Comparison>();
        const std::string name = this->_project->name();

        this->start_(name, xmesh::project::make_compare_job(this->_project->folder(), other->folder(), tolerance, {}, result),
            [this, result, name]() {
                const QSignalBlocker blocker(this->_sides);

                this->_comparison = result;
                this->_compared = name;
                this->_sides->setCurrentIndex(1); // what is new, shown when the project is read again
                this->say_(this->tr_("compare.done"));
            });
    });
}

/* The figures of the last comparison of the open project. True: its colored scan is shown in place of the model */
bool xmesh::ui::MainWindow::showDifferences_(const bool keep_camera)
{
    if (!this->_comparison || !this->_project || this->_project->name() != this->_compared) return false;

    const xmesh::project::Comparison& comparison = *this->_comparison;
    QStringList lines = {
        QString::fromStdString(this->_texts.get("compare.fit", {
            {"gap", xmesh::mesh::length_text(comparison.rms, comparison.scaled)},
            {"n", std::format("{:.0f}", comparison.overlap * 100.0)},
            {"tolerance", xmesh::mesh::length_text(comparison.tolerance, comparison.scaled)},
        })),
        figures(this->_texts, "compare.changed", comparison.changed, comparison.scaled),
        figures(this->_texts, "compare.missing", comparison.missing, comparison.scaled),
    };

    if (comparison.sizeDifference) lines << QString::fromStdString(xmesh::project::size_difference_text(*comparison.sizeDifference));
    this->_differences->setText(lines.join('\n'));
    this->_differences->setVisible(true);
    this->_sides->setVisible(true);
    if (this->_sides->currentIndex() == 0) return false;

    const std::filesystem::path& file = this->_sides->currentIndex() == 1 ? comparison.changedFile : comparison.missingFile;

    this->_view->setMesh(xmesh::io::load_mesh(file), keep_camera);
    return true;
}
