//
// Created by stuka on 10.12.2026.
//

export module sgf.render:graph_slot;

import std;

export namespace sgf::render
{
    /// First base of every graph resource stored in SystemContext.
    /// No virtual functions, so the scheduler can reach it through the type-erased slot.
    /// A concrete resource keeps its slot kind as the first base.
    /// pool_key is typeIndex of that kind: every image shares GraphImage, every buffer shares GraphBuffer.
    struct GraphSlot
    {
        std::uint32_t pool_key {};
        /// Already owned by the frame (swapchain, history). The scheduler does not allocate it.
        bool imported = false;

    protected:
        explicit GraphSlot(std::uint32_t key) noexcept :
            pool_key(key)
        { }
    };

    /// Slot kind that a pool can allocate.
    /// validate checks the request. matches checks a free or freshly created object.
    /// bind writes the issued object into the slot. unbind clears it on release.
    template<class Slot, class Pooled>
    concept GraphPoolSlot =
        std::derived_from<Slot, GraphSlot>
        && requires(Slot& slot, const Slot& readonly, Pooled& pooled, const Pooled& readonly_pooled)
        {
            { readonly.validate() } -> std::convertible_to<std::error_code>;
            { slot.matches(readonly_pooled) } -> std::convertible_to<bool>;
            slot.bind(pooled);
            slot.unbind();
        };
}
