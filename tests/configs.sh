#!/bin/bash

# Verificar si sshpass está instalado
if ! command -v sshpass &> /dev/null; then
    echo "Error: sshpass no está instalado."
    echo "Instálalo con: sudo apt install sshpass"
    exit 1
fi

source servidores.conf

# Menú de selección
echo ""
echo "=== SELECCIONA UNA CONFIGURACIÓN ==="
echo "  1) Prueba Planificación : FIFO"
echo "  2) Prueba Planificación : AGING"
echo "  3) Prueba Memoria Worker : CLOCK-M"
echo "  4) Prueba Memoria Worker : LRU"
echo "  5) Prueba Errores"
echo "  6) Prueba Storage : STORAGE_1, STORAGE_2, STORAGE_3, STORAGE_4"
echo "  7) Prueba Storage : STORAGE_5"
echo "  8) Prueba Estabilidad General"
echo ""
read -p "Ingresa el número de opción: " opcion
echo ""

if [ "$opcion" -eq 1 ]; then
    source opciones/opcion1_fifo.sh
elif [ "$opcion" -eq 2 ]; then
    source opciones/opcion2_aging.sh
elif [ "$opcion" -eq 3 ]; then
    source opciones/opcion_3_clock_m.sh
elif [ "$opcion" -eq 4 ]; then
    source opciones/opcion_4_lru.sh
elif [ "$opcion" -eq 5 ]; then
    source opciones/opcion_5_errores.sh
elif [ "$opcion" -eq 6 ]; then
    source opciones/opcion_6_storage.sh
elif [ "$opcion" -eq 7 ]; then
    source opciones/opcion_7_storage.sh
elif [ "$opcion" -eq 8 ]; then
    source opciones/opcion_8_estabilidad.sh
else
    echo "Opción inválida"
    exit 1
fi

echo ""
echo "=== Finalizado ==="
echo ""