#include "JelA/Memory/FixedSizeAllocators.h"

namespace jela
{
    void* FixedSizeAllocatorBase::Acquire(std::size_t n)
    {
        if (n != GetBlockSize())
            throw std::length_error("Invalid block size.");

        if (!m_FirstFreeObjectIndex.has_value()) return AllocateOverflow(n);

        const auto freeIndex = m_FirstFreeObjectIndex.value();
        assert(freeIndex < static_cast<std::uint32_t>(GetCapacity()));
        assert((!IsInUse(freeIndex) && "Index had a value, but was refering to a block that was already in use."));

        void* block = GetAddressFromIndex(freeIndex);

        // Mark as 'In Use'
        SetInUse(freeIndex, true);

        // Find next free object
        m_FirstFreeObjectIndex.reset();
        for (std::uint32_t index = freeIndex + 1; index < static_cast<std::uint32_t>(GetCapacity()); index++)
        {
            if (IsInUse(index)) continue;

            m_FirstFreeObjectIndex = index;
            break;
        }

        return block;
    }
    void FixedSizeAllocatorBase::Release(void* p) noexcept
    {
        if (p == nullptr)
        {
            OutputDebugString(_T("Trying to release a nullptr! Returning...\n"));
            return;
        }

        const ptrdiff_t ptrDifference = static_cast<std::byte*>(p) - m_pBegin;
        const auto index = static_cast<std::size_t>(ptrDifference) / GetBlockSize();

        if (p < m_pBegin ||
            index >= GetCapacity())
        {
            if (TryDeallocateOverfow(p))
                return;

            OutputDebugString(_T("Invalid pointer to release. Returning...\n"));
            return;
        }

        const auto uintIndex = static_cast<std::uint32_t>(index);

        if (!IsInUse(uintIndex))
        {
            OutputDebugString(std::format(_T("Trying to release unused memory at address {}. Returning...\n"), p).c_str());
            return;
        }

#ifndef NDEBUG
        std::memset(p, FREE_DATA_PATTERN, GetBlockSize());
#endif // NDEBUG

        SetInUse(uintIndex, false);
        if (uintIndex < m_FirstFreeObjectIndex) m_FirstFreeObjectIndex = uintIndex;
    }

    std::wstring FixedSizeAllocatorBase::OverflowMessage() const noexcept
    {
        return MemoryAllocator::OverflowMessage() + OverflowMessage(GetCapacity(), GetBlockSize(), GetBlockAlignment());
    }

    std::size_t FixedSizeAllocatorBase::AmountOfFreeBlocks() const
    {
        return GetCapacity() - AmountOfUsedBlocks();
    }
    std::size_t FixedSizeAllocatorBase::AmountOfUsedBlocks() const
    {
        std::size_t amountOfUsedBlocks = 0;

        for (std::size_t index = 0; index < GetCapacity(); index++)
            if (IsInUse(static_cast<std::uint32_t>(index))) amountOfUsedBlocks++;

        return amountOfUsedBlocks;
    }
    void FixedSizeAllocatorBase::DeleteBuffer(std::size_t capacity, std::size_t blockSize, std::size_t alignment) const
    {
        if (GetOptionalMemoryAllocator().has_value())
            operator delete(m_pBegin, GetOptionalMemoryAllocator().value());
        else ::operator delete(m_pBegin, CompleteBufferSize(capacity,blockSize,alignment), std::align_val_t{alignment});
    }
    void* FixedSizeAllocatorBase::GetAddressFromIndex(std::size_t index) const
    {
        return m_pBegin + index * GetBlockSize();
    }
    bool FixedSizeAllocatorBase::IsInUse(std::uint32_t index) const
    {
        return *(m_pInUse + sizeof(bool) * index);
    }
    void FixedSizeAllocatorBase::SetInUse(std::uint32_t index, bool value) const
    {
        *(m_pInUse + sizeof(bool) * index) = value;
    }
    tstring FixedSizeAllocatorBase::OverflowMessage(std::size_t capacity, std::size_t blockSize, std::size_t alignment)
    {
        return std::format(_T("FixedSizeAllocator with block size {}B, block aligment {}B and capacity {} was full when trying to allocate a object. Continuing with 'std::malloc'.\n"),
                           blockSize, alignment, capacity);
    }
    std::byte* FixedSizeAllocatorBase::CreateBuffer(std::size_t capacity, std::size_t blockSize, std::size_t alignment) const
    {
        const auto completeSize = CompleteBufferSize(capacity, blockSize, alignment);

        if (GetOptionalMemoryAllocator().has_value())
            return static_cast<std::byte*>(operator new (completeSize, GetOptionalMemoryAllocator().value()));
        return static_cast<std::byte*>(::operator new (completeSize, std::align_val_t{alignment}));
    }
    bool* FixedSizeAllocatorBase::StartBoolBuffer(std::size_t capacity, std::size_t blockSize, std::size_t alignment) const
    {
        void* pBoolStart = m_pBegin + DataSize(capacity, blockSize);
        return static_cast<bool*>(std::memmove(pBoolStart, pBoolStart, NonDataSize(capacity, alignment)));
    }
}
