#include <queue>
#include <set>
#include <map>

#include "generate/DefaultBodyShapeGenerator.h"

namespace urchin {

    DefaultBodyShapeGenerator::DefaultBodyShapeGenerator(const ObjectEntity& objectEntity, const DefaultShapeQuality& defaultShapeQuality) :
            objectEntity(objectEntity),
            mergeVerticesMaxDistance(defaultShapeQuality.getMergeVerticesMaxDistance()) {
        ShapeDetectService::Config shapeDetectConfig = {
            .mergeVerticesMaxDistance = defaultShapeQuality.getMergeVerticesMaxDistance(),
            .voxelizationSize = defaultShapeQuality.getVoxelizationSize(),
            .convexHullMaxPoints = defaultShapeQuality.getConvexHullMaxPoints()
        };
        shapeDetectService = std::make_unique<ShapeDetectService>(shapeDetectConfig);
    }

    std::unique_ptr<const CollisionShape3D> DefaultBodyShapeGenerator::generate(CollisionShape3D::ShapeType shapeType) const {
        std::map<std::string, std::string, std::less<>> params;
        return generate(shapeType, params);
    }

    std::unique_ptr<const CollisionShape3D> DefaultBodyShapeGenerator::generate(CollisionShape3D::ShapeType shapeType,
            const std::map<std::string, std::string, std::less<>>& params) const {
        std::unique_ptr<CollisionShape3D> shape;
        const AABBox<float>& modelAABBox = objectEntity.getModel()->getLocalAABBox();

        if (shapeType == CollisionShape3D::ShapeType::BOX_SHAPE) {
            shape = std::make_unique<CollisionBoxShape>(modelAABBox.getHalfSizes());
        } else if (shapeType == CollisionShape3D::ShapeType::SPHERE_SHAPE) {
            shape = std::make_unique<CollisionSphereShape>(modelAABBox.getMaxHalfSize());
        } else if (shapeType == CollisionShape3D::ShapeType::CAPSULE_SHAPE) {
            std::size_t axis = params.contains("axis") ? TypeConverter::toSize(params.at("axis")) : 0;
            auto orientation = static_cast<CapsuleShape<float>::CapsuleOrientation>(axis);

            float radius = std::max(modelAABBox.getHalfSizes()[(axis + 1) % 3], modelAABBox.getHalfSizes()[(axis + 2) % 3]);
            float cylinderHeight = std::max((modelAABBox.getHalfSizes()[axis] * 2.0f) - 2.0f * radius, 0.01f);

            shape = std::make_unique<CollisionCapsuleShape>(radius, cylinderHeight, orientation);
        } else if (shapeType == CollisionShape3D::ShapeType::CYLINDER_SHAPE) {
            std::size_t axis = params.contains("axis") ? TypeConverter::toSize(params.at("axis")) : 0;
            auto orientation = static_cast<CylinderShape<float>::CylinderOrientation>(axis);

            float radius = std::max(modelAABBox.getHalfSizes()[(axis + 1) % 3], modelAABBox.getHalfSizes()[(axis + 2) % 3]);
            float height = modelAABBox.getHalfSizes()[axis] * 2.0f;

            shape = std::make_unique<CollisionCylinderShape>(radius, height, orientation);
        } else if (shapeType == CollisionShape3D::ShapeType::CONE_SHAPE) {
            float radius = std::max(modelAABBox.getHalfSizes()[1], modelAABBox.getHalfSizes()[2]);
            float height = modelAABBox.getHalfSizes()[0] * 2.0f;

            shape = std::make_unique<CollisionConeShape>(radius, height, ConeShape<float>::CONE_X_POSITIVE);
        } else if (shapeType == CollisionShape3D::ShapeType::CONVEX_HULL_SHAPE) {
            shape = std::make_unique<CollisionConvexHullShape>(buildConvexHullShape());
        } else if (shapeType == CollisionShape3D::ShapeType::COMPOUND_SHAPE) {
            shape = std::make_unique<CollisionCompoundShape>(buildLocalizedCollisionShapes());
        } else {
            throw std::invalid_argument("Unknown shape type to create default body shape: " + std::to_string(shapeType));
        }

        Vector3<float> scale = objectEntity.getModel()->getTransform().getScale();
        return shape->scale(Vector3(1.0f, 1.0f, 1.0f), scale);
    }

    std::vector<MeshData> DefaultBodyShapeGenerator::buildMeshesData() const {
        std::vector<MeshData> meshesData;
        if (objectEntity.getModel()->getConstMeshes()) {
            const Meshes* meshes = objectEntity.getModel()->getMeshes();

            for (unsigned int meshIndex = 0; meshIndex < meshes->getNumMeshes(); ++meshIndex) {
                const std::vector<Point3<float>>& vertices = meshes->getMesh(meshIndex).getVertices();
                const std::vector<std::array<uint32_t, 3>>& triangleIndices = meshes->getConstMeshes().getConstMeshes()[meshIndex]->getTrianglesIndices();

                MeshData simplifiedMeshData = MeshDataService::mergeDuplicateVertices(MeshData(vertices, triangleIndices));

                std::vector<MeshData> splitMeshesData = splitDistinctMeshes(simplifiedMeshData);
                for (MeshData splitMeshData : splitMeshesData) {
                    if (!MeshDataService::isFlatMesh(splitMeshData, mergeVerticesMaxDistance)) {
                        meshesData.push_back(splitMeshData);
                    }
                }
            }
        }

        return meshesData;
    }

    std::vector<MeshData> DefaultBodyShapeGenerator::splitDistinctMeshes(const MeshData& mesh) const {
	    std::vector<MeshData> subMeshes;

		std::map<uint32_t, std::vector<std::size_t>> vertexToTriangles;
		for (std::size_t triangleIndex = 0; triangleIndex < mesh.getTrianglesIndices().size(); ++triangleIndex) {
		    for (std::size_t i = 0; i < 3; ++i) {
		        uint32_t vertexIndex = mesh.getTrianglesIndices()[triangleIndex][i];
		        vertexToTriangles[vertexIndex].push_back(triangleIndex);
		    }
		}

		std::vector visitedTriangles(mesh.getTrianglesIndices().size(), false);
		for (std::size_t triangleIndex = 0; triangleIndex < mesh.getTrianglesIndices().size(); ++triangleIndex) {
			if (visitedTriangles[triangleIndex]) {
				continue;
			}

			std::vector<Point3<float>> subMeshVertices;
			std::vector<std::array<uint32_t, 3>> subMeshTrianglesIndices;
			std::map<uint32_t, uint32_t> originalToSubMeshVertexMap;

			std::queue<std::size_t> trianglesQueue;
			trianglesQueue.push(triangleIndex);
			visitedTriangles[triangleIndex] = true;

			while (!trianglesQueue.empty()) {
				std::size_t currentTriangleIndex = trianglesQueue.front();
				trianglesQueue.pop();

				subMeshTrianglesIndices.push_back({0u, 0u, 0u});
				for (std::size_t i = 0; i < 3; ++i) {
					uint32_t originalVertexIndex = mesh.getTrianglesIndices()[currentTriangleIndex][i];
					if (!originalToSubMeshVertexMap.contains(originalVertexIndex)) {
						uint32_t subMeshVertexIndex = (uint32_t)subMeshVertices.size();
						originalToSubMeshVertexMap[originalVertexIndex] = subMeshVertexIndex;
						subMeshVertices.push_back(mesh.getVertices()[originalVertexIndex]);
					}
					subMeshTrianglesIndices.back()[i] = originalToSubMeshVertexMap[originalVertexIndex];
				}

				std::set<std::size_t> neighborTrianglesIndices;
				for (std::size_t i = 0; i < 3; ++i) {
				    uint32_t vertexIndex = mesh.getTrianglesIndices()[currentTriangleIndex][i];
				    for (std::size_t neighborTriangleIndex : vertexToTriangles[vertexIndex]) {
				        if (!visitedTriangles[neighborTriangleIndex]) {
				            neighborTrianglesIndices.insert(neighborTriangleIndex);
				        }
				    }
				}
				for (std::size_t neighborTriangleIndex : neighborTrianglesIndices) {
			        trianglesQueue.push(neighborTriangleIndex);
					visitedTriangles[neighborTriangleIndex] = true;
				}
			}

			subMeshes.emplace_back(subMeshVertices, subMeshTrianglesIndices);
		}

		return subMeshes;
	}

    std::unique_ptr<ConvexHullShape3D<float>> DefaultBodyShapeGenerator::buildConvexHullShape() const {
        std::vector<MeshData> meshesData = buildMeshesData();

        if (!meshesData.empty()) {
            std::vector<Point3<float>> allVertices;
            for (const MeshData& meshData : meshesData) {
                allVertices.insert(allVertices.end(), meshData.getVertices().begin(), meshData.getVertices().end());
            }

            std::vector<Point3<float>> simplifiedVertices = MeshDataService::downsampleVertices(allVertices, mergeVerticesMaxDistance);

            try {
                return std::make_unique<ConvexHullShape3D<float>>(simplifiedVertices);
            } catch (const std::invalid_argument&) {
                //ignore build convex hull errors
            }
        }

        std::set<Point3<float>> boundingBoxPoints;
        for (const Point3<float>& point : objectEntity.getModel()->getLocalAABBox().getPoints()) {
            boundingBoxPoints.insert(point);
        }
        return std::make_unique<ConvexHullShape3D<float>>(std::vector(boundingBoxPoints.begin(), boundingBoxPoints.end()));
    }

    std::vector<std::shared_ptr<const LocalizedCollisionShape>> DefaultBodyShapeGenerator::buildLocalizedCollisionShapes() const {
        std::vector<std::shared_ptr<const LocalizedCollisionShape>> result;

        std::vector<MeshData> meshesData = buildMeshesData();
        std::size_t nextShapeIndex = 0;
        for (const MeshData& meshData : meshesData) {
            std::vector<std::unique_ptr<LocalizedCollisionShape>> localizedCollisionShapes = buildBestCollisionShapes(nextShapeIndex, meshData);
            for (std::unique_ptr<LocalizedCollisionShape>& localizedCollisionShape : localizedCollisionShapes) {
                assert(nextShapeIndex == localizedCollisionShape->shapeIndex);
                result.push_back(std::move(localizedCollisionShape));
                nextShapeIndex++;
            }
        }

        if (result.empty()) {
            auto boxLocalizedShape = std::make_unique<LocalizedCollisionShape>();
            boxLocalizedShape->shapeIndex = 0;
            boxLocalizedShape->shape = std::make_unique<const CollisionBoxShape>(objectEntity.getModel()->getLocalAABBox().getHalfSizes());
            boxLocalizedShape->transform = PhysicsTransform();
            result.push_back(std::move(boxLocalizedShape));
        }

        return result;
    }

    std::vector<std::unique_ptr<LocalizedCollisionShape>> DefaultBodyShapeGenerator::buildBestCollisionShapes(std::size_t nextShapeIndex, const MeshData& mesh) const {
        std::vector<ShapeDetectService::LocalizedShape> bestLocalizedShapes = shapeDetectService->detect(mesh);

        std::vector<std::unique_ptr<LocalizedCollisionShape>> result;
        result.reserve(bestLocalizedShapes.size());

        std::size_t shapeIndex = nextShapeIndex;
        for (ShapeDetectService::LocalizedShape& localizedShape : bestLocalizedShapes) {
            auto localizedCollisionShape = std::make_unique<LocalizedCollisionShape>();

            if (dynamic_cast<ConvexHullShape3D<float>*>(localizedShape.shape.get())) {
                std::unique_ptr<ConvexHullShape3D<float>> convexHull(dynamic_cast<ConvexHullShape3D<float>*>(localizedShape.shape.release()));
                localizedCollisionShape->shape = std::make_unique<const CollisionConvexHullShape>(std::move(convexHull));
            } else if (dynamic_cast<BoxShape<float>*>(localizedShape.shape.get())) {
                std::unique_ptr<BoxShape<float>> boxShape(dynamic_cast<BoxShape<float>*>(localizedShape.shape.release()));
                localizedCollisionShape->shape = std::make_unique<const CollisionBoxShape>(boxShape->getHalfSizes());
            } else if (dynamic_cast<SphereShape<float>*>(localizedShape.shape.get())) {
                std::unique_ptr<SphereShape<float>> sphereShape(dynamic_cast<SphereShape<float>*>(localizedShape.shape.release()));
                localizedCollisionShape->shape = std::make_unique<const CollisionSphereShape>(sphereShape->getRadius());
            } else {
                throw std::runtime_error("Unknown shape type to build optimized collision shape");
            }

            localizedCollisionShape->transform = PhysicsTransform(localizedShape.position, localizedShape.orientation);
            localizedCollisionShape->shapeIndex = shapeIndex++;

            result.push_back(std::move(localizedCollisionShape));
        }

        return result;
    }

}