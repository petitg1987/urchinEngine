#include "shape/CollisionCapsuleShape.h"
#include "object/CollisionCapsuleObject.h"

namespace urchin {

    CollisionCapsuleShape::CollisionCapsuleShape(float radius, float cylinderHeight, CapsuleShape<float>::CapsuleOrientation capsuleOrientation) :
            capsuleShape(CapsuleShape(radius, cylinderHeight, capsuleOrientation)) {
        computeSafeMargin();
    }

    void CollisionCapsuleShape::computeSafeMargin() {
        float maximumMarginPercentage = ConfigService::instance().getFloatValue("collisionShape.maximumMarginPercentage");
        float maximumSafeMargin = getRadius() * maximumMarginPercentage;

        refreshInnerMargin(maximumSafeMargin);
    }

    CollisionShape3D::ShapeType CollisionCapsuleShape::getShapeType() const {
        return CAPSULE_SHAPE;
    }

    const ConvexShape3D<float>& CollisionCapsuleShape::getSingleShape() const {
        return capsuleShape;
    }

    float CollisionCapsuleShape::getRadius() const {
        return capsuleShape.getRadius();
    }

    float CollisionCapsuleShape::getCylinderHeight() const {
        return capsuleShape.getCylinderHeight();
    }

    CapsuleShape<float>::CapsuleOrientation CollisionCapsuleShape::getCapsuleOrientation() const {
        return capsuleShape.getCapsuleOrientation();
    }

    std::unique_ptr<CollisionShape3D> CollisionCapsuleShape::scale(const Vector3<float>& currentScale, const Vector3<float>& newScale) const {
        std::size_t heightAxis = 0;
        if (capsuleShape.getCapsuleOrientation() == CapsuleShape<float>::CapsuleOrientation::CAPSULE_X) {
            heightAxis = 0;
        } else if (capsuleShape.getCapsuleOrientation() == CapsuleShape<float>::CapsuleOrientation::CAPSULE_Y) {
            heightAxis = 1;
        } else if (capsuleShape.getCapsuleOrientation() == CapsuleShape<float>::CapsuleOrientation::CAPSULE_Z) {
            heightAxis = 2;
        }

        if (!MathFunction::isEqual(newScale[(heightAxis + 1) % 3], newScale[(heightAxis + 2) % 3], 0.01f)) {
            Logger::instance().logWarning("Capsule cannot be correctly scaled with " + StringUtil::toString(newScale) + ". Consider to use another shape.");
        }

        float radiusScale = std::min(newScale[(heightAxis + 1) % 3], newScale[(heightAxis + 2) % 3]) / std::min(currentScale[(heightAxis + 1) % 3], currentScale[(heightAxis + 2) % 3]);
        float heightScale = newScale[heightAxis] / currentScale[heightAxis];
        float newRadius = std::max(0.001f, capsuleShape.getRadius() * radiusScale);
        float originalCylinderHeight = (capsuleShape.getRadius() * 2.0f) + capsuleShape.getCylinderHeight();
        float newHeight = std::max(0.001f, (originalCylinderHeight * heightScale) - 2.0f * (capsuleShape.getRadius() * radiusScale));
        return std::make_unique<CollisionCapsuleShape>(newRadius, newHeight, capsuleShape.getCapsuleOrientation());
    }

    AABBox<float> CollisionCapsuleShape::toAABBox(const PhysicsTransform& physicsTransform) const {
        Vector3 boxHalfSizes(getRadius(), getRadius(), getRadius());
        boxHalfSizes[getCapsuleOrientation()] += getCylinderHeight() / 2.0f;
        Matrix3<float> orientation = physicsTransform.retrieveOrientationMatrix();
        Point3 extend(
                boxHalfSizes.X * std::abs(orientation(0, 0)) + boxHalfSizes.Y * std::abs(orientation(0, 1)) + boxHalfSizes.Z * std::abs(orientation(0, 2)),
                boxHalfSizes.X * std::abs(orientation(1, 0)) + boxHalfSizes.Y * std::abs(orientation(1, 1)) + boxHalfSizes.Z * std::abs(orientation(1, 2)),
                boxHalfSizes.X * std::abs(orientation(2, 0)) + boxHalfSizes.Y * std::abs(orientation(2, 1)) + boxHalfSizes.Z * std::abs(orientation(2, 2))
        );

        const Point3<float>& position = physicsTransform.getPosition();
        return AABBox(position - extend, position + extend);
    }

    std::unique_ptr<CollisionConvexObject3D, ObjectDeleter> CollisionCapsuleShape::toConvexObject(const PhysicsTransform& physicsTransform) const {
        const Point3<float>& position = physicsTransform.getPosition();
        const Quaternion<float>& orientation = physicsTransform.getOrientation();

        float reducedRadius = getRadius() - getInnerMargin();

        void* memPtr = getObjectsPool().allocate(sizeof(CollisionCapsuleObject));
        auto* collisionObjectPtr = new (memPtr) CollisionCapsuleObject(getInnerMargin(), reducedRadius, getCylinderHeight(), getCapsuleOrientation(), position, orientation);
        return std::unique_ptr<CollisionCapsuleObject, ObjectDeleter>(collisionObjectPtr);
    }

    Vector3<float> CollisionCapsuleShape::computeLocalInertia(float mass) const { //rough local inertia computed based on box including capsule.
        Vector3 boxSizes(getRadius() * 2.0f, getRadius() * 2.0f, getRadius() * 2.0f);
        boxSizes[getCapsuleOrientation()] += getCylinderHeight();

        float widthSquare = boxSizes.X * boxSizes.X;
        float heightSquare = boxSizes.Y * boxSizes.Y;
        float depthSquare = boxSizes.Z * boxSizes.Z;

        float localInertia1 = (1.0f / 12.0f) * mass * (heightSquare + depthSquare);
        float localInertia2 = (1.0f / 12.0f) * mass * (widthSquare + depthSquare);
        float localInertia3 = (1.0f / 12.0f) * mass * (widthSquare + heightSquare);
        return Vector3(localInertia1, localInertia2, localInertia3);
    }

    float CollisionCapsuleShape::getMaxDistanceToCenter() const {
        return capsuleShape.getCylinderHeight() / 2.0f + capsuleShape.getRadius();
    }

    float CollisionCapsuleShape::getMinDistanceToCenter() const {
        return capsuleShape.getRadius();
    }

    std::unique_ptr<CollisionShape3D> CollisionCapsuleShape::clone() const {
        return std::make_unique<CollisionCapsuleShape>(capsuleShape.getRadius(), capsuleShape.getCylinderHeight(), capsuleShape.getCapsuleOrientation());
    }

}
