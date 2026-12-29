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
##  @file ModelView.hpp

File Description:
##  Qt widget showing a model and the points picked on it
\**************************************************************/

#ifndef XMESH_MODELVIEW_H
    #define XMESH_MODELVIEW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _cold, _hot
    #include "../../core/mesh/Mesh.hpp"       // xmesh::mesh::Mesh
    #include "Orbit.hpp"                      // xmesh::ui::Orbit, xmesh::geometry::Vec3
    #include <QOpenGLVertexArrayObject>       // QOpenGLVertexArrayObject
    #include <QOpenGLShaderProgram>           // QOpenGLShaderProgram
    #include <QOpenGLFunctions>               // QOpenGLFunctions
    #include <QOpenGLTexture>                 // QOpenGLTexture
    #include <QOpenGLBuffer>                  // QOpenGLBuffer
    #include <QOpenGLWidget>                  // QOpenGLWidget
    #include <functional>                     // std::function
    #include <optional>                       // std::optional
    #include <QString>                        // QString
    #include <memory>                         // std::unique_ptr
    #include <string>                         // std::string
    #include <vector>                         // std::vector

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Points joined by a line, with what to write on it
struct Mark {
    std::vector<xmesh::geometry::Vec3> points;
    std::string label;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Drag turns, shift or another button moves, wheel zooms, a click picks. Arrows, + - and F on the keyboard.
 * The model is sent to the graphics card at the next drawing
*/
class ModelView: public QOpenGLWidget, protected QOpenGLFunctions {
    private:
        // Triangles of one texture, in the buffer
        struct Range {
            int first = 0;
            int count = 0;
            std::unique_ptr<QOpenGLTexture> texture;
        };

        std::optional<xmesh::mesh::Mesh> _mesh;
        xmesh::ui::Orbit _orbit;
        std::vector<xmesh::ui::Mark> _marks;
        bool _closed = false; // 4 marked points are joined back
        bool _dirty = false; // the mesh is not on the card yet
        std::function<void(const xmesh::geometry::Vec3&)> _picked;
        QOpenGLShaderProgram _program;
        QOpenGLVertexArrayObject _array;
        QOpenGLBuffer _buffer;
        std::vector<Range> _ranges;
        QPointF _last;
        double _moved = 0; // pixels of the current press
        /* words drawn over the view */
        QString _empty; // no model
        QString _controls; // with a model
        QString _unsupported; // no OpenGL 3.3

        // ---------- Pre-Function -------- //
        /* drawing */
        void upload_(void);
        void drawMarks_(void);
        void drawWords_(const bool drawable);

    protected:
        // ---------- Pre-Function -------- //
        void initializeGL(void) override;
        void paintGL(void) override;
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void keyPressEvent(QKeyEvent* event) override;

    public:
        // ---------- Pre-Function -------- //
        void setMesh(std::optional<xmesh::mesh::Mesh> mesh, const bool keep_camera = false);
        void setMarks(std::vector<xmesh::ui::Mark> marks, const bool closed);
        // Never a blank area: what to do without a model, how to move it with one, why it cannot be drawn
        void setWords(const QString& empty, const QString& controls, const QString& unsupported);
        void fit(void);

        // ------------ Function ---------- //
        /* setup */
        inline void onPicked(std::function<void(const xmesh::geometry::Vec3&)> picked) {this->_picked = std::move(picked);};
        /* getter */
        _nodiscard inline const std::optional<xmesh::mesh::Mesh>& mesh(void) const {return this->_mesh;};

        // ---------- Constructor --------- //
        explicit ModelView(QWidget* parent = nullptr);

        // ----------- Destructor --------- //
        ~ModelView() override;
};

} // namespace end

#endif /* XMESH_MODELVIEW_H */
