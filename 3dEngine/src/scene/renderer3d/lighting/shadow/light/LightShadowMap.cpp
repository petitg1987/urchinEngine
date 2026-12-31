#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <utility>
#include <cstring>

#include "scene/renderer3d/lighting/shadow/light/LightShadowMap.h"
#include "scene/renderer3d/lighting/shadow/light/LightSplitShadowMap.h"
#include "scene/renderer3d/lighting/shadow/light/ShadowMeshFilter.h"
#include "scene/renderer3d/lighting/shadow/display/ModelShadowSunShaderVariable.h"
#include "scene/renderer3d/lighting/shadow/display/ModelShadowOmnidirectionalShaderVariable.h"
#include "scene/renderer3d/lighting/shadow/display/ModelShadowSpotShaderVariable.h"
#include "scene/renderer3d/lighting/light/Light.h"
#include "scene/renderer3d/model/builder/ModelBuilder.h"

namespace urchin {

    LightShadowMap::LightShadowMap(bool isTestMode, Light& light, const ModelOcclusionCuller& modelOcclusionCuller, float shadowViewDistance, unsigned int shadowMapResolution, unsigned int nbSplitShadowMaps) :
            light(light),
            modelOcclusionCuller(modelOcclusionCuller),
            shadowViewDistance(shadowViewDistance),
            shadowMapResolution(shadowMapResolution),
            defaultEmptyModel(ModelBuilder().newEmptyModel("defaultEmptyShadowModel")),
            currentModelsToLayersMask(EverGrowHashMap<Model*, std::bitset<8>>()),
            outdatedLayers(std::bitset<8>().set()),
            displayedModelsToLayersMask(EverGrowHashMap<Model*, std::bitset<8>>()) {

        if (nbSplitShadowMaps > ShadowManager::SPLIT_SHADOW_MAPS_SHADER_LIMIT) {
            throw std::invalid_argument("Number of split shadow maps must be <= " + std::to_string(ShadowManager::SPLIT_SHADOW_MAPS_SHADER_LIMIT) + ". Value: " + std::to_string(nbSplitShadowMaps));
        }

        for (unsigned int i = 0; i < nbSplitShadowMaps; ++i) { //First split is the split nearest to the eye for sunlight.
            lightSplitShadowMaps.push_back(std::make_unique<LightSplitShadowMap>(i, this));
        }

        renderTarget = std::make_unique<OffscreenRender>("SM - " + light.getLightTypeName() + " (" + light.getName() + ")", isTestMode, RenderTarget::SHARED_DEPTH_ATTACHMENT);
        renderTarget->setOutputSize(shadowMapResolution, shadowMapResolution, nbSplitShadowMaps, true);
        renderTarget->initialize();

        std::vector variablesDescriptions = {sizeof(nbSplitShadowMaps)};
        auto shaderConstants = std::make_unique<ShaderConstants>(variablesDescriptions, &nbSplitShadowMaps);
        shadowModelSetDisplayer = std::make_unique<ModelSetDisplayer>(DisplayMode::DEPTH_ONLY_MODE);
        shadowModelSetDisplayer->setupMeshFilter(std::make_unique<ShadowMeshFilter>());
        if (light.getLightType() == Light::LightType::SUN) {
            shadowModelSetDisplayer->setupShader("modelShadowMapSun.vert.spv", "modelShadowMap.frag.spv", std::move(shaderConstants));
            shadowModelSetDisplayer->setupCustomShaderVariable(std::make_unique<ModelShadowSunShaderVariable>(this));
            shadowModelSetDisplayer->setupLayerIndexDataInShader(true);
            shadowModelSetDisplayer->initialize(*renderTarget);
        } else if (light.getLightType() == Light::LightType::OMNIDIRECTIONAL) {
            shadowModelSetDisplayer->setupShader("modelShadowMapOmnidirectional.vert.spv", "modelShadowMap.frag.spv", std::move(shaderConstants));
            shadowModelSetDisplayer->setupCustomShaderVariable(std::make_unique<ModelShadowOmnidirectionalShaderVariable>(this));
            shadowModelSetDisplayer->setupLayerIndexDataInShader(true);
            shadowModelSetDisplayer->initialize(*renderTarget);
        } else if (light.getLightType() == Light::LightType::SPOT) {
            shadowModelSetDisplayer->setupShader("modelShadowMapSpot.vert.spv", "modelShadowMap.frag.spv", std::move(shaderConstants));
            shadowModelSetDisplayer->setupCustomShaderVariable(std::make_unique<ModelShadowSpotShaderVariable>(this));
            shadowModelSetDisplayer->setupLayerIndexDataInShader(false);
            shadowModelSetDisplayer->initialize(*renderTarget);
        } else {
            throw std::runtime_error("Unknown light type to setup shadow model set displayer: " + std::to_string((int)light.getLightType()));
        }
    }

    LightShadowMap::~LightShadowMap() {
        for (const auto& displayedModelToLayersMask : displayedModelsToLayersMask) {
            unobserveModel(*displayedModelToLayersMask.key);
        }
    }

    void LightShadowMap::notify(Observable* observable, int notificationType) {
        if (auto* model = dynamic_cast<Model*>(observable)) {
            if (notificationType == Model::TRANSFORM_UPDATED
                    || notificationType == Model::MESH_VERTICES_UPDATED
                    || notificationType == Model::MATERIAL_UPDATED
                    || notificationType == Model::MODEL_PROPERTIES_UPDATED) {
                const std::bitset<8>* displayedLayersMask = displayedModelsToLayersMask.find(model);
                assert(displayedLayersMask);
                outdatedLayers |= *displayedLayersMask; //if the model reaches new layers: they are added in 'updateVisibleModels'
            }
        }
    }

    void LightShadowMap::onLightAffectedZoneUpdated() const {
        for (const auto& lightSplitShadowMap : lightSplitShadowMaps) {
            lightSplitShadowMap->onLightAffectedZoneUpdated();
        }
    }

    void LightShadowMap::onSplitFrustumUpdated(const std::vector<SplitFrustum>& splitFrustums) const {
        assert(splitFrustums.size() == lightSplitShadowMaps.size());
        for (std::size_t i = 0; i < lightSplitShadowMaps.size(); ++i) {
            lightSplitShadowMaps[i]->onSplitFrustumUpdated(splitFrustums[i]);
        }
    }

    Light& LightShadowMap::getLight() const {
        return light;
    }

    const ModelOcclusionCuller& LightShadowMap::getModelOcclusionCuller() const {
        return modelOcclusionCuller;
    }

    float LightShadowMap::getShadowViewDistance() const {
        return shadowViewDistance;
    }

    unsigned int LightShadowMap::getNumberSplitShadowMaps() const {
        return (unsigned int)lightSplitShadowMaps.size();
    }

    unsigned int LightShadowMap::getShadowMapSize() const {
        return shadowMapResolution;
    }

    const std::shared_ptr<Texture>& LightShadowMap::getShadowMapTexture() const {
        return renderTarget->getDepthTexture();
    }

    /**
     * @return Light split shadow maps. First split in the vector is the split nearest to the eye.
     */
    const std::vector<std::unique_ptr<LightSplitShadowMap>>& LightShadowMap::getLightSplitShadowMaps() const {
        return lightSplitShadowMaps;
    }

    bool LightShadowMap::preLoadModel(Model* model) const {
        bool isShadowCaster =  std::ranges::any_of(lightSplitShadowMaps, [&model](const auto& lightSplitShadowMap) {
            return lightSplitShadowMap->isShadowCasterInLightScope(*model);
        });

        return isShadowCaster && shadowModelSetDisplayer->preLoadModel(model);
    }

    void LightShadowMap::removeModel(Model* model) {
        shadowModelSetDisplayer->unregisterModel(model);

        const std::bitset<8>* displayedLayersMask = displayedModelsToLayersMask.find(model);
        if (displayedLayersMask) {
            outdatedLayers |= *displayedLayersMask;
            displayedModelsToLayersMask.erase(model);
            unobserveModel(*model);
        }
    }

    void LightShadowMap::updateVisibleModels() {
        ScopeProfiler sp(Profiler::graphic(), "smUpModels");

        currentModelsToLayersMask.clear();
        std::size_t layerIndex = 0;
        for (auto& lightSplitShadowMap : lightSplitShadowMaps) {
            std::span<Model* const> modelsBySplit = lightSplitShadowMap->retrieveVisibleModels();

            for (Model* const model : modelsBySplit) {
                std::bitset<8>* foundLayersMask = currentModelsToLayersMask.find(model);
                if (foundLayersMask == nullptr) {
                    currentModelsToLayersMask.insert(model, std::bitset<8>(1 << layerIndex));
                } else {
                    foundLayersMask->set(layerIndex);
                }
            }
            layerIndex++;
        }

        if (currentModelsToLayersMask.isEmpty()) { //At least one model is required to have the shadow map in correct layout (VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL)
            currentModelsToLayersMask.insert(defaultEmptyModel.get(), std::bitset<8>(255));
        }

        outdatedLayers |= computeLayersWithCastersChanged();
        if (outdatedLayers.any()) {
            updateShadowCasters();

            shadowModelSetDisplayer->resetModelsToDisplay();
            for (const auto& modelToLayersMask : displayedModelsToLayersMask) {
                shadowModelSetDisplayer->addModelToDisplay(modelToLayersMask.key, modelToLayersMask.value);
            }
        }
    }

    std::bitset<8> LightShadowMap::computeLayersWithCastersChanged() {
        std::bitset<8> changedLayers;
        for (const auto& displayedModelToLayersMask : displayedModelsToLayersMask) {
            const std::bitset<8>* currentLayersMask = currentModelsToLayersMask.find(displayedModelToLayersMask.key);
            changedLayers |= currentLayersMask ? (displayedModelToLayersMask.value ^ *currentLayersMask) : displayedModelToLayersMask.value;
        }
        for (const auto& currentModelToLayersMask : currentModelsToLayersMask) {
            if (displayedModelsToLayersMask.find(currentModelToLayersMask.key) == nullptr) {
                changedLayers |= currentModelToLayersMask.value;
            }
        }
        return changedLayers;
    }

    void LightShadowMap::updateShadowCasters() {
        for (const auto& displayedModelToLayersMask : displayedModelsToLayersMask) {
            if (currentModelsToLayersMask.find(displayedModelToLayersMask.key) == nullptr) {
                unobserveModel(*displayedModelToLayersMask.key);
            }
        }
        for (const auto& currentModelToLayersMask : currentModelsToLayersMask) {
            if (displayedModelsToLayersMask.find(currentModelToLayersMask.key) == nullptr) {
                observeModel(*currentModelToLayersMask.key);
            }
        }

        displayedModelsToLayersMask = std::move(currentModelsToLayersMask);
    }

    std::bitset<8> LightShadowMap::computeLayersToRefresh() const {
        std::bitset<8> layersToRefresh;
        for (std::size_t i = 0; i < lightSplitShadowMaps.size(); ++i) {
            bool isLayerOutdated = outdatedLayers.test(i)
                    || renderedLightProjectionViewMatrices.size() != lightSplitShadowMaps.size()
                    || std::memcmp(&renderedLightProjectionViewMatrices[i], &lightSplitShadowMaps[i]->getLightProjectionViewMatrix(), sizeof(Matrix4<float>)) != 0;
            layersToRefresh.set(i, isLayerOutdated);
        }
        return layersToRefresh;
    }

    void LightShadowMap::observeModel(Model& model) {
        model.addObserver(this, Model::TRANSFORM_UPDATED);
        model.addObserver(this, Model::MESH_VERTICES_UPDATED);
        model.addObserver(this, Model::MATERIAL_UPDATED);
        model.addObserver(this, Model::MODEL_PROPERTIES_UPDATED);
    }

    void LightShadowMap::unobserveModel(Model& model) {
        model.removeObserver(this, Model::MODEL_PROPERTIES_UPDATED);
        model.removeObserver(this, Model::MATERIAL_UPDATED);
        model.removeObserver(this, Model::MESH_VERTICES_UPDATED);
        model.removeObserver(this, Model::TRANSFORM_UPDATED);
    }

    std::bitset<8> LightShadowMap::renderModels(uint32_t frameCount, unsigned int numDependenciesToShadowMaps, unsigned int renderingOrder) {
        std::bitset<8> layersToRefresh = computeLayersToRefresh();
        if (layersToRefresh.none()) {
            return layersToRefresh;
        }

        renderTarget->disableAllProcessors();
        shadowModelSetDisplayer->prepareRendering(renderingOrder, Matrix4<float>() /* not used for shadow */);
        if (!renderTarget->isTestMode()) {
            renderTarget->updateLayersToRefresh(layersToRefresh);
            renderTarget->render(frameCount, numDependenciesToShadowMaps);
        }

        outdatedLayers.reset();
        renderedLightProjectionViewMatrices.clear();
        for (const std::unique_ptr<LightSplitShadowMap>& lightSplitShadowMap : lightSplitShadowMaps) {
            renderedLightProjectionViewMatrices.push_back(lightSplitShadowMap->getLightProjectionViewMatrix());
        }

        return layersToRefresh;
    }
}
