#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>
#include <Urchin3dEngine.h>

#include "3d/scene/SceneTest.h"
#include "AssertHelper.h"
using namespace urchin;

void SceneTest::testModeRenderers() {
    Scene scene(1920, 1080);

    Renderer3d& renderer3d = scene.newRenderer3d(std::make_shared<FreeCamera>(90.0f, 0.01f, 1000.0f), VisualConfig(), true);
    UIRenderer& uiRenderer = scene.newUIRenderer(true);

    AssertHelper::assertTrue(scene.isTestMode());
    AssertHelper::assertUnsignedIntEquals(scene.getSceneWidth(), 1920);
    AssertHelper::assertUnsignedIntEquals(scene.getSceneHeight(), 1080);
    AssertHelper::assertTrue(scene.getActiveRenderer3d() == &renderer3d);
    AssertHelper::assertTrue(scene.getActiveUIRenderer() == &uiRenderer);
}

void SceneTest::testModeLastInputDevice() {
    Scene scene(1920, 1080);

    scene.onKeyPress(InputKey::GAMEPAD_BUTTON_SOUTH);

    AssertHelper::assertTrue(InputDeviceTracker::isGamepad(scene.getLastInputDevice()));
}

CppUnit::Test* SceneTest::suite() {
    auto* suite = new CppUnit::TestSuite("SceneTest");

    suite->addTest(new CppUnit::TestCaller("testModeRenderers", &SceneTest::testModeRenderers));
    suite->addTest(new CppUnit::TestCaller("testModeLastInputDevice", &SceneTest::testModeLastInputDevice));

    return suite;
}
