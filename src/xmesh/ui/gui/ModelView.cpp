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
##  @file ModelView.cpp

File Description:
##  OpenGL 3.3 drawing of a model, with the picked points painted above
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/ui/gui/ModelView.hpp"
#include "xmesh/core/mesh/pick.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <algorithm>
#include <QPainter>
#include <QImage>
#include <cmath>

// Headlight, both sides: an open scan is seen from inside too
static const char* const VERTEX = R"(#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec3 color;
uniform mat4 projection;
uniform mat4 camera;
out vec3 vNormal;
out vec3 vPosition;
out vec2 vUv;
out vec3 vColor;
void main() {
    vec4 eye = camera * vec4(position, 1.0);
    vNormal = mat3(camera) * normal;
    vPosition = eye.xyz;
    vUv = uv;
    vColor = color;
    gl_Position = projection * eye;
})";

static const char* const FRAGMENT = R"(#version 330 core
in vec3 vNormal;
in vec3 vPosition;
in vec2 vUv;
in vec3 vColor;
uniform sampler2D image;
uniform bool textured;
uniform bool lit;
out vec4 result;
void main() {
    vec3 base = textured ? texture(image, vUv).rgb : vColor;
    float light = lit ? 0.3 + 0.7 * abs(dot(normalize(vNormal), normalize(vPosition))) : 1.0;
    result = vec4(base * light, 1.0);
})";

// position, normal, uv, color
static constexpr int STRIDE = 11;

xmesh::ui::ModelView::ModelView(QWidget* parent)
: QOpenGLWidget(parent)
{
    this->setFocusPolicy(Qt::StrongFocus);
    this->setMinimumSize(320, 240);
}

xmesh::ui::ModelView::~ModelView()
{
    if (!this->context()) return;
    this->makeCurrent();
    this->_ranges.clear();
    this->_array.destroy();
    this->_buffer.destroy();
    this->doneCurrent();
}

void xmesh::ui::ModelView::setMesh(std::optional<xmesh::mesh::Mesh> mesh, const bool keep_camera)
{
    this->_mesh = std::move(mesh);
    this->_dirty = true;
    if (keep_camera) this->update();
    else this->fit();
}

void xmesh::ui::ModelView::setMarks(std::vector<xmesh::ui::Mark> marks, const bool closed)
{
    this->_marks = std::move(marks);
    this->_closed = closed;
    this->update();
}

void xmesh::ui::ModelView::setWords(const QString& empty, const QString& controls, const QString& unsupported)
{
    this->_empty = empty;
    this->_controls = controls;
    this->_unsupported = unsupported;
    this->update();
}

void xmesh::ui::ModelView::fit(void)
{
    if (this->_mesh) this->_orbit.fit(xmesh::mesh::bounds(*this->_mesh));
    this->update();
}

void xmesh::ui::ModelView::initializeGL(void)
{
    this->initializeOpenGLFunctions();
    this->_program.addShaderFromSourceCode(QOpenGLShader::Vertex, VERTEX);
    this->_program.addShaderFromSourceCode(QOpenGLShader::Fragment, FRAGMENT);
    this->_program.link();
    this->_array.create();
    this->_buffer.create();
    this->_dirty = true;
}

/* One vertex per corner: the texture coordinates are of the corners */
void xmesh::ui::ModelView::upload_(void)
{
    this->_ranges.clear();
    this->_dirty = false;
    if (!this->_mesh) return;

    const xmesh::mesh::Mesh& mesh = *this->_mesh;
    const bool textured = mesh.textured();
    const bool cloud = mesh.triangles.empty();
    const std::vector<xmesh::geometry::Vec3> normals = cloud ? std::vector<xmesh::geometry::Vec3>{} : xmesh::mesh::vertex_normals(mesh);
    std::vector<float> vertices;

    const auto push = [&](const std::size_t i, const xmesh::mesh::Uv& uv) { // xstyle: ignore CPP-AUTO (closure over locals: its type cannot be written)
        const xmesh::geometry::Vec3& p = mesh.positions[i];
        const xmesh::geometry::Vec3 n = cloud ? xmesh::geometry::Vec3{0, 1, 0} : normals[i];
        const xmesh::mesh::Color c = mesh.colored() ? mesh.colors[i] : xmesh::mesh::Color{184, 184, 184};

        vertices.insert(vertices.end(), {static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z),
            static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z), uv[0], uv[1],
            c[0] / 255.0F, c[1] / 255.0F, c[2] / 255.0F});
    };

    if (cloud) {
        vertices.reserve(mesh.positions.size() * STRIDE);
        for (std::size_t i = 0; i < mesh.positions.size(); ++i)
            push(i, {0, 0});
        this->_ranges.push_back({0, static_cast<int>(mesh.positions.size()), nullptr});
    } else {
        vertices.reserve(mesh.triangles.size() * 3 * STRIDE);
        for (std::size_t m = 0; m < std::max<std::size_t>(textured ? mesh.textures.size() : 1, 1); ++m) {
            const int first = static_cast<int>(vertices.size() / STRIDE);

            for (std::size_t t = 0; t < mesh.triangles.size(); ++t) {
                if (textured && !mesh.materials.empty() && mesh.materials[t] != m) continue;
                for (std::size_t c = 0; c < 3; ++c)
                    push(mesh.triangles[t][c], textured ? mesh.uvs[t * 3 + c] : xmesh::mesh::Uv{0, 0});
            }

            Range range = {first, static_cast<int>(vertices.size() / STRIDE) - first, nullptr};

            if (textured) {
                const std::string& file = mesh.textures[m].data;
                const QImage image = QImage::fromData(reinterpret_cast<const uchar*>(file.data()), static_cast<int>(file.size()));

                if (!image.isNull()) range.texture = std::make_unique<QOpenGLTexture>(image);
            }
            this->_ranges.push_back(std::move(range));
        }
    }

    const QOpenGLVertexArrayObject::Binder binder(&this->_array);

    this->_buffer.bind();
    this->_buffer.allocate(vertices.data(), static_cast<int>(vertices.size() * sizeof(float)));

    const int stride = STRIDE * sizeof(float);
    const int sizes[4] = {3, 3, 2, 3};
    int offset = 0;

    for (int attribute = 0; attribute < 4; ++attribute) {
        this->_program.enableAttributeArray(attribute);
        this->_program.setAttributeBuffer(attribute, GL_FLOAT, offset * sizeof(float), sizes[attribute], stride);
        offset += sizes[attribute];
    }
    this->_buffer.release();
}

void xmesh::ui::ModelView::paintGL(void)
{
    const QColor background = x::ui::Theme::color(x::design::Color::Surface);

    this->glClearColor(background.redF(), background.greenF(), background.blueF(), 1.0F);
    this->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Without OpenGL 3.3 (a virtual machine, no driver) the shaders are not linked: said in place of the model
    if (!this->_program.isLinked() || !this->_mesh) {
        if (this->_program.isLinked() && this->_dirty) this->upload_();
        this->drawWords_(this->_program.isLinked());
        return;
    }
    if (this->_dirty) this->upload_();

    const xmesh::ui::Matrix camera = this->_orbit.camera();
    const xmesh::ui::Matrix projection = this->_orbit.projection(this->width(), this->height());

    this->glEnable(GL_DEPTH_TEST);
    this->_program.bind();
    this->glUniformMatrix4fv(this->_program.uniformLocation("camera"), 1, GL_FALSE, camera.data());
    this->glUniformMatrix4fv(this->_program.uniformLocation("projection"), 1, GL_FALSE, projection.data());
    this->_program.setUniformValue("lit", !this->_mesh->triangles.empty());

    const QOpenGLVertexArrayObject::Binder binder(&this->_array);

    for (const Range& range: this->_ranges) {
        this->_program.setUniformValue("textured", range.texture != nullptr);
        if (range.texture) range.texture->bind();
        this->glDrawArrays(this->_mesh->triangles.empty() ? GL_POINTS : GL_TRIANGLES, range.first, range.count);
    }
    this->_program.release();
    this->glDisable(GL_DEPTH_TEST);
    this->drawMarks_();
    this->drawWords_(true);
}

void xmesh::ui::ModelView::drawWords_(const bool drawable)
{
    QPainter painter(this);

    painter.setPen(x::ui::Theme::color(x::design::Color::Muted));
    if (!this->_mesh)
        painter.drawText(this->rect().adjusted(24, 24, -24, -24), Qt::AlignCenter | Qt::TextWordWrap, this->_empty);
    else if (!drawable)
        painter.drawText(this->rect().adjusted(24, 24, -24, -24), Qt::AlignCenter | Qt::TextWordWrap, this->_unsupported);
    else
        painter.drawText(this->rect().adjusted(8, 8, -8, -6), Qt::AlignLeft | Qt::AlignBottom | Qt::TextWordWrap, this->_controls);
}

void xmesh::ui::ModelView::drawMarks_(void)
{
    const QColor accent = x::ui::Theme::color(x::design::Color::Accent);
    QPainter painter(this);

    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(accent, 2));
    painter.setBrush(accent);
    for (const xmesh::ui::Mark& mark: this->_marks) {
        QList<QPointF> shown;

        for (const xmesh::geometry::Vec3& point: mark.points) {
            const std::optional<xmesh::ui::Pixel> pixel = this->_orbit.project(point, this->width(), this->height());

            if (pixel) shown.append(QPointF(pixel->first, pixel->second));
        }
        for (qsizetype i = 0; i < shown.size(); ++i) {
            if (i > 0) painter.drawLine(shown[i - 1], shown[i]);
            painter.drawEllipse(shown[i], 4, 4);
        }
        if (this->_closed && shown.size() == 4) painter.drawLine(shown[3], shown[0]);
        if (!mark.label.empty() && shown.size() == 2)
            painter.drawText((shown[0] + shown[1]) / 2 + QPointF(6, -6), QString::fromStdString(mark.label));
    }
}

void xmesh::ui::ModelView::mousePressEvent(QMouseEvent* event)
{
    this->_last = event->position();
    this->_moved = 0;
}

void xmesh::ui::ModelView::mouseMoveEvent(QMouseEvent* event)
{
    const QPointF delta = event->position() - this->_last;

    this->_last = event->position();
    this->_moved += delta.manhattanLength();
    if (event->modifiers() & Qt::ShiftModifier || event->buttons() & (Qt::RightButton | Qt::MiddleButton))
        this->_orbit.pan(delta.x(), delta.y(), this->height());
    else
        this->_orbit.turn(delta.x(), delta.y());
    this->update();
}

void xmesh::ui::ModelView::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || this->_moved > 5 || !this->_mesh || !this->_picked) return;

    const xmesh::ui::Pixel pixel = {event->position().x(), event->position().y()};
    const std::optional<xmesh::geometry::Vec3> point = xmesh::mesh::pick(*this->_mesh, this->_orbit.eye(),
        this->_orbit.ray(pixel, this->width(), this->height()));

    if (point) this->_picked(*point);
}

void xmesh::ui::ModelView::wheelEvent(QWheelEvent* event)
{
    // One step of a wheel is 120
    this->_orbit.zoom(std::exp(-event->angleDelta().y() / 800.0));
    this->update();
}

void xmesh::ui::ModelView::keyPressEvent(QKeyEvent* event)
{
    const bool pan = event->modifiers() & Qt::ShiftModifier;
    QPointF move;

    switch (event->key()) {
        case Qt::Key_Left:  move = {-20, 0}; break;
        case Qt::Key_Right: move = {20, 0};  break;
        case Qt::Key_Up:    move = {0, -20}; break;
        case Qt::Key_Down:  move = {0, 20};  break;
        case Qt::Key_Plus:  this->_orbit.zoom(0.85); break;
        case Qt::Key_Minus: this->_orbit.zoom(1.18); break;
        case Qt::Key_F:     this->fit();     return;
        default:            QOpenGLWidget::keyPressEvent(event); return;
    }
    if (pan) this->_orbit.pan(move.x(), move.y(), this->height());
    else this->_orbit.turn(move.x(), move.y());
    this->update();
}
