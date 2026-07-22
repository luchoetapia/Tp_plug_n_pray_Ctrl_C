#!/bin/bash

echo "=== Borrador de Logs ==="
echo ""

echo ""
echo "Aplicando borrado  de archivos..."

ARCHIVOS=(  "./cpu/cpu.log" 
            "./swap/swap.log" 
            "./kernel_scheduler/kernel_scheduler.log"
            "./memory_stick/stickLog.log"
            "./kernel_memory/kernel_memory.log"
            )

for archivo in "${ARCHIVOS[@]}"; do
    if [ -f "$archivo" ]; then
        rm "$archivo"
        echo "Eliminado: $archivo"
    else
        echo "$archivo no existe en esta pc"
    fi
done

echo ""
echo "Listo!"

