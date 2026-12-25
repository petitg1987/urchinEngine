#include <cmath>
#include <stdexcept>
#include <string>
#include <ranges>
#include <cstring>

#include "scene/renderer3d/lighting/shadow/ShadowManager.h"
#include "scene/renderer3d/lighting/shadow/light/LightSplitShadowMap.h"
#include "scene/renderer3d/lighting/shadow/OffsetTextureGenerator.h"

namespace urchin {

    ShadowManager::ShadowManager(const Config& config, LightManager& lightManager, ModelOcclusionCuller& modelOcclusionCuller) :
            config(config),
            modelOcclusionCuller(modelOcclusionCuller),
            shadowInfo({}) {
        std::memset((void*)&shadowInfo, 0, sizeof(shadowInfo));

        checkConfig();

        lightManager.addObserver(this, LightManager::ADD_LIGHT);
        lightManager.addObserver(this, LightManager::REMOVE_LIGHT);

        emptyShadowMapTexture = Texture::buildEmptyArrayGreyscale32Bits("empty shadow map");
        updateShadowMapOffsets();
    }

    void ShadowManager::setupDeferredSecondPassRenderer(const std::shared_ptr<GenericRendererBuilder>& deferredSecondPassRendererBuilder, uint32_t projViewMatricesUniformBinding,
            uint32_t shadowMapInfoUniformBinding) {
        std::size_t maxMatricesLightProjectionViewSize = (std::size_t)(getMaxLightsWithShadow()) * getMaxSplitShadowMaps();
        lightProjectionViewMatrices.resize(maxMatricesLightProjectionViewSize, Matrix4<float>{});

        shadowInfo.splitData = {};
        shadowInfo.offsetSampleCount = (int)(config.blurFilterBoxSize * config.blurFilterBoxSize);

        deferredSecondPassRendererBuilder
                ->addUniformData(projViewMatricesUniformBinding, maxMatricesLightProjectionViewSize * sizeof(Matrix4<float>), lightProjectionViewMatrices.data())
                ->addUniformData(shadowMapInfoUniformBinding, sizeof(shadowInfo), &shadowInfo);
    }

    void ShadowManager::onCameraProjectionUpdate(const Camera&) const {
        //nothing to update
    }

    void ShadowManager::notify(Observable* observable, int notificationType) {
        if (auto *lightManager = dynamic_cast<LightManager*>(observable)) {
            Light* light = lightManager->getLastUpdatedLight();
            if (notificationType == LightManager::ADD_LIGHT) {
                light->addObserver(this, Light::PRODUCE_SHADOW);
                if (light->isProduceShadow()) {
                    addOrReplaceShadowLight(*light);
                }
            } else if (notificationType == LightManager::REMOVE_LIGHT) {
                light->removeObserver(this, Light::PRODUCE_SHADOW);
                if (light->isProduceShadow()) {
                    removeShadowLight(*light);
                }
            }
        } else if (auto* light = dynamic_cast<Light*>(observable)) {
            if (notificationType == Light::AFFECTED_ZONE_UPDATED) {
                if (lightShadowMaps.contains(light)) {
                    getLightShadowMap(light).onLightAffectedZoneUpdated();
                }
            } else if (notificationType == Light::PRODUCE_SHADOW) {
                if (light->isProduceShadow()) {
                    addOrReplaceShadowLight(*light);
                } else {
                    removeShadowLight(*light);
                }
            }
        }
    }

    unsigned int ShadowManager::getMaxLightsWithShadow() const {
        return getConfig().maxLightsWithShadow;
    }

    unsigned int ShadowManager::getMaxSplitShadowMaps() const {
        return std::max(std::max(1u /* spot */, 6u /* omnidirectional */), getConfig().nbSunSplitShadowMaps);
    }

    float ShadowManager::getShadowMapNormalBiasConstantFactor() const {
        return 2.0f; //normal offset bias expressed in shadow texels
    }

    float ShadowManager::getShadowMapNormalBiasSlopeFactor() const {
        return 3.0f; //additional normal offset bias expressed in shadow texels at grazing light angles
    }

    unsigned int ShadowManager::getShadowMapOffsetTexSize() const {
        return SHADOW_MAP_OFFSET_TEX_SIZE;
    }

    void ShadowManager::updateConfig(const Config& config) {
        if (this->config.blurFilterBoxSize != config.blurFilterBoxSize ||
                this->config.maxLightsWithShadow != config.maxLightsWithShadow ||
                this->config.nbSunSplitShadowMaps != config.nbSunSplitShadowMaps ||
                this->config.sunShadowMapResolution != config.sunShadowMapResolution ||
                this->config.sunShadowViewDistance != config.sunShadowViewDistance ||
                this->config.omniOrSpotShadowMapResolution != config.omniOrSpotShadowMapResolution) {
            bool nbMaxLightWithShadowUpdated = this->config.maxLightsWithShadow != config.maxLightsWithShadow;
            bool nbSunSplitShadowMapUpdated = this->config.nbSunSplitShadowMaps != config.nbSunSplitShadowMaps;
            bool blurFilterUpdated = this->config.blurFilterBoxSize != config.blurFilterBoxSize;

            this->config = config;
            checkConfig();

            updateShadowLights();
            if (nbMaxLightWithShadowUpdated) {
                notifyObservers(this, NUMBER_LIGHTS_WITH_SHADOW_UPDATE);
            }
            if (nbSunSplitShadowMapUpdated) {
                notifyObservers(this, NUMBER_SPLIT_SHADOW_MAPS_UPDATE);
            }
            if (blurFilterUpdated) {
                updateShadowMapOffsets();
            }
        }
    }

    const ShadowManager::Config& ShadowManager::getConfig() const {
        return config;
    }

    void ShadowManager::checkConfig() const {
        if (config.maxLightsWithShadow > LIGHTS_WITH_SHADOW_SHADER_LIMIT) {
            throw std::invalid_argument("Number of lights with shadow maps must be <= " + std::to_string(LIGHTS_WITH_SHADOW_SHADER_LIMIT) + ". Value: " + std::to_string(config.maxLightsWithShadow));
        } else if (config.nbSunSplitShadowMaps > SPLIT_SHADOW_MAPS_SHADER_LIMIT) {
            throw std::invalid_argument("Number of sun shadow maps must be <= " + std::to_string(SPLIT_SHADOW_MAPS_SHADER_LIMIT) + ". Value: " + std::to_string(config.nbSunSplitShadowMaps));
        } else if (config.blurFilterBoxSize == 0) {
            throw std::invalid_argument("Size of the blur filter box must be greater or equal to 1. Value: " + std::to_string(config.blurFilterBoxSize));
        }
    }

    const std::shared_ptr<Texture>& ShadowManager::getEmptyShadowMapTexture() const {
        return emptyShadowMapTexture;
    }

    bool ShadowManager::preLoadModel(Model* model) const {
        bool modelLoaded = false;
        for (const std::unique_ptr<LightShadowMap>& lightShadowMap : std::views::values(lightShadowMaps)) {
            if (lightShadowMap->preLoadModel(model)) {
                modelLoaded = true;
            }
        }
        return modelLoaded;
    }

    void ShadowManager::removeModel(Model* model) const {
        for (const std::unique_ptr<LightShadowMap>& lightShadowMap : std::views::values(lightShadowMaps)) {
            lightShadowMap->removeModel(model);
        }
    }

    const LightShadowMap& ShadowManager::getLightShadowMap(const Light* light) const {
        auto itFind = lightShadowMaps.find(light);
        if (itFind == lightShadowMaps.end()) {
            throw std::runtime_error("No light shadow map found for this light.");
        }

        return *itFind->second;
    }

    void ShadowManager::updateVisibleLightsAndModels(const Frustum<float>& frustum, const Point3<float>& cameraPosition, std::span<Light* const> sceneVisibleLights) {
        ScopeProfiler sp(Profiler::graphic(), "smUpVisModel");

        //update split frustum
        updateSplitFrustum(frustum);

        //determine lights having shadow to compute
        visibleLightsWithShadow.clear();
        std::ranges::copy_if(sceneVisibleLights, std::back_inserter(visibleLightsWithShadow), [](const Light* l) { return l->isProduceShadow(); });
        std::ranges::sort(visibleLightsWithShadow, [cameraPosition](const Light* light1, const Light* light2) {
            const bool light1IsSun = light1->getLightType() == Light::LightType::SUN;
            const bool light2IsSun = light2->getLightType() == Light::LightType::SUN;
            if (light1IsSun != light2IsSun) {
                return light1IsSun; //sun sorted first
            } else if (light1IsSun && light2IsSun) {
                //Sort lights by their memory address to make sure that the lights producing shadow are often in same order.
                //Thus, the shadow textures positions/index in shader don't need to be updated at each frame in ShadowManager#loadShadowMaps().
                return light1 > light2;
            }
            return light1->getPosition().squareDistance(cameraPosition) < light2->getPosition().squareDistance(cameraPosition); //closest omni/spot sorted first
        });
        visibleLightsWithShadow.resize(std::min((std::size_t)config.maxLightsWithShadow, visibleLightsWithShadow.size()));

        //update models for visible lights with shadow
        for (Light* visibleLightWithShadow : visibleLightsWithShadow) {
            lightShadowMaps.find(visibleLightWithShadow)->second->updateVisibleModels();
        }
    }

    const std::vector<Light*>& ShadowManager::getVisibleLightsWithShadow() const {
        return visibleLightsWithShadow;
    }

    void ShadowManager::updateShadowMapOffsets() {
        shadowMapOffsetTexture = OffsetTextureGenerator(getShadowMapOffsetTexSize(), config.blurFilterBoxSize).getOffsetTexture();
    }

    void ShadowManager::addOrReplaceShadowLight(Light& light) {
        ScopeProfiler sp(Profiler::graphic(), "addShadowLight");

        removeShadowLight(light);

        light.addObserver(this, Light::AFFECTED_ZONE_UPDATED);

        if (light.getLightType() == Light::LightType::SUN) {
            lightShadowMaps[&light] = std::make_unique<LightShadowMap>(false, light, modelOcclusionCuller, config.sunShadowViewDistance, config.sunShadowMapResolution, config.nbSunSplitShadowMaps);
        } else if (light.getLightType() == Light::LightType::OMNIDIRECTIONAL) {
            lightShadowMaps[&light] = std::make_unique<LightShadowMap>(false, light, modelOcclusionCuller, -1.0f, config.omniOrSpotShadowMapResolution, 6);
        } else if (light.getLightType() == Light::LightType::SPOT) {
            lightShadowMaps[&light] = std::make_unique<LightShadowMap>(false, light, modelOcclusionCuller, -1.0f, config.omniOrSpotShadowMapResolution, 1);
        } else {
            throw std::runtime_error("Shadow not supported for light of type: " + std::to_string((int)light.getLightType()));
        }
    }

    void ShadowManager::removeShadowLight(Light& light) {
        if (lightShadowMaps.erase(&light) != 0) {
            light.removeObserver(this, Light::AFFECTED_ZONE_UPDATED);
        }
    }

    /**
     * Updates lights data which producing shadows
     */
    void ShadowManager::updateShadowLights() {
        std::vector<Light*> allLights;
        allLights.reserve(lightShadowMaps.size());
        for (const std::unique_ptr<LightShadowMap>& lightShadowMap : std::views::values(lightShadowMaps)) {
            allLights.emplace_back(&lightShadowMap->getLight());
        }

        for (Light* light : allLights) {
            addOrReplaceShadowLight(*light);
        }
    }

    void ShadowManager::updateSplitFrustum(const Frustum<float>& frustum) {
        splitFrustums.clear();
        constexpr float ADJUSTMENT_EXPONENT = 1.8f; //1.0 = linear distribution, >1.0 = exponential distribution
        float previousSplitDistance = 0.0f;
        for (unsigned int i = 0; i < config.nbSunSplitShadowMaps; ++i) {
            float linearSplitPerc = (((float)i) + 1.0f) / (float)config.nbSunSplitShadowMaps;
            float splitPerc = std::pow(linearSplitPerc, ADJUSTMENT_EXPONENT);
            float splitDistance = config.sunShadowViewDistance * splitPerc;

            splitFrustums.emplace_back(frustum.splitFrustum(previousSplitDistance, splitDistance));

            previousSplitDistance = splitDistance;
        }
        #ifdef URCHIN_DEBUG
            assert(MathFunction::isEqual(config.sunShadowViewDistance, previousSplitDistance, 0.01f));
        #endif

        for (const std::unique_ptr<LightShadowMap>& lightShadowMap : std::views::values(lightShadowMaps)) {
            if (lightShadowMap->getLight().getLightType() == Light::LightType::SUN) {
                lightShadowMap->onSplitFrustumUpdated(splitFrustums);
            }
        }
    }

    void ShadowManager::updateShadowMaps(uint32_t frameCount, unsigned int numDependenciesToShadowMaps) const {
        ScopeProfiler sp(Profiler::graphic(), "updateShadowMap");

        unsigned int renderingOrder = 0;
        for (const Light* visibleLight : visibleLightsWithShadow) {
            if (visibleLight->isProduceShadow()) {
                const auto& lightShadowMap = lightShadowMaps.find(visibleLight)->second;
                lightShadowMap->renderModels(frameCount, numDependenciesToShadowMaps, renderingOrder);
            }
        }
    }

    void ShadowManager::loadShadowMaps(GenericRenderer& deferredSecondPassRenderer, uint32_t viewProjMatricesUniformBinding, uint32_t shadowMapInfoUniformBinding,
            uint32_t texUniformBinding, uint32_t offsetTexUniformBinding) {
        //shadow map texture
        std::size_t shadowLightIndex = 0;
        for (const Light* lightWithShadow : visibleLightsWithShadow) {
            const auto& lightShadowMap = lightShadowMaps.find(lightWithShadow)->second;

            if (deferredSecondPassRenderer.getUniformTextureReader(texUniformBinding, shadowLightIndex)->getTexture() != lightShadowMap->getShadowMapTexture().get()) {
                //Info: anisotropy is disabled because it's causing artifact on AMD GPU
                // Artifact: https://computergraphics.stackexchange.com/questions/5146/cascaded-shadow-maps-seams-between-cascades
                // Solution: https://learn.microsoft.com/fr-be/windows/win32/dxtecharts/cascaded-shadow-maps?redirectedfrom=MSDN
                TextureParam textureParam = TextureParam::build(TextureParam::ReadMode::EDGE_CLAMP, TextureParam::ReadQuality::LINEAR, TextureParam::Anisotropy::NO_ANISOTROPY);
                deferredSecondPassRenderer.updateUniformTextureReaderArray(texUniformBinding, shadowLightIndex, TextureReader::build(lightShadowMap->getShadowMapTexture(), std::move(textureParam)));
            }

            unsigned int maxSplitShadowMaps = getMaxSplitShadowMaps();
            for (unsigned int splitShadowMapIndex = 0; splitShadowMapIndex < maxSplitShadowMaps; ++splitShadowMapIndex) {
                std::size_t matrixIndex = shadowLightIndex * maxSplitShadowMaps + splitShadowMapIndex;
                if (lightShadowMap->getLightSplitShadowMaps().size() > splitShadowMapIndex) {
                    const std::unique_ptr<LightSplitShadowMap>& lightSplitShadowMap = lightShadowMap->getLightSplitShadowMaps()[splitShadowMapIndex];
                    lightProjectionViewMatrices[matrixIndex] = lightSplitShadowMap->getLightProjectionViewMatrix();
                } else {
                    lightProjectionViewMatrices[matrixIndex] = Matrix4<float>();
                }
            }

            shadowLightIndex++;
        }

        for (auto i = (unsigned int)shadowLightIndex; i < getMaxLightsWithShadow(); ++i) {
            if (deferredSecondPassRenderer.getUniformTextureReader(texUniformBinding, i)->getTexture() != getEmptyShadowMapTexture().get()) {
                //when a shadow light is removed or moved of position: reset the texture to an empty one to free the texture memory
                deferredSecondPassRenderer.updateUniformTextureReaderArray(texUniformBinding, i, TextureReader::build(getEmptyShadowMapTexture(), TextureParam::buildNearest()));
            }
        }

        //uniform data
        deferredSecondPassRenderer.updateUniformData(viewProjMatricesUniformBinding, lightProjectionViewMatrices.data());

        for (std::size_t splitShadowMapIndex = 0; splitShadowMapIndex < (std::size_t)config.nbSunSplitShadowMaps; ++splitShadowMapIndex) {
            shadowInfo.splitData[splitShadowMapIndex] = Point4(splitFrustums[splitShadowMapIndex].getBoundingSphere().getCenterOfMass(), splitFrustums[splitShadowMapIndex].getBoundingSphere().getRadius());
        }
        shadowInfo.offsetSampleCount = (int)(config.blurFilterBoxSize * config.blurFilterBoxSize);
        deferredSecondPassRenderer.updateUniformData(shadowMapInfoUniformBinding, &shadowInfo);

        //shadow map offset texture
        if (deferredSecondPassRenderer.getUniformTextureReader(offsetTexUniformBinding)->getTexture() != shadowMapOffsetTexture.get()) {
            deferredSecondPassRenderer.updateUniformTextureReader(offsetTexUniformBinding, TextureReader::build(shadowMapOffsetTexture, TextureParam::buildNearest()));
        }
    }

}
