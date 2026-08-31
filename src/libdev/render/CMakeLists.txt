
set(RENDER_SOURCES
    Alignment.hpp
    AlphaGroup.cpp
    AnimCursor2d.cpp
    AnimCursor2d.hpp
    BackendFactory.cpp
    BackendType.hpp
    Background.cpp
    Background.hpp
    BmpFont.cpp
    BmpFont.hpp
    Camera.cpp
    Camera.hpp
    Capabilities.cpp
    Capabilities.hpp
    Capabilities.ipp
    CapabilitiesImpl.cpp
    Colour.cpp
    Colour.hpp
    Colour.ipp
    ColourHSV.cpp
    ColourHSV.hpp
    CoplanarGroup.cpp
    Cursor2d.cpp
    Cursor2d.hpp
    DelayedSpinPolygon.cpp
    Device.cpp
    Device.hpp
    DeviceImpl.cpp
    Display.cpp
    Display.hpp
    DisplayImpl.cpp
    DisplayModeCatalogue.cpp
    DisplayModeCatalogue.hpp
    Driver.cpp
    Driver.hpp
    DriverDeprecated.cpp
    DriverImpl.cpp
    DriverSelector.cpp
    DriverSelector.hpp
    Environment.cpp
    Environment.hpp
    FixedPoint.cpp
    FixedPointVec.cpp
    FogMode.cpp
    FogMode.hpp
    Font.cpp
    Font.hpp
    FontManifest.cpp
    FontManifest.hpp
    FontsManager.cpp
    FontsManager.hpp
    FrameSampler.cpp
    FrameSampler.hpp
    GLMath.cpp
    GXMeshLoader.cpp
    HierarchyBuilder.cpp
    HierarchyBuilder.hpp
    HierarchyLoader.cpp
    HierarchyLoader.hpp
    Illuminator.cpp
    InternalLight.cpp
    IRenderSurface.hpp
    IShaderSource.hpp
    IWindowAdapter.hpp
    InternalMap.cpp
    InternalPoints.cpp
    Light.cpp
    Light.hpp
    LightBuffer.cpp
    LightColourTransform.hpp
    LightingMode.cpp
    LightingMode.hpp
    Material.cpp
    Material.hpp
    Material.ipp
    MaterialApply.cpp
    MaterialBody.cpp
    MaterialManager.cpp
    MaterialMap.hpp
    MaterialVec.cpp
    MaterialVec.hpp
    Mesh.cpp
    Mesh.hpp
    MeshFactory.cpp
    MeshId.cpp
    MeshInstance.cpp
    MeshInstance.hpp
    MeshLoader.cpp
    ModeObserver.cpp
    Node.cpp
    Node.hpp
    NonMMX.cpp
    Painter.cpp
    Painter.hpp
    Pixels.cpp
    Pixels.hpp
    PolySortedDraw.cpp
    PolySortPriority.cpp
    PrimitiveTopology.hpp
    render.cpp
    render.hpp
    RenderUtils.hpp
    RenderVariables.cpp
    RenderVariables.hpp
    RenScopedImmediateCommands.cpp
    Scale.cpp
    Scale.hpp
    Scale.ipp
    ShaderFiles.cpp
    ShaderFiles.hpp
    ShaderSet.hpp
    ShadowQuality.cpp
    ShadowQuality.hpp
    SpinPolygon.cpp
    SpinPolygon.hpp
    Stars.cpp
    Stars.hpp
    StarsImpl.cpp
    Stats.cpp
    Stats.hpp
    Stats.ipp
    Surface.cpp
    Surface.hpp
    SurfaceBody.cpp
    SurfaceManager.cpp
    SurfaceManager.hpp
    SurfaceManagerImpl.cpp
    TextOptions.hpp
    TextWrap.cpp
    TextWrap.hpp
    Texture.cpp
    Texture.hpp
    TextureBody.cpp
    TextureManager.hpp
    TextureSet.cpp
    TextureSet.hpp
    TextureSetImpl.cpp
    TLPolygon.cpp
    Triangle.cpp
    Triangle.hpp
    TriangleGroup.cpp
    TriangleList.cpp
    TriangleList.hpp
    TTFPolygon.cpp
    TTFPolygon.hpp
    TTFPolygonImpl.cpp
    TTFTriangles.cpp
    TTFTriangles.hpp
    Utf8.cpp
    Utf8.hpp
    UVFlip.cpp
    UVFlip.hpp
    UVTransform.cpp
    UVTransform.hpp
    UVTranslation.cpp
    UVTranslation.hpp
    Vertex.cpp
    Vertex.hpp
    VertexData.cpp
    VertexMaterial.cpp
    ViewportMapping.cpp
    WindowMode.cpp
    WindowMode.hpp
    internal/AlphaGroup.hpp
    internal/BackendCommands.hpp
    internal/BackendTypes.hpp
    internal/BmpFontCore.hpp
    internal/CapabilitiesImpl.hpp
    internal/CapabilitiesImpl.ipp
    internal/ColourPack.hpp
    internal/CommandArena.hpp
    internal/CoplanarFactory.ctp
    internal/CoplanarFactory.hpp
    internal/CoplanarGroup.hpp
    internal/Debug.hpp
    internal/DelayedSpinPolygon.hpp
    internal/DeviceImpl.hpp
    internal/DeviceImpl.ipp
    internal/DisplayImpl.hpp
    internal/DrawCallFactory.cpp
    internal/DrawCallFactory.hpp
    internal/DriverDeprecated.hpp
    internal/DriverImpl.hpp
    internal/FixedPoint.hpp
    internal/FixedPointVec.hpp
    internal/FnStars.hpp
    internal/FontImpl.hpp
    internal/GLMath.hpp
    internal/GpuMeshLightingSnapshot.hpp
    internal/GXMeshLoader.hpp
    internal/Illuminator.hpp
    internal/Illuminator.ipp
    internal/internal.hpp
    internal/InternalLight.hpp
    internal/InternalLight.ipp
    internal/InternalMap.hpp
    internal/InternalPoints.hpp
    internal/IRenderBackend.hpp
    internal/LightBuffer.hpp
    internal/LightBuffer.ipp
    internal/MaterialApply.hpp
    internal/MaterialBody.hpp
    internal/MaterialBody.ipp
    internal/MaterialManager.hpp
    internal/MeshFactory.hpp
    internal/MeshId.hpp
    internal/MeshLoader.hpp
    internal/ModeObserver.hpp
    internal/NonMMX.hpp
    internal/PipelineSpec.hpp
    internal/PolySortedDraw.hpp
    internal/PolySortPriority.hpp
    internal/RenderPassSpec.hpp
    internal/RenScopedImmediateCommands.hpp
    internal/StarsImpl.hpp
    internal/StarsImpl.ipp
    internal/SurfaceBody.hpp
    internal/SurfaceManagerImpl.hpp
    internal/TextureBody.hpp
    internal/TextureBody.ipp
    internal/TextureSetImpl.hpp
    internal/TLPolygon.hpp
    internal/TriangleGroup.hpp
    internal/TriangleGroup.ipp
    internal/TTFPolygonImpl.hpp
    internal/TTFPolygonImpl.ipp
    internal/UniformBlocks.hpp
    internal/VertexData.hpp
    internal/VertexMaterial.hpp
    internal/ViewportMapping.hpp
    internal/ViewportMapping.ipp
)

add_library(render ${GAME_COMPONENT_LIB_TYPE} ${RENDER_SOURCES})
add_library(LibDev::render ALIAS render)

target_link_libraries(render PUBLIC
    LibDev::system
    LibDev::mathex

    glm::glm
)

target_link_libraries(render PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    Freetype::Freetype
    nlohmann_json::nlohmann_json
)

# The parts every GL backend needs and none of them should own: the mapping from
# the renderer's own enumerations onto GL ones, and compiling GLSL into a
# program. Neither changed between 2.1, core and ES, so a second backend reuses
# this rather than growing its own copy.
add_library(render_backend_gl_common STATIC
    OpenGL/ShaderProgram.cpp
    OpenGL/ShaderProgram.hpp
    OpenGL/StandardUniforms.cpp
    OpenGL/StandardUniforms.hpp
    OpenGL/Utils.cpp
    OpenGL/Utils.hpp
)
target_include_directories(render_backend_gl_common PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(render_backend_gl_common PRIVATE
    GLEW::GLEW
    spdlog::spdlog
)
if(TARGET OpenGL::OpenGL)
    target_link_libraries(render_backend_gl_common PRIVATE OpenGL::OpenGL)
else()
    target_link_libraries(render_backend_gl_common PRIVATE OpenGL::GL)
endif()

if(TRUE)
    add_library(render_backend_gl21 STATIC
        OpenGL/BackendGL21.hpp
        OpenGL/RenderBackendGL21.cpp
        OpenGL/RenderBackendGL21.hpp
    )
    target_include_directories(render_backend_gl21 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
    target_link_libraries(render_backend_gl21 PRIVATE
        LibDev::system

        render_backend_gl_common

        GLEW::GLEW
        glm::glm
        spdlog::spdlog
    )
    if(TARGET OpenGL::OpenGL)
        target_link_libraries(render_backend_gl21 PRIVATE OpenGL::OpenGL)
    else()
        target_link_libraries(render_backend_gl21 PRIVATE OpenGL::GL)
    endif()

    target_compile_definitions(render_backend_gl21 PUBLIC MACHINES_HAS_BACKEND_GL21)

    target_link_libraries(render PRIVATE render_backend_gl21)
endif()
