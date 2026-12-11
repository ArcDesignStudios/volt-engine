#pragma once

#include <vector>

#include "volt/graphics/render_command.hpp"

namespace volt::graphics {

    class CommandBuffer {

        private:

            std::vector<RenderCommand> m_cmds;

            void calculateSortKey(RenderCommand& cmd);

        public:

            CommandBuffer() = default;
            ~CommandBuffer() = default;

            // move only
            CommandBuffer(const CommandBuffer&) = delete;
            CommandBuffer& operator=(const CommandBuffer&) = delete;
            CommandBuffer(CommandBuffer&& other) noexcept;
            CommandBuffer& operator=(CommandBuffer&& other) noexcept;

            // note: moves command into internal buffer
            // note: for lvalues
            void submitCommand(RenderCommand& cmd);

            // note: moves command into internal buffer
            // note: for rvalues
            void submitCommand(RenderCommand&& cmd);

            // thread safe command export, uses std::move
            // note: auto clears buffer while retaining capacity
            [[nodiscard]] std::vector<RenderCommand> exportCommands();

            [[nodiscard]] bool empty() const { return m_cmds.empty(); }
            [[nodiscard]] size_t size() const { return m_cmds.size(); }

    };

}
