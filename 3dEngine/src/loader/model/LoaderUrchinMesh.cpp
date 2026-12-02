#include <stdexcept>
#include <UrchinCommon.h>

#include "loader/model/LoaderUrchinMesh.h"
#include "loader/model/ModelTextReader.h"
#include "resources/ResourceRetriever.h"
#include "resources/material/MaterialBuilder.h"

namespace urchin {

    std::shared_ptr<ConstMeshes> LoaderUrchinMesh::loadFromFile(const std::string& filename, const std::map<std::string, std::string, std::less<>>&) {
        ModelTextReader reader(filename);

        //numBones
        std::string_view line = reader.nextLine();
        reader.nextToken(line);
        auto numBones = reader.nextNumber<std::size_t>(line);

        //numMeshes
        line = reader.nextLine();
        reader.nextToken(line);
        auto numMeshes = reader.nextNumber<std::size_t>(line);

        //bones
        std::vector<Bone> baseSkeleton(numBones);
        reader.nextLine(); //line = "joints {"
        for (std::size_t i = 0; i < numBones; i++) {
            line = reader.nextLine();
            Bone& bone = baseSkeleton[i];
            bone.name = reader.nextQuotedString(line);
            bone.parent = reader.nextNumber<int>(line);
            reader.nextToken(line);
            bone.pos.X = reader.nextNumber<float>(line);
            bone.pos.Y = reader.nextNumber<float>(line);
            bone.pos.Z = reader.nextNumber<float>(line);
            reader.nextToken(line);
            bone.orient.X = reader.nextNumber<float>(line);
            bone.orient.Y = reader.nextNumber<float>(line);
            bone.orient.Z = reader.nextNumber<float>(line);
            bone.orient.computeW();
        }
        reader.nextLine(); //line = "}"

        //mesh
        std::vector<std::unique_ptr<const ConstMesh>> constMeshes;
        for (std::size_t ii = 0; ii < numMeshes; ii++) {
            reader.nextLine(); //line = "mesh {"

            //mesh name
            line = reader.nextLine();
            reader.nextToken(line);
            std::string meshName = reader.nextQuotedString(line);

            //material
            std::shared_ptr<Material> material;
            line = reader.nextLine();
            reader.nextToken(line);
            std::string materialFilename = reader.nextQuotedString(line);
            if (materialFilename.empty() || materialFilename == "default") {
                std::array<unsigned char, 4> defaultAlbedoColor({177, 106, 168, 255});
                material = MaterialBuilder::create("defaultMaterial", defaultAlbedoColor)->build();
            } else {
                material = ResourceRetriever::instance().getResource<Material>(materialFilename);
            }

            //numVertices
            line = reader.nextLine();
            reader.nextToken(line);
            auto numVertices = reader.nextNumber<std::size_t>(line);

            //vertices
            std::vector<Vertex> vertices(numVertices);
            std::vector<Point2<float>> texCoords(numVertices);
            for (std::size_t i = 0; i < numVertices; i++) {
                line = reader.nextLine();
                reader.nextToken(line);
                vertices[i].linkedVerticesGroupId = reader.nextNumber<unsigned int>(line);
                reader.nextToken(line);
                texCoords[i].X = reader.nextNumber<float>(line);
                texCoords[i].Y = reader.nextNumber<float>(line);
                reader.nextToken(line);
                vertices[i].weightStart = reader.nextNumber<int>(line);
                vertices[i].weightCount = reader.nextNumber<int>(line);
            }

            //numTriangles
            line = reader.nextLine();
            reader.nextToken(line);
            auto numTriangles = reader.nextNumber<std::size_t>(line);

            //triangles indices
            std::vector<std::array<uint32_t, 3>> trianglesIndices;
            trianglesIndices.reserve(numTriangles);
            for (std::size_t i = 0; i < numTriangles; i++) {
                line = reader.nextLine();
                reader.nextToken(line);
                auto index1 = reader.nextNumber<uint32_t>(line);
                auto index2 = reader.nextNumber<uint32_t>(line);
                auto index3 = reader.nextNumber<uint32_t>(line);
                trianglesIndices.push_back({index1, index2, index3});
            }

            //numWeights
            line = reader.nextLine();
            reader.nextToken(line);
            auto numWeights = reader.nextNumber<std::size_t>(line);

            //weights
            std::vector<Weight> weights(numWeights);
            for (std::size_t i = 0; i < numWeights; i++) {
                line = reader.nextLine();
                reader.nextToken(line);
                weights[i].boneIndex = reader.nextNumber<std::size_t>(line);
                weights[i].bias = reader.nextNumber<float>(line);
                reader.nextToken(line);
                weights[i].pos.X = reader.nextNumber<float>(line);
                weights[i].pos.Y = reader.nextNumber<float>(line);
                weights[i].pos.Z = reader.nextNumber<float>(line);
            }
            reader.nextLine(); //line = "}"

            constMeshes.push_back(std::make_unique<ConstMesh>(meshName, material, vertices, texCoords, trianglesIndices, weights, baseSkeleton));
        }

        return ConstMeshes::fromMeshesFile(filename, std::move(constMeshes));
    }

}
