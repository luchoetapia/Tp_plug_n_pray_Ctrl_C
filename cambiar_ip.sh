#!/bin/bash

echo "=== Configurador General ==="
echo ""

# 1. Pedir las IPs
read -p "Ingresá la IP para KERNEL_Memory: " IP_M
read -p "Ingresá la IP para KERNEL_Scheduler: " IP_S
read -p "Ingresá la IP para STICK: " IP_STICK


echo ""
echo "Aplicando cambios..."

# 2. Lista de archivos a modificar
ARCHIVOS=(  "./cpu/cpu.config" 
            "./swap/swap.config" 
            "./kernel_scheduler/kernel_scheduler_php.config"
            "./kernel_scheduler/kernel_scheduler_pcp.config"
            "./kernel_scheduler/kernel_scheduler_pmp.config"
            "./kernel_scheduler/kernel_scheduler_plani_pre.config"
            "./kernel_scheduler/kernel_scheduler_plani_mem.config"
            "./io/io.config"
            "./memory_stick/stick.config"
            "./memory_stick/stick_2.config"
            "./memory_stick/stick_3.config"
            "./memory_stick/stick_4.config"
            )

for archivo in "${ARCHIVOS[@]}"; do
    if [ -f "$archivo" ]; then
        
        
        sed -i "s/^KERNEL_M_IP=.*/KERNEL_M_IP=$IP_M/" "$archivo"
        sed -i "s/^KERNEL_S_IP=.*/KERNEL_S_IP=$IP_S/" "$archivo"
        sed -i "s/^IP_KERNELMEMORY=.*/IP_KERNELMEMORY=$IP_M/" "$archivo"
        sed -i "s/^IP_KER_MEM=.*/IP_KER_MEM=$IP_M/" "$archivo"
        sed -i "s/^IP_KERNELSCH=.*/IP_KERNELSCH=$IP_S/" "$archivo"
        sed -i "s/^IP_STICK=.*/IP_STICK=$IP_STICK/" "$archivo"



        
        
        echo "Modificado: $archivo"
    else
        echo "Ojo: $archivo no existe"
    fi
done


