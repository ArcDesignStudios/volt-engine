#include "volt/graphics/command_buffer.hpp"

namespace volt::graphics {

    void CommandBuffer::calculateSortKey(RenderCommand& cmd)
    {
        uint64_t passBits = static_cast<uint64_t>(cmd.pass) & 0xFFFF;

        // if UI, skip packing everything and just pack the render pass
        if (cmd.pass == RenderPass::UI) {
            cmd.sortKey = (passBits << 48);
            return;
        }

        uint64_t pipelineBits = static_cast<uint64_t>(cmd.pipeline.id) & 0xFFFF;        
        uint64_t shaderBits = static_cast<uint64_t>(cmd.shader.id) & 0xFFFF;
        uint64_t meshBits = static_cast<uint64_t>(cmd.mesh.id) & 0xFFFF;

        cmd.sortKey = (passBits << 48) | (pipelineBits << 32) | (shaderBits << 16) | meshBits;   
    }

    // l value
    void CommandBuffer::submitCommand(RenderCommand& cmd) {
        if (!cmd.isValid()) {
            return;
        }

        this->calculateSortKey(cmd);
        m_cmds.push_back(cmd); // copy command to vector storage
    }

    // r value
    void CommandBuffer::submitCommand(RenderCommand&& cmd) {
        if (!cmd.isValid()) {
            return;
        }

        this->calculateSortKey(cmd);
        m_cmds.push_back(std::move(cmd)); // move command to vector storage
    }



    std::vector<RenderCommand> CommandBuffer::exportCommands() {
        std::vector<RenderCommand> output;
        {            
            output.reserve(output.size() + m_cmds.size());

            output.insert(
                output.end(),
                std::make_move_iterator(m_cmds.begin()),
                std::make_move_iterator(m_cmds.end())
            );

            // clear while keeping capcaity 
            m_cmds.clear();
        }

        return output; // return vector
    }
}
