#pragma once

#include <memory>
#include <vector>
#include <vulkan/vulkan.h>
#include <UrchinCommon.h>

#include "graphics/texture/TextureType.h"
#include "graphics/texture/TextureFormat.h"
#include "graphics/texture/TransparencyData.h"
#include "resources/Resource.h"

VK_DEFINE_HANDLE(VmaAllocation)

namespace urchin {

    class OffscreenRender;

    enum class TextureDataType {
        NULL_PTR,
        INT_8,
        INT_16,
        FLOAT_16,
        FLOAT_32
    };

    enum class OutputUsage {
        GRAPHICS,
        COMPUTE
    };

    class Texture final : public Resource {
        public:
            friend class PipelineProcessor;
            friend class TextureCopier;
            friend class RenderTarget;
            friend class OffscreenRender;
            friend class ScreenRender;
            friend class CaptureService;

            ~Texture() override;

            static std::shared_ptr<Texture> build(std::string, unsigned int, unsigned int, TextureFormat, const void*, const TransparencyData&, TextureDataType);
            static std::shared_ptr<Texture> buildNoData(const std::string&, unsigned int, unsigned int, TextureFormat);
            static std::shared_ptr<Texture> buildArray(std::string, unsigned int, unsigned int, unsigned int, TextureFormat, const void*, const TransparencyData&, TextureDataType);
            static std::shared_ptr<Texture> buildArrayNoData(const std::string&, unsigned int, unsigned int, unsigned int, TextureFormat);
            static std::shared_ptr<Texture> buildCubeMap(std::string, unsigned int, unsigned int, TextureFormat, const std::vector<const void*>&, const TransparencyData&, TextureDataType);

            static std::shared_ptr<Texture> buildEmptyRgba8Bits(std::string);
            static std::shared_ptr<Texture> buildEmptyGreyscale8Bits(std::string);
            static std::shared_ptr<Texture> buildEmptyArrayGreyscale32Bits(std::string);
            static std::shared_ptr<Texture> buildEmptyArrayRg32Bits(std::string);

            void enableMipmap();
            void enableTextureWriting(OutputUsage);

            void initialize();

            void updateData(const void*);

            TextureType getTextureType() const;
            unsigned int getWidth() const;
            unsigned int getHeight() const;
            unsigned int getLayer() const;
            TextureFormat getFormat() const;
            bool isDepthFormat() const;
            uint32_t getMipLevels() const;
            bool hasMipmap() const;
            const TransparencyData& getTransparencyData() const;
            OutputUsage getOutputUsage() const;

        private:
            Texture(TextureType textureType, unsigned int, unsigned int, unsigned int, TextureFormat, const std::vector<const void*>&, const TransparencyData&, TextureDataType);

            void cleanup();

            void createTextureImage();
            void uploadData(VkImageLayout);
            std::size_t getImageSize() const;
            VkImageUsageFlags getImageUsage() const;
            void transitionImageLayout(VkCommandBuffer, VkImage, VkImageLayout, VkImageLayout, uint32_t) const;
            void copyBufferToImage(VkCommandBuffer, VkBuffer, VkImage) const;
            void generateMipmaps(VkCommandBuffer, VkImage, VkFormat) const;

            bool isWritableTexture() const;
            void setLastTextureWriter(OffscreenRender*);
            OffscreenRender* getLastTextureWriter() const;

            unsigned int getBytesByPixel() const;
            VkImage getImage() const;
            VkImageView getImageView() const;
            std::vector<VkImageView> getWritableImageViews() const;
            VkFormat getVkFormat() const;

            bool isInitialized;

            TextureType textureType;
            unsigned int width;
            unsigned int height;
            unsigned int layer;
            std::size_t nbImages;
            TextureFormat format;
            std::vector<std::vector<uint8_t>> dataPtr;
            uint32_t mipLevels;
            TransparencyData transparencyData;
            bool writableTexture;
            OutputUsage outputUsage;

            OffscreenRender* lastTextureWriter;
            VkImage textureImage;
            VmaAllocation textureImageMemory;
            VkImageView textureImageView;
            std::vector<VkImageView> writableTextureImageViews;
    };

}
