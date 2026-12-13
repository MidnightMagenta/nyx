# Prekernel memory management

## Allocator

The prekernel uses a region allocator for its own internal allocations.

It is initialized from the bootloader-provided memory map, as well as bootloader-reserved ranges. During initialization, the allocator will call `prekernel_proto_next_mmap()` to obtain regions. If the region type is RAM, it will be inserted into the prekernel free memory regions, otherwise it'll be skipped.
In the next step, the allocator will again call `prekernel_proto_next_mmap()`, and explicitly remove all non-RAM ranges from its free ranges. Due to the fact that bootloader maps aren't trusted, and may provide overlapping free and non-free regions, non-free regions are explicitly removed from the free ranges.
Next, the init function will explicitly remove anything below `PREKERNEL_ALLOC_BASE` and anything above `PREKERNEL_ARCH_ALLOC_LIMIT`, as well as its own memory range.
Finally, the init function will call `prekernel_proto_next_reserved()` and remove protocol reserved memory areas from free memory.

### Allocation

The `prekernel_alloc(u64 size, u64 align, mmap_type_t type)` function will allocate `size` bytes aligned to `align` of type `type`. It returns 0 on failure (therefore 0 may not be a valid allocation, even if 0 is a valid address. For this reason, `PREKERNEL_ALLOC_BASE` must not be zero).
It will remove that range from the free region list, and mark it as `type` memory.

### Freeing

Freeing is not supported in the prekernel.

## Tracking

Memory regions may be marked for addition to the final memory map. All allocated memory regions are marked as such, and additional memory regions may be marked by external code. All marked regions are appended at the end of the memory map passed to the kernel. They are not guaranteed to be sorted. The kernel is responsible for sanitizing and sorting the map itself.

The function `prekernel_mem_mark(phys_addr_t base, u64 size, mmap_type_t type)` is provided for marking a region [base, base + size) as `type`.

The function `prekernel_mem_nr_marked()` returns the number of marked regions.

The function `prekernel_mem_get_marked(struct mmap_entry *map, size_t max)` copies out `max` number of `mmap_entry` entries to the `map` buffer.
