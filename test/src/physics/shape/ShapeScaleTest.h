#pragma once

#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>

class ShapeScaleTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void cylinderScaledAxisByAxis();
        void cylinderScaledDownAxisByAxis();
        void coneScaledAxisByAxis();
        void capsuleScaledAxisByAxis();
        void sphereScaledAxisByAxis();
        void compoundScaledAxisByAxis();

    private:
        static std::unique_ptr<urchin::CollisionShape3D> scaleAxisByAxis(const urchin::CollisionShape3D&, float);
};
