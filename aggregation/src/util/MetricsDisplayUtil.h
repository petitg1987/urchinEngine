#pragma once

#include <Urchin3dEngine.h>
#include <UrchinPhysicsEngine.h>

namespace urchin {

    class MetricsDisplayUtil {
        public:
            explicit MetricsDisplayUtil(const Scene&);

            void setupPhysicsWorld(const PhysicsWorld*);

            float getGraphicsDtMs() const;
            float getPhysicsDtMs() const;
            float getUsedVideoMemoryGB() const;
            float getTotalVideoMemoryGB() const;
            float getUsedMemoryGB() const;
            float getTotalMemoryGB() const;

            bool refresh();

        private:
            static constexpr unsigned int REFRESH_RATE_MS = 250;

            const Scene& scene;
            const PhysicsWorld* physicsWorld;

            float graphicsTotalDtMs;
            float physicsTotalDtMs;

            float graphicsDtMs;
            float physicsDtMs;
            float usedVideoMemoryGB;
            float totalVideoMemoryGB;
            float usedMemoryGB;
            float totalMemoryGB;

            unsigned int metricsEventCount;
            std::chrono::high_resolution_clock::time_point metricsTextLastRefreshTime;

    };

}

