#include <cstring>
#include <optional>

#include "scene/renderer3d/Renderer3d.h"
#include "scene/renderer3d/FirstPassModelShaderVariable.h"
#include "scene/renderer3d/OpaqueMeshFilter.h"
#include "graphics/render/shader/ShaderBuilder.h"
#include "graphics/render/GenericRendererBuilder.h"

namespace urchin {

    //debug parameters
    constexpr auto DEBUG_DISPLAY_DEPTH_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_ALBEDO_EMISSIVE_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_NORMAL_AMBIENT_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_MATERIAL_MASK_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_ILLUMINATED_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_TRANSPARENT_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_AMBIENT_OCCLUSION_BUFFER = False();
    constexpr auto DEBUG_DISPLAY_MODELS_OCCLUSION_CULLER_DATA = False();
    constexpr auto DEBUG_DISPLAY_MODELS_BOUNDING_BOX = False();
    constexpr auto DEBUG_DISPLAY_MODEL_BASE_BONES = False();
    constexpr auto DEBUG_DISPLAY_LIGHTS_OCTREE = False();

    Renderer3d::Renderer3d(float gammaFactor, RenderTarget& finalRenderTarget, std::shared_ptr<Camera> camera, const VisualConfig& visualConfig, I18nService& i18nService) :
            Renderer(gammaFactor),

            //scene properties
            finalRenderTarget(finalRenderTarget),
            sceneWidth(finalRenderTarget.getWidth()),
            sceneHeight(finalRenderTarget.getHeight()),
            paused(true),
            camera(std::move(camera)),
            renderingScale(visualConfig.getRenderingScale()),

            //deferred first pass
            deferredFirstPassRenderTarget(std::make_unique<OffscreenRender>("deferred rendering - first pass", finalRenderTarget.isTestMode(), RenderTarget::SHARED_DEPTH_ATTACHMENT)),
            modelOcclusionCuller(ModelOcclusionCuller()),
            fogContainer(FogContainer()),
            terrainContainer(TerrainContainer(visualConfig.getTerrainConfig(), *deferredFirstPassRenderTarget)),
            waterContainer(WaterContainer(*deferredFirstPassRenderTarget)),
            uiContainer(UiContainer(*deferredFirstPassRenderTarget, i18nService)),
            geometryContainer(GeometryContainer(*deferredFirstPassRenderTarget)),
            skyContainer(SkyContainer(*deferredFirstPassRenderTarget)),
            lightManager(LightManager()),
            ambientOcclusionManager(AmbientOcclusionManager(visualConfig.getAmbientOcclusionConfig(), finalRenderTarget.isTestMode())),
            shadowManager(ShadowManager(visualConfig.getShadowConfig(), lightManager, modelOcclusionCuller)),
            outlineRenderer(OutlineRenderer(finalRenderTarget.isTestMode())),

            //deferred second pass
            deferredSecondPassRenderTarget(std::make_unique<OffscreenRender>("deferred rendering - second pass", finalRenderTarget.isTestMode(), RenderTarget::NO_DEPTH_ATTACHMENT)),
            positioningData({}),
            sceneInfo({}),

            //post-processing
            antiAliasingApplier(AntiAliasingApplier(visualConfig.getAntiAliasingConfig(), finalRenderTarget.isTestMode())),
            isAntiAliasingActivated(visualConfig.isAntiAliasingActivated()),
            bloomEffectApplier(BloomEffectApplier(visualConfig.getBloomConfig(), finalRenderTarget.isTestMode())),
            reflectionApplier(ReflectionApplier(visualConfig.getReflectionConfig(), finalRenderTarget.isTestMode())),
            isReflectionActivated(visualConfig.isReflectionActivated()),
            transparentManager(TransparentManager(finalRenderTarget.isTestMode(), lightManager)),
            outputRenderer(OutputRenderer(finalRenderTarget, getGammaFactor())),

            //debug
            refreshDebugFramebuffers(true) {
        ScopeProfiler sp(Profiler::graphic(), "render3dInit");

        std::memset((void*)&positioningData, 0, sizeof(positioningData));
        std::memset((void*)&sceneInfo, 0, sizeof(sceneInfo));

        //scene properties
        assert(this->camera);
        this->camera->addObserver(this, Camera::PROJECTION_UPDATED);
        this->camera->initialize(sceneWidth, sceneHeight);

        //deferred passes
        ambientOcclusionManager.addObserver(this, AmbientOcclusionManager::AMBIENT_OCCLUSION_STRENGTH_UPDATE);
        shadowManager.addObserver(this, ShadowManager::NUMBER_LIGHTS_WITH_SHADOW_UPDATE);
        shadowManager.addObserver(this, ShadowManager::NUMBER_SPLIT_SHADOW_MAPS_UPDATE);

        sceneInfo.isShadowActivated = visualConfig.isShadowActivated() ? UG_TRUE : UG_FALSE;
        sceneInfo.isAmbientOcclusionActivated = visualConfig.isAmbientOcclusionActivated() ? UG_TRUE : UG_FALSE;

        createOrUpdateDeferredPasses();
    }

    void Renderer3d::onResize(unsigned int sceneWidth, unsigned int sceneHeight) {
        //scene properties
        this->sceneWidth = sceneWidth;
        this->sceneHeight = sceneHeight;

        //camera
        camera->onResize(sceneWidth, sceneHeight);

        createOrUpdateDeferredPasses();
    }

    void Renderer3d::notify(Observable* observable, int notificationType) {
        if (dynamic_cast<AmbientOcclusionManager*>(observable)) {
            if (notificationType == AmbientOcclusionManager::AMBIENT_OCCLUSION_STRENGTH_UPDATE) {
                createOrUpdateDeferredPasses();
            }
        } else if (dynamic_cast<ShadowManager*>(observable)) {
            if (notificationType == ShadowManager::NUMBER_LIGHTS_WITH_SHADOW_UPDATE || notificationType == ShadowManager::NUMBER_SPLIT_SHADOW_MAPS_UPDATE) {
                createOrUpdateDeferredPasses();
            }
        } else if (dynamic_cast<Camera*>(observable)) {
            if (notificationType == Camera::PROJECTION_UPDATED) {
                onCameraProjectionUpdate();
            }
        } else if (auto* model = dynamic_cast<Model*>(observable)) {
            if (notificationType == Model::ANIMATION_STARTED) {
                modelsAnimated.insert(model);
            } else if (notificationType == Model::BILLBOARDING_STARTED) {
                modelsBillboarding.insert(model);
            }
        }
    }

    const ModelOcclusionCuller& Renderer3d::getModelOcclusionCuller() const {
        return modelOcclusionCuller;
    }

    const ModelSetDisplayer& Renderer3d::getModelSetDisplayer() const {
        return *modelSetDisplayer;
    }

    FogContainer& Renderer3d::getFogContainer() {
        return fogContainer;
    }

    TerrainContainer& Renderer3d::getTerrainContainer() {
        return terrainContainer;
    }

    WaterContainer& Renderer3d::getWaterContainer() {
        return waterContainer;
    }

    UiContainer& Renderer3d::get3dUiContainer() {
        return uiContainer;
    }

    GeometryContainer& Renderer3d::getGeometryContainer() {
        return geometryContainer;
    }

    SkyContainer& Renderer3d::getSkyContainer() {
        return skyContainer;
    }

    LightManager& Renderer3d::getLightManager() {
        return lightManager;
    }

    void Renderer3d::activateShadow(bool isShadowActivated) {
        UgBool32 ugIsShadowActivated = isShadowActivated ? UG_TRUE : UG_FALSE;
        if (sceneInfo.isShadowActivated != ugIsShadowActivated) {
            sceneInfo.isShadowActivated = ugIsShadowActivated;
            createOrUpdateDeferredPasses();
        }
    }

    bool Renderer3d::isShadowActivated() const {
        return sceneInfo.isShadowActivated ? UG_TRUE : UG_FALSE;
    }

    ShadowManager& Renderer3d::getShadowManager() {
        return shadowManager;
    }

    void Renderer3d::activateAmbientOcclusion(bool isAmbientOcclusionActivated) {
        UgBool32 ugIsAmbientOcclusionActivated = isAmbientOcclusionActivated ? UG_TRUE : UG_FALSE;
        if (sceneInfo.isAmbientOcclusionActivated != ugIsAmbientOcclusionActivated) {
            sceneInfo.isAmbientOcclusionActivated = ugIsAmbientOcclusionActivated;
            createOrUpdateDeferredPasses();
        }
    }

    bool Renderer3d::isAmbientOcclusionActivated() const {
        return sceneInfo.isAmbientOcclusionActivated ? UG_TRUE : UG_FALSE;
    }

    AmbientOcclusionManager& Renderer3d::getAmbientOcclusionManager() {
        return ambientOcclusionManager;
    }

    TransparentManager& Renderer3d::getTransparentManager() {
        return transparentManager;
    }

    OutlineRenderer& Renderer3d::getOutlineRenderer() {
        return outlineRenderer;
    }

    void Renderer3d::activateAntiAliasing(bool isAntiAliasingActivated) {
        this->isAntiAliasingActivated = isAntiAliasingActivated;
    }

    AntiAliasingApplier& Renderer3d::getAntiAliasingApplier() {
        return antiAliasingApplier;
    }

    BloomEffectApplier& Renderer3d::getBloomEffectApplier() {
        return bloomEffectApplier;
    }

    void Renderer3d::activateReflection(bool isReflectionActivated) {
        this->isReflectionActivated = isReflectionActivated;
    }

    ReflectionApplier& Renderer3d::getReflectionApplier() {
        return reflectionApplier;
    }

    void Renderer3d::updateRenderingScale(float renderingScale) {
        if (this->renderingScale != renderingScale) {
            this->renderingScale = renderingScale;
            createOrUpdateDeferredPasses();
        }
    }

    void Renderer3d::applyUpdatedGammaFactor() {
        outputRenderer.onGammaFactorUpdate(getGammaFactor());
    }

    void Renderer3d::takeScreenshot(const std::string& filename, unsigned int width, unsigned int height) const {
        if (!lastRenderedSceneTexture) {
            throw std::runtime_error("Impossible to take a screenshot: no scene rendered yet");
        }
        CaptureService::instance().takeCapture(filename, *lastRenderedSceneTexture, width, height);
    }

    void Renderer3d::onCameraProjectionUpdate() {
        ScopeProfiler sp(Profiler::graphic(), "render3dProjUp");

        uiContainer.onCameraProjectionUpdate(*camera);
        shadowManager.onCameraProjectionUpdate(*camera);
        ambientOcclusionManager.onCameraProjectionUpdate(*camera);
        reflectionApplier.onCameraProjectionUpdate(*camera);
        transparentManager.onCameraProjectionUpdate(*camera);
        refreshDebugFramebuffers = true;
    }

    Camera& Renderer3d::getCamera() const {
        return *camera;
    }

    void Renderer3d::addModel(std::shared_ptr<Model> model) {
        if (model) {
            ScopeProfiler sp(Profiler::graphic(), "addModel");

            registerModelForAnimation(*model);
            registerModelForBillboarding(*model);
            modelOcclusionCuller.addModel(std::move(model));
        }
    }

    std::shared_ptr<Model> Renderer3d::removeModel(Model* model) {
        if (model) {
            shadowManager.removeModel(model);
            transparentManager.removeModel(model);
            modelSetDisplayer->unregisterModel(model);
            outlineRenderer.removeModel(model);
            unregisterModelForAnimation(*model);
            unregisterModelForBillboarding(*model);
            return modelOcclusionCuller.removeModel(model);
        }
        return {nullptr};
    }

    void Renderer3d::setModelVisibilityCustomFilter(std::shared_ptr<const ModelVisibilityCustomFilter> modelVisibilityCustomFilter) {
        modelOcclusionCuller.setModelVisibilityCustomFilter(std::move(modelVisibilityCustomFilter));
    }

    /**
     * Pre-warm the models. Pre-warming avoid low frame rate on the first frame.
     * This method must be called once all the models, the camera and the models visibility filters have been set up.
     */
    void Renderer3d::preWarmModels() {
        ScopeProfiler sp(Profiler::graphic(), "warmModels");

        updateScene(0.0f);
        postUpdateScene();
    }

    /**
     * Load on GPU models which are not displayed yet but which will be soon. This avoids a low frame rate on the frame where they become visible.
     * This method can be called at each frame with the same models: the loading is spread over the calls and the models already loaded are kept in memory.
     */
    void Renderer3d::preLoadModels(std::span<Model* const> models, unsigned int maxModelsToLoad) const {
        ScopeProfiler sp(Profiler::graphic(), "preLoadModels");

        BufferUploadBatch bufferUploadBatch;
        unsigned int modelsLoadedCount = 0;
        for (Model* model : models) {
            if (modelsLoadedCount >= maxModelsToLoad) {
                break;
            }
            bool opaqueLoaded = modelSetDisplayer->preLoadModel(model);
            bool transparentLoaded = transparentManager.preLoadModel(model);
            bool shadowLoaded = sceneInfo.isShadowActivated == UG_TRUE && shadowManager.preLoadModel(model);
            if (opaqueLoaded || transparentLoaded || shadowLoaded) {
                modelsLoadedCount++;
            }
        }
        bufferUploadBatch.flush();
    }

    bool Renderer3d::isPaused() const {
        return paused;
    }

    bool Renderer3d::onKeyPress(InputKey key) {
        bool propagateEvent = true;
        if (!paused) {
            propagateEvent = camera->onKeyPress(key);
            if (propagateEvent) {
                propagateEvent = uiContainer.onKeyPress(key);
            }
        }
        return propagateEvent;
    }

    bool Renderer3d::onKeyRelease(InputKey key) {
        bool propagateEvent = true;
        if (!paused) {
            propagateEvent = camera->onKeyRelease(key);
            if (propagateEvent) {
                propagateEvent = uiContainer.onKeyRelease(key);
            }
        }
        return propagateEvent;
    }

    bool Renderer3d::onChar(char32_t unicodeCharacter) {
        return uiContainer.onChar(unicodeCharacter);
    }

    bool Renderer3d::onMouseMove(double mouseX, double mouseY, double deltaMouseX, double deltaMouseY) {
        bool propagateEvent = true;
        if (!paused) {
            camera->onMouseMove(deltaMouseX, deltaMouseY); //ignore 'propagateEvent' on purpose: UI must stay aware of event even when camera move
            propagateEvent = uiContainer.onMouseMove(mouseX, mouseY, deltaMouseX, deltaMouseY);
        }
        return propagateEvent;
    }

    bool Renderer3d::onScroll(double offsetY) {
        return uiContainer.onScroll(offsetY);
    }

    bool Renderer3d::onGamepadAnalogInputUpdate(GamepadAnalogInput gamepadAnalogInput, float value) {
        //unlike the mouse move, store the value even when paused: avoid to keep a stale value when the stick is released during the pause
        camera->onGamepadAnalogInputUpdate(gamepadAnalogInput, value);
        return true;
    }

    void Renderer3d::onDisable() {
        camera->releaseGamepadInputs();
    }

    void Renderer3d::pause() {
        paused = true;
    }

    void Renderer3d::unpause() {
        paused = false;
    }

    void Renderer3d::prepareRendering(uint32_t frameCount, float dt, unsigned int& screenRenderingOrder) {
        ScopeProfiler sp(Profiler::graphic(), "pre3dRendering");

        if (!paused) {
            camera->refresh(dt);
        }
        updateScene(dt);

        unsigned int numDependenciesToFirstPassOutput = computeDependenciesToFirstPassOutput();
        renderDeferredFirstPass(frameCount, dt, numDependenciesToFirstPassOutput);

        unsigned int numDependenciesToSecondPassOutput = 2; //bloom pre-filter & bloom combine;
        numDependenciesToSecondPassOutput += DEBUG_DISPLAY_ILLUMINATED_BUFFER ? 1 : 0;
        renderDeferredSecondPass(frameCount, numDependenciesToSecondPassOutput);

        unsigned int numDependenciesToBloomCombineTexture = isReflectionActivated ? 2 /* reflection color & reflection combine */ : 1 /* transparent */;
        bloomEffectApplier.applyBloom(frameCount, numDependenciesToBloomCombineTexture);

        if (isReflectionActivated) {
            unsigned int numDependenciesToReflectionCombineTexture = 1; //transparent
            reflectionApplier.applyReflection(frameCount, numDependenciesToReflectionCombineTexture, *camera);
        }

        unsigned int numDependenciesToTransparentTextures = 1; //anti-aliasing OR output renderer
        transparentManager.drawTransparentModels(frameCount, numDependenciesToTransparentTextures, *camera);

        if (isAntiAliasingActivated) {
            unsigned int numDependenciesToAATexture = 1; //output renderer
            antiAliasingApplier.applyAntiAliasing(frameCount, numDependenciesToAATexture, *camera);
        }

        outputRenderer.render(screenRenderingOrder);
        lastRenderedSceneTexture = outputRenderer.getInputTexture();

        screenRenderingOrder++;
        renderDebugFramebuffers(screenRenderingOrder);

        postUpdateScene();
    }

    void Renderer3d::registerModelForAnimation(Model& model) {
        model.addObserver(this, Model::ANIMATION_STARTED);
        if (model.isAnimated()) {
            modelsAnimated.insert(&model);
        }
    }

    void Renderer3d::unregisterModelForAnimation(Model& model) {
        modelsAnimated.erase(&model);
        model.removeObserver(this, Model::ANIMATION_STARTED);
    }

    void Renderer3d::registerModelForBillboarding(Model& model) {
        model.addObserver(this, Model::BILLBOARDING_STARTED);
        if (model.isBillboardingEnabled()) {
            modelsBillboarding.insert(&model);
        }
    }

    void Renderer3d::unregisterModelForBillboarding(Model& model) {
        modelsBillboarding.erase(&model);
        model.removeObserver(this, Model::BILLBOARDING_STARTED);
    }

    void Renderer3d::createOrUpdateDeferredPasses() {
        unsigned int renderingSceneWidth = MathFunction::roundToUInt((float)sceneWidth * renderingScale);
        unsigned int renderingSceneHeight = MathFunction::roundToUInt((float)sceneHeight * renderingScale);

        //deferred first pass
        modelSetDisplayer = std::make_unique<ModelSetDisplayer>(DisplayMode::DEFAULT_MODE);
        modelSetDisplayer->setupShader("modelFirstPass.vert.spv", "modelFirstPass.frag.spv", std::unique_ptr<ShaderConstants>(nullptr));
        modelSetDisplayer->setupCustomShaderVariable(std::make_unique<FirstPassModelShaderVariable>(*camera, renderingSceneWidth, renderingSceneHeight));
        modelSetDisplayer->setupMeshFilter(std::make_unique<OpaqueMeshFilter>());
        modelSetDisplayer->initialize(*deferredFirstPassRenderTarget);

        albedoAndEmissiveTexture = Texture::buildNoData("albedo and emissive", renderingSceneWidth, renderingSceneHeight, VisualConfig::ALBEDO_AND_EMISSIVE_TEXTURE_FORMAT);
        normalAndAmbientTexture = Texture::buildNoData("normal and ambient", renderingSceneWidth, renderingSceneHeight, VisualConfig::NORMAL_AND_AMBIENT_TEXTURE_FORMAT);
        materialAndMaskTexture = Texture::buildNoData("material and mask", renderingSceneWidth, renderingSceneHeight, VisualConfig::MATERIAL_AND_MASK_TEXTURE_FORMAT);

        auto* deferredFirstPassOffscreenRender = static_cast<OffscreenRender*>(deferredFirstPassRenderTarget.get());
        deferredFirstPassOffscreenRender->resetOutput();
        deferredFirstPassOffscreenRender->addOutputTexture(albedoAndEmissiveTexture);
        deferredFirstPassOffscreenRender->addOutputTexture(normalAndAmbientTexture);
        deferredFirstPassOffscreenRender->addOutputTexture(materialAndMaskTexture);
        deferredFirstPassOffscreenRender->initialize();

        outlineRenderer.refreshRenderer(renderingSceneWidth, renderingSceneHeight);

        //deferred second pass
        illuminatedTexture = Texture::buildNoData("illuminated scene", renderingSceneWidth, renderingSceneHeight, VisualConfig::SCENE_HDR_TEXTURE_FORMAT);
        if (deferredSecondPassRenderTarget) {
            auto* deferredSecondPassOffscreenRender = static_cast<OffscreenRender*>(deferredSecondPassRenderTarget.get());
            deferredSecondPassOffscreenRender->resetOutput();
            deferredSecondPassOffscreenRender->addOutputTexture(illuminatedTexture);
            deferredSecondPassOffscreenRender->initialize();
        }

        createOrUpdateDeferredSecondPassShader();

        std::vector vertexCoord = {
                Point2(-1.0f, -1.0f), Point2(1.0f, -1.0f), Point2(1.0f, 1.0f),
                Point2(-1.0f, -1.0f), Point2(1.0f, 1.0f), Point2(-1.0f, 1.0f)
        };
        std::vector textureCoord = {
                Point2(0.0f, 0.0f), Point2(1.0f, 0.0f), Point2(1.0f, 1.0f),
                Point2(0.0f, 0.0f), Point2(1.0f, 1.0f), Point2(0.0f, 1.0f)
        };

        auto deferredSecondPassRendererBuilder = GenericRendererBuilder::create("deferred rendering - second pass", *deferredSecondPassRenderTarget, *deferredSecondPassShader, ShapeType::TRIANGLE)
                ->addData(vertexCoord)
                ->addData(textureCoord)
                ->addUniformData(POSITIONING_DATA_UNIFORM_BINDING, sizeof(positioningData), &positioningData)
                ->addUniformData(SCENE_INFO_UNIFORM_BINDING, sizeof(sceneInfo), &sceneInfo);
        lightManager.setupDeferredSecondPassRenderer(deferredSecondPassRendererBuilder, LIGHTS_DATA_STORAGE_BUFFER_BINDING);
        shadowManager.setupDeferredSecondPassRenderer(deferredSecondPassRendererBuilder, SM_PROJ_VIEW_MATRICES_UNIFORM_BINDING, SM_INFO_UNIFORM_BINDING);
        fogContainer.setupDeferredSecondPassRenderer(deferredSecondPassRendererBuilder, FOG_UNIFORM_BINDING);
        outlineRenderer.setupDeferredSecondPassRenderer(deferredSecondPassRendererBuilder, OUTLINE_UNIFORM_BINDING);

        std::vector<std::shared_ptr<TextureReader>> shadowMapTextureReaders;
        shadowMapTextureReaders.reserve(shadowManager.getMaxLightsWithShadow());
        for (unsigned int i = 0; i < shadowManager.getMaxLightsWithShadow(); ++i) {
            shadowMapTextureReaders.push_back(TextureReader::build(shadowManager.getEmptyShadowMapTexture(), TextureParam::buildNearest()));
        }
        deferredSecondPassRenderer = deferredSecondPassRendererBuilder
                ->addUniformTextureReader(DEPTH_TEX_UNIFORM_BINDING, TextureReader::build(deferredFirstPassRenderTarget->getDepthTexture(), TextureParam::buildNearest()))
                ->addUniformTextureReader(ALBEDO_EMISSIVE_TEX_UNIFORM_BINDING, TextureReader::build(albedoAndEmissiveTexture, TextureParam::buildNearest()))
                ->addUniformTextureReader(NORMAL_AMBIENT_TEX_UNIFORM_BINDING, TextureReader::build(normalAndAmbientTexture, TextureParam::buildNearest()))
                ->addUniformTextureReader(MATERIAL_MASK_TEX_UNIFORM_BINDING, TextureReader::build(materialAndMaskTexture, TextureParam::buildNearest()))
                ->addUniformTextureReader(AO_TEX_UNIFORM_BINDING, TextureReader::build(Texture::buildEmptyGreyscale8Bits("empty AO"), TextureParam::buildNearest()))
                ->addUniformTextureReaderArray(SM_TEX_UNIFORM_BINDING, shadowMapTextureReaders)
                ->addUniformTextureReader(SM_OFFSET_TEX_UNIFORM_BINDING, TextureReader::build(Texture::buildEmptyArrayRg32Bits("empty SM offset"), TextureParam::buildNearest()))
                ->addUniformTextureReader(OUTLINE_MASK_TEX_UNIFORM_BINDING, TextureReader::build(outlineRenderer.getOutlineMaskTexture(), TextureParam::buildNearest()))
                ->enableCommandBufferRefreshEachFrame() //workaround for Nvidia driver bug: see method documentation
                ->build();

        refreshDebugFramebuffers = true;
    }

    void Renderer3d::createOrUpdateDeferredSecondPassShader() {
        DeferredSecondPassShaderConst deferredSecondPassConstData {
                .maxLights = lightManager.getMaxLights(),
                .ambientOcclusionStrength = ambientOcclusionManager.getAmbientOcclusionStrength(), //apply AO strength after AO blur to not lose color precision on 8bit texture
                .maxLightsWithShadow = shadowManager.getMaxLightsWithShadow(),
                .maxSplitShadowMaps = shadowManager.getMaxSplitShadowMaps(),
                .shadowMapNormalBiasConstantFactor = shadowManager.getShadowMapNormalBiasConstantFactor(),
                .shadowMapNormalBiasSlopeFactor = shadowManager.getShadowMapNormalBiasSlopeFactor(),
                .shadowMapOffsetTexSize = shadowManager.getShadowMapOffsetTexSize(),
                .maxEmissiveFactor = Material::MAX_EMISSIVE_FACTOR
        };
        std::vector variablesSize = {
                sizeof(DeferredSecondPassShaderConst::maxLights),
                sizeof(DeferredSecondPassShaderConst::ambientOcclusionStrength),
                sizeof(DeferredSecondPassShaderConst::maxLightsWithShadow),
                sizeof(DeferredSecondPassShaderConst::maxSplitShadowMaps),
                sizeof(DeferredSecondPassShaderConst::shadowMapNormalBiasConstantFactor),
                sizeof(DeferredSecondPassShaderConst::shadowMapNormalBiasSlopeFactor),
                sizeof(DeferredSecondPassShaderConst::shadowMapOffsetTexSize),
                sizeof(DeferredSecondPassShaderConst::maxEmissiveFactor)
        };
        auto shaderConstants = std::make_unique<ShaderConstants>(variablesSize, &deferredSecondPassConstData);
        deferredSecondPassShader = ShaderBuilder::createShader("deferredSecondPass.vert.spv", "deferredSecondPass.frag.spv", std::move(shaderConstants), deferredSecondPassRenderTarget->isTestMode());
    }

    void Renderer3d::updateScene(float dt) {
        ScopeProfiler sp(Profiler::graphic(), "updateScene");

        //refresh input textures
        if (sceneInfo.isAmbientOcclusionActivated == UG_TRUE) {
            ambientOcclusionManager.refreshRenderer(deferredFirstPassRenderTarget->getDepthTexture(), normalAndAmbientTexture);
        }

        std::shared_ptr<Texture> currentSceneTexture = illuminatedTexture;

        bloomEffectApplier.refreshRenderer(currentSceneTexture);
        currentSceneTexture = bloomEffectApplier.getOutputTexture();

        if (isReflectionActivated) {
            reflectionApplier.refreshRenderer(deferredFirstPassRenderTarget->getDepthTexture(), normalAndAmbientTexture, materialAndMaskTexture, currentSceneTexture);
            currentSceneTexture = reflectionApplier.getOutputTexture();
        }

        transparentManager.refreshRenderer(deferredFirstPassRenderTarget->getDepthTexture(), currentSceneTexture);
        currentSceneTexture = transparentManager.getOutputTexture();

        if (isAntiAliasingActivated) {
            antiAliasingApplier.applyCameraJitter(*camera, deferredFirstPassRenderTarget->getDepthTexture()->getWidth(), deferredFirstPassRenderTarget->getDepthTexture()->getHeight());
            antiAliasingApplier.refreshRenderer(deferredFirstPassRenderTarget->getDepthTexture(), currentSceneTexture);
            currentSceneTexture = antiAliasingApplier.getOutputTexture();
        }

        outputRenderer.refreshRenderer(currentSceneTexture);

        //refresh the model occlusion culler
        modelOcclusionCuller.refresh();

        //determine model visible on scene
        modelsInFrustum.clear();
        modelOcclusionCuller.getModelsInConvexObject(camera->getFrustum(), modelsInFrustum);

        //determine visible lights on scene
        lightManager.updateVisibleLights(camera->getFrustum());

        //animate models
        std::erase_if(modelsAnimated, [](const Model* model){ return !model->isAnimated(); });
        for (Model* modelAnimated : modelsAnimated) {
            modelAnimated->updateAnimation(dt);
        }

        //billboarding models
        std::erase_if(modelsBillboarding, [](const Model* model){ return !model->isBillboardingEnabled(); });
        for (Model* modelBillboard : modelsBillboarding) {
            modelBillboard->updateBillboard(*camera);
        }

        {
            BufferUploadBatch bufferUploadBatch;

            //determine lights and models producing shadow on scene (must be done after the animations because it can change the ModelDisplayable#computeInstanceId)
            if (sceneInfo.isShadowActivated == UG_TRUE) {
                shadowManager.updateVisibleLightsAndModels(camera->getFrustum(), camera->getPosition(), lightManager.getVisibleLights());
            }

            //update models (must be done after the animations because it can change the ModelDisplayable#computeInstanceId)
            modelSetDisplayer->setModelsToDisplay(modelsInFrustum);
            outlineRenderer.replaceAllModels(modelsInFrustum);
            transparentManager.replaceAllModels(modelsInFrustum);

            bufferUploadBatch.flush();
        }
    }

    /**
     * First pass of deferred shading algorithm.
     * Render depth, albedo, normal, etc. into buffers.
     */
    void Renderer3d::renderDeferredFirstPass(uint32_t frameCount, float dt, unsigned int numDependenciesToFirstPassOutput) {
        ScopeProfiler sp(Profiler::graphic(), "renFirstPass");

        //deferred shadow map
        if (sceneInfo.isShadowActivated == UG_TRUE) {
            unsigned int numDependenciesToShadowMaps = 1; //second pass
            shadowManager.updateShadowMaps(frameCount, numDependenciesToShadowMaps);
        }

        //deferred scene (depth, albedo, normal...)
        deferredFirstPassRenderTarget->disableAllProcessors();

        unsigned int deferredRenderingOrder = 0;
        skyContainer.prepareRendering(deferredRenderingOrder, camera->getProjectionViewMatrix(), camera->getPosition());

        deferredRenderingOrder++;
        modelSetDisplayer->prepareRendering(deferredRenderingOrder, camera->getProjectionViewMatrix());

        deferredRenderingOrder++;
        terrainContainer.prepareRendering(deferredRenderingOrder, *camera, dt);

        deferredRenderingOrder++;
        waterContainer.prepareRendering(deferredRenderingOrder, *camera, fogContainer, dt);

        deferredRenderingOrder++;
        uiContainer.prepareRendering(dt, deferredRenderingOrder, *camera);

        renderDebugSceneData(geometryContainer);
        deferredRenderingOrder++;
        geometryContainer.prepareRendering(deferredRenderingOrder, camera->getProjectionViewMatrix());

        deferredFirstPassRenderTarget->render(frameCount, numDependenciesToFirstPassOutput);

        //outline mask
        if (outlineRenderer.hasOutlinedModels()) {
            unsigned int numDependenciesToOutlineMask = 1; //second pass
            outlineRenderer.updateOutlineMask(frameCount, numDependenciesToOutlineMask, *camera);
        }

        //deferred ambient occlusion
        if (sceneInfo.isAmbientOcclusionActivated == UG_TRUE) {
            unsigned int numDependenciesToAOTexture = 1; //second pass
            numDependenciesToAOTexture += DEBUG_DISPLAY_AMBIENT_OCCLUSION_BUFFER ? 1 : 0;
            ambientOcclusionManager.updateAOTexture(frameCount, numDependenciesToAOTexture, *camera);
        }
    }

    unsigned int Renderer3d::computeDependenciesToFirstPassOutput() const {
        unsigned int numDependenciesToFirstPassOutput = 1; //second pass
        if (sceneInfo.isAmbientOcclusionActivated == UG_TRUE) {
            if (ambientOcclusionManager.getConfig().isBlurActivated) {
                numDependenciesToFirstPassOutput += 3; //AO texture & AO blur (vertical & horizontal)
            } else {
                numDependenciesToFirstPassOutput += 1; //AO texture
            }
        }
        if (isReflectionActivated) {
            numDependenciesToFirstPassOutput += 3; //reflection color & reflection blur (vertical & horizontal)
        }
        if (isAntiAliasingActivated && antiAliasingApplier.useDepthTexture()) {
            numDependenciesToFirstPassOutput += 2; //TAA velocity & TAA resolve
        }
        numDependenciesToFirstPassOutput += 1; //transparent
        if (DEBUG_DISPLAY_DEPTH_BUFFER || DEBUG_DISPLAY_ALBEDO_EMISSIVE_BUFFER || DEBUG_DISPLAY_NORMAL_AMBIENT_BUFFER || DEBUG_DISPLAY_MATERIAL_MASK_BUFFER) {
            numDependenciesToFirstPassOutput++;
        }
        return numDependenciesToFirstPassOutput;
    }

    void Renderer3d::renderDebugSceneData(GeometryContainer& geometryContainer) {
        if (DEBUG_DISPLAY_MODELS_OCCLUSION_CULLER_DATA) {
            if (debugOcclusionCullerGeometries) {
                geometryContainer.removeGeometry(*debugOcclusionCullerGeometries);
            }
            debugOcclusionCullerGeometries = modelOcclusionCuller.createDebugGeometries();
            geometryContainer.addGeometry(debugOcclusionCullerGeometries);
        }

        if (DEBUG_DISPLAY_MODELS_BOUNDING_BOX) {
            modelSetDisplayer->drawBBox(geometryContainer);
        }

        if (DEBUG_DISPLAY_MODEL_BASE_BONES) {
            modelSetDisplayer->drawBaseBones(geometryContainer);
        }

        if (DEBUG_DISPLAY_LIGHTS_OCTREE) {
            lightManager.drawLightOctree(geometryContainer);
        }
    }

    /**
     * Second pass of deferred shading algorithm.
     * Compute lighting in pixel shader to render the scene.
     */
    void Renderer3d::renderDeferredSecondPass(uint32_t frameCount, unsigned int numDependenciesToSecondPassOutput) {
        ScopeProfiler sp(Profiler::graphic(), "renSecondPass");

        positioningData.inverseProjectionViewMatrix = camera->getProjectionViewInverseMatrix();
        positioningData.viewPosition = camera->getPosition();
        positioningData.cyclicFrameIndex = frameCount % 64;
        deferredSecondPassRenderer->updateUniformData(POSITIONING_DATA_UNIFORM_BINDING, &positioningData);

        const std::vector<Light*>& visibleLightsWithShadow = shadowManager.getVisibleLightsWithShadow();
        lightManager.loadVisibleLights(*deferredSecondPassRenderer, LIGHTS_DATA_STORAGE_BUFFER_BINDING, visibleLightsWithShadow);

        fogContainer.loadFog(*deferredSecondPassRenderer, FOG_UNIFORM_BINDING);

        if (sceneInfo.isAmbientOcclusionActivated == UG_TRUE) {
            ambientOcclusionManager.loadAOTexture(*deferredSecondPassRenderer, AO_TEX_UNIFORM_BINDING);
        }

        if (sceneInfo.isShadowActivated == UG_TRUE) {
            shadowManager.loadShadowMaps(*deferredSecondPassRenderer, SM_PROJ_VIEW_MATRICES_UNIFORM_BINDING, SM_INFO_UNIFORM_BINDING, SM_TEX_UNIFORM_BINDING,
                SM_OFFSET_TEX_UNIFORM_BINDING);
        }

        outlineRenderer.loadOutlineData(*deferredSecondPassRenderer, OUTLINE_UNIFORM_BINDING);

        deferredSecondPassRenderTarget->render(frameCount, numDependenciesToSecondPassOutput);
    }

    void Renderer3d::renderDebugFramebuffers(unsigned int renderingOrder) {
        if (refreshDebugFramebuffers) {
            debugFramebuffers.clear();
            refreshDebugFramebuffers = false;

            if (DEBUG_DISPLAY_DEPTH_BUFFER) {
                auto textureRenderer = std::make_unique<TextureRenderer>(deferredFirstPassRenderTarget->getDepthTexture(), TextureRenderer::GRAYSCALE_VALUE);
                textureRenderer->setPosition(TextureRenderer::LEFT, TextureRenderer::TOP);
                textureRenderer->initialize("[DEBUG] depth texture", finalRenderTarget, sceneWidth, sceneHeight, 0.95f, 1.0f);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }

            if (DEBUG_DISPLAY_ALBEDO_EMISSIVE_BUFFER) {
                auto textureRenderer = std::make_unique<TextureRenderer>(albedoAndEmissiveTexture, TextureRenderer::DEFAULT_VALUE);
                textureRenderer->setPosition(TextureRenderer::CENTER_X, TextureRenderer::TOP);
                textureRenderer->initialize("[DEBUG] albedo/emissive texture", finalRenderTarget, sceneWidth, sceneHeight);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }

            if (DEBUG_DISPLAY_NORMAL_AMBIENT_BUFFER) {
                auto textureRenderer = std::make_unique<TextureRenderer>(normalAndAmbientTexture, TextureRenderer::DEFAULT_VALUE);
                textureRenderer->setPosition(TextureRenderer::RIGHT, TextureRenderer::TOP);
                textureRenderer->initialize("[DEBUG] normal/ambient texture", finalRenderTarget, sceneWidth, sceneHeight);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }

            if (DEBUG_DISPLAY_MATERIAL_MASK_BUFFER) {
                auto textureRenderer = std::make_unique<TextureRenderer>(materialAndMaskTexture, TextureRenderer::DEFAULT_VALUE);
                textureRenderer->setPosition(TextureRenderer::LEFT, TextureRenderer::BOTTOM);
                textureRenderer->initialize("[DEBUG] material/mask texture", finalRenderTarget, sceneWidth, sceneHeight);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }

            if (DEBUG_DISPLAY_ILLUMINATED_BUFFER) {
                auto textureRenderer = std::make_unique<TextureRenderer>(illuminatedTexture, TextureRenderer::DEFAULT_VALUE);
                textureRenderer->setPosition(TextureRenderer::CENTER_X, TextureRenderer::BOTTOM);
                textureRenderer->initialize("[DEBUG] illuminated texture", finalRenderTarget, sceneWidth, sceneHeight);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }

            if (DEBUG_DISPLAY_TRANSPARENT_BUFFER) {
                auto textureRenderer = std::make_unique<TextureRenderer>(transparentManager.getOutputTexture(), TextureRenderer::DEFAULT_VALUE);
                textureRenderer->setPosition(TextureRenderer::CENTER_X, TextureRenderer::BOTTOM);
                textureRenderer->initialize("[DEBUG] transparent texture", finalRenderTarget, sceneWidth, sceneHeight);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }

            if (DEBUG_DISPLAY_AMBIENT_OCCLUSION_BUFFER && sceneInfo.isAmbientOcclusionActivated == UG_TRUE) {
                auto textureRenderer = std::make_unique<TextureRenderer>(ambientOcclusionManager.getAmbientOcclusionTexture(), TextureRenderer::INVERSE_GRAYSCALE_VALUE);
                textureRenderer->setPosition(TextureRenderer::RIGHT, TextureRenderer::BOTTOM);
                textureRenderer->initialize("[DEBUG] ambient occlusion texture", finalRenderTarget, sceneWidth, sceneHeight, 0.0f, 0.05f);
                debugFramebuffers.emplace_back(std::move(textureRenderer));
            }
        } else {
            for (const auto& debugFramebuffer : debugFramebuffers) {
                debugFramebuffer->prepareRendering(renderingOrder);
            }
        }
    }

    void Renderer3d::postUpdateScene() {
        ScopeProfiler sp(Profiler::graphic(), "postUpdateScene");

        modelOcclusionCuller.postRefresh();
        lightManager.postUpdateVisibleLights();
    }

}
