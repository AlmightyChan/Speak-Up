#pragma once

// ============================================================================
// Safe access to BGSDefaultObjectManager entries.
//
// BGSDefaultObjectManager::GetObject() cannot be used. It gates every lookup on
// IsObjectInitialized(), which CommonLibSSE-NG implements as:
//
//     return REL::RelocateMember<bool*>(this, 0xB80, 0xBA8)[a_idx];
//
// RelocateMember DEREFERENCES the offset:
//
//     return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(a_self) + ...);
//
// so with T = bool* it reads eight bytes at the offset and uses them as an
// address. But objectInit is a bool[] ARRAY, not a pointer. When the first eight
// default objects are initialized those bytes are 01 01 01 01 01 01 01 01, so
// the lookup indexes off 0x0101010101010101 and faults:
//
//     cmp byte ptr [rdi+rax*1], 0x00     rax = 0x101010101010101, rdi = index
//
// Observed on Skyrim VR 1.4.15 with CommonLibSSE-NG 3.6.0: every voice cast that
// resolved an equip slot (kRightHandEquip = 20) crashed instantly.
//
// objects[] itself is declared OUTSIDE the SKYRIM_CROSS_VR block and sits at
// 0x020 on every runtime, so reading it directly is both correct and portable.
// The initialization check is what is broken, and skipping it costs nothing: the
// null check below covers the same ground.
// ============================================================================

namespace VSC
{
    inline RE::TESForm* DefaultObject(RE::DEFAULT_OBJECT a_object)
    {
        auto* dom = RE::BGSDefaultObjectManager::GetSingleton();
        if (!dom) return nullptr;
        return dom->objects[static_cast<std::size_t>(a_object)];
    }

    template <class T>
    inline T* DefaultObjectAs(RE::DEFAULT_OBJECT a_object)
    {
        auto* form = DefaultObject(a_object);
        return form ? form->As<T>() : nullptr;
    }
}
