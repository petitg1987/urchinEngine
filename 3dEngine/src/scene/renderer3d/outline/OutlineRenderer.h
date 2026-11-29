#pragma once

#include <memory>
#include <span>
#include <vector>

#include "scene/renderer3d/camera/Camera.h"
#include "scene/renderer3d/model/displayer/ModelSetDisplayer.h"
#include "graphics/api/GraphicsApi.h"

namespace urchin {

    class OutlineRenderer {
        public:
            explicit OutlineRenderer(bool);

            void setColor(const Vector3<float>&);
            const Vector3<float>& getColor() const;
            void setThickness(float);
            float getThickness() const;

            void refreshRenderer(unsigned int, unsigned int);
            const std::shared_ptr<Texture>& getOutlineMaskTexture() const;

            void replaceAllModels(std::span<Model* const>);
            void removeModel(Model*) const;
            bool hasOutlinedModels() const;

            void updateOutlineMask(uint32_t, unsigned int, const Camera&) const;

            void setupDeferredSecondPassRenderer(const std::shared_ptr<GenericRendererBuilder>&, uint32_t) const;
            void loadOutlineData(GenericRenderer&, uint32_t);

        private:
            bool isTestMode;
            Vector3<float> color;
            float thickness; //in pixels for a scene height of 1080 pixels

            std::shared_ptr<Texture> outlineMaskTexture;
            std::unique_ptr<OffscreenRender> renderTarget;
            std::unique_ptr<ModelSetDisplayer> modelSetDisplayer;
            std::vector<Model*> outlinedModels;

            struct OutlineData {
                alignas(4) UgBool32 hasOutline;
                alignas(4) float thickness;
                alignas(16) Vector4<float> color;
            } outlineData;
    };

}
