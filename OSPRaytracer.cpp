#include "OSPRaytracer.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


OSPRaytracer::OSPRaytracer(int width, int height)
    // Initialize Device via string constructor to avoid ambiguous default-ctor
    : mFrameBufferWidth(width)
    , mFrameBufferHeight(height)
    , mDevice(std::string("default"))
{
    mDevice.commit();
    mDevice.setCurrent();

    mFrameBuffer = ospray::cpp::FrameBuffer(
        mFrameBufferWidth,
        mFrameBufferHeight,
        OSP_FB_SRGBA,
        OSP_FB_COLOR | OSP_FB_ACCUM
    );
}


void OSPRaytracer::setVolume(const VolumeData& vol) {
    mVolumeData = vol;

    // Volume
    mVolume = ospray::cpp::Volume("structuredRegular");
    mVolume.setParam("voxelType", std::string("float"));
    // Use CopiedData to bypass ParamTypeTraits and the static_assert
    const vec3i dims(vol.dimension[0], vol.dimension[1], vol.dimension[2]);
    ospray::cpp::CopiedData dimsData(&dims, OSP_VEC3I, 1);
    mVolume.setParam("dimensions", dimsData);

    const vec3f origin(0.f, 0.f, 0.f);
    ospray::cpp::CopiedData originData(&origin, OSP_VEC3F, 1);
    mVolume.setParam("gridOrigin", originData);

    const vec3f spacing(vol.spacing[0], vol.spacing[1], vol.spacing[2]);
    ospray::cpp::CopiedData spacingData(&spacing, OSP_VEC3F, 1);
    mVolume.setParam("gridSpacing", spacingData);


    // SharedData for external memory
    ospray::cpp::SharedData voxelData(vol.voxels.data(), OSP_FLOAT, vol.voxels.size());
    mVolume.setParam("data", voxelData);
    mVolume.commit();

    // Transfer function
    mTransferFunction = ospray::cpp::TransferFunction("piecewiseLinear");
    const vec2f range(-1000.f, 3000.f);
    ospray::cpp::CopiedData rangeData(&range, OSP_VEC2F, 1);
    mTransferFunction.setParam("valueRange", rangeData);


    std::vector<vec3f> colors = {
        vec3f(0.f, 0.f, 0.f),
        vec3f(0.8f, 0.7f, 0.6f),
        vec3f(1.f, 1.f, 1.f)
    };
    ospray::cpp::CopiedData colorsData(colors.data(), OSP_VEC3F, colors.size());
    mTransferFunction.setParam("colors", colorsData);

    std::vector<float> opacities = {0.f, 0.3f, 0.7f};
    ospray::cpp::CopiedData opacitiesData(opacities.data(), OSP_FLOAT, opacities.size());
    mTransferFunction.setParam("opacities", opacitiesData);

    mTransferFunction.commit();
    mVolume.setParam("transferFunction", mTransferFunction);
    mVolume.commit();

    // Group → Instance → World (plural param names)
    ospray::cpp::Group group;
    ospray::cpp::CopiedData volumesData(&mVolume, OSP_VOLUME, 1);
    group.setParam("volumes", volumesData);
    group.commit();

    ospray::cpp::Instance instance(group);
    instance.commit();

    mWorld = ospray::cpp::World();
    ospray::cpp::CopiedData instancesData(&instance, OSP_INSTANCE, 1);
    mWorld.setParam("instances", instancesData);
    mWorld.commit();
}

void OSPRaytracer::setCamera(const vec3f& pos,
               const vec3f& dir,
               const vec3f& up,
               float aspect)
{
    mCamera = ospray::cpp::Camera("perspective");
    ospray::cpp::CopiedData posData(&pos, OSP_VEC3F, 1);
    ospray::cpp::CopiedData dirData(&dir, OSP_VEC3F, 1);
    ospray::cpp::CopiedData upData(&up, OSP_VEC3F, 1);
    mVolume.setParam("position", posData);
    mCamera.setParam("direction", dirData);
    mCamera.setParam("up", upData);
    mCamera.setParam("aspect", aspect);
    mCamera.commit();
}

void OSPRaytracer::setRendererBackground(const vec3f& color) {
    mRenderer = ospray::cpp::Renderer("scivis");
    ospray::cpp::CopiedData colorData(&color, OSP_VEC3F, 1);
    mRenderer.setParam("backgroundColor", colorData);
    mRenderer.commit();
}

void OSPRaytracer::renderToPng(const std::string& filename) {
    mFrameBuffer.renderFrame(mRenderer, mCamera, mWorld);

    // map returns void*, unmap expects the same void* (non-const)
    void* mapped = mFrameBuffer.map(OSP_FB_COLOR);
    const uint32_t* fb = static_cast<const uint32_t*>(mapped);

    std::vector<uint8_t> image(mFrameBufferWidth * mFrameBufferHeight * 4);
    for (int i = 0; i < mFrameBufferWidth * mFrameBufferHeight; ++i) {
        const uint32_t px = fb[i];
        image[i*4 + 0] = (px >> 0) & 0xFF;
        image[i*4 + 1] = (px >> 8) & 0xFF;
        image[i*4 + 2] = (px >> 16) & 0xFF;
        image[i*4 + 3] = (px >> 24) & 0xFF;
    }

    stbi_write_png(filename.c_str(), mFrameBufferWidth, mFrameBufferHeight, 4, image.data(), mFrameBufferWidth * 4);
    mFrameBuffer.unmap(mapped);

    std::cout << "Saved render to: " << filename << std::endl;
}