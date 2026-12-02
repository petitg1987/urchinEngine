#include <stdexcept>
#include <UrchinCommon.h>

#include "loader/model/LoaderUrchinAnim.h"
#include "loader/model/ModelTextReader.h"

namespace urchin {

    std::shared_ptr<ConstAnimation> LoaderUrchinAnim::loadFromFile(const std::string& filename, const std::map<std::string, std::string, std::less<>>&) {
        ModelTextReader reader(filename);

        //numFrames
        std::string_view line = reader.nextLine();
        reader.nextToken(line);
        auto numFrames = reader.nextNumber<unsigned int>(line);

        //numBones
        line = reader.nextLine();
        reader.nextToken(line);
        auto numBones = reader.nextNumber<unsigned int>(line);

        //frameRates
        line = reader.nextLine();
        reader.nextToken(line);
        auto frameRate = reader.nextNumber<unsigned int>(line);

        //numAnimatedComponents
        line = reader.nextLine();
        reader.nextToken(line);
        auto numAnimatedComponents = reader.nextNumber<unsigned int>(line);

        //hierarchy
        std::vector<BoneInfo> boneInfos(numBones);
        reader.nextLine(); //line = "hierarchy {"
        for (auto& boneInfo : boneInfos) {
            line = reader.nextLine();
            boneInfo.name = reader.nextQuotedString(line);
            boneInfo.parent = reader.nextNumber<int>(line);
            boneInfo.flags = reader.nextNumber<unsigned int>(line);
            boneInfo.startIndex = reader.nextNumber<int>(line);
        }
        reader.nextLine(); //line = "}"

        //bounds
        std::vector<AABBox<float>> bboxes;
        bboxes.reserve(numFrames);
        reader.nextLine(); //line = "bounds {"
        for (unsigned int i = 0; i < numFrames; i++) {
            line = reader.nextLine();
            Point3<float> min;
            Point3<float> max;
            min.X = reader.nextNumber<float>(line);
            min.Y = reader.nextNumber<float>(line);
            min.Z = reader.nextNumber<float>(line);
            reader.nextToken(line);
            max.X = reader.nextNumber<float>(line);
            max.Y = reader.nextNumber<float>(line);
            max.Z = reader.nextNumber<float>(line);
            bboxes.emplace_back(min, max);
        }
        reader.nextLine(); //line = "}"

        //baseframe
        std::vector<BaseFrameBone> baseFrame(numBones);
        reader.nextLine(); //line = "baseframe {"
        for (auto& bf : baseFrame) {
            line = reader.nextLine();
            bf.pos.X = reader.nextNumber<float>(line);
            bf.pos.Y = reader.nextNumber<float>(line);
            bf.pos.Z = reader.nextNumber<float>(line);
            reader.nextToken(line);
            bf.orient.X = reader.nextNumber<float>(line);
            bf.orient.Y = reader.nextNumber<float>(line);
            bf.orient.Z = reader.nextNumber<float>(line);
            bf.orient.computeW();
        }
        reader.nextLine(); //line = "}"

        //frames
        std::vector<std::vector<Bone>> skeletonFrames(numFrames);
        std::vector<float> animFrameData(numAnimatedComponents);
        for (unsigned int frameIndex = 0; frameIndex < numFrames; ++frameIndex) {
            skeletonFrames[frameIndex].resize(numBones);

            reader.nextLine(); //line = "frame ? {"
            line = {};
            for (float& afd : animFrameData) {
                afd = reader.nextNumberAcrossLines<float>(line);
            }

            //build frame skeleton from the collected data
            for (unsigned int i = 0; i < numBones; ++i) {
                const BaseFrameBone& baseBone = baseFrame[i];
                std::size_t j = 0;

                Point3<float> animatedPos = baseBone.pos;
                Quaternion<float> animatedOrient = baseBone.orient;

                if ((boneInfos[i].flags) & 1u) { //Tx
                    animatedPos.X = animFrameData[(std::size_t)boneInfos[i].startIndex + j];
                    ++j;
                }

                if ((boneInfos[i].flags) & 2u) { //Ty
                    animatedPos.Y = animFrameData[(std::size_t)boneInfos[i].startIndex + j];
                    ++j;
                }

                if ((boneInfos[i].flags) & 4u) { //Tz
                    animatedPos.Z = animFrameData[(std::size_t)boneInfos[i].startIndex + j];
                    ++j;
                }

                if ((boneInfos[i].flags) & 8u) { //Qx
                    animatedOrient.X = animFrameData[(std::size_t)boneInfos[i].startIndex + j];
                    ++j;
                }

                if ((boneInfos[i].flags) & 16u) { //Qy
                    animatedOrient.Y = animFrameData[(std::size_t)boneInfos[i].startIndex + j];
                    ++j;
                }

                if ((boneInfos[i].flags) & 32u) { //Qz
                    animatedOrient.Z = animFrameData[(std::size_t)boneInfos[i].startIndex + j];
                }

                //computes orient quaternion's w value
                animatedOrient.computeW();

                //we assume that this bone's parent has already been calculated, i.e. bone's ID should never be smaller than its parent ID.
                Bone* thisBone = &skeletonFrames[frameIndex][i];

                int parent = boneInfos[i].parent;
                thisBone->parent = parent;
                thisBone->name = boneInfos[i].name;

                //has parent ?
                if (thisBone->parent < 0) {
                    thisBone->pos = animatedPos;
                    thisBone->orient = animatedOrient;
                } else {
                    const Bone* parentBone = &skeletonFrames[frameIndex][(std::size_t)parent];

                    //adds positions
                    Point3<float> rotatedPosition = parentBone->orient.rotatePoint(animatedPos);
                    thisBone->pos.X = rotatedPosition.X + parentBone->pos.X;
                    thisBone->pos.Y = rotatedPosition.Y + parentBone->pos.Y;
                    thisBone->pos.Z = rotatedPosition.Z + parentBone->pos.Z;

                    //concatenates rotations
                    thisBone->orient = (parentBone->orient * animatedOrient).normalize();
                }

                if (thisBone->pos.isEqual(baseBone.pos, 0.0001f) && thisBone->orient.isEqualOrientation(baseBone.orient, 0.0001f)) {
                    thisBone->sameAsBasePose = true;
                } else {
                    thisBone->sameAsBasePose = false;
                }
            }

            reader.nextLine(); //line = "}"
        }

        return std::make_shared<ConstAnimation>(filename, numFrames, numBones, frameRate, skeletonFrames, std::move(bboxes));
    }
}
