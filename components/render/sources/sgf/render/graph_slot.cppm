//
// Created by stuka on 10.12.2026.
//

export module sgf.render:graph_slot;

import std;
import sgf.rhi;
export import :resource_access;

export namespace sgf::render
{
    /// First base of every graph resource stored in SystemContext.
    /// The virtual functions live on this base, so it stays at offset zero.
    /// A concrete resource keeps its slot kind as the first base.
    /// pool_key is typeIndex of that kind: every image shares GraphImage, every buffer shares GraphBuffer.
    struct GraphSlot
    {
        std::uint32_t pool_key {};
        /// Already owned by the frame (swapchain, history). The scheduler does not allocate it.
        bool imported = false;

        virtual ~GraphSlot() = default;

        /// Records the barrier for this use. The command buffer is already begun.
        [[nodiscard]] virtual std::error_code barrier(rhi::ICommandBuffer* commands, ResourceAccess access) = 0;

        /// GPU object stored in the slot. Null before bind and after unbind.
        [[nodiscard]] virtual void* object() const noexcept = 0;

        /// Checks the request before the pool looks for a match.
        [[nodiscard]] virtual std::error_code validate() const = 0;

        /// Clears the stored GPU object when the pool takes it back.
        virtual void unbind() noexcept = 0;

        /// Returns an imported resource to its owner after the last use.
        [[nodiscard]] virtual std::error_code restore(rhi::ICommandBuffer*)
        {
            return {};
        }

    protected:
        explicit GraphSlot(std::uint32_t key) noexcept :
            pool_key(key)
        { }

        GraphSlot(const GraphSlot&) = default;
        GraphSlot(GraphSlot&&) noexcept = default;
        GraphSlot& operator=(const GraphSlot&) = default;
        GraphSlot& operator=(GraphSlot&&) noexcept = default;
    };

    /// Slot kind that a pool can allocate.
    /// validate and unbind come from GraphSlot.
    /// matches checks a free or freshly created object. bind writes it into the slot.
    template<class Slot, class Pooled>
    concept GraphPoolSlot =
        std::derived_from<Slot, GraphSlot>
        && requires(Slot& slot, Pooled& pooled, const Pooled& readonly_pooled)
        {
            { slot.matches(readonly_pooled) } -> std::convertible_to<bool>;
            slot.bind(pooled);
        };
}
