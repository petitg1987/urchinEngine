#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>

#include "3d/scene/renderer3d/lighting/shadow/light/LightShadowMapTest.h"
#include "AssertHelper.h"
using namespace urchin;

//omnidirectional light layers: X+, X-, Y+, Y-, Z+, Z-
static constexpr std::bitset<8> NO_LAYER(0b000000);
static constexpr std::bitset<8> X_POSITIVE_LAYER(0b000001);
static constexpr std::bitset<8> X_NEGATIVE_LAYER(0b000010);
static constexpr std::bitset<8> ALL_LAYERS(0b111111);

void LightShadowMapTest::renderAllLayersFirstTime() {
    ModelOcclusionCuller modelOcclusionCuller;
    addModel(modelOcclusionCuller, Point3(5.0f, 0.0f, 0.0f));
    OmnidirectionalLight light(Point3(0.0f, 0.0f, 0.0f));
    light.setScopeRadius(20.0f);
    LightShadowMap lightShadowMap(true, light, modelOcclusionCuller, -1.0f, 1024, 6);

    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), ALL_LAYERS);
    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), NO_LAYER);
}

void LightShadowMapTest::modelUpdatedInOneLayer() {
    ModelOcclusionCuller modelOcclusionCuller;
    std::shared_ptr<Model> model = addModel(modelOcclusionCuller, Point3(5.0f, 0.0f, 0.0f));
    addModel(modelOcclusionCuller, Point3(-5.0f, 0.0f, 0.0f));
    OmnidirectionalLight light(Point3(0.0f, 0.0f, 0.0f));
    light.setScopeRadius(20.0f);
    LightShadowMap lightShadowMap(true, light, modelOcclusionCuller, -1.0f, 1024, 6);
    updateAndRender(modelOcclusionCuller, lightShadowMap);

    model->setPosition(Point3(5.5f, 0.0f, 0.0f));

    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), X_POSITIVE_LAYER);
    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), NO_LAYER);
}

void LightShadowMapTest::modelMovedToAnotherLayer() {
    ModelOcclusionCuller modelOcclusionCuller;
    std::shared_ptr<Model> model = addModel(modelOcclusionCuller, Point3(5.0f, 0.0f, 0.0f));
    OmnidirectionalLight light(Point3(0.0f, 0.0f, 0.0f));
    light.setScopeRadius(20.0f);
    LightShadowMap lightShadowMap(true, light, modelOcclusionCuller, -1.0f, 1024, 6);
    addModel(modelOcclusionCuller, Point3(0.0f, 5.0f, 0.0f)); //always at least one model displayed
    updateAndRender(modelOcclusionCuller, lightShadowMap);

    model->setPosition(Point3(-5.0f, 0.0f, 0.0f));

    //old layer is also rendered to erase the previous shadow
    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), X_POSITIVE_LAYER | X_NEGATIVE_LAYER);
    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), NO_LAYER);
}

void LightShadowMapTest::modelRemoved() {
    ModelOcclusionCuller modelOcclusionCuller;
    std::shared_ptr<Model> model = addModel(modelOcclusionCuller, Point3(5.0f, 0.0f, 0.0f));
    addModel(modelOcclusionCuller, Point3(-5.0f, 0.0f, 0.0f));
    OmnidirectionalLight light(Point3(0.0f, 0.0f, 0.0f));
    light.setScopeRadius(20.0f);
    LightShadowMap lightShadowMap(true, light, modelOcclusionCuller, -1.0f, 1024, 6);
    updateAndRender(modelOcclusionCuller, lightShadowMap);

    lightShadowMap.removeModel(model.get());
    modelOcclusionCuller.removeModel(model.get());

    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), X_POSITIVE_LAYER);
    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), NO_LAYER);
}

void LightShadowMapTest::receiverOnlyModelUpdated() {
    ModelOcclusionCuller modelOcclusionCuller;
    std::shared_ptr<Model> model = addModel(modelOcclusionCuller, Point3(5.0f, 0.0f, 0.0f));
    model->setShadowBehavior(Model::ShadowBehavior::RECEIVER_ONLY);
    addModel(modelOcclusionCuller, Point3(-5.0f, 0.0f, 0.0f));
    OmnidirectionalLight light(Point3(0.0f, 0.0f, 0.0f));
    light.setScopeRadius(20.0f);
    LightShadowMap lightShadowMap(true, light, modelOcclusionCuller, -1.0f, 1024, 6);
    updateAndRender(modelOcclusionCuller, lightShadowMap);

    model->setPosition(Point3(5.5f, 0.0f, 0.0f));

    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), NO_LAYER);
}

void LightShadowMapTest::lightMoved() {
    ModelOcclusionCuller modelOcclusionCuller;
    addModel(modelOcclusionCuller, Point3(5.0f, 0.0f, 0.0f));
    OmnidirectionalLight light(Point3(0.0f, 0.0f, 0.0f));
    light.setScopeRadius(20.0f);
    LightShadowMap lightShadowMap(true, light, modelOcclusionCuller, -1.0f, 1024, 6);
    updateAndRender(modelOcclusionCuller, lightShadowMap);

    light.setPosition(Point3(0.1f, 0.2f, 0.3f));
    lightShadowMap.onLightAffectedZoneUpdated();

    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), ALL_LAYERS);
    assertLayers(updateAndRender(modelOcclusionCuller, lightShadowMap), NO_LAYER);
}

std::shared_ptr<Model> LightShadowMapTest::addModel(ModelOcclusionCuller& modelOcclusionCuller, const Point3<float>& position) const {
    ModelBuilder modelBuilder("materials/opaque.uda");
    std::vector vertices = {Point3(-0.5f, -0.5f, -0.5f), Point3(0.5f, 0.5f, 0.5f), Point3(0.5f, -0.5f, 0.5f)};
    std::vector<std::array<uint32_t, 3>> triangleIndices = {{0u, 1u, 2u}};
    std::vector uvTexture = {Point2(0.0f, 0.0f), Point2(0.0f, 0.0f), Point2(0.0f, 0.0f)};
    std::shared_ptr<Model> model = modelBuilder.newModel("modelName", vertices, triangleIndices, uvTexture);

    model->setPosition(position);
    modelOcclusionCuller.addModel(model);
    return model;
}

std::bitset<8> LightShadowMapTest::updateAndRender(ModelOcclusionCuller& modelOcclusionCuller, LightShadowMap& lightShadowMap) const {
    modelOcclusionCuller.refresh();
    lightShadowMap.updateVisibleModels();
    std::bitset<8> renderedLayers = lightShadowMap.renderModels(0, 1, 0);
    modelOcclusionCuller.postRefresh();
    return renderedLayers;
}

void LightShadowMapTest::assertLayers(std::bitset<8> actualLayers, std::bitset<8> expectedLayers) const {
    AssertHelper::assertStringEquals(actualLayers.to_string(), expectedLayers.to_string());
}

CppUnit::Test* LightShadowMapTest::suite() {
    auto* suite = new CppUnit::TestSuite("LightShadowMapTest");

    suite->addTest(new CppUnit::TestCaller("renderAllLayersFirstTime", &LightShadowMapTest::renderAllLayersFirstTime));
    suite->addTest(new CppUnit::TestCaller("modelUpdatedInOneLayer", &LightShadowMapTest::modelUpdatedInOneLayer));
    suite->addTest(new CppUnit::TestCaller("modelMovedToAnotherLayer", &LightShadowMapTest::modelMovedToAnotherLayer));
    suite->addTest(new CppUnit::TestCaller("modelRemoved", &LightShadowMapTest::modelRemoved));
    suite->addTest(new CppUnit::TestCaller("receiverOnlyModelUpdated", &LightShadowMapTest::receiverOnlyModelUpdated));
    suite->addTest(new CppUnit::TestCaller("lightMoved", &LightShadowMapTest::lightMoved));

    return suite;
}
