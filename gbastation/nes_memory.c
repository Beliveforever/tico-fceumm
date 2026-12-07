#include <libretro.h>

// NES CPU RAM is 2 KiB. Its mirrors and memory-mapped devices are not separate search regions.
bool tico_work_ram(unsigned region, const uint8_t **data, size_t *size, uint32_t *address, uint32_t *bank)
{
    if (region != 0) return false;
    *data = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    *size = retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    *address = 0;
    *bank = 0;
    return *data && *size;
}

bool tico_write_work_ram(uint32_t address, uint32_t bank, unsigned width, uint32_t value)
{
    size_t size = retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    uint8_t *ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    if (!ram || bank || (width != 1 && width != 2 && width != 4) || width > size || address > size - width)
        return false;
    for (unsigned i = 0; i < width; ++i)
        ram[address + i] = (uint8_t)(value >> (8 * i));
    return true;
}
