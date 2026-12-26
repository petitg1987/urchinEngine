#pragma once

#include <memory>

#include "body/model/AbstractBody.h"
#include "object/TemporalObject.h"
#include "collision/narrowphase/algorithm/continuous/ContinuousCollisionResult.h"

namespace urchin {

    /**
    * Implementation of GJK Ray Cast algorithm (see http://www.dtecta.com/papers/unpublished04raycast.pdf)
    */
    template<class T, class U> class GJKContinuousCollisionAlgorithm {
        public:
            ContinuousCollisionResult<U> calculateTimeOfImpact(const TemporalObject&, const TemporalObject&, std::shared_ptr<AbstractBody>) const;

        private:
            Point3<T> getWorldSupportPoint(const TemporalObject&, const Vector3<T>&, const PhysicsTransform&) const;
            Point3<float> interpolate(const Point3<float>&, const Point3<float>&, T) const;

            ContinuousCollisionResult<U> buildHitResult(const Simplex<T>&, const TemporalObject&, const Vector3<T>&, T, std::shared_ptr<AbstractBody>) const;

            void logInputData(const TemporalObject&, const TemporalObject&, std::string_view, Logger::CriticalityLevel) const;

            static constexpr T SQUARE_EPSILON = std::numeric_limits<T>::epsilon() * std::numeric_limits<T>::epsilon();
            static constexpr unsigned int MAX_ITERATION = 25;
            static constexpr float TERMINATION_SQUARE_TOLERANCE = 0.000004f; //square distance: objects closer than 0.002 units are considered as hit
            static constexpr float MAX_ITERATION_SQUARE_TOLERANCE = 0.00014f; //square distance: less accurate tolerance 0.012 units applied when the algorithm does not converge
    };

}
