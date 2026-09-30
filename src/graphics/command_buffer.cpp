#include "volt/graphics/command_buffer.hpp"
#include <mutex>

namespace volt::graphics {

    void CommandBuffer::calculateSortKey(RenderCommand& cmd)
    {
        uint64_t passBits     = static_cast<uint64_t>(cmd.pass) & 0xFFFF;
        uint64_t pipelineBits = static_cast<uint64_t>(cmd.pipeline.id) & 0xFFFF;        
        uint64_t shaderBits   = static_cast<uint64_t>(cmd.shader.id) & 0xFFFF;
        uint64_t meshBits     = static_cast<uint64_t>(cmd.mesh.id) & 0xFFFF;

        cmd.sortKey = (passBits << 48) | (pipelineBits << 32) | (shaderBits << 16) | meshBits;   
    }

    CommandBuffer::CommandBuffer(CommandBuffer&& other) noexcept {
        // lock the 'other' object while moving data
        std::lock_guard<std::mutex> lock(other.m_mutex);
        m_cmds = std::move(other.m_cmds);
    }

    CommandBuffer& CommandBuffer::operator=(CommandBuffer&& other) noexcept {
        // prevent self-assignment
        if (this != &other) {
            // lock both mutexes to safely transfer state (prevent deadlock)
            std::scoped_lock lock(m_mutex, other.m_mutex);
            m_cmds = std::move(other.m_cmds);
        }
        return *this;
    }

    // l value
    void CommandBuffer::submitCommand(RenderCommand& cmd) {
        if (!cmd.isValid()) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_mutex); // release mutex automatically
        this->calculateSortKey(cmd);
        m_cmds.push_back(cmd); // copy command to vector storage
    }

    // r value
    void CommandBuffer::submitCommand(RenderCommand&& cmd) {
        if (!cmd.isValid()) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_mutex); // release mutex automatically
        this->calculateSortKey(cmd);
        m_cmds.push_back(std::move(cmd)); // move command to vector storage
    }



    std::vector<RenderCommand> CommandBuffer::exportCommands() {
        std::vector<RenderCommand> output;

        {
            std::lock_guard<std::mutex> lock(m_mutex); // get lock before proceeding
            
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
