#pragma once
namespace personaphone {

// Owns the SurfaceControl + InputDispatcher routing for the foreground persona.
class SurfaceSwitcher {
public:
    SurfaceSwitcher();
    void makeForeground(int persona);
    void freezeLastFrame(int persona);
};

}  // namespace personaphone
