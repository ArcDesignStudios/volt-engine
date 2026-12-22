#pragma once

#include <cstdint>
#include <bgfx/bgfx.h>

namespace volt::graphics {

    class ResourceManager;
    class Renderer;

    enum class PipelineCullMode {
        None, // double-sided
        CW, // clock wise
        CCW // counter-clockwise (default)
    };

    enum class PipelineBlendMode {
        Opaque,
        AlphaBlend,
        Additive
    };

    struct PipelineDescriptor {
        bool depthTest = true; // when enabled, pixels behind existing geometry are hidden
        bool depthWrite = true; // controls if this update updates the depth buffer
        bool msaa = true; // enable smooth geometry edges
        PipelineCullMode cullMode = PipelineCullMode::CCW;
        PipelineBlendMode blendMode = PipelineBlendMode::Opaque;
    };

    class Pipeline {

        private:

            std::uint64_t m_state;

            friend class ResourceManager;
            friend class Renderer;

            explicit Pipeline(const PipelineDescriptor& desc) {
                this->buildState(desc);
            }

            void buildState(const PipelineDescriptor& desc)
            {
                uint64_t state = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;

                // depth state
                if (desc.depthWrite) {
                    state |= BGFX_STATE_WRITE_Z;
                }
                if (desc.depthTest) {
                    state |= BGFX_STATE_DEPTH_TEST_LESS;
                }

                // culling
                switch (desc.cullMode) {
                    case PipelineCullMode::None:
                        break; // render both sides

                    case PipelineCullMode::CW:
                        state |= BGFX_STATE_CULL_CW;
                        break;

                    case PipelineCullMode::CCW:
                        state |= BGFX_STATE_CULL_CCW;
                        break;
                }

                // blending
                switch (desc.blendMode) {
                    case PipelineBlendMode::Opaque:
                        break;

                    case PipelineBlendMode::AlphaBlend:
                        state |= BGFX_STATE_BLEND_FUNC(
                            BGFX_STATE_BLEND_SRC_ALPHA,
                            BGFX_STATE_BLEND_INV_SRC_ALPHA
                        );
                        break;

                    case PipelineBlendMode::Additive:
                        state |= BGFX_STATE_BLEND_FUNC(
                            BGFX_STATE_BLEND_SRC_ALPHA,
                            BGFX_STATE_BLEND_ONE
                        );
                        break;
                }

                // msaa
                if (desc.msaa) {
                    state |= BGFX_STATE_MSAA;
                }

                m_state = state;
            }

        public:

            ~Pipeline() = default;

            // move but not copy
            Pipeline(const Pipeline&) = delete;
            Pipeline& operator=(const Pipeline&) = delete;
            Pipeline(Pipeline&&) noexcept = default;
            Pipeline& operator=(Pipeline&&) noexcept = default;

            std::uint64_t getState() {
                return m_state;
            }


    };




}

