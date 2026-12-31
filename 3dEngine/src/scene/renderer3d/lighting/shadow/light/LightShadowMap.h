#pragma once

#include <vector>
#include <memory>
#include <bitset>

#include "graphics/api/GraphicsApi.h"
#include "scene/renderer3d/lighting/shadow/light/LightSplitShadowMap.h"
#include "scene/renderer3d/lighting/light/Light.h"
#include "scene/renderer3d/model/Model.h"
#include "scene/renderer3d/model/culler/ModelOcclusionCuller.h"
#include "scene/renderer3d/model/displayer/ModelSetDisplayer.h"

namespace urchin {

    class ShadowModelShaderVariable;

    class LightShadowMap final : public Observer {
        public:
            LightShadowMap(bool, Light&, const ModelOcclusionCuller&, float, unsigned int, unsigned int);
            ~LightShadowMap() override;

            void notify(Observable*, int) override;

            void onLightAffectedZoneUpdated() const;
            void onSplitFrustumUpdated(const std::vector<SplitFrustum>&) const;

            Light& getLight() const;
            const ModelOcclusionCuller& getModelOcclusionCuller() const;
            float getShadowViewDistance() const;
            unsigned int getNumberSplitShadowMaps() const;
            unsigned int getShadowMapSize() const;
            const std::shared_ptr<Texture>& getShadowMapTexture() const;

            const std::vector<std::unique_ptr<LightSplitShadowMap>>& getLightSplitShadowMaps() const;

            bool preLoadModel(Model*) const;
            void removeModel(Model* model);
            void updateVisibleModels();

            std::bitset<8> renderModels(uint32_t, unsigned int, unsigned int);

        private:
            std::bitset<8> computeLayersWithCastersChanged();
            void updateShadowCasters();
            std::bitset<8> computeLayersToRefresh() const;
            void observeModel(Model&);
            void unobserveModel(Model&);

            Light& light;
            const ModelOcclusionCuller& modelOcclusionCuller;
            float shadowViewDistance;
            unsigned int shadowMapResolution;

            std::vector<std::unique_ptr<LightSplitShadowMap>> lightSplitShadowMaps;
            std::unique_ptr<Model> defaultEmptyModel;
            EverGrowHashMap<Model*, std::bitset<8>> currentModelsToLayersMask;

            std::unique_ptr<OffscreenRender> renderTarget;
            std::unique_ptr<ModelSetDisplayer> shadowModelSetDisplayer;

            //shadow map cache data
            std::bitset<8> outdatedLayers;
            EverGrowHashMap<Model*, std::bitset<8>> displayedModelsToLayersMask;
            std::vector<Matrix4<float>> renderedLightProjectionViewMatrices;
    };

}
