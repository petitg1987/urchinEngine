#pragma once

#include <cppunit/TestFixture.h>
#include <cppunit/Test.h>
#include <bitset>
#include <memory>
#include <Urchin3dEngine.h>

class LightShadowMapTest final : public CppUnit::TestFixture {
    public:
        static CppUnit::Test* suite();

        void renderAllLayersFirstTime();
        void modelUpdatedInOneLayer();
        void modelMovedToAnotherLayer();
        void modelRemoved();
        void receiverOnlyModelUpdated();
        void lightMoved();

    private:
        std::shared_ptr<urchin::Model> addModel(urchin::ModelOcclusionCuller&, const urchin::Point3<float>&) const;
        std::bitset<8> updateAndRender(urchin::ModelOcclusionCuller&, urchin::LightShadowMap&) const;
        void assertLayers(std::bitset<8>, std::bitset<8>) const;
};
