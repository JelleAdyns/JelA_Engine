#ifndef SINGLELINKALLOCATOR_H
#define SINGLELINKALLOCATOR_H

#include <cassert>
#include <cstdint>

#include "MemoryAllocator.h"

namespace jela
{

    class SingleLinkAllocatorBase : public MemoryAllocator
    {
        struct Header
        {
            std::size_t blockCount{};
        };
        struct Block final : Header
        {
            static constexpr std::size_t size = 32;
            static constexpr std::size_t infoSize = sizeof(Header) + sizeof(Block*);

            alignas(std::max_align_t) Block* next {nullptr};
            uint8_t data[size - infoSize]{};

            static_assert(infoSize <= size);
        };

    public:

        explicit SingleLinkAllocatorBase(std::size_t bufferSize, bool allowLargerBuffer, std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
            MemoryAllocator{alloc},
            m_pHead{ CreateBuffer(CalculateAmountOfBlocks(bufferSize, allowLargerBuffer)) }
        {
            assert(m_pHead != nullptr);

            if (!allowLargerBuffer && bufferSize < MINIMUM_BUFFER_SIZE)
            {
                delete [] m_pHead;
                throw std::length_error{std::format("Couldn't allocate the minimum required size ({}B). "
                                                    "Either allow for a larger buffer or request a larger buffersize.",
                                                    MINIMUM_BUFFER_SIZE)};
            }

#ifndef NDEBUG
            std::memset(m_pHead, HEAD_PATTERN, sizeof(Block));
            std::memset(m_pHead + 1, FREE_DATA_PATTERN, sizeof(Block) * (CalculateAmountOfBlocks(bufferSize, allowLargerBuffer) - 1));
#endif

            m_pHead->blockCount = 0;
            m_pHead->next = m_pHead + 1;

            m_pHead->next->blockCount = CalculateAmountOfBlocks(bufferSize, allowLargerBuffer) - 1; //Exclude Head block
            m_pHead->next->next = nullptr;

        }
        SingleLinkAllocatorBase(const SingleLinkAllocatorBase& other) = delete;
        SingleLinkAllocatorBase& operator=(const SingleLinkAllocatorBase& other) = delete;

        SingleLinkAllocatorBase(SingleLinkAllocatorBase&& other) noexcept = default;      // Defined
        SingleLinkAllocatorBase& operator=(SingleLinkAllocatorBase&& other) noexcept = delete;

        ~SingleLinkAllocatorBase() override
        {
            if (GetOptionalMemoryAllocator().has_value())
                operator delete(m_pHead, GetOptionalMemoryAllocator().value());
            else delete[] m_pHead;
        }

        void* Acquire(std::size_t n) override;
        void Release(void* p) noexcept override;
        tstring OverflowMessage() const noexcept override;

        constexpr virtual std::size_t RequestedSize() const = 0;
        constexpr virtual std::size_t GetTotalBlocks() const = 0;

        constexpr std::size_t AmountOfDataBlocks() const;
        constexpr std::size_t CompleteBufferSize() const;
        std::size_t AmountOfFreeBlocks() const;
        std::size_t AmountOfOccupiedBlocks() const;
        static constexpr std::size_t BLOCK_SIZE = sizeof(Block);
        static constexpr std::size_t BLOCK_HEADER_SIZE = sizeof(Header);

        static constexpr std::size_t MINIMUM_BUFFER_SIZE = sizeof(Block) * 2;

    protected:
        // subtracting Header size from Block size because the header does not always count as data
        static constexpr std::size_t BLOCK_DATA_SIZE = sizeof(Block) - sizeof(Header);
        static constexpr std::size_t CalculateAmountOfBlocks(std::size_t requestedSize, bool allowLarger)
        {
            return allowLarger ?
                    requestedSize / BLOCK_DATA_SIZE + (requestedSize % BLOCK_DATA_SIZE > 0 ? 1 : 0) + 1 :
                    requestedSize / BLOCK_SIZE;
        }

    private:

        static void MergeFreeMemory(Block* pBlockToMerge, Block* pNextBlock);

        static constexpr uint8_t FREE_DATA_PATTERN = 0xEE;
        static constexpr uint8_t HEAD_PATTERN = 0xFF;
        static constexpr uint8_t ALLOC_PATTERN = 0x00;
        static constexpr uint8_t ALLOC_PADDING_PATTERN = 0xFC;

        Block* const m_pHead;

        static tstring OverflowMessage(std::size_t requestedBytes);
        Block* CreateBuffer(size_t totalBlocks) const;
    };

    class SingleLinkAllocator : public SingleLinkAllocatorBase
    {
    public:
        explicit SingleLinkAllocator(std::size_t bufferSize, bool allowLargerBuffer = true) :
            SingleLinkAllocator{bufferSize, allowLargerBuffer, std::nullopt}
        {}
        explicit SingleLinkAllocator(std::size_t bufferSize, bool allowLargerBuffer, MemoryAllocator& alloc) :
            SingleLinkAllocator{bufferSize, allowLargerBuffer, std::optional<std::reference_wrapper<MemoryAllocator>>{alloc}}
        {}
        constexpr std::size_t RequestedSize() const override { return m_RequestedBytes; }
        constexpr std::size_t GetTotalBlocks() const override { return m_AmountOfBlocks; }
    private:
        explicit SingleLinkAllocator(std::size_t bufferSize, bool allowLargerBuffer, std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
            SingleLinkAllocatorBase{bufferSize, allowLargerBuffer, alloc},
            m_RequestedBytes{ bufferSize },
            m_AmountOfBlocks{ CalculateAmountOfBlocks(bufferSize, allowLargerBuffer) }
        {}

        const std::size_t m_RequestedBytes;
        const std::size_t m_AmountOfBlocks;
    };

    template <std::size_t BUFFER_SIZE, bool ALLOW_LARGER = true>
    class BufferAllocator final : public SingleLinkAllocatorBase
    {
    public:
        static_assert(BUFFER_SIZE > 0, "Buffer size must be greater than 0.");

        BufferAllocator():
            BufferAllocator{BUFFER_SIZE, ALLOW_LARGER, std::nullopt}
        {}
        explicit BufferAllocator(MemoryAllocator& alloc):
            BufferAllocator{BUFFER_SIZE, ALLOW_LARGER, std::optional<std::reference_wrapper<MemoryAllocator>>{alloc}}
        {}

        static constexpr std::size_t TOTAL_BLOCKS = CalculateAmountOfBlocks(BUFFER_SIZE, ALLOW_LARGER);

        constexpr std::size_t RequestedSize() const override { return BUFFER_SIZE; }
        constexpr std::size_t GetTotalBlocks() const override { return TOTAL_BLOCKS; }

    private:
        explicit BufferAllocator(std::size_t bufferSize, bool allowLargerBuffer, std::optional<std::reference_wrapper<MemoryAllocator>> alloc):
           SingleLinkAllocatorBase{bufferSize, allowLargerBuffer, alloc}
        {
            if constexpr (!ALLOW_LARGER)
                static_assert(BUFFER_SIZE >= MINIMUM_BUFFER_SIZE, "Buffer size must be greater than or equal to the minimum size.");
        }
    };
}
#endif //SINGLELINKALLOCATOR_H
