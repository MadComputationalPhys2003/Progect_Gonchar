#ifndef SPIN_OPENGL_WIDGET_H
#define SPIN_OPENGL_WIDGET_H
#include <cstddef>
#include "UrFaustSimulation_1.h"
#include <QPointF>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>
#include <QVector3D>
#include <QMatrix4x4>
#include <QString>
#include <memory>
#include <span>
#include <utility>
#include <vector>
#include <QColor>
#include <QImage>
class QMouseEvent;
class QWheelEvent;
class QPainter;
class QMatrix4x4;
class SpinOpenGLWidget : public QOpenGLWidget,
                         protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit SpinOpenGLWidget(QWidget *parent = nullptr);
    ~SpinOpenGLWidget() override;

    void setLattice(
        const UrFaustSim::SimulationConfig &config,
        std::span<const std::pair<std::size_t, std::size_t>> exchangePairs);
    void setFrame(
        std::span<const Vector3D_Decart::Vector3D_Dec> spinDirections,
        const QVector3D &fieldDirection = QVector3D(),
        std::size_t fieldStride = 1);
    void setViewAlongX();
    void setViewAlongY();
    void setViewAlongZ();
    void resetView();
    void setPickingEnabled(bool enabled);
    bool saveSvg(
        const QString& fileName,
        QString& errorMessage,
        const QColor& backgroundColor =
        QColor::fromRgbF(0.08, 0.10, 0.14)
        );

    QImage captureFrame(const QColor& backgroundColor);

signals:
    void ionPicked(std::size_t ionIndex);
    void edgePicked(std::size_t firstIon, std::size_t secondIon);
    void selectionCleared();

protected:
    void initializeGL() override;
    void paintGL() override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
private:
    struct Vertex {
        float position[3];
        float color[3];
    };

    std::vector<Vertex> vertices;
    std::vector<QVector3D> nodePositions;
    std::vector<std::pair<std::size_t, std::size_t>> latticeEdges;
    std::size_t latticeLy = 1;
    std::size_t latticeLz = 1;
    std::size_t nodesPerCell = 1;
    float arrowScale = 1.0f;
    int spinVertexCount = 0;
    int coneVertexCount = 0;

    static constexpr int coneSegments = 16;

    void addCone(
        const QVector3D &tip,
        const QVector3D &direction,
        float length,
        float radius,
        const QVector3D &color,
        int segments = coneSegments);
    int latticeVertexCount = 0;
    int nodeVertexCount = 0;
    QPointF lastMousePosition;
    bool pickingEnabled = false;
    bool dragging = false;

    float yaw = -52.0f;
    float pitch = 29.0f;
    float cameraDistance = 5.2f;
    QOpenGLBuffer vbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject vao;
    std::unique_ptr<QOpenGLShaderProgram> program;
    bool orthographicView = false;
    bool ready = false;
    bool geometryDirty = true;

    void addLine(
        const QVector3D &from,
        const QVector3D &to,
        const QVector3D &color);

    void cleanup();
    void cameraMatrices(QMatrix4x4 &projection, QMatrix4x4 &view) const;
    void pickAt(const QPointF &position);
    void drawOrientationAxes(
        QPainter &painter,
        const QMatrix4x4 &view);
    QMatrix4x4 svgProjection;
    QMatrix4x4 svgView;
    QColor frameBackgroundColor =
        QColor::fromRgbF(0.08, 0.10, 0.14);
};

#endif // SPIN_OPENGL_WIDGET_H
