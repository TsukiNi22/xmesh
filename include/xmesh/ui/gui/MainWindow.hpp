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
##  @file MainWindow.hpp

File Description:
##  Window of xmesh: projects, 3D view, photos, scale and export
\**************************************************************/

#ifndef XMESH_MAINWINDOW_H
    #define XMESH_MAINWINDOW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _cold
    #include "../../core/project/compare.hpp" // xmesh::project::Comparison
    #include "../../core/project/Context.hpp" // xmesh::project::Context
    #include "../../core/project/Project.hpp" // xmesh::project::Project
    #include "../../core/mesh/measure.hpp"    // xmesh::mesh::Line
    #include "x/ui/widgets/controls.hpp"      // x::ui::show_toast
    #include "x/ui/widgets/basics.hpp"        // x::ui::Tone, x::design::Texts
    #include "x/app/job/Job.hpp"              // x::app::Job
    #include "ModelView.hpp"                  // xmesh::ui::ModelView
    #include <QStackedWidget>                 // QStackedWidget
    #include <QDoubleSpinBox>                 // QDoubleSpinBox
    #include <QProgressBar>                   // QProgressBar
    #include <QPushButton>                    // QPushButton
    #include <QListWidget>                    // QListWidget
    #include <QMainWindow>                    // QMainWindow
    #include <functional>                     // std::function
    #include <QCheckBox>                      // QCheckBox
    #include <QComboBox>                      // QComboBox
    #include <QLineEdit>                      // QLineEdit
    #include <QSpinBox>                       // QSpinBox
    #include <optional>                       // std::optional
    #include <QTimer>                         // QTimer
    #include <QLabel>                         // QLabel
    #include <memory>                         // std::unique_ptr
    #include <string>                         // std::string
    #include <vector>                         // std::vector
    #include <array>                          // std::array

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * One long task at a time (import, record, build, splats, cleanup, merge, compare), in its own thread: the window polls it.
 * The widgets are made again when the language changes
*/
class MainWindow: public QMainWindow {
    private:
        xmesh::project::Context& _context;
        x::design::Texts _texts;
        std::optional<xmesh::project::Project> _project;
        bool _built = false; // the shown project has a model
        bool _edited = false; // cleaned or merged since
        bool _turntable = false; // its photos need masks
        bool _splats = false; // splats were trained
        std::size_t _photos = 0;

        /* widgets */
        QListWidget* _list = nullptr;
        xmesh::ui::ModelView* _view = nullptr;
        QLabel* _title = nullptr;
        QLabel* _facts = nullptr;
        QLabel* _recording = nullptr;
        QLabel* _step = nullptr;
        QProgressBar* _progress = nullptr;
        QPushButton* _cancel = nullptr;
        QWidget* _capture = nullptr; // buttons of the photos and the model
        QWidget* _scale = nullptr;
        QWidget* _exportPanel = nullptr;
        QPushButton* _delete = nullptr;
        QPushButton* _new = nullptr;
        QFrame* _card = nullptr; // photos, model and the task
        QLineEdit* _search = nullptr; // shown when the projects are many

        /* task */
        std::unique_ptr<x::app::Job> _job;
        std::string _busy; // project of the task
        std::function<void(void)> _finished; // told when it is done
        QTimer _timer;

        /* scale */
        QString _method = "distance";
        QString _reference = "card";
        std::vector<xmesh::geometry::Vec3> _points;
        QStackedWidget* _methods = nullptr;
        QDoubleSpinBox* _length = nullptr; // centimetres
        QDoubleSpinBox* _marker = nullptr; // millimetres
        QLabel* _count = nullptr;

        /* measure */
        QWidget* _measure = nullptr;
        QCheckBox* _measuring = nullptr; // the clicks are points of a measure
        QCheckBox* _heightNext = nullptr; // the next one is above the outline
        std::optional<xmesh::geometry::Vec3> _heightPoint;
        QLabel* _measured = nullptr;

        /* export */
        QString _unit = "auto";

        /* cleanup */
        QWidget* _edit = nullptr;
        std::array<QCheckBox*, 6> _steps = {}; // crop, floor, pieces, holes, smooth, solid
        QSpinBox* _faces = nullptr; // 0 = all
        QPushButton* _revert = nullptr;
        QPushButton* _background = nullptr; // turntable only

        /* floor plan and comparison */
        QWidget* _compare = nullptr;
        QDoubleSpinBox* _cut = nullptr; // metres above the floor, 0 = automatic
        QDoubleSpinBox* _tolerance = nullptr; // millimetres, 0 = automatic
        QComboBox* _sides = nullptr; // model, new or moved, gone or unseen
        QLabel* _differences = nullptr;
        std::shared_ptr<xmesh::project::Comparison> _comparison; // forgotten at the next task
        std::string _compared; // project it was made in

        /* splats */
        QPushButton* _train = nullptr; // built model only
        QCheckBox* _cloud = nullptr; // the splat points in place of the mesh

        // ------------ Function ---------- //
        /* window */
        inline void say_(const QString& text, const x::ui::Tone tone = x::ui::Tone::Ok) {x::ui::show_toast(this, text, tone);};
        _nodiscard inline QString tr_(const char* key) const                            {return x::ui::translate(this->_texts, key);};

        // ---------- Pre-Function -------- //
        /* window */
        _cold void layout_(void);
        _cold QWidget* panel_(void);
        void refresh_(void);
        void filter_(void); // the projects that hold the words searched
        void hints_(void); // the words of the view
        void restoreGeometry_(void);
        void saveGeometry_(void);
        void select_(const std::string& name);
        void show_(const bool keep_camera);
        void state_(void); // what can be clicked now
        void guard_(const std::function<void(void)>& action); // errors are shown, never lost

        /* tasks */
        void create_(void);
        void import_(void);
        // `files`: photos, videos, folders, or one capture file which is a project of its own
        void importFiles_(const QStringList& files);
        void importCapture_(const QString& file);
        void record_(void);
        void rebuild_(void);
        void train_(void); // the gaussian splats
        void start_(const std::string& name, std::unique_ptr<x::app::Job> job, std::function<void(void)> finished);
        void poll_(void);

        /* scale */
        _cold QWidget* scalePanel_(void);
        void picked_(const xmesh::geometry::Vec3& point);
        void marks_(void);
        void apply_(void);
        void markerSheet_(void);

        /* measure */
        _cold QWidget* measurePanel_(void);
        void measurePoints_(void);
        void measureModel_(void);
        void showFigures_(const std::vector<xmesh::mesh::Line>& lines, const bool scaled);

        /* files */
        _cold QWidget* exportPanel_(void);
        void save_(void);
        void remove_(void);
        void remember_(const std::function<void(xmesh::project::Settings&)>& change);

        /* cleanup */
        _cold QWidget* editPanel_(void);
        void clean_(void);
        void merge_(void);
        // Another project with a model, asked to the user. Empty: none, or cancelled
        _nodiscard std::optional<xmesh::project::Project> pickOther_(const QString& title, const QString& prompt);
        void revert_(void);
        void background_(void); // the photo without the object, then the masks

        /* floor plan and comparison */
        _cold QWidget* comparePanel_(void);
        void exportPlan_(void);
        void compare_(void);
        _nodiscard bool showDifferences_(const bool keep_camera);

    protected:
        // ---------- Pre-Function -------- //
        void closeEvent(QCloseEvent* event) override;
        void dragEnterEvent(QDragEnterEvent* event) override;
        void dropEvent(QDropEvent* event) override;

    public:
        // ---------- Constructor --------- //
        // `project`: the one to open, empty: none
        MainWindow(xmesh::project::Context& context, const std::string& project);
};

} // namespace end

#endif /* XMESH_MAINWINDOW_H */
