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
##  @file tasks.cpp

File Description:
##  New project, import, recording and build: the long tasks of the window
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/capture/import.hpp"
#include "xmesh/core/capture/record.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/ui/gui/MainWindow.hpp"
#include "xmesh/core/project/job.hpp"
#include "xmesh/platform/camera.hpp"
#include "x/ui/widgets/controls.hpp"
#include <QStandardItemModel>
#include <QInputDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QComboBox>
#include <QLineEdit>
#include <array>

void xmesh::ui::MainWindow::create_(void)
{
    if (this->_job) return;

    bool accepted = false;
    const QString name = QInputDialog::getText(this, this->tr_("project.new"), this->tr_("project.name"),
        QLineEdit::Normal, {}, &accepted);

    if (!accepted || name.isEmpty()) return;

    const std::array modes = {xmesh::capture::Mode::Object, xmesh::capture::Mode::Place,
        xmesh::capture::Mode::Import, xmesh::capture::Mode::Turntable};
    const QStringList labels = {this->tr_("mode.object"), this->tr_("mode.place"),
        this->tr_("mode.import"), this->tr_("mode.turntable")};
    QInputDialog dialog(this);

    dialog.setWindowTitle(this->tr_("project.new"));
    dialog.setLabelText(this->tr_("project.mode"));
    dialog.setComboBoxItems(labels);
    dialog.setTextValue(labels.front());
    // Without OpenCV no masks are cut: the turntable (the last mode) is greyed, with the reason
    if (!xmesh::vision::available()) {
        const QComboBox* combo = dialog.findChild<QComboBox*>();
        const QStandardItemModel* items = combo == nullptr ? nullptr : qobject_cast<const QStandardItemModel*>(combo->model());

        if (items != nullptr) items->item(static_cast<int>(labels.size()) - 1)->setEnabled(false);
        dialog.setLabelText(this->tr_("project.mode") + "\n" + this->tr_("masks.missing"));
    }
    if (dialog.exec() != QDialog::Accepted) return;

    const QString mode = dialog.textValue();

    this->guard_([&]() {
        const xmesh::project::Project created = xmesh::project::create_project(this->_context.root(), name.toStdString(),
            modes[static_cast<std::size_t>(labels.indexOf(mode))]);

        this->refresh_();
        this->select_(created.name());
    });
}

void xmesh::ui::MainWindow::import_(void)
{
    if (!this->_project || this->_job) return;

    const QStringList files = QFileDialog::getOpenFileNames(this, this->tr_("capture.import"), {},
        this->tr_("capture.files") + " (*.jpg *.jpeg *.png *.mp4 *.mov *.mkv *.webm *.avi *.xcap)");

    this->importFiles_(files);
}

void xmesh::ui::MainWindow::importCapture_(const QString& file)
{
    bool accepted = false;
    const QString name = QInputDialog::getText(this, this->tr_("project.new"), this->tr_("project.name"),
        QLineEdit::Normal, QFileInfo(file).completeBaseName(), &accepted);

    if (!accepted || name.isEmpty()) return;

    this->guard_([this, &name, &file]() {
        const xmesh::project::Project imported = xmesh::project::import_project(this->_context.root(),
            name.toStdString(), file.toStdString());

        this->refresh_();
        this->select_(imported.name());
    });
}

void xmesh::ui::MainWindow::importFiles_(const QStringList& files)
{
    if (files.isEmpty()) return;
    if (this->_job) return this->say_(this->tr_("job.busy"), x::ui::Tone::Warn);
    // A capture file of a phone is a whole project of its own
    if (files.size() == 1 && files.front().endsWith(".xcap", Qt::CaseInsensitive)) return this->importCapture_(files.front());
    if (!this->_project) this->create_(); // photos dropped on an empty window
    if (!this->_project || this->_job) return;

    this->guard_([&]() {
        std::vector<std::filesystem::path> sources;

        for (const QString& file: files)
            sources.emplace_back(file.toStdString());

        const xmesh::capture::Capture capture = this->_project->capture();
        const std::shared_ptr<xmesh::capture::ImportReport> report = std::make_shared<xmesh::capture::ImportReport>();
        const std::string ffmpeg = this->_context.ffmpeg();
        x::app::JobWork work = [sources, capture, report, ffmpeg](x::app::JobControl& control) {
            xmesh::capture::VideoOptions video;

            video.ffmpeg = ffmpeg;
            video.stop = control.token();
            *report = xmesh::capture::import_media(sources, capture, video);
        };

        this->start_(this->_project->name(), xmesh::project::make_job("import", std::move(work)), [this, report]() {
            const std::string added = std::to_string(report->added);
            const std::string skipped = std::to_string(report->skipped.size());
            QString text = QString::fromStdString(this->_texts.get("capture.added", {{"n", added}}));

            if (!report->skipped.empty())
                text += ", " + QString::fromStdString(this->_texts.get("capture.skipped", {{"n", skipped}}));
            this->say_(text, report->skipped.empty() ? x::ui::Tone::Ok : x::ui::Tone::Warn);
        });
    });
}

void xmesh::ui::MainWindow::record_(void)
{
    if (!this->_project || this->_job) return;

    this->guard_([this]() {
        const std::vector<xmesh::platform::Camera> cameras = xmesh::platform::list_cameras(this->_context.ffmpeg());
        std::string device = this->_context.settings.cameraDevice;
        bool accepted = false;

        if (cameras.empty() && device.empty()) {
            this->say_(this->tr_("capture.nocamera"), x::ui::Tone::Warn);
            return;
        }
        if (device.empty()) {
            QStringList names;

            for (const xmesh::platform::Camera& camera: cameras)
                names << QString::fromStdString(camera.name + " (" + camera.device + ")");

            const QString name = QInputDialog::getItem(this, this->tr_("capture.record"), this->tr_("capture.camera"),
                names, 0, false, &accepted);

            if (!accepted) return;
            device = cameras[static_cast<std::size_t>(names.indexOf(name))].device;
        }

        const int count = QInputDialog::getInt(this, this->tr_("capture.record"), this->tr_("capture.count"), 40, 3, 1000, 1, &accepted);

        if (!accepted) return;

        const xmesh::capture::Capture capture = this->_project->capture();
        xmesh::capture::RecordOptions options;

        options.ffmpeg = this->_context.ffmpeg();
        options.input = xmesh::platform::camera_input(device);
        options.count = static_cast<std::size_t>(count);

        x::app::JobWork work = [capture, options](x::app::JobControl& control) {
            xmesh::capture::RecordOptions stoppable = options;

            stoppable.stop = control.token();
            (void)xmesh::capture::record(capture, stoppable, [&control, &options](const std::size_t taken) {
                control.progress(taken, options.count);
            });
        };

        this->start_(this->_project->name(), xmesh::project::make_job("record", std::move(work)), {});
    });
}

void xmesh::ui::MainWindow::rebuild_(void)
{
    if (!this->_project || this->_job) return;
    if (this->_built && !x::ui::confirm(this, this->_texts, this->tr_("build.start"), this->tr_("build.again"))) return;

    this->guard_([this]() {
        this->start_(this->_project->name(), xmesh::project::make_build_job(this->_project->folder(), this->_context.settings),
            [this]() {this->say_(this->tr_("build.done"));});
    });
}

void xmesh::ui::MainWindow::train_(void)
{
    if (!this->_project || this->_job) return;

    this->guard_([this]() {
        this->start_(this->_project->name(), xmesh::project::make_splat_job(this->_project->folder(), this->_context.settings),
            [this]() {this->say_(this->tr_("splats.done"));});
    });
}

void xmesh::ui::MainWindow::start_(const std::string& name, std::unique_ptr<x::app::Job> job, std::function<void(void)> finished)
{
    this->_comparison.reset(); // the task may change a model
    this->_job = std::move(job);
    this->_busy = name;
    this->_finished = std::move(finished);
    this->_progress->setRange(0, 0);
    this->_step->clear();
    this->_job->start();
    this->_timer.start();
    this->state_();
}

void xmesh::ui::MainWindow::poll_(void)
{
    if (!this->_job) return;

    const x::app::JobStatus status = this->_job->status();

    if (status.state == x::app::JobState::Waiting || status.state == x::app::JobState::Running) {
        if (status.total > 0) {
            this->_progress->setRange(0, 1000);
            this->_progress->setValue(static_cast<int>(status.done * 1000 / status.total));
        }
        this->_step->setText(QString::fromStdString(status.step));
        return;
    }

    const std::function<void(void)> finished = std::move(this->_finished);
    const std::string busy = this->_busy;

    this->_timer.stop();
    (void)this->_job->wait();
    this->_job.reset();
    this->_busy.clear();

    if (status.state == x::app::JobState::Failed) this->say_(QString::fromStdString(status.error), x::ui::Tone::Danger);
    else if (status.state == x::app::JobState::Cancelled) this->say_(this->tr_("job.cancelled"), x::ui::Tone::Warn);
    else if (finished) finished();

    // The project of the task may not be the one shown any more
    if (this->_project && this->_project->name() == busy) this->select_(busy);
    else this->state_();
}
