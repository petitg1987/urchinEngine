#include <algorithm>
#include <cstring>

#include "scene/renderer3d/outline/OutlineRenderer.h"

namespace urchin {

    OutlineRenderer::OutlineRenderer(bool isTestMode) :
            isTestMode(isTestMode),
            color(Vector3(1.0f, 1.0f, 1.0f)),
            thickness(2.0f),
            outlineData({}) {
        std::memset((void*)&outlineData, 0, sizeof(outlineData));
    }

    void OutlineRenderer::setColor(const Vector3<float>& color) {
        this->color = color;
    }

    const Vector3<float>& OutlineRenderer::getColor() const {
        return color;
    }

    /**
     * TODO review this comment
     * @param thickness Thickness of the outline in pixels for a scene height of 1080 pixels. The thickness is scaled according to the scene height (min. 1 pixel).
     */
    void OutlineRenderer::setThickness(float thickness) {
        this->thickness = std::max(0.0f, thickness);
    }

    float OutlineRenderer::getThickness() const {
        return thickness;
    }

    void OutlineRenderer::refreshRenderer(unsigned int sceneWidth, unsigned int sceneHeight) {
        if (!outlineMaskTexture || outlineMaskTexture->getWidth() != sceneWidth || outlineMaskTexture->getHeight() != sceneHeight) {
            modelSetDisplayer.reset();

            outlineMaskTexture = Texture::buildNoData("outline mask", sceneWidth, sceneHeight, TextureFormat::GRAYSCALE_8_UINT_NORM);
            if (renderTarget) {
                renderTarget->resetOutput();
            } else {
                renderTarget = std::make_unique<OffscreenRender>("outline mask", isTestMode, RenderTarget::NO_DEPTH_ATTACHMENT);
            }
            renderTarget->addOutputTexture(outlineMaskTexture, LoadType::LOAD_CLEAR, Vector4(0.0f, 0.0f, 0.0f, 0.0f));
            renderTarget->initialize();

            modelSetDisplayer = std::make_unique<ModelSetDisplayer>(DisplayMode::DEFAULT_MODE);
            modelSetDisplayer->setupShader("modelFirstPass.vert.spv", "modelOutlineMask.frag.spv", std::unique_ptr<ShaderConstants>(nullptr));
            modelSetDisplayer->setupDepthOperations(false, false);
            modelSetDisplayer->initialize(*renderTarget);
        }
    }

    const std::shared_ptr<Texture>& OutlineRenderer::getOutlineMaskTexture() const {
        return outlineMaskTexture;
    }

    void OutlineRenderer::replaceAllModels(std::span<Model* const> models) {
        outlinedModels.clear();
        for (Model* model : models) {
            if (model->isOutlined()) {
                outlinedModels.push_back(model);
            }
        }
        modelSetDisplayer->setModelsToDisplay(outlinedModels);
    }

    void OutlineRenderer::removeModel(Model* model) const {
        if (modelSetDisplayer) {
            modelSetDisplayer->unregisterModel(model);
        }
    }

    bool OutlineRenderer::hasOutlinedModels() const {
        return !modelSetDisplayer->getModelsToDisplay().empty();
    }

    void OutlineRenderer::updateOutlineMask(uint32_t frameCount, unsigned int numDependenciesToOutlineMask, const Camera& camera) const {
        ScopeProfiler sp(Profiler::graphic(), "upOutlineMask");

        renderTarget->disableAllProcessors();
        modelSetDisplayer->prepareRendering(0, camera.getProjectionViewMatrix());
        renderTarget->render(frameCount, numDependenciesToOutlineMask);
    }

    void OutlineRenderer::setupDeferredSecondPassRenderer(const std::shared_ptr<GenericRendererBuilder>& deferredSecondPassRendererBuilder, uint32_t outlineUniformBinding) const {
        deferredSecondPassRendererBuilder->addUniformData(outlineUniformBinding, sizeof(outlineData), &outlineData);
    }

    void OutlineRenderer::loadOutlineData(GenericRenderer& deferredSecondPassRenderer, uint32_t outlineUniformBinding) {
        outlineData.hasOutline = hasOutlinedModels() ? UG_TRUE : UG_FALSE;
        outlineData.thickness = thickness;
        outlineData.color = Vector4(color, 1.0f);

        deferredSecondPassRenderer.updateUniformData(outlineUniformBinding, &outlineData);
    }

}
