#include "RayMarchingWidget.h"

#include <iostream>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLTexture>
#include <QMouseEvent>


RayMarchingWidget::RayMarchingWidget(QWidget* parent)
    : QOpenGLWidget(parent),
      mProgram(nullptr),
      mVBO(QOpenGLBuffer::VertexBuffer)
{
    mFocalPoint = QVector3D(0,0,0);    // look target
    mViewUp = QVector3D (0,1,0);        // up vector
    mCameraLocation = QVector3D(0,0,500);
}

void RayMarchingWidget::initializeGL() {
    initializeOpenGLFunctions();
    glClearColor(0.1f, 0.2f, 0.8f, 1.0f);

    // Compile shaders
    mProgram = new QOpenGLShaderProgram(this);
    mProgram->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/assets/shaders/fullscreen.vert");
    mProgram->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/assets/shaders/raymarching.frag");
    mProgram->link();

    // Fullscreen quad vertices (NDC coordinates)
    GLfloat vertices[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f
    };

    mVAO.create();
    mVAO.bind();

    mVBO.create();
    mVBO.bind();
    mVBO.allocate(vertices, sizeof(vertices));

    mProgram->enableAttributeArray(0);
    mProgram->setAttributeBuffer(0, GL_FLOAT, 0, 2, 0);

    mVBO.release();
    mVAO.release();
}

void RayMarchingWidget::LoadVolume(const VolumeData* volume)
{
    this->mVolumeData = volume;
    mVolumeTexture = new QOpenGLTexture(QOpenGLTexture::Target3D);
    mVolumeTexture->setFormat(QOpenGLTexture::R16F); // or R8 if normalized
    mVolumeTexture->setSize(volume->dimension[0], volume->dimension[1], volume->dimension[2]);
    mVolumeTexture->allocateStorage();
    mVolumeTexture->setData(QOpenGLTexture::Red, QOpenGLTexture::Float32, volume->voxels.data());
    mVolumeTexture->setWrapMode(QOpenGLTexture::ClampToEdge);
    mVolumeTexture->setMinificationFilter(QOpenGLTexture::Linear);
    mVolumeTexture->setMagnificationFilter(QOpenGLTexture::Linear);

    std::cout << "Raymarching: Volume loaded." << std::endl;
}

void RayMarchingWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
}

void RayMarchingWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    QMatrix4x4 proj;
    proj.perspective(40, this->width() / (float) this->height(), 0.01, 1000);

    QMatrix4x4 view;
    view.lookAt(mCameraLocation, mFocalPoint, mViewUp);

    QMatrix4x4 invProj = proj.inverted();
    QMatrix4x4 invView = view.inverted();

    if (mVolumeTexture != nullptr)
    {
        mProgram->bind();
        glActiveTexture(GL_TEXTURE0);

        mVolumeTexture->bind();
        mProgram->setUniformValue("uVolume",0);
        mProgram->setUniformValue("uInvProj", invProj);
        mProgram->setUniformValue("uInvView", invView);
        mProgram->setUniformValue("uCameraPos", mCameraLocation);
        mProgram->setUniformValue("uSpacing", QVector3D(mVolumeData->spacing[0],
            mVolumeData->spacing[1],mVolumeData->spacing[2]));
        mProgram->setUniformValue("uDim",QVector3D(mVolumeData->dimension[0],
            mVolumeData->dimension[1],mVolumeData->dimension[2]));
        mVAO.bind();

        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        mVAO.release();
        mProgram->release();
    }
}


void RayMarchingWidget::mousePressEvent(QMouseEvent* event) {
    mLastMouseLocation = event->position();
}

void RayMarchingWidget::rotateCameraLikeVTK(float azimuthDeg, float elevationDeg)
{
    // Camera attributes (make sure you store these in your class)
    // QVector3D cameraPos;
    // QVector3D focalPoint;
    // QVector3D viewUp;

    QVector3D viewDir = (mFocalPoint - mCameraLocation).normalized();
    QVector3D right = QVector3D::crossProduct(viewDir, mViewUp).normalized();

    // --- 1. Azimuth: rotation around global UP (Y-axis style) ---
    {
        QQuaternion q = QQuaternion::fromAxisAndAngle(mViewUp, azimuthDeg);
        viewDir = q.rotatedVector(viewDir);
        right   = q.rotatedVector(right);
    }

    // --- 2. Elevation: rotation around camera’s RIGHT axis ---
    {
        QQuaternion q = QQuaternion::fromAxisAndAngle(right, elevationDeg);
        viewDir = q.rotatedVector(viewDir);
        mViewUp  = q.rotatedVector(mViewUp);
    }

    // --- 3. Recompute camera position to orbit around the focal point ---
    float dist = (mCameraLocation - mFocalPoint).length();
    mCameraLocation = mFocalPoint - viewDir.normalized() * dist;

    // --- 4. Orthogonalize up vector (same as VTK's OrthogonalizeViewUp) ---
    right = QVector3D::crossProduct(viewDir, mViewUp).normalized();
    mViewUp = QVector3D::crossProduct(right, viewDir).normalized();
}

void RayMarchingWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!mLastMouseLocation.has_value()) {
        mLastMouseLocation = event->pos();
        return;
    }

    QPointF prev = *mLastMouseLocation;
    QPointF curr = event->position();

    // Mouse deltas
    float dx = curr.x() - prev.x();
    float dy = curr.y() - prev.y();

    mLastMouseLocation = curr;

    // --- VTK-style rotation speed ---
    const float rotateSpeed = 0.3f;  // degrees per pixel, similar to VTK

    float az = -dx * rotateSpeed;  // horizontal rotation
    float el = -dy * rotateSpeed;  // vertical rotation

    // --- Apply VTK-style camera rotation ---
    rotateCameraLikeVTK(az, el);

    update();
}

void RayMarchingWidget::mouseReleaseEvent(QMouseEvent* event)
{
    mLastMouseLocation = std::nullopt;
}
