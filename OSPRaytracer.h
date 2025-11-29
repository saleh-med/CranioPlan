#ifndef CRANIOPLAN_OSPRAYTRACER_H
#define CRANIOPLAN_OSPRAYTRACER_H

#include <ospray/ospray_cpp.h>
#include <ospray/ospray_cpp/Device.h>
#include <ospray/ospray_cpp/FrameBuffer.h>
#include <ospray/ospray_cpp/Renderer.h>
#include <ospray/ospray_cpp/Camera.h>
#include <ospray/ospray_cpp/World.h>
#include <ospray/ospray_cpp/Group.h>
#include <ospray/ospray_cpp/Instance.h>
#include <ospray/ospray_cpp/Volume.h>
#include <ospray/ospray_cpp/TransferFunction.h>
#include <ospray/ospray_cpp/Data.h> // CopiedData / SharedData
#include <ospray/ospray_cpp/Traits.h>



#include <rkcommon/math/vec.h>
using namespace rkcommon::math;

#include <vector>
#include <iostream>
#include <string>

#include "VolumeData.h"

class OSPRaytracer {
public:
    explicit OSPRaytracer(int width, int height);

    ~OSPRaytracer() = default;

    void setVolume(const VolumeData& vol);

    void setCamera(const vec3f& pos,
                   const vec3f& dir,
                   const vec3f& up,
                   float aspect);
    void setRendererBackground(const vec3f& color);
    void renderToPng(const std::string& filename);

private:
    int mFrameBufferWidth, mFrameBufferHeight;
    VolumeData mVolumeData;

    ospray::cpp::Device mDevice;
    ospray::cpp::Volume mVolume;
    ospray::cpp::TransferFunction mTransferFunction;
    ospray::cpp::World mWorld;
    ospray::cpp::Renderer mRenderer;
    ospray::cpp::Camera mCamera;
    ospray::cpp::FrameBuffer mFrameBuffer;
};

#endif // CRANIOPLAN_OSPRAYTRACER_H