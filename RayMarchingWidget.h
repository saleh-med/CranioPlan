//
// Created by Salman on 11/27/2025.
//

#ifndef CRANIOPLAN_RAYMARCHINGWIDGET_H
#define CRANIOPLAN_RAYMARCHINGWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLTexture>

#include <optional>

#include "VolumeData.h"

class RayMarchingWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
public:
    explicit RayMarchingWidget(QWidget* parent);
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void LoadVolume(const VolumeData* volume);

private:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;


    QVector3D mFocalPoint;;    // look target
    QVector3D mViewUp;        // up vector
    QVector3D mCameraLocation; // eye vector

    std::optional<QPointF> mLastMouseLocation = std::nullopt;
    float mYaw, mPitch,mRadius = 500;
    const VolumeData* mVolumeData;
    QQuaternion mRotation = QQuaternion(); // identity

    void rotateCameraLikeVTK(float azimuthDeg, float elevationDeg);


    QOpenGLShaderProgram* mProgram;     // holds compiled GLSL shaders
    QOpenGLBuffer mVBO;                 // vertex buffer for quad vertices
    QOpenGLVertexArrayObject mVAO;      // VAO to bind attributes cleanly
    QOpenGLTexture* mVolumeTexture = nullptr;
};


#endif //CRANIOPLAN_RAYMARCHINGWIDGET_H