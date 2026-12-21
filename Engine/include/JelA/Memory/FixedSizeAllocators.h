#ifndef FIXEDSIZEALLOCATORS_H
#define FIXEDSIZEALLOCATORS_H

#include <cassert>
#include <optional>
#include <ranges>

#include "MemoryAllocator.h"

namespace jela
{
    class FixedSizeAllocatorBase : public MemoryAllocator
    {
    public:

        template <typename T>
        explicit FixedSizeAllocatorBase(std::type_identity<T>, std::size_t capacity, std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
            MemoryAllocator{alloc},
            m_FirstFreeObjectIndex{0}
        {
            constexpr std::size_t blockSize = sizeof(T);
            constexpr std::size_t alignment = Alignment<T>();
            static_assert(blockSize % alignment == 0);

            m_pBegin = CreateBuffer(capacity, blockSize, alignment);
            m_pInUse = StartBoolBuffer(capacity, blockSize, alignment);

#ifndef NDEBUG
            std::memset(m_pBegin, FREE_DATA_PATTERN, DataSize(capacity, blockSize));
            std::memset(m_pInUse, IN_USE_PATTERN, NonDataSize(capacity, alignment));
#endif // NDEBUG

            std::memset(m_pInUse, 0, sizeof(bool) * capacity);
        }

        ~FixedSizeAllocatorBase() override = default;

        FixedSizeAllocatorBase(const FixedSizeAllocatorBase& other) = delete;
        FixedSizeAllocatorBase& operator=(const FixedSizeAllocatorBase& other) = delete;

        FixedSizeAllocatorBase(FixedSizeAllocatorBase&& other) noexcept = default;      // Defined
        FixedSizeAllocatorBase& operator=(FixedSizeAllocatorBase&& other) noexcept = delete;

        void* Acquire(std::size_t n) override;
        void Release(void* p) noexcept override;
        tstring OverflowMessage() const noexcept override;

        static constexpr std::size_t DataSize(std::size_t capacity, std::size_t blockSize)
        {
            return blockSize * capacity;
        }
        static constexpr std::size_t NonDataSize(std::size_t capacity, std::size_t alignment)
        {
            auto boolSize = sizeof(bool) * capacity;

            // -------------------------------------------------------------------------------------------
            // Add trailing padding
            if (boolSize % alignment != 0)
            {
                const auto boolSizeAligned = (boolSize / alignment + 1) * alignment;
                assert(boolSizeAligned > boolSize);
                assert(boolSizeAligned % alignment == 0);
                boolSize = boolSizeAligned;
            }
            // -------------------------------------------------------------------------------------------

            return boolSize;
        }
        static constexpr std::size_t CompleteBufferSize(size_t capacity, std::size_t blockSize, std::size_t alignment)
        {
            return DataSize(capacity, blockSize) + NonDataSize(capacity, alignment);
        }

        constexpr virtual std::size_t GetCapacity() const = 0;
        constexpr virtual std::size_t GetBlockSize() const = 0;
        constexpr virtual std::size_t GetBlockAlignment() const = 0;

        constexpr std::size_t DataSize() const { return DataSize(GetCapacity(), GetBlockSize()); }
        constexpr std::size_t NonDataSize() const { return NonDataSize(GetCapacity(), GetBlockAlignment()); }
        constexpr std::size_t CompleteBufferSize() const { return DataSize() + NonDataSize(); }

        std::size_t AmountOfFreeBlocks() const;
        std::size_t AmountOfUsedBlocks() const;

    protected:
        template <typename T>
        static consteval std::size_t Alignment()
        {
            return std::max(alignof(T), alignof(bool));
        }

        void DeleteBuffer(std::size_t capacity, std::size_t blockSize, std::size_t alignment) const;
    private:

        static constexpr uint8_t FREE_DATA_PATTERN = 0xAA;
        static constexpr uint8_t IN_USE_PATTERN = 0xBB;

        std::byte* m_pBegin; // Reserved buffer
        bool* m_pInUse;

        std::optional<std::uint32_t> m_FirstFreeObjectIndex;

        void* GetAddressFromIndex(std::size_t index) const;
        bool IsInUse(std::uint32_t index) const;
        void SetInUse(std::uint32_t index, bool value) const;

        static tstring OverflowMessage(std::size_t capacity, std::size_t blockSize, std::size_t alignment);

        std::byte* CreateBuffer(std::size_t capacity, std::size_t blockSize, std::size_t alignment) const;
        bool* StartBoolBuffer(std::size_t capacity, std::size_t blockSize, std::size_t alignment) const;
    };

    class FixedSizeAllocator : public FixedSizeAllocatorBase
    {
    public:
        template <typename T>
        explicit FixedSizeAllocator(std::type_identity<T> t, std::size_t capacity):
            FixedSizeAllocator{t, capacity, std::nullopt}
        {}

        template <typename T>
        explicit FixedSizeAllocator(std::type_identity<T> t, std::size_t capacity, MemoryAllocator& alloc):
            FixedSizeAllocator{t, capacity, std::optional<std::reference_wrapper<MemoryAllocator>>{alloc}}
        {}
        ~FixedSizeAllocator() override
        {
            DeleteBuffer(m_Capacity,m_BlockSize,m_BlockAlignment);
        }
        FixedSizeAllocator(const FixedSizeAllocator& other) = delete;
        FixedSizeAllocator& operator=(const FixedSizeAllocator& other) = delete;

        FixedSizeAllocator(FixedSizeAllocator&& other) noexcept = default;      // Defined
        FixedSizeAllocator& operator=(FixedSizeAllocator&& other) noexcept = delete;

        constexpr std::size_t GetCapacity() const override{ return m_Capacity; }
        constexpr std::size_t GetBlockSize() const override{ return m_BlockSize; }
        constexpr std::size_t GetBlockAlignment() const override{ return m_BlockAlignment; }
    private:
        template <typename T>
        explicit FixedSizeAllocator(std::type_identity<T> t, std::size_t capacity, std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
            FixedSizeAllocatorBase{t, capacity, alloc},
            m_Capacity{capacity},
            m_BlockSize{sizeof(T)},
            m_BlockAlignment{Alignment<T>()}
        {}

        const std::size_t m_Capacity;
        const std::size_t m_BlockSize;
        const std::size_t m_BlockAlignment;
    };

    template <typename T, std::size_t N = 0>
    class TypeAllocator;
    template <typename T, std::size_t N>
    class TypeAllocator : public FixedSizeAllocatorBase
    {
        static constexpr std::size_t CAPACITY = N;
        static constexpr std::size_t BLOCK_SIZE = sizeof(T);
        static constexpr std::size_t BLOCK_ALIGNMENT = Alignment<T>();
    public:
        static_assert(N > 0, "Amount of objects must be greater than 0");

        explicit TypeAllocator():
           TypeAllocator{std::nullopt}
        {}
        explicit TypeAllocator(MemoryAllocator& alloc):
            TypeAllocator{std::optional<std::reference_wrapper<MemoryAllocator>>{alloc}}
        {}
        ~TypeAllocator() override
        {
            DeleteBuffer(CAPACITY, BLOCK_SIZE, BLOCK_ALIGNMENT);
        }

        constexpr std::size_t GetCapacity() const override{ return CAPACITY; }
        constexpr std::size_t GetBlockSize() const override{ return BLOCK_SIZE; }
        constexpr std::size_t GetBlockAlignment() const override{ return BLOCK_ALIGNMENT; }

    private:
        explicit TypeAllocator(std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
           FixedSizeAllocatorBase{std::type_identity<T>{}, N, alloc}
        {}
    };

    template <typename T>
    class TypeAllocator<T, 0> final : public FixedSizeAllocatorBase
    {
        static constexpr std::size_t BLOCK_SIZE = sizeof(T);
        static constexpr std::size_t BLOCK_ALIGNMENT = Alignment<T>();
    public:
        explicit TypeAllocator(std::size_t capacity):
            TypeAllocator{capacity, std::nullopt}
        {}

        explicit TypeAllocator(std::size_t capacity, MemoryAllocator& alloc):
            TypeAllocator{capacity, std::optional<std::reference_wrapper<MemoryAllocator>>{alloc}}
        {}
        ~TypeAllocator() override
        {
            DeleteBuffer(m_Capacity, BLOCK_SIZE, BLOCK_ALIGNMENT);
        }
        TypeAllocator(const TypeAllocator& other) = delete;
        TypeAllocator& operator=(const TypeAllocator& other) = delete;

        TypeAllocator(TypeAllocator&& other) noexcept = default;      // Defined
        TypeAllocator& operator=(TypeAllocator&& other) noexcept = delete;

        constexpr std::size_t GetCapacity() const override{ return m_Capacity; }
        constexpr std::size_t GetBlockSize() const override{ return BLOCK_SIZE; }
        constexpr std::size_t GetBlockAlignment() const override{ return BLOCK_ALIGNMENT; }
    private:
        explicit TypeAllocator(std::size_t capacity, std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
            FixedSizeAllocatorBase{std::type_identity<T>{}, capacity, alloc},
            m_Capacity{capacity}
        {
            assert(capacity > 0 && "Amount of objects must be greater than 0");
        }

        const std::size_t m_Capacity;
    };
}

#endif //FIXEDSIZEALLOCATORS_H
