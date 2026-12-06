#pragma once

#include <QString>
#include <cstddef>
#include <cstdint>

namespace gui
{
    // 1536 -> "1.5 KB", 64 -> "64 B"
    inline QString formatBytes(std::size_t bytes)
    {
        if (bytes < 1024)
            return QString("%1 B").arg(bytes);

        if (bytes < 1024 * 1024)
            return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);

        return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
    }

    inline QString formatAddress(const void* ptr)
    {
        return QString("0x%1").arg(reinterpret_cast<std::uintptr_t>(ptr), 0, 16);
    }
}
