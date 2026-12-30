#include <cppunit/TestSuite.h>
#include <cppunit/TestCaller.h>
#include <UrchinCommon.h>
#include <UrchinPhysicsEngine.h>

#include "AssertHelper.h"
#include "physics/shape/ShapeScaleTest.h"
using namespace urchin;

void ShapeScaleTest::cylinderScaledAxisByAxis() {
    CollisionCylinderShape shape(1.0f, 4.0f, CylinderShape<float>::CYLINDER_Y);

    std::unique_ptr<CollisionShape3D> scaledShape = scaleAxisByAxis(shape, 2.0f);

    const auto& scaledCylinder = static_cast<const CollisionCylinderShape&>(*scaledShape);
    AssertHelper::assertFloatEquals(scaledCylinder.getRadius(), 2.0f);
    AssertHelper::assertFloatEquals(scaledCylinder.getHeight(), 8.0f);
}

void ShapeScaleTest::cylinderScaledDownAxisByAxis() {
    CollisionCylinderShape shape(1.0f, 4.0f, CylinderShape<float>::CYLINDER_Y);

    std::unique_ptr<CollisionShape3D> scaledShape = scaleAxisByAxis(shape, 0.5f);

    const auto& scaledCylinder = static_cast<const CollisionCylinderShape&>(*scaledShape);
    AssertHelper::assertFloatEquals(scaledCylinder.getRadius(), 0.5f);
    AssertHelper::assertFloatEquals(scaledCylinder.getHeight(), 2.0f);
}

void ShapeScaleTest::coneScaledAxisByAxis() {
    CollisionConeShape shape(1.0f, 4.0f, ConeShape<float>::CONE_Y_POSITIVE);

    std::unique_ptr<CollisionShape3D> scaledShape = scaleAxisByAxis(shape, 2.0f);

    const auto& scaledCone = static_cast<const CollisionConeShape&>(*scaledShape);
    AssertHelper::assertFloatEquals(scaledCone.getRadius(), 2.0f);
    AssertHelper::assertFloatEquals(scaledCone.getHeight(), 8.0f);
}

void ShapeScaleTest::capsuleScaledAxisByAxis() {
    CollisionCapsuleShape shape(1.0f, 4.0f, CapsuleShape<float>::CAPSULE_Y);

    std::unique_ptr<CollisionShape3D> scaledShape = scaleAxisByAxis(shape, 2.0f);

    const auto& scaledCapsule = static_cast<const CollisionCapsuleShape&>(*scaledShape);
    AssertHelper::assertFloatEquals(scaledCapsule.getRadius(), 2.0f);
    AssertHelper::assertFloatEquals(scaledCapsule.getCylinderHeight(), 8.0f);
}

void ShapeScaleTest::sphereScaledAxisByAxis() {
    CollisionSphereShape shape(1.0f);

    std::unique_ptr<CollisionShape3D> scaledShape = scaleAxisByAxis(shape, 2.0f);

    const auto& scaledSphere = static_cast<const CollisionSphereShape&>(*scaledShape);
    AssertHelper::assertFloatEquals(scaledSphere.getRadius(), 2.0f);
}

void ShapeScaleTest::compoundScaledAxisByAxis() {
    auto localizedShape = std::make_shared<LocalizedCollisionShape>();
    localizedShape->shapeIndex = 0;
    localizedShape->shape = std::make_unique<const CollisionCylinderShape>(1.0f, 4.0f, CylinderShape<float>::CYLINDER_Y);
    localizedShape->transform = PhysicsTransform(Point3(1.0f, 2.0f, 3.0f), Quaternion<float>());
    std::vector<std::shared_ptr<const LocalizedCollisionShape>> localizedShapes = {localizedShape};
    CollisionCompoundShape shape(std::move(localizedShapes));

    std::unique_ptr<CollisionShape3D> scaledShape = scaleAxisByAxis(shape, 2.0f);

    const LocalizedCollisionShape& scaledLocalizedShape = *static_cast<const CollisionCompoundShape&>(*scaledShape).getLocalizedShapes()[0];
    const auto& scaledCylinder = static_cast<const CollisionCylinderShape&>(*scaledLocalizedShape.shape);
    AssertHelper::assertFloatEquals(scaledCylinder.getRadius(), 2.0f);
    AssertHelper::assertFloatEquals(scaledCylinder.getHeight(), 8.0f);
    AssertHelper::assertPoint3FloatEquals(scaledLocalizedShape.transform.getPosition(), Point3(2.0f, 4.0f, 6.0f));
}

std::unique_ptr<CollisionShape3D> ShapeScaleTest::scaleAxisByAxis(const CollisionShape3D& shape, float scale) {
    std::unique_ptr<CollisionShape3D> scaledShape = shape.clone();
    Vector3 currentScale(1.0f, 1.0f, 1.0f);
    for (std::size_t axis = 0; axis < 3; ++axis) {
        Vector3<float> newScale = currentScale;
        newScale[axis] = scale;
        scaledShape = scaledShape->scale(currentScale, newScale);
        currentScale = newScale;
    }
    return scaledShape;
}

CppUnit::Test* ShapeScaleTest::suite() {
    auto* suite = new CppUnit::TestSuite("ShapeScaleTest");

    suite->addTest(new CppUnit::TestCaller("cylinderScaledAxisByAxis", &ShapeScaleTest::cylinderScaledAxisByAxis));
    suite->addTest(new CppUnit::TestCaller("cylinderScaledDownAxisByAxis", &ShapeScaleTest::cylinderScaledDownAxisByAxis));
    suite->addTest(new CppUnit::TestCaller("coneScaledAxisByAxis", &ShapeScaleTest::coneScaledAxisByAxis));
    suite->addTest(new CppUnit::TestCaller("capsuleScaledAxisByAxis", &ShapeScaleTest::capsuleScaledAxisByAxis));
    suite->addTest(new CppUnit::TestCaller("sphereScaledAxisByAxis", &ShapeScaleTest::sphereScaledAxisByAxis));
    suite->addTest(new CppUnit::TestCaller("compoundScaledAxisByAxis", &ShapeScaleTest::compoundScaledAxisByAxis));

    return suite;
}
