#pragma once

#include <chrono>
#include <vector>

#include <UrchinCommon.h>
#include "scene/renderer3d/Renderer3d.h"
#include "scene/ui/UIRenderer.h"
#include "graphics/GpuType.h"
#include "graphics/api/GraphicsApi.h"

namespace urchin {

    class Scene {
        public:
            Scene(const std::vector<std::string>&, std::unique_ptr<SurfaceCreator>, std::unique_ptr<FramebufferSizeRetriever>, bool);
            Scene(unsigned int, unsigned int);
            ~Scene();

            //scene properties
            bool isTestMode() const;
            void updateVerticalSync(bool) const;
            void onResize();
            unsigned int getSceneWidth() const;
            unsigned int getSceneHeight() const;
            I18nService& getI18nService();

            //time
            void setFpsLimit(int);
            float getDeltaTimeInSec() const;
            const PerfMetrics& getPerfMetrics() const;

            //renderer
            Renderer3d& newRenderer3d(std::shared_ptr<Camera>, const VisualConfig&, bool);
            void enableRenderer3d(Renderer3d*);
            void removeRenderer3d(const Renderer3d*);
            Renderer3d* getActiveRenderer3d() const;

            UIRenderer& newUIRenderer(bool);
            void enableUIRenderer(UIRenderer*);
            void removeUIRenderer(const UIRenderer*);
            UIRenderer* getActiveUIRenderer() const;

            uint64_t getUsedVideoMemory() const;
            uint64_t getTotalVideoMemory() const;
            GpuType getGpuType() const;
            void updateGammaFactor(float);

            //events
            bool onKeyPress(InputKey);
            bool onKeyRelease(InputKey);
            bool onChar(char32_t);
            bool onMouseMove(double, double, double, double);
            bool onScroll(double);
            bool onGamepadAnalogInputUpdate(GamepadAnalogInput, float);
            void onGamepadTypeUpdate(GamepadType);
            InputDevice getLastInputDevice() const;

            //render
            void display();

        private:
            ScreenRender& getScreenRenderTarget() const;

            void handleFpsLimiter();
            void computeDeltaTime();
            void resetDeltaTime();

            static constexpr float STARTUP_TIME_STEP = 0.001f; //low time step to avoid pass through the ground at startup
            static constexpr float REFRESH_TIME_IN_MS = 2.0f;
            static constexpr std::chrono::high_resolution_clock::time_point MIN_TIME_POINT = std::chrono::high_resolution_clock::time_point::min();

            //scene properties
            std::unique_ptr<FramebufferSizeRetriever> framebufferSizeRetriever;
            I18nService i18nService;
            unsigned int sceneWidth;
            unsigned int sceneHeight;

            //time
            std::chrono::high_resolution_clock::time_point fpsLimitPreviousTime;
            std::chrono::high_resolution_clock::time_point previousCurrentTime;
            float deltaTimeInSec;
            int fpsLimit;
            PerfMetrics perfMetrics;

            //renderer
            std::unique_ptr<GraphicsApiService> graphicsApiService;
            uint32_t frameCount;
            std::unique_ptr<RenderTarget> renderTarget; //screen render target or offscreen render target in test mode
            std::vector<std::unique_ptr<Renderer3d>> renderers3d;
            Renderer3d* activeRenderer3d;
            std::vector<std::unique_ptr<UIRenderer>> uiRenderers;
            UIRenderer* activeUiRenderer;
            float gammaFactor;

            //events
            InputDeviceTracker inputDeviceTracker;
    };

}
