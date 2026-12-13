# Prekernel x86_64 paging

The paging implementation for prekernel x86_64 does standard mapping of either 4 KiB or 2 MiB page tables, depending on alignment and size. It uses internally `prekernel_pgtable_next()` which returns the page table located in `table` at index `idx`, and `prekernel_pgtable_alloc()` which uses the prekernel allocator to allocate a 4 KiB page table.
