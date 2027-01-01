#include "RendererSupport.h"
#include <juce_core/system/juce_TargetPlatform.h>

#if JUCE_LINUX
#define JUCE_GUI_BASICS_INCLUDE_XHEADERS 1
#include <juce_opengl/juce_opengl.h>
#include <GL/glx.h>
#endif

namespace fauna::ui
{
bool openGLAvailable()
{
#if JUCE_LINUX
    auto* display = juce::XWindowSystem::getInstance()->getDisplay();
    if (display == nullptr)
        return false;

    juce::XWindowSystemUtilities::ScopedXLock lock;
    int major = 0, minor = 0;
    if (!glXQueryVersion(display, &major, &minor) || major < 1 || (major == 1 && minor < 3))
        return false;

    // JUCE 8's Linux context uses the first GLX framebuffer config and can
    // dereference it even if selection failed. Check its default format first.
    const juce::OpenGLPixelFormat format;
    const int attributes[] = {GLX_RENDER_TYPE,
                              GLX_RGBA_BIT,
                              GLX_DOUBLEBUFFER,
                              True,
                              GLX_RED_SIZE,
                              format.redBits,
                              GLX_GREEN_SIZE,
                              format.greenBits,
                              GLX_BLUE_SIZE,
                              format.blueBits,
                              GLX_ALPHA_SIZE,
                              format.alphaBits,
                              GLX_DEPTH_SIZE,
                              format.depthBufferBits,
                              GLX_STENCIL_SIZE,
                              format.stencilBufferBits,
                              None};
    auto* x11 = juce::X11Symbols::getInstance();
    int count = 0;
    std::unique_ptr<GLXFBConfig, decltype(x11->xFree)> configs(
        glXChooseFBConfig(display, x11->xDefaultScreen(display), attributes, &count), x11->xFree);
    if (!configs || count < 1)
        return false;

    std::unique_ptr<XVisualInfo, decltype(x11->xFree)> visual(glXGetVisualFromFBConfig(display, *configs),
                                                              x11->xFree);
    return visual && visual->visual != nullptr;
#else
    return true;
#endif
}
} // namespace fauna::ui
