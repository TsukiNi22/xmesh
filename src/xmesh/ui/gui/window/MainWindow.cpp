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
##  @file MainWindow.cpp

File Description:
##  Layout of the window, list of the projects and facts of the open one
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/summary.hpp"
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/export/splat.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/keyboard.hpp"
#include "x/ui/widgets/controls.hpp"
#include "xmesh/ui/gui/texts.hpp"
#include "x/design/shortcuts.hpp"
#include <QGuiApplication>
#include <QSignalBlocker>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScopeGuard>
#include <QDialog>
#include <cmath>

xmesh::ui::MainWindow::MainWindow(xmesh::project::Context& context, const std::string& project)
: _context{context}, _texts{x::design::resolve_language(context.settings.language)}
{
    xmesh::ui::add_texts(this->_texts);
    this->setWindowTitle("xmesh");
    this->resize(1200, 760);
    this->_timer.setInterval(300);
    QObject::connect(&this->_timer, &QTimer::timeout, this, [this]() {this->poll_();});

    x::ui::add_shortcut(this, "new", [this]() {this->create_();});
    x::ui::add_shortcut(this, "refresh", [this]() {this->refresh_();});
    x::ui::add_shortcut(this, "quit", [this]() {(void)this->close();});
    x::ui::add_shortcut(this, "help", [this]() {
        std::vector<x::design::Shortcut> shortcuts;

        for (const char* id: {"new", "refresh", "help", "quit"}) {
            const x::design::Shortcut* shortcut = x::design::find_shortcut(id);

            if (shortcut) shortcuts.push_back(*shortcut);
        }

        QDialog* dialog = x::ui::make_shortcuts_dialog(this->_texts, shortcuts, this);

        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->open();
    });

    this->layout_();
    this->refresh_();
    if (!project.empty()) this->select_(project);
}

_cold void xmesh::ui::MainWindow::layout_(void)
{
    QWidget* central = new QWidget(this);
    QVBoxLayout* column = new QVBoxLayout(central);
    QHBoxLayout* top = new QHBoxLayout();
    QHBoxLayout* row = new QHBoxLayout();

    this->_title = x::ui::make_label("xmesh", x::ui::Role::Title);
    top->addWidget(this->_title);
    top->addStretch();
    top->addWidget(x::ui::make_language_switch(this->_texts, [this](const x::design::Language language) {
        this->_texts.setLanguage(language);
        this->remember_([language](xmesh::project::Settings& settings) {settings.language = x::design::language_code(language);});
        // Later: the switch that called is one of the widgets made again
        QTimer::singleShot(0, this, [this]() {
            const std::string open = this->_project ? this->_project->name() : std::string{};

            this->_project.reset();
            this->layout_();
            this->refresh_();
            if (!open.empty()) this->select_(open);
        });
    }));
    top->addWidget(x::ui::make_theme_switch(this->_texts, [this](const x::design::Mode mode) {
        // The settings call "auto" what the design calls "system"
        const std::string theme = mode == x::design::Mode::Auto ? "auto" : std::string(x::design::mode_name(mode));

        this->remember_([&theme](xmesh::project::Settings& settings) {settings.theme = theme;});
        if (this->_view) this->_view->update();
    }));

    QVBoxLayout* side = new QVBoxLayout();

    this->_new = x::ui::make_button(this->tr_("project.new"), x::ui::ButtonKind::Normal);
    this->_list = new QListWidget();
    this->_list->setFixedWidth(220);
    this->_list->setAccessibleName(this->tr_("app.projects"));
    x::ui::decorate_view(this->_list);
    side->addWidget(x::ui::make_label(this->tr_("app.projects"), x::ui::Role::Subtitle));
    side->addWidget(this->_list);
    side->addWidget(this->_new);
    QObject::connect(this->_new, &QPushButton::clicked, this, [this]() {this->create_();});
    QObject::connect(this->_list, &QListWidget::currentTextChanged, this, [this](const QString& name) {
        if (!name.isEmpty()) this->select_(name.toStdString());
    });

    this->_view = new xmesh::ui::ModelView();
    this->_view->onPicked([this](const xmesh::geometry::Vec3& point) {this->picked_(point);});

    row->addLayout(side);
    row->addWidget(this->_view, 1);

    QWidget* side_panel = x::ui::scrolled(this->panel_());

    side_panel->setFixedWidth(340);
    row->addWidget(side_panel);
    column->addLayout(top);
    column->addLayout(row, 1);
    this->setCentralWidget(central); // the previous one is deleted
    this->state_();
}

_cold QWidget* xmesh::ui::MainWindow::panel_(void)
{
    QWidget* panel = new QWidget();
    QVBoxLayout* column = new QVBoxLayout(panel);
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(this->tr_("capture.title"), body);
    QVBoxLayout* buttons = nullptr;

    this->_facts = x::ui::make_label(this->tr_("app.pick"), x::ui::Role::Muted);
    this->_facts->setWordWrap(true);
    column->addWidget(this->_facts);

    this->_capture = new QWidget();
    buttons = new QVBoxLayout(this->_capture);
    buttons->setContentsMargins(0, 0, 0, 0);

    QPushButton* import = x::ui::make_button(this->tr_("capture.import"));
    QPushButton* record = x::ui::make_button(this->tr_("capture.record"));
    QPushButton* build = x::ui::make_button(this->tr_("build.start"), x::ui::ButtonKind::Primary);

    buttons->addWidget(import);
    buttons->addWidget(record);
    this->_background = x::ui::make_button(this->tr_("capture.background"));
    // The masks are cut with OpenCV: without it the button is greyed, with the reason
    if (!xmesh::vision::available()) {
        this->_background->setEnabled(false);
        this->_background->setToolTip(this->tr_("masks.missing"));
    }
    buttons->addWidget(this->_background);
    buttons->addWidget(build);
    this->_train = x::ui::make_button(this->tr_("splats.train"));
    this->_cloud = new QCheckBox(this->tr_("splats.show"));
    buttons->addWidget(this->_train);
    buttons->addWidget(this->_cloud);
    QObject::connect(this->_train, &QPushButton::clicked, this, [this]() {this->train_();});
    QObject::connect(this->_cloud, &QCheckBox::toggled, this, [this]() {this->show_(true);});
    QObject::connect(this->_background, &QPushButton::clicked, this, [this]() {this->background_();});
    QObject::connect(import, &QPushButton::clicked, this, [this]() {this->import_();});
    QObject::connect(record, &QPushButton::clicked, this, [this]() {this->record_();});
    QObject::connect(build, &QPushButton::clicked, this, [this]() {this->rebuild_();});
    body->addWidget(this->_capture);

    this->_recording = x::ui::make_label(this->tr_("capture.recording"), x::ui::Role::Body);
    x::ui::set_tone(this->_recording, x::ui::Tone::Danger);
    this->_step = x::ui::make_label("", x::ui::Role::Muted);
    this->_progress = new QProgressBar();
    this->_cancel = x::ui::make_button(this->tr_("job.cancel"), x::ui::ButtonKind::Danger);
    QObject::connect(this->_cancel, &QPushButton::clicked, this, [this]() {
        if (this->_job) this->_job->cancel();
    });
    body->addWidget(this->_recording);
    body->addWidget(this->_progress);
    body->addWidget(this->_step);
    body->addWidget(this->_cancel);

    column->addWidget(card);
    this->_scale = this->scalePanel_();
    column->addWidget(this->_scale);
    this->_measure = this->measurePanel_();
    column->addWidget(this->_measure);
    this->_edit = this->editPanel_();
    column->addWidget(this->_edit);
    this->_compare = this->comparePanel_();
    column->addWidget(this->_compare);
    this->_exportPanel = this->exportPanel_();
    column->addWidget(this->_exportPanel);
    this->_delete = x::ui::make_button(this->tr_("project.delete"), x::ui::ButtonKind::Danger);
    QObject::connect(this->_delete, &QPushButton::clicked, this, [this]() {this->remove_();});
    column->addWidget(this->_delete);
    column->addStretch();
    return panel;
}

void xmesh::ui::MainWindow::refresh_(void)
{
    this->guard_([this]() {
        const QSignalBlocker blocker(this->_list);
        const std::string open = this->_project ? this->_project->name() : std::string{};

        this->_list->clear();
        for (const std::string& name: xmesh::project::list_projects(this->_context.root())) {
            this->_list->addItem(QString::fromStdString(name));
            if (name == open) this->_list->setCurrentRow(this->_list->count() - 1);
        }
    });
}

void xmesh::ui::MainWindow::select_(const std::string& name)
{
    this->guard_([this, &name]() {
        this->_points.clear();
        this->_project.emplace(xmesh::project::open_project(this->_context.root(), name));

        const QSignalBlocker blocker(this->_list);
        const QList<QListWidgetItem*> items = this->_list->findItems(QString::fromStdString(this->_project->name()), Qt::MatchExactly);

        if (!items.isEmpty()) this->_list->setCurrentItem(items.first());
        this->show_(false);
    });
}

/* The facts and the model of the open project, read again from its folder */
void xmesh::ui::MainWindow::show_(const bool keep_camera)
{
    this->_built = false;
    this->_edited = false;
    this->_turntable = false;
    this->_view->setMesh(std::nullopt);
    this->_points.clear(); // picked on the model that was shown
    this->marks_();
    this->_sides->setVisible(false);
    this->_differences->setVisible(false);
    this->_title->setText("xmesh");
    this->_facts->setText(this->tr_("app.pick"));
    this->state_();
    if (!this->_project) return;

    this->guard_([this, keep_camera]() {
        xmesh::project::Summary summary = xmesh::project::summarize(*this->_project, false);
        const std::string photos = std::to_string(summary.photos);
        QStringList lines = {QString::fromStdString(this->_texts.get("facts.photos", {{"n", photos}}))};

        this->_title->setText(QString::fromStdString(summary.name));
        this->_built = summary.built;
        this->_edited = summary.edited;
        this->_turntable = summary.mode == "turntable";
        this->_splats = summary.splats;
        if (summary.built) {
            QGuiApplication::setOverrideCursor(Qt::WaitCursor);

            const QScopeGuard restore([]() {QGuiApplication::restoreOverrideCursor();});
            const xmesh::mesh::Mesh mesh = this->_project->loadModel();
            const std::string vertices = std::to_string(mesh.positions.size());
            const std::string triangles = std::to_string(mesh.triangles.size());

            summary.size = xmesh::mesh::bounds(mesh).size();
            lines << QString::fromStdString(this->_texts.get("facts.model", {{"v", vertices}, {"t", triangles}}));
            if (summary.scaled()) lines << QString::fromStdString(xmesh::project::size_text(summary));
            if (summary.splats) lines << this->tr_("facts.splats");
            if (this->showDifferences_(keep_camera)) {/* The colored scan is shown */}
            else if (summary.splats && this->_cloud->isChecked())
                this->_view->setMesh(xmesh::io::splat_points(this->_project->loadSplats(), summary.scaled()), keep_camera);
            else this->_view->setMesh(mesh, keep_camera);
        } else {
            lines << this->tr_("facts.nomodel");
        }

        if (summary.scaled()) {
            const std::string source = "source." + std::string(xmesh::scale::source_name(summary.estimate.source));
            const std::string measures = std::to_string(summary.estimate.measures);
            const std::string gap = std::to_string(std::llround(summary.estimate.residual * 1000));

            lines << QString::fromStdString(this->_texts.get(source));
            if (summary.estimate.measures > 1)
                lines << QString::fromStdString(this->_texts.get("facts.residual", {{"n", measures}, {"mm", gap}}));
        } else if (summary.built) {
            lines << this->tr_("facts.unscaled");
        }
        for (const std::string& warning: summary.estimate.warnings)
            lines << QString::fromStdString("warning: " + warning);
        if (summary.edited) lines << this->tr_("facts.edited");
        this->_facts->setText(lines.join('\n'));
    });
    this->state_();
}

void xmesh::ui::MainWindow::state_(void)
{
    const bool open = this->_project.has_value();
    const bool running = this->_job != nullptr;
    const bool here = open && running && this->_project->name() == this->_busy; // its files are being written

    this->_new->setEnabled(!running);
    this->_capture->setEnabled(open && !running);
    this->_scale->setEnabled(open && !here);
    this->_exportPanel->setEnabled(open && this->_built && !here);
    this->_measure->setEnabled(open && this->_built && !here);
    this->_edit->setEnabled(open && this->_built && !running); // one task at a time
    this->_compare->setEnabled(open && this->_built && !running);
    this->_revert->setVisible(open && this->_edited);
    this->_background->setVisible(open && this->_turntable);
    this->_train->setEnabled(open && this->_built && !running);
    this->_cloud->setVisible(open && this->_splats);
    this->_delete->setEnabled(open && !here);
    this->_progress->setVisible(running);
    this->_step->setVisible(running);
    this->_cancel->setVisible(running);
    this->_recording->setVisible(running && this->_job->status().name == "record");
}

void xmesh::ui::MainWindow::guard_(const std::function<void(void)>& action)
{
    try {
        action();
    } catch (const utils::exception::IException& e) {
        this->say_(QString::fromStdString(std::string(e.what()) + ": " + e.info()), x::ui::Tone::Danger);
    } catch (const std::exception& e) {
        this->say_(QString::fromStdString(e.what()), x::ui::Tone::Danger);
    }
}

void xmesh::ui::MainWindow::remember_(const std::function<void(xmesh::project::Settings&)>& change)
{
    this->guard_([this, &change]() {
        // Read again: the settings of the context carry the options of this run
        xmesh::project::Settings saved = xmesh::project::load_settings(this->_context.settingsFile());

        change(saved);
        change(this->_context.settings);
        xmesh::project::save_settings(saved, this->_context.settingsFile());
    });
}

void xmesh::ui::MainWindow::closeEvent(QCloseEvent* event)
{
    if (this->_job && !x::ui::confirm(this, this->_texts, "xmesh", this->tr_("job.close"), true)) {
        event->ignore();
        return;
    }
    this->_timer.stop();
    this->_job.reset(); // cancels and waits
    event->accept();
}
